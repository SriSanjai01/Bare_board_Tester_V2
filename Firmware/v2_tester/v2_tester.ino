/*
 * Bare Board Tester V2 (300 mm, boards 40 to 160 mm)
 * Board: "DOIT ESP32 DEVKIT V1".  Library: ArduinoJson 7.
 *
 * The ESP32 makes its own Wi-Fi "V2-Tester". The password is made on the first start, kept in flash and
 * shown in the Serial Monitor (115200) with the address to open. The same commands also work over the USB cable.
 *
 * Sensors: an AS5600 angle sensor on every arm crank (through a TCA9548A, they all have the same address) and a touch
 * sensor on each probe. The angle sensors say where the arms are at any time: at switch-on, during every move
 * (a blocked or slipped arm stops at once) and at the end of every move (the motors are corrected until the tip is
 * within 0.25 mm). The touch sensors say whether each needle really landed, and at which height.
 *
 * No motor gets a signal at power-up. Before the angle sensors are calibrated, the FIRST signal makes a motor jump,
 * so the arms must be parked by hand. Afterwards each motor starts where its arm stands.
 * The web page leads through the set-up. Tests are refused until the set-up is finished.
 */
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <algorithm>
#include <vector>
#include "arm_math.h"
#include "plan.h"
#include "page.h"
#include "board_js.h"

// ============================ PINS ============================
enum { L_STEER, L_SECOND, R_STEER, R_SECOND, L_LIFT, R_LIFT, CLAMP_LEFT, CLAMP_RIGHT, CLAMP_FRONT, CLAMP_BACK, MOTORS };   // clamp pads: left, right, front, back
const int PINS[MOTORS] = { 16, 17, 18, 19, 21, 22, 25, 26, 27, 13 };
const int PIN_SENSE_DRIVE = 32;   // left probe, through 1 kohm
const int PIN_SENSE_READ = 33;    // right probe, through 1 kohm
const int PIN_SDA = 23, PIN_SCL = 4;            // I2C: TCA9548A, angle sensors on its channels 0..3 (motors 0..3)
const int PIN_TOUCH[2] = { 34, 35 };            // probe touch sensors, input only, 10 kohm to 3.3 V. HIGH = beam blocked = touching:
                                                // a cut wire or a dead sensor reads 'touching' while the probe is up, and is caught
const uint8_t MUX_ADDR = 0x70, AS5600_ADDR = 0x36;
#ifndef V2_SENSORS
#define V2_SENSORS 1   // 0: a machine built without the angle and touch sensors (arms parked by hand, no checks)
#endif
const bool ANGLE_SENSORS = V2_SENSORS, TOUCH_SENSORS = V2_SENSORS;

// ========================== SETTINGS ==========================
const char *const FW_VERSION = "2.4";   // the website asks for it: a new page with an old firmware says so
const int US_MID = 1500;
const int US_LO[MOTORS] = { 600, 600, 600, 600, 600, 600, 600, 600, 600, 600 };
const int US_HI[MOTORS] = { 2400, 2400, 2400, 2400, 2300, 2300, 2300, 2300, 2300, 2300 };
const float ARM_US = 11.11f;      // usual microseconds per degree of an MG995, corrected by the calibration
const float SMALL_US = 10.56f;    // the same for an MG90S
const float SPLINE_DEG = 14.4f;   // one tooth of an MG995's horn (25 teeth)
const float TIP_SPEED = 80;       // mm per second
const float US_PER_TICK = 12;     // fastest change of a pulse, about 1 degree
const int TICK_MS = 20;
const int SETTLE_MS = 250;
const float APPROACH_US = 60;    // about 5.5 degrees, more than a worn servo's play: every arm move ends going up, see slideTips
const float CLAMP_OPEN = 3;       // mm, every pad
const uint32_t KEEP_MS = 800;     // closing stops when the page goes quiet
const float MAX_FIT_ERR = 1.5f;   // degrees
const float SENSOR_FIT_ERR = 1.2f; // degrees: worst miss of an angle sensor over the crosses, with an arm exactly as drawn
const float CROSS_ERR = 0.3f;     // mm: how well the crosses must fit together once the real arm sizes are known (usual: 0.1 to 0.2)
const float LAG_DEG = 4;          // a crank this far from its motor during a move: blocked, or its horn slipped (normal: up to 1.6)
const float HOLD_DEG = 2.5f;      // the same at rest
const float AIM_MM = 0.25f;       // a tip this close to its target is not corrected (0.1 degree of sensor error is up to 0.26 mm)
const float AIM_LIMIT_MM = 0.5f;  // after AIM_TRIES corrections it must be at least this close
const int AIM_TRIES = 3;
const float LIFT_MM_PER_DEG = 0.1396f;   // probe lift: pinion radius 8 mm
const float LOOK_MM = 1.5f;       // so low hangs a needle above a cross or a pad, to see exactly what it points at
const float CLEAR_MM = 3.5f;      // no arm moves with a needle lower than this: the clamp lips are 2.3 mm high
const float TOUCH_HIGH_MM = 0.6f; // a needle that lands this much higher than the board: on a clamp lip or on dirt
const float PRESS_MIN = 0.8f, PRESS_MAX = 2.2f;   // mm the down height goes past the first touch
const float UP_MIN = 5;           // mm: a raised needle must stay well above the clamp lips
const float EDGE_ALONG = 15;      // board edges are felt this far from the middle of each edge, away from the clamp lips. Nearer on a board under 37 mm
const float EDGE_SEARCH = 3;      // mm each side of where an edge should be
const float EDGE_STEP = 0.2f;     // how exactly an edge is found
const float SIZE_TOL = 3;         // a board this much larger or smaller than loaded is the wrong board
const float OFF_MAX = 4;          // a board lying further off than this is not held right
const float OFF_USUAL = 1;        // a board in the clamp usually lies closer to the middle than this: the test plan prefers pads that can be tested anyhow
const float TURN_MAX = 5;         // degrees: a board lined up by eye that lies turned further than this has to be turned back by hand
const size_t MAX_PADS = 400, MAX_TESTS = 1500;
const float NEAR_MM = 10;         // "nearby nets" for the short tests

// ============================ STATE ===========================
const uint32_t SAVED_AS = 5;      // goes up when settings saved by an older firmware must not be used any more (5: crosses 3 and 4 moved)
struct Saved {
  uint32_t version;
  uint16_t up[2], down[2];        // lift pulses, 0 = not set
  float a[4], b[4];               // arm motors: pulse = a + b * crank angle
  float crossUs[2][CROSSES][2];   // pulses saved above each cross, 0 = not saved
  int8_t armDir, clampDir;
  float clampTrim[4];             // mm, per pad
  float crossRaw[2][CROSSES][2];  // angle sensor readings at each saved cross, degrees
  uint16_t touchUs[2];            // lift pulse at which each needle first touches the board, 0 = not measured
  float clampSlope[4];            // mm: how much more trim a pad needs open for 160 mm than for 100 mm (its servo's gain)
} sv;

bool on[MOTORS];
float us[MOTORS];
Pt tip[2] = { PARK, PARK };       // each arm in its own left-arm view: the right arm is flipped
bool armsOn = false;              // arms and lifts have a signal and their positions are known
bool probesDown = false;
const char *clampState = "unknown";
float clampW = 0, clampH = 0;     // board size the clamp is set for: left to right, front to back

enum Job { J_NONE, J_TOUCHREF, J_RELEARN, J_ARMS_ON, J_PARK, J_JOG, J_CROSS, J_CENTRE, J_LIFT, J_PROBES, J_CLAMP_OPEN, J_CLAMP_CLOSE, J_OVER, J_TEST };
Job job = J_NONE;
bool stopAsked = false, cut = false;
int argSide = 0, argN = 0;
float argX = 0, argY = 0;
Pt argL, argR;
bool argLook = false;             // the needle comes down to LOOK_MM at the end of the way
bool clampStop = false;
uint32_t keepMs = 0;
String lastError;

std::vector<Pad> pads;      // from the board file (Altium or KiCad): position and net of every pad
std::vector<Test> tests;    // made from the pads by plan.h, or typed by hand
String boardId;              // the name the page gave the loaded board: a page can tell whether the tester holds its board
uint32_t runId = 0;          // a new number for every test run, 0 = none since the board was loaded
int leftTests = 0;           // tests the probes cannot reach with the board in this position
float padW = 0, padH = 0;         // the same for the loaded board, as it lies in the clamp
int doneCount = 0, current = -1;

Preferences prefs;
// The library serves one client at a time and waits up to 5 s for one that has connected but says nothing. Everybody else
// waits with it, also an emergency stop over Wi-Fi. Here such a client is dropped after 1 s.
struct Web : WebServer {
  using WebServer::WebServer;
  void handleClient() override {
    if (_currentStatus == HC_WAIT_READ && millis() - _statusChange > 1000) _statusChange = millis() - HTTP_MAX_DATA_WAIT - 1;
    WebServer::handleClient();
  }
} server(80);

void saveAll() { prefs.putBytes("v2", &sv, sizeof(sv)); }

void defaults() {
  memset(&sv, 0, sizeof(sv));
  sv.version = SAVED_AS;
  sv.armDir = sv.clampDir = 1;
}

int crossCount(int arm) { int n = 0; for (auto &c : sv.crossUs[arm]) n += c[0] > 0; return n; }

// A printed arm is never exactly like the drawing. With all crosses saved, the angle sensors show its real sizes.
Arm geo[2];
float crossErr[2] = { -1, -1 };   // mm: how well the crosses fit together with these sizes, -1 = not known
int worstCross[2] = { 0, 0 };     // the cross that fits worst

// Works out the arm calibration from the saved crosses. Returns the worst miss in degrees, or -1 if it makes no sense.
float refit(int arm, const float cu[CROSSES][2], float a[2], float b[2]) {
  float worst = 0;
  for (int m = 0; m < 2; m++) {
    float ang[CROSSES], u[CROSSES], err = 0, j[2];
    int n = 0;
    for (int i = 0; i < CROSSES; i++) if (cu[i][0] > 0 && armJoints(CROSS[i], j, geo[arm])) { ang[n] = j[m]; u[n++] = cu[i][m]; }
    if (!n) {   // nothing saved: motor in its middle = parked
      armJoints(PARK, j, geo[arm]);
      b[m] = ARM_US * sv.armDir;
      a[m] = US_MID - b[m] * j[m];
      continue;
    }
    if (!fitMotor(n, ang, u, ARM_US * sv.armDir, a[m], b[m], err)) return -1;
    worst = max(worst, err);
  }
  return worst;
}
float refitSaved(int arm) { return refit(arm, sv.crossUs[arm], &sv.a[arm * 2], &sv.b[arm * 2]); }
float fitErr[2];

// ======================== ANGLE SENSORS =======================
// Each sensor reads the crank itself, after the gears and the horn: crank angle = dir * reading + off, fitted to the crosses.
float senOff[4], senErr[2] = { -1, -1 };
int8_t senDir[4];
float learnUs[4];                 // corrections the aiming has learnt, per arm motor
const char *const MOTOR_NAME[4] = { "left steering crank", "left second crank", "right steering crank", "right second crank" };

bool readRaw(int m, float &deg) {   // false = no answer, or no magnet in front of it
  Wire.beginTransmission(MUX_ADDR);
  Wire.write(1 << m);
  if (Wire.endTransmission() != 0) return false;
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(0x0B);                 // STATUS, then RAW ANGLE high and low
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(AS5600_ADDR, (uint8_t)3) != 3) return false;
  uint8_t st = Wire.read(), hi = Wire.read(), lo = Wire.read();
  if (!(st & 0x20)) return false;
  deg = (((hi & 0x0F) << 8) | lo) * (360.0f / 4096);
  return true;
}
float parkAngle(int m) { float j[2]; armJoints(PARK, j); return j[m % 2]; }
float fitSensors(int arm) {   // worst miss in degrees, -1 = fewer than 2 crosses
  float worst = 0, jj[2];
  for (int m = 0; m < 2; m++) {
    int M = arm * 2 + m, n = 0;
    float ang[CROSSES], raw[CROSSES], best = 1e9;
    for (int i = 0; i < CROSSES; i++) if (sv.crossUs[arm][i][0] > 0 && armJoints(CROSS[i], jj)) { ang[n] = jj[m]; raw[n++] = sv.crossRaw[arm][i][m]; }
    if (n < 2) return -1;
    for (int d = -1; d <= 1; d += 2) {
      float sx = 0, sy = 0, e = 0;
      for (int k = 0; k < n; k++) { sx += cosf((ang[k] - d * raw[k]) / DEG); sy += sinf((ang[k] - d * raw[k]) / DEG); }
      float off = atan2f(sy, sx) * DEG;
      for (int k = 0; k < n; k++) e = max(e, fabsf(wrapDeg(d * raw[k] + off - ang[k])));
      if (e < best) { best = e; senDir[M] = d; senOff[M] = off; }
    }
    worst = max(worst, best);
  }
  return worst;
}
// Everything that follows from the saved crosses of one arm: sensor directions and zeros, the real arm sizes, the motors.
void workOutArm(int arm) {
  geo[arm] = Arm();
  crossErr[arm] = -1;
  senErr[arm] = fitSensors(arm);
  if (ANGLE_SENSORS && crossCount(arm) == CROSSES && senErr[arm] >= 0 && senErr[arm] <= SENSOR_FIT_ERR) {
    float read[CROSSES][2], zero[2];
    for (int i = 0; i < CROSSES; i++)
      for (int m = 0; m < 2; m++) {
        const int M = arm * 2 + m;
        read[i][m] = parkAngle(m) + wrapDeg(senDir[M] * sv.crossRaw[arm][i][m] + senOff[M] - parkAngle(m));
      }
    crossErr[arm] = fitArm(CROSSES, CROSS, read, zero, geo[arm], worstCross[arm]);
    for (int m = 0; m < 2; m++) senOff[arm * 2 + m] += zero[m];
  }
  fitErr[arm] = refitSaved(arm);
}
bool sensorsReady(int arm) { return ANGLE_SENSORS && crossErr[arm] >= 0; }
bool sensorsOn() { return sensorsReady(0) && sensorsReady(1); }
// A servo's noise pulse can lose or spoil one answer. Asked again up to 3 times; of n readings the outer quarters are dropped.
bool readSure(int m, float &deg, int n = 1) {
  float v[8], first = 0, sum = 0;
  n = constrain(n, 1, 8);
  for (int k = 0; k < n; k++) {
    float x;
    for (int t = 1; !readRaw(m, x); t++) { if (t == 3) return false; delay(1); }
    if (!k) first = x;
    v[k] = wrapDeg(x - first);
  }
  std::sort(v, v + n);
  int drop = n / 4;
  for (int k = drop; k < n - drop; k++) sum += v[k];
  deg = first + sum / (n - 2 * drop);
  return true;
}
bool readCrank(int m, float &j, int n = 1) {
  float r;
  if (!readSure(m, r, n)) return false;
  j = parkAngle(m) + wrapDeg(senDir[m] * r + senOff[m] - parkAngle(m));
  return true;
}
bool readCranks(float j[4], int n = 1) {   // n readings each: the sensor's noise is about 0.05 degree
  for (int m = 0; m < 4; m++)
    if (!readCrank(m, j[m], n)) { lastError = String("no answer from the angle sensor of the ") + MOTOR_NAME[m] + ": check its cable and magnet"; return false; }
  return true;
}
float crankFor(int i) { return (us[i] - learnUs[i] - sv.a[i]) / sv.b[i]; }   // where the motor puts its crank now

// ========================= TOUCH SENSORS ======================
bool touchedNow(int k) { return digitalRead(PIN_TOUCH[k]) == HIGH; }
float touchAt[2];                 // lift pulse at the first touch of the last landing, 0 = no touch
void noteTouch() { for (int k = 0; k < 2; k++) if (!touchAt[k] && touchedNow(k)) touchAt[k] = us[L_LIFT + k]; }
float heightAt(int k, float u) {  // mm above the point where the needle touches the board, for a lift pulse
  float towardsDown = sv.down[k] > sv.up[k] ? 1 : -1;
  return -(u - sv.touchUs[k]) * towardsDown / SMALL_US * LIFT_MM_PER_DEG;
}
bool touchReady() { return !TOUCH_SENSORS || (sv.touchUs[0] && sv.touchUs[1]); }

bool heightsSet() { return sv.up[0] && sv.up[1] && sv.down[0] && sv.down[1]; }
bool calibrated(int arm) { return crossCount(arm) == CROSSES && fitErr[arm] >= 0 && fitErr[arm] <= MAX_FIT_ERR && (!ANGLE_SENSORS || (sensorsReady(arm) && crossErr[arm] <= CROSS_ERR)); }
bool ready() { return heightsSet() && touchReady() && calibrated(0) && calibrated(1) && (!ANGLE_SENSORS || sensorsOn()); }

// ============================ MOTORS ==========================
bool write(int i, float u) {
  if (cut) return false;   // after the emergency stop no motor gets a signal before the next command
  if (!(u >= US_LO[i] && u <= US_HI[i])) { lastError = "past a motor limit"; return false; }
  if (!on[i]) {
    if (!ledcAttach(PINS[i], 50, 16)) { lastError = String("no signal on GPIO") + PINS[i]; return false; }
    on[i] = true;
  }
  us[i] = u;
  ledcWrite(PINS[i], (uint32_t)lroundf(u * 65536.0f / 20000.0f));
  return true;
}

void off(int i) {
  if (on[i]) ledcDetach(PINS[i]);
  on[i] = false;
  pinMode(PINS[i], OUTPUT);
  digitalWrite(PINS[i], LOW);
}

void allOff() {
  cut = true;
  for (int i = 0; i < MOTORS; i++) off(i);
  armsOn = false;
  clampState = "unknown";
  tip[0] = tip[1] = PARK;   // they must be parked by hand before the next start
}

void pollUsb();   // further down, with the web part
// Waits and keeps the web page alive. false = stop now. safe = true goes on after Stop, to raise the probes.
bool waitMs(uint32_t ms, bool safe = false) {
  uint32_t t0 = millis();
  do {
    server.handleClient();
    pollUsb();
    if (cut || (stopAsked && !safe)) return false;
    delay(1);
  } while (millis() - t0 < ms);
  return true;
}

// Moves motors together at the same limited speed
bool glide(const int *list, const float *to, int n, bool safe = false, void (*each)() = nullptr) {
  for (bool moving = true; moving;) {
    moving = false;
    if (cut || (stopAsked && !safe)) return false;
    for (int k = 0; k < n; k++) {
      int i = list[k];
      float d = to[k] - us[i];
      if (on[i] && fabsf(d) < 0.5f) continue;
      if (!write(i, us[i] + constrain(d, -US_PER_TICK, US_PER_TICK))) return false;
      moving = true;
    }
    if (moving && !waitMs(TICK_MS, safe)) return false;
    if (each) each();
  }
  return true;
}

bool moveProbes(bool down, bool safe = false) {
  if (!heightsSet()) { lastError = "set the probe heights first"; return false; }
  if (!on[L_LIFT] || !on[R_LIFT]) { lastError = "the probe motors are off: switch the arms on first"; return false; }
  const int l[2] = { L_LIFT, R_LIFT };
  const uint16_t *h = down ? sv.down : sv.up;
  const float to[2] = { (float)h[0], (float)h[1] };
  if (down) probesDown = true;
  touchAt[0] = touchAt[1] = 0;
  if (!glide(l, to, 2, safe, down && TOUCH_SENSORS ? noteTouch : nullptr)) return false;
  if (down && TOUCH_SENSORS) { waitMs(40, safe); noteTouch(); }
  probesDown = down;
  return true;
}

// One needle this far above the board, as measured by its touch sensor
bool needleAt(int k, float mm) {
  const int l[1] = { L_LIFT + k };
  const float to[1] = { sv.touchUs[k] + (sv.down[k] > sv.up[k] ? -1 : 1) * mm / LIFT_MM_PER_DEG * SMALL_US };
  return glide(l, to, 1);
}
bool hangsLow(int k) { return TOUCH_SENSORS && sv.touchUs[k] && on[L_LIFT + k] && heightAt(k, us[L_LIFT + k]) < CLEAR_MM - 0.1f; }
bool needlesUp() {   // before the clamp moves
  for (int k = 0; k < 2; k++) { const int l[1] = { L_LIFT + k }; const float up[1] = { (float)sv.up[k] }; if (hangsLow(k) && !glide(l, up, 1)) return false; }
  return true;
}
bool clearLips() { for (int k = 0; k < 2; k++) if (hangsLow(k) && !needleAt(k, CLEAR_MM)) return false; return true; }

// Pulses for one arm. false = out of reach or past a motor limit
bool armPulses(int arm, Pt t, float out[2]) {
  float j[2];
  if (!armJoints(t, j, geo[arm])) return false;
  for (int m = 0; m < 2; m++) {
    out[m] = sv.a[arm * 2 + m] + sv.b[arm * 2 + m] * j[m] + learnUs[arm * 2 + m];
    if (!(out[m] >= US_LO[arm * 2 + m] && out[m] <= US_HI[arm * 2 + m])) return false;
  }
  return true;
}

// After a block or a slip: the arm motors go limp, so nothing pushes and nothing chases. The sensors still know the tips.
// (Holding a slipped crank at its measured angle would make its motor turn it further.) The probes are raised first.
bool armsCut = false;   // runJob raises the probes, then switches the arm motors off
void stopArms() { armsCut = true; }
void armsLimp() {
  if (probesDown) moveProbes(false, true);
  for (int i = 0; i < 4; i++) off(i);
  armsOn = false;
  float j[4];
  String keep = lastError;
  if (readCranks(j, 8)) for (int k = 0; k < 2; k++) armTip(&j[k * 2], tip[k], geo[k]);
  lastError = keep;
}
// Every crank must be where its motor puts it, give or take `limit` degrees. false: lastError says which one.
float worstLag = 0;   // largest normal difference seen during moves, shown on the status
bool watchArms(float limit) {
  if (!sensorsOn()) return true;
  float j[4];
  if (!readCranks(j)) return false;
  for (int i = 0; i < 4; i++) {
    float e = j[i] - crankFor(i);
    for (int t = 0; t < 2 && fabsf(e) > limit; t++) {   // one wrong reading is not a blocked arm: it must say so three times
      delay(2);
      if (!readCrank(i, j[i])) { lastError = String("no answer from the angle sensor of the ") + MOTOR_NAME[i] + ": check its cable and magnet"; return false; }
      e = j[i] - crankFor(i);
    }
    if (fabsf(e) <= limit) worstLag = max(worstLag, fabsf(e));
    else {
      stopArms();
      lastError = String("the ") + MOTOR_NAME[i] + " is " + String((int)lroundf(fabsf(e))) +
                  " degrees away from where its motor puts it: something blocks the arm, or its horn slipped on the motor. The arm motors are off. Look, clear it, then switch the arms on again";
      return false;
    }
  }
  return true;
}
// The sensors say where the tips really stopped. A tip more than AIM_MM away gets its motors corrected, each correction again
// ending going up. What was corrected is learnt for the next moves.
bool aimArms(const Pt to[2]) {
  if (!sensorsOn()) return true;
  const int list[4] = { L_STEER, L_SECOND, R_STEER, R_SECOND };
  float want[4], j[4], cmd[4], below[4], miss = 0;
  for (int k = 0; k < 2; k++) if (!armJoints(to[k], &want[k * 2], geo[k])) return false;
  for (int t = 0;; t++) {
    if (!waitMs(t ? 120 : 80)) return false;
    if (!readCranks(j, 8)) return false;
    miss = 0;
    for (int k = 0; k < 2; k++) {
      Pt got;
      if (!armTip(&j[k * 2], got, geo[k])) { lastError = "an angle sensor gives an impossible arm position: check its magnet"; return false; }
      miss = max(miss, dist(got, to[k]));
    }
    for (int i = 0; i < 4; i++)
      if (fabsf(j[i] - want[i]) > HOLD_DEG) {
        stopArms();
        lastError = String("the ") + MOTOR_NAME[i] + " stopped " + String((int)lroundf(fabsf(j[i] - want[i]))) + " degrees from its target: something blocks the arm, or its horn slipped on the motor. The arm motors are off";
        return false;
      }
    if (miss <= AIM_MM || t == AIM_TRIES) break;
    for (int i = 0; i < 4; i++) {
      float d = sv.b[i] * (want[i] - j[i]);
      cmd[i] = constrain(us[i] + d, (float)US_LO[i], (float)US_HI[i]);
      learnUs[i] = constrain(learnUs[i] + 0.5f * d, -40.0f, 40.0f);
      below[i] = max((float)US_LO[i], cmd[i] - APPROACH_US);
    }
    if (!glide(list, below, 4) || !glide(list, cmd, 4)) return false;
  }
  if (miss > AIM_LIMIT_MM) {
    lastError = String("an arm stays ") + String(miss, 2) + " mm from its target: check for play in its joints [";
    for (int i = 0; i < 4; i++) lastError += String(j[i] - want[i], 2) + " ";
    lastError += "]";
    return false;
  }
  return true;
}

// Both tips along straight lines, slow at both ends. Positions in each arm's own view.
// All four motors first go down by APPROACH_US, stay that much lower on the whole way and come up at the end, for two reasons:
// - A servo stops short of its target by its dead band and its gears have play. Arriving from the same side every time, both
//   errors are always the same, and the calibration learns them.
// - Lower means further back from the middle line, for both arms. On the way they pass each other about 25 mm further apart than
//   planned, so a motor that is late, or on the other side of its play, does not bring them together.
bool slideTips(Pt l, Pt r) {
  if (probesDown) { lastError = "the probes must be up"; return false; }
  if (!watchArms(HOLD_DEG)) return false;   // a crank that moved while nobody drove it
  const Pt from[2] = { tip[0], tip[1] }, to[2] = { l, r };
  float len = max(dist(from[0], l), dist(from[1], r));
  int n = max(1, (int)ceilf(len * 1.5f / TIP_SPEED * 1000 / TICK_MS));   // 1.5: the middle of the move is faster
  float p[4], low[4];
  const int list[4] = { L_STEER, L_SECOND, R_STEER, R_SECOND };
  auto lower = [&]() { for (int m = 0; m < 4; m++) low[m] = max((float)US_LO[list[m]], p[m] - APPROACH_US); };
  for (int i = 0; i <= n; i++) {   // look at the whole way before moving
    float u = (float)i / n;
    for (int k = 0; k < 2; k++)
      if (!armPulses(k, { from[k].x + (to[k].x - from[k].x) * u, from[k].y + (to[k].y - from[k].y) * u }, p + 2 * k)) { lastError = "an arm cannot reach this"; return false; }
    if (i == 0) lower();
  }
  if (!glide(list, low, 4)) return false;
  for (int i = 1; i <= n; i++) {
    float u = (float)i / n;
    u = u * u * (3 - 2 * u);
    Pt now[2];
    for (int k = 0; k < 2; k++) {
      now[k] = { from[k].x + (to[k].x - from[k].x) * u, from[k].y + (to[k].y - from[k].y) * u };
      armPulses(k, now[k], p + 2 * k);
    }
    lower();
    for (int m = 0; m < 4; m++) if (!write(list[m], us[list[m]] + constrain(low[m] - us[list[m]], -2 * US_PER_TICK, 2 * US_PER_TICK))) return false;
    tip[0] = now[0];
    tip[1] = now[1];
    if (!waitMs(TICK_MS)) return false;
    if (!watchArms(LAG_DEG)) return false;   // every 20 ms
  }
  if (!glide(list, p, 4)) return false;
  return aimArms(to);
}

// l, r: real board positions
bool goTo(Pt l, Pt r) {
  Leg leg[3];
  int n = planMove(tip[0], flip(tip[1]), l, r, leg);
  if (!n) { lastError = "no safe way for the arms"; return false; }
  for (int i = 0; i < n; i++) if (!slideTips(leg[i].l, flip(leg[i].r))) return false;
  return true;
}

// ============================ CLAMP ===========================
// Four flat pads, each on its own MG90S: left and right move along X, front and back along Y. Any rectangle ends up in the middle.
const int CLAMPS[4] = { CLAMP_LEFT, CLAMP_RIGHT, CLAMP_FRONT, CLAMP_BACK };
const int8_t CLAMP_TURN[4] = { 1, 1, -1, -1 };   // the front and back drives are mirror images: their gears turn the other way
bool clampReached = false;                       // the last move arrived, it was not stopped by letting go of the button

// Trim of pad k at a shift: set at 100 mm (clampTrim) and at 160 mm (clampSlope), straight between and beyond
float trimAt(int k, float shift) {
  float s0 = clampShift(100, CLAMP_OPEN), s1 = clampShift(160, CLAMP_OPEN);
  return sv.clampTrim[k] + sv.clampSlope[k] * (shift - s0) / (s1 - s0);
}
bool clampPulse(int k, float shift, float &u) {
  shift += trimAt(k, shift);
  u = US_MID + sv.clampDir * CLAMP_TURN[k] * shift / CLAMP_R * DEG * SMALL_US;
  return fabsf(shift) <= CLAMP_MAX;
}

bool released(float perTick) { return clampStop || (perTick < US_PER_TICK && millis() - keepMs > KEEP_MS); }   // button let go, or the page went quiet

// Moves the pads in mask (bit k = CLAMPS[k]) to their shifts.
bool moveClamp(const float shift[4], int mask, float perTick) {
  float to[4];
  clampReached = false;
  for (int k = 0; k < 4; k++) if ((mask >> k & 1) && !clampPulse(k, shift[k], to[k])) { lastError = "end of the clamp's way"; return false; }
  for (bool moving = true; moving;) {
    moving = false;
    for (int k = 0; k < 4; k++) {
      if (!(mask >> k & 1)) continue;
      int m = CLAMPS[k];
      float d = on[m] ? to[k] - us[m] : 0;
      if (on[m] && fabsf(d) < 0.5f) continue;
      if (!write(m, on[m] ? us[m] + constrain(d, -perTick, perTick) : to[k])) return false;   // the first signal jumps
      moving = true;
    }
    if (released(perTick)) return true;
    if (moving && !waitMs(TICK_MS)) return false;
  }
  clampReached = true;
  return true;
}

void clampTargets(float open, float s[4]) { s[0] = s[1] = clampShift(clampW, open); s[2] = s[3] = clampShift(clampH, open); }
bool clampSet() { return !strcmp(clampState, "open") || !strcmp(clampState, "closed") || !strcmp(clampState, "half closed"); }

// ============================ TEST ============================
bool touching() {   // is there a connection between the two tips
  digitalWrite(PIN_SENSE_DRIVE, HIGH);
  delay(5);
  int high = 0;
  for (int i = 0; i < 10; i++) { high += digitalRead(PIN_SENSE_READ); delay(2); }
  digitalWrite(PIN_SENSE_DRIVE, LOW);
  return high >= 6;   // a worn or dirty tip can drop a few readings; noise does not make six
}

// ======================= BOARD EDGES ==========================
// Before a test each probe feels two board edges (down beside the edge: nothing; down on the board: a touch), so the
// firmware knows where the board really lies. Every pad is moved by that amount.
Pt boardOff = { 0, 0 };
float boardTurn = 0;             // radians, to the left. The flat clamp pads turn a board with straight sides exactly straight.
Pt padAt(int i) {
  const Pt p = pads[i].p;
  const float c = cosf(boardTurn), s = sinf(boardTurn);
  return { p.x * c - p.y * s + boardOff.x, p.x * s + p.y * c + boardOff.y };
}
bool offMiddle() {
  if (fabsf(boardOff.x) <= OFF_MAX && fabsf(boardOff.y) <= OFF_MAX) return false;
  lastError = String("the board lies ") + String(boardOff.x, 1) + " / " + String(boardOff.y, 1) + " mm off the middle: the clamp does not hold it right (a gear a tooth off?)";
  return true;
}

// A round board, or one without straight sides, can lie turned, and feeling its edges does not tell how much. It is lined
// up by eye instead: the person moves each needle exactly over a pad, and the two places say how the board lies.
bool byEye = false;              // the loaded board is lined up by eye
int seenPad[2] = { -1, -1 };     // the pad shown to each needle, -1 = not yet
Pt seenAt[2];                    // where that needle was
void forgetLineUp() { seenPad[0] = seenPad[1] = -1; boardTurn = 0; boardOff = { 0, 0 }; }
bool linedUp() { return !byEye || (seenPad[0] >= 0 && seenPad[1] >= 0); }
bool workOutLineUp() {   // false: lastError says why
  const Pt a = pads[seenPad[0]].p, b = pads[seenPad[1]].p, A = seenAt[0], B = seenAt[1];
  if (fabsf(dist(A, B) - dist(a, b)) > 2) { lastError = "the needles are not as far apart as these two pads: move each one exactly over the middle of its own pad"; return false; }
  const float deg = remainderf((atan2f(B.y - A.y, B.x - A.x) - atan2f(b.y - a.y, b.x - a.x)) * 57.29578f, 360);
  if (fabsf(deg) > TURN_MAX) {
    lastError = String("the board lies ") + String(fabsf(deg), 0) + " degrees turned to the " + (deg > 0 ? "left" : "right") + ": open the clamp, turn it back by hand, close and line it up again";
    return false;
  }
  boardTurn = deg / 57.29578f;
  boardOff = { 0, 0 };
  const Pt p = padAt(seenPad[0]), q = padAt(seenPad[1]);
  boardOff = { (A.x + B.x - p.x - q.x) / 2, (A.y + B.y - p.y - q.y) / 2 };
  return !offMiddle();
}

int edgesFound = 0;
bool feeling = false;   // the part of a test before the first measurement: the page says so
bool dabAt(int k, Pt p, bool &hit) {   // one probe down and up at p (board position), the other arm is parked: on a small board it would be in the way
  Pt l = k ? PARK : p, r = k ? p : flip(PARK);
  if (!goTo(l, r) || !waitMs(SETTLE_MS / 2)) return false;
  const int lift[1] = { L_LIFT + k };
  const float down[1] = { (float)sv.down[k] }, up[1] = { (float)sv.up[k] };
  touchAt[k] = 0;
  probesDown = true;
  bool ok = glide(lift, down, 1, false, noteTouch) && waitMs(40);
  noteTouch();
  hit = touchAt[k] && fabsf(heightAt(k, touchAt[k])) < TOUCH_HIGH_MM;
  if (!glide(lift, up, 1, true)) return false;
  probesDown = false;
  return ok;
}
// The edge between `in` (should be on the board) and `out` (should be beside it). e: where it is, as a fraction of in -> out
bool findEdge(int k, Pt in, Pt out, float &e, const char *name) {
  bool hit;
  float len = dist(in, out), a = 0, b = 1;
  auto at = [&](float u) { return Pt{ in.x + (out.x - in.x) * u, in.y + (out.y - in.y) * u }; };
  if (!dabAt(k, in, hit)) return false;
  if (!hit) { lastError = String("no board found at its ") + name + " edge: the board is smaller than loaded or not in the clamp, or the " + (k ? "right" : "left") + " touch sensor does not work"; return false; }
  if (!dabAt(k, out, hit)) return false;
  if (hit) { lastError = String("the board goes on past its ") + name + " edge: it is larger than loaded"; return false; }
  while ((b - a) * len > EDGE_STEP) {
    float m = (a + b) / 2;
    if (!dabAt(k, at(m), hit)) return false;
    (hit ? a : b) = m;
  }
  e = (a + b) / 2;
  edgesFound++;
  return true;
}
bool measureBoard() {
  boardOff = { 0, 0 };
  edgesFound = 0;
  if (!TOUCH_SENSORS) return true;
  for (int k = 0; k < 2; k++)
    if (touchedNow(k)) { lastError = String("the touch sensor of the ") + (k ? "right" : "left") + " probe says touching while the probe is up: the probe sticks in its slider, or the sensor is unplugged or dirty"; return false; }
  float hw = padW / 2, hh = padH / 2, S = EDGE_SEARCH, e;
  const float at = fminf(EDGE_ALONG, fminf(hw, hh) - S - 0.5f);   // so it stays on a narrow board, and in the half of the probe that feels there
  float edge[4] = {NAN, NAN, NAN, NAN};   // left, right, front, back: where found, NAN = beyond reach
  bool has[4] = { hw + S <= REACH, hw + S <= REACH, hh + S <= REACH, hh + S <= REACH };
  // left probe: front edge and left edge; right probe: back edge and right edge (the free side of each clamp lip)
  if (has[2]) { if (!findEdge(0, { at, -hh + S }, { at, -hh - S }, e, "front")) return false; edge[2] = -hh + S - 2 * S * e; }
  if (has[0]) { if (!findEdge(0, { -hw + S, at }, { -hw - S, at }, e, "left")) return false; edge[0] = -hw + S - 2 * S * e; }
  if (has[3]) { if (!findEdge(1, { -at, hh - S }, { -at, hh + S }, e, "back")) return false; edge[3] = hh - S + 2 * S * e; }
  if (has[1]) { if (!findEdge(1, { hw - S, -at }, { hw + S, -at }, e, "right")) return false; edge[1] = hw - S + 2 * S * e; }
  const char *names[2] = { "wide", "deep" };
  for (int ax = 0; ax < 2; ax++) {
    float size = ax ? padH : padW, lo = edge[ax * 2], hi = edge[ax * 2 + 1], c = 0;
    bool l = has[ax * 2], h = has[ax * 2 + 1];
    if (l && h) {
      if (fabsf(hi - lo - size) > SIZE_TOL) { lastError = String("the board is ") + String(hi - lo, 1) + " mm " + names[ax] + ", the loaded board " + String(size, 1) + " mm: wrong board?"; return false; }
      c = (lo + hi) / 2;
    } else if (l) c = lo + size / 2;
    else if (h) c = hi - size / 2;
    (ax ? boardOff.y : boardOff.x) = c;
  }
  return !offMiddle();
}

// Did each needle land, and at the height of the board? nullptr = yes
bool landedNowhere;   // set by landingProblem: a needle found nothing at all
String landingProblem() {
  landedNowhere = false;
  if (!TOUCH_SENSORS) return "";
  for (int k = 0; k < 2; k++) {
    const char *side = k ? "right" : "left";
    if (!touchAt[k]) { landedNowhere = true; return String(side) + " probe found nothing under it"; }
    float h = heightAt(k, touchAt[k]);
    if (h > TOUCH_HIGH_MM) return String(side) + " probe landed " + String(h, 1) + " mm high: on a clamp lip or on dirt";
  }
  return "";
}
const char *const LANDED_HIGH = "a probe landed high (on a clamp lip or on dirt), tried twice";

bool runOne(Test &t) {   // false = stopped or failed
  Pt l, r;
  t.connected = false;
  t.reason = nullptr;   // from the run before
  const char *why = choosePads(padAt(t.a), padAt(t.b), l, r, padW, padH);
  if (why) {   // the plan only holds pairs that can be tested with the board lying straight in the middle
    t.result = TEST_SKIPPED;
    t.reason = choosePads(pads[t.a].p, pads[t.b].p, l, r, padW, padH) ? why : "the board lies too far turned or off the middle for these two pads: lay it straighter and test again, or check them with a multimeter";
    return true;
  }
  if (!moveProbes(false)) return false;
  if (touching()) { lastError = "the probes read as connected while both are up: the two probe wires touch, or the sense wiring is shorted"; return false; }
  for (int k = 0; k < 2 && TOUCH_SENSORS; k++)
    if (touchedNow(k)) { lastError = String("the touch sensor of the ") + (k ? "right" : "left") + " probe says touching while the probe is up: the probe sticks in its slider, or the sensor is unplugged or dirty"; return false; }
  if (!goTo(l, r) || !waitMs(SETTLE_MS) || !moveProbes(true) || !waitMs(SETTLE_MS)) return false;
  String why2 = landingProblem();
  if (why2.length()) {   // once more: a bounce or a crumb
    if (!moveProbes(false) || !waitMs(SETTLE_MS / 2) || !moveProbes(true) || !waitMs(SETTLE_MS)) return false;
    why2 = landingProblem();
  }
  if (landedNowhere) { lastError = why2 + ": the board is not where it should be, or the probe is stuck. Check the board and the probe"; return false; }
  if (why2.length()) { t.result = TEST_SKIPPED; t.reason = LANDED_HIGH; return moveProbes(false); }
  bool c = touching();
  // A reading that disagrees is taken again: a dirty tip can lose a connection, noise can fake one.
  // Open test: one good touch proves the connection (up to 3 tries). Short test: two readings in a row must say connected.
  for (int k = 0; k < (t.expectConnected ? 2 : 1) && c != t.expectConnected; k++) {
    if (!moveProbes(false) || !waitMs(SETTLE_MS / 2) || !moveProbes(true) || !waitMs(SETTLE_MS)) return false;
    if (landingProblem().length()) break;   // a bad landing proves nothing
    c = touching();
  }
  t.connected = c;
  if (!moveProbes(false)) return false;
  t.result = t.connected == t.expectConnected ? TEST_GOOD : TEST_BAD;   // connected but should not be = short, the other way round = open
  return true;
}

void runJob() {
  bool ok = true;
  if (cut) { lastError = "motors switched off"; return; }   // the emergency stop came before the job had begun
  switch (job) {
    case J_RELEARN:
    case J_ARMS_ON: {   // lifts first, then one arm motor after the other
      probesDown = true;   // until both are up
      for (int k = 0; k < 2 && ok; k++) ok = write(L_LIFT + k, sv.up[k]) && waitMs(400, true);   // after Stop too: up is always safe
      if (ok) probesDown = false;
      ok = ok && !stopAsked;
      float j[4];
      if (ok && sensorsOn()) {   // both arms are looked at before any arm motor starts
        ok = readCranks(j, 8) && armTip(&j[0], tip[0], geo[0]) && armTip(&j[2], tip[1], geo[1]);
        if (!ok && !lastError.length()) lastError = "the angle sensors give an impossible arm position";
        else if (ok && !canStart(tip[0], flip(tip[1]))) {
          ok = false;
          lastError = "the arms stand too close together or past the middle: move each one by hand to its own corner (left arm front left, right arm back right), then switch the arms on again";
        }
      }
      for (int k = 0; k < 2 && ok; k++) {
        float p[2];
        tip[k] = PARK;
        if (sensorsOn()) {   // the sensors say where the arm stands: each motor starts right there, nothing jumps
          ok = readCranks(j, 8) && armTip(&j[k * 2], tip[k], geo[k]);
          if (!ok && !lastError.length()) lastError = "the angle sensors give an impossible arm position";
          for (int m = 0; m < 2 && ok; m++) {
            p[m] = sv.a[k * 2 + m] + sv.b[k * 2 + m] * j[k * 2 + m] + learnUs[k * 2 + m];
            if (!(p[m] >= US_LO[k * 2 + m] && p[m] <= US_HI[k * 2 + m])) { ok = false; lastError = String("the ") + MOTOR_NAME[k * 2 + m] + " stands past its motor limit: move the arm by hand towards the middle"; }
          }
        } else {             // parked by hand
          ok = armPulses(k, PARK, p);
          if (!ok) lastError = "parking place is past a motor limit";
        }
        for (int m = 0; m < 2 && ok; m++) {
          int i = k * 2 + m;
          ok = write(i, p[m]) && waitMs(400);
          float now;
          if (ok && sensorsOn() && readCrank(i, now, 8) && fabsf(now - j[i]) > 3) {
            if (job == J_RELEARN) continue;   // expected: it is measured below
            ok = false;
            lastError = String("the ") + MOTOR_NAME[i] + " jumped " + String((int)lroundf(fabsf(now - j[i]))) +
                        " degrees when its motor started: its horn has slipped on the motor shaft. Tighten the horn screw, then press Relearn (the crosses stay)";
          }
        }
      }
      if (ok && job == J_RELEARN) {   // the sensors are the truth: each motor's offset is moved so it agrees with its crank again
        const int list[4] = { L_STEER, L_SECOND, R_STEER, R_SECOND };
        float j[4], shift[4], at[4], below[4];
        for (int i = 0; i < 4; i++) { at[i] = us[i]; below[i] = max((float)US_LO[i], us[i] - APPROACH_US); }
        ok = glide(list, below, 4) && glide(list, at, 4) && waitMs(300) && readCranks(j, 8);   // measured the way every move ends: going up
        for (int i = 0; i < 4 && ok; i++) {
          shift[i] = us[i] - sv.b[i] * j[i] - sv.a[i];   // in microseconds
          for (auto &c : sv.crossUs[i / 2])
            if (c[i % 2] + shift[i] < US_LO[i] || c[i % 2] + shift[i] > US_HI[i]) { ok = false; lastError = String("the horn of the ") + MOTOR_NAME[i] + " slipped too far: a cross would be past the motor's limit. Switch the motors off, take the horn off and fit it " + String((int)max(1L, lroundf(fabsf(shift[i] / sv.b[i]) / SPLINE_DEG))) + " teeth back"; }
        }
        if (ok) {
          for (int i = 0; i < 4; i++) { for (auto &c : sv.crossUs[i / 2]) c[i % 2] += shift[i]; learnUs[i] = 0; }
          for (int k = 0; k < 2; k++) { fitErr[k] = refitSaved(k); armTip(&j[k * 2], tip[k], geo[k]); }
          saveAll();
        }
      }
      armsOn = ok;
      if (!ok) for (int i = 0; i < CLAMP_LEFT; i++) off(i);
      break;
    }
    case J_TOUCHREF: {   // the probe goes down onto the board in the clamp: where it first touches is the board's height
      const int l[1] = { L_LIFT + argSide };
      for (int k = 0; k < 2 && ok; k++) if (!on[L_LIFT + k]) ok = write(L_LIFT + k, sv.up[k]) && waitMs(400, true);   // after a power cut
      ok = ok && moveProbes(false) && waitMs(SETTLE_MS);
      if (ok && touchedNow(argSide)) { ok = false; lastError = "the touch sensor says touching while the probe is up: its cable is off, something blocks its beam, the probe sticks in its slider, or the up height is too low"; }
      if (ok) {
        touchAt[argSide] = 0;
        probesDown = true;
        const float to[1] = { (float)sv.down[argSide] };
        ok = glide(l, to, 1, false, noteTouch) && waitMs(40);
        noteTouch();
        float u = touchAt[argSide], press = u ? fabsf(sv.down[argSide] - u) / SMALL_US * LIFT_MM_PER_DEG : 0;
        if (ok && !u) { ok = false; lastError = "the probe went all the way down without touching: put a board in the clamp under it, or check the touch sensor"; }
        else if (ok && press < PRESS_MIN) { ok = false; lastError = String("the down height presses only ") + String(press, 1) + " mm past the touch: set it lower"; }
        else if (ok && press > PRESS_MAX) { ok = false; lastError = String("the down height presses ") + String(press, 1) + " mm past the touch: set it higher"; }
        if (ok) {
          sv.touchUs[argSide] = lroundf(u);
          const float up = heightAt(argSide, sv.up[argSide]);
          if (up < UP_MIN) { ok = false; sv.touchUs[argSide] = 0; lastError = String("the up height is only ") + String(up, 1) + " mm above the board: save it higher, about 10 mm, so the needle passes over the clamp"; }
          saveAll();
        }
        if (!moveProbes(false, true)) ok = false;
      }
      break;
    }
    case J_PARK: ok = moveProbes(false) && goTo(PARK, flip(PARK)); break;
    case J_JOG: {
      Pt to[2] = { tip[0], tip[1] };
      float s = argSide ? -1 : 1;
      to[argSide].x += s * argX;
      to[argSide].y += s * argY;
      const bool low = hangsLow(argSide) && !probesDown;   // never sideways with a low needle: up over the clamp lips, across, and down again
      const int l[1] = { L_LIFT + argSide };
      const float was[1] = { us[l[0]] };
      ok = (probesDown || clearLips()) && slideTips(to[0], to[1]) && (!low || glide(l, was, 1));
      break;
    }
    case J_CROSS: {   // the other arm stays parked
      ok = moveProbes(false) && goTo(PARK, flip(PARK));
      if (ok) ok = argSide ? slideTips(PARK, CROSS[argN]) : slideTips(CROSS[argN], PARK);
      if (ok && TOUCH_SENSORS && sv.touchUs[argSide]) ok = needleAt(argSide, LOOK_MM);
      break;
    }
    case J_CENTRE: ok = write(argN, US_MID); break;
    case J_LIFT: {
      int i = L_LIFT + argSide;
      if (!on[i]) ok = write(i, sv.up[argSide] ? sv.up[argSide] : US_MID);   // the first press only switches it on
      else { const int l[1] = { i }; const float to[1] = { us[i] + argX * SMALL_US }; ok = glide(l, to, 1); }
      break;
    }
    case J_PROBES: ok = moveProbes(argN); break;
    case J_CLAMP_OPEN:
    {
      ok = needlesUp();
      if (!ok) break;
      clampState = "moving"; clampStop = false;
      forgetLineUp();
      float s[4];
      clampTargets(CLAMP_OPEN, s);
      ok = moveClamp(s, 15, US_PER_TICK);
      clampState = ok ? "open" : "unknown";
      break;
    }
    case J_CLAMP_CLOSE: {   // slowly, as long as the button is held: front and back pads to the board, then the side pads, then all press 1 mm
      ok = needlesUp();
      if (!ok) break;
      clampState = "moving";
      forgetLineUp();
      float s[4];
      clampTargets(0, s);
      ok = moveClamp(s, 12, 3);
      if (ok && clampReached) ok = moveClamp(s, 3, 3);
      bool touched = ok && clampReached;
      if (touched) {
        for (int k = 0; k < 4; k++) s[k] = max(clampShift(k < 2 ? clampW : clampH, -1), -CLAMP_MAX - trimAt(k, s[k]));
        ok = moveClamp(s, 15, 3);
      }
      clampState = !ok ? "unknown" : touched ? "closed" : "half closed";
      break;
    }
    case J_OVER: ok = moveProbes(false) && goTo(argL, argR) && (!argLook || needleAt(argSide, LOOK_MM)); break;
    case J_TEST: {
      int opens = 0, opensBad = 0;
      feeling = !byEye;
      ok = moveProbes(false) && goTo(PARK, flip(PARK)) && (byEye || measureBoard());   // parked first: after a stop or a power cut the arms can stand anywhere
      feeling = false;
      for (size_t i = 0; ok && i < tests.size(); i++) {
        current = i;
        ok = runOne(tests[i]);
        if (ok) doneCount = i + 1;
        if (ok && tests[i].expectConnected && tests[i].result != TEST_SKIPPED) { opens++; opensBad += tests[i].result == TEST_BAD; }
        if (ok && opens >= 6 && opensBad * 10 >= opens * 6) {   // a real board is never mostly open: the probes miss the pads
          lastError = "most connections read as open, so the probes are probably missing the pads. Check the board lies as loaded (not turned), the arms are still on their crosses, and the probe tips are clean";
          ok = false;
        }
      }
      current = -1;
      if (ok) ok = goTo(PARK, flip(PARK));
      break;
    }
    default: break;
  }
  if (armsCut) { armsCut = false; armsLimp(); }
  else if (!ok && !cut && probesDown) moveProbes(false, true);   // never leave the tips on the board after a stop
  if (!ok && !lastError.length()) lastError = cut ? "motors switched off" : "stopped";
}

// ============================= WEB ============================
// The same commands also come over the USB cable, one per line: "<id> /status", "<id> /results <from>", "<id> /cmd <json>".
// The answer is one line: @<id> <code> <json>. Other lines on the USB port (start-up text) do not start with @.
bool viaUsb = false;
long usbId = 0, usbFrom = 0;
String usbBody, usbLine;
void reply(int code, JsonDocument &d) {
  String s;
  serializeJson(d, s);
  if (viaUsb) {
    Serial.printf("@%ld %d ", usbId, code);
    Serial.println(s);
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", s);
}
void fail(const char *why) { JsonDocument d; d["error"] = why; reply(409, d); }
void failLast() { String why = lastError; lastError = ""; fail(why.c_str()); }   // said once, as the answer to the command
void fine() { JsonDocument d; d["ok"] = true; reply(200, d); }

void handleStatus() {
  JsonDocument d;
  d["busy"] = job != J_NONE;
  d["armsOn"] = armsOn;
  d["heights"] = heightsSet();
  d["ready"] = ready();
  d["clamp"] = clampState;
  d["probes"] = probesDown ? "down" : "up";
  d["armDir"] = sv.armDir;
  d["clampDir"] = sv.clampDir;
  for (int k = 0; k < 4; k++) { d["trim"][k] = sv.clampTrim[k]; d["slope"][k] = sv.clampSlope[k]; }
  for (int k = 0; k < 2; k++) {
    d["up"][k] = sv.up[k] > 0;
    d["down"][k] = sv.down[k] > 0;
    d["liftOn"][k] = on[L_LIFT + k];
    d["tip"][k][0] = k ? -tip[k].x : tip[k].x;
    d["tip"][k][1] = k ? -tip[k].y : tip[k].y;
    d["fit"][k] = fitErr[k];
    d["sensorFit"][k] = senErr[k];
    d["miss"][k] = crossErr[k];
    d["worst"][k] = worstCross[k];
    d["touchRef"][k] = sv.touchUs[k] > 0;
    d["touch"][k] = TOUCH_SENSORS && touchedNow(k);
    d["calibrated"][k] = calibrated(k);
    for (int i = 0; i < CROSSES; i++) d["cross"][k][i] = sv.crossUs[k][i][0] > 0;
  }
  for (int i = 0; i < MOTORS; i++) d["us"][i] = on[i] ? (int)lroundf(us[i]) : 0;
  for (int i = 0; i < 4 && ANGLE_SENSORS; i++) { float r; if (readRaw(i, r)) d["raw"][i] = r; else d["raw"][i] = nullptr; }
  d["sensors"] = sensorsOn();
  d["boardOff"][0] = boardOff.x;
  d["boardOff"][1] = boardOff.y;
  d["edges"] = edgesFound;
  d["feeling"] = feeling;
  d["eye"] = byEye;
  d["seen"][0] = seenPad[0];
  d["seen"][1] = seenPad[1];
  d["turned"] = boardTurn * 57.29578f;
  d["lag"] = worstLag;
  d["board"] = boardId;
  d["run"] = runId;
  d["left"] = leftTests;
  d["done"] = doneCount;
  d["total"] = (int)tests.size();
  d["current"] = current;
  if (current >= 0 && current < (int)tests.size()) { d["pair"][0] = tests[current].a; d["pair"][1] = tests[current].b; }   // the two pads being probed now
  if (lastError.length()) d["error"] = lastError;
  reply(200, d);
}

void handleResults() {
  JsonDocument d;
  JsonArray a = d["results"].to<JsonArray>();
  int from = max(0L, viaUsb ? usbFrom : server.arg("from").toInt());
  for (int i = from; i < doneCount && i < from + 60; i++) {   // [first pad, second pad, should be connected, is connected, result, reason]
    const Test &t = tests[i];
    JsonArray o = a.add<JsonArray>();
    o.add(t.a); o.add(t.b); o.add((int)t.expectConnected); o.add((int)t.connected); o.add(t.result);
    if (t.reason) o.add(t.reason);
  }
  reply(200, d);
}

void start(Job j) {
  job = j;
  stopAsked = cut = false;
  lastError = "";
  fine();
}

// {"w":150,"h":100,"turn":0,"all":0,"pads":[[x,y,net],...]} from the front left corner of the board as drawn. Nothing moves.
// turn = 1: the board now lies a quarter turn to the left, so the clamp holds it h wide and w deep. It stays in the middle.
// With "tests":[[a,b,1],...] (pad numbers, 1 = connected) these are used instead of the automatic list.
void cmdLoad(JsonDocument &m) {
  float w = m["w"] | 0.0f, h = m["h"] | 0.0f;
  int turn = m["turn"] | 0;
  if (!clampHolds(w, h)) return fail("the board must be 40 to 160 mm each way, or at least 20 mm if width and depth add up to 100");
  if (turn != 0 && turn != 1) return fail("turn must be 0 or 1");
  std::vector<Pad> list;
  for (JsonArray o : m["pads"].as<JsonArray>()) {
    if (!o[0].is<float>() || !o[1].is<float>() || !o[2].is<int>() || (int)o[2] < 0 || (int)o[2] >= (int)MAX_PADS) return fail("a pad has a missing number");
    if (list.size() >= MAX_PADS) return fail("at most 400 pads");
    list.push_back({ { o[0].as<float>() - w / 2, o[1].as<float>() - h / 2 }, o[2].as<int>() });
  }
  if (list.size() < 2) return fail("no pads to test");
  std::vector<Test> made;
  Plan plan = {};
  if (m["tests"].is<JsonArray>()) {
    for (JsonArray o : m["tests"].as<JsonArray>()) {
      int i = o[0] | -1, j = o[1] | -1;
      if (i < 0 || j < 0 || i >= (int)list.size() || j >= (int)list.size() || made.size() >= MAX_TESTS) return fail("the test list is wrong");
      made.push_back({ (uint16_t)i, (uint16_t)j, (o[2] | 0) == 1, false, TEST_WAITING, nullptr });
      if (made.back().expectConnected) plan.opens++; else plan.shorts++;
    }
  } else if (!makePlan(list, turn, w, h, (m["all"] | 0) ? 0 : NEAR_MM, MAX_TESTS, made, plan, (m["eye"] | 0) == 1 ? TURN_MAX / 57.29578f : 0, OFF_USUAL)) return fail("more than 1500 tests: choose nearby nets only");
  if (turn) for (Pad &p : list) p.p = quarterTurn(p.p);
  bool same = byEye && list.size() == pads.size();   // only a setting was changed: the board still lies as it was lined up
  for (size_t i = 0; same && i < list.size(); i++) same = dist(list[i].p, pads[i].p) < 0.01f;
  byEye = (m["eye"] | 0) == 1;
  if (!same || !byEye) forgetLineUp();
  pads.swap(list);
  tests.swap(made);
  padW = turn ? h : w;
  padH = turn ? w : h;
  doneCount = 0;
  runId = 0;
  leftTests = plan.opensLeft + plan.shortsLeft;
  lastError = "";   // it was about the board before
  boardId = String(m["id"] | "").substring(0, 16);
  JsonDocument d;
  d["ok"] = true;
  d["opens"] = plan.opens;
  d["shorts"] = plan.shorts;
  d["opensLeft"] = plan.opensLeft;
  d["shortsLeft"] = plan.shortsLeft;
  reply(200, d);
}

// "board": the name of the board the page shows. With another one in the tester nothing starts, so no board is ever tested with the wrong plan.
void cmdTest(JsonDocument &m) {
  if (!ready()) return fail("finish the set-up first");
  if (!armsOn) return fail("switch the arms on first");
  if (strcmp(clampState, "closed")) return fail("close the clamp first");
  if (!linedUp()) return fail("line up the board by eye first: send each needle to its pad, move it exactly over the middle and confirm");
  if (tests.empty()) return fail(pads.empty() ? "read a board first" : "no test is possible with the board like this");
  String want = m["board"] | "";
  if (want.length() && want != boardId) return fail("another board is loaded in the tester");
  if (fabsf(clampW - padW) > 1.5f || fabsf(clampH - padH) > 1.5f) return fail("the clamp is set for another board size");
  doneCount = 0;
  runId = esp_random() | 1;
  start(J_TEST);
}

void saveCross() {
  if (!armsOn) return fail("switch the arms on first");
  float raw[2] = { 0, 0 }, keepUs[2], keepRaw[2];
  for (int m = 0; m < 2 && ANGLE_SENSORS; m++)
    if (!readSure(argSide * 2 + m, raw[m], 8)) return fail("an angle sensor of this arm does not answer: check its cable and magnet");
  for (int m = 0; m < 2; m++) {
    float &u = sv.crossUs[argSide][argN][m], &a = sv.crossRaw[argSide][argN][m];
    keepUs[m] = u;
    keepRaw[m] = a;
    u = us[argSide * 2 + m] - learnUs[argSide * 2 + m];   // without what the aiming has learnt: that is added to every move
    a = raw[m];
  }
  workOutArm(argSide);
  const char *why = fitErr[argSide] < 0 ? "this does not fit the other crosses: is the tip above the right cross?" :
    ANGLE_SENSORS && senErr[argSide] > SENSOR_FIT_ERR ? "the angle sensors do not agree with the crosses: is the tip above the right cross? If it is: are two of the sensors swapped on the TCA9548A, is a magnet loose in its crank, or a sensor loose on its bridge?" : nullptr;
  if (why) {   // everything back as it was
    for (int m = 0; m < 2; m++) { sv.crossUs[argSide][argN][m] = keepUs[m]; sv.crossRaw[argSide][argN][m] = keepRaw[m]; }
    workOutArm(argSide);
    return fail(why);
  }
  tip[argSide] = CROSS[argN];   // now known
  saveAll();
  fine();
}

void handleCmd() {
  if (!viaUsb && !server.hasHeader("X-V2")) return fail("use the tester's own page");   // other web pages cannot send this (USB needs the cable)
  JsonDocument m;
  if (deserializeJson(m, viaUsb ? usbBody : server.arg("plain"))) return fail("unreadable command");
  String c = m["do"] | "";
  // always allowed
  if (c == "off") { allOff(); return fine(); }
  if (c == "stop") { if (job != J_NONE) stopAsked = true; return fine(); }
  if (c == "keep") { keepMs = millis(); return fine(); }
  if (c == "release") { clampStop = true; return fine(); }
  if (job != J_NONE) return fail("busy");

  argSide = m["side"] | 0;
  argN = m["n"] | 0;
  argX = m["x"] | 0.0f;
  argY = m["y"] | 0.0f;
  if (argSide != 0 && argSide != 1) return fail("side must be 0 or 1");
  if (c == "load") return cmdLoad(m);
  if (c == "test") return cmdTest(m);
  if (c == "centre") {   // for fitting the parts: one motor on, all others off
    if (argN < 0 || argN >= MOTORS) return fail("no such motor");
    if (armsOn) return fail("switch the motors off first");
    if (TOUCH_SENSORS && argN < 4 && sv.touchUs[argN / 2] && touchedNow(argN / 2)) return fail("this needle is on the board: raise the probe a little first (or its touch sensor is unplugged)");
    allOff();
    return start(J_CENTRE);
  }
  if (c == "armdir" || c == "clearcross") {
    if (armsOn) return fail("switch the motors off first");
    if (c == "armdir") sv.armDir = -sv.armDir;
    for (int k = 0; k < 2; k++) if (c == "armdir" || k == argSide) { memset(sv.crossUs[k], 0, sizeof(sv.crossUs[k])); learnUs[k * 2] = learnUs[k * 2 + 1] = 0; workOutArm(k); }
    saveAll();
    return fine();
  }
  if (c == "clampdir" || c == "trim") {
    for (int k : CLAMPS) if (on[k]) return fail("switch the motors off first");
    int pad = m["pad"] | -1;
    if (c == "clampdir") sv.clampDir = -sv.clampDir;
    else if (pad < 0 || pad > 3) return fail("no such pad");
    else {   // at the size the clamp was last set for: near 100 mm the offset, near 160 mm the slope
      bool far = (pad < 2 ? clampW : clampH) >= 130;
      float &v = far ? sv.clampSlope[pad] : sv.clampTrim[pad];
      if (!(fabsf(v + argX) <= 4)) return fail("at most 4 mm: fit the gear one tooth further instead");
      v += argX;
    }
    saveAll();
    return fine();
  }
  if (c == "open" || c == "close") {
    float w = m["w"] | 0.0f, h = m["h"] | 0.0f;
    if (!clampHolds(w, h)) return fail("the board must be 40 to 160 mm each way, or at least 20 mm if width and depth add up to 100");
    if (c == "close" && !clampSet()) return fail("open the clamp first");
    if (c == "close" && (w != clampW || h != clampH)) return fail("open the clamp for this board size first");
    if (probesDown) return fail(armsOn ? "raise the probes first" : "the probes may still be down: switch the arms on first, that raises them");
    for (int k = 0; k < 2 && c == "close"; k++)   // closing pushes the board
      if (TOUCH_SENSORS && sv.touchUs[k] && touchedNow(k) && !hangsLow(k)) {   // one that hangs low goes up before the clamp moves
        lastError = String("the touch sensor of the ") + (k ? "right" : "left") + " probe says touching: raise this probe with its arrows first. If it is up, it sticks in its slider, or the sensor is unplugged or dirty";
        return failLast();
      }
    clampW = w;
    clampH = h;
    clampStop = false;
    keepMs = millis();
    return start(c == "open" ? J_CLAMP_OPEN : J_CLAMP_CLOSE);
  }
  if (c == "lift") {
    if (!(fabsf(argX) <= 5)) return fail("at most 5 degrees at a time");
    return start(J_LIFT);
  }
  if (c == "saveup" || c == "savedown") {
    if (!on[L_LIFT + argSide]) return fail("move this probe first");
    (c == "saveup" ? sv.up : sv.down)[argSide] = lroundf(us[L_LIFT + argSide]);
    sv.touchUs[argSide] = 0;   // measure the touch again for the new heights
    saveAll();
    return fine();
  }
  if (c == "touchref") {   // after both heights: a board in the clamp under the probe
    if (!heightsSet()) return fail("set the probe heights first");
    if (!TOUCH_SENSORS) return fine();
    return start(J_TOUCHREF);
  }
  if (c == "armson" || c == "relearn") {
    if (armsOn) return c == "armson" ? fine() : fail("switch the motors off first");
    if (!heightsSet()) return fail("set the probe heights first");
    if (c == "relearn" && !sensorsOn()) return fail("the angle sensors are not calibrated yet: do the crosses");
    return start(c == "armson" ? J_ARMS_ON : J_RELEARN);
  }
  if (c == "touch") { JsonDocument d; d["connected"] = touching(); return reply(200, d); }   // nothing moves: also for checking the probe wires while building
  // everything below moves the arms
  if (!armsOn) return fail("switch the arms on first");
  if (c == "park") return start(J_PARK);
  if (c == "cross" || c == "savecross") {
    if (argN < 0 || argN >= CROSSES) return fail("no such cross");
    if (c == "savecross") return saveCross();
    if (argN && !sv.crossUs[argSide][0][0]) return fail("save cross 1 first");
    return start(J_CROSS);
  }
  if (c == "jog") {
    if (!(fabsf(argX) <= 10 && fabsf(argY) <= 10)) return fail("at most 10 mm at a time");
    if (dist(tip[1 - argSide], PARK) > 0.5f) return fail("the other arm must be parked");
    if (TOUCH_SENSORS && touchedNow(argSide) && !hangsLow(argSide)) return fail("this needle is on the board: raise the probe a little first (or its touch sensor is unplugged)");
    float s = argSide ? -1 : 1;
    Pt to = { tip[argSide].x + s * argX, tip[argSide].y + s * argY };
    const bool known = calibrated(argSide);   // before that, the tester can be wrong by more than a centimetre about where this arm is
    const float edge = REACH + (known ? 10 : 15);
    if (fabsf(to.x) > edge || fabsf(to.y) > edge || fromLine(to) < (known ? 0 : -10)) return fail("end of this arm's area");
    return start(J_JOG);
  }
  if (!ready()) return fail("finish the set-up first");
  if (c == "probes") return start(J_PROBES);
  if (c == "over") {   // only above the pads of test n
    if (argN < 0 || argN >= (int)tests.size()) return fail("no such test");
    const char *why = choosePads(padAt(tests[argN].a), padAt(tests[argN].b), argL, argR, padW, padH);
    if (why) return fail(why);
    argLook = false;
    return start(J_OVER);
  }
  if (c == "topad" || c == "here") {   // lining up by eye: above pad n with this needle, then "it is exactly over it now"
    if (!byEye) return fail("this board has straight sides: the tester feels for its edges by itself");
    if (strcmp(clampState, "closed")) return fail("close the clamp first");
    if (argN < 0 || argN >= (int)pads.size()) return fail("no such pad");
    const Pt p = padAt(argN);
    if (c == "topad") {
      argL = argSide ? PARK : p;
      argR = argSide ? p : flip(PARK);
      if (!inReach(argL) || !inReach(flip(argR)) || !tipsSafe(argL, argR)) return fail("this arm cannot reach that pad");
      argLook = TOUCH_SENSORS && !underLip(p, padW, padH);
      return start(J_OVER);
    }
    if (probesDown || (TOUCH_SENSORS && touchedNow(argSide) && !hangsLow(argSide))) return fail("raise the probes first");
    Pt at = tip[argSide];   // where the motors were sent; the angle sensors know better where the arm really stands
    float j[4];
    lastError = "";
    if (sensorsOn() && !readCranks(j, 16)) return failLast();
    if (sensorsOn() && !armTip(&j[argSide * 2], at, geo[argSide])) return fail("the angle sensors give an impossible arm position");
    if (argSide) at = flip(at);
    if (dist(at, p) > 10) return fail("this needle is not near that pad: send it there first");
    if (seenPad[1 - argSide] >= 0 && dist(pads[argN].p, pads[seenPad[1 - argSide]].p) < 25) return fail("these two pads are too close together to see how the board lies: take two that are further apart");
    seenPad[argSide] = argN;
    seenAt[argSide] = at;
    if (!linedUp() || workOutLineUp()) return fine();
    forgetLineUp();
    return failLast();
  }
  fail("unknown command");
}

void usbCommand(const String &l) {
  int a = l.indexOf(' ');
  if (a < 1) return;
  int b = l.indexOf(' ', a + 1);
  String path = b < 0 ? l.substring(a + 1) : l.substring(a + 1, b), rest = b < 0 ? String("") : l.substring(b + 1);
  usbId = l.substring(0, a).toInt();
  path.trim();
  viaUsb = true;
  if (path == "/status") handleStatus();
  else if (path == "/results") { usbFrom = rest.toInt(); handleResults(); }
  else if (path == "/cmd") { usbBody = rest; handleCmd(); usbBody = ""; }
  else if (path == "/hello") { JsonDocument d; d["tester"] = "Bare Board Tester V2"; d["version"] = 2; d["fw"] = FW_VERSION; reply(200, d); }
  else fail("unknown request");
  viaUsb = false;
}
void pollUsb() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { usbLine.trim(); if (usbLine.length()) usbCommand(usbLine); usbLine = ""; }
    else if (usbLine.length() < 60000) usbLine += c;
  }
}

// ============================ START ===========================
void setup() {
  for (int i = 0; i < MOTORS; i++) { off(i); us[i] = US_MID; }
  pinMode(PIN_SENSE_DRIVE, OUTPUT);
  digitalWrite(PIN_SENSE_DRIVE, LOW);
  pinMode(PIN_SENSE_READ, INPUT_PULLDOWN);
  for (int k = 0; k < 2; k++) pinMode(PIN_TOUCH[k], INPUT);
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Serial.setRxBufferSize(16384);   // a whole board comes in one line
  Serial.setTxBufferSize(8192);    // answers go out in the background: a move does not wait for them
  Serial.begin(115200);

  prefs.begin("v2tester", false);
  if (prefs.getBytesLength("v2") != sizeof(sv) || prefs.getBytes("v2", &sv, sizeof(sv)) != sizeof(sv) || sv.version != SAVED_AS) defaults();
  for (int k = 0; k < 2; k++) workOutArm(k);

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  String pass = prefs.getString("appass", "");
  if (pass.length() < 10) {   // made on this ESP32, never in the code
    const char set[] = "abcdefghjkmnpqrstuvwxyz23456789";
    pass = "";
    for (int i = 0; i < 10; i++) pass += set[esp_random() % (sizeof(set) - 1)];
    prefs.putString("appass", pass);
  }
  bool ok = WiFi.softAP("V2-Tester", pass, 1, 0, 2);
  Serial.println();
  if (ok) Serial.printf("Wi-Fi name: V2-Tester\nPassword:   %s\nThen open:  http://%s\n", pass.c_str(), WiFi.softAPIP().toString().c_str());
  else Serial.println("The Wi-Fi did not start. Press EN on the ESP32.");

  const char *keep[] = { "X-V2" };
  server.collectHeaders(keep, 1);
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", PAGE); });
  server.on("/board.js", HTTP_GET, [] { server.send_P(200, "text/javascript; charset=utf-8", BOARD_JS); });
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/results", HTTP_GET, handleResults);
  server.on("/cmd", HTTP_POST, handleCmd);
  server.begin();
}

// The web page only records what to do. The work happens here, one job at a time.
void loop() {
  server.handleClient();
  pollUsb();
  if (job != J_NONE) {
    runJob();
    job = J_NONE;
  }
  delay(1);
}

/*
 * Bare Board Tester V2 (300 mm, boards 60 to 160 mm)
 * Board: "DOIT ESP32 DEVKIT V1".  Library: ArduinoJson 7.
 *
 * The ESP32 makes its own Wi-Fi "V2-Tester". The password is made on the first start, kept in flash and
 * shown in the Serial Monitor (115200). Join that Wi-Fi, then open http://192.168.4.1
 *
 * No motor gets a signal at power-up. The FIRST signal makes a motor jump, so the arms must be parked by hand first.
 * The web page leads through the set-up. Tests are refused until the set-up is finished.
 */
#include <ArduinoJson.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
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

// ========================== SETTINGS ==========================
const int US_MID = 1500;
const int US_LO[MOTORS] = { 600, 600, 600, 600, 600, 600, 600, 600, 600, 600 };
const int US_HI[MOTORS] = { 2400, 2400, 2400, 2400, 2300, 2300, 2300, 2300, 2300, 2300 };
const float ARM_US = 11.11f;      // usual microseconds per degree of an MG995, corrected by the calibration
const float SMALL_US = 10.56f;    // the same for an MG90S
const float TIP_SPEED = 80;       // mm per second
const float US_PER_TICK = 12;     // fastest change of a pulse, about 1 degree
const int TICK_MS = 20;
const int SETTLE_MS = 250;
const float CLAMP_OPEN = 3;       // mm, every pad
const uint32_t KEEP_MS = 800;     // closing stops when the page goes quiet
const int CROSSES = 5;
const Pt CROSS[CROSSES] = { { -45, -45 }, { -70, -70 }, { -70, 40 }, { 40, -70 }, { -20, -20 } };   // left arm; right arm negated
const float MAX_FIT_ERR = 1.5f;   // degrees
const size_t MAX_PADS = 400, MAX_TESTS = 1500;
const float NEAR_MM = 10;         // "nearby nets" for the short tests

// ============================ STATE ===========================
struct Saved {
  uint32_t version;
  uint16_t up[2], down[2];        // lift pulses, 0 = not set
  float a[4], b[4];               // arm motors: pulse = a + b * crank angle
  float crossUs[2][CROSSES][2];   // pulses saved above each cross, 0 = not saved
  int8_t armDir, clampDir;
  float clampTrim[4];             // mm, per pad
} sv;

bool on[MOTORS];
float us[MOTORS];
Pt tip[2] = { PARK, PARK };       // each arm in its own left-arm view: the right arm is flipped
bool armsOn = false;              // arms and lifts have a signal and their positions are known
bool probesDown = false;
const char *clampState = "unknown";
float clampW = 0, clampH = 0;     // board size the clamp is set for: left to right, front to back

enum Job { J_NONE, J_ARMS_ON, J_PARK, J_JOG, J_CROSS, J_CENTRE, J_LIFT, J_PROBES, J_CLAMP_OPEN, J_CLAMP_CLOSE, J_OVER, J_TEST };
Job job = J_NONE;
bool running = false, stopAsked = false, cut = false;
int argSide = 0, argN = 0;
float argX = 0, argY = 0;
Pt argL, argR;
bool clampStop = false;
uint32_t keepMs = 0;
String lastError;

std::vector<Pad> pads;      // from the KiCad file: position and net of every pad
std::vector<Test> tests;    // made from the pads by plan.h, or typed by hand
float padW = 0, padH = 0;         // the same for the loaded board, as it lies in the clamp
int doneCount = 0, current = -1;

Preferences prefs;
WebServer server(80);

void saveAll() { prefs.putBytes("v2", &sv, sizeof(sv)); }

void defaults() {
  memset(&sv, 0, sizeof(sv));
  sv.version = 2;
  sv.armDir = sv.clampDir = 1;
}

int crossCount(int arm) { int n = 0; for (auto &c : sv.crossUs[arm]) n += c[0] > 0; return n; }

// Works out the arm calibration from the saved crosses. Returns the worst miss in degrees, or -1 if it makes no sense.
float refit(int arm, const float cu[CROSSES][2], float a[2], float b[2]) {
  float worst = 0;
  for (int m = 0; m < 2; m++) {
    float ang[CROSSES], u[CROSSES], err = 0, j[2];
    int n = 0;
    for (int i = 0; i < CROSSES; i++) if (cu[i][0] > 0 && armJoints(CROSS[i], j)) { ang[n] = j[m]; u[n++] = cu[i][m]; }
    if (!n) {   // nothing saved: motor in its middle = parked
      armJoints(PARK, j);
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

bool heightsSet() { return sv.up[0] && sv.up[1] && sv.down[0] && sv.down[1]; }
bool calibrated(int arm) { return crossCount(arm) == CROSSES && fitErr[arm] >= 0 && fitErr[arm] <= MAX_FIT_ERR; }
bool ready() { return heightsSet() && calibrated(0) && calibrated(1); }

// ============================ MOTORS ==========================
bool write(int i, float u) {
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
bool glide(const int *list, const float *to, int n, bool safe = false) {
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
  }
  return true;
}

bool moveProbes(bool down, bool safe = false) {
  if (!heightsSet() || !on[L_LIFT] || !on[R_LIFT]) { lastError = "set the probe heights first"; return false; }
  const int l[2] = { L_LIFT, R_LIFT };
  const uint16_t *h = down ? sv.down : sv.up;
  const float to[2] = { (float)h[0], (float)h[1] };
  if (down) probesDown = true;
  if (!glide(l, to, 2, safe)) return false;
  probesDown = down;
  return true;
}

// Pulses for one arm. false = out of reach or past a motor limit
bool armPulses(int arm, Pt t, float out[2]) {
  float j[2];
  if (!armJoints(t, j)) return false;
  for (int m = 0; m < 2; m++) {
    out[m] = sv.a[arm * 2 + m] + sv.b[arm * 2 + m] * j[m];
    if (!(out[m] >= US_LO[arm * 2 + m] && out[m] <= US_HI[arm * 2 + m])) return false;
  }
  return true;
}

// Both tips along straight lines, slow at both ends. Positions in each arm's own view.
bool slideTips(Pt l, Pt r) {
  if (probesDown) { lastError = "the probes must be up"; return false; }
  const Pt from[2] = { tip[0], tip[1] }, to[2] = { l, r };
  float len = max(dist(from[0], l), dist(from[1], r));
  int n = max(1, (int)ceilf(len * 1.5f / TIP_SPEED * 1000 / TICK_MS));   // 1.5: the middle of the move is faster
  float p[4];
  for (int i = 0; i <= n; i++) {   // look at the whole way before moving
    float u = (float)i / n;
    for (int k = 0; k < 2; k++)
      if (!armPulses(k, { from[k].x + (to[k].x - from[k].x) * u, from[k].y + (to[k].y - from[k].y) * u }, p + 2 * k)) { lastError = "an arm cannot reach this"; return false; }
  }
  const int list[4] = { L_STEER, L_SECOND, R_STEER, R_SECOND };
  for (int i = 1; i <= n; i++) {
    float u = (float)i / n;
    u = u * u * (3 - 2 * u);
    Pt now[2];
    for (int k = 0; k < 2; k++) {
      now[k] = { from[k].x + (to[k].x - from[k].x) * u, from[k].y + (to[k].y - from[k].y) * u };
      armPulses(k, now[k], p + 2 * k);
    }
    for (int m = 0; m < 4; m++) if (!write(list[m], us[list[m]] + constrain(p[m] - us[list[m]], -2 * US_PER_TICK, 2 * US_PER_TICK))) return false;
    tip[0] = now[0];
    tip[1] = now[1];
    if (!waitMs(TICK_MS)) return false;
  }
  return glide(list, p, 4);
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

bool clampPulse(int k, float shift, float &u) {
  shift += sv.clampTrim[k];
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
  return high >= 8;
}

bool runOne(Test &t) {   // false = stopped or failed
  Pt l, r;
  const char *why = choosePads(pads[t.a].p, pads[t.b].p, l, r);
  if (why) { t.result = TEST_SKIPPED; t.reason = why; return true; }
  if (!moveProbes(false) || !goTo(l, r) || !waitMs(SETTLE_MS) || !moveProbes(true) || !waitMs(SETTLE_MS)) return false;
  t.connected = touching();
  if (!moveProbes(false)) return false;
  t.result = t.connected == t.expectConnected ? TEST_GOOD : TEST_BAD;   // connected but should not be = short, the other way round = open
  return true;
}

void runJob() {
  bool ok = true;
  switch (job) {
    case J_ARMS_ON: {   // lifts first, then one arm motor after the other
      probesDown = false;
      for (int k = 0; k < 2 && ok; k++) ok = write(L_LIFT + k, sv.up[k]) && waitMs(400);
      for (int k = 0; k < 2 && ok; k++) {
        float p[2];
        tip[k] = PARK;
        ok = armPulses(k, PARK, p);
        if (!ok) lastError = "parking place is past a motor limit";
        for (int m = 0; m < 2 && ok; m++) ok = write(k * 2 + m, p[m]) && waitMs(400);
      }
      armsOn = ok;
      if (!ok) for (int i = 0; i < CLAMP_LEFT; i++) off(i);
      break;
    }
    case J_PARK: ok = moveProbes(false) && goTo(PARK, flip(PARK)); break;
    case J_JOG: {
      Pt to[2] = { tip[0], tip[1] };
      float s = argSide ? -1 : 1;
      to[argSide].x += s * argX;
      to[argSide].y += s * argY;
      ok = slideTips(to[0], to[1]);
      break;
    }
    case J_CROSS: {   // the other arm stays parked
      ok = moveProbes(false) && goTo(PARK, flip(PARK));
      if (ok) ok = argSide ? slideTips(PARK, CROSS[argN]) : slideTips(CROSS[argN], PARK);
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
      clampState = "moving"; clampStop = false;
      float s[4];
      clampTargets(CLAMP_OPEN, s);
      ok = moveClamp(s, 15, US_PER_TICK);
      clampState = ok ? "open" : "unknown";
      break;
    }
    case J_CLAMP_CLOSE: {   // slowly, as long as the button is held: front and back pads to the board, then the side pads, then all press 1 mm
      clampState = "moving";
      float s[4];
      clampTargets(0, s);
      ok = moveClamp(s, 12, 3);
      if (ok && clampReached) ok = moveClamp(s, 3, 3);
      bool touched = ok && clampReached;
      if (touched) {
        for (int k = 0; k < 4; k++) s[k] = max(clampShift(k < 2 ? clampW : clampH, -1), -CLAMP_MAX - sv.clampTrim[k]);
        ok = moveClamp(s, 15, 3);
      }
      clampState = !ok ? "unknown" : touched ? "closed" : "half closed";
      break;
    }
    case J_OVER: ok = moveProbes(false) && goTo(argL, argR); break;
    case J_TEST:
      for (size_t i = 0; ok && i < tests.size(); i++) {
        current = i;
        ok = runOne(tests[i]);
        if (ok) doneCount = i + 1;
      }
      current = -1;
      if (ok) ok = goTo(PARK, flip(PARK));
      break;
    default: break;
  }
  if (!ok && !cut && probesDown) moveProbes(false, true);   // never leave the tips on the board after a stop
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
  for (int k = 0; k < 4; k++) d["trim"][k] = sv.clampTrim[k];
  for (int k = 0; k < 2; k++) {
    d["up"][k] = sv.up[k] > 0;
    d["down"][k] = sv.down[k] > 0;
    d["liftOn"][k] = on[L_LIFT + k];
    d["tip"][k][0] = k ? -tip[k].x : tip[k].x;
    d["tip"][k][1] = k ? -tip[k].y : tip[k].y;
    d["fit"][k] = fitErr[k];
    d["calibrated"][k] = calibrated(k);
    for (int i = 0; i < CROSSES; i++) d["cross"][k][i] = sv.crossUs[k][i][0] > 0;
  }
  for (int i = 0; i < MOTORS; i++) d["us"][i] = on[i] ? (int)lroundf(us[i]) : 0;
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

bool boardOk(float b) { return b >= 60 && b <= 160; }

// {"w":150,"h":100,"turn":0,"all":0,"pads":[[x,y,net],...]} from the front left corner of the board as drawn. Nothing moves.
// turn = 1: the board now lies a quarter turn to the left, so the clamp holds it h wide and w deep. It stays in the middle.
// With "tests":[[a,b,1],...] (pad numbers, 1 = connected) these are used instead of the automatic list.
void cmdLoad(JsonDocument &m) {
  float w = m["w"] | 0.0f, h = m["h"] | 0.0f;
  int turn = m["turn"] | 0;
  if (!boardOk(w) || !boardOk(h)) return fail("the board must be 60 to 160 mm each way");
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
  } else if (!makePlan(list, turn, (m["all"] | 0) ? 0 : NEAR_MM, MAX_TESTS, made, plan)) return fail("more than 1500 tests: choose nearby nets only");
  if (turn) for (Pad &p : list) p.p = quarterTurn(p.p);
  pads.swap(list);
  tests.swap(made);
  padW = turn ? h : w;
  padH = turn ? w : h;
  doneCount = 0;
  JsonDocument d;
  d["ok"] = true;
  d["opens"] = plan.opens;
  d["shorts"] = plan.shorts;
  d["opensLeft"] = plan.opensLeft;
  d["shortsLeft"] = plan.shortsLeft;
  reply(200, d);
}

void cmdTest() {
  if (!ready()) return fail("finish the set-up first");
  if (!armsOn) return fail("switch the arms on first");
  if (strcmp(clampState, "closed")) return fail("close the clamp first");
  if (tests.empty()) return fail("read a board first");
  if (fabsf(clampW - padW) > 1.5f || fabsf(clampH - padH) > 1.5f) return fail("the clamp is set for another board size");
  doneCount = 0;
  start(J_TEST);
}

void saveCross() {
  if (!armsOn) return fail("switch the arms on first");
  float cu[CROSSES][2], a[2], b[2];
  memcpy(cu, sv.crossUs[argSide], sizeof(cu));
  for (int m = 0; m < 2; m++) cu[argN][m] = us[argSide * 2 + m];
  float e = refit(argSide, cu, a, b);
  if (e < 0) return fail("this does not fit the other crosses: is the tip above the right cross?");
  memcpy(sv.crossUs[argSide], cu, sizeof(cu));
  for (int m = 0; m < 2; m++) { sv.a[argSide * 2 + m] = a[m]; sv.b[argSide * 2 + m] = b[m]; }
  fitErr[argSide] = e;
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
  if (c == "test") return cmdTest();
  if (c == "centre") {   // for fitting the parts: one motor on, all others off
    if (argN < 0 || argN >= MOTORS) return fail("no such motor");
    allOff();
    return start(J_CENTRE);
  }
  if (c == "armdir" || c == "clearcross") {
    if (armsOn) return fail("switch the motors off first");
    if (c == "armdir") sv.armDir = -sv.armDir;
    for (int k = 0; k < 2; k++) if (c == "armdir" || k == argSide) { memset(sv.crossUs[k], 0, sizeof(sv.crossUs[k])); fitErr[k] = refitSaved(k); }
    saveAll();
    return fine();
  }
  if (c == "clampdir" || c == "trim") {
    for (int k : CLAMPS) if (on[k]) return fail("switch the motors off first");
    int pad = m["pad"] | -1;
    if (c == "clampdir") sv.clampDir = -sv.clampDir;
    else if (pad < 0 || pad > 3) return fail("no such pad");
    else if (!(fabsf(sv.clampTrim[pad] + argX) <= 4)) return fail("at most 4 mm: fit the gear one tooth further instead");
    else sv.clampTrim[pad] += argX;
    saveAll();
    return fine();
  }
  if (c == "open" || c == "close") {
    float w = m["w"] | 0.0f, h = m["h"] | 0.0f;
    if (!boardOk(w) || !boardOk(h)) return fail("the board must be 60 to 160 mm each way");
    if (c == "close" && !clampSet()) return fail("open the clamp first");
    if (c == "close" && (w != clampW || h != clampH)) return fail("open the clamp for this board size first");
    if (probesDown) return fail(armsOn ? "raise the probes first" : "the probes may still be down: switch the arms on first, that raises them");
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
    saveAll();
    return fine();
  }
  if (c == "armson") {
    if (armsOn) return fine();
    if (!heightsSet()) return fail("set the probe heights first");
    return start(J_ARMS_ON);
  }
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
    float s = argSide ? -1 : 1;
    Pt to = { tip[argSide].x + s * argX, tip[argSide].y + s * argY };
    if (fabsf(to.x) > REACH + 10 || fabsf(to.y) > REACH + 10 || fromLine(to) < 0) return fail("end of this arm's area");
    return start(J_JOG);
  }
  if (!ready()) return fail("finish the set-up first");
  if (c == "probes") return start(J_PROBES);
  if (c == "touch") { JsonDocument d; d["connected"] = touching(); return reply(200, d); }
  if (c == "over") {   // only above the pads of test n
    if (argN < 0 || argN >= (int)tests.size()) return fail("no such test");
    const char *why = choosePads(pads[tests[argN].a].p, pads[tests[argN].b].p, argL, argR);
    if (why) return fail(why);
    return start(J_OVER);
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
  else if (path == "/hello") { JsonDocument d; d["tester"] = "Bare Board Tester V2"; d["version"] = 2; reply(200, d); }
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
  Serial.setRxBufferSize(16384);   // a whole board comes in one line
  Serial.begin(115200);

  prefs.begin("v2tester", false);
  if (prefs.getBytesLength("v2") != sizeof(sv) || prefs.getBytes("v2", &sv, sizeof(sv)) != sizeof(sv) || sv.version != 2) defaults();
  for (int k = 0; k < 2; k++) fitErr[k] = refitSaved(k);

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

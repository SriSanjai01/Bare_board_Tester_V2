// Every wire of the Bare Board Tester V2, once. The texts, the breadboard plan and the 3D view are all made from this list;
// the check program compares it with the firmware pins and with the wiring board (KiCad).
//
// Ends of a wire:  E:<name printed on the ESP32>   B:<breadboard hole>   L:<breadboard line>   S:<GPIO>:<sig + ->  servo plug
//                  A:<channel>:<pin> angle sensor   T:<L R>:<leg> touch sensor   N:<L R> needle   P:<+ -> motor supply   M:<+ -> screw strip   C:<+ -> capacitor
const WIRING = (() => {
  const COL = { red: '#d93636', black: '#23272e', orange: '#f08a1d', yellow: '#e8b400', green: '#2e9e4f', teal: '#0a9aa0', purple: '#9440c0', blue: '#2f74e0', pink: '#e0508a', white: '#d9dde3', res: '#d9b98a' };
  const LINES = { '3V3': 'lower red line (3.3 V)', '0V': 'lower blue line (GND)', '5V': 'upper red line (5 V of the ESP32)', '0Vu': 'upper blue line (GND)' };
  // the TCA9548A board: lower row in row d from column 3 on; its upper row falls into row h (narrow board) or i (wide board)
  const TCA = { row: 'd', col: 3, low: ['VIN', 'GND', 'SDA', 'SCL', 'RST', 'A0', 'A1', 'A2', 'SD0', 'SC0', 'SD1', 'SC1'], up: ['SC7', 'SD7', 'SC6', 'SD6', 'SC5', 'SD5', 'SC4', 'SD4', 'SC3', 'SD3', 'SC2', 'SD2'] };
  const SERVOS = [   // GPIO, name printed on the ESP32, what it moves, type, part in the 3D model
    [16, 'RX2', 'Left arm, front motor', 'MG995', 'Left steering MG995'], [17, 'TX2', 'Left arm, back motor', 'MG995', 'Left second MG995'],
    [18, 'D18', 'Right arm, back motor', 'MG995', 'Right steering MG995'], [19, 'D19', 'Right arm, front motor', 'MG995', 'Right second MG995'],
    [21, 'D21', 'Left probe lift', 'MG90S', 'Left lift MG90S'], [22, 'D22', 'Right probe lift', 'MG90S', 'Right lift MG90S'],
    [25, 'D25', 'Clamp, left pad', 'MG90S', 'Left side clamp MG90S'], [26, 'D26', 'Clamp, right pad', 'MG90S', 'Right side clamp MG90S'],
    [27, 'D27', 'Clamp, front pad', 'MG90S', 'Left front clamp MG90S'], [13, 'D13', 'Clamp, back pad', 'MG90S', 'Right front clamp MG90S']];
  const ANGLES = [   // channel of the TCA9548A, crank, holes of SDx and SCx, part in the 3D model
    [0, 'Left arm, front crank', 'a11', 'a12', 'Left steering angle sensor AS5600', 16], [1, 'Left arm, back crank', 'a13', 'a14', 'Left second angle sensor AS5600', 17],
    [2, 'Right arm, back crank', 'j14', 'j13', 'Right steering angle sensor AS5600', 18], [3, 'Right arm, front crank', 'j12', 'j11', 'Right second angle sensor AS5600', 19]];
  const PARTS = [];
  const part = (id, kind, title, sub, model, tip, steps) => PARTS.push({ id, kind, title, sub, model, tip, steps: steps.map(([a, b, color, group, extra]) => ({ a, b, color, group, ...extra })) });

  part('base', '1. Breadboard', 'Breadboard and TCA9548A board', 'the two lines, 3.3 V, 5 V, GND, SDA, SCL', 'BREADBOARD',
    'Push the TCA9548A board in first: across the gap, VIN in hole d3, its other row falls into row h or i. Compare the names on your board with the plan: if they are in another order, follow the names.', [
    ['E:3V3', 'L:3V3', 'orange', 'i2c'], ['E:GND', 'L:0V', 'black', 'i2c'], ['E:VIN', 'L:5V', 'pink', 'i2c'], ['L:0V', 'L:0Vu', 'black', 'i2c'],
    ['L:3V3', 'B:a3', 'orange', 'i2c', { pin: 'VIN' }], ['L:0V', 'B:a4', 'black', 'i2c', { pin: 'GND' }], ['E:D23', 'B:a5', 'green', 'i2c', { pin: 'SDA' }], ['E:D4', 'B:a6', 'teal', 'i2c', { pin: 'SCL' }],
    ['L:0V', 'B:a8', 'black', 'i2c', { pin: 'A0' }], ['L:0V', 'B:a9', 'black', 'i2c', { pin: 'A1' }], ['L:0V', 'B:a10', 'black', 'i2c', { pin: 'A2' }]]);
  part('supply', '2. Motor supply', '5 V supply, screw strips, capacitor', 'and the common ground', 'PSU',
    'Mains cord unplugged. Thick wire here (18 AWG). The mains side of the supply carries 230 V: let someone trained connect and cover it. Capacitor: the long leg is +, the stripe marks −.', [
    ['P:+', 'M:+', 'red', 'power'], ['P:-', 'M:-', 'black', 'power'], ['C:+', 'M:+', 'red', 'power'], ['C:-', 'M:-', 'black', 'power'], ['M:-', 'L:0V', 'black', 'power']]);
  for (const [g, pin, what, type, model] of SERVOS) part('servo' + g, '3. Motors', what, `${type} servo, signal on ${pin}${pin[0] === 'D' ? '' : ' (GPIO' + g + ')'}`, model,
    'The plug has 3 wires: orange = signal, red = +5 V, brown = GND. Red and brown go to the screw strips, never to the breadboard or the ESP32.', [
    [`E:${pin}`, `S:${g}:sig`, 'yellow', 'signal'], ['M:+', `S:${g}:+`, 'red', 'power'], ['M:-', `S:${g}:-`, 'black', 'power']]);
  for (const [c, what, sda, scl, model] of ANGLES) part('angle' + c, '4. Angle sensors', what, `AS5600 on channel ${c}`, model,
    'Solder the wires on the side without the chip. VCC gets 5 V (this white board is a 5 V board), so the upper red line, not the lower one. OUT and GPO stay free.', [
    [`A:${c}:VCC`, 'L:5V', 'pink', 'angle'], [`A:${c}:GND`, 'L:0Vu', 'black', 'angle'], [`A:${c}:DIR`, `A:${c}:GND`, 'black', 'angle'], [`A:${c}:SDA`, 'B:' + sda, 'green', 'angle', { pin: 'SD' + c }], [`A:${c}:SCL`, 'B:' + scl, 'teal', 'angle', { pin: 'SC' + c }]]);
  for (const [k, what, pin, x, y, model] of [['L', 'Left', 'D34', 17, 19, 'Left touch sensor ITR9608'], ['R', 'Right', 'D35', 21, 23, 'Right touch sensor ITR9608']]) part('touch' + k, '5. Touch sensors', `${what} touch sensor`, `ITR9608, signal on ${pin}`, model,
    'The ITR9608 has 4 legs: A and K are its lamp, C and E its eye. Check the marks on the part before you solder. The 10 kohm resistor is needed: this ESP32 pin has none inside.', [
    ['L:3V3', `B:a${x}`, 'res', 'touch', { res: '100 ohm' }], [`B:c${x}`, `T:${k}:A`, 'orange', 'touch'], ['L:3V3', `B:a${y}`, 'res', 'touch', { res: '10 kohm' }], [`E:${pin}`, `B:c${y}`, 'blue', 'touch'], [`B:e${y}`, `T:${k}:C`, 'blue', 'touch'], ['L:0V', `T:${k}:K+E`, 'black', 'touch']]);
  for (const [k, what, pin, x, model] of [['L', 'Left', 'D32', 26, 'Left spring probe'], ['R', 'Right', 'D33', 28, 'Right spring probe']]) part('probe' + k, '6. Probes', `${what} probe`, `needle wire on ${pin}`, model,
    'Use thin, soft wire: the probe moves up and down. Solder it to the end of the needle holder.', [
    [`E:${pin}`, `B:a${x}`, 'purple', 'probe'], [`B:d${x}`, `B:g${x}`, 'res', 'probe', { res: '1 kohm' }], [`B:j${x}`, `N:${k}`, 'purple', 'probe']]);

  // the same machine with the printed circuit board: one cable for each plug
  const CABLES = [['J19', 'Motor supply', '5 V, about 10 A: + to +5V, − to GND. Tighten both screws and pull on the wires', 'PSU', 'power', 'red'],
    ...SERVOS.map(([g, , what, type, model], i) => ['J' + (i + 1), what, `${type}: orange on S, brown on −`, model, 'signal', 'yellow']),
    ...ANGLES.map(([c, what, , , model]) => ['J' + (11 + c), `Angle sensor ${c}, ${what.toLowerCase()}`, 'AS5600: GND, 5V (VCC), SDA, SCL; join DIR to GND on the sensor', model, 'angle', 'green']),
    ['J15', 'Left touch sensor', 'ITR9608: GND (K and E), LED (A), OUT (C)', 'Left touch sensor ITR9608', 'touch', 'blue'], ['J16', 'Right touch sensor', 'ITR9608: GND (K and E), LED (A), OUT (C)', 'Right touch sensor ITR9608', 'touch', 'blue'],
    ['J17', 'Left probe', 'either pin', 'Left spring probe', 'probe', 'purple'], ['J18', 'Right probe', 'either pin', 'Right spring probe', 'probe', 'purple']]
    .map(([ref, title, how, model, group, color]) => ({ ref, title, how, model, group, color }));

  const GROUPS = { power: 'Motor supply, 5 V', signal: 'Motor signals', i2c: 'ESP32, lines and TCA9548A', angle: 'Angle sensors', touch: 'Touch sensors', probe: 'Probes' };
  const servo = g => SERVOS.find(s => s[0] === +g), angle = c => ANGLES[+c][1], side = k => (k === 'L' ? 'left' : 'right');
  // an end of a wire in words
  function name(e) {
    const [t, x, y] = e.split(':');
    switch (t) {
      case 'E': { const s = SERVOS.find(s => s[1] === x); return `ESP32 pin ${x}${s && x[0] !== 'D' ? ` (GPIO${s[0]})` : ''}`; }
      case 'B': return `hole ${x}`;
      case 'L': return LINES[x];
      case 'S': return `${servo(x)[2].toLowerCase()}, ${{ sig: 'orange wire (signal)', '+': 'red wire (+)', '-': 'brown wire (−)' }[y]}`;
      case 'A': return `angle sensor ${x} (${angle(x).toLowerCase()}), ${y}`;
      case 'T': return `${side(x)} touch sensor, ${y === 'K+E' ? 'legs K and E' : 'leg ' + y}`;
      case 'N': return `${side(x)} needle holder`;
      case 'P': return `5 V supply, ${x === '+' ? '+V' : '−V'}`;
      case 'M': return x === '+' ? '+5 V screw strip' : 'GND screw strip';
      case 'C': return `capacitor 1000 uF, ${x === '+' ? '+ (long leg)' : '− (stripe)'}`;
    }
  }
  const text = s => (s.res ? `Resistor ${s.res}: from the ${name(s.a)} to ${name(s.b)}`.replace('from the hole', 'from hole') : `${name(s.a)} → ${name(s.b)}`) + (s.pin ? ` (${s.pin} of the TCA9548A)` : '');
  return { COL, LINES, TCA, SERVOS, ANGLES, PARTS, CABLES, GROUPS, name, text };
})();
if (typeof module !== 'undefined') module.exports = WIRING;

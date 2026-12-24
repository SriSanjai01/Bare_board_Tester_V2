// How the Bare Board Tester V2 goes together: every step, every part and the way it moves in.
// The page plays this list. The CAD check pushes the real parts along the same paths, so what you see is what fits.
// Ways are in millimetres for the left half of the machine (x to the right, y to the back, z up), from the start to the seat.
// The right half is the left half turned by 180 degrees, so its ways are turned too.
const ASSEMBLY = (() => {
  const A = 43.384 * Math.PI / 180, c = Math.cos(A), s = Math.sin(A);
  const along = (d, z = 0) => [d * c, d * s, z], across = d => [d * s, -d * c, 0];   // probe head: along the arm towards the needle, across it towards the lift motor
  const arms = n => [`steering ${n}`, `second ${n}`], pads = n => [`side ${n}`, `front ${n}`];
  const up = z => [[0, 0, z]];                                                        // comes straight from above (or from below, if negative)
  const move = (p, from, more) => ({ p: [].concat(p), from, ...more });
  // the arm with the probe head is held aside until the second arm is in place: it turns round its elbow bolt
  const ASIDE = { pivot: 'steering elbow screw', deg: -25 };
  const HEAD = ['head frame', 'slider', 'probe collar', 'probe flag', 'touch sensor ITR9608', 'spring probe', 'lift pinion', 'lift horn', 'lift MG90S'];
  const ARM = ['steering follower', 'steering elbow bearing 1', 'steering elbow bearing 2'];
  const DRIVE = arms('drive bracket').concat(arms('MG995'), arms('motor staple 1'), arms('motor staple 2'), arms('staple pin 1'), arms('staple pin 2'));
  const CENTRE = 'Centre the motor first: <a href="../#dashboard" target="_top">dashboard</a>, Set-up, “Fit the parts”, “Centre this motor”. The page also says which way the part must point.';

  const STEPS = [
    { ch: 'Base', id: 'decks', title: 'Join the four decks', flip: 1, whole: 1, look: [.35, -1, .95],
      text: 'Work upside down. Lay the two decks with slots face down on the table. Press the puzzle tabs of the plain decks straight down into their pockets.',
      base: ['deck with slot'],
      phases: [{ say: 'Plain decks into the decks with slots', into: ['deck with slot'], moves: [move('deck plain', up(-70))] }] },
    { ch: 'Base', id: 'walls', title: 'Push in the eight walls', flip: 1, whole: 1, look: [-.5, -1, .8],
      text: 'Push each wall down until it stops. The walls also lock into each other, at the corners and in the middle of each side. Any order works.',
      phases: [
        { say: 'Front side walls', into: ['deck with slot'], moves: [move('front side wall', up(-105))] },
        { say: 'Back side walls', into: ['deck plain', 'front side wall'], moves: [move('back side wall', up(-105))] },
        { say: 'Long end walls', into: ['deck plain', 'back side wall'], moves: [move('long end wall', up(-105))] },
        { say: 'Short end walls', into: ['deck with slot', 'front side wall', 'long end wall'], moves: [move('short end wall', up(-105))] }] },
    { ch: 'Base', id: 'wedges', title: 'Tighten the walls with wedges', flip: 1, whole: 1, look: [-.35, -.75, 1.25],
      text: 'Push one wedge behind each wall, thick end out, until it is tight. All 12 wedges of the machine are the same part: 8 go here, 4 behind the motor brackets.',
      phases: [{ say: 'A wedge behind every wall', into: ['front side wall', 'back side wall', 'short end wall', 'long end wall'],
        moves: [move(['front side wall wedge', 'back side wall wedge', 'short end wall wedge', 'long end wall wedge'], up(-55))] }] },
    { ch: 'Base', id: 'turn', title: 'Turn the base over', whole: 1, look: [-.62, -1, .72],
      text: 'The base is finished. Turn it over, so that the slots are on top.',
      phases: [{ say: 'Turn it over', turn: 1, into: [], moves: [] }] },

    { ch: 'Clamp', id: 'racks', title: 'Racks into the slots', look: [-.45, -.75, -.8],
      text: 'Push each rack up through its slot from below and hold it there. The pad of the next step keeps it in.',
      note: 'Two kinds: <b>clamp_rack</b> for the left and right slots, <b>clamp_rack_mirror</b> for the front and back slots.',
      phases: [{ say: 'Racks up through the slots', into: ['deck with slot'], moves: [move(pads('clamp rack'), up(-60))] }] },
    { ch: 'Clamp', id: 'pads', title: 'Pads onto the racks', look: [-.75, -.75, .85],
      text: 'Slide each pad onto the head of its rack, from the middle of the machine outwards, until the two pin holes are in line. Then press the pin in from above.',
      note: 'Mirror pads go to the front and back. For boards smaller than 100 mm use the small pads, below 60 mm the extra small pads (an extra print): they fit in the same way.',
      phases: [
        { say: 'Left and right pads slide onto their racks', into: ['side clamp rack'], moves: [move('side large pad', [[40, 0, 0]])] },
        { say: 'Front and back pads (mirrored)', into: ['front clamp rack'], moves: [move('front large pad', [[0, 40, 0]])] },
        { say: 'Pins from above', into: pads('large pad'), moves: [move(pads('pad pin'), up(32))] }] },
    { ch: 'Clamp', id: 'clampmotor', title: 'Clamp motor on its plate', table: 'Left side', make: 4, kinds: ['Left and right', 'Front and back'], look: [-.7, -1, .75],
      text: 'On the table. Push the MG90S up through the plate and fix it with its two small screws. Put the trimmed horn on, then the gear. <b>For the front and the back turn the plate over first:</b> these two are mirror images.',
      note: CENTRE + ' Trim the horn to 18 mm from tip to tip.', extra: [[8, 'Small screws, from the bag of the MG90S']],
      base: ['side clamp servo plate'],
      phases: [
        { say: 'Motor up into the plate', into: ['side clamp servo plate'], moves: [move('side clamp MG90S', up(-50))] },
        { say: 'Horn onto the motor', into: ['side clamp MG90S'], moves: [move('side clamp horn', up(26))] },
        { say: 'Gear onto the horn', into: ['side clamp horn'], moves: [move('side clamp pinion', up(26))] }] },
    { ch: 'Clamp', id: 'clampin', title: 'Clamp motors under the deck', look: [.35, -.75, -.95],
      text: 'From below: lift each plate between its two rails and slide it towards the rack until it stops. Then push the pin in from the side. First left and right, then front and back.',
      note: 'The gear must meet the rack while the pad stands in the right place. Hold the pad where the dashboard page says: 133 mm between two large pads, or 93 mm between two small ones.',
      phases: [
        { say: 'Left and right motors: up, then to the rack', into: ['deck with slot'], moves: [move(['side clamp servo plate', 'side clamp MG90S', 'side clamp horn', 'side clamp pinion'], [[0, -34, -45], [0, -34, 0]])] },
        { say: 'Their pins, from the side', into: ['side clamp servo plate'], moves: [move('side clamp plate pin', [[30, 0, 0]])] },
        { say: 'Front and back motors: up, then to the rack', into: ['deck with slot'], moves: [move(['front clamp servo plate', 'front clamp MG90S', 'front clamp horn', 'front clamp pinion'], [[-34, 0, -45], [-34, 0, 0]])] },
        { say: 'Their pins, from the side', into: ['front clamp servo plate'], moves: [move('front clamp plate pin', [[0, 30, 0]])] }] },

    { ch: 'Arms', id: 'armmotor', title: 'Big motor into its bracket', table: 'Left steering', make: 4, kinds: ['Bracket B', 'Bracket A'], look: [.5, -1, .7],
      text: 'On the table. Lower the MG995 into the bracket, its shaft in line with the pocket at the outer end. Press a staple over each of its two ears. Then push a pin through both legs of each staple, under the shelf.',
      note: 'Do this before the bracket goes into the base: afterwards you cannot reach the pins. Turn the flat side of the pin head towards the bracket.',
      base: ['steering drive bracket'],
      phases: [
        { say: 'Motor down into the bracket', into: ['steering drive bracket'], moves: [move('steering MG995', up(62))] },
        { say: 'Staples over the ears', into: ['steering drive bracket', 'steering MG995'], moves: [move(['steering motor staple 1', 'steering motor staple 2'], up(34))] },
        { say: 'Pins through the staples, seen from below', look: [.5, -.12, -.87], into: ['steering motor staple 1', 'steering motor staple 2'], moves: [move(['steering staple pin 1', 'steering staple pin 2'], [[42, 0, 0]])] }] },
    { ch: 'Arms', id: 'brackets', title: 'Brackets into the base', look: [-1, -.8, .75],
      text: 'Slide each bracket down the two grooves in the wall until it stops. Then tap a wedge in behind it until it is tight.',
      note: 'Bracket B goes to the front left and back right corner, bracket A to the other two. They are mirror images, and the wrong one slides in too, so look twice. Right: the pocket for the bridge, at the outer end, is nearer to the middle of the machine.',
      phases: [
        { say: 'Brackets slide down the grooves', into: ['front side wall', 'back side wall'], moves: [move(DRIVE, up(95))] },
        { say: 'A wedge behind each bracket', into: arms('drive bracket'), moves: [move(arms('bracket wedge'), up(48))] }] },
    { ch: 'Arms', id: 'magnets', title: 'Magnet into the crank', table: 'Left steering', make: 4, kinds: ['Steering crank', 'Second crank'], look: [-.8, -1, .8],
      text: 'On the table. Glue the small round magnet of the angle sensor into the hole on top of each crank. How it is turned does not matter: the tester learns it.',
      base: ['steering crank'],
      phases: [{ say: 'Magnet into the top of the crank', into: ['steering crank'], moves: [move('steering sensor magnet', up(28))] }] },
    { ch: 'Arms', id: 'cranks', title: 'Horns and cranks', look: [-1, -.75, .7],
      text: 'Screw the horn onto the motor. Then push the crank down onto the horn: the horn drops into its shape under the crank and turns it.',
      note: CENTRE + ' Keep one long arm of the horn and trim the others to 11 mm from the centre.', extra: [[4, 'Horn screws, from the bag of the MG995']],
      phases: [
        { say: 'Horns onto the motors', into: arms('MG995'), moves: [move(arms('horn'), up(30))] },
        { say: 'Cranks onto the horns', into: arms('horn'), moves: [move(arms('crank').concat(arms('sensor magnet')), up(48))] }] },
    { ch: 'Arms', id: 'shoulderbearing', title: 'Bearing into the bridge', table: 'Left steering', make: 4, look: [.6, -1, -.55],
      text: 'On the table. Press a big bearing (608ZZ) into the bridge from below. Six thin ridges hold it.',
      base: ['steering shoulder bridge'],
      phases: [{ say: 'Bearing into the bridge', into: ['steering shoulder bridge'], moves: [move('steering shoulder bearing', up(-32))] }] },
    { ch: 'Arms', id: 'bridges', title: 'Bridges over the cranks', look: [-1, -.7, .6],
      text: 'Lower each bridge: its foot goes into the bracket, its bearing over the top of the crank. Push the pin in from outside.',
      phases: [
        { say: 'Bridge down onto crank and bracket', into: arms('drive bracket').concat(arms('crank')), moves: [move(arms('shoulder bridge').concat(arms('shoulder bearing')), up(55))] },
        { say: 'Pins from outside', into: arms('shoulder bridge'), moves: [move(arms('bridge pin'), [[-32, 0, 0]])] }] },
    { ch: 'Arms', id: 'anglesensors', title: 'Angle sensors on top', look: [-.8, -.8, 1.1],
      text: 'Drop each AS5600 board into the pocket on top of its bridge, <b>chip side down</b>: the four pegs go through its corner holes. Put a drop of hot glue on each peg. The cable leaves through the notch.',
      note: 'First solder its five wires (VCC, GND, SDA, SCL, DIR) on the side without the chip, and cut the tails on the chip side to 1.5 mm.',
      phases: [{ say: 'Sensor boards into their pockets', into: arms('shoulder bridge'), moves: [move(arms('angle sensor AS5600'), up(30))] }] },
    { ch: 'Arms', id: 'followerbearings', title: 'Bearings into the followers', table: 'Left', make: 2, look: [-.3, -1, .9],
      text: 'On the table. Press two big bearings (608ZZ) into the elbow end of each follower, one from each side. The second follower also gets two small bearings (625ZZ) at its other end.',
      base: arms('follower'),
      phases: [
        { say: 'Big bearings into the elbows', into: arms('follower'), moves: [move(arms('elbow bearing 1'), up(-34)), move(arms('elbow bearing 2'), up(34))] },
        { say: 'Small bearings into the second follower', into: ['second follower'], moves: [move('wrist bearing 1', up(-34)), move('wrist bearing 2', up(34))] }] },
    { ch: 'Arms', id: 'elbows', title: 'Followers onto the cranks', look: [-1, -.25, .8],
      text: 'Push the M8 bolt up through the crank. Put the follower on the bolt and turn the nut on. Tighten it only so far that the elbow still turns freely, without play.',
      note: 'The bolt comes from below: turn the crank so that its end is outside the base.',
      phases: [
        { say: 'M8 bolts up through the cranks', into: arms('crank'), moves: [move(arms('elbow screw'), up(-62))] },
        { say: 'Followers down onto the bolts', into: arms('elbow screw'), moves: [move(ARM.concat('second follower', 'second elbow bearing 1', 'second elbow bearing 2', 'wrist bearing 1', 'wrist bearing 2'), up(50))] },
        { say: 'Nuts on top', into: arms('elbow screw'), moves: [move(arms('elbow nut'), up(30))] }] },

    { ch: 'Probe heads', id: 'needle', title: 'Needle and touch sensor into the slider', table: 'Left', make: 2, look: [.95, -.35, .55],
      text: 'On the table. Hold the collar with the small spring on top of it in the window of the slider. Push the needle holder down through both and glue the collar to it, 18 mm above the lower end of the holder. Glue the flag on top.',
      note: 'Push the ITR9608 in, slot down, until the flag just stays out of its light beam while the needle hangs free. Then glue it. The spring is not drawn.', extra: [[2, 'Small spring, 3 to 5 mm across, 6 mm long']],
      base: ['slider'],
      phases: [
        { say: 'Collar (and spring) into the window', into: ['slider'], moves: [move('probe collar', [along(24)])] },
        { say: 'Needle in its holder, from above', into: ['slider', 'probe collar'], moves: [move('spring probe', up(46))] },
        { say: 'Flag on top of the holder', into: ['spring probe'], moves: [move('probe flag', up(30))] },
        { say: 'Touch sensor from above', into: ['slider'], moves: [move('touch sensor ITR9608', up(34))] }] },
    { ch: 'Probe heads', id: 'head', title: 'Slider, gear and lift motor into the head', table: 'Left', make: 2, look: [-.35, -1, .55],
      text: 'On the table. Push the slider up into the guide from below. Put the gear in through the window behind it. Then push the MG90S with its horn in from the side and fix it with its two small screws.',
      note: CENTRE + ' Trim the horn to 10 mm. Hold the slider about 6 mm below its top position when the gear goes in.', extra: [[4, 'Small screws, from the bag of the MG90S']],
      base: ['head frame'],
      phases: [
        { say: 'Slider up into the guide', into: ['head frame'], moves: [move(['slider', 'probe collar', 'probe flag', 'touch sensor ITR9608', 'spring probe'], up(-66))] },
        { say: 'Gear through the window', into: ['head frame', 'slider'], moves: [move('lift pinion', [along(-34)])] },
        { say: 'Lift motor with its horn', into: ['head frame', 'lift pinion'], moves: [move(['lift MG90S', 'lift horn'], [across(46)])] }] },
    { ch: 'Probe heads', id: 'headon', title: 'Probe head onto the arm', look: [.35, -1, .7],
      text: 'Hold this arm a little aside. First slide the cap into the groove on top of the follower, then the head into the groove below it. Push the long pin down through all three.',
      phases: [
        { say: 'Cap into the upper groove', into: ['steering follower'], moves: [move('wrist cap', [along(42)])] },
        { say: 'Head into the lower groove', into: ['steering follower'], moves: [move(HEAD, [along(42)])] },
        { say: 'Long pin from above', into: ['wrist cap', 'steering follower', 'head frame'], moves: [move('head pin', up(46))] }] },
    { ch: 'Probe heads', id: 'wrist', title: 'Close the arm at the wrist', look: [.55, -1, .85],
      text: 'Swing the arm with the head in from the side, until the end of the second follower sits between head and cap. Then put the M5 bolt in from above and the nut from below.',
      note: 'Tighten the bolt only so far that the wrist still turns freely, without play.',
      phases: [
        { say: 'Swing the arm in', into: ['second follower'], swing: 1, moves: [move(ARM.concat(HEAD, 'wrist cap', 'head pin'), null)] },
        { say: 'M5 bolt from above', into: ['wrist cap', 'second follower'], moves: [move('wrist screw', up(58))] },
        { say: 'Nut from below', into: ['wrist screw', 'head frame'], moves: [move('wrist nut', up(-24))] }] },

    { ch: 'Finish', id: 'esp32', title: 'ESP32 in its holder', look: [.45, -1, .55], both: 1,
      text: 'Slide the tray down its two grooves in the front wall. Push the ESP32 in from above: USB plug to the left, parts towards the wall, pins towards you. Close it with the clip and the small pin.',
      note: 'Measure your ESP32 before you print the tray: it is made for the 30-pin board, 51.8 × 28.5 mm.',
      phases: [
        { say: 'Tray down the grooves', into: ['short end wall', 'deck with slot'], moves: [move('ESP32 tray', up(62))] },
        { say: 'ESP32 from above', into: ['ESP32 tray'], moves: [move('ESP32 DevKit V1', up(44))] },
        { say: 'Clip on top', into: ['ESP32 tray', 'ESP32 DevKit V1'], moves: [move('ESP32 clip', up(28))] },
        { say: 'Pin from the side', into: ['ESP32 clip'], moves: [move('ESP32 clip pin', [[30, 0, 0]])] }] },
    { ch: 'Finish', id: 'nameplate', title: 'Name plate', look: [.3, -1, .45], both: 1,
      text: 'Slide the name plate down its two grooves in the front wall until it stops.',
      phases: [{ say: 'Name plate down the grooves', into: ['long end wall', 'deck plain'], moves: [move(['Name plate', 'Name plate letters'], up(80))] }] },
    { ch: 'Finish', id: 'board', title: 'Done: put a board in', whole: 1, both: 1, look: [-.62, -1, .8],
      text: 'All parts are in place. With the pads open, slide a board in from the front: over the pads, under the needles. Lay it on the four ledges. The pads then push it to the exact middle.',
      note: 'What comes next: the <a href="../#wiring" target="_top">wiring</a>, then the set-up in the <a href="../#dashboard" target="_top">dashboard</a>.',
      phases: [
        { say: 'Board in from the front, pads open', into: pads('large pad'), open: 1, moves: [move(['Board half of the left probe', 'Board half of the right probe'], [[0, -230, 5], [0, 0, 5]])] },
        { say: 'The pads close and centre it', into: ['Board half of the left probe', 'Board half of the right probe'], moves: [
          move(['side large pad', 'side clamp rack', 'side pad pin'], [[-3, 0, 0]]), move(['front large pad', 'front clamp rack', 'front pad pin'], [[0, -3, 0]]),
          move(['side clamp pinion', 'side clamp horn', 'front clamp pinion', 'front clamp horn'], null, { spin: 3 / 20 * 180 / Math.PI })] }] },
  ];

  // what each part is called, and where it comes from: a print file or the shop
  const print = (label, file) => ({ label, file }), buy = label => ({ label });
  const KINDS = [
    [/deck with slot$/, print('Deck with slots', 'deck_with_slot_x2')], [/deck plain$/, print('Plain deck', 'deck_plain_x2')],
    [/front side wall$/, print('Side wall, front', 'side_wall_front_x2')], [/back side wall$/, print('Side wall, back', 'side_wall_back_x2')],
    [/short end wall$/, print('Short end wall', 'end_wall_short_x2')], [/long end wall$/, print('Long end wall', 'end_wall_long_x2')],
    [/wedge$/, print('Wedge', 'wedge_x12')],
    [/side clamp rack$/, print('Rack', 'clamp_rack_x2')], [/front clamp rack$/, print('Rack, mirrored', 'clamp_rack_mirror_x2')],
    [/side large pad$/, print('Large pad', 'pad_large_100-160mm_x2')], [/front large pad$/, print('Large pad, mirrored', 'pad_large_mirror_100-160mm_x2')],
    [/pad pin$/, print('Pad pin', 'pin_pad_x4')], [/clamp servo plate$/, print('Motor plate', 'clamp_servo_plate_x4')], [/clamp plate pin$/, print('Plate pin', 'pin_clamp_plate_x4')],
    [/clamp pinion$/, print('Clamp gear', 'clamp_pinion_x4')], [/(clamp|lift) MG90S$/, buy('MG90S motor')], [/clamp horn$/, buy('Horn of the MG90S, trimmed to 18 mm')], [/lift horn$/, buy('Horn of the MG90S, trimmed to 10 mm')],
    [/steering drive bracket$/, print('Motor bracket B', 'drive_bracket_B_x2')], [/second drive bracket$/, print('Motor bracket A', 'drive_bracket_A_x2')],
    [/MG995$/, buy('MG995 motor')], [/motor staple \d$/, print('Staple', 'motor_staple_x8')], [/staple pin \d$/, print('Staple pin', 'pin_staple_x8')],
    [/(steering|second) horn$/, buy('Horn of the MG995')], [/steering crank$/, print('Steering crank', 'steering_crank_x2')], [/second crank$/, print('Second crank', 'second_crank_x2')],
    [/sensor magnet$/, buy('Magnet, 6 × 2.5 mm')], [/angle sensor AS5600$/, buy('AS5600 angle sensor')],
    [/shoulder bridge$/, print('Shoulder bridge', 'shoulder_bridge_x4')], [/bridge pin$/, print('Bridge pin', 'pin_bridge_x4')], [/(shoulder|elbow) bearing( \d)?$/, buy('Bearing 608ZZ')],
    [/elbow screw$/, buy('Bolt M8 × 45')], [/elbow nut$/, buy('Nut M8')], [/wrist screw$/, buy('Bolt M5 × 40')], [/wrist nut$/, buy('Nut M5')], [/wrist bearing \d$/, buy('Bearing 625ZZ')],
    [/steering follower$/, print('Steering follower', 'steering_follower_x2')], [/second follower$/, print('Second follower', 'second_follower_x2')],
    [/head frame$/, print('Probe head', 'head_frame_x2')], [/wrist cap$/, print('Wrist cap', 'wrist_cap_x2')], [/slider$/, print('Slider', 'slider_x2')], [/lift pinion$/, print('Lift gear', 'lift_pinion_x2')], [/head pin$/, print('Long pin', 'pin_head_x2')],
    [/probe collar$/, print('Collar', 'probe_collar_x2')], [/probe flag$/, print('Flag', 'probe_flag_x2')], [/spring probe$/, buy('P75 needle in its R75 holder')], [/touch sensor ITR9608$/, buy('ITR9608 slot sensor')],
    [/^ESP32 tray$/, print('ESP32 tray', 'esp32_tray_x1')], [/^ESP32 clip$/, print('ESP32 clip', 'esp32_clip_x1')], [/^ESP32 clip pin$/, print('Clip pin', 'pin_esp32_x1')], [/^ESP32 DevKit V1$/, buy('ESP32 DevKit V1')],
    [/^Name plate/, print('Name plate', 'name_plate_x1')], [/^Board half/, buy('Your bare board')],
  ];
  const kind = name => (KINDS.find(([r]) => r.test(name)) || [0, buy(name)])[1];

  // full part names of a pattern: both halves of the machine, or the one name that has no halves
  const SINGLE = /^(ESP32|Name plate|Board half)/;
  const names = (p, table) => SINGLE.test(p) ? [p] : table ? ['Left ' + p] : ['Left ' + p, 'Right ' + p];
  // four units are made on the table: two of one kind and two of the other (side and front, steering and second)
  const other = p => p.replace(/^steering /, 'second ').replace(/^side /, 'front ');
  // the way of one part as a list of points that ends at [0, 0, 0]
  const way = (from, name) => [...(from || []).map(v => name.startsWith('Right ') ? [-v[0], -v[1], v[2]] : v), [0, 0, 0]];
  // the steps in which the arm with the probe head is held aside: from the moment it goes on until it is swung in
  const first = STEPS.findIndex(q => q.id === 'elbows'), last = STEPS.findIndex(q => q.id === 'wrist');
  const aside = (name, step, phase) => ARM.concat(HEAD, 'wrist cap', 'head pin').some(p => name.endsWith(' ' + p)) && !STEPS[step].table && step >= first && (step < last || (step === last && phase === 0));
  return { STEPS, KINDS, kind, names, other, way, aside, ASIDE, SINGLE };
})();
if (typeof module !== 'undefined') module.exports = ASSEMBLY;

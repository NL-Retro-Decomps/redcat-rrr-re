// Buttons for a touch screen, beside the picture (below it on an upright phone). They send the scan codes of keys
// (dospc_key in dospc.c), so the programs see a keyboard. The menus and the sums take taps on the picture itself.
const Touch = (() => {
  const $ = (id) => document.getElementById(id);
  const stage = $('stage'), typed = $('typed');
  const SCAN = { esc: 0x01, enter: 0x1c, up: 0x48, down: 0x50 };
  // RRRIO.INF +0x50: boost, rocket, left, right, forward, back; what the original has until Bediening changes it
  const ACTIONS = ['boost', 'rocket', 'left', 'right', 'forward', 'back'];
  const USUAL = [0x1c, 0x36, 0x4b, 0x4d, 0x48, 0x50];
  let race = {};
  const fingers = new Map();         // pointer id -> the button under it
  const held = new Map();            // scan code -> how many fingers hold it

  const send = (scan, down) => { if (window.Module && Module._dospc_key) Module._dospc_key(scan, down ? 1 : 0); };
  const show = (on) => document.body.classList.toggle('touch', on);

  function raceKeys() {
    let keys = USUAL;
    try {
      const d = Module.FS.readFile('/save/RRRIO.INF');
      const v = new DataView(d.buffer, d.byteOffset, d.byteLength);
      const saved = USUAL.map((_, i) => v.getInt32(0x50 + 4 * i, true));
      if (saved.every((k) => k > 0 && k < 0x80)) keys = saved;
    } catch (e) { /* no record yet */ }
    race = Object.fromEntries(ACTIONS.map((a, i) => [a, keys[i]]));
  }

  function hold(button, down) {
    const scan = race[button.dataset.key] || SCAN[button.dataset.key];
    if (!scan) return;
    const before = held.get(scan) || 0, now = before + (down ? 1 : -1);
    held.set(scan, now);
    if (down ? before === 0 : now === 0) send(scan, down);
    const others = [...fingers.values()].includes(button);
    button.classList.toggle('held', down || others);
  }

  // a finger may slide from one button to the next
  function move(id, button) {
    const old = fingers.get(id);
    if (old === button) return;
    fingers.set(id, button);
    if (old) hold(old, false);
    if (button) hold(button, true);
  }

  function lift(id) {
    const old = fingers.get(id);
    fingers.delete(id);
    if (old) hold(old, false);
  }

  const under = (e) => {
    const at = document.elementFromPoint(e.clientX, e.clientY);
    return (at && at.closest('.pad button[data-key]')) || null;
  };

  for (const pad of stage.querySelectorAll('.pad')) {
    pad.addEventListener('pointerdown', (e) => {
      if (e.target.closest('#type')) return;
      e.preventDefault();
      pad.setPointerCapture(e.pointerId);
      move(e.pointerId, under(e));
    });
    pad.addEventListener('pointermove', (e) => { if (fingers.has(e.pointerId)) move(e.pointerId, under(e)); });
    pad.addEventListener('contextmenu', (e) => e.preventDefault());
    for (const end of ['pointerup', 'pointercancel', 'lostpointercapture'])
      pad.addEventListener(end, (e) => lift(e.pointerId));
  }
  const liftAll = () => { for (const id of [...fingers.keys()]) lift(id); };
  window.addEventListener('blur', liftAll);
  document.addEventListener('visibilitychange', liftAll);

  // The name question: the device's own keyboard writes in a field of the page, and what changes there is typed.
  const ROWS = [[2, '1234567890-='], [16, 'qwertyuiop[]'], [30, "asdfghjkl;'"], [44, 'zxcvbnm,./'], [57, ' ']];
  let text = '';
  function press(scan) { send(scan, true); send(scan, false); }
  function letter(c) {
    const low = c.toLowerCase();
    const row = ROWS.find((r) => r[1].includes(low));
    if (!row) return;
    if (c !== low) send(0x2a, true);
    press(row[0] + row[1].indexOf(low));
    if (c !== low) send(0x2a, false);
  }
  function forget() { text = typed.value = ''; }
  $('type').addEventListener('click', () => { forget(); typed.focus(); });
  typed.addEventListener('input', () => {
    // é and the like become e: the keyboard of the game has none
    const now = typed.value.normalize('NFD').replace(/[\u0300-\u036f]/g, '');
    let same = 0;
    while (same < now.length && now[same] === text[same]) same++;
    for (let i = same; i < text.length; i++) press(0x0e);
    for (const c of now.slice(same)) letter(c);
    text = now;
  });
  for (const kind of ['keydown', 'keypress', 'keyup'])
    typed.addEventListener(kind, (e) => {
      e.stopPropagation();           // SDL listens on the window: it would send the key itself and keep the letter from the field
      if (kind !== 'keydown' || (e.key !== 'Enter' && e.key !== 'Escape')) return;
      e.preventDefault();
      typed.blur();
      press(e.key === 'Enter' ? SCAN.enter : SCAN.esc);
    });

  // shown where a finger is the usual pointer, or after a touch; a real key puts them away
  show(matchMedia('(pointer: coarse)').matches);
  stage.addEventListener('pointerdown', (e) => { if (e.pointerType === 'touch') show(true); }, true);
  window.addEventListener('keydown', () => show(false));

  // a program starts: its buttons, and the race's keys as the player set them
  function program(name) {
    fingers.clear();
    held.clear();
    for (const b of stage.querySelectorAll('.held')) b.classList.remove('held');
    typed.blur();
    forget();
    stage.dataset.program = name;
    if (name === 'rrr') raceKeys();
    else race = {};
  }

  return { program };
})();

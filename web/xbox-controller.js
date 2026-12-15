const nfsXboxButtons = [
  ['A', 0, 'handbrake'], ['B', 1, 'horn'], ['X', 2, 'recover'], ['Y', 3, 'camera'],
  ['LB', 4, 'shiftDown'], ['RB', 5, 'shiftUp'], ['L3', 10, 'spikes'], ['R3', 11, 'rearView'],
  ['D-pad Left', 14, 'map'], ['D-pad Down', 13, 'lights']
];
const nfsXboxMenuKeys = {
  up: ['ArrowUp', 'ArrowUp', 38], down: ['ArrowDown', 'ArrowDown', 40],
  left: ['ArrowLeft', 'ArrowLeft', 37], right: ['ArrowRight', 'ArrowRight', 39],
  accept: ['Enter', 'Enter', 13], back: ['Escape', 'Escape', 27]
};
const nfsXboxActions = {
  handbrake: ['Handbrake', nfsTouchKeys.handbrake, 4],
  horn: ['Horn / police siren', nfsTouchKeys.horn, 8],
  recover: ['Reset car', nfsTouchKeys.recover, 10],
  camera: ['Change camera', nfsTouchKeys.camera, 7],
  shiftDown: ['Shift down', nfsTouchKeys.shiftDown, 6],
  shiftUp: ['Shift up', nfsTouchKeys.shiftUp, 5],
  spikes: ['Spike strip', nfsTouchKeys.spikes, 11],
  rearView: ['Look behind', ['KeyB', 'b', 66], 9],
  lights: ['Headlights', ['KeyL', 'l', 76], 12],
  map: ['Toggle map', ['Tab', 'Tab', 9]],
  none: ['Unassigned']
};
const nfsXboxSettingsKey = 'nfs3-xbox-controller-v2';
// Set-1 scan codes emitted by SDL's Windows message adapter (lib/window.cpp).
const nfsXboxScanCodes = new Map([
  [0x01, nfsXboxMenuKeys.back], [0x1c, nfsXboxMenuKeys.accept], [0x39, nfsTouchKeys.handbrake],
  [0x0f, nfsXboxActions.map[1]], [0x48, nfsXboxMenuKeys.up], [0x50, nfsXboxMenuKeys.down],
  [0x4b, nfsXboxMenuKeys.left], [0x4d, nfsXboxMenuKeys.right],
  [0x0e, ['Backspace', 'Backspace', 8]], [0x0c, ['Minus', '-', 189]],
  [0x0d, ['Equal', '=', 187]], [0x1a, ['BracketLeft', '[', 219]],
  [0x1b, ['BracketRight', ']', 221]], [0x2b, ['Backslash', String.fromCharCode(92), 220]],
  [0x27, ['Semicolon', ';', 186]], [0x28, ['Quote', "'", 222]], [0x29, ['Backquote', '`', 192]],
  [0x33, ['Comma', ',', 188]], [0x34, ['Period', '.', 190]], [0x35, ['Slash', '/', 191]],
  [0x47, ['Home', 'Home', 36]], [0x4f, ['End', 'End', 35]],
  [0x49, ['PageUp', 'PageUp', 33]], [0x51, ['PageDown', 'PageDown', 34]],
  [0x52, ['Insert', 'Insert', 45]], [0x53, ['Delete', 'Delete', 46]],
  ...[30,48,46,32,18,33,34,35,23,36,37,38,50,49,24,25,16,19,31,20,22,47,17,45,21,44]
    .map((scan, i) => [scan, ['Key' + String.fromCharCode(65 + i), String.fromCharCode(97 + i), 65 + i]]),
  ...Array.from({length: 10}, (_, i) => [i ? 1 + i : 0x0b, ['Digit' + i, String(i), 48 + i]]),
  ...Array.from({length: 12}, (_, i) => [i < 10 ? 0x3b + i : 0x57 + i - 10, ['F' + (i + 1), 'F' + (i + 1), 112 + i]])
]);
const nfsXboxKeys = [...nfsXboxScanCodes.values()];
function nfsXboxKey(action, binding) {
  const [, original, index] = nfsXboxActions[action];
  if (index === undefined || !binding) return original;
  const descriptor = binding(index);
  return (descriptor & 255) === 4 ? nfsXboxScanCodes.get((descriptor >> 8) & 255) : null;
}
const nfsXboxDefaults = () => ({
  deadZone: 12, sensitivity: 100, buttons: nfsXboxButtons.map(([, , action]) => action)
});

function nfsXboxSettings(value) {
  const defaults = nfsXboxDefaults();
  if (!value || !Array.isArray(value.buttons) || value.buttons.length !== nfsXboxButtons.length ||
      !value.buttons.every(action => Object.hasOwn(nfsXboxActions, action))) return defaults;
  const assigned = value.buttons.filter(action => action !== 'none');
  if (new Set(assigned).size !== assigned.length) return defaults;
  return {
    deadZone: Number.isInteger(value.deadZone) && value.deadZone >= 0 && value.deadZone <= 35 ? value.deadZone : 12,
    sensitivity: Number.isInteger(value.sensitivity) && value.sensitivity >= 50 && value.sensitivity <= 150
      ? value.sensitivity : 100,
    buttons: [...value.buttons]
  };
}

function nfsXboxAxes(pad, {deadZone, sensitivity}) {
  const value = Math.max(-1, Math.min(1, pad.axes[0] || 0));
  const dead = deadZone / 100;
  const linear = Math.max(0, (Math.abs(value) - dead) / (1 - dead));
  // Retain full lock at the end of travel at every sensitivity.
  const steering = Math.round(Math.pow(linear, 100 / sensitivity) * (value < 0 ? -128 : 127));
  const pedal = button => {
    const pressure = Math.max(0, Math.min(1, pad.buttons[button]?.value || 0));
    return Math.round(255 * Math.max(0, (pressure - 0.03) / 0.97));
  };
  return [steering || 0, pedal(7), pedal(6)];
}

function bindNfsXbox({window: win, document: doc, context, settings, keys, axes, menu, audio, status, binding}) {
  const directions = [['up', 12], ['down', 13], ['left', 14], ['right', 15]];
  const audioChords = [['up', 'microphone'], ['down', 'speaker'], ['right', 'music']];
  let index = null, disabled = false, destination = '', previous = new Set(), blocked = new Set();
  let outputKeys = '', outputAxes = '', armed = false, neutralStart = true;
  let repeated = '', repeatAt = 0, repeatGap = 0;

  function publish(nextKeys = [], nextAxes = [0, 0, 0]) {
    const encodedKeys = nextKeys.map(key => key[0]).join();
    if (encodedKeys !== outputKeys) {
      outputKeys = encodedKeys;
      keys(nextKeys);
    }
    const encodedAxes = nextAxes.join();
    if (encodedAxes !== outputAxes) {
      outputAxes = encodedAxes;
      axes(...nextAxes);
    }
  }
  function reset() {
    publish();
    destination = '';
    previous.clear();
    blocked.clear();
    armed = false;
    neutralStart = true;
    repeated = '';
    repeatGap = 0;
  }
  function choose() {
    let pads;
    try { pads = Array.from(win.navigator.getGamepads?.() || []); }
    catch { return null; }
    return pads.find(pad => pad?.connected && pad.index === index && pad.mapping === 'standard') ||
      pads.find(pad => pad?.connected && pad.mapping === 'standard') || null;
  }
  function tick(now) {
    win.requestAnimationFrame(tick);
    if (doc.hidden) return;
    const target = context();
    if (disabled) return;
    const pad = choose();
    if (index !== (pad?.index ?? null)) {
      reset();
      index = pad?.index ?? null;
      status(index !== null);
    }
    if (!pad) return;
    const active = new Set();
    const pressed = button => pad.buttons[button]?.pressed || pad.buttons[button]?.value > 0.65;
    for (const [, button] of nfsXboxButtons) if (pressed(button)) active.add(button);
    for (const button of [8, 9, 12, 13, 14, 15]) if (pressed(button)) active.add(button);
    if (target !== 'race') {
      if (pad.axes[1] < -0.59) active.add(12);
      if (pad.axes[1] > 0.59) active.add(13);
      if (pad.axes[0] < -0.59) active.add(14);
      if (pad.axes[0] > 0.59) active.add(15);
    }
    const configuration = settings();
    const moving = nfsXboxAxes(pad, configuration);
    const edge = button => active.has(button) && !previous.has(button);
    if (target !== destination) {
      publish();
      if (target === 'race') armed = !moving.some(Boolean);
      repeated = '';
      repeatGap = 0;
      destination = target;
      blocked = new Set(neutralStart ? active : previous);
      neutralStart = false;
    }
    for (const button of blocked) {
      if (active.has(button)) active.delete(button);
      else blocked.delete(button);
    }
    if (!armed && !moving.some(Boolean)) armed = true;
    const direction = directions.find(([, button]) => active.has(button));
    const modifier = active.has(8);
    if (modifier && (target === 'race' || target === 'native')) {
      for (const [where, action] of audioChords) {
        const button = directions.find(([name]) => name === where)[1];
        if (active.has(button) && pressed(button) && (edge(button) || edge(8))) audio(action, target === 'race');
      }
      if (target === 'native' && (edge(4) || edge(8)) && active.has(4)) menu('roster', target);
    }
    if (target === 'race') {
      const requested = [];
      for (const [row, [, button]] of nfsXboxButtons.entries()) {
        if (!active.has(button) || modifier && button >= 12) continue;
        const key = nfsXboxKey(configuration.buttons[row], binding);
        if (key) requested.push(key);
      }
      if (active.has(9)) requested.push(nfsXboxMenuKeys.back);
      publish(requested, armed ? moving : undefined);
    } else {
      const move = !modifier && direction ? direction[0] : '';
      let pulse = '';
      if (move !== repeated) {
        repeated = move;
        repeatAt = now + 330;
        repeatGap = 0;
        pulse = move;
      } else if (move && now >= repeatAt) {
        repeatAt = now + 115;
        repeatGap = now + 32;
        pulse = move;
      }
      const action = edge(0) ? 'accept' : edge(1) ? 'back' : edge(2) ? 'edit' : edge(9) ? 'done' : pulse;
      const consumed = action && menu(action, target);
      const requested = [];
      if (!consumed && target === 'native') {
        if (move && now >= repeatGap) requested.push(nfsXboxMenuKeys[move]);
        if (active.has(0)) requested.push(nfsXboxMenuKeys.accept);
        if (active.has(1) || active.has(9)) requested.push(nfsXboxMenuKeys.back);
      }
      if ((target === 'settings' || target === 'intro') &&
          (active.has(1) || active.has(9) || target === 'intro' && active.has(0)))
        requested.push(nfsXboxMenuKeys.back);
      publish(requested);
    }
    previous = new Set([...active, ...blocked]);
  }
  win.addEventListener('blur', () => { disabled = true; reset(); });
  win.addEventListener('focus', () => { disabled = false; });
  win.addEventListener('pagehide', reset);
  doc.addEventListener('visibilitychange', reset);
  win.addEventListener('gamepaddisconnected', event => {
    if (event.gamepad.index === index) {
      reset();
      index = null;
      status(false);
    }
  });
  win.requestAnimationFrame(tick);
}

function installNfsXbox(win, doc, module, ready, touch, names) {
  const canvas = module.canvas;
  const start = doc.getElementById('start');
  const panel = doc.getElementById('xbox-settings');
  const roster = doc.getElementById('native-room-roster');
  const voice = doc.getElementById('native-lobby-voice');
  const choices = doc.getElementById('native-room-choices');
  const status = doc.getElementById('xbox-status');
  let settings;
  try {
    let saved = JSON.parse(win.localStorage.getItem(nfsXboxSettingsKey));
    if (!saved) {
      const prior = JSON.parse(win.localStorage.getItem('nfs3-xbox-controller-v1'));
      if (prior?.buttons?.length === 8) {
        const extra = nfsXboxDefaults().buttons.slice(8).map(action => prior.buttons.includes(action) ? 'none' : action);
        saved = {...prior, buttons: [...prior.buttons, ...extra]};
      }
    }
    settings = nfsXboxSettings(saved);
  }
  catch { settings = nfsXboxDefaults(); }
  const fields = doc.getElementById('xbox-fields');
  const inputs = [];
  const options = Object.entries(nfsXboxActions).map(([action, [label]]) => [action, label]);

  function add(label, values, set) {
    const row = doc.createElement('label');
    row.textContent = label;
    const select = doc.createElement('select');
    for (const [value, text] of values) {
      const option = doc.createElement('option');
      option.value = value;
      option.textContent = text;
      select.append(option);
    }
    select.addEventListener('change', () => {
      set(select.value);
      refresh();
    });
    row.append(select);
    fields.append(row);
    inputs.push(select);
  }
  function refresh(save = true) {
    const values = [settings.deadZone, settings.sensitivity, ...settings.buttons];
    inputs.forEach((input, index) => { input.value = values[index]; });
    if (save) {
      try { win.localStorage.setItem(nfsXboxSettingsKey, JSON.stringify(settings)); }
      catch { /* Keep the settings in this tab if storage is unavailable. */ }
    }
  }
  const percentages = (first, last) => Array.from({length: last - first + 1},
    (_, index) => [String(first + index), (first + index) + '%']);
  add('Steering dead zone', percentages(0, 35), value => { settings.deadZone = Number(value); });
  add('Steering sensitivity', percentages(50, 150), value => { settings.sensitivity = Number(value); });
  nfsXboxButtons.forEach(([button], index) => {
    add(button, options, action => {
      const existing = action === 'none' ? -1 : settings.buttons.indexOf(action);
      if (existing >= 0) settings.buttons[existing] = settings.buttons[index];
      settings.buttons[index] = action;
    });
  });
  const reset = doc.createElement('button');
  reset.type = 'button';
  reset.textContent = 'Restore controller defaults';
  reset.onclick = () => { settings = nfsXboxDefaults(); refresh(); };
  fields.append(reset);
  const controls = [...inputs, reset];
  refresh(false);
  panel.addEventListener('keydown', event => {
    if (event.key === 'Escape') {
      event.stopPropagation();
      canvas.focus({preventScroll: true});
      nfsSendKey(win, canvas, 'keydown', nfsXboxMenuKeys.back);
      win.setTimeout(() => nfsSendKey(win, canvas, 'keyup', nfsXboxMenuKeys.back), 55);
    }
  });
  function context() {
    if (doc.activeElement?.closest?.('#global-chat')) return 'chat';
    const visible = ready() && module._nfs_gamepad_menu?.() && !(module._nfs_touch_state?.() & 1);
    if (panel.hidden === Boolean(visible)) panel.hidden = !visible;
    if (visible) return 'settings';
    if (!start.disabled && !start.hidden) return 'start';
    if (ready() && names.hasName()) return 'name';
    if (ready() && module._nfs_touch_state?.() & 1) return 'race';
    if (ready() && module._nfs_touch_intro_started?.() && !module._nfs_touch_menu_presented?.()) return 'intro';
    if (ready() && doc.activeElement === roster && !roster.hidden) return 'roster';
    return ready() ? 'native' : 'loading';
  }
  function navigate(action, target) {
    if (target === 'chat') {
      if (action === 'back') canvas.focus({preventScroll: true});
      return true;
    } else if (target === 'start') {
      if (action === 'accept' || action === 'done') start.click();
    } else if (target === 'settings') {
      const focused = controls.indexOf(doc.activeElement);
      if (action === 'back' || action === 'done') canvas.focus({preventScroll: true});
      else if (action === 'up' || action === 'down') {
        const next = focused < 0 ? 0 : Math.max(0, Math.min(controls.length - 1, focused + (action === 'up' ? -1 : 1)));
        controls[next].focus({preventScroll: true});
      } else if (focused < 0 && action === 'accept') inputs[0].focus({preventScroll: true});
      else if (focused === inputs.length && action === 'accept') reset.click();
      else if (focused >= 0 && focused < inputs.length &&
          ['left', 'right', 'accept'].includes(action)) {
        const select = inputs[focused];
        const next = select.selectedIndex + (action === 'left' ? -1 : 1);
        select.selectedIndex = (next + select.length) % select.length;
        select.dispatchEvent(new win.Event('change'));
      }
    } else if (target === 'name') names.pad(action);
    else if (target === 'roster') {
      if (action === 'up' || action === 'down') module._nfs_touch_scroll_roster?.(action === 'up' ? -1 : 1);
      else if (action === 'back' || action === 'accept' || action === 'done') canvas.focus({preventScroll: true});
    } else if (target === 'native') {
      if (action === 'roster' && !roster.hidden && choices.hidden) {
        roster.focus({preventScroll: true});
        return true;
      }
      return false;
    }
    return true;
  }
  bindNfsXbox({window: win, document: doc, context, settings: () => settings,
    keys: touch.setGamepadKeys,
    binding: index => module._nfs_gamepad_binding(index),
    axes: (steering, throttle, brake) => {
      if (ready()) module._nfs_gamepad_axes?.(steering, throttle, brake);
    },
    menu: navigate,
    audio(action, driving) {
      if (driving) touch.raceAudio(action);
      else if (!voice.hidden && choices.hidden) {
        const current = module.nfsLobbyVoice;
        if (!current?.voiceState().available) return;
        if (action === 'microphone') current.toggleMicrophone();
        else if (action === 'speaker') current.toggleListening();
      }
    },
    status(connected) {
      status.textContent = connected ? 'Xbox controller connected' : 'Press a button on your Xbox controller.';
    }
  });
}

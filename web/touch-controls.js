// Use the SDL browser keyboard path already used for fullscreen key releases.
const nfsTouchKeys = {
  accelerator: ['ArrowUp', 'ArrowUp', 38], brake: ['ArrowDown', 'ArrowDown', 40],
  handbrake: ['Space', ' ', 32], horn: ['KeyH', 'h', 72], pursuit: ['KeyH', 'h', 72],
  spikes: ['KeyS', 's', 83], shiftUp: ['KeyA', 'a', 65], shiftDown: ['KeyZ', 'z', 90],
  recover: ['KeyR', 'r', 82], camera: ['KeyC', 'c', 67], pause: ['Escape', 'Escape', 27]
};

function nfsTouchAxis(x, radius) {
  const position = Math.max(-1, Math.min(x / radius, 1));
  const amount = Math.max(0, (Math.abs(position) - .1) / .9);
  return {position, value: Math.round(amount * (position < 0 ? -128 : 127))};
}

function nfsSendKey(win, canvas, type, [code, key, keyCode]) {
  canvas.dispatchEvent(new win.KeyboardEvent(type, {
    code, key, keyCode, which: keyCode, bubbles: true, cancelable: true
  }));
}

function bindNfsTouch({window: win, document: doc, canvas, stage, mode, state, pursuit, steering, hud, audio, audit, sharedKeys = []}) {
  const top = stage.querySelector('.touch-top');
  const right = stage.querySelector('.touch-right');
  const stick = stage.querySelector('.touch-stick');
  const buttons = [...stage.querySelectorAll('[data-touch]')];
  const pointers = new Map();
  const hardware = new Set();
  const emitted = new Map();
  const tracked = new Set([...Object.values(nfsTouchKeys), ...sharedKeys].map(([code]) => code));
  let gamepadKeys = [];
  const coarse = win.matchMedia?.('(pointer: coarse)');
  const fine = win.matchMedia?.('(any-pointer: fine)');
  let touched = false;
  const enabled = () => mode?.value === 'show' || (mode?.value !== 'hide' &&
    (touched || coarse?.matches || (win.navigator?.maxTouchPoints > 0 && !fine?.matches)));
  let current = 0;
  let showing = false;
  let showingVoice = false;
  let pursuitLayout = false;
  let frame = 0;
  let pauseHeld = false;
  let recoverAt = null;
  const recover = top.querySelector('[data-touch="recover"]');
  let priorAxis = 0;
  let stickPointer = null;
  let axis = 0;
  const voiceButtons = stage.querySelector('.touch-voice');
  const audioActions = audio && bindNfsRaceAudio({win, doc, stage, state, audio});

  const send = (type, key) => nfsSendKey(win, canvas, type, key);
  function sync() {
    const wanted = new Map(gamepadKeys.map(key => [key[0], key]));
    for (const el of pointers.values()) {
      const key = nfsTouchKeys[el.dataset.touch];
      wanted.set(key[0], key);
    }
    if (recoverAt !== null) wanted.set('KeyR', nfsTouchKeys.recover);
    if (axis !== priorAxis) {
      steering(axis);
      priorAxis = axis;
    }
    for (const [code, key] of emitted) {
      if (!wanted.has(code) && !hardware.has(code)) send('keyup', key);
    }
    for (const [code, key] of wanted) {
      if (!emitted.has(code) && !hardware.has(code)) send('keydown', key);
    }
    emitted.clear();
    for (const [code, key] of wanted) emitted.set(code, key);
    if (audit) audit(axis ? [`Steer:${axis}`, ...wanted.keys()] : [...wanted.keys()]);
  }
  function unsetStick() {
    const id = stickPointer;
    stickPointer = null;
    axis = 0;
    stick.style.setProperty('--direction', 0);
    stick.removeAttribute('data-pressed');
    if (id !== null && stick.hasPointerCapture(id)) stick.releasePointerCapture(id);
  }
  function clear() {
    const held = [...pointers];
    pointers.clear();
    recoverAt = null;
    recover?.removeAttribute('data-pressed');
    unsetStick();
    sync();
    for (const [id, el] of held) {
      el.removeAttribute('data-pressed');
      if (el.hasPointerCapture(id)) el.releasePointerCapture(id);
    }
  }
  function layoutHud() {
    if (!hud) return;
    if (!showing) {
      hud(-1);
      return;
    }
    const image = canvas.getBoundingClientRect();
    if (image.height <= 0) return;
    const left = top.querySelector('[data-touch="pause"]').getBoundingClientRect();
    const right = top.querySelector('[data-touch="camera"]').getBoundingClientRect();
    hud((Math.max(left.bottom, right.bottom) + 10 - image.top) / image.height);
  }
  function releasePause() {
    if (!pauseHeld) return;
    pauseHeld = false;
    top.querySelector('[data-touch="pause"]').removeAttribute('data-pressed');
    if (!hardware.has('Escape')) send('keyup', nfsTouchKeys.pause);
  }
  function update() {
    const sample = state();
    const next = sample & 23;
    const show = !doc.hidden && (next & 1) !== 0 && enabled();
    const nextPursuitLayout = Boolean(show && pursuit?.());
    const showVoice = Boolean(show && audio?.online());
    if (pauseHeld && (!show || (sample & 8))) releasePause();
    if (recoverAt !== null && (!show || !(sample & 16) || recoverAt !== (sample >>> 8))) {
      recoverAt = null;
      recover?.removeAttribute('data-pressed');
      sync();
    }
    if (next === current && show === showing && showVoice === showingVoice &&
        pursuitLayout === nextPursuitLayout) return sample;
    if (((next & 7) !== (current & 7) || show !== showing) &&
        (pointers.size || stickPointer !== null || recoverAt !== null)) clear();
    current = next;
    showing = show;
    showingVoice = showVoice;
    pursuitLayout = nextPursuitLayout;
    top.hidden = right.hidden = stick.hidden = !show;
    if (voiceButtons) voiceButtons.hidden = !showVoice;
    stage.classList.toggle('touch-driving', (next & 1) !== 0);
    stage.classList.toggle('touch-racing', show);
    stage.classList.toggle('touch-pursuit', pursuitLayout);
    stage.classList.toggle('touch-interceptor', show && (current & 2) !== 0);
    if (show) {
      const police = (current & 2) !== 0;
      const manual = (current & 4) !== 0;
      for (const button of buttons) {
        const action = button.dataset.touch;
        button.hidden = ((action === 'pursuit' || action === 'spikes') && !police) ||
          (action === 'horn' && police) || (action === 'recover' && !(current & 16)) || ((action === 'shiftUp' || action === 'shiftDown') && !manual);
      }
    }
    layoutHud();
    return sample;
  }
  function sample() {
    update();
    frame = win.requestAnimationFrame(sample);
  }
  function startSampling() {
    if (!frame && (hud || enabled())) sample();
  }
  function end(event) {
    const el = pointers.get(event.pointerId);
    if (!el) return;
    el.removeAttribute('data-pressed');
    pointers.delete(event.pointerId);
    sync();
  }
  function moveStick(event) {
    if (event.pointerId !== stickPointer) return;
    const box = stick.getBoundingClientRect();
    if (box.width <= 0) return;
    const radius = box.width / 2;
    const sample = nfsTouchAxis(event.clientX - box.left - radius, radius);
    axis = sample.value;
    stick.style.setProperty('--direction', sample.position);
    sync();
  }
  stick.addEventListener('pointerdown', event => {
    update();
    if (!event.isTrusted || event.button !== 0 || stick.hidden || pauseHeld || stickPointer !== null) return;
    event.preventDefault();
    stickPointer = event.pointerId;
    stick.setPointerCapture(stickPointer);
    stick.setAttribute('data-pressed', '');
    moveStick(event);
  });
  stick.addEventListener('pointermove', moveStick);
  for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) {
    stick.addEventListener(type, event => {
      if (event.pointerId !== stickPointer) return;
      unsetStick();
      sync();
    });
  }
  for (const el of buttons) {
    if (audioActions?.has(el.dataset.touch)) continue;
    el.addEventListener('pointerdown', event => {
      const sample = update();
      if (!event.isTrusted || event.button !== 0 || el.hidden || stick.hidden ||
          [...pointers.values()].includes(el)) return;
      event.preventDefault();
      const action = el.dataset.touch;
      if (action === 'pause') {
        clear();
        if (!pauseHeld && !(sample & 8) && !hardware.has('Escape')) {
          // Escape is a polled control. Keep the press until EA samples it
          // or the native driving phase ends, whichever comes first.
          pauseHeld = true;
          el.setAttribute('data-pressed', '');
          send('keydown', nfsTouchKeys.pause);
        }
        return;
      }
      if (pauseHeld) return;
      if (action === 'recover') {
        if (recoverAt !== null || hardware.has('KeyR')) return;
        recoverAt = sample >>> 8;
        el.setAttribute('data-pressed', '');
        sync();
        return;
      }
      el.setPointerCapture(event.pointerId);
      el.setAttribute('data-pressed', '');
      pointers.set(event.pointerId, el);
      sync();
    });
    for (const type of ['pointerup', 'pointercancel', 'lostpointercapture'])
      el.addEventListener(type, end);
  }
  doc.addEventListener('pointerdown', event => {
    if (event.isTrusted && event.pointerType === 'touch' && !touched &&
        !event.target?.closest?.('#voice-participants,#global-chat')) {
      touched = true;
      update();
      startSampling();
    }
  }, {capture: true, passive: true});
  for (const type of ['keydown', 'keyup']) win.addEventListener(type, event => {
    if (!event.isTrusted || !tracked.has(event.code) || event.target?.closest?.('#voice-participants,#global-chat')) return;
    if (type === 'keydown') hardware.add(event.code);
    else hardware.delete(event.code);
    if (event.code === 'Escape' && type === 'keydown') {
      clear();
      releasePause();
    }
    if (emitted.has(event.code)) event.stopImmediatePropagation();
  }, true);
  function loseFocus() {
    gamepadKeys = [];
    clear();
    releasePause();
    hardware.clear();
  }
  canvas.addEventListener('blur', loseFocus);
  win.addEventListener('blur', loseFocus);
  win.addEventListener('pagehide', loseFocus);
  doc.addEventListener('visibilitychange', loseFocus);
  doc.addEventListener('fullscreenchange', () => {
    loseFocus();
    layoutHud();
  });
  if (hud && win.ResizeObserver) {
    const observer = new win.ResizeObserver(layoutHud);
    observer.observe(canvas);
    observer.observe(top);
  }
  for (const query of [coarse, fine])
    query?.addEventListener?.('change', () => { update(); startSampling(); });
  mode?.addEventListener('change', () => {
    clear();
    releasePause();
    if (frame) win.cancelAnimationFrame(frame);
    frame = 0;
    update();
    startSampling();
  });
  update();
  startSampling();
  return {
    setGamepadKeys(keys) {
      gamepadKeys = keys;
      sync();
    },
    raceAudio: action => audioActions?.activate(action)
  };
}

function bindNfsRaceAudio({win, doc, stage, state, audio}) {
  const button = name => stage.querySelector(`[data-touch="${name}"]`);
  const mic = button('microphone'), speaker = button('speaker'), music = button('music');
  const level = music.querySelector('span');
  const message = stage.querySelector('.touch-voice [role="status"]');
  const shortcuts = new Map(nfsRaceAudioShortcuts.map(binding => [binding.code, binding]));
  const pressed = new Set();
  let hideLevel;
  const actions = new Map([
    ['microphone', () => audio.voice()?.toggleMicrophone()],
    ['speaker', () => audio.voice()?.toggleListening()],
    ['music', () => {
      if (!audio.volume.cycle()) return;
      music.setAttribute('data-level', '');
      level.hidden = false;
      win.clearTimeout(hideLevel);
      hideLevel = win.setTimeout(() => {
        music.removeAttribute('data-level');
        level.hidden = true;
      }, 1300);
    }]
  ]);
  audio.volume.subscribe(percent => {
    music.toggleAttribute('data-muted', percent === 0);
    music.setAttribute('aria-label', `Change game volume (V). Current volume ${percent}%`);
    level.textContent = `${percent}%`;
  });
  function render(voice) {
    const available = Boolean(voice?.available);
    mic.toggleAttribute('data-muted', !voice?.microphone);
    speaker.toggleAttribute('data-muted', !voice?.listening);
    mic.setAttribute('aria-label', voice?.microphone ? 'Mute microphone (N)'
      : available ? 'Unmute microphone (N)' : 'Microphone unavailable');
    speaker.setAttribute('aria-label', voice?.listening ? 'Mute voice playback (O)'
      : available ? 'Unmute voice playback (O)' : 'Voice playback unavailable');
    mic.setAttribute('aria-disabled', String(!available || voice?.transitioning || voice?.microphoneBusy));
    speaker.setAttribute('aria-disabled', String(!available || !voice?.connected));
    message.textContent = !available
      ? voice?.transitioning ? 'Switching voice channel…' : 'Voice chat unavailable'
      : !voice.connected ? voice.message || 'Voice chat disconnected' : '';
  }
  function activate(action) {
    if (!doc.hidden && (state() & 1) && (action === 'music' || audio.online()) &&
        button(action).getAttribute('aria-disabled') !== 'true')
      actions.get(action)();
  }
  audio.watchVoice(render);
  render(audio.voice()?.voiceState());
  for (const action of actions.keys()) {
    const element = button(action);
    element.addEventListener('pointerdown', event => event.preventDefault());
    element.addEventListener('click', event => {
      if (!event.isTrusted) return;
      activate(action);
    });
  }
  const editing = el => el?.closest?.('input,textarea,select,[contenteditable]:not([contenteditable="false"])');
  win.addEventListener('keydown', event => {
    const shortcut = shortcuts.get(event.code);
    if (!event.isTrusted || !shortcut || event.altKey || event.ctrlKey || event.metaKey ||
        event.isComposing || editing(event.target) || editing(doc.activeElement)) return;
    const {action, freeBit} = shortcut;
    const phase = state();
    if (doc.hidden || !(phase & 1) || !(phase & freeBit) || (action !== 'music' && !audio.online())) return;
    event.preventDefault();
    event.stopImmediatePropagation();
    if (event.repeat || pressed.has(event.code)) return;
    pressed.add(event.code);
    activate(action);
  }, true);
  win.addEventListener('keyup', event => {
    if (!event.isTrusted || !pressed.delete(event.code)) return;
    if (shortcuts.get(event.code).action !== 'music' && !audio.online()) return;
    event.preventDefault();
    event.stopImmediatePropagation();
  }, true);
  win.addEventListener('blur', () => pressed.clear());
  return {has: action => actions.has(action), activate};
}

if (typeof module === 'object' && module.exports) module.exports = {bindNfsTouch, nfsTouchAxis, nfsTouchKeys};

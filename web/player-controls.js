function bindNfsVolume(win, input, output, key, apply = () => true) {
  const listeners = new Set();
  let value = 100;
  try {
    const saved = win.localStorage.getItem(key);
    if (saved !== null && /^\d{1,3}$/.test(saved) && Number(saved) <= 100) value = Number(saved);
  } catch { /* Storage may be disabled. Keep the current session usable. */ }

  function render() {
    input.value = String(value);
    output.value = value + '%';
    input.setAttribute('aria-valuetext', output.value);
    for (const listener of listeners) listener(value);
  }

  function set(next) {
    if (!Number.isInteger(next) || next < 0 || next > 100 || !apply(next)) {
      render();
      return false;
    }
    value = next;
    try { win.localStorage.setItem(key, String(value)); } catch { /* Session only. */ }
    render();
    return true;
  }

  input.addEventListener('input', () => set(input.valueAsNumber));
  render();
  return {
    restore() { input.disabled = !apply(value); },
    get value() { return value; },
    set,
    subscribe(listener) { listeners.add(listener); listener(value); }
  };
}

function bindNfsGameVolume(win, input, output, apply) {
  const volume = bindNfsVolume(win, input, output, 'nfs3.game-volume', apply);
  return {
    restore: volume.restore,
    subscribe: volume.subscribe,
    cycle() {
      const { value } = volume;
      return volume.set(value === 100 ? 0 : (Math.floor(value / 20) + 1) * 20);
    }
  };
}

function bindNfsFullscreenVisibility(win, stage, canvas, button) {
  let timer, wasDriving = false;
  const driving = () => stage.classList.contains('touch-driving');
  function reveal() {
    win.clearTimeout(timer);
    button.removeAttribute('data-idle');
    if (driving())
      timer = win.setTimeout(() => button.setAttribute('data-idle', ''), 2200);
  }
  function phaseChanged() {
    const current = driving();
    if (wasDriving === current) return;
    wasDriving = current;
    win.clearTimeout(timer);
    button.toggleAttribute('data-idle', current);
  }
  if (typeof win.MutationObserver === 'function')
    new win.MutationObserver(phaseChanged).observe(stage, {attributes: true, attributeFilter: ['class']});
  canvas.addEventListener('pointermove', event => {
    if (event.pointerType === 'mouse' && !event.buttons) reveal();
  }, {passive: true});
  canvas.addEventListener('pointerdown', reveal, {passive: true});
  button.addEventListener('focus', reveal);
  button.addEventListener('pointerenter', reveal);
}

function bindNfsPlayerVoice(panel, voice) {
  const mic = panel.querySelector('[data-player-voice="mic"]');
  const speaker = panel.querySelector('[data-player-voice="speaker"]');
  const status = panel.querySelector('[role="status"]');
  mic.addEventListener('click', () => voice.toggleMicrophone());
  speaker.addEventListener('click', () => voice.toggleListening());
  voice.subscribe(state => {
    mic.disabled = !state.connected || state.transitioning || state.microphoneBusy || !state.microphoneSupported;
    mic.setAttribute('aria-pressed', String(!state.microphone));
    speaker.disabled = !state.available;
    speaker.setAttribute('aria-pressed', String(state.listening));
    speaker.textContent = state.playbackBlocked ? 'Enable audio'
      : state.listeningMuted ? 'Unmute voice' : 'Mute voice';
    status.textContent = state.message || (state.connected ? ''
      : state.available ? 'Connecting voice chat…' : 'Join a voice-enabled lobby to talk.');
  });
}

function returnNfsFocusAfterPointerAudio(win, toolbar, canvas, started) {
  let sliderPointer;
  const audio = '#game-volume,#voice-volume';
  function refocus() {
    if (started()) canvas.focus({preventScroll: true});
  }
  toolbar.addEventListener('pointerdown', event => {
    if (event.target.matches(audio)) sliderPointer = event.pointerId;
  });
  win.addEventListener('pointercancel', event => {
    if (event.pointerId === sliderPointer) sliderPointer = undefined;
  });
  win.addEventListener('pointerup', event => {
    if (event.pointerId !== sliderPointer) return;
    sliderPointer = undefined;
    // Let the range finish dispatching its last input/change before focusing.
    win.setTimeout(refocus, 0);
  });
  toolbar.addEventListener('click', event => {
    if (event.detail && event.target.closest('[data-player-voice]')) refocus();
  });
}

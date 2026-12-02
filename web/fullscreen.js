// Presentation only: never resize the backing canvas or call SDL/GL fullscreen.
function createNfsFullscreen({window: win, document: doc, root, stage, canvas, button, message, log, touchMode = false}) {
  const supported = doc.fullscreenEnabled === true &&
    typeof root.requestFullscreen === 'function' && typeof doc.exitFullscreen === 'function';
  button.disabled = !supported;
  if (touchMode) button.hidden = !supported;
  button.setAttribute('aria-pressed', 'false');
  if (!supported) {
    message.textContent = 'Standard fullscreen is unavailable. Play in the window.';
    log('[fullscreen] Standard API unavailable; windowed play remains available.');
    return {report: () => log('[fullscreen] ' + JSON.stringify({supported: false, active: false}))};
  }

  const held = new Map();
  let swipe;
  let active = false, pending = false, savedStyle, resizeEvents = 0, escapeDown = false;
  function snapshot() {
    const box = canvas.getBoundingClientRect();
    return {supported, active: doc.fullscreenElement === root, pending,
      backing: [canvas.width, canvas.height], css: [box.width, box.height],
      dpr: win.devicePixelRatio, gameFocused: doc.activeElement === canvas,
      heldKeyCount: held.size, resizeEvents};
  }
  function report(reason) { log('[fullscreen] ' + JSON.stringify({reason, ...snapshot()})); }
  function controls() {
    const foreign = doc.fullscreenElement && doc.fullscreenElement !== root;
    // Touch entry is in the launcher, outside the fullscreen surface.
    if (touchMode) button.hidden = active;
    button.disabled = pending || !!foreign || (touchMode && active);
    button.textContent = pending ? 'Changing fullscreen…'
      : touchMode ? 'Expand game' : active ? 'Exit fullscreen' : 'Enter fullscreen';
    button.setAttribute('aria-pressed', String(active));
  }
  function focusGame() {
    if (!doc.hidden && doc.hasFocus()) canvas.focus({preventScroll: true});
  }
  function fit() {
    if (!active) return;
    const box = stage.getBoundingClientRect();
    const aspect = canvas.width > 0 && canvas.height > 0 ? canvas.width / canvas.height : 4 / 3;
    const width = Math.max(0, Math.min(box.width, box.height * aspect));
    // Follow the active source, including menu/race transitions in fullscreen.
    // Fractional CSS pixels preserve aspect. No DPR, backing or GL writes.
    canvas.style.width = width + 'px';
    canvas.style.height = width / aspect + 'px';
  }
  function releaseHeld(reason) {
    const keys = [...held.values()];
    held.clear(); // Clear before dispatch: no recursion or duplicate releases.
    for (const key of keys) {
      // SDL3 listens on #window and maps event.code; it accepts this keyup and
      // queues it through its existing worker callback. Never invent keydown,
      // WM_CHAR, game memory writes, or a command to pause/cancel the game.
      canvas.dispatchEvent(new win.KeyboardEvent('keyup', {...key, bubbles: true, cancelable: true}));
    }
    if (keys.length) log('[fullscreen] ' + JSON.stringify({reason, releasedKeys: keys.length}));
  }
  function changed() {
    const next = doc.fullscreenElement === root;
    if (next !== active) {
      releaseHeld(next ? 'enter-fullscreen' : 'leave-fullscreen');
      active = next;
      swipe = undefined;
      if (active) {
        savedStyle = {width: canvas.style.width, height: canvas.style.height};
        fit();
      } else {
        canvas.style.width = savedStyle.width;
        canvas.style.height = savedStyle.height;
        savedStyle = undefined;
      }
      message.textContent = active
        ? touchMode ? 'Swipe down from the top to exit fullscreen.'
          : 'Fullscreen. Escape exits through the browser. Launcher controls remain above the game.'
        : 'Windowed. Click Focus game if the controls do not respond.';
      focusGame();
      report(active ? 'entered' : 'exited');
    }
    controls();
  }
  function failure(error) {
    message.textContent = 'Fullscreen request failed. Keep the current display mode; use Download log.';
    log('[fullscreen error] ' + String(error) + (error?.stack ? '\n' + error.stack : ''));
  }
  button.addEventListener('click', event => {
    if (!event.isTrusted) { log('[fullscreen] Ignored programmatic click; a user click is required.'); return; }
    if (pending || button.disabled) return;
    requestFullscreenChange();
  });
  function requestFullscreenChange() {
    pending = true;
    controls();
    let request;
    try {
      // No await, timer or proxy before this call: retain transient activation.
      request = active ? doc.exitFullscreen() : root.requestFullscreen();
    } catch (error) {
      failure(error); pending = false; controls(); return;
    }
    Promise.resolve(request).catch(failure).finally(() => {
      pending = false; changed();
    });
  }
  if (touchMode) {
    root.addEventListener('pointerdown', event => {
      if (!active || pending || !event.isTrusted || event.pointerType !== 'touch') return;
      // Leave all controls and multi-touch driving on their usual input paths.
      if (!event.isPrimary) { swipe = undefined; return; }
      const atTop = event.clientY - root.getBoundingClientRect().top <= 44;
      if (atTop && (event.target === canvas || event.target === root))
        swipe = {id: event.pointerId, x: event.clientX, y: event.clientY};
    }, {passive: true});
    root.addEventListener('pointercancel', event => {
      if (swipe?.id === event.pointerId) swipe = undefined;
    });
    root.addEventListener('pointerup', event => {
      if (!event.isTrusted || swipe?.id !== event.pointerId) return;
      const dy = event.clientY - swipe.y, dx = event.clientX - swipe.x;
      swipe = undefined;
      if (active && !pending && dy >= 80 && Math.abs(dx) <= dy / 2) {
        log('[fullscreen] Exiting on downward touch gesture.');
        requestFullscreenChange();
      }
    });
  }
  doc.addEventListener('fullscreenchange', changed);
  doc.addEventListener('fullscreenerror', event => {
    if (pending || event.target === root) failure('fullscreenerror event');
  });
  // Observe Escape only. Its default action, propagation and game cancel path
  // are unchanged, including outside fullscreen. Only missing releases are repaired.
  win.addEventListener('keydown', event => {
    if (!event.isTrusted) return;
    if (event.target === canvas || (active && event.code === 'Escape')) {
      held.set(event.code, {key: event.key, code: event.code, location: event.location});
    }
    if (active && event.code === 'Escape' && !event.repeat) {
      escapeDown = true;
      log('[fullscreen] Observed native Escape keydown; not intercepted.');
    }
  }, true);
  win.addEventListener('keyup', event => {
    if (!event.isTrusted) return;
    held.delete(event.code);
    if (escapeDown && event.code === 'Escape') {
      escapeDown = false;
      log('[fullscreen] Observed native Escape keyup.');
    }
  }, true);
  canvas.addEventListener('blur', () => releaseHeld('canvas-blur'));
  win.addEventListener('blur', () => releaseHeld('window-blur'));
  doc.addEventListener('visibilitychange', () => { if (doc.hidden) releaseHeld('page-hidden'); });
  // SDL's #window listener must not interpret Space/Enter/Tab in launcher UI
  // as driving/menu input. Retain native button behavior; Escape is not filtered.
  const toolbar = doc.getElementById('game-toolbar');
  for (const type of ['keydown', 'keyup', 'keypress']) {
    toolbar.addEventListener(type, event => {
      if (event.code !== 'Escape') event.stopPropagation();
    });
  }
  win.addEventListener('resize', () => { ++resizeEvents; fit(); });
  if (typeof win.ResizeObserver === 'function') new win.ResizeObserver(fit).observe(stage);
  if (typeof win.MutationObserver === 'function') {
    new win.MutationObserver(() => {
      fit();
      if (active) report('source-size-change');
    }).observe(canvas, {attributes: true, attributeFilter: ['width', 'height']});
  }
  // Initial state also handles a restored/fullscreen document without toggling it.
  changed();
  if (!active) message.textContent = 'Fullscreen changes display size only; internal resolution is unchanged.';
  report('ready');
  return {report};
}

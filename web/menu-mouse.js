// CSS scales the whole backing image; the fullscreen stage owns the bands.
function nfsMenuPoint(canvas, clientX, clientY) {
  const box = canvas.getBoundingClientRect();
  const u = (clientX - box.left) / box.width;
  const v = (clientY - box.top) / box.height;
  if (!(u >= 0 && u < 1 && v >= 0 && v < 1 &&
        box.width > 0 && box.height > 0 && canvas.width > 0 && canvas.height > 0)) return null;
  return [Math.floor(u * canvas.width), Math.floor(v * canvas.height)];
}

function bindNfsMenuMouse(document, canvas, send, ready = () => true, dropped, scroll) {
  let startedEarly = false;
  let gesture = null;
  let wheelToken = 0;
  let wheelPixels = 0;
  function discard(event) {
    if (ready()) return false;
    dropped?.(event.type);
    return true;
  }
  function receive(event, click) {
    if (!event.isTrusted || document.hidden || discard(event)) return;
    const point = nfsMenuPoint(canvas, event.clientX, event.clientY);
    if (point) send(...point, click ? 1 : 0);
  }
  const listArea = (x, y) => {
    const point = !document.hidden && ready() && nfsMenuPoint(canvas, x, y);
    return point && scroll.begin(...point);
  };
  canvas.addEventListener('pointermove', event => {
    if (event.pointerType === 'mouse') receive(event, false);
  }, {passive: true});
  canvas.addEventListener('pointerdown', event => {
    if (!event.isTrusted || event.isPrimary === false || event.button !== 0) return;
    startedEarly = discard(event);
    if (!startedEarly && scroll && event.pointerType === 'mouse') {
      const area = listArea(event.clientX, event.clientY);
      if (area?.token) scroll.cancel?.(area.token);
    }
  }, {passive: true});
  if (scroll) {
    // Claim a list touch before WebKit produces compatibility mouse events.
    // A row tap sends exactly one native click, with the same canvas mapping.
    canvas.addEventListener('touchstart', event => {
      if (!event.isTrusted || event.touches.length !== 1) return;
      const touch = event.changedTouches[0];
      const area = listArea(touch.clientX, touch.clientY);
      if (!event.cancelable || !area?.token) return;
      event.preventDefault();
      scroll.cancel?.(area.token);
      const scale = canvas.height / canvas.getBoundingClientRect().height;
      gesture = {id: touch.identifier, ...area, scale, x: touch.clientX,
        startY: touch.clientY, y: touch.clientY, dragged: false};
    }, {passive: false});
    function scrollTouch(event) {
      if (!event.isTrusted || !gesture) return;
      const touch = Array.from(event.changedTouches).find(t => t.identifier === gesture.id);
      if (!touch) return;
      event.preventDefault();
      const {clientX, clientY} = touch;
      const distance = (gesture.y - clientY) * gesture.scale;
      gesture.dragged ||= Math.hypot(clientX - gesture.x, clientY - gesture.startY) * gesture.scale >= 8;
      if (event.type === 'touchmove') {
        const rows = Math.trunc(distance / 16);
        if (rows && ready() && !document.hidden && scroll.move(gesture.token, rows))
          gesture.y -= rows * 16 / gesture.scale;
        return;
      }
      const area = listArea(clientX, clientY);
      if (event.type === 'touchend' && !gesture.dragged &&
          area?.token === gesture.token && area.step === gesture.step) {
        if (area.step) scroll.move(area.token, area.step);
        // A wheel step may have been drawing when the finger went down.
        // Keep that tap from selecting a row that shifted under it.
        else if (area.first === gesture.first) send(...nfsMenuPoint(canvas, clientX, clientY), 1);
      }
      gesture = null;
    }
    for (const type of ['touchmove', 'touchend', 'touchcancel'])
      canvas.addEventListener(type, scrollTouch, {passive: false});
    canvas.addEventListener('wheel', event => {
      if (!event.isTrusted || event.ctrlKey || Math.abs(event.deltaX) > Math.abs(event.deltaY)) return;
      const area = listArea(event.clientX, event.clientY);
      if (!area?.token) {
        wheelToken = wheelPixels = 0;
        return;
      }
      if (wheelToken !== area.token || wheelPixels * event.deltaY < 0) wheelPixels = 0;
      wheelToken = area.token;
      const unit = event.deltaMode === 1 ? 16 : event.deltaMode === 2 ? canvas.height : 1;
      wheelPixels += event.deltaY * unit;
      const rows = Math.trunc(wheelPixels / 32);
      if (rows && scroll.move(area.token, rows)) wheelPixels -= rows * 32;
      event.preventDefault();
    }, {passive: false});
  }
  // A click already represents a completed primary press and release. Listen
  // once and leave keyboard-generated click events on their original path.
  canvas.addEventListener('click', event => {
    if (!event.isTrusted || event.button !== 0 || event.detail <= 0) return;
    if (gesture || event.sourceCapabilities?.firesTouchEvents && scroll && listArea(event.clientX, event.clientY)?.step) return;
    if (!startedEarly) receive(event, true);
    else dropped?.(event.type);
    startedEarly = false;
  }, {passive: true});
  const clear = event => {
    gesture = null;
    wheelToken = wheelPixels = 0;
    if (!discard(event)) send(0, 0, -1);
  };
  canvas.addEventListener('blur', clear);
  document.addEventListener('fullscreenchange', clear);
  document.addEventListener('visibilitychange', event => { if (document.hidden) clear(event); });
}

if (typeof module === 'object' && module.exports)
  module.exports = {nfsMenuPoint, bindNfsMenuMouse};

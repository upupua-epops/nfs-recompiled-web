// CSS scales the whole backing image; the fullscreen stage owns the bands.
function nfsMenuPoint(canvas, clientX, clientY) {
  const box = canvas.getBoundingClientRect();
  const u = (clientX - box.left) / box.width;
  const v = (clientY - box.top) / box.height;
  if (!(u >= 0 && u < 1 && v >= 0 && v < 1 &&
        box.width > 0 && box.height > 0 && canvas.width > 0 && canvas.height > 0)) return null;
  return [Math.floor(u * canvas.width), Math.floor(v * canvas.height)];
}

function bindNfsMenuMouse(document, canvas, send) {
  function receive(event, click) {
    if (!event.isTrusted || document.hidden) return;
    const point = nfsMenuPoint(canvas, event.clientX, event.clientY);
    if (point) send(...point, click ? 1 : 0);
  }
  canvas.addEventListener('pointermove', event => {
    if (event.pointerType === 'mouse') receive(event, false);
  }, {passive: true});
  // A click already represents a completed primary press and release. Listen
  // once and leave keyboard-generated click events on their original path.
  canvas.addEventListener('click', event => {
    if (event.button === 0 && event.detail > 0) receive(event, true);
  }, {passive: true});
  const clear = () => send(0, 0, -1);
  canvas.addEventListener('blur', clear);
  document.addEventListener('fullscreenchange', clear);
  document.addEventListener('visibilitychange', () => { if (document.hidden) clear(); });
}

if (typeof module === 'object' && module.exports)
  module.exports = {nfsMenuPoint, bindNfsMenuMouse};

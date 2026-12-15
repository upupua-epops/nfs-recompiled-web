function bindNfsRoomChoices(window, document, canvas, r15 = false) {
  const layer = document.querySelector('#native-room-choices');
  const menu = layer.querySelector('[role="menu"]');
  const blocked = new Set();
  let current;
  if (r15) {
    const picture = document.querySelector('#game-picture');
    new window.ResizeObserver(([entry]) => {
      picture.style.setProperty('--native-ui', `${entry.contentRect.width / 100}px`);
    }).observe(picture);
  }

  function close(restoreFocus = true) {
    if (!current) return;
    current = undefined;
    layer.hidden = true;
    menu.replaceChildren();
    if (restoreFocus && !document.hidden) canvas.focus({preventScroll: true});
  }
  function open(title, labels, value, x, y, allowed, commit, hint = '') {
    if (current || document.hidden || !allowed() || !labels[value]) return;
    layer.style.setProperty('--choice-x', `${Math.max(0, Math.min(x + 147, 350)) * 100 / 640}%`);
    layer.style.setProperty('--choice-y', `${Math.max(100, Math.min(y, 450)) * 100 / 480}%`);
    layer.querySelector('h2').textContent = r15 ? labels[value] : title;
    layer.toggleAttribute('data-r15', r15);
    const note = layer.querySelector('p');
    note.textContent = hint;
    note.hidden = !hint;
    menu.setAttribute('aria-label', title);
    const options = labels.map((label, index) => {
      const button = document.createElement('button');
      button.type = 'button';
      button.setAttribute('role', 'menuitemradio');
      button.setAttribute('aria-checked', String(index === value));
      button.textContent = label;
      button.onclick = () => {
        close();
        if ((r15 || index !== value) && allowed()) commit(index);
      };
      return button;
    });
    const cancel = document.createElement('button');
    cancel.type = 'button';
    cancel.setAttribute('role', 'menuitem');
    cancel.className = 'room-choice-cancel';
    cancel.textContent = 'Cancel';
    cancel.onclick = () => close();
    current = [...options, cancel];
    menu.replaceChildren(...current);
    layer.hidden = false;
    options[value].focus({preventScroll: true});
  }
  layer.addEventListener('click', event => {
    if (event.target === layer) close();
  });
  window.addEventListener('keydown', event => {
    if (!current) return;
    blocked.add(event.code);
    event.stopImmediatePropagation();
    event.preventDefault();
    const index = current.indexOf(document.activeElement);
    const last = current.length - 1;
    switch (event.key) {
      case 'ArrowDown': case 'ArrowUp': case 'Tab': {
        const step = event.key === 'ArrowUp' || event.key === 'Tab' && event.shiftKey ? -1 : 1;
        current[(index + step + current.length) % current.length].focus();
        break;
      }
      case 'Home': current[0].focus(); break;
      case 'End': current[last].focus(); break;
      case 'Enter': case ' ':
        if (!event.repeat) current[index]?.click();
        break;
      case 'Escape': close(); break;
    }
  }, true);
  window.addEventListener('keyup', event => {
    if (blocked.delete(event.code)) {
      event.stopImmediatePropagation();
      event.preventDefault();
    }
  }, true);
  window.addEventListener('blur', () => { blocked.clear(); close(false); });
  document.addEventListener('visibilitychange', () => { if (document.hidden) close(false); });
  return {open, close,
    voicePanel: r15 ? document.querySelector('#native-lobby-voice') : null,
    startNote: r15 ? document.querySelector('#native-room-start-note') : null};
}

function bindNfsLobbyRoster(window, document, module, ready) {
  const panel = document.querySelector('#native-room-roster');
  const picture = document.querySelector('#game-picture');
  const hint = panel.querySelector('span');
  let pixels = 0, drag, current = '';
  function scroll(distance) {
    pixels += distance;
    const rowHeight = panel.getBoundingClientRect().height / 8;
    const steps = Math.trunc(pixels / rowHeight);
    if (!steps) return;
    pixels -= steps * rowHeight;
    module._nfs_touch_scroll_roster(steps);
  }
  panel.addEventListener('wheel', event => {
    if (event.ctrlKey || Math.abs(event.deltaX) > Math.abs(event.deltaY)) return;
    event.preventDefault();
    const height = panel.getBoundingClientRect().height;
    scroll(event.deltaY * (event.deltaMode === 1 ? height / 8 : event.deltaMode === 2 ? height : 1));
  }, {passive: false});
  panel.addEventListener('pointerdown', event => {
    if (drag || event.pointerType === 'mouse') return;
    event.preventDefault();
    panel.setPointerCapture(event.pointerId);
    pixels = 0;
    drag = {id: event.pointerId, y: event.clientY};
  });
  panel.addEventListener('pointermove', event => {
    if (drag?.id !== event.pointerId) return;
    scroll(drag.y - event.clientY);
    drag.y = event.clientY;
  });
  panel.addEventListener('lostpointercapture', event => {
    if (drag?.id === event.pointerId) drag = undefined;
  });
  window.addEventListener('keydown', event => {
    if (document.activeElement !== panel) return;
    const steps = {ArrowUp: -1, ArrowDown: 1, PageUp: -8, PageDown: 8, Home: -8, End: 8}[event.key];
    if (!steps) return;
    event.preventDefault();
    event.stopImmediatePropagation();
    module._nfs_touch_scroll_roster(steps);
  }, true);
  function update() {
    if (ready()) {
      const address = module._nfs_touch_room_roster();
      const [count, first, x, y] = new Int32Array(module.HEAPU8.buffer, address, 4);
      const carList = count > 0 && module._nfs_touch_car_list();
      picture.toggleAttribute('data-native-car-list', Boolean(carList &&
        new DataView(module.HEAPU8.buffer, carList, 4).getUint32(0, true)));
      module.nfsLobbyPing?.update(module.HEAPU8.subarray(address + 16, address + 112),
        x, y, count > 0 && !picture.hasAttribute('data-native-car-list'));
      panel.hidden = count <= 8 || picture.hasAttribute('data-native-car-list');
      const signature = `${count}:${first}:${x}:${y}`;
      if (signature !== current) {
        current = signature;
        picture.toggleAttribute('data-native-lobby', count > 0);
        panel.style.left = `${x * 100 / 640}%`;
        panel.style.top = `${(y + 18) * 100 / 480}%`;
        hint.textContent = `${first + 1}–${first + 8} / ${count}`;
        panel.setAttribute('aria-label', `Players ${first + 1} through ${first + 8} of ${count}`);
      }
    }
    window.setTimeout(update, panel.hidden ? 100 : 33);
  }
  window.setTimeout(update, 100);
}

function bindNfsLoading(document) {
  const overlay = document.querySelector('#game-loading');
  const label = overlay.querySelector('p');
  const meter = overlay.querySelector('progress');
  const start = document.querySelector('#start');
  let waitingForMenu = false;
  let skipping = false;
  function stage(message, progress) {
    overlay.hidden = false;
    label.textContent = message;
    meter.hidden = false;
    if (progress) {
      meter.max = progress.total;
      meter.value = progress.loaded;
    } else meter.removeAttribute('value');
  }
  return {
    stage,
    packageStatus(status) {
      if (!status.startsWith('Downloading data')) return;
      const bytes = status.match(/\((\d+)\/(\d+)\)$/);
      const loaded = bytes ? Number(bytes[1]) : 0;
      const total = bytes ? Number(bytes[2]) : 0;
      if (total > 0 && loaded >= total) stage('Preparing files…');
      else stage('Downloading files…', total > 0 ? {loaded, total} : null);
    },
    ready() {
      label.textContent = 'Ready to start';
      meter.hidden = true;
      start.hidden = false;
    },
    fail(message) {
      waitingForMenu = false;
      stage(message);
      meter.hidden = true;
      start.hidden = true;
    },
    start({canvas, presented, intro, skipKey, window}) {
      start.hidden = true;
      waitingForMenu = true;
      stage('Starting the game…');
      function release() {
        if (skipping) skipKey('keyup');
        skipping = false;
      }
      const skip = event => {
        if (!event.isTrusted || event.button !== 0 || event.detail <= 0 || !waitingForMenu || !intro()) return;
        event.stopImmediatePropagation();
        if (skipping) return;
        skipping = true;
        skipKey('keydown');
      };
      canvas.addEventListener('click',skip,true);
      window.addEventListener('blur',release);
      document.addEventListener('visibilitychange',release);
      function waitForMenu() {
        const menu = presented();
        const movie = intro();
        if (!movie) release();
        if (!waitingForMenu || menu) {
          release();
          canvas.removeEventListener('click',skip,true);
          window.removeEventListener('blur',release);
          document.removeEventListener('visibilitychange',release);
          if (waitingForMenu) overlay.hidden = true;
          waitingForMenu = false;
          return;
        }
        if (movie) overlay.hidden = true;
        window.requestAnimationFrame(waitForMenu);
      }
      window.requestAnimationFrame(waitForMenu);
    }
  };
}

function bindNfsNativeName(window, document, canvas, module, ready, log = () => {}) {
  const form = document.querySelector('#native-name-form');
  const input = document.querySelector('#native-name');
  const buttons = Array.from(form.querySelectorAll('[data-name-action]'));
  let view = null;
  let editing = false;
  let composing = false;
  let pending = false;
  let deferred;
  let press;
  let padEditing = false, padCharacter = 0;
  const padPrompt = document.querySelector('#xbox-name-entry');
  const alphabet = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -_';

  function bounds(element, [x, y, right, bottom]) {
    element.style.left = `${100 * x / 640}%`;
    element.style.top = `${100 * y / 480}%`;
    element.style.width = `${100 * (right - x) / 640}%`;
    element.style.height = `${100 * (bottom - y) / 480}%`;
  }

  function read() {
    if (!ready() || !module._nfs_touch_name_view) return null;
    const p = module._nfs_touch_name_view();
    const heap = module.HEAPU8;
    const d = new DataView(heap.buffer, p);
    const token = d.getUint32(0, true), kind = d.getUint32(4, true);
    if (!kind) return null;
    const limit = d.getUint32(8, true), status = d.getUint32(12, true);
    const field = Array.from({length: 4}, (_, i) => d.getFloat32(16 + i * 4, true));
    const buttons = Array.from({length: 8}, (_, i) => d.getInt32(32 + i * 4, true));
    return {token, kind, limit, field, buttons, busy: !!(status & 0x100),
      text: String.fromCharCode(...heap.subarray(p + 64, p + 64 + (status & 0xff)))};
  }
  function reset() {
    if (document.activeElement === input) canvas.focus({preventScroll: true});
    input.removeAttribute('data-editing');
    editing = composing = pending = false;
    deferred = press = undefined;
    padEditing = false;
    if (padPrompt) padPrompt.hidden = true;
  }
  function render() {
    const next = read();
    if (next?.token !== view?.token || pending && !next?.busy) reset();
    view = next;
    input.hidden = !view || pending;
    for (const [i, button] of buttons.entries()) {
      const rect = view?.buttons.slice(i * 4, i * 4 + 4);
      button.hidden = !rect || (!editing && !pending) || rect[2] <= rect[0] || rect[3] <= rect[1];
      if (!button.hidden) bounds(button, rect);
    }
    if (view) {
      bounds(input, view.field);
      input.maxLength = view.limit;
      input.setAttribute('aria-label', view.kind === 2 ? 'Room name' : 'Player name');
      if (!editing && input.value !== view.text) input.value = view.text;
    }
    window.requestAnimationFrame(render);
  }
  function action(cancel, origin) {
    if (!view || pending) return;
    const current = read();
    if (current?.token !== view.token || current.busy) return;
    if (!cancel && composing) {
      if (origin === 'dialog-button' || origin === 'canvas-button') {
        deferred = {token: current.token, origin};
        input.blur();
      }
      return;
    }
    deferred = undefined;
    const value = cancel ? [] : Array.from(input.value, c => c.charCodeAt(0)).filter(c => c >= 32 && c <= 255).slice(0, view.limit);
    module.HEAPU8.set(value, module._nfs_touch_name_buffer());
    if (!module._nfs_touch_name_action(view.token, cancel ? 2 : 1, value.length)) return;
    if (view.kind === 2) log('[touch-room-name]', view.token, origin,
      cancel ? 'cancel' : 'confirm', cancel ? '' : JSON.stringify(String.fromCharCode(...value)));
    pending = true;
    if (padPrompt) padPrompt.hidden = true;
    canvas.focus({preventScroll: true});
    input.hidden = true;
  }
  input.addEventListener('focus', () => {
    if (!view) return;
    if (!editing) input.value = read()?.text ?? view.text;
    input.setAttribute('data-editing', '');
    editing = true;
  });
  input.addEventListener('input', () => {
    if (view && !pending) editing = true;
  });
  input.addEventListener('compositionstart', () => { composing = true; });
  input.addEventListener('compositionend', () => {
    composing = false;
    const confirmation = deferred;
    if (confirmation) window.setTimeout(() => {
      if (deferred === confirmation && read()?.token === confirmation.token)
        action(false, confirmation.origin);
    }, 0);
  });
  input.addEventListener('beforeinput', event => {
    if (event.inputType !== 'insertLineBreak' && event.inputType !== 'insertParagraph') return;
    event.preventDefault();
    action(false, 'input-done');
  });
  for (const type of ['keydown', 'keypress', 'keyup']) window.addEventListener(type, event => {
    if (event.target !== input) return;
    event.stopImmediatePropagation();
    if (type !== 'keydown' || event.isComposing || composing) return;
    if (event.key === 'Enter' || event.key === 'Escape') {
      event.preventDefault();
      action(event.key === 'Escape', 'key');
    }
  }, true);
  for (const button of buttons) {
    button.addEventListener('pointerdown', event => {
      if (event.isPrimary === false || event.button !== 0 || !view) return;
      event.preventDefault();
      press = {button, pointer: event.pointerId, token: view.token};
      button.setPointerCapture?.(event.pointerId);
    });
    button.addEventListener('pointercancel', event => {
      if (press?.pointer === event.pointerId) press = undefined;
    });
    button.addEventListener('pointerup', event => {
      if (press?.button !== button || press.pointer !== event.pointerId) return;
      const {token} = press;
      press = undefined;
      const rect = button.getBoundingClientRect();
      if (view?.token === token && event.clientX >= rect.left && event.clientX < rect.right &&
          event.clientY >= rect.top && event.clientY < rect.bottom) {
        event.preventDefault();
        action(button.dataset.nameAction === 'cancel', 'dialog-button');
      }
    });
    button.addEventListener('click', event => {
      if (event.detail === 0 && button.type === 'submit') return; // Implicit form submission.
      event.preventDefault();
      action(button.dataset.nameAction === 'cancel', 'dialog-button');
    });
  }
  form.addEventListener('submit', event => {
    event.preventDefault();
    action(false, 'form-done');
  });
  window.requestAnimationFrame(render);
  function pointer(x, y) {
    if (!editing || !view) return false;
    if (pending) return true;
    for (let i = 0; i < 2; ++i) {
      const [left, top, right, bottom] = view.buttons.slice(i * 4, i * 4 + 4);
      if (x >= left && x < right && y >= top && y < bottom) {
        action(i === 1, 'canvas-button');
        return true;
      }
    }
    return false;
  }
  function pad(actionName) {
    if (!view || pending || !padPrompt) return false;
    if (actionName === 'back' || actionName === 'done' || actionName === 'accept' && !padEditing) {
      action(actionName === 'back', 'controller');
      return true;
    }
    if (actionName === 'edit' && !padEditing) {
      input.focus({preventScroll: true});
      padEditing = true;
      padCharacter = 0;
    } else if (padEditing) {
      const step = {left: -1, right: 1, up: -10, down: 10}[actionName] || 0;
      padCharacter = (padCharacter + step + alphabet.length) % alphabet.length;
      if (actionName === 'accept' && input.value.length < view.limit) input.value += alphabet[padCharacter];
      if (actionName === 'edit') input.value = input.value.slice(0, -1);
    }
    if (padEditing) {
      const character = alphabet[padCharacter] === ' ' ? 'Space' : alphabet[padCharacter];
      padPrompt.textContent = 'Character: ' + character + '  ·  D-pad: choose  ·  A: add  ·  X: delete  ·  Menu: done  ·  B: cancel';
      padPrompt.hidden = false;
    }
    return true;
  }
  return {pointer, pad, hasName: () => !!view && !pending};
}

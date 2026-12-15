function bindNfsGlobalChat(win, doc, module) {
  const panel = doc.getElementById('global-chat');
  const strip = doc.getElementById('game-fullscreen-panels');
  const toolbar = panel.parentElement;
  const form = panel.querySelector('form');
  const input = panel.querySelector('input');
  const history = panel.querySelector('ol');
  const count = panel.querySelector('#global-chat-count');
  const status = panel.querySelector('#global-chat-status');
  const decoder = new TextDecoder();
  const nativeDecoder = new TextDecoder('windows-1252');
  const encoder = new TextEncoder();
  // EA's English Player 1 default, before the native name editor writes a profile.
  const defaultName = 'Player1';
  const session = Array.from(win.crypto.getRandomValues(new Uint8Array(16)),
    value => value.toString(16).padStart(2, '0')).join('');
  const endpoint = new URL('/netipx1/ipx17b', win.location.href);
  endpoint.protocol = win.location.protocol === 'https:' ? 'wss:' : 'ws:';
  const timeFormat = new Intl.DateTimeFormat('en', {hour: '2-digit', minute: '2-digit'});
  let socket, retry, names, active = false, sleeping = false, connected = false, joinedName = '', retries = 0;

  function nativeName() {
    const ptr = module._nfs_global_player_name?.();
    if (!ptr) return defaultName;
    const bytes = module.HEAPU8.slice(ptr, ptr + 10);
    const end = bytes.indexOf(0);
    return nativeDecoder.decode(end < 0 ? bytes : bytes.subarray(0, end)).trim() || defaultName;
  }
  function send(value) {
    if (socket?.readyState !== WebSocket.OPEN || socket.bufferedAmount > 4096) return false;
    socket.send(encoder.encode(JSON.stringify(value)));
    return true;
  }
  function placePanel() {
    const destination = doc.fullscreenElement === strip.parentElement ? strip : toolbar;
    if (panel.parentElement !== destination) destination.append(panel);
  }
  function focusGame() {
    if (!doc.hidden) module.canvas.focus({preventScroll: true});
  }
  function checkName() {
    if (!connected) return false;
    const name = nativeName();
    if (name !== joinedName) {
      if (!send({type: 'name', name})) return false;
      joinedName = name;
    }
    return true;
  }
  function receive(event) {
    let value;
    try { value = JSON.parse(decoder.decode(event.data)); }
    catch { return; }
    if (!value || typeof value !== 'object') return;
    if (value.type === 'ready' || value.type === 'presence') {
      if (!Number.isInteger(value.count) || value.count < 0 || value.count > 192) return;
      count.textContent = value.count + (value.count === 1 ? ' player online' : ' players online');
      if (value.type === 'ready') {
        connected = true;
        panel.hidden = false;
        retries = 0;
        placePanel();
        status.textContent = '';
        checkName();
      }
    } else if (value.type === 'message' && typeof value.name === 'string' &&
        typeof value.text === 'string' && Number.isFinite(value.time)) {
      const row = doc.createElement('li');
      const timestamp = doc.createElement('time');
      const name = doc.createElement('strong');
      const message = doc.createElement('span');
      timestamp.textContent = timeFormat.format(value.time);
      name.textContent = value.name;
      message.textContent = value.text;
      row.append(timestamp, name, message);
      const follow = history.scrollHeight - history.scrollTop - history.clientHeight < 24;
      if (history.children.length === 40) history.firstElementChild.remove();
      history.append(row);
      if (follow) history.scrollTop = history.scrollHeight;
    } else if (value.type === 'slow') status.textContent = 'Please wait before sending another message.';
  }
  function disconnect() {
    clearTimeout(retry);
    connected = false;
    if (panel.contains(doc.activeElement)) focusGame();
    panel.hidden = true;
    history.replaceChildren();
    if (!socket) return;
    const prior = socket;
    socket = null;
    prior.onopen = prior.onmessage = prior.onclose = null;
    prior.close();
  }
  function connect() {
    if (!active || sleeping || socket) return;
    history.replaceChildren();
    const current = socket = new WebSocket(endpoint, 'nfs-chat-v1');
    current.binaryType = 'arraybuffer';
    current.onopen = () => {
      joinedName = nativeName();
      send({type: 'join', session, name: joinedName});
    };
    current.onmessage = receive;
    current.onclose = () => {
      if (socket !== current) return;
      disconnect();
      if (active && !sleeping)
        retry = setTimeout(connect, Math.min(15000, 500 * 2 ** Math.min(retries++, 5)));
    };
  }
  doc.addEventListener('fullscreenchange', placePanel);
  win.addEventListener('pagehide', () => { sleeping = true; disconnect(); });
  win.addEventListener('pageshow', () => { sleeping = false; connect(); });
  for (const type of ['keydown', 'keyup', 'keypress']) panel.addEventListener(type, event => {
    event.stopPropagation();
    if (event.key === 'Escape') {
      event.preventDefault();
      if (type === 'keyup') focusGame();
    }
  });
  form.addEventListener('submit', event => {
    event.preventDefault();
    const text = input.value.trim();
    if (!text || !checkName() || !send({type: 'send', text})) return;
    input.value = '';
    status.textContent = '';
    focusGame();
  });
  return {
    start() {
      if (active) return;
      active = true;
      names = setInterval(checkName, 300);
      connect();
    },
    stop() { active = false; clearInterval(names); disconnect(); },
  };
}

function createNfsLobbyPing(document) {
  const panel = document.getElementById('native-room-ping');
  const cells = Array.from({length: 8}, (_, row) => {
    const cell = panel.appendChild(document.createElement('span'));
    cell.style.setProperty('--ping-row', row);
    return cell;
  });
  let connected = false;
  let values = new Map();
  let expires = 0;
  const clear = () => { values.clear(); expires = 0; panel.hidden = true; };
  return {
    open() { clear(); connected = true; },
    close() { clear(); connected = false; },
    receive(bytes) {
      if (bytes[2] > 16 || bytes.length !== 3 + bytes[2] * 14) return;
      const next = new Map();
      for (let offset = 3; offset < bytes.length; offset += 14) {
        const key = rowKey(bytes.subarray(offset, offset + 12));
        next.set(key, next.has(key) ? 0 : bytes[offset + 12] * 256 + bytes[offset + 13]);
      }
      values = next;
      expires = performance.now() + 22000;
    },
    update(view, x, y, visible) {
      panel.hidden = !visible || !connected;
      if (panel.hidden) return;
      // EA starts the name at x+2 and the car column at x+96.
      panel.style.left = ((x + 92) / 6.4) + '%';
      panel.style.top = ((y + 23) / 4.8) + '%';
      for (const [row, cell] of cells.entries()) {
        const profile = view.subarray(row * 12, row * 12 + 12);
        cell.hidden = profile[0] === 255;
        const ms = performance.now() < expires && values.get(rowKey(profile));
        const text = ms ? ms + ' ms' : '—';
        if (cell.textContent !== text) cell.textContent = text;
        cell.dataset.quality = !ms ? '' : ms <= 70 ? 'good' : ms <= 140 ? 'fair' : 'poor';
      }
    },
  };
  function rowKey(bytes) {
    const end = bytes.indexOf(0, 1);
    return formatNode(bytes.subarray(0, end < 0 ? bytes.length : end));
  }
}

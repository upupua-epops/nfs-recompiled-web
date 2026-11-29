// Direct reads are scoped to the current native Games Available generation.
function installRoomDirectory(module, toolbar, log) {
  const status = document.createElement('p');
  status.id = 'room-directory-status';
  status.setAttribute('role', 'status');
  status.hidden = true;
  toolbar.append(status);

  function text(message) {
    status.hidden = !message;
    status.textContent = message;
  }

  async function get(path) {
    const controller = new AbortController();
    const deadline = setTimeout(() => controller.abort(), 650);
    try {
      const response = await fetch(path, {cache: 'no-store', signal: controller.signal});
      if (!response.ok) throw Error('Room directory HTTP ' + response.status);
      return await response.json();
    } finally {
      clearTimeout(deadline);
    }
  }

  const directory = '/netipx1/rooms';
  const clock = () => (performance.timeOrigin + performance.now()).toFixed(3);
  const bytes = value => value.match(/../g).map(part => parseInt(part, 16));
  const valid = room => room && /^[0-9a-f]{32}$/.test(room.id) &&
    /^[0-9a-f]{12}$/.test(room.host) && /^[A-Za-z0-9][A-Za-z0-9 _-]{0,10}$/.test(room.name) &&
    Array.isArray(room.attributes) && room.attributes.length === 4 &&
    room.attributes.every(value => Number.isInteger(value) && value >= 0 && value <= 255);

  module.readRoomDirectory = async generation => {
    log('[ipx-directory] request', 'generation=' + generation, 'ms=' + clock());
    try {
      const {rooms} = await get(directory);
      if (!Array.isArray(rooms) || rooms.length > 2 || !rooms.every(valid) ||
          !rooms.every(room => Number.isInteger(room.humans) && Number.isInteger(room.capacity) &&
            room.humans >= 0 && room.humans <= room.capacity && room.capacity <= 16 && room.capacity > 0) ||
          new Set(rooms.map(room => room.id)).size !== rooms.length ||
          new Set(rooms.map(room => room.host)).size !== rooms.length)
        throw Error('Invalid room directory');
      const buffer = module._nfs_ipx_directory_buffer();
      rooms.forEach((room, index) => {
        const slot = new Uint8Array(40);
        slot.set(bytes(room.id), 0);
        slot.set(bytes(room.host), 16);
        slot.set(new TextEncoder().encode(room.name), 22);
        slot.set(room.attributes, 34);
        slot.set([room.humans, room.capacity], 38);
        module.HEAPU8.set(slot, buffer + index * slot.length);
      });
      if (module._nfs_ipx_directory_result(generation, rooms.length)) {
        text('');
        log('[ipx-directory] response', 'generation=' + generation, 'rooms=' + rooms.length, 'ms=' + clock());
      }
    } catch (error) {
      if (module._nfs_ipx_directory_result(generation, -1)) {
        text('Could not query dedicated rooms. Use Refresh Game List to retry.');
        log('[ipx-directory] failure', 'generation=' + generation, 'ms=' + clock(), String(error));
      }
    }
  };

  module.checkRoomDirectoryJoin = async (ticket, word0, word1, word2, word3, first, last) => {
    const id = new DataView(new ArrayBuffer(16));
    [word0, word1, word2, word3].forEach((value, index) => id.setUint32(4*index, value, true));
    const host = new DataView(new ArrayBuffer(6));
    host.setUint32(0, first, true);
    host.setUint16(4, last, true);
    const roomId = formatNode(new Uint8Array(id.buffer));
    let allowed = false;
    try {
      const {rooms} = await get(directory + '/' + roomId);
      allowed = Array.isArray(rooms) && rooms.length === 1 && valid(rooms[0]) &&
        rooms[0].id === roomId && rooms[0].host === formatNode(new Uint8Array(host.buffer));
    } catch {}
    if (module._nfs_ipx_directory_join_result(ticket, Number(allowed))) {
      if (!allowed) text('That room is no longer available. Refresh Game List.');
      log('[ipx-directory] join', 'id=' + roomId, 'allowed=' + Number(allowed), 'ms=' + clock());
    }
  };

  module.clearRoomDirectoryNotice = () => text('');
  module._nfs_ipx_directory_enable();
}

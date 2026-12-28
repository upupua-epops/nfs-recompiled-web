function formatNode(bytes) {
  return Array.from(bytes, b => b.toString(16).padStart(2, '0')).join('');
}

async function checkIpxVehicleData(module, expected, log) {
  const name = '/game/vehicle-addons.json';
  const present = module.FS.analyzePath(name).exists;
  if (!present && !expected) return null;
  const mismatch = () => new Error('IPX vehicle or track data mismatch. Reopen the page served by the same dedicated HOST.');
  if (!present || !expected) throw mismatch();
  const data = JSON.parse(module.FS.readFile(name, {encoding: 'utf8'}));
  if (data.schema !== 1 || data.sha256 !== expected) throw mismatch();
  const hash = async bytes => Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', bytes)),
    byte => byte.toString(16).padStart(2, '0')).join('');
  const files = {};
  for (const path of data.files) files[path] = await hash(module.FS.readFile('/game/' + path));
  const digest = await hash(new TextEncoder().encode(JSON.stringify(files)));
  if (digest !== expected) throw mismatch();
  log?.('[ipx-vehicle-data] client MEMFS sha256=' + digest + ' files=' + data.files.length +
    ' trackFiles=' + data.files.filter(file => file.startsWith('gamedata/tracks/')).length);
  return digest;
}

function bindUnifiedIpxTransport(connect, onError) {
  let requested = false, close = null, updating = false;
  return async wanted => {
    if (requested === wanted) return;
    requested = wanted;
    if (updating) return;
    updating = true;
    try {
      while (requested !== Boolean(close)) {
        if (requested) {
          try { close = await connect(); }
          catch (error) {
            if (requested) onError(error);
            return;
          }
        } else {
          await close();
          close = null;
        }
      }
    } finally {
      updating = false;
    }
  };
}

function connectNetIpx(module, url, log, room = null, legacyRoomRoster = false, touchPreview = false, packagedOrigin = null) {
  return new Promise((resolve, reject) => {
    const endpoint = new URL(url);
    const ipxNine = endpoint.pathname === '/netipx1/ipx9';
    const expandedLobby = endpoint.pathname === '/netipx1/ipx17b';
    const dedicatedLobby = expandedLobby || endpoint.pathname === '/netipx1/ipx17a';
    const touchEndpoint = touchPreview && expandedLobby &&
      endpoint.host === location.host && endpoint.protocol === (location.protocol === 'https:' ? 'wss:' : 'ws:') &&
      (endpoint.protocol === 'wss:' || (endpoint.hostname === '127.0.0.1' &&
        ['8096', '8099', '8100'].includes(endpoint.port)));
    const packagedLobby = expandedLobby && endpoint.origin === packagedOrigin &&
      (endpoint.protocol === 'wss:' || endpoint.protocol === 'ws:' && endpoint.hostname === '127.0.0.1') &&
      !endpoint.username && !endpoint.password && !endpoint.hash;
    const loopbackLobby = endpoint.protocol === 'ws:' && endpoint.hostname === '127.0.0.1' &&
      (expandedLobby ? ['8067', '8068', '8069', '8074', '8075', '8076', '8077', '8078', '8079', '8081', '8088'].includes(endpoint.port) : endpoint.port === '8064');
    if (room && !dedicatedLobby && !(ipxNine && endpoint.port === '8065')) {
      reject(new Error('Room controls require the dedicated loopback profile'));
      return;
    }
    if (ipxNine && (endpoint.protocol !== 'ws:' || endpoint.hostname !== '127.0.0.1' ||
        !['8060', '8063', '8065'].includes(endpoint.port) || typeof module._nfs_ipx16b_enable !== 'function' ||
        !module._nfs_ipx16b_enable())) {
      reject(new Error('IPX9 requires an isolated loopback MEMFS build'));
      return;
    }
    const enableLobby = legacyRoomRoster ? module._nfs_ipx16b_enable : module._nfs_ipx17a_lobby_capacity_enable;
    if (dedicatedLobby && (!(loopbackLobby || touchEndpoint || packagedLobby) ||
        (legacyRoomRoster && (!expandedLobby || !room)) ||
        typeof enableLobby !== 'function' || !enableLobby())) {
      reject(new Error('Dedicated IPX requires the matching preview endpoint'));
      return;
    }
    const lobbyPing = Boolean(module.nfsLobbyPing && packagedLobby);
    const socket = lobbyPing ? new WebSocket(url, 'nfs-ipx-ui-v1') : new WebSocket(url);
    const closeConversionTransport = () => socket.close(1000);
    if (room && module.nfsRoomTracks) module.closeConversionTransport = closeConversionTransport;
    socket.binaryType = 'arraybuffer';
    const receiveBuffer = module._nfs_ipx_buffer();
    const sendBuffer = module._nfs_ipx_output_buffer();
    let ready = false;
    let localNode = '', joinTraces = 0;
    const netIpx2 = endpoint.pathname.endsWith('/ipx2') || ipxNine || dedicatedLobby;
    const traceJoin = log && ((edge, bytes, egress) => {
      const size = bytes.length - 11;
      if (!netIpx2 || (size !== 140 && size !== 36 && size !== 14) || joinTraces++ >= 48) return;
      const remote = formatNode(bytes.subarray(0, 6));
      const srcPort = (bytes[6] * 256 + bytes[7]).toString(16);
      const dstPort = (bytes[8] * 256 + bytes[9]).toString(16);
      let id = 2166136261;
      for (let i = 11; i < bytes.length; i++) id = Math.imul(id ^ bytes[i], 16777619);
      log('[netipx2] Join packet', edge, 'src=' + (egress ? localNode : remote) + ':' + srcPort,
        'dst=' + (egress ? remote : localNode) + ':' + dstPort, 'size=' + size,
        'id=' + (id >>> 0).toString(16).padStart(8, '0'), 'ms=' + performance.now().toFixed(3));
    });
    let resolveClosed;
    const closed = new Promise(resolve => { resolveClosed = resolve; });
    const deadline = setTimeout(() => socket.close(), 8000); // Connection setup only.
    const drainOutgoing = () => {
      if (module.netIpxDrain !== scheduleDrain) return;
      for (let size; (size = module._nfs_ipx_pop());) {
        if (socket.readyState !== WebSocket.OPEN || socket.bufferedAmount > 128 * 1024) {
          module._nfs_ipx_offline();
          socket.close();
          break;
        }
        // Copy out of shared WASM memory before calling WebSocket.send.
        const bytes = module.HEAPU8.slice(sendBuffer, sendBuffer + size);
        module.netIpxObserveSend?.(bytes);
        socket.send(bytes);
        room?.observeNativeSend?.(bytes);
        traceJoin?.('ws-sent', bytes, true);
      }
    };
    // Emscripten can deliver the worker's wakeup during a socket-mutex wait
    // in a main-thread WASM call. Drain after that call unwinds.
    const scheduleDrain = () => queueMicrotask(drainOutgoing);
    module.netIpxDrain = scheduleDrain;
    socket.onmessage = (event) => {
      if (!(event.data instanceof ArrayBuffer)) { socket.close(); return; }
      const bytes = new Uint8Array(event.data);
      if (ready && lobbyPing && bytes[0] === 0x17 && bytes[1] === 0x43) {
        module.nfsLobbyPing.receive(bytes);
        return;
      }
      if (ready && room && bytes[0] === 0x17 && bytes[1] === 0x44) {
        room.receiveTracks?.(bytes);
        return;
      }
      if (ready && room && bytes[0] === 0x17 && (bytes[1] === 0x41 || bytes[1] === 0x42)) {
        room.receive(bytes);
        return;
      }
      if ((!ready && (bytes.length !== 6 || bytes[0] !== 2 || bytes[1] !== 0)) ||
          (ready && (bytes.length < 11 || bytes.length > 1477))) { socket.close(); return; }
      if (ready) traceJoin?.('ws-received', bytes, false);
      module.HEAPU8.set(bytes, receiveBuffer);
      module._nfs_ipx_input(bytes.length);
      if (!ready) {
        clearTimeout(deadline);
        ready = true;
        if (log || lobbyPing || module.nfsRoomTracks) localNode = formatNode(bytes);
        module.nfsRoomTracks?.setLocalNode?.(localNode);
        if (lobbyPing) module.nfsLobbyPing.open(localNode);
        log?.('[netipx1] ready', new URL(url).pathname, 'node=' + localNode);
        room?.open(packet => {
          if (socket.readyState !== WebSocket.OPEN || socket.bufferedAmount > 128 * 1024) return false;
          socket.send(packet);
          return true;
        });
        resolve(() => { socket.close(1000); return closed; });
      }
    };
    socket.onerror = () => socket.close();
    socket.onclose = () => {
      clearTimeout(deadline);
      if (module.closeConversionTransport === closeConversionTransport)
        delete module.closeConversionTransport;
      module._nfs_ipx_offline();
      if (lobbyPing) module.nfsLobbyPing.close();
      room?.close?.();
      resolveClosed();
      log?.('[netipx1] relay closed');
      if (!ready) reject(new Error('Connect the NET-IPX-1 relay before starting'));
    };
  });
}

function createIpxRoomControls(module, toolbar, log, playerCreatesRoom = false, namedRooms = false,
                               lobbyTraffic = false, roomRestart = false, nativeJoin = false, choices = null,
                               nativeLists = false, productionUi = false, conversionAvailable = false) {
  const voice = namedRooms && typeof createIpxLobbyVoice === 'function'
    ? createIpxLobbyVoice(module, toolbar, log, Boolean(choices), choices?.voicePanel) : null;
  module.nfsLobbyVoice = voice;
  if (voice) installNativeVoiceRow(module, nativeLists);
  module._nfs_ipx_voice_focus_audit?.(Number(new URLSearchParams(location.search).get('inputAudit') === '1'));
  const nativeSettings = namedRooms && typeof module._nfs_ipx18b_lobby_status === 'function';
  if (lobbyTraffic && (!nativeSettings || module._nfs_ipx18b_enable_lobby_traffic?.() !== 1))
    throw Error('Expected the native dedicated Traffic row');
  if (roomRestart && (!nativeSettings || typeof module._nfs_ipx18b_restart_owner !== 'function'))
    throw Error('Expected native dedicated Restart');
  if (nativeJoin && !nativeSettings) throw Error('Expected the native dedicated room menu');
  if (namedRooms) {
    const enabled = module._nfs_ipx17d_named_room_frontend(Number(nativeJoin));
    if (nativeJoin && enabled !== 1) throw Error('Expected native dedicated Join');
  }
  const trafficRequest = 41, trafficResult = 57, trafficState = 58;
  let trafficLevel, pendingTraffic;
  const nativePlayerUi = productionUi && nativeJoin && nativeSettings && playerCreatesRoom;
  const panel = document.createElement(nativePlayerUi ? 'div' : 'fieldset');
  if (nativePlayerUi) panel.id = 'player-room-actions';
  panel.hidden = true;
  panel.innerHTML = `${nativePlayerUi ? '' : '<legend>Race room</legend><button type="button" id="room-create" hidden>Create</button>'}
    ${nativeSettings ? '' : `<label>Track <select id="room-track"><option value="0">Hometown</option><option value="1">Track 2</option></select></label>
    <label>Mode <select id="room-mode"><option value="0">Single Race</option><option value="3">Hot Pursuit</option></select></label>
    <button type="button" id="room-start">Start race</button>`}
    <button type="button" id="room-return" hidden>Return to lobby</button>
    <button type="button" id="room-end" hidden>End race for everyone</button>
    <span id="room-status" role="status"></span>`;
  toolbar.append(panel);
  const track = panel.querySelector('#room-track'), mode = panel.querySelector('#room-mode');
  const create = nativePlayerUi ? document.createElement('button') : panel.querySelector('#room-create');
  const nameDialog = namedRooms && !nativeSettings ? document.createElement('dialog') : null;
  if (nameDialog) {
    nameDialog.id = 'room-name-dialog';
    nameDialog.innerHTML = `<form><label>Room name
      <input id="room-name" required maxlength="11" pattern="[A-Za-z0-9][A-Za-z0-9 _\\-]{0,10}" autocomplete="off">
      </label><button type="submit">Create</button><button type="button">Cancel</button></form>`;
    panel.append(nameDialog);
    module.showIpxRoomName = () => {
      if (create.hidden || create.disabled || nameDialog.open) return;
      nameDialog.querySelector('input').value = '';
      nameDialog.showModal();
    };
    nameDialog.querySelector('button[type="button"]').onclick = () => nameDialog.close();
    nameDialog.querySelector('form').onsubmit = event => {
      event.preventDefault();
      const name = nameDialog.querySelector('input').value.trim();
      if (!/^[A-Za-z0-9][A-Za-z0-9 _-]{0,10}$/.test(name)) return;
      if (request(5, 0, new TextEncoder().encode(name))) create.disabled = true;
      nameDialog.close();
    };
  }
  if (namedRooms) create.style.display = 'none';
  if (namedRooms && !nativeJoin) {
    const joinDialog = document.createElement('dialog');
    joinDialog.id = 'room-join-dialog';
    joinDialog.innerHTML = `<form><label>Room <select required></select></label>
      <button type="submit">Join</button><button type="button">Cancel</button></form>`;
    panel.append(joinDialog);
    const list = joinDialog.querySelector('select');
    const join = joinDialog.querySelector('button[type="submit"]');
    let choices = [];
    module.showIpxRoomChoices = records => {
      if (nameDialog?.open || joinDialog.open) return;
      choices = records.flatMap(([first, last, ...words]) => {
        if (!first && !last) return [];
        const bytes = new DataView(new ArrayBuffer(12));
        words.forEach((word, index) => bytes.setUint32(index * 4, word, true));
        const name = new TextDecoder().decode(bytes.buffer).split('\0', 1)[0];
        return /^[A-Za-z0-9][A-Za-z0-9 _-]{0,10}$/.test(name) ? [{first, last, name}] : [];
      });
      list.replaceChildren(...choices.map(({name}, index) => new Option(name, index)));
      join.disabled = choices.length === 0;
      joinDialog.showModal();
    };
    joinDialog.querySelector('button[type="button"]').onclick = () => joinDialog.close();
    joinDialog.querySelector('form').onsubmit = event => {
      event.preventDefault();
      const selected = choices[list.selectedIndex];
      if (!selected) return;
      module._nfs_ipx17d_select_room(selected.first, selected.last);
      log?.('[room-join-selected]', selected.name);
      joinDialog.close();
    };
  }
  const start = panel.querySelector('#room-start'), status = panel.querySelector('#room-status');
  const end = panel.querySelector('#room-end');
  const returnButton = panel.querySelector('#room-return');
  function updateRoomStatus(message, diagnosticsOnly = false) {
    status.textContent = nativePlayerUi && diagnosticsOnly ? '' : message;
    if (nativePlayerUi) panel.hidden = end.hidden && returnButton.hidden && !status.textContent;
  }
  const returnOp = 10;
  let send, timer, endTimeout, serial = 0, lastStatus = 0, transportState = 0;
  let pendingCreate, assignedCreate;
  const cancelCreate = () => {
    const current = pendingCreate ?? assignedCreate;
    if (current) module._nfs_ipx17d_cancel_created_room(current.attempt);
    pendingCreate = assignedCreate = undefined;
  };
  let endRequest = 0, exitAction = 0, racing = false, confirmExit = 0;
  const request = (op, value = 0, suffix = []) => {
    serial = serial % 255 + 1;
    return send?.(Uint8Array.of(0x17, 0x41, op, serial, value, ...suffix)) ? serial : 0;
  };
  const choiceSound = () => module._nfs_touch_room_choice_sound?.();
  const creatorStatus = result => [2, 4, 7, 8, 10].includes(result);
  if (choices) {
    const mayEdit = () => Boolean(send && !racing && creatorStatus(lastStatus));
    module.openNativeLobbyChoices = (op, x, y) => {
      if (op === trafficRequest && lobbyTraffic && trafficLevel !== undefined) {
        choices.open('Traffic', ['Off', 'Original', 'Medium', 'High', 'Rush Hour'], trafficLevel, x, y,
          mayEdit, value => {
            if (pendingTraffic) return;
            const id = request(trafficRequest, value);
            if (id) pendingTraffic = {id, value};
          });
      } else if (op === 2 && voice) {
        const current = voice.modeChoices();
        const labels = ['Full', 'Team', 'Proximity', 'Off'];
        if (current) choices.open('Voice Chat', current.modes.map(mode => labels[mode]),
          current.modes.indexOf(current.mode), x, y,
          () => mayEdit() && voice.modeChoices()?.revision === current.revision,
          index => voice.setMode(current.modes[index], choiceSound));
      }
    };
  }
  module.netIpxRoomRequest = request;
  module.proposeNativeRoomSeries = (entrants, choices) => {
    if (!send || racing || !creatorStatus(lastStatus)) return false;
    return module.nfsRoomTracks?.propose(send, 1, entrants, choices) ?? false;
  };
  module.saveNativeRoomEvent = (mode, variants, tracks, laps, nativeMode) => {
    const conversion = mode === 4 && conversionAvailable;
    if (!send || racing || !creatorStatus(lastStatus) || (!conversion && ![1, 2].includes(mode)) ||
        !Array.isArray(tracks))
      return false;
    const requiredMode = conversion ? 3 : 0;
    if (nativeMode !== requiredMode && !request(2, requiredMode)) return false;
    return module.nfsRoomTracks?.propose(send, mode, conversion || mode === 1 ? 2 : tracks.length + 1,
      tracks.map(row => ({row, variants})), laps || null) ?? false;
  };
  module.selectNativeRoomTrack = (row, mode, variants) => {
    if (!send || racing || !creatorStatus(lastStatus)) return;
    const active = module.nfsRoomTracks?.draft();
    if (conversionAvailable && active?.mode === 4) {
      module.nfsRoomTracks.propose(send, 4, 2, [{row, variants}], active.laps);
      return;
    }
    if (row < 2) {
      module.nfsRoomTracks?.clear(send);
      request(3, row);
      return;
    }
    module.nfsRoomTracks?.propose(send, mode, 2, [{row, variants}]);
  };
  if (nativeSettings) {
    module.createNativeIpxRoom = (first, second, third, attempt = 0) => {
      if (!send || transportState || create.disabled || pendingCreate) {
        if (attempt) module._nfs_ipx17d_cancel_created_room(attempt);
        return;
      }
      if (nativePlayerUi) updateRoomStatus('');
      const raw = new Uint8Array(12);
      const data = new DataView(raw.buffer);
      [first, second, third].forEach((word, index) => data.setUint32(index * 4, word, true));
      const end = raw.indexOf(0);
      const name = String.fromCharCode(...raw.subarray(0, end < 0 ? raw.length : end)).trim();
      if (!/^[A-Za-z0-9][A-Za-z0-9 _-]{0,10}$/.test(name)) {
        updateRoomStatus('Choose a room name with up to 11 letters or digits.');
        if (attempt) module._nfs_ipx17d_cancel_created_room(attempt);
        return;
      }
      const id = request(5, 0, Array.from(name, c => c.charCodeAt(0)));
      if (id) {
        log?.('[room-create-name]', attempt, id, JSON.stringify(name));
        create.disabled = true;
        if (attempt) pendingCreate = {attempt, id, name};
      } else if (attempt) module._nfs_ipx17d_cancel_created_room(attempt);
    };
  }
  const setSettingsAvailability = (settings, launch) => {
    if (nativeSettings) return;
    track.disabled = mode.disabled = !settings;
    start.disabled = !launch;
  };
  if (nativeSettings) {
    module.requestNativeRoomSetting = (op, value) => {
      if (racing && roomRestart && !end.hidden && !end.disabled && op === 8 && value === 0) request(op);
      if (racing && op === 10 && value === 0 && module.nfsRoomTracks?.presentation()?.mode === 4) {
        request(op);
        return;
      }
      if (nativeLists && !racing && creatorStatus(lastStatus)) {
        if (op === 44) { voice?.setMode(value, choiceSound); return; }
        if (op === trafficRequest) {
          if (lobbyTraffic && !pendingTraffic && Number.isInteger(value) && value >= 0 && value < 5) {
            const id = request(op, value);
            if (id) pendingTraffic = {id, value};
          }
          return;
        }
      }
      if (!racing && ((op === 2 && (value === 0 || value === 3))
          || (op === 3 && (value === 0 || value === 1)) || (op === 4 && value === 0)
          || (op === 32 && value >= 0 && value <= 3)
          || (op === 33 && value >= 0 && value < 53)
          || (op >= 34 && op <= 39 && (value === 0 || value === 1))
          || (nativeLists && op === 43 && Number.isInteger(value) && value >= 0 && value <= 2)
          || (nativeLists && (op === 45 || op === 46) && (value === 0 || value === 1))
          || (lobbyTraffic && op === trafficRequest && Number.isInteger(value) && value >= 0 && value < 5))) {
        if (op === 2 && module.nfsRoomTracks?.presentation())
          module.nfsRoomTracks.clear(send);
        request(op, value);
      }
    };
  } else {
    track.onchange = () => request(3, Number(track.value));
    mode.onchange = () => request(2, Number(mode.value));
    start.onclick = () => request(4);
  }
  const setExitLabels = () => {
    end.textContent = confirmExit === 7 ? 'Confirm End for everyone' : 'End race for everyone';
    returnButton.textContent = confirmExit === returnOp ? 'Confirm Return to lobby' : 'Return to lobby';
  };
  function requestExit(op) {
    if (!racing || end.hidden || end.disabled) return;
    if (confirmExit !== op) {
      confirmExit = op;
      setExitLabels();
      status.textContent = 'Pause with Escape, then confirm.';
      return;
    }
    confirmExit = 0;
    setExitLabels();
    endRequest = request(op);
    if (!endRequest) return;
    exitAction = op;
    end.disabled = returnButton.disabled = true;
    endTimeout = setTimeout(() => {
      endRequest = exitAction = 0;
      end.disabled = returnButton.disabled = false;
      status.textContent = 'Pause with Escape, then try again.';
    }, 5000);
  }
  end.onclick = () => requestExit(7);
  returnButton.onclick = () => requestExit(returnOp);
  create.onclick = () => {
    if (request(5)) create.disabled = true;
  };
  return {
    observeNativeSend: voice?.observeNativeSend,
    open(output) {
      send = output;
      voice?.open(output);
      request(1);
      timer = setInterval(() => request(1), 800);
    },
    receiveTracks(bytes) {
      void module.nfsRoomTracks?.receive(bytes, send).catch(error => {
        updateRoomStatus('Could not prepare the event circuits.');
        log?.('[room-track-plan]', error.message);
      });
    },
    receive(bytes) {
      if (voice?.receive(bytes)) return;
      if (lobbyTraffic && !racing && bytes.length === 5) {
        if (bytes[2] === trafficState && bytes[3] === 0 && bytes[4] < 5) {
          module._nfs_ipx18b_lobby_traffic(bytes[4]);
          if (trafficLevel !== bytes[4]) log?.('[ipx-lobby-traffic]', 'level=' + bytes[4]);
          trafficLevel = bytes[4];
          return;
        }
        if (bytes[2] === trafficResult) {
          if (pendingTraffic?.id === bytes[3]) {
            const {value} = pendingTraffic;
            pendingTraffic = undefined;
            if (bytes[4] === (0x80 | value)) choiceSound();
          }
          updateRoomStatus(bytes[4] & 0x80 ? 'Traffic setting accepted.'
            : bytes[4] === 1 ? 'Only the room creator can change traffic.'
            : bytes[4] === 2 ? 'Waiting for the dedicated host to confirm traffic.'
            : 'That traffic setting is unavailable.', Boolean(bytes[4] & 0x80) || bytes[4] === 2);
          log?.('[ipx-lobby-traffic-result]', 'result=' + bytes[4]);
          return;
        }
      }
      if (nativeSettings && !racing && (transportState === 2 || lastStatus) && bytes.length === 5) {
        if (bytes[2] === 56 && bytes[4] < 64) {
          module._nfs_ipx18b_lobby_assists(bytes[4]);
          return;
        }
        if ((bytes[2] >= 48 && bytes[2] <= 55) ||
            (nativeLists && [59, 61, 62].includes(bytes[2]))) {
          updateRoomStatus(bytes[4] & 0x80 ? 'Race setting accepted.'
            : bytes[4] === 1 ? 'Only the room creator can do this.' : 'That setting is unavailable in this mode.', Boolean(bytes[4] & 0x80));
          return;
        }
      }
      if (namedRooms && bytes.length === 5 && bytes[2] === 25) {
        module._nfs_ipx_directory_cancel_creation?.();
        if (pendingCreate?.id === bytes[3]) cancelCreate();
        create.disabled = false;
        updateRoomStatus(bytes[4] === 1 ? 'Choose a room name with up to 11 letters or digits.'
          : 'That room name is in use or all rooms are occupied. Try another name or try again in a moment.');
        return;
      }
      if (namedRooms && (bytes.length === 11 || bytes.length === 27) && bytes[2] === 24) {
        const node = bytes.slice(5, 11);
        const words = new DataView(node.buffer, node.byteOffset, node.byteLength);
        const first = words.getUint32(0, true), last = words.getUint16(4, true);
        if (nativeJoin && module._nfs_ipx17d_assign_created_room) {
          if (!pendingCreate || (bytes.length === 27 && bytes[3] !== pendingCreate.id)) return;
          const pending = pendingCreate;
          pendingCreate = undefined;
          if (!module._nfs_ipx17d_assign_created_room(pending.attempt, first, last)) return;
          if (bytes.length === 27) assignedCreate = {
            ...pending, node: formatNode(node), roomId: formatNode(bytes.subarray(11)), first, last,
          };
        } else module._nfs_ipx17d_select_room(first, last);
        updateRoomStatus('Joining the created room.', true);
        log?.('[room-create-ready]', formatNode(node));
        return;
      }
      if (namedRooms && bytes.length === 27 && bytes[2] === 27) {
        const assigned = assignedCreate;
        if (!assigned || bytes[3] !== assigned.id || bytes[4] ||
            formatNode(bytes.subarray(5, 11)) !== assigned.node ||
            formatNode(bytes.subarray(11)) !== assigned.roomId) return;
        const room = new Uint8Array(40);
        room.set(bytes.subarray(11), 0);
        room.set(bytes.subarray(5, 11), 16);
        room.set(new TextEncoder().encode(assigned.name), 22);
        module.HEAPU8.set(room, module._nfs_ipx_created_room_buffer());
        const accepted = module._nfs_ipx_created_room_ready(assigned.attempt, assigned.first, assigned.last);
        log?.('[ipx-create-direct] service', 'id=' + assigned.roomId, 'node=' + assigned.node,
          'accepted=' + accepted, 'ms=' + (performance.timeOrigin + performance.now()).toFixed(3));
        return;
      }
      if (roomRestart && bytes.length === 5 && bytes[2] === 24 && racing) {
        updateRoomStatus(bytes[4] === 5 ? 'Restarting the race.' : 'Restart is unavailable.', bytes[4] === 5);
        log?.('[ipx18b-room-restart]', 'result=' + bytes[4]);
        return;
      }
      if (playerCreatesRoom && endRequest && bytes.length === 5 &&
          bytes[2] === exitAction + 16 && bytes[3] === endRequest) {
        const returning = exitAction === returnOp;
        clearTimeout(endTimeout);
        endRequest = exitAction = 0;
        end.disabled = returnButton.disabled = bytes[4] === 5;
        status.textContent = bytes[4] === 5 ? (returning ? 'Returning to the lobby.' : 'Ending the race.')
          : returning ? 'Return unavailable for this race. The creator can still end the paused race.'
            : 'Only the creator can end a paused race.';
        return;
      }
      if (playerCreatesRoom && bytes.length === 5 && bytes[2] === 22 && bytes[3] === 0) {
        choices?.close();
        const state = bytes[4];
        // Idle replies repeat while a player is in the room browser.
        // Retain an actionable failure until the next attempt.
        if (nativePlayerUi && state === 0 && !transportState && !lastStatus && !racing) return;
        const createFailed = state === 0 && Boolean(pendingCreate || assignedCreate) && !lastStatus;
        if (lobbyTraffic && state === 0 && trafficLevel !== undefined) {
          trafficLevel = undefined;
          module._nfs_ipx18b_lobby_traffic(0);
        }
        if (namedRooms && state === 0 && (transportState || lastStatus || racing)) {
          module.nfsRoomTracks?.close();
          cancelCreate();
          module._nfs_ipx_directory_cancel_creation?.();
          module._nfs_ipx17d_select_room(0, 0);
        }
        transportState = state;
        panel.hidden = false;
        create.hidden = state !== 0;
        create.disabled = state !== 0;
        clearTimeout(endTimeout);
        endRequest = exitAction = confirmExit = 0;
        end.hidden = returnButton.hidden = true;
        end.disabled = returnButton.disabled = false;
        setExitLabels();
        racing = false;
        if (roomRestart) module._nfs_ipx18b_restart_owner(0);
        setSettingsAvailability(false, false);
        if (nativeSettings) module._nfs_ipx18b_lobby_status(0);
        if (createFailed) updateRoomStatus('Could not create the room. Try again.');
        else updateRoomStatus(state === 0 ? 'No race room.' :
          state === 1 ? 'Starting the dedicated host.' : 'Join the race room through Games Available.', true);
        lastStatus = 0;
        return;
      }
      if (bytes.length === 5 && (bytes[2] === 21 || (bytes[2] === 20 && bytes[4] === 5))) {
        if (playerCreatesRoom && !racing) {
          choices?.close();
          racing = true;
          create.hidden = true;
          end.hidden = bytes[2] !== 20;
          returnButton.hidden = end.hidden || !voice;
          if (roomRestart) module._nfs_ipx18b_restart_owner(Number(!end.hidden));
          setSettingsAvailability(false, false);
          if (nativeSettings) module._nfs_ipx18b_lobby_status(0);
          updateRoomStatus('Race started.', true);
        } else if (!playerCreatesRoom) {
          clearInterval(timer);
          panel.hidden = true;
          send = undefined;
        }
        return;
      }
      if (bytes.length !== 5 || bytes[2] < 17 || bytes[2] > 20) return;
      const result = bytes[4];
      const interceptorRequired = result === 7 || result === 9
        ? 'Open Player Car in the game, choose an interceptor, then select Ready to Race.'
        : result === 8 ? 'Each player must choose an interceptor in Player Car before you can start.' : '';
      const invalidRacePopulation = 'The selected race configuration exceeds the supported vehicle limits.';
      if (bytes[2] === 17) {
        if (!creatorStatus(result)) choices?.close();
        if (choices?.startNote) {
          choices.startNote.textContent = result === 10 ? invalidRacePopulation : '';
          choices.startNote.hidden = result !== 10;
        }
        if (!nativePlayerUi) panel.hidden = !playerCreatesRoom && (result === 0 || result === 3);
        create.hidden = true;
        setSettingsAvailability(creatorStatus(result), result === 4);
        if (nativeSettings && !racing) module._nfs_ipx18b_lobby_status(result);
        if (result !== lastStatus) {
          updateRoomStatus(interceptorRequired || (result === 10 ? invalidRacePopulation : result === 0 ? 'Join the race room through Games Available.' : result === 1 ? 'Only the room creator can change settings.'
            : result === 4 ? 'Ready to start.' : 'Waiting for players to be ready.'), !interceptorRequired && result !== 10);
          lastStatus = result;
        }
        return;
      }
      if (!(result & 0x80)) {
        updateRoomStatus(interceptorRequired || (result === 0 ? 'Join the room first.' : result === 1 ? 'Only the room creator can do this.'
          : result === 6 ? 'These race settings are unavailable in this mode.' : 'Wait for all players to be ready.'));
        return;
      }
      const setting = bytes[2] === 18 ? 'mode' : 'track';
      updateRoomStatus(`Race ${setting} accepted.`, true);
      log?.('[ipx17a-room-result]', `op=${bytes[2] - 16} id=${bytes[3]} selected=${result & 0x7f}`);
    },
  close() {
    choices?.close();
    module.nfsRoomTracks?.close();
    pendingTraffic = undefined;
    cancelCreate();
    voice?.close();
    clearInterval(timer);
    clearTimeout(endTimeout);
    panel.hidden = true;
    send = undefined;
    if (nativeSettings) module._nfs_ipx18b_lobby_status(0);
    if (roomRestart) module._nfs_ipx18b_restart_owner(0);
  },
  };
}

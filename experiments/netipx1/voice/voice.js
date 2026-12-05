'use strict';

function installNativeVoiceRow(module, lists = false) {
  const path = '/game/fedata/menus/mainmult.mnu';
  const source = module.FS.readFile(path, { encoding: 'utf8' });
  const newline = source.includes('\r\n') ? '\r\n' : '\n';
  const list = (name, x, y, row, title) => ['[cascade]', `x=${x}`, `y=${y}`, 'priority=5',
    'codelink=hostonly', `text=${title}`, 'maxvisitem=9', `listname=${name}`, `ypos=${row}`, 'notitle=0', '', ''];
  const insertion = (lists ? ['[button]', 'x=4', 'y=278', 'priority=9', 'codelink=hostonly VOICE_CHAT_BUTTON',
    'text=kMenuMAINMULTDrivingA001', 'buttontype=arrowtab', 'listname=ipxvoice',
    'listpos=0', 'listoff=0', 'ypos=7', 'align=0', '',
    ...list('ipxvoice', 130, 279, 7, 'kMenuMAINMULTselectop001')] :
    ['[button]', 'x=4', 'y=278', 'priority=9', 'codelink=hostonly VOICE_CHAT_BUTTON',
    'text=kMenuMAINMULTDrivingA001', 'nextmenu=level', 'buttontype=tab', 'listpos=0', 'listoff=0', 'ypos=7', 'align=0', '',
    '[text]', 'x=150', 'y=278', 'priority=6', 'codelink=VOICE_CHAT', 'text=kMenuMAINMULTPlayer001',
    'texttype=0', 'color=0', 'italic=0', 'scale=0.000000', 'ypos=7', 'align=3', '', '']).join(newline);
  const marker = ['[button]', 'x=0', 'y=0', 'priority=6', 'codelink=escape'].join(newline);
  if (source.split(marker).length !== 2) throw Error('Unexpected native dedicated lobby layout');
  let menu = source.replace(marker, insertion + marker);
  if (lists) {
    const blocks = menu.split(newline + newline);
    const button = blocks.findIndex(block => block.split(newline).includes('codelink=hostonly ASSISTS_BUTTON'));
    const value = blocks.findIndex(block => block.split(newline).includes('codelink=ASSISTS'));
    if (button < 0 || value < 0) throw Error('Unexpected Traffic row');
    blocks[button] = blocks[button].replace('buttontype=tab', 'buttontype=arrowtab')
      .replace('nextmenu=level', 'listname=ipxtraffic');
    blocks[value] = list('ipxtraffic', 128, 209, 5, 'kMenuOPPONENTtraffici001').slice(0, -2).join(newline);
    menu = blocks.join(newline + newline);
  }
  module.FS.writeFile(path, menu);
}

function createIpxLobbyVoice(module, toolbar, log, english = false, lobby = null) {
  const messages = {
    'Voz multijugador': 'Multiplayer voice chat',
    'Silenciar micrófono': 'Mute microphone',
    'Activar micrófono': 'Unmute microphone',
    'Activar sonido': 'Enable audio',
    'Voz conectada con el micrófono silenciado': 'Voice chat connected · Microphone muted',
    'Micrófono pausado por el navegador': 'Microphone suspended by browser',
    'Voz conectada': 'Voice chat connected',
    'Voz desconectada': 'Voice chat disconnected',
    'Voz no disponible': 'Voice chat unavailable',
    'Conectando voz': 'Connecting voice chat…',
    'Permiso de micrófono denegado': 'Voice chat connected · Microphone permission denied',
    'Micrófono no disponible. Puedes seguir escuchando.': 'Microphone unavailable. You can still listen.',
    'No se pudo conectar la voz': 'Could not connect voice chat',
    'No se pudo cambiar el micrófono': 'Could not change microphone state',
    'El navegador bloqueó la reproducción': 'Enable audio to hear voice chat',
    'Reconectando voz': 'Reconnecting voice chat…',
    'Cambiando de canal': 'Switching voice channel…',
    'Voz desactivada en esta sala': 'Voice chat is off in this room',
  };
  const text = message => english ? messages[message] ?? message : message;
  const panel = document.createElement('fieldset');
  panel.hidden = true;
  panel.id = 'lobby-voice';
  panel.innerHTML = `<legend>${text('Voz multijugador')}</legend>${lobby ? '' : `
    <button type="button" id="voice-mute" hidden>${text('Silenciar micrófono')}</button>
    <button type="button" id="voice-play" hidden>${text('Activar sonido')}</button>
    <span id="voice-status" role="status"></span>`}
    <div id="voice-media" hidden></div>`;
  toolbar.append(panel);
  const select = id => panel.querySelector('#' + id);
  const mute = lobby?.querySelector('[data-lobby-voice="mic"]') ?? select('voice-mute');
  const speaker = lobby?.querySelector('[data-lobby-voice="speaker"]');
  const legacyPlay = lobby ? null : select('voice-play');
  const status = lobby?.querySelector('[role="status"]') ?? select('voice-status');
  const media = select('voice-media');
  const volumeControl = module.nfsVoiceVolume;
  const webAudioMix = Boolean(volumeControl && (window.AudioContext || window.webkitAudioContext));
  const tracks = new Map();
  const trace = log && ((event, ...values) => log('[multiplayer-voice]', event, ...values));

  let send, room, pending, watchMic;
  let view = { state: 'outside' };
  let id = 0, settingId = 0, pendingSetting;
  const listeners = new Set();
  const readPreference = key => {
    try { return window.localStorage.getItem('nfs3.voice-' + key); } catch { return null; }
  };
  const savePreference = (key, value) => {
    try { window.localStorage.setItem('nfs3.voice-' + key, String(value)); } catch { /* Session only. */ }
  };
  let muted = true, listenMuted = readPreference('muted') === 'true', playbackBlocked = false;
  let retryTimer, retries = 0;
  let playbackVolume = 1;
  let cleanup = Promise.resolve();
  let spatialPeers = new Map(), spatialUntil = 0, spatialTimer, appliedPermissions;

  function applyPlayback(track, { element, proximity }) {
    // Web Audio playback already keeps the HTML element silent.
    if (!webAudioMix) element.muted = listenMuted;
    track.setVolume(listenMuted ? 0 : playbackVolume * proximity);
  }

  volumeControl?.subscribe(value => {
    playbackVolume = value / 100;
    for (const [track, entry] of tracks) applyPlayback(track, entry);
  });

  function voiceState() {
    const available = view.state === 'available' && view.mode !== 3 && Boolean(window.LivekitClient);
    const connected = room?.state === 'connected';
    const publication = connected && room.localParticipant
      .getTrackPublication(window.LivekitClient.Track.Source.Microphone);
    const track = publication?.track?.mediaStreamTrack;
    return {
      available, connected, transitioning: view.state === 'transition' || Boolean(room && !connected),
      microphone: Boolean(track && !muted && !publication.isMuted && track.enabled &&
        !track.muted && track.readyState === 'live'),
      microphoneMuted: muted, microphoneBusy: mute.disabled,
      microphoneSupported: Boolean(navigator.mediaDevices?.getUserMedia),
      playbackBlocked: Boolean(connected && !listenMuted && (playbackBlocked || !room.canPlaybackAudio)),
      listening: Boolean(connected && !listenMuted && !playbackBlocked && room.canPlaybackAudio),
      listeningMuted: listenMuted,
      message: status.textContent
    };
  }

  function render(message) {
    const connected = room?.state === 'connected';
    panel.hidden = Boolean(lobby) || view.state === 'outside';
    if (message !== undefined) status.textContent = text(message);
    if (lobby) {
      const state = voiceState();
      // The native lobby roster controls visibility before voice membership arrives.
      lobby.hidden = view.phase === 'starting' || view.phase === 'race';
      mute.setAttribute('aria-label', muted ? 'Enable microphone' : 'Mute microphone');
      mute.setAttribute('aria-pressed', String(state.microphone));
      mute.setAttribute('aria-disabled', String(!connected || mute.disabled || !navigator.mediaDevices?.getUserMedia));
      speaker.setAttribute('aria-label', state.playbackBlocked ? 'Enable audio'
        : state.listeningMuted ? 'Unmute voice playback' : 'Mute voice playback');
      speaker.setAttribute('aria-pressed', String(state.listening));
      speaker.setAttribute('aria-disabled', String(!state.available));
    } else {
      mute.hidden = !connected;
      mute.textContent = text(muted ? 'Activar micrófono' : 'Silenciar micrófono');
    }
    if (legacyPlay) legacyPlay.hidden = !connected || listenMuted || (!playbackBlocked && room.canPlaybackAudio);
    const state = voiceState();
    module.nfsTouchVoiceChanged?.(state);
    for (const listener of listeners) listener(state);
  }

  function disconnect() {
    clearTimeout(retryTimer);
    retryTimer = undefined;
    pending?.cancel();
    pending = undefined;
    watchMic?.();
    watchMic = undefined;
    const previous = room;
    room = undefined;
    mute.disabled = false;
    playbackBlocked = false;
    clearInterval(spatialTimer);
    spatialPeers = new Map();
    spatialUntil = 0;
    appliedPermissions = undefined;
    for (const [track, { element }] of tracks) {
      track.detach(element);
      element.remove();
    }
    tracks.clear();
    if (previous) cleanup = cleanup.then(() => previous.disconnect(true)).catch(() => {});
  }

  function updateSpatial() {
    if (!view.spatial || room?.state !== 'connected') return;
    const allowed = performance.now() <= spatialUntil ? spatialPeers : new Map();
    const identities = [...allowed.keys()].sort();
    const signature = identities.join(',');
    if (signature !== appliedPermissions) {
      room.localParticipant.setTrackSubscriptionPermissions(false,
        identities.map(participantIdentity => ({ participantIdentity, allowAll: true })));
      appliedPermissions = signature;
    }
    for (const [track, entry] of tracks) {
      const target = allowed.get(entry.identity) ?? 0;
      const distance = target - entry.proximity;
      if (distance === 0) continue;
      entry.proximity = Math.abs(distance) < 0.01 ? target : entry.proximity + 0.3 * distance;
      applyPlayback(track, entry);
    }
  }

  function receiveSpatial(next) {
    if (!view.spatial || next.revision !== view.revision || !Array.isArray(next.peers) || next.peers.length > 15 ||
        !Number.isFinite(next.lifetimeMs) || next.lifetimeMs <= 0 || next.lifetimeMs > 1200) return;
    const allowed = new Map();
    for (const pair of next.peers) {
      if (!Array.isArray(pair) || pair.length !== 2) return;
      const [identity, gain] = pair;
      if (typeof identity !== 'string' || !Number.isFinite(gain) || gain < 0 || gain > 1) return;
      allowed.set(identity, gain);
    }
    spatialPeers = allowed;
    spatialUntil = performance.now() + next.lifetimeMs;
    updateSpatial();
  }

  function requestTicket(revision) {
    return new Promise((resolve, reject) => {
      id = id % 255 + 1;
      const deadline = setTimeout(() => settle(reject, Error('Sin respuesta de voz')), 4000);
      function settle(callback, value) {
        clearTimeout(deadline);
        pending = undefined;
        callback(value);
      }
      pending = { id, reply: row => row.state === 'token' && row.revision === revision
        ? settle(resolve, row) : settle(reject, Error('Voz no disponible')),
        cancel: () => settle(reject, Error('Canal anterior cerrado')) };
      if (!send?.(Uint8Array.of(0x17, 0x42, 1, id))) pending?.cancel();
    });
  }

  function watch(roomNow, sdk) {
    watchMic?.();
    const track = roomNow.localParticipant.getTrackPublication(sdk.Track.Source.Microphone)?.track?.mediaStreamTrack;
    const update = () => {
      if (room !== roomNow) return;
      if (muted) render('Voz conectada con el micrófono silenciado');
      else if (track?.readyState !== 'live' || track.muted || !track.enabled)
        render('Micrófono pausado por el navegador');
      else render('Voz conectada');
    };
    track?.addEventListener('mute', update);
    track?.addEventListener('unmute', update);
    track?.addEventListener('ended', update);
    watchMic = () => {
      track?.removeEventListener('mute', update);
      track?.removeEventListener('unmute', update);
      track?.removeEventListener('ended', update);
    };
    update();
  }

  function traceIce(current, label) {
    if (!trace) return;
    const manager = current.engine?.pcManager;
    if (!manager) return;
    const measured = performance.timeOrigin + performance.now();
    const participant = current.localParticipant.sid;
    for (const role of ['publisher', 'subscriber']) {
      const transport = manager?.[role];
      const stats = transport?.getStats?.();
      stats?.then(rows => {
        if (room !== current) return;
        const offered = { local: {}, remote: {} };
        const pairs = [];
        const selected = new Set();
        for (const row of rows.values()) {
          const candidate = row.type === 'local-candidate' ? offered.local :
            row.type === 'remote-candidate' ? offered.remote : undefined;
          if (candidate && row.candidateType) candidate[row.id] = {
            type: row.candidateType, protocol: row.protocol, address: row.address ?? row.ip,
            port: row.port, tcpType: row.tcpType, relayProtocol: row.relayProtocol,
          };
          if (row.type === 'transport' && row.selectedCandidatePairId)
            selected.add(row.selectedCandidatePairId);
          if (row.type === 'candidate-pair') {
            if (row.selected) selected.add(row.id);
            pairs.push({ id: row.id, local: row.localCandidateId, remote: row.remoteCandidateId,
              state: row.state, nominated: row.nominated, requestsSent: row.requestsSent,
              requestsReceived: row.requestsReceived, responsesSent: row.responsesSent,
              responsesReceived: row.responsesReceived });
          }
        }
        trace?.('ice', label, role, transport.getICEConnectionState(), JSON.stringify({
          measured, participant, ...offered, selected: [...selected], pairs,
        }));
      }).catch(error => trace?.('ice-stats-unavailable', label, role, error.name));
    }
  }

  async function setMicrophone(current, enabled) {
    const sdk = window.LivekitClient;
    const participant = current.localParticipant;
    const source = sdk.Track.Source.Microphone;
    try {
      await participant.setMicrophoneEnabled(enabled);
    } catch (error) {
      if (!enabled || error.name !== 'OverconstrainedError' || room !== current ||
          participant.getTrackPublication(source)) throw error;
      trace?.('microphone-default-retry', error.constraint || 'unspecified');
      // LiveKit merges its capture defaults even if no SDK options are passed.
      const stream = await navigator.mediaDevices.getUserMedia({ audio: true });
      const [track] = stream.getAudioTracks();
      if (!track) throw Error('Default microphone returned no audio track');
      if (room !== current) { track.stop(); return; }
      try {
        // SDK ownership preserves physical stop/reacquire across microphone mute.
        await participant.publishTrack(new sdk.LocalAudioTrack(track, {}, false), { source });
        if (room !== current) track.stop();
      } catch (publishError) {
        track.stop();
        throw publishError;
      }
    }
  }

  function microphoneError(error, enabling = true) {
    trace?.('fallo', 'microphone', error.name, error.constraint || 'unspecified');
    render(!enabling ? 'No se pudo cambiar el micrófono'
      : error.name === 'NotAllowedError' ? 'Permiso de micrófono denegado'
      : 'Micrófono no disponible. Puedes seguir escuchando.');
  }

  function retry() {
    if (!send || !voiceState().available || room || retryTimer) return;
    const currentView = view.revision;
    retryTimer = setTimeout(() => {
      retryTimer = undefined;
      if (view.revision === currentView) void connect();
    }, 1000 * 2 ** retries);
    retries = Math.min(retries + 1, 4);
  }

  async function connect() {
    if (!send || !voiceState().available || room || retryTimer) return;
    const sdk = window.LivekitClient;
    const revision = view.revision;
    let current;
    try {
      current = new sdk.Room({
        disconnectOnPageLeave: true, webAudioMix, publishDefaults: { stopMicTrackOnMute: true },
      });
    } catch (error) {
      render('No se pudo conectar la voz');
      trace?.('fallo', 'room', error.name);
      retry();
      return;
    }
    room = current;
    const active = () => room === current && view.state === 'available' && view.revision === revision;
    let stage = 'ticket';
    const iceTimers = [];
    render('Conectando voz');
    current.on(sdk.RoomEvent.TrackSubscribed, (track, publication, participant) => {
      if (!active() || track.kind !== 'audio' || publication.source !== sdk.Track.Source.Microphone) return;
      const element = track.attach();
      const entry = { element, identity: participant.identity, proximity: view.spatial ? 0 : 1 };
      tracks.set(track, entry);
      applyPlayback(track, entry);
      media.append(element);
      element.play().catch(() => {
        if (active()) {
          playbackBlocked = true;
          render();
        }
      });
      trace?.('pista-recibida', publication.trackSid);
    });
    current.on(sdk.RoomEvent.TrackUnsubscribed, track => {
      const entry = tracks.get(track);
      if (!entry) return;
      const { element } = entry;
      track.detach(element);
      element.remove();
      tracks.delete(track);
    });
    current.on(sdk.RoomEvent.AudioPlaybackStatusChanged, () => {
      if (active()) {
        playbackBlocked = !current.canPlaybackAudio;
        render();
      }
    });
    current.on(sdk.RoomEvent.Reconnecting, () => {
      if (active()) render('Reconectando voz');
    });
    current.on(sdk.RoomEvent.Reconnected, () => {
      if (active()) watch(current, sdk);
    });
    current.on(sdk.RoomEvent.SignalConnected, () => {
      if (!active() || stage !== 'rtc') return;
      stage = 'ice';
      trace?.('signal-connected', view.phase, revision);
      for (const elapsed of [2000, 10000]) {
        iceTimers.push(setTimeout(() => {
          if (active() && stage === 'ice') traceIce(current, 'waiting-' + elapsed);
        }, elapsed));
      }
    });
    current.on(sdk.RoomEvent.Disconnected, () => {
      if (!active()) return;
      trace?.('disconnect', stage);
      if (stage !== 'connected') return; // The pending connect reports its own error.
      disconnect();
      render('Voz desconectada');
      retry();
    });
    try {
      await cleanup;
      if (!active()) return;
      trace?.('ticket-requested', view.phase, revision);
      const grant = await requestTicket(revision);
      if (!active()) return;
      const url = new URL(grant.url, location.href);
      if (url.protocol === 'http:' || url.protocol === 'https:')
        url.protocol = url.protocol === 'https:' ? 'wss:' : 'ws:';
      stage = 'rtc';
      trace?.('rtc-connecting', view.phase, revision);
      await current.connect(url.toString(), grant.token, { autoSubscribe: !view.spatial });
      if (!active()) { await current.disconnect(true); return; }
      stage = 'connected';
      retries = 0;
      render(muted ? 'Voz conectada con el micrófono silenciado' : 'Voz conectada');
      traceIce(current, 'connected');
      if (view.spatial) {
        // Establish the empty ACL before publishing a microphone in this channel.
        current.localParticipant.setTrackSubscriptionPermissions(false, []);
        appliedPermissions = '';
        updateSpatial();
        spatialTimer = setInterval(updateSpatial, 50);
      }
      if (!muted) {
        mute.disabled = true;
        render();
        trace?.('microphone-requested');
        try {
          await setMicrophone(current, true);
          if (!active()) { await current.disconnect(true); return; }
          trace?.('microphone-published');
        } catch (error) {
          if (!active()) return;
          muted = true;
          microphoneError(error);
          return;
        } finally {
          if (active()) { mute.disabled = false; render(); }
        }
      }
      if (!active()) { await current.disconnect(true); return; }
      watch(current, sdk);
      trace?.('canal-activo', view.phase, revision, 'muted=' + muted);
    } catch (error) {
      if (!active()) return;
      disconnect();
      render('No se pudo conectar la voz');
      trace?.('fallo', stage, error.name);
      retry();
    } finally {
      iceTimers.forEach(clearTimeout);
    }
  }

  async function toggleMicrophone() {
    trace?.('gesture', 'microphone');
    const current = room;
    if (!navigator.mediaDevices?.getUserMedia)
      return render('Micrófono no disponible. Puedes seguir escuchando.');
    if (current?.state !== 'connected' || mute.disabled) return;
    mute.disabled = true;
    const previouslyMuted = muted;
    // Save the preference before the asynchronous call so a channel switch
    // during that call cannot activate a microphone the user just muted.
    muted = !muted;
    render();
    try {
      if (!muted) trace?.('microphone-requested');
      await setMicrophone(current, !muted);
      if (room !== current) { await current.disconnect(true); return; }
      watch(current, window.LivekitClient);
      trace?.('microfono', 'muted=' + muted);
    } catch (error) {
      if (room === current) {
        muted = previouslyMuted;
        microphoneError(error, previouslyMuted);
      }
    } finally {
      if (room === current) { mute.disabled = false; render(); }
    }
  }
  mute.onclick = toggleMicrophone;
  function toggleListening() {
    trace?.('gesture', 'speaker');
    if (!voiceState().available) return;
    if (voiceState().playbackBlocked) return resumePlayback();
    listenMuted = !listenMuted;
    savePreference('muted', listenMuted);
    for (const [track, entry] of tracks) applyPlayback(track, entry);
    if (!listenMuted && room?.state === 'connected' && (playbackBlocked || !room.canPlaybackAudio))
      void resumePlayback();
    trace?.('escucha-local', 'muted=' + listenMuted);
    render();
  }
  if (speaker) speaker.onclick = toggleListening;

  async function resumePlayback() {
    const current = room;
    try {
      await current?.startAudio();
      if (current && room === current) {
        playbackBlocked = !current.canPlaybackAudio;
        render();
      }
    } catch {
      if (room === current) render('El navegador bloqueó la reproducción');
    }
  }
  if (legacyPlay) legacyPlay.onclick = resumePlayback;

  function modeChoices() {
    if (view.editable && view.phase === 'lobby') {
      const modes = [...(view.off ? [3] : []), 0, 1, ...(view.proximity ? [2] : [])];
      return {mode: view.mode, modes, count: modes.length, revision: view.revision};
    }
  }
  function setMode(mode, confirmed) {
    const choices = modeChoices();
    if (!choices?.modes.includes(mode) || pendingSetting) return;
    settingId = settingId % 255 + 1;
    if (send?.(Uint8Array.of(0x17, 0x42, 2, settingId, mode)) && confirmed)
      pendingSetting = { id: settingId, confirmed };
  }
  module.cycleNativeVoiceMode = () => {
    const choices = modeChoices();
    if (choices) setMode(choices.modes[(choices.modes.indexOf(choices.mode) + 1) % choices.modes.length]);
  };

  function receiveView(next) {
    const before = view;
    view = next;
    if (next.state === 'outside') {
      module._nfs_ipx_lobby_voice(0, 0, 0);
      pendingSetting = undefined;
      muted = true;
      retries = 0;
      disconnect();
      render('');
      return;
    }
    module._nfs_ipx_lobby_voice(next.mode, 1, Number(next.editable));
    const changed = next.revision !== before.revision || next.state !== before.state;
    if (changed) {
      disconnect();
      retries = 0;
    }
    if (next.state === 'off') {
      render('Voz desactivada en esta sala');
    } else if (next.state === 'unavailable' || (next.state === 'available' && !voiceState().available)) render('Voz no disponible');
    else if (next.state === 'transition') render('Cambiando de canal');
    else render();
    if (changed && voiceState().available) void connect();
    trace?.('estado', next.state, next.phase, next.mode, next.revision, 'editable=' + next.editable);
  }

  render('');
  return {
    voiceState, toggleMicrophone, toggleListening, resumePlayback, modeChoices, setMode,
    subscribe(listener) { listeners.add(listener); listener(voiceState()); },
    open(output) { send = output; },
    close() { send = undefined; receiveView({ state: 'outside' }); },
    receive(bytes) {
      if (bytes[0] !== 0x17 || bytes[1] !== 0x42) return false;
      try {
        const next = JSON.parse(new TextDecoder().decode(bytes.subarray(2)));
        if (next.type === 'spatial-policy') {
          receiveSpatial(next);
        } else if (next.type === 'setting') {
          if (pendingSetting?.id === next.id) {
            const { confirmed } = pendingSetting;
            pendingSetting = undefined;
            if (next.result === 'confirmed') confirmed();
          }
          if (next.result !== 'confirmed') trace?.('modo-rechazado', next.result);
        } else if (next.id) {
          if (pending?.id === next.id) pending.reply(next);
        } else if (next.state === 'outside' ||
                   ['available', 'unavailable', 'transition', 'off'].includes(next.state)) {
          receiveView(next);
        }
      } catch {
        trace?.('respuesta-invalida');
      }
      return true;
    },
  };
}

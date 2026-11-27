'use strict';

function installNativeVoiceRow(module) {
  const path = '/game/fedata/menus/mainmult.mnu';
  const source = module.FS.readFile(path, { encoding: 'utf8' });
  const newline = source.includes('\r\n') ? '\r\n' : '\n';
  const insertion = ['[button]', 'x=4', 'y=278', 'priority=9', 'codelink=hostonly VOICE_CHAT_BUTTON',
    'text=kMenuMAINMULTDrivingA001', 'nextmenu=level', 'buttontype=tab', 'listpos=0', 'listoff=0', 'ypos=7', 'align=0', '',
    '[text]', 'x=150', 'y=278', 'priority=6', 'codelink=VOICE_CHAT', 'text=kMenuMAINMULTPlayer001',
    'texttype=0', 'color=0', 'italic=0', 'scale=0.000000', 'ypos=7', 'align=3', '', ''].join(newline);
  const marker = ['[button]', 'x=0', 'y=0', 'priority=6', 'codelink=escape'].join(newline);
  if (source.split(marker).length !== 2) throw Error('Unexpected native dedicated lobby layout');
  module.FS.writeFile(path, source.replace(marker, insertion + marker));
}

function createIpxLobbyVoice(module, toolbar, log) {
  const panel = document.createElement('fieldset');
  panel.hidden = true;
  panel.id = 'lobby-voice';
  panel.innerHTML = `<legend>Voz multijugador</legend>
    <button type="button" id="voice-enable">Activar voz</button>
    <button type="button" id="voice-mute" hidden>Silenciar micrófono</button>
    <button type="button" id="voice-play" hidden>Activar sonido</button>
    <span id="voice-status" role="status"></span>
    <div id="voice-media" hidden></div>`;
  toolbar.append(panel);
  const select = id => panel.querySelector('#' + id);
  const enable = select('voice-enable'), mute = select('voice-mute');
  const play = select('voice-play'), status = select('voice-status'), media = select('voice-media');
  const tracks = new Map();
  const trace = (event, ...values) => log('[multiplayer-voice]', event, ...values);

  let send, room, pending, watchMic;
  let view = { state: 'outside' };
  let id = 0, settingId = 0;
  let optedIn = false, muted = false;
  let cleanup = Promise.resolve();
  let spatialPeers = new Map(), spatialUntil = 0, spatialTimer, appliedPermissions;

  function render(message) {
    const connected = room?.state === 'connected';
    panel.hidden = view.state === 'outside';
    enable.hidden = connected;
    enable.disabled = view.state !== 'available' || Boolean(room);
    mute.hidden = !connected;
    mute.textContent = muted ? 'Activar micrófono' : 'Silenciar micrófono';
    if (!connected) play.hidden = true;
    if (message !== undefined) status.textContent = message;
  }

  function disconnect() {
    pending?.cancel();
    pending = undefined;
    watchMic?.();
    watchMic = undefined;
    const previous = room;
    room = undefined;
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
    for (const { element, identity } of tracks.values()) {
      const target = allowed.get(identity) ?? 0;
      const distance = target - element.volume;
      element.volume = Math.abs(distance) < 0.01 ? target : element.volume + 0.3 * distance;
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
      if (room === roomNow) render(muted ? 'Escuchando con el micrófono silenciado'
        : track?.muted ? 'Micrófono pausado por el navegador' : 'Voz conectada');
    };
    track?.addEventListener('mute', update);
    track?.addEventListener('unmute', update);
    watchMic = () => {
      track?.removeEventListener('mute', update);
      track?.removeEventListener('unmute', update);
    };
    update();
  }

  async function connect(gesture = false) {
    if (view.state !== 'available' || room || !optedIn) return;
    const sdk = window.LivekitClient;
    if (!sdk || !navigator.mediaDevices?.getUserMedia) return render('Voz no disponible');
    const revision = view.revision;
    const current = new sdk.Room({ disconnectOnPageLeave: true, publishDefaults: { stopMicTrackOnMute: true } });
    room = current;
    const active = () => room === current && view.state === 'available' && view.revision === revision;
    render('Conectando voz');
    if (gesture) current.startAudio().catch(() => { if (active()) play.hidden = false; });
    current.on(sdk.RoomEvent.TrackSubscribed, (track, publication, participant) => {
      if (!active() || track.kind !== 'audio' || publication.source !== sdk.Track.Source.Microphone) return;
      const element = track.attach();
      if (view.spatial) element.volume = 0;
      tracks.set(track, { element, identity: participant.identity });
      media.append(element);
      element.play().catch(() => { if (active()) play.hidden = false; });
      trace('pista-recibida', publication.trackSid);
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
      if (active()) play.hidden = current.canPlaybackAudio;
    });
    current.on(sdk.RoomEvent.Disconnected, () => {
      if (!active()) return;
      disconnect();
      render('Voz desconectada');
    });
    try {
      await cleanup;
      if (!active()) return;
      const grant = await requestTicket(revision);
      if (!active()) return;
      await current.connect(grant.url, grant.token, { autoSubscribe: !view.spatial });
      if (!active()) { await current.disconnect(true); return; }
      if (view.spatial) {
        // Establish the empty ACL before publishing a microphone in this channel.
        current.localParticipant.setTrackSubscriptionPermissions(false, []);
        appliedPermissions = '';
        updateSpatial();
        spatialTimer = setInterval(updateSpatial, 50);
      }
      if (!muted) await current.localParticipant.setMicrophoneEnabled(true);
      if (!active()) { await current.disconnect(true); return; }
      watch(current, sdk);
      trace('canal-activo', view.phase, revision, 'muted=' + muted);
    } catch (error) {
      if (!active()) return;
      disconnect();
      render(error.name === 'NotAllowedError' ? 'Permiso de micrófono denegado' : 'No se pudo conectar la voz');
      trace('fallo', error.name);
    }
  }

  enable.onclick = () => { optedIn = true; void connect(true); };
  mute.onclick = async () => {
    const current = room;
    if (!current || mute.disabled) return;
    mute.disabled = true;
    const previouslyMuted = muted;
    // Save the preference before the asynchronous call so a channel switch
    // during that call cannot activate a microphone the user just muted.
    muted = !muted;
    try {
      await current.localParticipant.setMicrophoneEnabled(!muted);
      if (room !== current) { await current.disconnect(true); return; }
      watch(current, window.LivekitClient);
      trace('microfono', 'muted=' + muted);
    } catch {
      if (room === current) {
        muted = previouslyMuted;
        render('No se pudo cambiar el micrófono');
      }
    } finally {
      mute.disabled = false;
    }
  };

  play.onclick = async () => {
    const current = room;
    try {
      await current?.startAudio();
      if (current && room === current) play.hidden = current.canPlaybackAudio;
    } catch {
      if (room === current) render('El navegador bloqueó la reproducción');
    }
  };

  module.cycleNativeVoiceMode = () => {
    if (!view.editable || view.phase !== 'lobby') return;
    settingId = settingId % 255 + 1;
    const count = view.proximity ? 3 : 2;
    send?.(Uint8Array.of(0x17, 0x42, 2, settingId, (view.mode + 1) % count));
  };

  function receiveView(next) {
    const before = view;
    view = next;
    if (next.state === 'outside') {
      module._nfs_ipx_lobby_voice(0, 0, 0);
      optedIn = muted = false;
      disconnect();
      render('');
      return;
    }
    module._nfs_ipx_lobby_voice(next.mode, 1, Number(next.editable));
    if (next.revision !== before.revision || next.state !== 'available') disconnect();
    if (next.state === 'unavailable') render('Voz no disponible');
    else if (next.state === 'transition') render('Cambiando de canal');
    else if (!optedIn) render('Micrófono desactivado');
    if (optedIn && next.state === 'available' &&
        (next.revision !== before.revision || before.state !== 'available')) void connect();
    trace('estado', next.state, next.phase, next.mode, next.revision, 'editable=' + next.editable);
  }

  return {
    open(output) { send = output; },
    close() { send = undefined; receiveView({ state: 'outside' }); },
    receive(bytes) {
      if (bytes[0] !== 0x17 || bytes[1] !== 0x42) return false;
      try {
        const next = JSON.parse(new TextDecoder().decode(bytes.subarray(2)));
        if (next.type === 'spatial-policy') {
          receiveSpatial(next);
        } else if (next.type === 'setting') {
          if (next.result !== 'confirmed') trace('modo-rechazado', next.result);
        } else if (next.id) {
          if (pending?.id === next.id) pending.reply(next);
        } else if (next.state === 'outside' ||
                   ['available', 'unavailable', 'transition'].includes(next.state)) {
          receiveView(next);
        }
      } catch {
        trace('respuesta-invalida');
      }
      return true;
    },
  };
}

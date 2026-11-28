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
    'Activar voz': 'Enable voice chat',
    'Silenciar micrófono': 'Mute microphone',
    'Activar micrófono': 'Unmute microphone',
    'Activar sonido': 'Enable audio',
    'Escuchando con el micrófono silenciado': 'Listening with microphone muted',
    'Micrófono pausado por el navegador': 'Microphone suspended by browser',
    'Voz conectada': 'Voice chat connected',
    'Voz desconectada': 'Voice chat disconnected',
    'Voz no disponible': 'Voice chat unavailable',
    'Conectando voz': 'Connecting voice chat…',
    'Permiso de micrófono denegado': 'Microphone permission denied',
    'No se pudo conectar la voz': 'Could not connect voice chat',
    'No se pudo cambiar el micrófono': 'Could not change microphone state',
    'El navegador bloqueó la reproducción': 'Audio unavailable',
    'Cambiando de canal': 'Switching voice channel…',
    'Micrófono desactivado': 'Microphone off',
    'Voz desactivada en esta sala': 'Voice chat is off in this room',
  };
  const text = message => english ? messages[message] ?? message : message;
  const panel = document.createElement('fieldset');
  panel.hidden = true;
  panel.id = 'lobby-voice';
  panel.innerHTML = `<legend>${text('Voz multijugador')}</legend>${lobby ? '' : `
    <button type="button" id="voice-enable">${text('Activar voz')}</button>
    <button type="button" id="voice-mute" hidden>${text('Silenciar micrófono')}</button>
    <button type="button" id="voice-play" hidden>${text('Activar sonido')}</button>
    <span id="voice-status" role="status"></span>`}
    <div id="voice-media" hidden></div>`;
  toolbar.append(panel);
  const select = id => panel.querySelector('#' + id);
  const enable = select('voice-enable');
  const mute = lobby?.querySelector('[data-lobby-voice="mic"]') ?? select('voice-mute');
  const speaker = lobby?.querySelector('[data-lobby-voice="speaker"]');
  const play = lobby?.querySelector('[data-lobby-voice="play"]') ?? select('voice-play');
  const status = lobby?.querySelector('[role="status"]') ?? select('voice-status');
  const media = select('voice-media');
  const tracks = new Map();
  const trace = (event, ...values) => log('[multiplayer-voice]', event, ...values);

  let send, room, pending, watchMic;
  let view = { state: 'outside' };
  let id = 0, settingId = 0, pendingSetting;
  let optedIn = false, muted = Boolean(lobby), listenMuted = false;
  let cleanup = Promise.resolve();
  let spatialPeers = new Map(), spatialUntil = 0, spatialTimer, appliedPermissions;

  function voiceState() {
    const available = view.state === 'available' &&
      Boolean(window.LivekitClient && (lobby || navigator.mediaDevices?.getUserMedia));
    const connected = room?.state === 'connected';
    const publication = connected && room.localParticipant
      .getTrackPublication(window.LivekitClient.Track.Source.Microphone);
    const track = publication?.track?.mediaStreamTrack;
    return {
      available, connected, transitioning: view.state === 'transition' || Boolean(room && !connected),
      microphone: Boolean(track && !muted && !publication.isMuted && track.enabled &&
        !track.muted && track.readyState === 'live'),
      microphoneMuted: muted, microphoneBusy: mute.disabled,
      listening: Boolean(connected && !listenMuted && room.canPlaybackAudio),
      listeningMuted: listenMuted,
      message: status.textContent
    };
  }

  function render(message) {
    const connected = room?.state === 'connected';
    panel.hidden = Boolean(lobby) || view.state === 'outside';
    if (lobby) {
      const state = voiceState();
      lobby.hidden = view.phase !== 'lobby' || view.state === 'outside';
      mute.setAttribute('aria-label', muted ? 'Enable microphone' : 'Mute microphone');
      mute.setAttribute('aria-pressed', String(state.microphone));
      mute.setAttribute('aria-disabled', String(!state.available || state.transitioning || !navigator.mediaDevices?.getUserMedia));
      speaker.setAttribute('aria-label', state.listening ? 'Mute voice playback' : 'Enable voice playback');
      speaker.setAttribute('aria-pressed', String(state.listening));
      speaker.setAttribute('aria-disabled', String(!state.available || state.transitioning));
    } else {
      enable.hidden = connected;
      enable.disabled = view.state !== 'available' || Boolean(room);
      mute.hidden = !connected;
      mute.textContent = text(muted ? 'Activar micrófono' : 'Silenciar micrófono');
    }
    if (!connected) play.hidden = true;
    if (message !== undefined) status.textContent = text(message);
    module.nfsTouchVoiceChanged?.(voiceState());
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
    track?.addEventListener('ended', update);
    watchMic = () => {
      track?.removeEventListener('mute', update);
      track?.removeEventListener('unmute', update);
      track?.removeEventListener('ended', update);
    };
    update();
  }

  async function connect(gesture = false) {
    if (view.state !== 'available' || room || !optedIn) return;
    const sdk = window.LivekitClient;
    if (!sdk || !lobby && !navigator.mediaDevices?.getUserMedia) return render('Voz no disponible');
    const revision = view.revision;
    const current = new sdk.Room({ disconnectOnPageLeave: true, publishDefaults: { stopMicTrackOnMute: true } });
    room = current;
    const active = () => room === current && view.state === 'available' && view.revision === revision;
    let stage = 'ticket';
    render('Conectando voz');
    if (gesture) current.startAudio().catch(() => { if (active()) play.hidden = false; });
    current.on(sdk.RoomEvent.TrackSubscribed, (track, publication, participant) => {
      if (!active() || track.kind !== 'audio' || publication.source !== sdk.Track.Source.Microphone) return;
      const element = track.attach();
      element.muted = listenMuted;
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
      if (active()) {
        play.hidden = current.canPlaybackAudio;
        render();
      }
    });
    current.on(sdk.RoomEvent.Disconnected, () => {
      if (!active()) return;
      trace('disconnect', stage);
      if (stage !== 'connected') return; // The pending connect reports its own error.
      disconnect();
      render('Voz desconectada');
    });
    try {
      await cleanup;
      if (!active()) return;
      trace('ticket-requested', view.phase, revision);
      const grant = await requestTicket(revision);
      if (!active()) return;
      const url = new URL(grant.url, location.href);
      if (url.protocol === 'http:' || url.protocol === 'https:')
        url.protocol = url.protocol === 'https:' ? 'wss:' : 'ws:';
      stage = 'rtc';
      trace('rtc-connecting', view.phase, revision);
      await current.connect(url.toString(), grant.token, { autoSubscribe: !view.spatial });
      if (!active()) { await current.disconnect(true); return; }
      if (view.spatial) {
        // Establish the empty ACL before publishing a microphone in this channel.
        current.localParticipant.setTrackSubscriptionPermissions(false, []);
        appliedPermissions = '';
        updateSpatial();
        spatialTimer = setInterval(updateSpatial, 50);
      }
      if (!muted) {
        stage = 'microphone';
        trace('microphone-requested');
        await current.localParticipant.setMicrophoneEnabled(true);
        trace('microphone-published');
      }
      if (!active()) { await current.disconnect(true); return; }
      stage = 'connected';
      watch(current, sdk);
      trace('canal-activo', view.phase, revision, 'muted=' + muted);
    } catch (error) {
      if (!active()) return;
      disconnect();
      if (lobby) muted = true;
      render(error.name === 'NotAllowedError' ? 'Permiso de micrófono denegado' : 'No se pudo conectar la voz');
      trace('fallo', stage, error.name);
    }
  }

  function enableVoice() { optedIn = true; void connect(true); }
  async function toggleMicrophone() {
    trace('gesture', 'microphone');
    const current = room;
    if (!navigator.mediaDevices?.getUserMedia) return render('Voz no disponible');
    if (!current && voiceState().available) {
      muted = false;
      enableVoice();
      return;
    }
    if (current?.state !== 'connected' || mute.disabled) return;
    mute.disabled = true;
    const previouslyMuted = muted;
    // Save the preference before the asynchronous call so a channel switch
    // during that call cannot activate a microphone the user just muted.
    muted = !muted;
    render();
    try {
      if (!muted) trace('microphone-requested');
      await current.localParticipant.setMicrophoneEnabled(!muted);
      if (room !== current) { await current.disconnect(true); return; }
      watch(current, window.LivekitClient);
      trace('microfono', 'muted=' + muted);
    } catch (error) {
      if (room === current) {
        muted = previouslyMuted;
        render(error.name === 'NotAllowedError' ? 'Permiso de micrófono denegado' : 'No se pudo cambiar el micrófono');
      }
    } finally {
      mute.disabled = false;
      render();
    }
  }
  if (enable) enable.onclick = enableVoice;
  mute.onclick = toggleMicrophone;
  function toggleListening() {
    trace('gesture', 'speaker');
    if (view.state === 'outside' || view.state === 'unavailable' || view.state === 'off') return;
    if (lobby && !room && voiceState().available) {
      muted = true;
      listenMuted = false;
      enableVoice();
      return;
    }
    listenMuted = !listenMuted;
    for (const { element } of tracks.values()) element.muted = listenMuted;
    if (!listenMuted && room?.state === 'connected' && !room.canPlaybackAudio) void play.onclick();
    trace('escucha-local', 'muted=' + listenMuted);
    render();
  }
  if (speaker) speaker.onclick = toggleListening;

  play.onclick = async () => {
    const current = room;
    try {
      await current?.startAudio();
      if (current && room === current) {
        play.hidden = current.canPlaybackAudio;
        render();
      }
    } catch {
      if (room === current) render('El navegador bloqueó la reproducción');
    }
  };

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
      optedIn = listenMuted = false;
      muted = Boolean(lobby);
      disconnect();
      render('');
      return;
    }
    module._nfs_ipx_lobby_voice(next.mode, 1, Number(next.editable));
    if (next.revision !== before.revision || next.state !== 'available') disconnect();
    if (next.state === 'off') {
      optedIn = false;
      muted = true;
      render('Voz desactivada en esta sala');
    } else if (next.state === 'unavailable' || (next.state === 'available' && !voiceState().available)) render('Voz no disponible');
    else if (next.state === 'transition') render('Cambiando de canal');
    else if (!optedIn) render('Micrófono desactivado');
    else render();
    if (optedIn && next.state === 'available' &&
        (next.revision !== before.revision || before.state !== 'available')) void connect();
    trace('estado', next.state, next.phase, next.mode, next.revision, 'editable=' + next.editable);
  }

  return {
    voiceState, toggleMicrophone, toggleListening, modeChoices, setMode,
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
          if (next.result !== 'confirmed') trace('modo-rechazado', next.result);
        } else if (next.id) {
          if (pending?.id === next.id) pending.reply(next);
        } else if (next.state === 'outside' ||
                   ['available', 'unavailable', 'transition', 'off'].includes(next.state)) {
          receiveView(next);
        }
      } catch {
        trace('respuesta-invalida');
      }
      return true;
    },
  };
}

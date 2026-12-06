function createNfsCustomMusic({window: win, document: doc, Module, gameVolume}) {
  const phases = {menu:1, race:2, paused:3};
  const key = 'nfs3.custom-music.v1';
  const categories = ['menu', 'race'];
  const digest = /^[a-f0-9]{32}$/;
  const maxTracks = 2045; // Native labels reserve 2048 IDs per selector, including three modes.
  let catalog = {menu:[], race:[]};
  const defaults = {menu:'original', race:'original'};
  let settings = defaults;
  try { settings = {...defaults, ...JSON.parse(win.localStorage.getItem(key))}; } catch {}
  let audio, context, gain, current, category, option, lastSaved, lastNative, nativeElapsed;
  let lastTick = 0, globalGain = 1, nativeGain = 0, clock, unlocked = false, unlocking = false, want = false;
  let mixedNext, shuffle = [];
  let clearing = false, stopped = false;
  const failed = new Set();
  gameVolume.subscribe(value => { globalGain = value / 100; applyGain(); });

  function applyGain() {
    if (gain) gain.gain.value = globalGain * nativeGain;
  }

  function replacement(phase) {
    if (!stopped) Module._nfs_music_replace?.(phase);
  }

  function selection(group, preferences) {
    const value = preferences[group];
    if (!catalog[group].length || value === 'original') return 0;
    if (value === 'custom') return 1;
    if (value === 'mixed') return 2;
    const row = catalog[group].findIndex(track => track.id === value);
    return row < 0 ? 0 : row + 3;
  }

  function preference(group, row) {
    return ['original', 'custom', 'mixed'][row] ?? catalog[group][row - 3]?.id ?? 'original';
  }

  function label(track) {
    const full = track.artist ? track.title + ' - ' + track.artist : track.title;
    const punctuation = {'–':'-', '—':'-', '’':"'", '‘':"'", '“':'"', '”':'"', 'ß':'ss', 'ø':'o', 'Æ':'AE', 'æ':'ae', 'Œ':'OE', 'œ':'oe'};
    // EA's font renderer takes single-byte game text. Keep the ID3 title
    // separately and present a readable Latin transcription where possible.
    const rendered = [...full.normalize('NFKD').replace(/\p{M}/gu, '')].map(ch =>
      punctuation[ch] ?? (ch >= ' ' && ch <= '~' ? ch : '')).join('').trim();
    const title = rendered || 'Track ' + track.id.slice(0, 8);
    return title.length > 48 ? title.slice(0, 45) + '...' : title;
  }

  async function prepare() {
    if (!Module._nfs_music_state) return;
    const abort = new AbortController();
    const timeout = win.setTimeout(() => abort.abort(), 1800);
    try {
      const response = await win.fetch('/custom-music/catalog', {cache:'no-store', signal:abort.signal});
      if (!response.ok) return;
      const result = await response.json();
      for (const group of categories) {
        if (!Array.isArray(result[group])) continue;
        catalog[group] = result[group].filter(track => track &&
          typeof track.title === 'string' && typeof track.artist === 'string' &&
          digest.test(track.id) && digest.test(track.version)).slice(0, maxTracks);
      }
      if (!catalog.menu.length && !catalog.race.length) return;
      const menu = selection('menu', settings), race = selection('race', settings);
      const lines = [menu + '\t' + race, ...catalog.menu.map(track => 'M\t' + label(track)),
        ...catalog.race.map(track => 'R\t' + label(track))];
      Module.FS.writeFile('/game/custom-music.tsv', lines.join('\n') + '\n');
      lastSaved = menu | (race << 16);
    } catch {
      catalog = {menu:[], race:[]}; // A missing mount or catalogue must never gate the game.
    } finally { win.clearTimeout(timeout); }
  }

  function nextTrack(group, last) {
    if (!shuffle.length) {
      shuffle = catalog[group].filter(track => !failed.has(track.version));
      for (let i = shuffle.length - 1; i > 0; --i) {
        const j = Math.floor(Math.random() * (i + 1));
        [shuffle[i], shuffle[j]] = [shuffle[j], shuffle[i]];
      }
      if (shuffle.length > 1 && shuffle.at(-1) === last)
        [shuffle[0], shuffle[shuffle.length - 1]] = [shuffle.at(-1), shuffle[0]];
    }
    return shuffle.pop();
  }

  function play() {
    if (!current || !want || !unlocked || context.state !== 'running') return;
    const playing = current;
    const attempt = audio.play();
    attempt?.catch(error => {
      if (playing !== current || error.name === 'AbortError' || !want) return;
      replacement(0);
      if (error.name === 'NotAllowedError') {
        unlocked = false;
        return;
      }
      failed.add(playing.version);
      advance();
    });
  }

  function unload() {
    replacement(0);
    if (!current) return;
    current = undefined;
    if (win.navigator.mediaSession) win.navigator.mediaSession.metadata = null;
    clearing = true;
    audio.pause();
    audio.removeAttribute('src');
    audio.load();
    clearing = false;
  }

  function begin(track) {
    unload();
    if (!track || failed.has(track.version)) return;
    current = track;
    if (win.navigator.mediaSession && win.MediaMetadata) {
      win.navigator.mediaSession.metadata = new win.MediaMetadata({title:track.title, artist:track.artist});
    }
    audio.src = '/custom-music/' + category + '/' + track.id + '/' + track.version;
    play();
  }

  function advance() {
    if (option === 1) {
      begin(nextTrack(category, current));
    } else if (option === 2) {
      if (mixedNext === 'original') {
        unload();
        nativeElapsed = 0;
        mixedNext = 'custom';
      } else {
        mixedNext = 'original';
        begin(nextTrack(category, current));
        nativeElapsed = 0;
      }
    } else if (option >= 3 && current && !failed.has(current.version)) {
      audio.currentTime = 0;
      play();
    } else {
      unload();
    }
  }

  function tick() {
    if (!audio || stopped) return;
    const state = Module._nfs_music_state() >>> 0;
    const phase = state & 255;
    const nextCategory = phase === phases.menu ? 'menu' : phase === phases.race ? 'race' : null;
    if (state) {
      const saved = Module._nfs_music_saved() >>> 0;
      if (saved !== lastSaved) {
        lastSaved = saved;
        const updated = {menu:preference('menu', saved & 65535), race:preference('race', saved >>> 16)};
        try { win.localStorage.setItem(key, JSON.stringify(updated)); } catch {}
      }
    }
    if (!nextCategory || doc.hidden) {
      if (phase !== phases.paused && !doc.hidden) {
        unload();
        category = undefined;
      } else if (current) {
        audio.pause();
      }
      replacement(0);
      want = false;
      lastTick = 0;
      return;
    }
    nativeGain = ((state >>> (nextCategory === 'race' ? 16 : 8)) & 127) / 127;
    applyGain();
    const packed = Module._nfs_music_draft() >>> 0;
    const nextOption = nextCategory === 'menu' ? packed & 65535 : packed >>> 16;
    const now = win.performance.now();
    const handle = Module._nfs_music_soundtrack();
    const wasWanted = want;
    want = true;
    if (category !== nextCategory || option !== nextOption) {
      unload();
      category = nextCategory;
      option = nextOption;
      shuffle = [];
      if (option === 2) mixedNext = Math.random() < .5 ? 'original' : 'custom';
      if (option < 3) advance();
      else begin(catalog[category][option - 3]);
    } else if (option === 2 && !current) {
      nativeElapsed += lastTick ? Math.min(500, now - lastTick) : 0;
      // EA can keep a single stream alive for its interactive soundtrack.
      // Give it an audible slot even then; this clock belongs only to playback.
      if (nativeElapsed >= 90000 || (nativeElapsed >= 12000 && lastNative >= 0 && handle !== lastNative))
        advance();
    } else if (current && !wasWanted) play();
    lastTick = now;
    lastNative = handle;
  }

  function activate(event) {
    if (stopped || !event?.isTrusted || (!catalog.menu.length && !catalog.race.length)) return;
    if (!audio) {
      const AudioContext = win.AudioContext || win.webkitAudioContext;
      if (!AudioContext) return;
      try {
        context = new AudioContext();
        gain = context.createGain();
        audio = new win.Audio();
        audio.preload = 'none';
        context.createMediaElementSource(audio).connect(gain).connect(context.destination);
        applyGain();
      } catch {
        context?.close().catch(() => {});
        audio = undefined;
        return;
      }
      audio.addEventListener('playing', () => {
        if (current && want && !audio.paused && context.state === 'running')
          replacement(phases[category]);
      });
      for (const signal of ['waiting', 'pause']) audio.addEventListener(signal, () => replacement(0));
      audio.addEventListener('error', () => {
        if (!clearing && current && audio.error) {
          failed.add(current.version);
          advance();
        }
      });
      audio.addEventListener('ended', () => {
        if (current && want) advance();
      });
      context.addEventListener('statechange', () => {
        if (context.state !== 'running') replacement(0);
        else play();
      });
      clock = win.setInterval(tick, 80);
      doc.addEventListener('visibilitychange', tick);
      win.addEventListener('pagehide', () => {
        want = false;
        replacement(0);
        audio.pause();
      });
      win.addEventListener('pageshow', tick);
    }
    context.resume().catch(() => {});
    if (!unlocked && !current) {
      if (unlocking) return;
      unlocking = true;
      // Authorize this element in the user's gesture without requesting an
      // unselected track. Reuse the same element for Safari's autoplay policy.
      const wav = new Uint8Array(124);
      wav.set([82,73,70,70,116,0,0,0,87,65,86,69,102,109,116,32,16,0,0,0,1,0,1,0,
        64,31,0,0,64,31,0,0,1,0,8,0,100,97,116,97,80,0,0,0]);
      wav.fill(128, 44);
      const url = win.URL.createObjectURL(new Blob([wav], {type:'audio/wav'}));
      audio.src = url;
      audio.play().then(() => { unlocked = true; play(); }).catch(() => {}).finally(() => {
        unlocking = false;
        win.URL.revokeObjectURL(url);
      });
    } else {
      unlocked = true;
      play();
    }
  }

  function stop() {
    stopped = true;
    want = false;
    if (!audio) return;
    win.clearInterval(clock);
    doc.removeEventListener('visibilitychange', tick);
    unload();
    context.close().catch(() => {});
  }

  return {prepare, activate, stop};
}

if (typeof module !== 'undefined') module.exports = {createNfsCustomMusic};

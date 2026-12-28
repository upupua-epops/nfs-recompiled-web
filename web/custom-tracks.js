async function prepareNfsCustomTracks(Module, catalogueInfo) {
  const tracks = [];
  let originals = [];
  const trackDirectory = '/nfs3-custom-tracks';
  const profileDirectory = '/nfs3-custom-profile';
  const stages = new Map();

  async function fetchTrackObject(kind, asset, signal) {
    if (!/^[0-9a-f]{64}$/.test(asset.sha256) || !Number.isSafeInteger(asset.size) ||
        asset.size < 1 || asset.size > 128 * 1024 * 1024)
      throw Error('Invalid track asset');
    const bytes = asset.sha256.match(/../g).map(byte => parseInt(byte, 16));
    const integrity = 'sha256-' + btoa(String.fromCharCode(...bytes));
    for (const cache of ['default', 'reload']) {
      try {
        const response = await fetch('/nfs-track-assets/' + kind + '/' + asset.sha256,
          {integrity, cache, signal, mode: 'same-origin'});
        if (!response.ok) throw Error('Track asset download failed');
        const data = new Uint8Array(await response.arrayBuffer());
        if (data.byteLength !== asset.size) throw Error('Wrong track asset length');
        return data;
      } catch (error) {
        if (cache === 'reload' || signal?.aborted) throw error;
      }
    }
  }

  function clearStage(index) {
    const stage = stages.get(index);
    if (!stage) return;
    const FS = Module.FS;
    stage.controller.abort();
    Module._nfs_track_art_ready?.(index, 0);
    for (const name of FS.readdir(stage.directory))
      if (name !== '.' && name !== '..') FS.unlink(stage.directory + '/' + name);
    FS.rmdir(stage.directory);
    stages.delete(index);
  }

  const flags = ['reverse', 'mirror', 'night', 'weather', 'traffic', 'pursuit'];
  if (catalogueInfo) {
    const catalogue = JSON.parse(new TextDecoder('utf-8', {fatal: true})
      .decode(await fetchTrackObject('catalogue', catalogueInfo)));
    if (catalogue.schema !== 1 || !Array.isArray(catalogue.addons) || catalogue.addons.length > 55)
      throw Error('Incompatible track catalogue');
    originals = Array.isArray(catalogue.originals) ? catalogue.originals : [];
    for (const entry of catalogue.addons) {
      if (!/^[a-z][a-z0-9-]{0,30}$/.test(entry.id) || tracks.some(track => track.id === entry.id) ||
          !/^[0-9a-f]{64}$/.test(entry.revision) || !Number.isInteger(entry.engineProfile) ||
          entry.engineProfile < 0 || entry.engineProfile > 7 || typeof entry.name !== 'string' ||
          !entry.name.length || /[\x00-\x1f\x7f]/.test(entry.name) || !Array.isArray(entry.variants) ||
          !entry.variants.every(flag => flags.includes(flag)) || !entry.files)
        throw Error('Invalid addon track description');
      for (const name of Object.keys(entry.files))
        if (!/^[a-z0-9][a-z0-9_]{0,23}\.[a-z0-9]{1,3}$/.test(name))
          throw Error('Invalid addon track file name');
      tracks.push({...entry, flags: flags.reduce((mask, flag, index) =>
        entry.variants.includes(flag) ? mask | 1 << index : mask, 0)});
    }
  }
  Module.FS.mkdirTree(trackDirectory);
  Module.FS.writeFile(trackDirectory + '/catalogue.tsv', 'NFS3-TRACKS-1\n' + tracks
    .map(track => [track.id, track.engineProfile, track.flags, track.name].join('\t') + '\n').join(''));

  Module.nfsCustomTracks = {
    openProfile() {
      const FS = Module.FS;
      for (const folder of ['config', 'stats/carspecs', 'save'])
        FS.mkdirTree(profileDirectory + '/fedata/' + folder);
      this.resetRecords();
      for (const file of ['config/config.dat', 'stats/carspecs/player1.spc', 'stats/carspecs/player2.spc']) {
        const suffix = '/fedata/' + file;
        if (FS.analyzePath('/game' + suffix).exists)
          FS.writeFile(profileDirectory + suffix, FS.readFile('/game' + suffix), {canOwn: true});
      }
    },
    resetRecords() {
      const file = profileDirectory + '/fedata/stats/records.dat';
      if (Module.FS.analyzePath(file).exists) Module.FS.unlink(file);
    },
    prepare(index, retry = false) {
      const previous = stages.get(index);
      if (previous && (previous.status !== -1 || !retry)) return previous.status;
      clearStage(index);
      const track = tracks[index];
      if (!track) return -1;
      const stage = {directory: trackDirectory + '/' + index, status: 0, artwork: 0,
        controller: new AbortController()};
      stages.set(index, stage);
      Module.FS.mkdir(stage.directory);
      const {signal} = stage.controller;
      const files = Object.entries(track.files);
      let cursor = 0;
      async function download() {
        while (cursor < files.length) {
          const [name, asset] = files[cursor++];
          const data = await fetchTrackObject('objects', asset, signal);
          if (signal.aborted) return;
          Module.FS.writeFile(stage.directory + '/' + name, data, {canOwn: true});
          if (name === 'selection.viv' || name === 'loading.qfs') {
            stage.artwork |= name === 'selection.viv' ? 1 : 2;
            Module._nfs_track_art_ready?.(index, stage.artwork);
          }
        }
      }
      stage.promise = Promise.all([download(), download(), download()]).then(() => {
        if (!signal.aborted) stage.status = 1;
      }, () => {
        if (signal.aborted) return;
        stage.status = -1;
      });
      return stage.status;
    },
    status(index) {
      return stages.get(index)?.status ?? 0;
    },
    retain(indices) {
      for (const index of stages.keys())
        if (!indices.includes(index)) clearStage(index);
    },
    clear() {
      for (const index of stages.keys()) clearStage(index);
    },
  };

  if (originals.length !== 9) return;
  let pendingPlan, displayPlan, seriesResult, epoch = 0;
  let conversionGrid, localNode;
  let roomStages = [];
  function sendRoomFrame(send, op, data) {
    const body = new TextEncoder().encode(JSON.stringify(data));
    if (body.length > 8189) return false;
    const frame = new Uint8Array(body.length + 3);
    frame.set([0x17, 0x44, op]);
    frame.set(body, 3);
    return send(frame);
  }
  function validRound(round) {
    if (!round || !Number.isInteger(round.row) || round.row < 0 || round.row >= 64)
      return false;
    const collection = round.row < 9 ? originals : tracks;
    const index = collection.findIndex(track => track.id === round.id);
    const track = collection[index];
    if (!track || track.revision !== round.revision || track.engineProfile !== round.profile) return null;
    return {...round, localRow: index + (round.row < 9 ? 0 : 9)};
  }
  function clearRoomTracks() {
    ++epoch;
    pendingPlan = undefined;
    displayPlan = undefined;
    seriesResult = undefined;
    conversionGrid = undefined;
    Module._nfs_room_conversion_open?.(0);
    Module._nfs_room_plan_presentation?.(0, 0, 0, 0, 0);
    Module._nfs_room_track_projection?.(-1, -1);
    Module._nfs_room_track_choice?.(-1);
    Module._nfs_room_series_active?.(0);
    for (const index of roomStages) clearStage(index);
    roomStages = [];
  }
  Module.nfsRoomTracks = {
    setLocalNode(node) { localNode = node; },
    conversionGrid(_pointer, count, local, output) {
      if (!conversionGrid || count !== conversionGrid.machines.length || local < 1 || local > count ||
          conversionGrid.machines[local - 1] !== localNode) return 0;
      new Uint32Array(Module.HEAPU8.buffer, output, 2 * count).set(conversionGrid.assignments.flat());
      return conversionGrid.officer | conversionGrid.laps << 8;
    },
    presentation() {
      if (!displayPlan) return null;
      return {mode: displayPlan.mode, index: displayPlan.index,
        count: displayPlan.rounds.length, row: displayPlan.rounds[displayPlan.index].localRow};
    },
    draft() {
      if (!displayPlan) return null;
      return {mode: displayPlan.mode,
        rows: displayPlan.rounds.map(round => round.localRow), laps: displayPlan.laps ?? null};
    },
    selection() {
      if (!pendingPlan) return null;
      const {planId, mode, index, rounds} = pendingPlan;
      return {planId, mode, index, count: rounds.length, row: rounds[index].localRow};
    },
    seriesResult() { return seriesResult ?? null; },
    propose(send, mode, entrants, choices, laps = null) {
      const catalogue = [...originals, ...tracks];
      if (!Array.isArray(choices) || !choices.every(choice => Number.isInteger(choice?.row) && catalogue[choice.row]))
        return false;
      const rounds = choices.map(({row, variants}) => {
        const {id, revision} = catalogue[row];
        return {id, revision, variants};
      });
      return sendRoomFrame(send, 1, {mode, entrants, rounds, ...(mode === 4 && {laps})});
    },
    async receive(bytes, send) {
      if (bytes.length <= 3 || bytes.length > 8192) return;
      const data = JSON.parse(new TextDecoder('utf-8', {fatal: true}).decode(bytes.subarray(3)));
      if (bytes[2] === 2) {
        const ticket = ++epoch;
        const rounds = Array.isArray(data.rounds) ? data.rounds.map(validRound) : [];
        const {index, preparation} = data;
        if (originals.length !== 9 || !/^[0-9a-f]{64}$/.test(data.planId) || !Array.isArray(data.rounds) ||
            !rounds.length || rounds.length > 15 || rounds.some(round => !round) ||
            !Number.isInteger(index) || index < 0 || index >= rounds.length ||
            !Number.isSafeInteger(preparation) || preparation < 1)
          throw Error('This room requires a different circuit catalogue');
        pendingPlan = undefined;
        conversionGrid = undefined;
        Module._nfs_room_conversion_open?.(0);
        displayPlan = {...data, rounds, index};
        const current = rounds[index];
        Module._nfs_room_plan_presentation?.(data.mode, rounds.length, index, current.localRow, data.laps ?? 0);
        if (seriesResult?.planId !== data.planId) seriesResult = undefined;
        Module._nfs_room_track_projection?.(-1, -1);
        Module._nfs_room_series_active?.(0);
        Module._nfs_room_track_choice?.(current.localRow);
        const needed = current.localRow >= 9 ? [current.localRow - 9] : [];
        Module.nfsCustomTracks.retain(needed);
        roomStages = needed;
        await Promise.all(needed.map(index => {
          Module.nfsCustomTracks.prepare(index, true);
          return stages.get(index)?.promise;
        }));
        if (epoch !== ticket) return;
        if (needed.some(index => Module.nfsCustomTracks.status(index) !== 1))
          throw Error('Unable to prepare the room circuits');
        pendingPlan = displayPlan;
        sendRoomFrame(send, 3, {planId: data.planId, index, preparation});
      } else if (bytes[2] === 4) {
        throw Error(data.message || 'Circuit unavailable for this room');
      } else if (bytes[2] === 5 && pendingPlan?.planId === data.planId) {
        const expected = pendingPlan.rounds[data.index];
        if (data.index !== pendingPlan.index || data.preparation !== pendingPlan.preparation ||
            !expected || !validRound(data.current) || expected.row !== data.current.row ||
            expected.revision !== data.current.revision || expected.variants !== data.current.variants)
          throw Error('Room circuit selection differs from the agreed event');
        if (pendingPlan.mode === 4) {
          const {nodes, initialOfficer, laps} = data.conversion ?? {};
          const {machines, assignments} = data;
          if (!Number.isSafeInteger(data.attempt) || data.attempt < 1 || data.attempt > 0xffffffff ||
              !Array.isArray(nodes) ||
              nodes.length < 2 || nodes.length > 16 || !nodes.includes(localNode) || !nodes.includes(initialOfficer) ||
              !nodes.every((node, i) => /^[0-9a-f]{12}$/.test(node) && (!i || nodes[i - 1] < node)) ||
              !Array.isArray(machines) || machines.length !== nodes.length ||
              [...machines].sort().some((node, i) => node !== nodes[i]) ||
              !Array.isArray(assignments) || assignments.length !== nodes.length ||
              !assignments.every(pair => Array.isArray(pair) && pair.length === 2 && pair[0] !== pair[1] &&
                pair.every(model => Number.isInteger(model) && model >= 0 && model <= 255)) ||
              laps !== (pendingPlan.laps ?? (nodes.length <= 4 ? 2 : nodes.length <= 8 ? 3 : 4)))
            throw Error('Invalid Conversion grid');
          if (conversionGrid && (data.previousAttempt !== conversionGrid.attempt ||
              data.attempt <= data.previousAttempt ||
              machines.some((node, i) => node !== conversionGrid.machines[i]) ||
              assignments.some((pair, i) => pair.some((model, k) => model !== conversionGrid.assignments[i][k])) ||
              machines.indexOf(initialOfficer) + 1 !== conversionGrid.officer))
            throw Error('Invalid Conversion restart');
          conversionGrid = {machines, assignments, officer: machines.indexOf(initialOfficer) + 1, laps, attempt: data.attempt};
          Module._nfs_room_conversion_open?.(data.attempt);
        }
        Module._nfs_room_series_active?.([1, 2].includes(pendingPlan.mode) ? 1 : 0);
        Module._nfs_room_track_projection?.(expected.profile, expected.localRow - 9);
      } else if (bytes[2] === 6) {
        const completed = seriesResult && seriesResult.planId === data.completedPlan &&
          seriesResult.index + 1 === seriesResult.total ? seriesResult : undefined;
        clearRoomTracks();
        seriesResult = completed;
      } else if (bytes[2] === 8 && [1, 2].includes(data.mode) && data.mode === pendingPlan?.mode &&
                 data.planId === pendingPlan.planId &&
                 data.index === pendingPlan.index && data.total === pendingPlan.rounds.length &&
                 Array.isArray(data.rows) && Array.isArray(data.mode === 1 ? data.standings : data.qualifiers)) {
        seriesResult = data;
      } else if (bytes[2] === 11 && conversionGrid && data.attempt === conversionGrid.attempt) {
        if (!Number.isInteger(data.tick) || data.tick < 1 || data.tick > 0xffffffff ||
            !Array.isArray(data.fines) || data.fines.length >= conversionGrid.machines.length ||
            !Number.isInteger(data.departed) || data.departed < 0 || data.departed >= (1 << conversionGrid.machines.length))
          return;
        const packed = [0, 0, 0, 0];
        for (const [index, fine] of data.fines.entries()) {
          if (!fine || ![fine.runner, fine.officer].every(value => Number.isInteger(value) &&
              value >= 1 && value <= conversionGrid.machines.length))
            return;
          packed[index >> 2] |= ((fine.officer - 1) | (fine.runner - 1) << 4) << (8 * (index & 3));
        }
        if (Module._nfs_room_conversion_step?.(data.attempt, data.tick, data.fines.length, ...packed, data.departed) === 0)
          Module.closeConversionTransport?.();
      }
    },
    clear(send) { return sendRoomFrame(send, 6, {}); },
    close: clearRoomTracks,
  };
}

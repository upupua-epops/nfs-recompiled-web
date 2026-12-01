// The native observer publishes a complete snapshot at results boundaries.
// This view never writes eligibility or accepts a result from browser input.
globalThis.bindNfsAddonRewards = function(window, document, Module, ready) {
  const button = document.getElementById('addon-rewards');
  const dialog = document.getElementById('addon-reward-dialog');
  const select = document.getElementById('addon-reward-car');
  const details = document.getElementById('addon-reward-details');
  const status = document.getElementById('addon-reward-notice');
  const tracks = ['Hometown', 'Redrock Ridge', 'Atlantica', 'Rocky Pass', 'Country Woods',
    'Lost Canyons', 'Aquatica', 'Summit', 'Empire City'];
  const trophies = {1:'Win Knockout on Expert', 2:'Win Tournament on Expert', 4:'Win Tournament',
    8:'Earn Top Cop on all nine tracks', 16:'Earn Most Wanted on all nine tracks'};
  let metadata, snapshot = '', awards = 0, rows = new Map();

  const trackList = mask => tracks.filter((name,index) => mask & (1 << index));
  function description(kind, modes, circuit, skills, variants, rank, count) {
    if (kind === 'T') return trophies[circuit];
    let action;
    if (kind === 'F') action = rank === 1 ? 'Win' : 'Finish in the top ' + rank;
    else action = {K:'Advance in Knockout', Q:'Meet the police quota', E:'Win as the pursued racer without being arrested'}[kind];
    const mode = kind === 'F' && modes !== 7 ? {1:' in Single Race',2:' in Tournament',4:' in Knockout'}[modes] : '';
    const location = circuit !== 511 ? ' at ' + trackList(circuit).join(' or ') :
      count > 1 ? ' on ' + count + ' different tracks' : '';
    const skill = skills === 2 ? ' on Expert' : skills === 1 ? ' on Beginner' : '';
    const variant = variants === 2 ? ' in reverse' : variants === 4 ? ' with mirror on' : '';
    return action + mode + location + skill + variant;
  }

  function display() {
    details.replaceChildren();
    const row = rows.get(select.value);
    if (!row) return;
    const title = document.createElement('p');
    const car = metadata?.[select.value];
    title.textContent = (row.earned ? 'Unlocked' : 'Locked') +
      (car ? ' · Class ' + 'ABC'[car.class] + ' · ' + (car.police ? 'Police' : 'Civilian') : '');
    details.append(title);
    const list = document.createElement('ul');
    for (const [event, modes, circuit, skills, variants, rank, count, progress] of row.clauses) {
      const item = document.createElement('li');
      const current = trackList(progress);
      const matched = event === 'T' ? progress : current.length;
      item.textContent = description(event, modes, circuit, skills, variants, rank, count) +
        ' · ' + Math.min(count, matched) + '/' + count;
      if (event !== 'T' && current.length && count > 1)
        item.textContent += ' · ' + current.join(', ');
      if (event === 'T' && (circuit === 8 || circuit === 16) && !matched)
        item.textContent += '. Unlock Empire City through Knockout to reach all nine tracks.';
      list.append(item);
    }
    details.append(list);
  }

  function refresh() {
    if (!ready() || !Module.FS) return;
    const online = Module._nfs_touch_online?.();
    const driving = Module._nfs_touch_state?.();
    const path = '/nfs3-addon-rewards-view.tsv';
    if (online || driving || !Module.FS.analyzePath(path).exists) {
      button.hidden = true;
      if (dialog.open) dialog.close();
      return;
    }
    const data = Module.FS.readFile(path, {encoding:'utf8'});
    if (data !== snapshot) {
      snapshot = data;
      const [header, ...lines] = data.trimEnd().split('\n');
      const [,awardVersion,healthy] = header.split('\t').map(Number);
      const earned = [];
      const next = new Map();
      let row;
      if (!metadata) {
        const manifest = '/game/vehicle-addons.json';
        metadata = Module.FS.analyzePath(manifest).exists ?
          JSON.parse(Module.FS.readFile(manifest, {encoding:'utf8'})).newCars || {} : {};
      }
      for (const line of lines) {
        const [kind, ...fields] = line.split('\t');
        if (kind === '+') earned.push(fields[0]);
        else if (kind === '@') {
          row = {earned:fields[1] === '1', clauses:[]};
          next.set(fields[0], row);
        } else row?.clauses.push([kind, ...fields.map(Number)]);
      }
      rows = next;
      const previous = select.value;
      select.replaceChildren();
      for (const [id, record] of rows) {
        const option = document.createElement('option');
        option.value = id;
        option.textContent = (metadata[id]?.name || id) + ' · ' + (record.earned ? 'Unlocked' : 'Locked');
        select.append(option);
      }
      if (rows.has(previous)) select.value = previous;
      display();
      if (awardVersion !== awards && earned.length) {
        status.textContent = 'Unlocked: ' + earned.map(id=>metadata[id]?.name || id).join(', ');
        awards = awardVersion;
      }
      if (!healthy) status.textContent = 'Career progress could not be saved. See the storage status.';
    }
    button.hidden = rows.size === 0;
  }

  document.getElementById('addon-reward-close').addEventListener('click', () => dialog.close());
  button.addEventListener('click', () => {
    refresh();
    if (!button.hidden) dialog.showModal();
  });
  select.addEventListener('change', display);
  dialog.addEventListener('close', () => Module.canvas.focus({preventScroll:true}));
  window.setInterval(refresh, 500);
};

async function loadNfsStartup({Module, document, loading, readManifest, voiceScripts}) {
  function integrity(hash) {
    if (typeof hash !== 'string' || !/^[0-9a-f]{64}$/.test(hash)) throw Error('Invalid startup hash');
    const bytes = hash.match(/../g).map(value => Number.parseInt(value, 16));
    return 'sha256-' + btoa(String.fromCharCode(...bytes));
  }

  function script(url, hash) {
    return new Promise((resolve, reject) => {
      const element = document.createElement('script');
      if (hash) element.integrity = integrity(hash);
      element.onload = resolve;
      element.onerror = () => reject(Error('Could not load ' + url));
      element.src = url;
      document.body.append(element);
    });
  }

  const {info} = await readManifest();
  if (!info.transfer) {
    for (const name of voiceScripts) await script(name);
    await script('nfs3hp.js');
    return;
  }

  const {version, chunks} = info.transfer;
  const total = info.artifacts['nfs3hp.data'].size;
  if (version !== 1 || !Number.isSafeInteger(total) || total <= 0 ||
      !Array.isArray(chunks) || !chunks.length) throw Error('Invalid startup manifest');
  let offset = 0;
  const segments = chunks.map(chunk => {
    integrity(chunk.sha256);
    if (!Number.isSafeInteger(chunk.size) || chunk.size <= 0 || chunk.size > 8 * 1024 * 1024)
      throw Error('Invalid startup segment');
    const result = {...chunk, offset};
    offset += chunk.size;
    return result;
  });
  if (offset !== total) throw Error('Incorrect startup download length');

  const controller = new AbortController();
  const signal = controller.signal;
  const data = new Uint8Array(total);
  let loaded = 0, index = 0;
  loading.stage('Downloading files…', {loaded, total});

  const address = (name, asset) => name + '?v=' + asset.sha256;
  async function fetchBytes(url, asset) {
    const options = {integrity: integrity(asset.sha256), mode: 'same-origin', signal};
    for (const cache of ['default', 'reload']) {
      try {
        const response = await fetch(url, {...options, cache});
        if (!response.ok) throw Error(response.status + ': ' + url);
        const bytes = await response.arrayBuffer();
        if (bytes.byteLength !== asset.size) throw Error('Incorrect length: ' + url);
        return bytes;
      } catch (error) {
        if (signal.aborted || cache === 'reload') throw error;
      }
    }
  }

  async function download() {
    while (index < segments.length) {
      const segment = segments[index++];
      const bytes = await fetchBytes('/nfs-assets/' + segment.sha256, segment);
      data.set(new Uint8Array(bytes), segment.offset);
      loaded += segment.size;
      loading.stage('Downloading files…', {loaded, total});
    }
  }

  const wasm = info.artifacts['nfs3hp.wasm'];
  const compile = fetchBytes(address('nfs3hp.wasm', wasm), wasm).then(bytes => WebAssembly.compile(bytes));
  let compiled;
  try {
    [compiled] = await Promise.all([compile, download(), download(), download(), download()]);
  } catch (error) {
    controller.abort();
    throw error;
  }
  let packageBytes = data.buffer;
  Module.getPreloadedPackage = (name, size) => {
    if (name !== 'nfs3hp.data' || size !== total || !packageBytes) throw Error('Unexpected runtime data request');
    const bytes = packageBytes;
    packageBytes = null;
    delete Module.getPreloadedPackage;
    return bytes;
  };
  Module.instantiateWasm = (imports, ready) => {
    const wasmModule = compiled;
    compiled = null;
    delete Module.instantiateWasm;
    void WebAssembly.instantiate(wasmModule, imports)
      .then(instance => ready(instance, wasmModule))
      .catch(error => Module.onAbort(error.message));
  };
  loading.stage('Preparing files…');
  for (const name of [...voiceScripts, 'nfs3hp.js']) {
    const asset = info.artifacts[name];
    await script(address(name, asset), asset.sha256);
  }
}

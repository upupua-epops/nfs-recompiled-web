function connectNetIpx(module, url, log) {
  return new Promise((resolve, reject) => {
    const socket = new WebSocket(url);
    socket.binaryType = 'arraybuffer';
    const buffer = module._nfs_ipx_buffer();
    let ready = false;
    let localNode = '', joinTraces = 0;
    const netIpx2 = new URL(url).pathname.endsWith('/ipx2');
    const formatNode = bytes => Array.from(bytes, b => b.toString(16).padStart(2, '0')).join('');
    const traceJoin = (edge, bytes, egress) => {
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
    };
    const deadline = setTimeout(() => socket.close(), 8000); // Connection setup only.
    module.netIpxDrain = () => {
      for (let size; (size = module._nfs_ipx_pop());) {
        if (socket.readyState !== WebSocket.OPEN || socket.bufferedAmount > 128 * 1024) {
          module._nfs_ipx_offline();
          socket.close();
          break;
        }
        // Copy out of shared WASM memory before calling WebSocket.send.
        const bytes = module.HEAPU8.slice(buffer, buffer + size);
        socket.send(bytes);
        traceJoin('ws-sent', bytes, true);
      }
    };
    socket.onmessage = (event) => {
      if (!(event.data instanceof ArrayBuffer)) { socket.close(); return; }
      const bytes = new Uint8Array(event.data);
      if ((!ready && (bytes.length !== 6 || bytes[0] !== 2 || bytes[1] !== 0)) ||
          (ready && (bytes.length < 11 || bytes.length > 1477))) { socket.close(); return; }
      if (ready) traceJoin('ws-received', bytes, false);
      module.HEAPU8.set(bytes, buffer);
      module._nfs_ipx_input(bytes.length);
      if (!ready) {
        clearTimeout(deadline);
        ready = true;
        localNode = formatNode(bytes);
        log('[netipx1] ready', new URL(url).pathname, 'node=' + localNode);
        resolve();
      }
    };
    socket.onerror = () => socket.close();
    socket.onclose = () => {
      clearTimeout(deadline);
      module._nfs_ipx_offline();
      log('[netipx1] relay closed');
      if (!ready) reject(new Error('Connect the NET-IPX-1 relay before starting'));
    };
  });
}

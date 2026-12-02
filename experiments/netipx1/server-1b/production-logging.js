// Emscripten captures these callbacks before require() returns the HOST module.
Module['print'] = () => {};
Module['printErr'] = message => {
    // Emscripten 6.0.13 reports its successful mprotect stub on every call.
    if (message === 'warning: unsupported syscall: __syscall_mprotect') return;
    if (message === 'warning: FS.analyzePath is deprecated; use FS.lookupPath or FS.stat instead') return;
    console.error(message);
};

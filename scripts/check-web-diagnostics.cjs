// Integration checks against real Emscripten pthreads and translated CD routines.
// No browser UI or full game boot is validated by these checks.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const project = path.resolve(__dirname, '..');
const build = path.resolve(process.argv[2] || path.join(project, 'build/web-debug'));
const logs = path.join(project, 'local/web-build-logs');
fs.mkdirSync(logs, {recursive: true});

function run(name, executable, args = []) {
    const child = spawnSync(process.execPath,
        [path.join(__dirname, 'run-web-probe.cjs'), path.join(build, executable), ...args],
        {encoding: 'utf8', timeout: 60000, maxBuffer: 8 * 1024 * 1024});
    assert.ifError(child.error);
    const output = child.stdout + child.stderr;
    fs.writeFileSync(path.join(logs, name + '.log'), output);
    const messages = child.stdout.split('\n').filter(line => line.startsWith('WEB-MESSAGE-JSON:'))
        .map(line => JSON.parse(line.slice('WEB-MESSAGE-JSON:'.length)));
    assert.ok(!output.includes('ReferenceError'), name + ': ReferenceError');
    assert.ok(!output.includes('emscripten_proxy_async failed'), name + ': proxy failure');
    return {code: child.status, output, messages};
}

const worker = run('worker-diagnostics', 'web_diagnostics_test.js');
assert.equal(worker.code, 42);
assert.equal(worker.messages.length, 1);
assert.equal(worker.messages[0].mainRuntimeThread, true);
assert.equal(worker.messages[0].message,
    'Worker diagnostic\nUTF-8: español <text>\n' + 'x'.repeat(8192) + '\nEND-OF-FULL-MESSAGE');
assert.ok(worker.output.includes('DIAGNOSTIC-TEST-PASS'));
assert.ok(worker.output.includes('win32::user32::MessageBoxA'));
assert.ok(worker.output.includes('ExitProcess(42)'));
console.log('PASS: full worker message, C++ stack, main-thread UI callback and fatal caller termination.');

const negative = run('startup-without-marker', 'nfs3hp_startup_probe.js', ['--without-cd-marker']);
assert.equal(negative.code, 1);
assert.equal(negative.messages.length, 1);
assert.equal(negative.messages[0].message,
    'To play Need For Speed III you must have the game CD in the CD-ROM drive');
assert.ok(negative.output.includes('guest="D:NFS3.EXE" mapped="/game/nfs3.exe"'));
assert.ok(negative.output.includes('FindFirstFile matches=0'));
assert.ok(negative.output.includes('Application::sub_4b6320'));
assert.ok(negative.output.includes('ExitProcess(0)'));
assert.ok(negative.output.includes('terminate=1'));
console.log('PASS: original CD check reproduces the hidden message and termination when the marker is absent.');

const positive = run('startup-with-marker', 'nfs3hp_startup_probe.js');
assert.equal(positive.code, 0);
assert.equal(positive.messages.length, 0);
assert.ok(positive.output.includes('FindFirstFile matches=1'));
assert.ok(positive.output.includes('terminate=0'));
for (const probe of [negative, positive]) {
    assert.ok(probe.output.includes('unsupported syscall: __syscall_mprotect'));
    assert.ok(probe.output.includes('return=0'));
}
console.log('PASS: original CD marker fixes this check; mprotect warnings persist with successful returns.');
console.log('Safari startup, menus and a completed race remain unvalidated. Logs: ' + logs);

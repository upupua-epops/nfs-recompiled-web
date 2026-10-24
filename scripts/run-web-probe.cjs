// Runs a generated diagnostic executable in Node. This is not a browser test.
const path = require('node:path');
const file = path.resolve(process.argv[2]);
const args = process.argv.slice(3);
process.chdir(path.dirname(file));
const timer = setTimeout(() => {
    console.error('PROBE-TIMEOUT');
    process.exit(1);
}, 45000);
const runtime = require(file);
runtime.onGameMessage = report => {
    console.log('WEB-MESSAGE-JSON:' + JSON.stringify(report));
    if (!report.mainRuntimeThread) throw new Error('Diagnostic UI ran in a pthread');
};
runtime.onExit = code => {
    console.log('PROBE-EXIT:' + code);
    clearTimeout(timer);
    process.exit(code);
};
runtime.onRuntimeInitialized = () => runtime.callMain(args);

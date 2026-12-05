// Retain only the latest exceptional messages in memory.
const criticalMessages = [];
function record(source, ...args) {
  if (!/^\[(?:browser-error|unhandled-rejection|coherence-error|preview-abort|preview-caught|ipx-connect-error|native-error)\]$/.test(source)) return;
  if (criticalMessages.length === 32) criticalMessages.shift();
  criticalMessages.push((source + ' ' + args.map(value => String(value).slice(0, 2048)).join(' ')).slice(0, 2048));
}

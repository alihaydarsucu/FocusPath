// Runs the FocusPath KWin script against a mocked Plasma workspace and
// prints every callDBus() as a JSON line.
const fs = require('fs');
const src = fs.readFileSync(process.argv[2], 'utf8');
const plasma = process.argv[3] || '6';
function signal() { const s = []; return { connect: f => s.push(f), disconnect: f => { const i = s.indexOf(f); if (i < 0) throw new Error('not connected'); s.splice(i, 1); }, emit: (...a) => s.slice().forEach(f => f(...a)), count: () => s.length }; }
function win(dfn, cls, cap) { return { desktopFileName: dfn, resourceClass: cls, caption: cap, captionChanged: signal() }; }
const kitty = win('kitty', 'kitty', 'kitty test');
const calc = win('org.gnome.Calculator', 'gnome-calculator', 'Calculator');
const workspace = plasma === '6' ? { windowActivated: signal(), activeWindow: kitty } : { clientActivated: signal(), activeClient: kitty };
const act = plasma === '6' ? workspace.windowActivated : workspace.clientActivated;
const out = [];
const callDBus = (...a) => out.push(a);
new Function('workspace', 'callDBus', src)(workspace, callDBus);
kitty.caption = 'kitty test — edited'; kitty.captionChanged.emit();
act.emit(calc);
kitty.caption = 'renamed while unfocused'; kitty.captionChanged.emit(); // not focused: no report until it is activated again
act.emit(null);
act.emit(kitty);
if (calc.captionChanged.count() !== 0) throw new Error('calc caption still connected');
out.forEach(a => console.log(JSON.stringify(a)));

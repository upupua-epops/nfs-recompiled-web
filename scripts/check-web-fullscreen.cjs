// Controller tests with a simulated DOM. No browser, game, SDL or GL is run.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
const root = path.resolve(__dirname, '..');
const source = fs.readFileSync(path.join(root, 'web/fullscreen.js'), 'utf8');
const factory = vm.runInNewContext(source + '\ncreateNfsFullscreen;');
const settle = async () => { for (let i=0;i<6;i++) await Promise.resolve(); };

function fixture(available = true, missingAPI = '') {
    const log = [], delivered = [], listeners = new Map();
    function listen(name, fn, capture) {
        const key = name + ':' + !!capture;
        if (!listeners.has(this)) listeners.set(this, new Map());
        const table = listeners.get(this);
        if (!table.has(key)) table.set(key, []);
        table.get(key).push(fn);
    }
    function emit(target, type, event = {}, capture = false) {
        event.target ||= target;
        for (const fn of listeners.get(target)?.get(type+':'+capture) || []) fn(event);
    }
    const doc = {fullscreenEnabled: available, fullscreenElement: null, hidden: false,
        focused: true, addEventListener: listen, hasFocus() {return this.focused;}};
    const style = {width: '', height: '', aspectRatio: '640 / 480'};
    const backing = {width:640,height:480};
    const canvas = {id:'canvas', style, addEventListener:listen,
        focus() {doc.activeElement=this;}, getContext() {throw Error('Must not query or create GL');},
        getBoundingClientRect: () => ({width:parseFloat(style.width)||800, height:parseFloat(style.height)||600})};
    for (const [name,value] of [['width',640],['height',480]]) {
        Object.defineProperty(canvas,name,{get:()=>backing[name],set:()=>{throw Error('Backing size mutation');}});
    }
    const toolbar = {addEventListener:listen};
    const stage = {box:{width:1200,height:700}, getBoundingClientRect() {return this.box;}};
    const button = {disabled:true, attributes:{}, addEventListener:listen,
        setAttribute(k,v) {this.attributes[k]=v;}};
    const shell = {requestFullscreen() {
        ++f.requests; assert.equal(f.inClick,true,'Request must stay in the user click stack');
        return f.request();
    }};
    const win = {addEventListener:listen, devicePixelRatio:2,
        KeyboardEvent: class {constructor(type,values) {Object.assign(this,values);this.type=type;this.isTrusted=false;}},
        ResizeObserver: class {constructor(fn) {f.resizeObserved=fn;} observe(node) {assert.equal(node,stage);}}};
    win.MutationObserver=class {
        constructor(fn) {f.modeChanged=fn;}
        observe(node,options) {assert.equal(node,canvas);assert.equal(options.attributeFilter.join(','),'width,height');}
    };
    doc.getElementById = id => {assert.equal(id,'game-toolbar');return toolbar;};
    canvas.dispatchEvent = event => {
        assert.equal(event.type,'keyup','Cleanup must never inject a keydown/cancel');
        key(event.type,event.code,canvas,false,event);
    };
    const f = {doc,win,canvas,stage,button,shell,toolbar,log,delivered,requests:0,exits:0,
        request: () => Promise.resolve(), exit: () => Promise.resolve()};
    doc.exitFullscreen = () => {++f.exits;return f.exit();};
    if (missingAPI === 'request') delete shell.requestFullscreen;
    if (missingAPI === 'exit') delete doc.exitFullscreen;
    f.api = factory({window:win,document:doc,root:shell,stage,canvas,button,message:{},log:s=>log.push(s)});
    function key(type,code,target=canvas,trusted=true,original={}) {
        const event = Object.assign({code,key:code,location:0,isTrusted:trusted,target,
            stopped:false,defaultPrevented:false,stopPropagation() {this.stopped=true;},
            preventDefault() {this.defaultPrevented=true;}},original);
        emit(win,type,event,true);
        if (target === toolbar) emit(toolbar,type,event);
        if (!event.stopped) delivered.push({type,code,trusted}); // models SDL #window delivery
        return event;
    }
    f.key = key;
    f.click = (trusted=true) => {f.inClick=true;try {emit(button,'click',{isTrusted:trusted});}finally {f.inClick=false;}};
    f.change = element => {doc.fullscreenElement=element;emit(doc,'fullscreenchange');};
    f.emit = emit;
    // Simulate a native SDL source change, not a write by the controller.
    f.sourceSize=(width,height)=>{backing.width=width;backing.height=height;style.aspectRatio=width+' / '+height;f.modeChanged();};
    return f;
}

(async () => {
    const unavailable = fixture(false);
    assert.equal(unavailable.button.disabled,true);
    unavailable.click(); assert.equal(unavailable.requests,0);
    for (const missing of ['request','exit']) {
        const absent=fixture(true,missing);
        assert.equal(absent.button.disabled,true);absent.click();assert.equal(absent.requests,0);
    }
    const f = fixture();
    f.click(false); assert.equal(f.requests,0,'Programmatic clicks cannot request fullscreen');
    let resolve;
    f.request=()=>new Promise(r=>resolve=r);
    f.click(); f.click(); assert.equal(f.requests,1,'Pending requests cannot overlap');
    f.change(f.shell);
    assert.equal(f.canvas.width,640);assert.equal(f.canvas.height,480);

    // Changing mode while fullscreen must not need a window/stage resize.
    for (const [width,height] of [[856,480],[1280,720],[1920,1080],[800,600],[640,480],[1280,720],[856,480]]) {
        f.sourceSize(width,height);
        assert.equal(f.canvas.width,width);assert.equal(f.canvas.height,height);
        assert.ok(Math.abs(parseFloat(f.canvas.style.width)/parseFloat(f.canvas.style.height)-width/height)<1e-12);
        assert.ok(Math.abs(parseFloat(f.canvas.style.width)-((width==856 || width==1280 || width==1920) ? 1200 : 700*4/3))<1e-9);
    }
    f.sourceSize(640,480);
    assert.equal(f.canvas.style.aspectRatio,'640 / 480');
    assert.ok(Math.abs(parseFloat(f.canvas.style.width)/parseFloat(f.canvas.style.height)-4/3)<1e-12);
    assert.equal(parseFloat(f.canvas.style.height),700);
    assert.equal(f.doc.activeElement,f.canvas);
    resolve();await settle();assert.equal(f.button.attributes['aria-pressed'],'true');
    f.stage.box={width:500,height:900};f.win.devicePixelRatio=3;
    f.emit(f.win,'resize');f.resizeObserved();
    assert.equal(f.canvas.style.width,'500px');assert.equal(f.canvas.style.height,'375px');
    f.sourceSize(856,480);
    assert.equal(f.canvas.style.width,'500px');
    assert.ok(Math.abs(parseFloat(f.canvas.style.height)-500*480/856)<1e-12);
    f.sourceSize(1280,720);
    assert.equal(f.canvas.style.width,'500px');assert.equal(f.canvas.style.height,'281.25px');
    f.sourceSize(1920,1080);
    assert.equal(f.canvas.style.width,'500px');assert.equal(f.canvas.style.height,'281.25px');
    assert.equal(f.canvas.width,1920);assert.equal(f.canvas.height,1080);
    f.sourceSize(640,480);
    assert.equal(f.canvas.width,640);assert.equal(f.canvas.height,480);

    f.key('keydown','ArrowUp');
    const escape=f.key('keydown','Escape');
    assert.equal(escape.stopped,false);assert.equal(escape.defaultPrevented,false);
    f.change(null); // Browser consumed keyup: existing SDL path receives only releases.
    assert.deepEqual(f.delivered.slice(-2).map(e=>[e.type,e.code,e.trusted]),
        [['keyup','ArrowUp',false],['keyup','Escape',false]]);
    assert.equal(f.canvas.style.width,'');assert.equal(f.canvas.style.height,'');
    f.key('keyup','Escape');
    const cancel=f.key('keydown','Escape');
    assert.equal(cancel.stopped,false);assert.equal(cancel.defaultPrevented,false);
    f.key('keyup','Escape');
    const before=f.delivered.length;
    f.change(null);assert.equal(f.delivered.length,before,'No duplicate cleanup without tracked keys');

    for (const code of ['Enter','Space','Tab']) {
        const count=f.delivered.length;
        const e=f.key('keydown',code,f.toolbar);
        assert.equal(e.defaultPrevented,false,'Native button activation is retained');
        assert.equal(f.delivered.length,count,'Launcher keys must not reach SDL');
    }
    f.key('keydown','ArrowLeft');f.emit(f.canvas,'blur');
    assert.deepEqual(f.delivered.at(-1),{type:'keyup',code:'ArrowLeft',trusted:false});
    const count=f.delivered.length;f.emit(f.win,'blur');assert.equal(f.delivered.length,count);
    f.key('keydown','ArrowRight');f.doc.hidden=true;f.emit(f.doc,'visibilitychange');
    assert.equal(f.delivered.at(-1).code,'ArrowRight');
    f.doc.activeElement=null;f.doc.focused=false;f.change(f.shell);
    assert.equal(f.doc.activeElement,null,'Do not steal focus from another application');
    // Errors must leave actual state and original canvas intact.
    const denied=fixture();denied.request=()=>Promise.reject(new Error('Denied by policy'));
    denied.click();await settle();assert.equal(denied.button.disabled,false);
    assert.ok(denied.log.some(s=>s.includes('Denied by policy')));
    assert.equal(denied.canvas.style.width,'');
    denied.request=()=>{throw Error('Synchronous denial');};denied.click();
    assert.ok(denied.log.some(s=>s.includes('Synchronous denial')));
    assert.equal(denied.button.disabled,false);
    const exit=fixture();exit.change(exit.shell);exit.exit=()=>Promise.reject(Error('Exit denied'));
    exit.click();await settle();assert.equal(exit.exits,1);assert.equal(exit.doc.fullscreenElement,exit.shell);
    assert.equal(exit.button.attributes['aria-pressed'],'true');
    exit.doc.activeElement=null;exit.doc.hidden=true;exit.change(null);
    assert.equal(exit.doc.activeElement,null,'Do not steal focus from a hidden/background document');

    const html=fs.readFileSync(path.join(root,'web/shell.html'),'utf8');
    const shell=html.match(/<section id="game-shell"[\s\S]*?<\/section>/)[0];
    for (const id of ['canvas','fullscreen','focus-game','start','audio','download','storage-status','storage-retry','storage-temporary'])
        assert.ok(shell.includes(`id="${id}"`),'Required control stays in fullscreen subtree: '+id);
    assert.equal((html.match(/id="canvas"/g)||[]).length,1,'Keep one existing canvas');
    console.log('FULLSCREEN-CONTROLLER-PASS: activation, failures, legacy/856/720 active-aspect CSS transitions, DPR independence, focus, held-key cleanup, unchanged Escape and launcher controls.');
    console.log('Simulated DOM only. Browser rendering, native Escape/SDL delivery and manual gameplay remain unvalidated.');
})().catch(e=>{console.error(e);process.exitCode=1;});

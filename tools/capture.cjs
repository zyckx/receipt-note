// Render the packaged Windows views with an in-memory substitute for Electron IPC.
const { chromium } = require('playwright-core');
const { resolve } = require('node:path');
const fs = require('node:fs');
const assert = require('node:assert/strict');
const model = require('../reference/app/src/model.js');
const manifest = require('../reference/manifest.json');
const output = resolve(__dirname, '../output/playwright');
const files = new Map(manifest.filter(f => f.file.startsWith('src/')).map(f =>
  ['/' + f.file.slice(4), resolve(__dirname, '../reference/app', f.file)]));
const sample = '周六清单\n[x] 整理照片\n( ) 买咖啡豆\n16:30 取快递';
const rows = ['.printer','.machine-header','.vents','.brand','.serial','.control-well','.entry',
  '.printer-display','.controls','.print','.slot','.cutter','.cutter-thumb','.feed','.paper-shadow',
  '.receipt','.receipt-title','.meta','.lines','.line','.check','.barcode','.footer-id','.note-grip',
  '.note-edge','.note-actions','.shred-piece','.mini','.receipt-stack','.stack-deck','.stack-return','.panel',
  '.panel-header','.settings-row','.arch-card','.list-menu'];

async function capture(browser) {
  const context = await browser.newContext({ timezoneId:'Asia/Shanghai', locale:'zh-CN',
    screen:{width:1920,height:1080}, deviceScaleFactor:1, offline:true });
  await context.route('**/*', route => {
    const url = new URL(route.request().url());
    const path = files.get(url.pathname);
    return url.origin === 'https://receipt.test' && path ? route.fulfill({path}) : route.abort();
  });
  const report = {chromium:browser.version(), dpr:1, workArea:[1920,1040], sample, views:{}};
  const errors = [];
  async function view(mode, state, width, id=1) {
    const page = await context.newPage();
    page.on('pageerror', e => errors.push(e.message));
    page.on('console', m => { if (m.type()==='error') errors.push(m.text()); });
    await page.setViewportSize({width, height:state.collapsed ? 160 : 900});
    await page.addInitScript(initial => {
      // Headless Chromium otherwise reports the window width as the work area.
      Object.defineProperties(screen, {availWidth:{value:1920}, availHeight:{value:1040}});
      let current = initial;
      window.receiptAPI = {
        get: () => current, subscribe() {}, animate() {}, onSound() {}, noteHit() {},
        onNoteToolbar(fn) { window.showTools = fn; },
        resize(height, width) { window.requested = {height:Math.ceil(height), width}; },
        action(a) {
          current = window.ReceiptModel.reduce(current, a);
          if (a.type === 'print') current.pending.created = '2026-12-26T02:30:00.000Z';
          return current;
        }
      };
    }, state);
    await page.goto('https://receipt.test/index.html?mode='+mode+'&id='+id);
    await page.waitForFunction(() => window.requested, null, {timeout:5000});
    return page;
  }
  async function save(page, name) {
    const dims = await page.evaluate(async () => {
      await document.fonts.ready;
      await new Promise(r => requestAnimationFrame(() => requestAnimationFrame(r)));
      return document.body.classList.contains('docked') ? {height:160}
        : window.requested;
    });
    await page.setViewportSize({width:dims.width ?? page.viewportSize().width, height:Math.min(900,dims.height)});
    const info = await page.evaluate(selectors => {
      const elements = {};
      for (const selector of selectors) {
        const el = document.querySelector(selector);
        if (!el) continue;
        const {x,y,width,height} = el.getBoundingClientRect();
        const s = getComputedStyle(el);
        elements[selector] = {x,y,width,height, font:s.fontFamily, size:s.fontSize,
          lineHeight:s.lineHeight, color:s.color, background:s.backgroundColor,
          gradient:s.backgroundImage, radius:s.borderRadius, shadow:s.boxShadow,
          transform:s.transform, opacity:s.opacity, clip:s.clipPath};
      }
      return {width:innerWidth,height:innerHeight, elements,
        fonts:[...document.fonts].filter(f=>f.status==='loaded').map(f=>f.family)};
    }, rows);
    assert(Object.keys(info.elements).length, name);
    report.views[name]=info;
    await page.screenshot({path:resolve(output,name+'.png'), omitBackground:true});
    console.log(name,info.width,info.height,info.fonts.join(','));
  }
  async function freeze(p, name, time, animations) {
    const names = await p.evaluate(t=>document.getAnimations().map(a=>{
      a.pause();
      a.currentTime = t;
      return a.animationName;
    }),time);
    assert.deepEqual(names.sort(),animations.sort());
    await save(p,name);
  }

  const s = model.initial();
  if (process.argv.includes('--motion')) {
    await captureMotion(view, s);
    assert.deepEqual(errors, []);
    return;
  }
  fs.mkdirSync(output, { recursive: true });
  const page = await view('printer',s,model.printerWidth(s));
  await save(page,'01-default');
  await page.close();
  s.settings.language = 'zh-CN';
  const printer = await view('printer',s,model.printerWidth(s));
  await printer.locator('.entry').fill(sample);
  await save(printer,'02-input');
  await printer.locator('.controls .icon-btn').nth(1).click();
  assert.equal(await printer.locator('.list-menu button').count(),8);
  await save(printer,'18-lists');
  await printer.locator('.controls .icon-btn').nth(1).click();
  await printer.locator('.entry').press('Control+Enter');
  await printer.locator('.feed').waitFor();
  assert(await printer.locator('.cutter').isDisabled());
  await printer.waitForFunction(()=>!document.querySelector('.cutter').disabled);
  await save(printer,'03-printed');
  const pending = await printer.evaluate(()=>window.receiptAPI.get());
  const knob = await printer.locator('.cutter').boundingBox();
  await printer.mouse.move(knob.x+9,knob.y+9);
  await printer.mouse.down();
  await printer.mouse.move(knob.x+109,knob.y+9);
  await save(printer,'04-drag');
  await printer.mouse.up();
  await printer.waitForFunction(()=>!document.querySelector('.returning'));
  assert.equal(await printer.locator('.feed').count(),1);
  await printer.locator('.cutter').click();
  await printer.locator('.feed').waitFor({state:'detached'});
  const first = await printer.evaluate(()=>window.receiptAPI.get());
  assert.equal(first.notes[0].id,1);
  assert.equal(first.next,2);
  report.cutPosition = first.notes[0].pos;
  await printer.close();
  const note = await view('note',first,model.noteWidth(first.notes[0]));
  await note.evaluate(()=>window.showTools(true));
  await note.locator('.note-actions').evaluate(el=>Promise.all(el.getAnimations().map(a=>a.finished)));
  await save(note,'05-note');
  await note.locator('.check').last().check();
  assert.equal(await note.locator('.line.completed').count(),2);
  await note.close();

  // Isolate keyframes from the live click path, so the timer cannot remove a frame during capture.
  const motion = await view('printer',pending,340);
  await freeze(motion,'19-feed-120ms',120,['feed']);
  await motion.evaluate(()=>{
    document.querySelector('.feed').classList.replace('enter','falling');
    const cutter = document.querySelector('.cutter');
    cutter.style.setProperty('--return-from', (cutter.parentElement.clientWidth-cutter.offsetWidth+2)+'px');
    cutter.classList.add('returning');
  });
  await freeze(motion,'20-fall-125ms',125,['spring-cutter','paper-fall']);
  await freeze(motion,'21-fall-390ms',390,['spring-cutter','paper-fall']);
  await motion.close();
  const shred = await view('note',first,266);
  await shred.evaluate(()=>showShredPieces(document.querySelector('.note-shell')));
  await freeze(shred,'22-shred-350ms',350,Array(5).fill('shred'));
  await shred.close();
  const stack = structuredClone(first);
  for (const [size,paper,font,decoration] of [['m','mint','type','tape'],['l','pink-blue','clean','flower']]) {
    const id=stack.next++;
    stack.notes.push({...stack.notes[0],id,size,paper,font,decoration,flower:'red'});
  }
  const deck = model.reduce(stack,{type:'stackAll'});
  const edit = model.reduce(first,{type:'startEdit',id:1});
  const modes = [
    ['06-stack','stack',deck,354],['07-gap','stack',{...deck,pulledStackId:2},354],
    ['08-pulled','pulled',deck,306,2],['09-settings','settings',first,340],
    ['10-archive','archive',model.reduce(stack,{type:'collect'}),340],
    ['11-note-settings','note-settings',first,320],['12-stack-settings','stack-settings',deck,320],
    ['13-dock-left','printer',{...first,collapsed:true},48],
    ['14-dock-right','printer',{...first,collapsed:true,dockSide:'right'},48],
    ['15-edit','printer',edit,340],
    ['16-medium','printer',{...s,settings:{...s.settings,size:'m',body:'mint'}},370],
    ['17-large','printer',{...s,settings:{...s.settings,size:'l',body:'black'}},418]
  ];
  for (const [name,mode,state,width,id] of modes) {
    const p = await view(mode,state,width,id);
    await p.evaluate(()=>Promise.all(document.getAnimations().map(a=>a.finished)));
    await save(p,name);
    await p.close();
  }
  assert.deepEqual(errors,[]);
  assert.equal(report.views['06-stack'].width,366);
  assert.deepEqual(report.cutPosition, {x:48,y:273});
  for (const [name,width] of [['01-default',298],['16-medium',328],['17-large',376]]) {
    assert.equal(report.views[name].elements['.printer'].width,width);
  }
  assert(report.views['05-note'].fonts.includes('Receipt Pixel SC'));
  assert(report.views['08-pulled'].fonts.includes('Receipt Typewriter CJK'));
  fs.writeFileSync(resolve(output,'measurements.json'),JSON.stringify(report,null,2)+'\n');
}

async function captureMotion(view, state) {
  const root = resolve(__dirname, '../build/motion/original');
  const snap = (page, name, i) => page.screenshot({
    path:resolve(root, name, String(i).padStart(3,'0')+'.png'), omitBackground:true
  });
  // Seek the packaged CSS animations directly so capture speed cannot change the timing.
  async function frames(page, name, ms, names) {
    const animations = await page.evaluateHandle(wanted => document.getAnimations().filter(a => {
      if (!wanted.includes(a.animationName || a.transitionProperty)) return false;
      a.pause();
      return true;
    }), names);
    assert.deepEqual(await animations.evaluate(list=>list.map(a=>a.animationName || a.transitionProperty).sort()),
      names.sort(), name);
    const last = Math.ceil(ms * 60 / 1000);
    for (let i = 0; i <= last; ++i) {
      await animations.evaluate((list,t) => list.forEach(a => a.currentTime = t), i * 1000 / 60);
      await snap(page, name, i);
    }
    await animations.dispose();
    console.log(name, last+1, page.viewportSize(), await page.locator('.paper-shadow').first().boundingBox());
  }
  state.settings.language = 'zh-CN';
  state.settings.sound = false;
  const printed = model.reduce(state, {type:'print', text:sample});
  printed.pending.created = '2026-12-26T02:30:00.000Z';
  const page = await view('printer', printed, model.printerWidth(printed));
  await page.setViewportSize({width:340,height:640});
  await page.evaluate(()=>document.fonts.ready);
  await frames(page,'feed',930,['feed']);
  const cutter = page.locator('.cutter');
  await page.waitForFunction(()=>!document.querySelector('.cutter').disabled);
  const {x, y} = await cutter.boundingBox();
  await page.mouse.move(x+9, y+9);
  await page.mouse.down();
  for (let i = 0; i <= 12; ++i) {
    await page.mouse.move(x+9+Math.round(100*i/12), y+9);
    await snap(page,'drag',i);
  }
  assert.equal((await cutter.boundingBox()).x, x+100);
  // Keep the real drag position, but start the return without the renderer's cleanup timer.
  await page.mouse.up();
  await page.waitForFunction(()=>!document.querySelector('.returning'));
  await page.mouse.move(0,0);
  const travel = await cutter.evaluate(el => {
    const d = el.parentElement.clientWidth - el.offsetWidth + 2;
    el.style.setProperty('--cut-travel',d+'px');
    el.style.setProperty('--return-from','100px');
    el.classList.add('returning');
    return d;
  });
  await frames(page,'spring',350,['spring-cutter']);
  assert.equal((await cutter.boundingBox()).x, x);
  await cutter.evaluate(el => {
    el.classList.remove('returning');
    el.getBoundingClientRect(); // Commit the starting transform before enabling the transition.
    el.classList.add('sweeping');
  });
  await frames(page,'sweep',325,['transform']);
  assert.equal((await cutter.boundingBox()).x, x+travel);
  await cutter.evaluate(el => {
    document.querySelector('.feed').classList.replace('enter','falling');
    el.style.setProperty('--return-from','var(--cut-travel)');
    el.classList.replace('sweeping','returning');
  });
  await frames(page,'drop',520,['spring-cutter','paper-fall']);
  assert.equal((await cutter.boundingBox()).x,x);
  const cut = await page.evaluate(async () => {
    const {left,top} = document.querySelector('.paper-shadow').getBoundingClientRect();
    await action({type:'cut',pos:{x:Math.round(left-10),y:Math.round(top-30)}});
    document.activeElement.blur();
    await document.fonts.ready;
    return window.receiptAPI.get();
  });
  assert.deepEqual(cut.notes[0].pos,{x:48,y:273});
  assert.equal(await page.locator('.feed').count(),0);
  await page.screenshot({path:resolve(root,'after.png'),omitBackground:true});
  await page.close();
  const note = await view('note',cut,model.noteWidth(cut.notes[0]));
  await note.evaluate(()=>document.fonts.ready);
  await note.setViewportSize({width:266,height:await note.evaluate(()=>window.requested.height)});
  await note.screenshot({path:resolve(root,'note.png'), omitBackground:true});
  await note.evaluate(()=>showShredPieces(document.querySelector('.note-shell')));
  await frames(note,'shred',540,Array(5).fill('shred'));
  await note.close();
}
(async () => {
  const browser=await chromium.launch({executablePath:process.env.CHROMIUM_EXE,args:['--mute-audio']});
  try { await capture(browser); } finally { await browser.close(); }
})().catch(e=>{ console.error(e); process.exitCode=1; });

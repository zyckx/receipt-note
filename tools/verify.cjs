// Reference behavior for the Qt port. Uses only extracted pure modules and synthetic notes.
const { test } = require('node:test');
const assert = require('node:assert/strict');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');
const { createHash } = require('node:crypto');
const files = require('../reference/manifest.json');
const m = require('../reference/app/src/model.js');
const { contains, looseNoteAt, looseNoteToolbarAt } = require('../reference/app/src/loose-note-hit.cjs');
const { placePulledReceipt } = require('../reference/app/src/stack-placement.cjs');
const act = (s,type,args={}) => m.reduce(s,{type,...args});
const add = (s,text,pos) => act(act(s,'print',{text}),'cut',{pos});

test('解包的 24 个文件与 ASAR 中的长度和 SHA-256 一致', () => {
  const asar = readFileSync(join(__dirname,'../reference/app.asar'));
  const index = JSON.parse(asar.toString('utf8',16,16+asar.readUInt32LE(12)));
  const base = 8+asar.readUInt32LE(4);
  assert.equal(files.length,24);
  assert.equal(files.reduce((total,f)=>total+f.size,base),asar.length);
  for (const f of files) {
    const entry = f.file.split('/').reduce((dir,name)=>dir.files[name],index);
    const raw = readFileSync(join(__dirname,'../reference/app',f.file));
    const start = base+Number(entry.offset);
    assert.equal(f.sha256,entry.integrity.hash,f.file);
    assert(raw.equals(asar.subarray(start,start+entry.size)),f.file);
    assert.equal(raw.length,f.size,f.file);
    assert.equal(createHash('sha256').update(raw).digest('hex'),f.sha256,f.file);
  }
});

test('三种纸宽与对应的窗口宽度', () => {
  assert.deepEqual(['s','m','l'].map(size=>[
    m.paperWidth(size),m.printerWidth({settings:{size}}),m.noteWidth({size})
  ]),[[202,340,266],[242,370,306],[290,418,354]]);
});

test('空白不出票，文本裁至 600，编号在切纸时才分配', () => {
  const initial = m.initial();
  assert.equal(act(initial,'print',{text:'  '}),initial);
  const p = act(initial,'print',{text:'  '+ '票'.repeat(601)});
  assert.equal(p.pending.text.length,600);
  assert.deepEqual([p.pending.id,p.next,p.notes.length],[null,1,0]);
  assert.equal(act(p,'print',{text:'再按'}),p);
  assert.equal(act(p,'void').next,1);
  const cut = act(p,'cut');
  assert.deepEqual([cut.notes[0].id,cut.next,cut.pending],[1,2,null]);
  assert.equal(act(cut,'cut'),cut);
});

test('重新编辑时隐藏原票，取消复原，重印保留票号、时间和坐标', () => {
  const original = add(m.initial(),'原文',{x:-42,y:92});
  const editing = act(original,'startEdit',{id:1});
  assert.equal(m.onDesktop(editing.notes[0],editing),false);
  assert.equal(act(editing,'cut'),editing);
  assert.deepEqual(act(editing,'void').notes,original.notes);
  const changed = add(editing,'改稿',{x:600,y:500});
  assert.deepEqual(changed.notes,[{...original.notes[0],lines:m.lines('改稿')}]);
  assert.equal(changed.next,2);
});

test('方框、圆圈与普通行可区分，完成状态随格式切换保留', () => {
  const lines = m.lines('- [x] 一\n( ) 二\n三');
  assert.deepEqual(lines.map(l=>l.check),[true,false,null]);
  const text = m.toText(lines);
  assert.equal(text,'☑ 一\n○ 二\n三');
  assert.equal(m.formatSelection(text,0,8,'circle').text,'◉ 一\n○ 二\n三');
  const a = add(m.initial(),text);
  assert.equal(act(a,'toggle',{id:1,index:2}),a);
  assert.equal(act(a,'toggle',{id:1,index:1}).notes[0].lines[1].check,true);
});

test('全局设置更新待切纸，既有票保持原外观', () => {
  const p = act(add(m.initial(),'旧票'),'print',{text:'新票'});
  const changed = act(p,'setting',{key:'size',value:'l'});
  assert.deepEqual([changed.settings.size,changed.pending.size,changed.notes[0].size],['l','l','s']);
  assert.equal(act(changed,'setting',{key:'size',value:'xl'}),changed);
});

test('新票进入可见票堆，批量改色后可以按字段恢复各票原值', () => {
  const s = act(add(add(m.initial(),'甲'),'乙'),'noteSetting',{id:2,key:'paper',value:'mint'});
  const deck = add(act(s,'stackAll'),'丙');
  assert.deepEqual(deck.stackIds,[1,2,3]);
  const blue = act(deck,'stackSetting',{key:'paper',value:'blue-red'});
  assert.deepEqual(blue.notes.map(n=>n.paper),Array(3).fill('blue-red'));
  const restored = act(blue,'stackSetting',{key:'paper',restoreOriginal:true});
  assert.deepEqual(restored.notes.map(n=>n.paper),['white','mint','white']);
  assert.deepEqual(act(restored,'unstack').stackOriginal,{});
});

test('纯堆归档保留成员，混合归档后全部取出会拆开恢复的成员', () => {
  const stack = act(add(m.initial(),'甲'),'stackAll');
  const archived = act(stack,'archiveStack');
  assert.deepEqual(m.desktopStack(archived),[]);
  assert.deepEqual(act(archived,'restoreAll').stackIds,[1]);
  const mixed = act(add(archived,'乙'),'collect');
  assert.deepEqual(mixed.stackIds,[1]);
  assert.deepEqual(act(mixed,'restoreAll').stackIds,[]);
});

test('清空收纳夹保留桌面票，删完最后一张才重置编号', () => {
  const two = add(add(m.initial(),'甲'),'乙');
  const a = act(act(two,'archive',{id:2}),'deleteArchived');
  assert.deepEqual(a.notes.map(n=>n.id),[1]);
  assert.equal(a.next,3);
  assert.equal(act(a,'delete',{id:1}).next,1);
});

test('旧存档启动时保留旧票外观并重置全局默认，归一化无效和重复堆成员', () => {
  const old = {version:1,settings:{language:'ja',paper:'grey',decoration:'clip'},
    notes:[{id:6,lines:m.lines('旧票')}],stackIds:[6,6,7]};
  const s = m.loadForStartup(old);
  assert.deepEqual(s.settings,m.initial().settings);
  assert.deepEqual([s.version,s.next,s.notes[0].size,s.notes[0].decoration,s.notes[0].paper],
    [2,7,'m','tape','white']);
  assert.deepEqual(s.stackIds,[6]);
});

test('重叠时临时抬升优先，再按置顶和登记顺序命中，右下边界排除', () => {
  const paper = {x:10,y:10,width:202,height:130};
  const point = {x:10,y:10};
  const entries = [{id:1,pinned:true,paper},{id:2,pinned:false,paper}];
  assert(contains(paper,point));
  assert(!contains(paper,{x:212,y:10}));
  assert(!contains(paper,{x:10,y:140}));
  assert.equal(looseNoteAt(entries,point,null).id,1);
  assert.equal(looseNoteAt(entries,point,2).id,2);
  assert.equal(looseNoteToolbarAt(entries[0],point,1),1);
  assert.equal(looseNoteToolbarAt(entries[0],point,null),null);
  entries[1].pinned=true;
  assert.equal(looseNoteAt(entries,point,null).id,2);
});

test('抽出先右后左，避让打印机，副屏可提供完整高度时优先，过小则无位置', () => {
  const deck={x:400,y:0,width:366,height:400};
  const area={x:0,y:0,width:1200,height:400};
  const right={x:782,y:0,width:266,height:300};
  assert.deepEqual(placePulledReceipt(deck,[area],null,266,300),right);
  assert.equal(placePulledReceipt(deck,[area],right,266,300).x,118);
  const small={...area,height:200};
  assert.equal(placePulledReceipt(deck,[small,{...area,x:1200}],null,266,300).x,1200);
  assert.equal(placePulledReceipt(deck,[{...small,height:99}],null,266,300),undefined);
});

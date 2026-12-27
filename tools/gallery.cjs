const fs = require('node:fs');
const {resolve} = require('node:path');
const assert = require('node:assert/strict');
const dir = resolve(__dirname, '../output/playwright');
const report = require(dir + '/measurements.json');
const order = [1,2,18,19,3,4,20,21,5,15,22,6,7,8,9,10,11,12,13,14,16,17];
const titles = [
  '默认机身','中文输入','等待切纸','旋钮右移 100 px','散票工具条','三张叠放','抽出后留位','抽出票',
  '全局设置','收纳夹','单票设置','整摞设置','左侧停靠','右侧停靠','编辑已有票','M 档薄荷绿','L 档黑色',
  '列表菜单','出纸 120 ms','落纸 125 ms','落纸 390 ms','碎纸 350 ms'
];
const labels = {
  printer:'机壳','machine-header':'顶栏',vents:'格栅',brand:'品牌字',serial:'编号',
  'control-well':'面板凹槽',entry:'编辑区','printer-display':'状态条',controls:'工具行',print:'打印键',
  slot:'纸槽',cutter:'旋钮热区','cutter-thumb':'圆形旋钮',feed:'出纸区','paper-shadow':'纸影容器',
  receipt:'票面','receipt-title':'票头',meta:'编号与日期',lines:'正文',line:'第一行',check:'勾选框',
  barcode:'条形码','footer-id':'票尾','note-grip':'装饰','note-edge':'侧边热区','note-actions':'侧工具条',
  'shred-piece':'首个碎片',mini:'停靠栏','receipt-stack':'票堆视口','stack-deck':'堆叠区域',
  'stack-return':'收回键',panel:'面板','panel-header':'面板顶栏','settings-row':'首个设置项',
  'arch-card':'首张存票','list-menu':'列表菜单'
};
const views = order.map(n=>{
  const key = Object.keys(report.views).find(k=>parseInt(k)===n);
  const {width,height,elements}=report.views[key];
  const png = fs.readFileSync(resolve(dir,key+'.png'));
  assert.equal(png.readUInt32BE(16),width);
  assert.equal(png.readUInt32BE(20),height);
  const rects=Object.entries(elements).map(([sel,b])=>{
    const name=labels[sel.substring(1)];
    assert(name);
    return [name,sel,b.x,b.y,b.width,b.height];
  });
  return {title:titles[n-1],width,height,rects,image:png.toString('base64')};
});
assert.equal(views.length,Object.keys(report.views).length);
const html = `<!doctype html>
<html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Receipt Note 0.2.35 界面对照</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#282d2b;background:#fafaf7;font:14px/1.5 "Segoe UI","Microsoft YaHei",sans-serif}
button{color:inherit;font:inherit;cursor:pointer;background:transparent;border:0;border-radius:5px}
button:hover{background:#e8ebe4}button:focus-visible{outline:2px solid #18715d;outline-offset:-2px}
header,footer{display:flex;align-items:center;gap:10px;padding:0 22px}
header{height:62px;border-bottom:1px solid #d5d9d2}header strong{font-size:16px;margin-right:auto;letter-spacing:.2px}
header button{border:1px solid #ced3cd;padding:5px 12px;font-size:13px}
header button[aria-pressed=true]{background:#233e36;color:white}
footer{height:36px;font-size:12px;color:#58605a;border-top:1px solid #d5d9d2}
main{display:grid;grid-template-columns:201px minmax(0,1fr) 322px;height:calc(100dvh - 98px)}
nav,aside{padding:12px;overflow:auto}nav button{display:flex;width:100%;gap:13px;padding:7px 10px;align-items:center;text-align:left}
nav span{font:12px Consolas,monospace;color:#747d74}nav button[aria-current=true]{background:#d6e9dc;color:#124c37;font-weight:600}
nav button[aria-current=true] span{color:#124c37}
section{display:flex;flex-direction:column;min-height:0;background:#d5d9d3;border-inline:1px solid #c9cec6}
section.dark{background:#363b3d;color:#f3f5f2}
.bar{display:flex;align-items:center;justify-content:space-between;padding:14px 20px;gap:10px}
.stage{overflow:auto;display:flex;flex:1;padding:18px;background-image:radial-gradient(#66756833 .85px,transparent 1px);background-size:16px 16px}
figure{flex:none;margin:auto;position:relative}img{width:100%;display:block}
#mark{position:absolute;pointer-events:none;outline:1.5px solid #007858;box-shadow:0 0 0 2.5px #fff9;background:#08af7f20}
aside button,.cols{display:grid;grid-template-columns:1fr 86px 94px;width:100%;gap:3px;text-align:left;align-items:center;padding:8px;font-size:13px}
aside button+button{border-top:1px solid #e6e9e4}aside button[aria-pressed=true]{background:#d6e9dc;color:#124c37}
.cols{color:#666f68;font-size:12px}.cols span+span,aside code{text-align:right}
@media(min-width:951px) and (max-height:900px){nav button,aside button,.cols{padding-block:5px}}
code{font:13px Consolas,monospace;white-space:nowrap}
@media(max-width:950px){main{grid-template-columns:minmax(0,1fr) 294px;grid-template-rows:auto minmax(0,1fr)}nav{grid-column:1/-1;display:flex;padding:8px;gap:3px}nav button{width:auto;white-space:nowrap}nav span{display:none}}
@media(max-width:720px){header{height:auto;padding:10px;gap:5px;flex-wrap:wrap}header strong{width:100%}main{display:block;height:auto}section{height:77dvh}footer{height:auto;padding:12px}aside{padding:8px}}
</style>
<header><strong>Receipt Note 0.2.35 界面对照</strong>
<button id="theme" aria-pressed="false">深色底</button><button id="zoom" aria-pressed="false">放大至 150%</button></header>
<main><nav aria-label="界面状态"></nav>
<section><div class="bar"><b id="caption"></b><code id="size"></code></div>
<div class="stage"><figure><img alt=""><div id="mark" hidden></div></figure></div></section>
<aside><div class="cols"><span>点选标记</span><span>左、上</span><span>宽 × 高</span></div><div id="rects"></div></aside></main>
<footer>Windows · Chromium ${report.chromium} 离线渲染 · 坐标为窗口内逻辑像素，保留一位小数。放大只改变预览比例。</footer>
<script>
const views=${JSON.stringify(views)};
const $=s=>document.querySelector(s), nav=$('nav'), img=$('img'), mark=$('#mark'), rects=$('#rects');
let current=0, scale=1;
function resize(){ $('figure').style.width=views[current].width*scale+'px' }
function show(i){
  current=i;
  const v=views[i];
  [...nav.children].forEach((b,j)=>b.setAttribute('aria-current',j===i));
  $('#caption').textContent=img.alt=v.title;
  $('#size').textContent=v.width+' × '+v.height+' px';
  img.src='data:image/png;base64,'+v.image;
  resize();mark.hidden=true;rects.replaceChildren();$('aside').scrollTop=0;
  for(const [name,sel,x,y,w,h] of v.rects){
    const b=document.createElement('button'), fmt=n=>Math.round(n*10)/10;
    b.title=sel;b.setAttribute('aria-pressed',false);
    b.innerHTML='<span>'+name+'</span><code>'+fmt(x)+', '+fmt(y)+'</code><code>'+fmt(w)+' × '+fmt(h)+'</code>';
    b.onclick=()=>{
      const off=b.getAttribute('aria-pressed')==='true';
      for(const t of rects.children)t.setAttribute('aria-pressed',t===b&&!off);
      mark.hidden=off;
      Object.assign(mark.style,{left:100*x/v.width+'%',top:100*y/v.height+'%',width:100*w/v.width+'%',height:100*h/v.height+'%'});
    };
    rects.append(b);
  }
}
views.forEach((v,i)=>{
  const b=document.createElement('button');
  b.innerHTML='<span>'+String(i+1).padStart(2,'0')+'</span>'+v.title;
  b.onclick=()=>show(i);nav.append(b);
});
$('#theme').onclick=e=>e.currentTarget.setAttribute('aria-pressed',$('section').classList.toggle('dark'));
$('#zoom').onclick=e=>{
  scale=scale===1?1.5:1;e.currentTarget.setAttribute('aria-pressed',scale!==1);
  e.currentTarget.textContent=scale===1?'放大至 150%':'恢复至 100%';resize();
};
show(4);
</script></html>`;
fs.writeFileSync(resolve(__dirname,'../原版界面对照.html'),html);

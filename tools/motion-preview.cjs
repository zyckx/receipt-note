// Build the offline reference reel from capture.cjs --motion, ui_test --motion and sound_test.
const {execFileSync} = require('node:child_process');
const fs = require('node:fs');
const {resolve} = require('node:path');
const assert = require('node:assert/strict');
const motion = resolve(__dirname,'../build/motion');
const dest = resolve(__dirname,'../output/Qt实机');
const video = resolve(dest,'动效对照.mp4');
const fps = 60;
const clips = [
  // part, unique timeline frames, held first/last frames, chapter
  ['feed',   57,18,27,'出纸'],
  ['drag',   12, 0, 0,'短拖回弹'],
  ['spring', 22, 0,20],
  ['sweep',  20, 2, 0,'扫刀切纸'],
  ['drop',   32, 0, 0,'纸张下落'],
  ['note',    1, 0,59],
  ['shred',  34, 0,20,'碎纸']
];
const starts = {}, chapters = [];
let length = 0;
for (const [name,count,before,after,label] of clips) {
  if (label) chapters.push({label,frame:length});
  starts[name] = length + before;
  length += before + count + after;
}

const args = ['-hide_banner','-loglevel','error','-y','-filter_complex_threads','3'];
const filters = [];
let inputs = 0;
// Printer canvas width, horizontal centre, and paper landing point in logical pixels.
for (const [side,width,centre,left,top] of [['original',340,159,58,303],['qt',358,179,78,269]]) {
  const machineX = 420 - 2*centre, machineY = 98;
  const scale = w => `format=rgba,scale=${2*w}:-2:flags=lanczos,setsar=1`;
  args.push('-i',resolve(motion,side,'after.png'));
  filters.push(`[${inputs++}:v]${scale(width)},pad=840:1400:${machineX}:${machineY}:black@0[${side}After]`);
  const parts = [];
  for (const [name,count,before,after] of clips) {
    const loose = name === 'note' || name === 'shred';
    const file = resolve(motion, side, name === 'note' ? 'note.png' : name+'/%03d.png');
    const index = inputs++;
    args.push('-threads','1','-framerate',String(fps),'-i',file);
    // Both note windows have a 10px left margin and a 30px top margin.
    const x = machineX + (loose ? 2*(left-10) : 0);
    const y = machineY + (loose ? 2*(top-30) : 0);
    filters.push(`[${index}:v]trim=end_frame=${count},${scale(loose?266:width)},`+
      `pad=840:1400:${x}:${y}:black@0,tpad=start=${before}:stop=${after}:start_mode=clone:stop_mode=clone[p${index}]`);
    parts.push(`[p${index}]`);
  }
  filters.push(parts.join('')+`concat=n=${parts.length}:v=1:a=0,setpts=N/(${fps}*TB)[${side}]`);
}
const text = (caption,x,color,enable='1') =>
  `drawtext=fontfile='C\\:/Windows/Fonts/msyh.ttc':text='${caption}':fontsize=31:x=${x}-tw/2:y=49-th/2:fontcolor=${color}:enable='${enable}'`;
const labels = [text('原版  0.2.35',420,'#363532'),text('Qt 6  德系工业',1260,'#363532')];
chapters.forEach(({frame,label},i) => labels.push(text(label,840,'#a3451c',
  `between(n,${frame},${(chapters[i+1]?.frame ?? length)-1})`)));
filters.push(`color=c=#ecebe8:s=1680x1248:r=${fps},format=rgb24,drawbox=x=839:y=100:w=2:h=1108:c=#d5d4d0:t=fill,`+
  labels.join(',')+'[base]');
filters.push('[original][qt]hstack=shortest=1[pair]');
filters.push('[originalAfter][qtAfter]hstack[printers]');
filters.push(`[base][printers]overlay=enable='gte(n,${starts.note})':format=rgb[background]`);
filters.push(`[background][pair]overlay=shortest=1:format=rgb,trim=end_frame=${length},format=yuv420p[v]`);

const sounds = [
  ['print',starts.feed+0.060*fps],['cutter',starts.sweep-2],['tear',starts.drop],['tear',starts.shred+0.060*fps]
];
sounds.forEach(([name,frame],i) => {
  args.push('-i',resolve(__dirname,'../build/native/sounds',name+'.wav'));
  filters.push(`[${inputs++}:a]adelay=${Math.round(frame*48000/fps)}S[a${i}]`);
});
filters.push(`[a0][a1][a2][a3]amix=inputs=4:normalize=0,apad,atrim=duration=${length/fps}[a]`);
fs.mkdirSync(dest,{recursive:true});
execFileSync('ffmpeg',[...args,'-filter_complex',filters.join(';'),'-map','[v]','-map','[a]',
  '-c:v','libx264','-preset','fast','-threads','6','-crf','15','-g','15','-r',String(fps),
  '-c:a','aac','-b:a','160k','-movflags','+faststart',video],{stdio:'inherit'});
const streams = JSON.parse(execFileSync('ffprobe',['-v','error','-show_streams','-of','json',video])).streams;
assert.equal(+streams[0].nb_frames,length);
assert.equal(streams[0].r_frame_rate,'60/1');
assert(Math.abs(+streams[1].duration-length/fps)<1/fps);
console.log(length,'frames',length/fps,'seconds',starts);

const html = `<!doctype html>
<html lang="zh-CN">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Receipt Note 动效对照</title>
<style>
*{box-sizing:border-box}
body{margin:0;min-height:100svh;display:grid;place-items:center;background:#faf9f7;color:#34332f;font:14px/1.5 "Segoe UI","Microsoft YaHei UI",sans-serif}
main{width:min(96vw,max(650px,calc((100svh - 140px)*1.346)),1160px);padding:12px 0}
header,nav,footer{display:flex;align-items:center;gap:6px}
header{justify-content:space-between;flex-wrap:wrap;margin-bottom:10px}
nav{background:#eeedea;gap:3px;padding:4px;border-radius:12px}
button,select{color:inherit;font:inherit;background:transparent;border:0;border-radius:8px;padding:7px 14px;cursor:pointer;white-space:nowrap}
button:hover{background:#ffffffae}
button[aria-pressed=true]{background:white;font-weight:600;box-shadow:0 1px 4px #2c302725}
button:focus-visible,select:focus-visible,input:focus-visible,video:focus-visible{outline:2px solid #ac4513;outline-offset:2px}
select,#mute{background:#eeedea}
video{display:block;width:100%;aspect-ratio:35/26;border-radius:14px;cursor:pointer;background:#ecebe8}
footer{gap:14px;margin-top:12px}
#toggle{background:#363532;color:white}
input{flex:1;min-width:24px;accent-color:#b24e24;cursor:pointer;margin:0}
output{font:14px Consolas,monospace;white-space:nowrap}
@media(max-width:640px){nav{width:100%}nav button{flex:1;padding:7px 2px;font-size:13px}footer{gap:7px}button,select{padding:7px 9px}output{font-size:12px}}
</style>
<main>
<header>
<nav aria-label="选择动作">${chapters.map(c=>'<button data-frame="'+c.frame+'">'+c.label+'</button>').join('')}</nav>
<select aria-label="播放速度">${[.25,.5,1].map(r=>'<option value="'+r+'"'+(r===1?' selected':'')+'>'+r+' 倍速</option>').join('')}</select>
</header>
<video aria-label="左侧原版 0.2.35，右侧 Qt 6 德系工业，同步播放" playsinline loop preload="auto" src="data:video/mp4;base64,${fs.readFileSync(video).toString('base64')}"></video>
<footer>
<button id="toggle">播放</button>
<input type="range" aria-label="播放进度" min="0" max="${length-1}" value="0" step="1">
<output>0.00 / ${(length/fps).toFixed(2)}</output>
<button id="mute">静音</button>
</footer>
</main>
<script>
const find = s=>document.querySelector(s), v=find('video'), slider=find('input');
const buttons=[...document.querySelectorAll('nav button')];
function report(){
  const frame=Math.floor(v.currentTime*${fps}+.001);
  slider.value=frame;
  find('output').textContent=v.currentTime.toFixed(2)+' / ${(length/fps).toFixed(2)}';
  buttons.forEach((b,i)=>b.setAttribute('aria-pressed',frame>=+b.dataset.frame&&frame<+(buttons[i+1]?.dataset.frame??Infinity)));
}
function tick(){report();if(!v.paused) requestAnimationFrame(tick)}
find('#toggle').onclick=v.onclick=()=>v.paused?v.play():v.pause();
v.onplay=()=>{find('#toggle').textContent='暂停';tick()};
v.onpause=()=>{find('#toggle').textContent='播放';report()};
v.onseeked=report;
find('#mute').onclick=function(){v.muted=!v.muted;this.textContent=v.muted?'开启声音':'静音'};
find('select').onchange=e=>v.playbackRate=+e.target.value;
for(const b of buttons)b.onclick=()=>{v.currentTime=+b.dataset.frame/${fps};v.play()};
slider.oninput=()=>{const f=+slider.value;v.pause();v.currentTime=f/${fps};report()};
report();
</script>
</html>`;
fs.writeFileSync(resolve(dest,'动效对照.html'),html);

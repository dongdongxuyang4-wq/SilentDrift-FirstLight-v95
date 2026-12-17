// Silent Drift / No-Lamp Nursery, "Leave It for Tomorrow".
// Original note events, using the game's existing compose-score piano, harp, flute and string families.
// Pure synthesis, no imported recordings. Writes only to the existing isolated directory.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const out = path.dirname(__filename);
const rate = 32000, beat = 60 / 84, tau = 2 * Math.PI;
const parts = {Intro: [], Wait: [], Resolve: []};
const bars = {Intro:1, Wait:6, Resolve:2};
function add(section, when, duration, note, gain, pan, tone) {
  parts[section].push({when, duration, note, gain, pan, tone});
}
function chord(section, at, duration, notes, gain) {
  notes.forEach((note,i)=>add(section,at+i*.062,duration-i*.062,note,
    gain*(i===0?1:.68),[-.23,-.47,.42,.14][i],"string"));
}
function phrase(section, root, notes, places, tone, gain, pan) {
  notes.forEach((note,i)=>add(section,root+places[i],tone==="flute"?.64:.57,note,
    gain*(i===0?1:.83+i*.045),pan+(i%2===0?-.081:.096),tone));
}
// Never start with a fanfare. The first two notes tilt upward and let the pipe answer.
chord("Intro",.03,2.88,[43,55,62,69],.067);
phrase("Intro",0,[57,62,64],[.27,.91,1.80],"piano",.194,-.12);
add("Intro",2.21,.49,69,.073,.24,"flute");
// Six roomy three-beat bars. Alternate the question and the space that waits for its reply.
const hold=[
  [[43,55,62,69],[57,62,64],[.20,1.14,2.28]],
  [[40,55,59,66],[67,66],[.48,2.08]],
  [[48,55,64,71],[62,67,69],[.20,1.41,2.34]],
  [[45,57,64,67],[64,62],[.37,1.93]],
  [[48,55,62,67],[59,62,64],[.37,1.08,2.45]],
  [[43,57,62,67],[69,62],[.42,2.23]]
];
hold.forEach(([voicing,notes,times],i)=>{
  const at=i*3;
  chord("Wait",at-.13,3.23,voicing,i%3===0?.079:.071);
  add("Wait",at+.09,1.05,voicing[0]+12,.093,-.20,"harp");
  phrase("Wait",at,notes,times,i===1||i===3?"flute":"piano",i===1||i===3?.103:.160,.07);
  if(i===2||i===4)add("Wait",at+2.04,.48,voicing[2]+12,.054,.39,"harp");
});
// The shared D and A accept a confirmation from any bar.
// B arrives only here: the open fifth finally becomes a major chord.
chord("Resolve",0,2.77,[43,55,62,69],.095);
chord("Resolve",2.82,2.55,[43,55,62,71],.091);
phrase("Resolve",0,[62,64,69],[.00,.72,1.48],"piano",.177,-.10);
phrase("Resolve",3,[71,67,62],[.08,.98,1.84],"flute",.124,.21);
add("Resolve",2.91,1.18,67,.158,-.18,"piano");
add("Resolve",3.54,.74,74,.068,.37,"harp");
add("Resolve",4.31,1.12,55,.072,-.28,"harp");

const idHash = n=>{n=Math.imul(n^(n>>>16),0x45d9f3b);
  n=Math.imul(n^(n>>>16),0x45d9f3b);return ((n^(n>>>16))>>>0)/4294967296;};
const ramp = x=>{x=Math.max(0,Math.min(1,x));return x*x*(3-2*x);}
function render(section) {
  const cyclic = section==="Wait";
  const frames = Math.round(bars[section]*3*beat*rate);
  const dry = new Float32Array(frames*2), mixed=new Float32Array(frames*2);
  parts[section].forEach(({when,duration,note,gain,pan,tone},id)=>{
    const start=Math.round(when*beat*rate), seconds=duration*beat;
    const hz=440*2**((note-69)/12), step=tau*hz;
    const left=Math.sqrt((1-pan)*.5)*gain, right=Math.sqrt((1+pan)*.5)*gain;
    const tail=tone==="piano"?.72:tone==="harp"?.42:.55;
    const end=Math.round(tail*rate), size=Math.round((seconds+tail)*rate);
    for(let i=0;i<size;i++){
      const t=i/rate, p=step*t, at=start+i;
      if(!cyclic&&(at<0||at>=frames)) continue;
      const index=2*((at+frames)%frames);
      let sample, env;
      if(tone==="piano"){
        env=Math.min(1,t*93)*Math.exp(-t*(.85+hz/4200)-Math.max(0,t-seconds)*5.4);
        sample=.55*Math.sin(p)+.25*Math.sin(p*2.0005)*Math.exp(-1.8*t)
          +.095*Math.sin(p*3.007)*Math.exp(-2.9*t)+.043*Math.sin(p*4.021)*Math.exp(-6*t)
          +.047*Math.sin(p*1.00186+.11)+.023*Math.sin(p*6.035)*Math.exp(-14*t);
      } else if(tone==="harp") {
        env=Math.min(1,t*150)*Math.exp(-3.8*t-Math.max(0,t-seconds)*4);
        sample=.72*Math.sin(p)+.15*Math.sin(p*2.001)+.09*Math.sin(p*3.017)*Math.exp(-4*t);
      } else {
        const phase=p+.041*Math.sin(tau*(4.9+.39*idHash(id+3))*t)*(1-Math.exp(-5*t));
        env=Math.min(1,t/(tone==="string"?.36:.17))**2*
          (1+.048*Math.sin(tau*.72*t+pan))*Math.exp(-8.9*Math.max(0,t-seconds));
        sample=tone==="flute"?
           .79*Math.sin(phase)+.12*Math.sin(phase*2)+.045*Math.sin(phase*3)
             +.025*(idHash(i*7+id+1)*2-1)*Math.exp(-8*t):
           .49*Math.sin(phase)+.23*Math.sin(phase*2+.17)+.116*Math.sin(phase*3)
             +.052*Math.sin(phase*4+.3)+.021*Math.sin(phase*5)
             +.08*Math.sin(phase*1.0017+.2)+.064*Math.sin(phase*.9986-.07);
      }
      // An actual finite note end is tapered even inside the cyclic render.
      const v=sample*env*ramp((size-i)/Math.min(end,.080*rate));
      dry[index]+=left*v;dry[index+1]+=right*v;
    }
  });
  const wide=Math.round(rate*.036), near=Math.round(rate*.020), rear=Math.round(rate*.079);
  const at=(i,c)=>i>=0?dry[2*i+c]:cyclic?dry[2*(i+frames)+c]:0;
  for(let i=0;i<frames;i++){
    let shape=1;
    if(section==="Resolve")shape=ramp((frames-i-1)/(.59*rate));
    if(section==="Intro")shape=ramp(i/(.09*rate));
    mixed[2*i]=shape*(dry[2*i]+.106*at(i-near,1)+.083*at(i-wide,0)+.046*at(i-rear,1));
    mixed[2*i+1]=shape*(dry[2*i+1]+.101*at(i-wide,0)+.071*at(i-near,1)+.041*at(i-rear,0));
  }
  return mixed;
}
const sections=Object.keys(parts).map(name=>[name,render(name)]);
let peak=0;
for(const [,samples] of sections) for(const sample of samples) peak=Math.max(peak,Math.abs(sample));
const master=Math.min(2.2,.35/peak); // shared digital gain, never normalize phrases separately
function pcm(samples) {
  const raw=Buffer.alloc(samples.length*2);
  for(let i=0;i<samples.length;i++)
    raw.writeInt16LE(Math.round(Math.max(-1,Math.min(1,samples[i]*master))*32767),i*2);
  return raw;
}
function save(name, bytes) { fs.writeFileSync(path.join(out,name),bytes,{flag:"wx"}); }
let header="#pragma once\n// Generated by compose-garden138.cjs: original 32 kHz stereo LE16 PCM, no external samples.\n";
for(const [name, samples] of sections){
  header+="inline const char* const pcmGarden"+name+"138[]={\n";
  const b64=pcm(samples).toString("base64");
  for(let i=0;i<b64.length;i+=8192) header+='"'+b64.slice(i,i+8192)+'",\n';
  header+="nullptr};\n";
}
save("GardenScore138.h",header);
// Continuous listening preview: enter, one waiting circuit, confirm. Not a device playback test.
const [,intro]=sections[0], [,wait]=sections[1], [,resolve]=sections[2];
const xfade=Math.round(rate*.42)*2;
const mix=new Float32Array(intro.length+wait.length+resolve.length-2*xfade);
mix.set(intro);
function stitch(source,start){
  for(let i=0;i<source.length;i++){
    const u=ramp((i>>1)/(xfade/2));
    mix[start+i]=(i<xfade?mix[start+i]*(1-u):0)+source[i]*u;
  }
}
stitch(wait,intro.length-xfade);
stitch(resolve,intro.length+wait.length-2*xfade);
const raw=pcm(mix), wav=Buffer.alloc(44+raw.length);
wav.write("RIFF",0); wav.writeUInt32LE(wav.length-8,4); wav.write("WAVEfmt ",8);
wav.writeUInt32LE(16,16); wav.writeUInt16LE(1,20); wav.writeUInt16LE(2,22);
wav.writeUInt32LE(rate,24); wav.writeUInt32LE(4*rate,28); wav.writeUInt16LE(4,32);
wav.writeUInt16LE(16,34); wav.write("data",36); wav.writeUInt32LE(raw.length,40);
raw.copy(wav,44);save("Leave-It-for-Tomorrow-preview.wav",wav);
console.log(sections.map(([k,v])=>k+" "+(v.length/(rate*2)).toFixed(3)+"s").join("; ")+
  "; preview "+(mix.length/(rate*2)).toFixed(3)+"s; shared "+(20*Math.log10(peak*master)).toFixed(2)+" dBFS peak");
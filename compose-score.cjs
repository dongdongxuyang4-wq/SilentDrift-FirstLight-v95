const fs = require('node:fs');
const path = require('node:path');
const { performance } = require('node:perf_hooks');

const rate = 32000;
const bars = 16;
const tau = Math.PI * 2;
const scores = {
  Drift: {
    bpm: 78, gain: .76, mode: 'shore',
    chords: [[50,57,65,69,76],[46,53,62,65,72],[53,60,65,69,74],[48,55,64,67,74],
             [43,50,58,62,69],[46,53,62,65,72],[50,57,64,65,69],[45,52,61,67,70]],
    melody: [[69,72,74,76],[74,72,69],[69,67,65,69],[67,64,62],
             [62,65,67,69],[72,69,65,62],[64,65,69,72],[70,69,64]]
  },
  Hull: {
    bpm: 62, gain: .60, mode: 'ship',
    chords: [[38,50,57,64,65],[34,46,53,60,62],[31,43,50,57,58],[33,45,52,58,61],
             [38,50,57,65,72],[34,46,53,62,69],[40,52,55,62,65],[33,45,52,55,61]],
    melody: [[64,65,69],[65,62,60],[62,57,58],[61,58,57],[65,64,69],[72,69,65],[65,62,67],[64,61,57]]
  },
  Dawn: {
    bpm: 85, gain: .75, mode: 'dawn',
    chords: [[51,58,66,70,75],[47,54,63,66,73],[54,61,66,70,75],[49,56,65,68,75],
             [44,51,59,63,70],[47,54,63,66,70],[51,58,65,66,70],[46,53,62,68,71]],
    melody: [[70,73,75,77],[75,73,70],[78,77,75,73],[68,70,73],[70,73,75,78],[77,75,70],[73,75,78,82],[80,77,74]]
  },
  Glass: {
    bpm: 124, gain: .8, mode: 'duel',
    chords: [[39,51,58,66,70],[35,47,54,63,66],[42,54,61,66,69],[37,49,56,64,68],
             [32,44,51,59,63],[35,47,54,63,66],[41,53,60,63,68],[34,46,53,62,68]],
    melody: [[75,77,78,82],[81,78,75],[78,81,85,84],[80,76,73],[75,78,82,85],[87,85,82],[84,80,77],[74,77,80]]
  },
  Key: {
    bpm: 118, gain: .78, mode: 'key',
    chords: [[38,50,57,64,65],[41,53,60,64,69],[43,55,62,65,70],[45,52,58,61,67],
             [38,50,57,65,70],[46,53,60,65,74],[43,55,62,65,69],[45,52,61,64,70]],
    melody: [[74,76,77,81],[79,76,74],[77,79,82,81],[79,77,73],
             [74,77,81,84],[82,81,77],[79,81,84,86],[85,82,79,76]]
  },
  Tomorrow: {
    bpm: 72, gain: .74, mode: 'tomorrow',
    chords: [[50,57,65,69,74],[46,53,62,65,72],[43,55,62,69,70],[48,55,64,67,74],
             [41,53,60,64,69],[46,53,62,65,69],[43,55,62,67,72],[45,52,62,64,69]],
    melody: [[69,72,74,77],[76,74,69],[67,69,70,74],[76,74,72],
             [69,72,77,81],[79,77,74],[72,74,79,82],[81,76,69]]
  },
  FirstHorn: {
    bpm: 75, gain: .75, mode: 'farewell',
    chords: [[50,57,64,65,69],[46,53,62,65,69],[43,50,57,62,65],[48,55,62,64,69],
             [41,53,60,64,69],[46,53,60,65,72],[50,57,62,65,74],[48,55,62,64,67]],
    melody: [[74,69,72],[77,74,69],[67,69,74],[72,67,69],
             [69,72,76],[77,72,69],[74,77,81],[76,72,67]]
  },
  Tide: {
    bpm: 91, gain: .77, mode: 'tide',
    chords: [[50,57,62,66,69],[47,54,62,66,73],[43,55,59,66,69],[45,52,61,64,69],
             [50,57,62,66,73],[54,57,61,66,69],[43,55,59,62,69],[45,52,62,64,69]],
    melody: [[74,76,78,81],[81,78,76],[74,71,74,78],[76,73,69],
             [74,78,81,85],[85,81,78,76],[78,74,71,69],[73,74,76,81]]
  },
  Dispatch: {
    bpm: 76, gain: .73, mode: 'dispatch',
    chords: [[51,58,66,70,73],[47,54,63,66,70],[56,63,67,70,75],[49,56,65,68,72],
             [51,58,65,66,70],[54,61,65,70,75],[47,54,63,66,70],[46,53,61,65,68]],
    melody: [[70,73,75],[78,77,73],[75,72,70],[68,70,72],
             [70,73,77,78],[82,78,75],[75,73,70],[68,65,70]]
  },
  Witness: {
    bpm: 82, gain: .78, mode: 'witness',
    chords: [[47,54,62,66,71],[43,55,59,66,69],[45,52,61,66,71],[42,54,57,64,69],
             [47,54,62,64,69],[43,50,59,66,71],[40,52,59,62,66],[42,54,61,64,71]],
    melody: [[71,73,78],[74,73,69],[69,73,71],[69,66,64],
             [71,74,78],[79,78,74],[76,74,71],[73,69,66]]
  },
  Crossing: {
    bpm: 84, gain: .76, mode: 'crossing',
    chords: [[38,50,57,64,65],[38,50,57,64,65],[34,46,57,63,66],[50,57,65,69,74],
             [46,53,62,65,72],[43,50,58,62,69],[48,55,60,64,69],[45,52,61,64,69]],
    melody: [[64,65,69],[64,65,69],[65,63,66],[69,72,74],[74,72,69],[67,65,62],[65,69,72],[70,69,64]]
  },
  Beacon: {
    bpm: 78, gain: .78, mode: 'beacon',
    chords: [[45,57,60,64,71],[41,53,60,65,69],[48,55,60,64,69],[43,55,62,67,71],
             [45,52,60,64,72],[41,53,60,67,72],[48,55,62,64,69],[43,50,59,62,67]],
    melody: [[64,67,69],[69,72,76],[74,72,67],[67,69,71],[72,76,79],[77,76,72],[74,72,69],[67,71,67]]
  },
  Prism: {
    bpm: 113, gain: .78, mode: 'prism',
    chords: [[38,50,57,65,69],[34,46,53,62,69],[41,53,60,65,72],[33,45,52,61,67],
             [38,50,57,65,74],[31,43,55,62,70],[34,46,53,60,69],[33,45,52,61,69]],
    melody: [[69,72,74,77],[76,72,69,67],[69,72,77,81],[79,76,73,69],
             [74,77,81,84],[82,79,74,70],[77,74,69,65],[76,73,69,64]]
  }
};

function hash(n) {
  n = Math.imul(n ^ (n >>> 16), 0x45d9f3b);
  n = Math.imul(n ^ (n >>> 16), 0x45d9f3b);
  return ((n ^ (n >>> 16)) >>> 0) / 4294967296;
}

function synth(score) {
  const beat = 60 / score.bpm;
  const length = Math.round(bars * 4 * beat * rate);
  const l = new Float32Array(length);
  const r = new Float32Array(length);
  let id = 0;
  function voice(when, duration, midi, volume, pan, tone) {
    const start = Math.round(when * beat * rate);
    const seconds = duration * beat;
    const freq = 440 * 2 ** ((midi - 69) / 12);
    const position = ++id;
    const left = Math.sqrt((1 - pan) * .5) * volume;
    const right = Math.sqrt((1 + pan) * .5) * volume;
    const isPluck = tone === 'piano' || tone === 'harp' || tone === 'bell';
    const tail = tone === 'piano' ? .7 : tone === 'bell' ? 1.25 : isPluck ? .38 : .48;
    const until = Math.ceil((seconds + tail) * rate);
    for (let i = 0; i < until; i++) {
      const t = i / rate;
      const p = tau * freq * t;
      if (p === Infinity) continue;
      let sound;
      let env;
      if (tone === 'piano') {
        const strike = Math.min(1, t * 93);
        env = strike * Math.exp(-t * (.85 + freq / 4200)) * (t > seconds ? Math.exp(-(t - seconds) * 5.4) : 1);
        sound = .55 * Math.sin(p) + .25 * Math.sin(p * 2.0005) * Math.exp(-t * 1.8) +
          .095 * Math.sin(p * 3.007) * Math.exp(-t * 2.9) + .043 * Math.sin(p * 4.021) * Math.exp(-t * 6);
        sound += .047 * Math.sin(p * 1.00186 + .11) + .023 * Math.sin(p * 6.035) * Math.exp(-t * 14);
      } else if (tone === 'harp' || tone === 'bell') {
        const decay = tone === 'harp' ? 3.8 : 1.75;
        env = Math.min(1, t * 150) * Math.exp(-t * decay) * (t > seconds ? Math.exp(-(t - seconds) * 4) : 1);
        sound = .72 * Math.sin(p) + .15 * Math.sin(p * 2.001) +
          .09 * Math.sin(p * (tone === 'harp' ? 3.017 : 2.743)) * Math.exp(-t * 4);
      } else if (tone === 'drum') {
        env = Math.min(1, t * 140) * Math.exp(-t * 6.7);
        const pitch = tau * (56 * t + 14 * (1 - Math.exp(-t * 19)) / 19);
        sound = .68 * Math.sin(pitch) + .19 * Math.sin(pitch * 1.58) * Math.exp(-t * 6) +
          .13 * (hash(i + position * 701) * 2 - 1) * Math.exp(-t * 24);
      } else {
        const attack = tone === 'string' ? .36 : tone === 'short' ? .027 : .17;
        const lift = Math.min(1, t / attack);
        const vibrato = .041 * Math.sin(tau * (4.9 + .39 * hash(position + 3)) * t);
        const phase = p + vibrato * (1 - Math.exp(-t * 5));
        env = lift * lift * (1 + .048 * Math.sin(tau * .72 * t + pan)) *
          (t > seconds ? Math.exp(-(t - seconds) * (tone === 'short' ? 21 : 8.9)) : 1);
        if (tone === 'flute') {
          sound = .79 * Math.sin(phase) + .12 * Math.sin(phase * 2) +
            .045 * Math.sin(phase * 3) + .025 * (hash(i * 7 + position) * 2 - 1) * Math.exp(-t * 8);
        } else {
          const dark = tone === 'short' ? .1 : .052;
          sound = .49 * Math.sin(phase) + .23 * Math.sin(phase * 2 + .17) +
            .116 * Math.sin(phase * 3) + dark * Math.sin(phase * 4 + .3) + .021 * Math.sin(phase * 5);
          sound += .08 * Math.sin(phase * 1.0017 + .2) + .064 * Math.sin(phase * .9986 - .07);
        }
      }
      const at = (start + i) % length;
      const value = sound * env;
      l[at] += value * left;
      r[at] += value * right;
    }
  }

  for (let bar = 0; bar < bars; bar++) {
    const chord = score.chords[bar % 8];
    const motif = score.melody[bar % 8];
    const t = bar * 4;
    if (score.mode === 'farewell') {
      const hornBar = bar === 2;
      const start = hornBar ? 1.04 : .12;
      voice(t + start, 2.82 - start, chord[0], .144, -.25, 'piano');
      voice(t + start + .08, 3.53 - start, chord[2], .081, -.43, 'string');
      voice(t + start + .23, 3.36 - start, chord[3], .076, .38, 'string');
      voice(t + 2.42, 1.07, chord[1], .091, .18, 'harp');
      const positions = hornBar ? [1.29, 2.06, 3.06] : [.38, 1.47, 2.82];
      for (let index = 0; index < motif.length; index++) {
        const leadVoice = bar >= 5 && bar < 14 ? 'flute' : 'piano';
        voice(t + positions[index], index === 2 ? .85 : .62, motif[index], .142, -.08, leadVoice);
      }
      if (bar >= 6 && bar % 3 !== 2) {
        // V93. Carry the last D4 under the opening D3, then release the bow
        // one quarter beat into the new bar, ahead of the D5 answer.
        const tie = score === scores.FirstHorn && bar === bars - 1;
        voice(t + .71, tie ? 3.54 : 1.94, chord[4] - 5, .054, .50, 'string');
      }
      if (bar === 3 || bar === 11) voice(t + 3.21, .49, chord[4] + 12, .053, .43, 'bell');
      continue;
    }
    if (score.mode === 'prism') {
      voice(t+.06,3.41,chord[0],.102,-.14,'string');
      voice(t+.11,3.28,chord[2],.078,-.45,'string');
      voice(t+.34,2.93,chord[3],.068,.41,'string');
      if(bar===0){
        voice(t+.57,1.02,chord[4]+12,.090,.36,'bell');
        voice(t+2.68,.39,chord[2]+12,.117,-.28,'piano');
      }else {
        const steps=[0,1,2.07,3.13];
        for(let j=0;j<steps.length;j++){
          voice(t+steps[j],j%2?.52:.35,chord[j%2?2:1],j%2?.095:.143,j%2?.34:-.26,'piano');
          if (j%2===0) voice(t+steps[j],.32,j===0?35:41,j===0?.182:.086,-.05,'drum');
          voice(t+steps[j]+.14,.62,motif[j],.128,j%2?.22:-.12,bar<7?'short':'flute');
        }
        if(bar%4===3)voice(t+3.52,.43,chord[4]+12,.063,.44,'bell');
      }
      continue;
    }
    if (score.mode === 'beacon') {
      const arrival = bar === 0 ? .38 : .08;
      voice(t + arrival, 3.26, chord[0], .133, -.31, 'piano');
      voice(t + arrival + .08, 3.08, chord[2], .070, -.43, 'string');
      voice(t + arrival + .18, 2.88, chord[3], .067, .44, 'string');
      voice(t + 2.26, 1.30, chord[1], .068, .12, 'harp');
      if (bar === 1) {
        voice(t + 1.62, .55, 81, .111, .08, 'bell');
        voice(t + 2.05, 1.74, 73, .070, .32, 'string');
      }
      const starts = bar === 0 ? [1.42,2.08,2.79] : [.48,1.58,2.75];
      for (let i = 0; i < motif.length; i++) {
        voice(t + starts[i], i === 2 ? 1.03 : .67, motif[i], .142, -.07,
          bar < 2 || bar > 11 ? 'piano' : 'flute');
      }
      if (bar >= 3 && bar % 2 === 1) voice(t + .68, .69, motif[0] + 12, .044, .39, 'bell');
      continue;
    }
    if (score.mode === 'crossing') {
      const beforeShore = bar < 3;
      const air = bar === 3 ? 1.32 : .15;
      voice(t + air, beforeShore ? 2.62 : 3.24 - air, chord[0], .123, -.30, 'piano');
      voice(t + air + .05, beforeShore ? 2.30 : 3.58 - air, chord[2], .069, -.43, 'string');
      voice(t + air + .16, beforeShore ? 2.38 : 3.36 - air, chord[3], .065, .40, 'string');
      if (!beforeShore) {
        voice(t + air + .33, 2.20, chord[1], .060, .27, 'harp');
        voice(t + 2.90, .65, chord[4], .068, .39, 'piano');
      }
      for (let i = 0; i < motif.length; i++) {
        const offset = beforeShore ? [.42,1.14,2.14][i] : [air+.22,air+.87,3.08][i];
        voice(t + offset, beforeShore ? .54 : .94, motif[i],
          beforeShore ? .161 : .152, -.10, beforeShore || bar >= 12 ? 'piano' : 'flute');
      }
      if (bar === 2) voice(t + 2.82, .16, 78, .071, .27, 'bell');
      if (bar >= 4 && bar % 2 === 0) voice(t + 3.59, .31, chord[4]+12, .035, -.29, 'bell');
      continue;
    }
    if (score.mode === 'witness') {
      voice(t, 3.82, chord[0], .084, -.28, 'string');
      voice(t + .14, 3.52, chord[2], .057, .37, 'string');
      voice(t + .08, 2.40, chord[1], .142, -.20, 'piano');
      voice(t + 1.63, 1.31, chord[3], .076, .28, 'harp');
      voice(t + 2.98, .80, chord[4], .068, .38, 'piano');
      const times = bar % 2 ? [.34,1.18,2.88] : [.44,1.46,2.29];
      for (let i = 0; i < motif.length; i++) {
        voice(t + times[i], i === 2 ? 1.12 : .76, motif[i], .134, -.07, bar < 8 ? 'piano' : 'flute');
      }
      if (bar >= 8) voice(t + .21, 1.65, motif[1] - 12, .058, -.43, 'string');
      if (bar % 4 === 0 || bar % 4 === 3) voice(t + 3.31, .53, chord[4] + 12, .029, .52, 'bell');
      continue;
    }
    const key = score.mode === 'key';
    const tomorrow = score.mode === 'tomorrow';
    const tide = score.mode === 'tide';
    const dispatch = score.mode === 'dispatch';
    const duel = score.mode === 'duel' || key;
    const ship = score.mode === 'ship';
    for (let i = 0; i < 4; i++) {
      voice(t + .025 * i, 3.72, chord[i], dispatch ? (i<2?.061:.043) : ship ? .071 : duel ? .060 : .073,
        [-.27, .45, -.45, .24][i], 'string');
    }
    if (duel) {
      for (let i = 0; i < 8; i++) {
        const index = [0,2,1,2,0,2,3,2][i];
        voice(t+i*.5, .315, chord[index], i % 2 ? .089 : .129, i % 2 ? .18 : -.20, 'short');
        if (i === 0 || i === 3 || i === 6) voice(t + i * .5, .31, key ? 33 : 37, i === 0 ? .18 : .093, -.03, 'drum');
        if (key && (i === 2 || i === 5 || i === 7))
          voice(t+i*.5+.24,.24,chord[index]+12,.056,.42,'short');
      }
    } else {
      voice(t + .06, 2.83, chord[0], ship ? .125 : .143, -.24, 'piano');
      voice(t + 2.43, 1.4, chord[1], .079, -.16, 'piano');
      const pattern = [2,3,4,2,4,3,2,3];
      for (let i = 0; i < 8; i++) {
        if (ship && (i === 2 || i === 6)) continue;
        if (tomorrow && bar < 4 && i % 2) continue;
        if (dispatch && i!==1 && i!==4 && (bar<8||i!==6)) continue;
        voice(t + i * .5 + .018 * hash(bar * 13 + i), .64, chord[pattern[i]],
          i % 4 === 0 ? .10 : .067, .29, bar >= 8 ? 'harp' : 'piano');
      }
    }
    const timing = dispatch && motif.length===3 ? [.58,1.82,3.11] :
      motif.length === 3 ? [0.33,1.50,2.79] : [.24,1.08,1.94,3.02];
    for (let i = 0; i < motif.length; i++) {
      const tone = dispatch ? 'piano' : duel ? (bar < 8 ? 'short' : 'flute') : ship ? 'bell' :
        tide ? (bar < 8 ? 'harp' : 'flute') : bar % 8 < 4 ? 'piano' : 'flute';
      voice(t + timing[i], duel ? .67 : i === motif.length - 1 ? .92 : .73, motif[i],
        ship ? .094 : .132, -.06, tone);
      if (bar % 4 === 3 && i === 0) voice(t+timing[i]+.024,.60,motif[i]+12,.035,.51,'bell');
    }
    if(key && bar%4===2)voice(t+2.38,1.50,motif[0]-12,.09,-.43,'string');
    if(tomorrow && bar>=8){
      voice(t+.20,1.9,chord[4]-12,.062,.34,'flute');
      voice(t+2.37,1.25,chord[3],.052,-.32,'flute');
    }
    if(tide){
      voice(t+1.54,.40,chord[2]+12,.031,.40,'bell');
      if(bar>=8)voice(t+2.18,1.3,chord[3],.047,-.33,'string');
      if(bar%4===3)voice(t+3.23,.69,motif[motif.length-1]-5,.04,.35,'harp');
    }
    if(dispatch&&bar>=8){
      voice(t+.17,1.48,chord[3]-12,.062,-.37,'flute');
      if(bar%2===0)voice(t+2.62,.36,motif[1]+12,.031,.49,'bell');
    }
    if ((bar + 1) % 4 === 0) voice(t+3.34,.74,chord[4]+12,duel?.09:.057,.38,'bell');
  }
  const delays = [[.067,.092],[.109,.127],[.167,.187],[.244,.211],[.333,.367],[.516,.481],[.664,.621]];
  const taps = delays.map(([a,b],i)=>[Math.round(a*rate),Math.round(b*rate),.105*Math.pow(.81,i)]);
  const mixed = new Float32Array(length * 2);
  const metrics = {peak:0, sum:0};
  for (let i=0;i<length;i++) {
    let lv=l[i],rv=r[i];
    for(const [a,b,v] of taps) {
      lv += r[(i-a+length)%length]*v;
      rv += l[(i-b+length)%length]*v;
    }
    let level = score.gain;
    if (score.mode === 'crossing') {
      // Briefly take the piano room away as the observation glass gives way.
      const seconds = i / rate;
      const glassCut = Math.min(1, Math.abs(seconds - 8.42) / .28);
      level *= Math.min(1, i / 1960, (length - 1 - i) / 2400) * (.11 + glassCut * .89);
    }
    if (score === scores.FirstHorn) {
      // A short bow change at the bar line. Both ends start at silence even
      // on a single play. The string and its room tail use the existing wrap.
      const lift = beat * rate / 32;
      const edge = Math.min(i, length - 1 - i);
      if (edge < lift) level *= Math.sin(Math.PI * .5 * edge / lift);
    } else if (score.mode === 'beacon' || score.mode === 'prism' || score.mode === 'farewell') {
      level *= Math.min(1, i / 2350, (length - 1 - i) / 3900);
    }
    mixed[i*2]=Math.tanh(lv*1.30)*level;
    mixed[i*2+1]=Math.tanh(rv*1.30)*level;
    metrics.peak=Math.max(metrics.peak,Math.abs(mixed[i*2]),Math.abs(mixed[i*2+1]));
    metrics.sum+=mixed[i*2]**2+mixed[i*2+1]**2;
  }
  const adjust=Math.min(1.7,.89/Math.max(.0001,metrics.peak));
  // V92. Answer the opening of bar three with the last two notes of
  // its G-A-D figure, an octave above the piano about to enter.
  // Work after the original normalization decision. No new voice IDs,
  // room taps or changes in the level of the other fifteen bars.
  if (score === scores.FirstHorn) {
    const anchor = 2 * 4;
    const answer = [
      // start, end, motif index, rise in seconds, gain, pan
      [.56, .90, 1, .064, .020, -.16],
      [.82, 1.25, 2, .085, .024, .21]
    ];
    const frame = offset => Math.round((anchor + offset) * beat * rate);
    for (const [on, off, degree, attack, amount, pan] of answer) {
      const first = frame(on);
      const size = frame(off) - first;
      const rise = Math.round(attack * rate);
      const hz = 440 * 2 ** ((score.melody[2][degree] + 12 - 69) / 12);
      const left = Math.sqrt((1 - pan) * .5) * amount * score.gain;
      const right = Math.sqrt((1 + pan) * .5) * amount * score.gain;
      for (let j = 0; j < size; ++j) {
        const time = j / rate;
        const phase = tau * hz * time;
        const u = j < rise ? j / rise : (size - 1 - j) / (size - 1 - rise);
        const window = .5 - .5 * Math.cos(Math.PI * u);
        // A rubbed glass rim with a faint second mode that dies first.
        const ring = .86 * Math.sin(phase) +
          .105 * Math.sin(phase * 2.006 + .23) * Math.exp(-13 * time) +
          .035 * Math.sin(phase * 3.014 - .19) * Math.exp(-27 * time);
        // Only the first glass response: a 128 ms raised-cosine bloom.
        // Leave the score's pitch, stereo pan, horn, loop and second note alone.
        let sample = window * ring;
        if (degree === 1 && j < 2 * rise) {
          const bloom = .5 - .5 * Math.cos(Math.PI * j / rise);
          const rim = .22 * .86 * Math.sin(phase) +
            .12 * Math.sin(phase * 2.006 + .23);
          sample += window * bloom * rim;
        }
        const at = 2 * (first + j);
        mixed[at] += sample * left;
        mixed[at + 1] += sample * right;
      }
    }
    // Report the new peak and RMS while retaining the original gain.
    metrics.peak = 0;
    metrics.sum = 0;
    for (const sample of mixed) {
      metrics.peak = Math.max(metrics.peak, Math.abs(sample));
      metrics.sum += sample * sample;
    }
  }
  return {samples:mixed, adjust, duration:length/rate, peak:metrics.peak*adjust, rms:Math.sqrt(metrics.sum/(length*2))*adjust};
}

const steps=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,
  130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,
  1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,
  11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767];
function quietStereoCut(samples) {
  const frames = Math.floor(samples.length / 2);
  const limit = Math.min(frames, Math.ceil(rate * .10));
  let cut = 0;
  let quietest = Infinity;
  for (let frame = 0; frame < limit; frame++) {
    const i = frame * 2;
    const previous = i === 0 ? (frames - 1) * 2 : i - 2;
    const left = samples[i], right = samples[i + 1];
    const lastLeft = samples[previous], lastRight = samples[previous + 1];
    // Bound both the step from the zeroed predictors and the loop seam.
    const level = Math.max(Math.abs(left), Math.abs(right),
      Math.abs(lastLeft), Math.abs(lastRight),
      Math.abs(left - lastLeft), Math.abs(right - lastRight));
    if (level < quietest) {
      quietest = level;
      cut = i;
      if (level === 0) break;
    }
  }
  return cut;
}

function encode(samples, gain, cut=0) {
  const data=Buffer.alloc(samples.length/2);
  const pred=[0,0], ix=[0,0], offsets=[-1,-1,-1,-1,2,4,6,8];
  for(let j=0;j<samples.length;j++) {
    const c=j%2, step=steps[ix[c]], sourceIndex=(j+cut)%samples.length;
    const pcm=Math.round(samples[sourceIndex]*gain*32767);
    if (!Number.isFinite(pcm) || pcm < -32768 || pcm > 32767) {
      throw new RangeError(`Invalid 16-bit PCM at sample ${sourceIndex}: ${pcm} (gain ${gain})`);
    }
    let delta=pcm-pred[c], q=0, estimate=step>>3;
    if(delta<0){q|=8;delta=-delta;}
    if(delta>=step){q|=4;delta-=step;estimate+=step;}
    if(delta>=step>>1){q|=2;delta-=step>>1;estimate+=step>>1;}
    if(delta>=step>>2){q|=1;estimate+=step>>2;}
    pred[c]=Math.max(-32768,Math.min(32767,pred[c]+(q&8?-estimate:estimate)));
    ix[c]=Math.max(0,Math.min(88,ix[c]+offsets[q&7]));
    data[j>>1]|=q<<(c*4);
  }
  return data;
}

function writeWave(file, result) {
  const dataSize = result.samples.length * 2;
  const wave = Buffer.alloc(44 + dataSize);
  wave.write('RIFF', 0);
  wave.writeUInt32LE(36 + dataSize, 4);
  wave.write('WAVEfmt ', 8);
  wave.writeUInt32LE(16, 16);
  wave.writeUInt16LE(1, 20);
  wave.writeUInt16LE(2, 22);
  wave.writeUInt32LE(rate, 24);
  wave.writeUInt32LE(rate * 4, 28);
  wave.writeUInt16LE(4, 32);
  wave.writeUInt16LE(16, 34);
  wave.write('data', 36);
  wave.writeUInt32LE(dataSize, 40);
  for (let i = 0; i < result.samples.length; i++) {
    wave.writeInt16LE(Math.round(result.samples[i] * result.adjust * 32767), 44 + i * 2);
  }
  fs.writeFileSync(file, wave);
}

function writeScorePack(file, entries, waveFile) {
  const stream = fs.createWriteStream(path.join(__dirname, file), { encoding: 'utf8' });
  stream.write('#pragma once\n// Generated by compose-score.cjs. Stereo IMA pairs at 32 kHz.\n');
  for (const [name, track] of entries) {
    const start = performance.now();
    const result = synth(track);
    const cut = track.mode === 'tide' || track.mode === 'dispatch' || track.mode === 'witness' ?
      quietStereoCut(result.samples) : 0;
    const frames = result.samples.length / 2;
    if (!Number.isInteger(frames) || frames <= 0 || frames !== Math.round(result.duration * rate) ||
        !Number.isInteger(cut) || cut < 0 || cut >= result.samples.length || cut % 2 !== 0) {
      throw new Error(name + ': invalid stereo frame count or loop offset');
    }
    const encoded = encode(result.samples, result.adjust, cut);
    if (encoded.length !== frames) {
      throw new Error(name + ': expected one IMA byte per stereo frame');
    }
    const base = encoded.toString('base64');
    stream.write('inline const char* const score' + name + '[]={\n');
    for (let i = 0; i < base.length; i += 8192) stream.write('"' + base.slice(i, i + 8192) + '",\n');
    stream.write('nullptr};\n');
    if (waveFile) writeWave(waveFile, result);
    process.stdout.write(name + ' ' + result.duration.toFixed(2) + ' s, peak ' + result.peak.toFixed(3) +
      ', RMS ' + result.rms.toFixed(3) + ' (' + Math.round(performance.now() - start) + ' ms)\n');
  }
  stream.end();
}

const farewell = [['FirstHorn', scores.FirstHorn]];
if (process.argv[2] === '--first-horn') {
  writeScorePack('FarewellScore.h', farewell, process.argv[3]);
} else {
  writeScorePack('ScoreData.h', Object.entries(scores).filter(([name]) => name !== 'FirstHorn'));
  writeScorePack('FarewellScore.h', farewell);
}

// Собственный синтез без сэмплов. Моно PCM, 22050 Гц.
import fs from 'node:fs';
const dir=new URL('../../../assets/realdash/',import.meta.url);
fs.mkdirSync(dir,{recursive:true});
const sampleRate=22050, tau=2*Math.PI;
function wave(name,seconds,synth) {
    const count=Math.round(seconds*sampleRate);
    const bytes=Buffer.alloc(44+2*count);
    bytes.write('RIFF');bytes.writeUInt32LE(bytes.length-8,4);bytes.write('WAVEfmt ',8);
    bytes.writeUInt32LE(16,16);bytes.writeUInt16LE(1,20);bytes.writeUInt16LE(1,22);
    bytes.writeUInt32LE(sampleRate,24);bytes.writeUInt32LE(sampleRate*2,28);
    bytes.writeUInt16LE(2,32);bytes.writeUInt16LE(16,34);bytes.write('data',36);
    bytes.writeUInt32LE(count*2,40);
    for(let i=0;i<count;i++) {
        const t=i/sampleRate;
        const edge=Math.min(1,t*250,(seconds-t)*150);
        bytes.writeInt16LE(Math.round(30000*edge*Math.tanh(synth(t))),44+2*i);
    }
    fs.writeFileSync(new URL(name+'.wav',dir),bytes);
}
wave('jump',0.14,t=>Math.sin(tau*(290*t+1200*t*t))*Math.exp(-16*t));
wave('shift',0.18,t=>Math.sin(tau*(740*t-1240*t*t)+2*Math.sin(tau*30*t))*Math.exp(-12*t));
wave('coin',0.32,t=>Math.sin(tau*(t<0.09?740*t:66.6+1110*(t-0.09)))*Math.exp(-7*t));
wave('crash',0.22,t=>(Math.sin(tau*(112*t-160*t*t))+0.35*Math.sin(tau*611*t)*Math.sin(tau*713*t))*Math.exp(-13*t));
wave('clear',0.85,t=>Math.sin(tau*t*[392,494,587,784][Math.min(3,Math.floor(t*7))])*Math.exp(-3*t));
const beat=0.45, bass=[110,87.307,130.813,97.999], motif=[0,7,12,3,10,7,15,12];
wave('pulse',32*beat,t=>{
    const step=Math.floor(t/beat), part=t%beat, eighth=t%(beat/2);
    const root=bass[Math.floor(step/8)%4];
    const hz=2*root*2**(motif[Math.floor(t/(beat/2))%8]/12);
    const kick=0.36*Math.sin(tau*(45*part+1.9*(1-Math.exp(-28*part))))*Math.exp(-18*part);
    const low=0.26*Math.sin(tau*root*part)*Math.exp(-4*part);
    const lead=0.22*Math.sin(tau*hz*eighth+0.6*Math.sin(tau*hz*2*eighth))*Math.exp(-14*eighth);
    const hat=0.05*Math.sin(tau*6980*eighth)*Math.sin(tau*4210*eighth)*Math.exp(-65*eighth);
    return kick+low+lead+hat;
});

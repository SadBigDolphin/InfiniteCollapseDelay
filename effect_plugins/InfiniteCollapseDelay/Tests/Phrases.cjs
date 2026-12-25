const fs = require("node:fs");
const sr=48000, N=sr*8, pi=Math.PI, tau=2*pi;
const buf=()=>new Float64Array(N), pair=()=>[buf(),buf()];
const pole=f=>1-Math.exp(-tau*f/sr);
let seed=8679;
function rnd(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/2147483648-1}
function pick(b,t,m,amp,dur,detune=0){
 const f=440*2**((m-69+detune/100)/12),start=Math.round(t*sr);
 const len=Math.min(N-start,Math.round(dur*sr)), a=new Float64Array(len);
 for(let h=1;h*f<7600 && h<=38;h++){
   const w=tau*f*h*(1+h*h*.0000035)/sr, damp=Math.exp(-(.97+.29*h)/sr);
   let phase=.11*rnd(), v=amp*Math.sin(.54*h)*Math.cos(.16*h)/h**1.13;
   for(let i=0;i<len;i++){phase+=w*(1+.004*Math.exp(-i/1300));a[i]+=v*Math.sin(phase);v*=damp}
 }
 for(let i=0;i<len;i++)b[start+i]+=(a[i]+amp*.087*rnd()*Math.exp(-i/380))*Math.min(1,i/66,(len-i)/1020);
}
function phrase(metal){
 const dry=pair();
 for(let c=0;c<2;c++){
   let b=dry[c];
   if(!metal){
     const chords=[[50,57,61,64,69],[45,52,59,61,64],[47,54,57,62,66],[43,50,57,59,62]];
     for(let j=0;j<4;j++){
       const time=1.5*j;
       chords[j].forEach((m,k)=>pick(b,time+k*.014+c*.009,m,(.84+.08*rnd())*(k>2?.86:1),1.46-k*.014,c?3:-3));
       if(j!==3)pick(b,time+.75+c*.011,[76,73,74][j],.95,.73,c?2:-2);
     }
   }else{
     for(let j=0;j<4;j++){
       let base=[40,36,43,38][j],time=j*4/3;
       for(let k=0;k<4;k++)for(let d of [0,7,12])pick(b,time+k/3+.008+c*.013+.003*rnd(),base+d,.44,.334,c?-4:3);
       for(let k=0;k<(j===3?12:16);k++){
         let note=[[71,74,76,78],[79,78,76,74],[71,74,78,79],[78,76,74,74]][j][k>>2];
         pick(b,time+k/12+.006+c*.008+.002*rnd(),note+(c?0:-12),1.14+.11*rnd(),.094,c?5:-2);
       }
     }
   }
   let low=0,high=0,lp=0,lp2=0,body=0;
   for(let i=0;i<N;i++){
     low+=pole(metal?126:75)*(b[i]-low);
     let v=b[i]-low;
     high+=pole(730)*(v-high);
     v=Math.tanh((metal?3.85:.97)*(1.42*v-.68*high));
     lp+=pole(metal?3300:4800)*(v-lp);
     lp2+=pole(metal?3500:4800)*(lp-lp2);
     body+=pole(95)*(lp2-body);
     b[i]=(lp2-body)*.38;
   }
 }
 return dry;
}
fs.mkdirSync(process.argv[2],{recursive:true});
for(const metal of [false,true]){
    const channels=phrase(metal);
    const f=Buffer.alloc(N*8);
    for(let i=0;i<N;i++)for(let c=0;c<2;c++)f.writeFloatLE(channels[c][i],(i*2+c)*4);
    fs.writeFileSync(process.argv[2]+(metal?'/Heavy.raw':'/Clean.raw'),f);
}

// Оригинальные векторные мотивы RealDash. Для выпуска PNG достаточно Node.js.
import fs from 'node:fs';
import {deflateSync} from 'node:zlib';
const destination = new URL('../../../assets/realdash/', import.meta.url);
fs.mkdirSync(destination, {recursive:true});

function chunk(name, data) {
    const body = Buffer.concat([Buffer.from(name),data]);
    let crc = -1;
    for (const byte of body) {
        crc ^= byte;
        for (let bit=0; bit<8; ++bit) crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
    const prefix = Buffer.alloc(4), suffix = Buffer.alloc(4);
    prefix.writeUInt32BE(data.length); suffix.writeUInt32BE((crc ^ -1) >>> 0);
    return Buffer.concat([prefix,body,suffix]);
}
class Canvas {
    constructor(width,height) {
        this.width=width; this.height=height;
        this.scale=width>=512 ? 1 : 3;
        this.stride=width*this.scale;
        this.pixels=Buffer.alloc(this.stride*height*this.scale*4);
    }
    polygon(points,color) {
        const rgb=Number.parseInt(color.slice(1),16);
        const p=points.map(([x,y])=>[x*this.scale,y*this.scale]);
        const top=Math.max(0,Math.floor(Math.min(...p.map(v=>v[1]))));
        const bottom=Math.min(this.height*this.scale,Math.ceil(Math.max(...p.map(v=>v[1]))));
        for(let y=top; y<bottom; ++y) {
            const cuts=[];
            for(let i=0; i<p.length; ++i) {
                const [x1,y1]=p[i], [x2,y2]=p[(i+1)%p.length];
                if ((y1>y+0.5)!==(y2>y+0.5)) cuts.push(x1+(x2-x1)*(y+0.5-y1)/(y2-y1));
            }
            cuts.sort((a,b)=>a-b);
            for(let k=0; k+1<cuts.length; k+=2) {
                const end=Math.min(this.stride,Math.ceil(cuts[k+1]-0.5));
                for(let x=Math.max(0,Math.ceil(cuts[k]-0.5));x<end;++x) {
                    const index=(y*this.stride+x)*4;
                    this.pixels[index]=rgb>>16; this.pixels[index+1]=rgb>>8;
                    this.pixels[index+2]=rgb; this.pixels[index+3]=255;
                }
            }
        }
    }
    rect(x,y,w,h,c) { this.polygon([[x,y],[x+w,y],[x+w,y+h],[x,y+h]],c); }
    line(points,width,color) {
        for(let i=1;i<points.length;++i) {
            let [x,y]=points[i-1], [u,v]=points[i];
            let len=Math.hypot(u-x,v-y);
            if(!len) continue;
            const a=(y-v)*width/(2*len), b=(u-x)*width/(2*len);
            this.polygon([[x+a,y+b],[u+a,v+b],[u-a,v-b],[x-a,y-b]],color);
        }
    }
    ring(x,y,r,width,c,n=48) {
        const points=Array.from({length:n+1},(_,i)=>[x+r*Math.cos(i*2*Math.PI/n),y+r*Math.sin(i*2*Math.PI/n)]);
        this.line(points,width,c);
    }
    save(name) {
        const row=this.width*4+1, raw=Buffer.alloc(row*this.height), s=this.scale;
        for(let y=0;y<this.height;y++) for(let x=0;x<this.width;x++) {
            let r=0,g=0,b=0,a=0;
            for(let j=0;j<s;j++) for(let i=0;i<s;i++) {
                const k=((y*s+j)*this.stride+x*s+i)*4;
                if(this.pixels[k+3]) {r+=this.pixels[k]; g+=this.pixels[k+1]; b+=this.pixels[k+2]; a++;}
            }
            const k=y*row+1+x*4;
            if(a) {raw[k]=r/a;raw[k+1]=g/a;raw[k+2]=b/a;raw[k+3]=255*a/(s*s);}
        }
        const h=Buffer.alloc(13);
        h.writeUInt32BE(this.width);h.writeUInt32BE(this.height,4);h[8]=8;h[9]=6;
        fs.writeFileSync(new URL(name+'.png',destination), Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',h),chunk('IDAT',deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]));
    }
}
const mint='#76fff1', pearl='#ebffff', purple='#8b63ff', navy='#172342', pink='#ff569f', amber='#ffc35c';
const diamond=(x,y,r)=>[[x,y-r],[x+r,y],[x,y+r],[x-r,y]];
function outline(c,p,fill,edge,w) {c.polygon(p,fill);c.line([...p,p[0]],w,edge);}
{
    const c=new Canvas(64,64);
    outline(c,[[4,17],[17,4],[55,4],[61,11],[61,48],[48,61],[10,61],[4,54]],'#23516b',mint,4);
    c.polygon([[10,23],[24,10],[52,10],[45,18],[25,18],[16,27]],pearl);
    c.polygon([[12,31],[24,22],[53,22],[49,38],[38,46],[17,42]],navy);
    c.polygon([[22,29],[33,31],[28,36],[21,35]],mint);
    c.polygon([[39,31],[49,27],[46,34],[38,36]],mint);
    c.line([[18,48],[36,51],[48,44]],3,'#4cd2dc');c.save('cube');
}
{
    const c=new Canvas(80,56);
    for(let side of [-1,1]) for(let i=0;i<3;i++) {
        let x=40+side*(10+i*3);
        let leg=[[x,24+i*3],[40+side*(17+i*6),10+i*5],[40+side*(23+i*6),19+i*4],[40+side*(19+i*9),51-i*2]];
        c.line(leg,6,'#733fc2');c.line(leg,2,'#ffacf0');
    }
    outline(c,[[22,25],[32,12],[48,12],[59,24],[54,36],[40,43],[26,36]],'#59327e',pink,3);
    c.polygon([[24,27],[39,31],[56,25],[50,34],[39,37],[29,33]],pearl);
    c.polygon(diamond(40,20,5),mint);c.save('spider');
}
{
    const c=new Canvas(40,40);
    outline(c,[[2,38],[20,3],[38,38]],'#982552',pink,2);
    c.polygon([[20,5],[20,30],[6,35]],'#ff8257');
    c.line([[5,37],[20,33],[36,37]],2,'#ffd2af');c.save('spike');
}
for(const [name,bright,mid] of [['rail',mint,'#20566a'],['vault','#b096ff','#47315d'],['furnace',amber,'#764052']]) {
    const c=new Canvas(256,56);
    c.rect(0,0,256,56,'#171932');c.rect(0,0,256,3,bright);c.rect(0,4,256,4,mid);
    for(let x=-16;x<260;x+=64) {
        outline(c,[[x,15],[x+9,10],[x+61,10],[x+44,36],[x+2,36]],'#232440',mid,1);
        c.line([[x+4,31],[x+20,14],[x+45,14]],2,mid);
        for(let i=0;i<3;i++)c.rect(x+4+i*5,42,3,2,i?mid:bright);
    }
    c.rect(0,51,256,1,mid);c.save(name);
}
{
    const c=new Canvas(72,50);
    outline(c,[[2,2],[69,2],[69,47],[3,47]],'#3a2a54',amber,3);
    for(let i=0;i<3;i++) c.line([[10+i*17,35],[21+i*17,17],[17+i*17,17]],4,'#e79967');
    c.rect(3,5,66,3,'#ffe1af');c.save('block');
}
{
    const c=new Canvas(64,20);
    c.polygon([[0,19],[6,9],[20,9],[29,1],[41,1],[48,9],[58,9],[64,19]],'#ac4d41');
    c.line([[5,16],[17,16],[29,5],[38,5],[47,16],[59,16]],4,amber);c.save('pad');
}
for(const [name,color] of [['spider-gate',pink],['cube-gate',mint],['finish',amber]]) {
    const c=new Canvas(66,156);
    for(let sign of [-1,1]) {
        const arm=[[29,3],[13,14],[5,43],[5,112],[13,140],[29,153]].map(([x,y])=>[sign<0?x:66-x,y]);
        c.line(arm,7,'#4b376b');c.line(arm,3,color);
    }
    for(let y of [25,103])c.line([[25,y],[38,y+11],[25,y+22]],3,color);
    if(name==='spider-gate') {
        c.polygon(diamond(33,76,10),color);
        for(let sign of [-1,1]) for(let i=0;i<2;i++)
            c.line([[33,78],[33+sign*(10+i*4),66+i*6],[33+sign*(13+i*4),86]],2,color);
    } else if(name==='cube-gate') {
        outline(c,[[23,65],[43,65],[43,85],[23,85]],navy,color,3);
        c.line([[27,73],[30,75],[39,71]],2,pearl);
    } else {
        for(let row=0;row<3;row++) for(let col=0;col<4;col++)
            if((row+col)%2===0)c.rect(19+col*7,66+row*7,7,7,color);
    }
    c.save(name);
}
{
    const c=new Canvas(52,52);
    outline(c,[[14,3],[38,3],[49,15],[49,37],[37,49],[15,49],[3,37],[3,15]],'#9f542c',amber,3);
    c.ring(26,26,17,2,'#ffe98b',8);
    c.polygon([[29,9],[15,28],[24,28],[21,42],[38,21],[28,21]],'#fff3a7');c.save('coin');
}
{
    const c=new Canvas(42,88);
    c.polygon([[21,0],[34,37],[27,44],[33,51],[21,88],[8,52],[15,44],[8,35]],'#5947a2');
    c.line([[21,0],[18,35],[26,47],[21,88]],4,'#ffb8fb');c.save('trail');
}
{
    const c=new Canvas(96,96);
    c.ring(48,48,34,2,'#62457f',6);c.ring(48,48,22,3,'#5b537f',4);
    c.line([[26,48],[42,48],[49,36],[54,57],[60,48],[70,48]],2,'#857197');c.save('relay');
}
{
    const c=new Canvas(1024,576);
    let seed=44291;
    const random=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296);
    const hex=(r,g,b)=>'#'+[r,g,b].map(v=>Math.round(v).toString(16).padStart(2,'0')).join('');
    for(let y=0;y<576;y++) {
        const glow=Math.exp(-Math.pow((y-338)/148,2));
        c.rect(0,y,1024,1,hex(12+38*glow,13+15*glow,34+43*glow));
    }
    for(let i=0;i<190;i++) {
        const x=random()*1024,y=random()*340,r=random();
        c.rect(x,y,r>0.93?3:1,1,r>0.93?'#ae93c2':'#68537f');
    }
    // Диск с растровыми прорезями. Между полосами виден исходный градиент неба.
    for(let y=132;y<=260;y++) {
        const dy=y-196, half=Math.sqrt(Math.max(0,64*64-dy*dy));
        if(y>192 && (y-192)%8 < Math.min(6,1+(y-192)/12)) continue;
        const t=(y-132)/128;
        c.rect(720-half,y,2*half,1,hex(180-81*t,118-57*t,178-32*t));
    }
    c.line([[651,210],[686,202],[754,188],[789,180]],2,'#bb91ab');
    for(let layer=0;layer<2;layer++) {
        let ridge=[[0,576],[0,334]];
        for(let x=0;x<=1056;x+=32)ridge.push([x,290+layer*60+random()*42-49*Math.sin(2*Math.PI*x/512)]);
        ridge.push([1024,576]);c.polygon(ridge,layer?'#24223e':'#383052');
    }
    for(let i=0;i<66;i++) {
        let x=random()*1024,h=14+random()*48;
        c.rect(x,374-h,8+random()*18,h,'#201d36');c.rect(x+3,377-h,5,1,'#77618c');
    }
    c.rect(0,375,1024,201,'#16172c');
    for(let y of [376,382,392,409,436,481,552])c.rect(0,y,1024,1,'#34304a');
    for(let x=-1600;x<2600;x+=160)c.line([[512+(x-512)*0.08,375],[x,576]],1,'#2d2b46');
    c.save('night');
}

// Генератор исходной редакторской сцены, не вызывается при сборке или запуске игры.
import fs from 'node:fs';
const entities=[];
function place(name,x,y,options={}) {
    const {size,texture,box,script,tag='',parent=null,layer=0,trigger=false,flipY=false,tint=[255,255,255,255],camera=false,body=false}=options;
    const components={Transform:{position:[x,y],rotation:0,scale:[1,1]}};
    if(texture) components.SpriteRenderer={texturePath:'realdash/'+texture+'.png',size,tint,layer,visible:true,flipX:false,flipY};
    if(box) components.BoxCollider={size:box,offset:[0,0],isTrigger:trigger,enabled:true};
    if(script) components.Script={scriptName:script,enabled:true};
    if(camera) components.Camera={zoom:0.78,isPrimary:true};
    if(body) components.Rigidbody={bodyType:'Dynamic',velocity:[0,0],mass:1,gravityScale:1};
    const id=entities.length+1;
    entities.push({id,name,tag,active:true,parent,components});
    return id;
}
const runner=place('Runner',0,69,{tag:'DashPlayer',body:true,box:[22,22],script:'RealDashPlayer'});
place('Signal shell',0,0,{tag:'DashSkin',parent:runner,size:[26,26],texture:'cube',layer:5});
place('Tracking camera',112,-4,{script:'DashCameraFollow',camera:true});
const sky=place('Ionosphere',0,0,{tag:'DistantLayer'});
for(let i=-1;i<4;i++) place('Night skyline '+(i+2),i*1024,0,{parent:sky,texture:'night',size:[1024,576],layer:-10});
const base=place('Runway',2976,108,{box:[7080,56]});
for(let i=-2;i<26;i++) {
    const x=i*256;
    place('Track panel '+(i+3),x+128-2976,0,{parent:base,size:[256,56],texture:x<2030?'rail':x<4730?'vault':'furnace'});
}
const roof=place('Phase vault',3440,-108,{box:[2880,56]});
for(let i=0;i<12;i++) place('Vault panel '+(i+1),-1320+i*240,0,{size:[240,56],texture:'vault',parent:roof,flipY:true});
function needle(x,ceiling=false) {
    place((ceiling?'Ceiling':'Floor')+' needle '+x,x,ceiling?-68:68,{box:[17,21],size:[26,26],texture:'spike',flipY:ceiling,script:'DashHazard',tag:'DashHazard',trigger:true,layer:2});
}
for(const x of [400,840,1200,1222,1920,1944,2390,2860,3360,3840,4290,5040,5430,5454,5745,5770]) needle(x);
for(const x of [2630,3610,4050,4530]) needle(x,true);
for(const x of [1560,6000]) place('Raised plinth '+x,x,65,{texture:'block',size:[50,30],box:[50,30]});
for(const x of [1850,5670]) place('Impulse strip '+x,x,76,{texture:'pad',size:[40,12],box:[30,9],trigger:true,script:'DashJumpPad',layer:2});
for(const [x,tag,texture] of [[2130,'ToSpider','spider-gate'],[4780,'ToCube','cube-gate']])
    place(tag,x,0,{texture,size:[54,160],box:[22,160],trigger:true,tag,script:'DashModePortal',layer:1});
place('Lower orbit token',3200,65,{texture:'coin',size:[27,27],box:[24,24],trigger:true,script:'DashSecretCoin',tag:'DashCoin',layer:2});
place('Arrival beacon',6300,0,{texture:'finish',size:[58,160],box:[20,180],trigger:true,script:'DashLevelFinish',tag:'DashFinish',layer:2});
for(let i=0;i<20;i++) place('Relay '+(i+1),180+i*317,-25+Math.sin(i)*18,{texture:'relay',size:[38,38],layer:-3,tint:[175,149,207,120]});
fs.writeFileSync(new URL('../../../assets/scenes/RealDash.scene.json',import.meta.url),JSON.stringify({version:1,lastEntityId:entities.length,entities},null,2)+'\n');

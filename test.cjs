let fs=require('fs');let stub="const assert=require('node:assert'),fs=require('fs');\nconst ctx=new Proxy({createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),createLinearGradient:()=>({addColorStop(){}}),createRadialGradient:()=>({addColorStop(){}})},{get:(o,k)=>o[k]||(()=>{})});\nconst map={},element=()=>({style:{},getContext:()=>ctx}),document={getElementById:k=>map[k]??=element(),createElement:element},innerWidth=1440,innerHeight=900,requestAnimationFrame=()=>{};\n\n\n".replace('document={','document={addEventListener(){},');let game=fs.readFileSync('Abyss.html','utf8').split('<script>')[1].split('</script>')[0];new Function('require',stub+game+`
start();let u=foes[0];u.x=hero.x+39;u.y=hero.y;let before=u.h;yaw=0;cut();assert.equal(u.h,before-65);assert.equal(shots.length,0);let saved=reload;fan();assert.equal(shots.length,5);burst();assert.equal(pulse,5);assert.equal(bolt,8);assert.equal(reload,saved);console.log("independent skills OK");
start();let approx=(a,b)=>assert(Math.abs(a-b)<.00001);
let startStats=values();dex=20;approx(values().boomer,56.4);approx(values().cone,90);approx(values().direct,20);approx(values().cut,65);assert(values().reload<startStats.reload);
magic=30;approx(values().boomer,56.4);approx(values().cone,117);approx(values().direct,26);approx(values().detonate,130);approx(values().near,58.5)
yaw=0;let a={x:hero.x+53,y:hero.y,h:500},b={x:hero.x-54,y:hero.y,h:500};foes=[a,b];cast();approx(a.h,474);burst();approx(a.h,357);approx(b.h,500);approx(mark.extra,58.5);b.x=a.x+20;tickSeed(5);approx(a.h,168.5);approx(b.h,441.5)
console.log("dexterity, intellect, directional cone and seed bonus OK");
let orders=new Set;
for(let n=0;n<9;n++){
 settings.d=n%3;start();let visited=[];
 for(let level=1;level<=5;level++){
 assert(hypot(hero.x-gate.x,hero.y-gate.y)>2300);assert.equal(stage,level);visited.push(theme); assert(needed>=2&&needed<=4);assert(!unlocked); for(let b of trees){let u={...b};clamp(u);assert(hypot(u.x-b.x,u.y-b.y)>=b.r-.01)}assert.equal(wave,1);assert.equal(loot.length,36);
 for(let i=0;i<9;i++)assert.equal(loot.filter(o=>o.type===i).length,4)
 assert(!atGate());onkeydown({code:'KeyE'});assert.equal(stage,level)
 if(n===0){draw(0);first=!first;draw(0)}
 let m=foes[0].max;
 for(let o of loot.slice()){hero.x=o.x;hero.y=o.y;update(.001)}
 assert.equal(loot.length,0);assert.equal(bag.length,36*level);assert.equal(power,dex);openBag();assert.equal(state,"pack");let tt=wait;loop(140);assert.equal(wait,tt);openBag();assert.equal(state,"fight");assert.equal(power,magic);assert.equal(2*power,armor);
 let count=foes.length;
 wait=.02;update(.01);assert.equal(wave,1);update(.02);assert.equal(wave,2);assert(foes.length>count);assert(Math.abs(foes[count].max-m*1.2)<.001);assert(!loot.length);
 if(n===0){for(let j=0;j<20;j++){wait=0;update(.001)}assert(foes.length<=32);assert.equal(stage,level)}
 assert(!unlocked);assert.equal(cleared,0)
 hero.x=gate.x;hero.y=gate.y;assert(!atGate());onkeydown({code:'KeyE'});assert.equal(stage,level)
 for(let i=0;i<needed;i++){
   if(!groups.size)spawn()
   let rank=[...groups.keys()][0],pack=foes.filter(u=>u.rank===rank),last=pack.pop()
   for(let u of pack)damage(u,1e5)
   update(.001);assert(!unlocked);assert.equal(cleared,i)
   damage(last,1e5);update(.001);assert.equal(cleared,i+1)
 }
 assert(unlocked);assert(hypot(hero.x-gate.x,hero.y-gate.y)>1100)
 if(n===0)draw(1)
 hero.x=gate.x;hero.y=gate.y;onkeydown({code:'KeyE'})
 }
 assert.equal(power,80);assert.equal(state,'won');assert.equal(new Set(visited).size,5);orders.add(visited.join())
}
console.log('9 runs, routes',orders.size)
start();foes=[];for(let i=0;i<599;i++)update(.1);assert.equal(wave,1);update(.11);assert.equal(wave,2);toggle();let t=wait;loop(127);assert.equal(wait,t);toggle();for(let i=0;i<3500&&state==='fight';i++)update(.03);assert.equal(state,'lost');console.log('timer, pause, defeat OK')
`)(require)



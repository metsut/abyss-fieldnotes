
const $=id=>document.getElementById(id),c=$('world'),tau=Math.PI*2,{sin,cos,hypot,atan2,random}=Math;
let g,settings={d:1,v:35,h:true,fx:true};try{Object.assign(settings,JSON.parse(localStorage.abyssOptions||'{}'))}catch{}
const levels=['Лёгкая','Обычная','Кошмар'],desc=['Меньше противников, слабее удары.','С каждой волной враги становятся сильнее.','Больше врагов, быстрее атака на сближение.'];
let state='title',options=false,w,h,s,x0,y0,clock=0,keys={},mouse={x:1,y:0},fire=false,audio;
let hero,foes,shots,dust,wave,hp,wait,pulse,hit,reload;
function reset(){hero={x:0,y:0,a:0};foes=[];shots=[];dust=[];wave=0;hp=100;wait=pulse=hit=reload=0;fire=false;keys={}}
function sound(freq,dur=.15){
 if(!audio||!settings.v)return;
 let o=audio.createOscillator(),v=audio.createGain(),t=audio.currentTime;
 o.type='sine';o.frequency.value=freq;o.frequency.exponentialRampToValueAtTime(freq*.45,t+dur);v.gain.value=settings.v*.0016;v.gain.exponentialRampToValueAtTime(.0001,t+dur);o.connect(v);v.connect(audio.destination);o.start();o.stop(t+dur)
}
function save(){try{localStorage.abyssOptions=JSON.stringify(settings)}catch{}}
function button(t,action,right='',primary=false){return '<button class="'+(primary?'primary':'')+'" onclick="'+action+'">'+t+'<b>'+right+'</b></button>'}
let bag=[],beforeBag='fight',dex=0,seedCD=0,mark=null,blast=null,coneAim=0
const names=['Клык рассвета','Перо ветра','Око глубин','Сердце мха','Щиток лунника','Часы прилива','Магнит искателя','Шёлк ветра','Лезвие эха'],statNames=['Сила','Ловкость','Интеллект','Лечение','Броня','Восстановление','Радиус подбора','Ходьба и бег','Дальность клинка']
const num=x=>String(+x.toFixed(2)).replace('.',',')
let trees=[],skillTime=0,pose='',bonuses=Array(9).fill(0),running=false
const extra=i=>bonuses[i],rate=()=>1+extra(5)*.004,range=()=>63+extra(8)*.25
function describe(i,q){return ['+'+q+' силы','+'+q+' ловкости','+'+q+' инт. и брони','до '+q*3+' HP сразу','+'+q+' брони','+'+num(q*.4)+'% к восстановлению','+'+num(q*.05)+' м подбора','+'+num(q*.2)+'% к движению','+'+num(q*.0125)+' м удара'][i]}
function gesture(name,duration=.5){pose=name;skillTime=duration}
function values(){
 return {cut:65*(1+power/100),speed:1+(dex+extra(7))*.002,reload:.42/(1+dex*.004),boomer:47*(1+dex/100),cone:90*(1+magic/100),direct:20*(1+magic/100),detonate:100*(1+magic/100),near:45*(1+magic/100),defense:100*armor/(100+armor)}
}
let tab=0
function openBag(){
 if(state==='pack'){show(beforeBag);return}
 if(!['fight','pause','lost','won'].includes(state)||options)return
 beforeBag=state;show('pack');showPage(tab)
}
function showPage(n){
 tab=n
 const v=values()
 const line=(name,value)=>'<div class="line"><span>'+name+'</span><strong>'+value+'</strong></div>'
 const stat=(i,value,text)=>'<div class="attribute">'+line(statNames[i],value)+'<div>'+text+'</div></div>'
 const stacks=[]
 for(let a of bag){
  let b=stacks.find(b=>b.layer===a.layer&&b.type===a.type)
  if(b)b.count++;else stacks.push({...a,count:1})
 }
 const relic=(a,i,list)=>(i&&list[i-1].layer===a.layer?'':'<p>Слой '+a.layer+'　·　'+zones[a.zone-1]+'</p>')+'<div class="relic" style="--tone:#'+gems[a.type]+'"><i>◆</i><div>'+names[a.type]+' × '+a.count+'</div><b>'+describe(a.type,a.val*a.count)+'</b></div>'
 let body=n===0?
  stat(0,power,'Урон клинка +'+power+'%')+stat(1,dex,'Урон бумеранга +'+dex+'% · Скорость атак +'+num(.4*dex)+'% · Движение +'+num(.2*dex)+'%')+stat(2,magic,'Урон конуса и семени +'+magic+'%')+
  line('Здоровье',Math.ceil(hp)+' / 100')+line('Броня',armor)+line('Снижение урона',num(v.defense)+'%')+line('Ходьба / бег',num(5*v.speed)+' / '+num(7.2*v.speed)+' м/с')+line('Подбор / удар',num((23+extra(6))/20)+' / '+num(range()/20)+' м'):
 n===1?
  '<h4>Урон за попадание</h4>'+line('ЛКМ　Клинок','65 → '+num(v.cut))+line('Q　　 Бумеранг','47 → '+num(v.boomer))+line('Пробел　Конус','90 → '+num(v.cone))+line('R　　 Семя порчи','20 → '+num(v.direct))+line('Взрыв семени','100 → '+num(v.detonate)+(mark?' + '+num(mark.extra):''))+line('Соседние враги','45 → '+num(v.near))+
  '<p>Каждый бумеранг наносит урон на пути туда и обратно. Взрыв семени получает ещё 50% урона, нанесённого цели после метки.</p><h4>Восстановление</h4>'+line('Клинок',num(v.reload)+' с')+line('Бумеранг и семя',num(8/rate())+' с')+line('Конус',num(5/rate())+' с'):
  '<h4>Собрано　'+bag.length+' / 180</h4>'+(stacks.length?stacks.reverse().map(relic).join(''):'<p>Подойдите к кристаллу, чтобы подобрать его.</p>')+
  '<h4>На этом слое</h4>'+names.map((name,i)=>line('<span style="color:#'+gems[i]+'">◆</span>　'+name,describe(i,stage+1))).join('')
 $('sheet').innerHTML='<header><h2>Инвентарь</h2>'+['Герой','Урон','Артефакты'].map((t,i)=>'<button class="'+(n===i?'active':'')+'" onclick="showPage('+i+')">'+t+'</button>').join('')+'<button aria-label="Закрыть" title="Закрыть (I)" onclick="openBag()">×</button></header><div class="spread"><aside class="portrait"><canvas id="figure" width="800" height="800"></canvas><h3>Мира</h3><p>Слой '+stage+' из 5　·　Реликвии '+(36-loot.length)+' / 36</p></aside><article>'+body+'</article></div>'
 $('figure').getContext('2d').drawImage(render('Explorer',.36,.055,800),0,0)
 $('pack').scrollTop=0
}
function show(next){
 state=next;if(next==='fight')cameraLock();else if(document.pointerLockElement===c)document.exitPointerLock();fire=false;keys={}
 let play=state==='fight',paused=state==='pause'
 $('pack').hidden=state!=='pack';$('menu').hidden=play||state==='pack';$('hud').hidden=!play;c.style.cursor=play?'none':'default'
 if(play||state==='pack')return
 $('menu').className=state==='title'?'':'veil'
 let sub=state==='title'?'Край Бездны':'Слой '+stage+'　/　'+zones[theme-1]
 let title=options?'Настройки':paused?'Пауза':state==='won'?'Спуск завершён':state==='lost'?'Поражение':'ABYSS'
 let actions=options?
  '<label>Звук<input aria-label="Громкость" type="range" value="'+settings.v+'" oninput="settings.v=+this.value;save()" onchange="sound(500)"></label>'+
  button('Частицы','settings.fx=!settings.fx;save();show(state)',settings.fx?'Вкл':'Выкл')+button('Подсказки','settings.h=!settings.h;save();show(state)',settings.h?'Вкл':'Выкл')+button('Полный экран','fullscreen()')+button('Назад','options=false;show(state)','',true):
  button(paused?'Продолжить':state==='title'?'Начать спуск':'Ещё раз',paused?'toggle()':'start()','',true)+
  (paused?'':button('Сложность','settings.d=(settings.d+1)%3;save();show(state)',levels[settings.d]+'　›'))+
  (state!=='title'?button('Инвентарь','openBag()','I'):'')+button('Настройки','options=true;show(state)')+(state!=='title'?button('В главное меню',"reset();show('title')"):'')
 $('panel').innerHTML='<div class="kicker">'+sub+'</div>'+(title==='ABYSS'?'<h1>ABYSS</h1>':'<h2>'+title+'</h2>')+
 (paused&&!options?'<p>'+(unlocked?'Идите к белому ромбу и нажмите E у арки.':'Волн до открытия арки — '+(needed-cleared)+'.')+'<br>Врагов на карте — '+foes.length+'.</p>':'')+'<nav>'+actions+'</nav>'+
 (paused&&!options?'<aside id="bindings"><h3>Управление</h3>'+[['WASD','Движение'],['Shift','Бег'],['ЛКМ','Удар клинком'],['Q','Бумеранг'],['Пробел','Конусный удар'],['R','Семя порчи'],['E','Войти в арку'],['I','Инвентарь'],['V','Сменить камеру'],['← →','Поворот'],['Tab','Курсор'],['P','Пауза']].map(([key,t])=>'<div><b>'+key+'</b>'+t+'</div>').join('')+'</aside>':'')
}
const abilities=[
 ['basic','cut','Клинок','ЛКМ','#ffe2a1','M36 5 31 18 19 29 15 25 26 12Z M11 22 22 33M15 29 8 36M6 34 10 38'],
 ['fan','fan','Бумеранг','Q','#9fe8e6','M6 34 14 12 36 6 22 20Z M11 35 24 24 36 12'],
 ['wave','burst','Конусный удар','Пробел','#d3c4ff','M21 36 7 12Q21 2 35 12Z M12 20Q21 13 30 20 M21 36V14'],
 ['seedcast','cast','Семя порчи','R','#ffb3af','M21 5C20 15 9 16 10 26Q12 36 21 36Q32 35 32 25C32 19 23 14 21 5Z M21 32Q14 29 21 20Q28 29 21 32 M5 16 9 19 M37 16 33 19']
]
$('skills').innerHTML=abilities.map(([id,action,name,key,color,path])=>'<button id="'+id+'" onclick="'+action+'()" aria-label="'+name+'" title="'+name+'"><svg viewBox="0 0 42 42" fill="none" stroke="'+color+'"><circle cx="21" cy="21" r="21" stroke="none" fill="#0b2228b0"/><circle id="'+id+'ring" cx="21" cy="21" r="21" pathLength="100" transform="rotate(-90 21 21)" stroke-width="1.25"/><path id="'+id+'glyph" d="'+path+'" stroke-linecap="round" stroke-linejoin="round" stroke-width="2" fill="'+color+'36" transform="translate(4 4) scale(.8)"/></svg><span id="'+id+'time"></span><small>'+key+'</small></button>').join('')
function hud(){
 $('zone').textContent=zones[theme-1]
 $('status').textContent=unlocked?'Арка　'+Math.ceil(hypot(hero.x-gate.x,hero.y-gate.y)/20)+' м':'Зачищено волн　'+cleared+' / '+needed
 $('charge').textContent='Волна '+wave+'　·　'+Math.ceil(wait)+' с до следующей'
 $('life').textContent=Math.ceil(hp)
 $('hp').style.width=hp+'%'
 $('note').textContent=atGate()?(stage===5?'E　Выйти из Бездны':'E　Спуститься глубже'):noteTime>0?notice:''
 $('tips').textContent=settings.h&&elapsed<6?'WASD　Движение　　 P　Управление':''
 for(let [id,time,limit] of [['basic',reload,values().reload],['fan',bolt,8],['wave',pulse,5],['seedcast',seedCD,8]]){
  $(id+'ring').style.strokeDasharray=Math.max(0,100-100*Math.max(0,time)/limit)+' 100'
  $(id+'glyph').style.opacity=time>0?.25:1
  $(id+'time').textContent=time>0&&id!=='basic'?(time/rate()).toFixed(1):''
 }
}



function cast(){
 if(state!=='fight'||seedCD>0)return
 let best=null,score=.9
 for(let u of foes){
 let x=u.x-hero.x,y=u.y-hero.y,r=hypot(x,y)||1,aim=(x*cos(yaw)+y*sin(yaw))/r
 if(u.h>0&&r<=500&&aim>score){best=u;score=aim}
 }
 if(!best){notice='Наведитесь на врага в пределах 25 м';noteTime=1.6;return}
 seedCD=8;gesture("seed",.66);damage(best,values().direct);mark={target:best,left:5,extra:0};sound(320,.4)
}
function tickSeed(dt){
 seedCD-=dt*rate();if(blast&&(blast.t-=dt)<=0)blast=null
 if(!mark)return
 mark.left-=dt;let u=mark.target
 if(mark.left>0&&u.h>0&&foes.includes(u))return
 const extra=mark.extra;mark=null
 if(u.h>0)damage(u,values().detonate+extra)
 for(let f of foes)if(f!==u&&f.h>0&&hypot(f.x-u.x,f.y-u.y)<=120)damage(f,values().near)
 blast={x:u.x,y:u.y,t:.42};sound(140,.55)
}


function fullscreen(){if(document.fullscreenElement)document.exitFullscreen();else document.documentElement.requestFullscreen?.().catch(()=>{})}
function start(){tab=elapsed=0;bonuses.fill(0);skillTime=0;bag=[];mark=blast=null;dex=seedCD=power=magic=armor=stage=bolt=0;yaw=0;pitch=.13;try{audio??=new AudioContext();audio.resume()}catch{}reset();route=[2,3,4,5];show('fight');descend()}
function toggle(){if(state==='pack'){openBag()}else if(options){options=false;show(state)}else if(state==='fight')show('pause');else if(state==='pause')show('fight')}

let stage=0,loot=[],power=0,magic=0,armor=0,bolt=0,notice='',noteTime=0,theme=1,route=[],gate={x:0,y:0};
const zones=['Ветровой уступ','Янтарный лес','Туманные врата','Лазурный сад','Сердце провала'],gems=['ffac48','62edff','db89ff','ff667d','7fb4ff','ffdb78','7de89b','e9fff0','ff9755'];

let needed=0,cleared=0,unlocked=false,groups=new Map(),stride=0,sprint=0,strafe=0,elapsed=0
function unlock(){
 unlocked=true
 for(let i=0;i<60;i++){
  let a=random()*tau,x=1480*cos(a),y=1480*sin(a)
  if(hypot(hero.x-x,hero.y-y)<1300||trees.some(b=>hypot(b.x-x,b.y-y)<b.r+55))continue
  gate={x,y,a};break
 }
 if(hypot(hero.x-gate.x,hero.y-gate.y)<1200){
  let a=atan2(-hero.y,-hero.x);gate={x:1480*cos(a),y:1480*sin(a),a};clamp(gate,58)
 }
 let begin=terrain.length;arch(gate.x,gate.y,gate.a,27,32,3.5,true);group(begin,gate.x,gate.y,34);chunkScene()
 notice='Арка открыта! Ищите белый ромб';noteTime=5;sound(1175,.6)
}
function atGate(){return unlocked&&hypot(hero.x-gate.x,hero.y-gate.y)<33}
function descend(){
 if(stage===5){show('won');return}
 stage++;needed=2+Math.floor(random()*3);cleared=0;unlocked=false;groups.clear();stride=sprint=strafe=0;mark=blast=null;wave=0;theme=stage===1?1:route.splice(Math.floor(random()*route.length),1)[0]
 hero.x=hero.y=0;yaw=0;pitch=.13;foes=[];shots=[];dust=[];loot=[];hit=0
 let a=random()*tau;gate={x:1480*cos(a),y:1480*sin(a),a}
 let startAngle=a+Math.PI+(random()-.5)*.8;hero.x=960*cos(startAngle);hero.y=960*sin(startAngle)
 yaw=atan2(gate.y-hero.y,gate.x-hero.x);hero.a=yaw;reload=0;slash=0
 let offset=random()*tau
 for(let i=0;i<36;i++){
 let theta=offset+tau*i/36+random()*.074,r=190+350*(i%4)+random()*265
 let x=r*cos(theta),y=r*sin(theta)
 if(hypot(x-gate.x,y-gate.y)<35){x*=.83;y*=.83}
 loot.push({x,y,type:(i+stage)%9})
 }
 rebuild();hp=Math.min(100,hp+20);notice='';noteTime=0;spawn()
}
function spawn(){
 wave++;wait=60;
 let n=4+settings.d+Math.floor((stage-1)/2)+Math.min(4,Math.floor(wave/2));
 let offset=random()*tau,rank=wave-1
 if(foes.length+n>32)for(let u of foes.splice(0,foes.length+n-32))groups.delete(u.rank)
 if(!unlocked)groups.set(rank,n)
 for(let i=0;i<n;i++){
 let a=tau*i/n+offset,m=(87+22*settings.d+25*(stage-1))*(1+.2*rank)*(i?1:1.55)
 let distance=215+random()*250,x=hero.x+distance*cos(a),y=hero.y+distance*sin(a);if(hypot(x,y)>1580){x=hero.x-distance*cos(a);y=hero.y-distance*sin(a)}
 if(hypot(x-hero.x,y-hero.y)<90){x=-x*.68;y=-y*.68}
 let kind=i===0?'Elder':['Warden','Moth','Crab'][(i+stage+wave)%3]
 m*=kind==='Moth'?.72:kind==='Crab'?1.36:1
 let unit={x,y,rank,a:a+Math.PI,boss:!i,kind,h:m,max:m,flash:0,turn:i%2?1:-1}
 clamp(unit);foes.push(unit)
 }
 sound(260,.6)
}
let slash=0,slashDir=0
function cut(){
 if(state!=='fight'||reload>0)return
 reload=values().reload;slash=.27;slashDir=yaw;sound(195,.11)
 for(let enemy of foes){
 let x=enemy.x-hero.x,y=enemy.y-hero.y,r=hypot(x,y)
 if(r<=range()&&(r<=16||x*cos(yaw)+y*sin(yaw)>=r*.37)){
 damage(enemy,values().cut)
 enemy.x+=x*9/(r||1);enemy.y+=y*9/(r||1);clamp(enemy)
 }
 }
}
function fan(){if(state!=='fight'||bolt>0)return;bolt=8;gesture("throw",.46);sound(530);for(let i=-2;i<=2;i++)shots.push({x:hero.x,y:hero.y,ox:hero.x,oy:hero.y,a:yaw+i*.27,t:0,back:false,seen:new Set,skill:true})}
onresize=()=>{w=c.width=innerWidth;h=c.height=innerHeight;if(clock>0)draw(clock/1000)};onresize()
onkeydown=e=>{if(e.repeat)return;if(state==='pack'&&['ArrowRight','ArrowLeft'].includes(e.code)){showPage((tab+(e.code==='ArrowRight'?1:2))%3);return}if(e.code==='KeyI'){e.preventDefault();openBag();return}if(['Escape','KeyP'].includes(e.code))toggle();else if(state==='fight'){keys[e.code]=1;if(e.code==='Tab'){e.preventDefault();if(document.pointerLockElement===c){cursorFree=true;fire=false;document.exitPointerLock()}else cameraLock()}if(e.code==='KeyF')cut();if(e.code==='KeyV')first=!first;if(e.code==='KeyQ')fan();if(e.code==='KeyR')cast();if(e.code==='KeyE'&&atGate()){descend();return}if(e.code==='Space'){e.preventDefault();burst()}}}
onkeyup=e=>keys[e.code]=0;onblur=()=>{if(state==='fight')toggle()}
c.onpointermove=e=>{mouse.x=(e.clientX-x0)/s;mouse.y=(e.clientY-y0)/s}
c.onpointerdown=e=>{if(!e.button&&state==='fight'){cameraLock();fire=true}};onpointerup=()=>fire=false;
function clamp(u,pad=0){
 for(let pass=0;pass<4;pass++){
 let k=Math.max(1,hypot(u.x,u.y)/1600);u.x/=k;u.y/=k
 let touched=false
 for(let b of trees){
 let dx=u.x-b.x,dy=u.y-b.y,r=b.r+pad;if(dx*dx+dy*dy>=r*r)continue
 let m=hypot(dx,dy);if(!m){dx=1;m=1}
 u.x=b.x+dx*(r+.01)/m;u.y=b.y+dy*(r+.01)/m;touched=true
 }
 if(!touched)return
 }
}
function damage(u,v){
 if(mark&&mark.target===u)mark.extra+=v*.5;u.h-=v;u.flash=.12;
 if(settings.fx)for(let i=0;i<12;i++){let a=random()*tau;dust.push({x:u.x,y:u.y,xv:cos(a)*90,yv:sin(a)*90,t:random()*.45})}
 sound(u.h<=0?130:370)
}
function burst(){if(state!=='fight'||pulse>0)return;pulse=5;gesture("cone",.55);coneAim=yaw;sound(730,.55);for(let u of foes){let dx=u.x-hero.x,dy=u.y-hero.y,d=hypot(dx,dy)||1;if(d<=160&&dx*cos(coneAim)+dy*sin(coneAim)>=d*.7071){damage(u,values().cone);u.x+=90*dx/d;u.y+=90*dy/d;clamp(u)}}}
function update(dt){
 slash-=dt;let p=hero,d=settings.d;hit-=dt;reload-=dt;pulse-=dt*rate();skillTime=Math.max(0,skillTime-dt);
 let dx=(keys.KeyD||0)-(keys.KeyA||0),dy=(keys.KeyS||0)-(keys.KeyW||0),l=hypot(dx,dy)||1;
 yaw+=((keys.ArrowRight||0)-(keys.ArrowLeft||0))*2.4*dt;p.a=yaw;
 walking=!!(dx||dy);running=walking&&!!(keys.ShiftLeft||keys.ShiftRight);elapsed+=dt;let ease=1-Math.exp(-dt*12);stride+=(Number(walking)-stride)*ease;sprint+=(Number(running)-sprint)*ease;strafe+=(dx/l-strafe)*ease;walk+=dt*(9+5*sprint)*stride;
 let pace=(keys.ShiftLeft||keys.ShiftRight?144:100)*values().speed;p.x+=pace*dt*(-dy*cos(yaw)-dx*sin(yaw))/l;p.y+=pace*dt*(-dy*sin(yaw)+dx*cos(yaw))/l;clamp(p);
 bolt-=dt*rate();noteTime-=dt;wait-=dt
 loot=loot.filter(o=>{
 if(hypot(o.x-p.x,o.y-p.y)>23+extra(6))return true;
 let val=1+stage;
 bag.push({layer:stage,zone:theme,type:o.type,val});bonuses[o.type]+=val;
 if(o.type===0)power+=val;else if(o.type===1)dex+=val;else if(o.type===2){magic+=val;armor+=val}else if(o.type===3)hp=Math.min(100,hp+3*val);else if(o.type===4)armor+=val
 notice=names[o.type]+' · '+describe(o.type,val);if(skillTime<=0&&slash<=0)gesture('loot',.32);noteTime=2;sound(970);return false})
 if(fire)cut()
 for(let b of shots){
 b.t+=dt;
 if(!b.back){let r=Math.min(b.t*630,490),z=sin(r*Math.PI/490)*38;b.x=b.ox+cos(b.a)*r-sin(b.a)*z;b.y=b.oy+sin(b.a)*r+cos(b.a)*z;if(r>=490){b.back=true;b.seen.clear()}}
 else{let x=p.x-b.x,y=p.y-b.y,m=hypot(x,y);if(m<=650*dt+3)b.done=true;else{b.x+=650*dt*x/m;b.y+=650*dt*y/m}}
 for(let u of foes)if(u.h>0&&!b.seen.has(u)&&hypot(u.x-b.x,u.y-b.y)<25){b.seen.add(u);damage(u,values().boomer)}
 }
 shots=shots.filter(b=>!b.done);tickSeed(dt);foes=foes.filter(u=>{
  if(u.h>0)return true
  if(!unlocked&&groups.has(u.rank)){
   let left=groups.get(u.rank)-1
   if(left)groups.set(u.rank,left)
   else {groups.delete(u.rank);if(++cleared>=needed)unlock();else{notice='Волна '+(u.rank+1)+' зачищена';noteTime=3}}
  }
  return false
 });
 for(let u of foes){
 u.flash-=dt;let x=p.x-u.x,y=p.y-u.y,m=hypot(x,y)||1;u.a=atan2(y,x);
 if(m>19){
 let v=Math.min(87,(125+28*d+12*stage)*.2*(1+.08*u.rank)*(u.kind==='Moth'?1.36:u.kind==='Crab'?.72:1))
 let sx=x/m,sy=y/m,turn=u.kind==='Moth'&&m>62?.55*sin(wait*3+u.turn):0
 for(let b of trees){let dx=b.x-u.x,dy=b.y-u.y,along=dx*sx+dy*sy,cross=dy*sx-dx*sy
 if(along>0&&along<Math.min(m,b.r+38)&&Math.abs(cross)<b.r+4){turn=cross>0?-1.35:1.35;break}}
 u.x+=(sx*cos(turn)-sy*sin(turn))*dt*v;u.y+=(sy*cos(turn)+sx*sin(turn))*dt*v
 }
 for(let f of foes)if(f!==u){let a=u.x-f.x,b=u.y-f.y,r=hypot(a,b)||1;if(r<25){u.x+=36*dt*a/r;u.y+=36*dt*b/r}}
 clamp(u);if(m<27&&hit<=0){hp=Math.max(0,hp-(6+d*3+stage)*(1+.12*u.rank)*(u.boss?1.4:u.kind==="Crab"?1.22:u.kind==="Moth"?.7:1)*100/(100+armor));hit=.78;sound(95,.35)}
 }
 for(let q of dust){q.t-=dt;q.x+=dt*q.xv;q.y+=dt*q.yv}dust=dust.filter(q=>q.t>0);
 if(!hp)show('lost');
 else if(wait<=0)spawn()
 hud()
}
const ice='#6affef',gold='#ffd28c',pink='#ff526b';
function circle(x,y,r,col,line=0){g.beginPath();g.arc(x,y,r,0,tau);if(line){g.strokeStyle=col;g.lineWidth=line;g.stroke()}else{g.fillStyle=col;g.fill()}}
function glow(x,y,r,col){let f=g.createRadialGradient(x,y,0,x,y,r);f.addColorStop(0,col);f.addColorStop(1,col.slice(0,7)+'00');circle(x,y,r,f)}
function poly(col,...p){g.fillStyle=col;g.beginPath();for(let i=0;i<p.length;i+=2)g.lineTo(p[i],p[i+1]);g.closePath();g.fill()}
function repeat(n,f){for(let i=0;i<n;i++){g.save();g.rotate(i*tau/n);f(i);g.restore()}}
/*MESHES*/
function render(name,a,e,size){
 let key=[name,a,e,size].join();if(cache.has(key))return cache.get(key);
 let pic=document.createElement('canvas');pic.width=pic.height=size;let ctx=pic.getContext('2d'),im=ctx.createImageData(size,size),buf=new Float32Array(size*size).fill(-1e5),k=size/(name==='Explorer'?195:173)
 function view([x,y,z]){
 y-=name==='Explorer'?86:44;
 let u=x*cos(a)+z*sin(a),d=z*cos(a)-x*sin(a);
 return [size/2+u*k,size/2-(y*cos(e)-d*sin(e))*k,(y*sin(e)+d*cos(e))*k]
 }
 for(let [color,A,B,C] of models[name]){
 let [x,y,z]=view(A),[l,m,n]=view(B),[o,p,q]=view(C);
 let i=l-x,j=m-y,r=n-z,u=o-x,v=p-y,b=q-z,D=i*v-j*u;
 if(Math.abs(D)<.001)continue;
 let nx=j*b-r*v,ny=r*u-i*b,f=.86+.18*(-.5*nx+.68*ny+.55*D)*Math.sign(D)/hypot(nx,ny,D);
 let rgb=color.match(/../g).map(c=>parseInt(c,16)*f);
 for(let Y=Math.max(0,Math.floor(Math.min(y,m,p)));Y<=Math.min(size-1,Math.ceil(Math.max(y,m,p)));Y++)
 for(let X=Math.max(0,Math.floor(Math.min(x,l,o)));X<=Math.min(size-1,Math.ceil(Math.max(x,l,o)));X++){
 let t=((X-x)*v-(Y-y)*u)/D,h=((Y-y)*i-(X-x)*j)/D;
 if(t<-.00001||h<-.00001||t+h>1.00001)continue;
 let idx=Y*size+X,d=z+t*r+h*b;if(d<=buf[idx])continue;buf[idx]=d;
 let off=idx*4;im.data[off]=rgb[0];im.data[off+1]=rgb[1];im.data[off+2]=rgb[2];im.data[off+3]=255
 }
 }
 ctx.putImageData(im,0,0);if(size>=420&&cache.size>16)cache.clear();cache.set(key,pic);return pic
}

let seed=53;function rnd(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
function landscape(t){
 seed=77;g.save();g.scale(w/1400,h/800)
 let grad=g.createLinearGradient(0,0,0,800)
 grad.addColorStop(0,'#a5ccdc');grad.addColorStop(.49,'#fff0d9');grad.addColorStop(.9,'#98c4bd');g.fillStyle=grad;g.fillRect(0,0,1400,800)
 glow(767,212,340,'#fffaeccc');circle(767,212,109,'#fff6d8')
 for(let j=0;j<4;j++){
  let col=['#c1b6ab','#8eaaa9','#547e83','#315961'][j]
  for(let i=0;i<24;i++){
   let x=i*68-50,y=285+j*100+sin(i*.28+j)*60+rnd()*58-135*Math.abs(x-795)/700,r=40+rnd()*70
   if((i+j*3)%7===0){
    let h=40+rnd()*140
    poly(col,x-12,y+30,x-8,y-h,x+13,y-h+5,x+18,y+40)
    poly(col,x-18,y-h+7,x+2,y-h-40,x+20,y-h+7)
    for(let k=0;k<4;k++){g.fillStyle='#ffdfab';g.fillRect(x-4,y-h+17*k+12,3,7)}
   }
   poly(col,x-r,810,x-r*.76,y+20,x-r*.31,y,x+r*.67,y+11,x+r,y+130,x+r,810)
   poly('#102f441c',x-r*.31,y,x+r*.67,y+11,x+r,y+130,x+r,810,x+r*.4,810)
   if(i%6===0)poly('#dcfff885',x,y+5,x+11,y+7,x+22,810,x+7,810)
  }
  let f=g.createLinearGradient(0,200+j*100,0,500+j*100);f.addColorStop(0,'#ffefdf00');f.addColorStop(1,'#ffeedeac');g.fillStyle=f;g.fillRect(0,0,1400,800)
 }
 for(let i=0;i<8;i++){let x=573+i*37,y=238+sin(i*3)*38;poly('#546477',x-9,y-4,x,y,x+10,y-5,x,y+3)}
 g.fillStyle='#698564';g.beginPath();g.moveTo(420,800);g.quadraticCurveTo(1020,500,1650,740);g.lineTo(1600,810);g.fill()
 for(let j=0;j<490;j++){let x=590+rnd()*890,y=644+rnd()*187+((x-1000)/50)**2;poly('#628a7166',x-5,y-10,x,y,x+5,y-18,x+1,y+2,x-1,y);if(j%2===0)circle(x,y-9,1+rnd()*4,j%3?'#fff5dc':'#ffd4ca')}
 poly('#604755',1470,735,1340,517,1302,340,1220,182,1150,144,1220,167,1330,279,1380,85,1411,67,1385,348,1485,548)
 for(let i=0;i<440;i++){
 let x=1000+rnd()*590,y=-74+rnd()*260+(x-1150)*.26,r=12+rnd()*43
 if(x<1120&&y>65)continue
 let col=['#743d49','#ac5446','#d97850','#f3ac68'][i%4];poly(col,x-r,y,x-r*.3,y-r,x+r*.8,y-r*.42,x+r,y+r*.48,x-r*.52,y+r*.72)
 }
 g.restore()
 let creature=false,L=Math.min(w*.61,h*.97),x=w*.706,y=h*.895-L*(creature?.75:.94);
 g.save();g.translate(x,h*.896);g.scale(1,.17);glow(0,0,L*(creature?.36:.24),'#27322ea8');g.restore();
 g.imageSmoothingEnabled=true;
 g.drawImage(render('Explorer',-.24,creature?.18:.055,1000),x-L/2,y,L,L);
 if(settings.fx)for(let i=0;i<50;i++)circle((rnd()*w+t*9)%w,(rnd()*h+t*13)%h,1+rnd()*2,'#fffac3bf')
}
let cursorFree=false;let yaw=0,pitch=.13,first=false,walk=0,walking=false;
function cameraLock(){cursorFree=false;if(state==='fight'&&document.pointerLockElement!==c)try{c.requestPointerLock()?.catch(()=>{})}catch{}}
document.addEventListener('pointerlockchange',()=>{if(!cursorFree&&!document.pointerLockElement&&state==='fight')toggle()})
document.addEventListener('mousemove',e=>{if(state==='fight'&&(document.pointerLockElement===c||e.buttons&2)){yaw+=e.movementX*.003;pitch=Math.max(-.36,Math.min(.46,pitch+e.movementY*.002))}})
c.oncontextmenu=e=>e.preventDefault()
const screen3=document.createElement('canvas'),ctx3=screen3.getContext('2d')
let W,H,F,pixels,depth,frame,cx,cy,cz,ca,sa,cp,sp,terrain=[];
function shell(x,y,rows,n,colors,rough=.09){
 let prev,off=rnd()*tau
 for(let j=0;j<rows.length;j++){
 let [z,r,d,dx=0,dy=0]=rows[j],ring=[]
 for(let i=0;i<n;i++){
 let a=off+tau*(i+.22*(j%2))/n,k=1+(rnd()-.5)*rough*2
 ring.push([x+dx+cos(a)*r*k,y+dy+sin(a)*d*k,z+(rnd()-.5)*rough*r])
 }
 if(prev)for(let i=0;i<n;i++){
 let b=(i+1)%n,c=colors[Math.min(j-1,colors.length-1)]
 terrain.push([c,prev[i],prev[b],ring[i]],[c,ring[i],prev[b],ring[b]])
 }
 prev=ring
 }
}
function bloom(x,y,z,r,c){
 shell(x,y,[[z-r*.51,.4,.4],[z-r*.22,r*.95,r*.79],[z+r*.19,r,r*.81],[z+r*.58,r*.42,r*.46],[z+r*.64,.1,.1]],7,c,.18)
}
function branch(a,b,r,s,col){
 let x=b[0]-a[0],y=b[1]-a[1],z=b[2]-a[2],d=hypot(x,y,z)||1,l=hypot(x,y)||1
 let u=x||y?-y/l:1,v=x||y?x/l:0
 function pt(p,R,i){let A=i*tau/6,t=R*cos(A),h=R*sin(A);return [p[0]+u*t-v*z*h/d,p[1]+v*t+u*z*h/d,p[2]+l*h/d]}
 for(let i=0;i<6;i++)terrain.push([col,pt(a,r,i),pt(a,r,i+1),pt(b,s,i)],[col,pt(b,s,i),pt(a,r,i+1),pt(b,s,i+1)])
}
function arch(x,y,a,r,h,w,portal){
 let axis=(t,z)=>[x-sin(a)*t,y+cos(a)*t,z],stone=portal?'fff3c8':'b9b69e',rim=portal?'ffda82':'91a48a'
 for(let side of [-1,1]){
 let p=axis(side*r,h)
 branch(axis(side*(r+3),-4),p,w*1.6,w,stone)
 branch(axis(side*r,h-4),p,w*1.35,w*1.3,rim)
 }
 for(let i=0;i<18;i++){
 let f=j=>axis(r*cos(j*Math.PI/18),h+r*sin(j*Math.PI/18))
 branch(f(i),f(i+1),w,w,stone)
 if(!portal&&i%3===0){let [px,py,pz]=f(i);bloom(px,py,pz+w,w*1.4,['537965','719770','a4bf76'])}
 }
 if(portal){
 for(let i=0;i<24;i++){
 let p=j=>axis(r*.83*cos(j*tau/24),h+r*.83*sin(j*tau/24))
 branch(p(i),p(i+1),.85,.85,'fffaca')
 }
 let top=axis(0,h+r+14),bot=axis(0,h+r+1),mid=axis(0,h+r+7)
 branch(bot,mid,.1,4,'e5ab4b');branch(mid,top,4,.1,'fff1aa')
 }
}
function group(begin,x,y,rad){
 let id={x,y,rad};
 for(let i=begin;i<terrain.length;i++)terrain[i].group=id
}
function grove(level){
 seed=135+level*377
 const leaf=[['617e78','779e83','a3c783','bfd696'],['a9685b','d98756','ecb865','ffe6a3'],['6f8795','95b7ae','c0d0b1','dce7cf'],['4c8885','5fbba2','9bdec1','caf1cf'],['96688b','c887aa','eca7b8','ffd0cb']][level-1],pink=['b27589','da96a4','f6b8bf','ffdad0']
 for(let i=0;i<64;i++){
 let a=i*2.4,r=2050+rnd()*1300,x=cos(a)*r,y=sin(a)*r,h=230+rnd()*800+(r-2050)*.26,R=330+rnd()*360,lean=sin(i*48)*.35*R
 shell(x,y,[[-430,R*.92,R],[h*.29,R*.91,R*.78],[h*.7,R*.72,R*.65,lean],[h*.93,R*.4,R*.44,lean],[h,R*.27,R*.26,lean],[h+12,.1,.1,lean]],8,['5a7784','749092','89a19c','96b39a','abcd93'],.19)
 if(i%4===0){
 let px=x+lean-cos(a)*R*.35,py=y-sin(a)*R*.35
 for(let k=0;k<3;k++){
 let q=(t,z)=>[px-t*sin(a)+cos(a)*(z-h)*.16,py+t*cos(a)+sin(a)*(z-h)*.16,z]
 terrain.push([['9edede','d4f6ed','9bdddf'][k],q(k*6,h*.94),q(k*6,-250),q(k*6+7,-250)],['c0e8e4',q(k*6,h*.94),q(k*6+7,-250),q(k*6+6,h*.94)])
 }
 }
 }
 for(let i=0;i<102;i++){
 let begin=terrain.length,a=i*2.39996,r=110+Math.sqrt((i+.5)/102)*1570,x=r*cos(a),y=r*sin(a),h=5+rnd()*21
 shell(x,y,[[-10,27,28],[-5,23,26],[h*.69,21,19],[h,.5,.5]],7,['657887','8da293','9ebe83'],.23)
 if(i%3!==0){
 let K=1.1+rnd()*1.25,col=i%2?pink:leaf;trees.push({x:x+4*K,y,r:12*K+8})
 let p=[x,y,0],q=[x+9*K,y,33*K],u=[x+5*K,y+7*K,58*K]
 branch(p,q,10*K,6*K,'68535b');branch(q,u,6*K,4*K,'785962')
 for(let j=0;j<5;j++){
 let b=j*2.4+i,rad=j===4?0:K*(20+17*rnd()),xx=u[0]+rad*cos(b),yy=u[1]+rad*sin(b),zz=K*(j===4?91:55+rnd()*21)
 branch(j%2?q:u,[xx,yy,zz],3*K,1*K,'705561')
 bloom(xx,yy,zz,(24+rnd()*15)*K,col)
 }
 }
 if(i%3===2)bloom(x*.94,y*.94,6,9+rnd()*14,leaf);group(begin,x,y,39)
 }
 for(let i=0;i<level+9;i++){
 let a=i*2.4+.55,r=280+i*96
 let begin=terrain.length;arch(r*cos(a),r*sin(a),a,40,52+rnd()*50,8,false);group(begin,r*cos(a),r*sin(a),68)
 }
 for(let i=0;i<1800;i++){
 let a=rnd()*tau,r=Math.sqrt(rnd())*1610,x=r*cos(a),y=r*sin(a),k=1.1+rnd()*1.6
 for(let j=0;j<3;j++){
 let b=a+j*2.1,X=cos(b)*k,Y=sin(b)*k
 terrain.push([['87ae68','bad379','79ab73'][j],[x-Y,y+X,0],[x+Y,y-X,0],[x+X*3,y+Y*3,3*k]])
 }
 if(i%3===0)for(let j=0;j<5;j++){
 let p=b=>[x+cos(b)*2*k,y+sin(b)*2*k,k*4]
 terrain.push([['fff9d8','ffbd9d','fcf5ee','f0a2b3'][i%4],[x,y,2.7*k],p(j*1.256),p(j*1.256+1.16)])
 }
 }
}
function rebuild(){
 trees=[];terrain=[];grove(theme);clamp(hero);clamp(gate,58);for(let o of loot)clamp(o,12);paintField(theme);chunkScene()
}
const meadow=new Uint32Array(1024*1024)
function paintField(level){
 let [red,green,blue]=[[151,189,119],[205,164,101],[145,176,158],[112,184,154],[177,132,154]][level-1]
 let waves=Array.from({length:4096},(_,i)=>sin(i*.042))
 for(let i=0;i<1024;i++)for(let j=0;j<1024;j++){
 let x=i-512,y=j-512,d=x*x+y*y
 if(d>261000)continue
 let t=waves[i+450]*waves[j+180]*7+waves[(i+j)>>1]*6+waves[i+2*j]*3+waves[(i+2*j)>>3]*8+(rnd()-.5)*9
 let path=Math.max(0,1-Math.abs(Math.sqrt(d)+waves[i>>1]*15+waves[j>>2]*31-316)/42)
 let e=t-16*(d/246000)**3
 meadow[i*1024+j]=0xff000000|(red+e+path*36)|((green+e+path*3)<<8)|((blue+e+path*26)<<16)
 }
}

let chunks=[]
function chunkScene(){
 let cells=new Map
 for(let tri of terrain){
 let [x,y,z]=tri[1],X=Math.floor(x/145)*145+72,Y=Math.floor(y/145)*145+72,k=tri.group||X+','+Y
 if(!cells.has(k))cells.set(k,{x:X,y:Y,obj:tri.group,faces:[],far:hypot(X,Y)>1810})
 cells.get(k).faces.push(tri)
 }
 chunks=[...cells.values()]
}
function viewSpace([x,y,z]){
 x-=cx;y-=cy;z-=cz;
 let d=x*ca+y*sa;return [y*ca-x*sa,-z*cp-d*sp,d*cp-z*sp]
}
function fillTri(A,B,C,color){
 let z=1/A[2],v=1/B[2],q=1/C[2],x=W*.5+F*A[0]*z,y=H*.5+F*A[1]*z,
 l=W*.5+F*B[0]*v,m=H*.5+F*B[1]*v,o=W*.5+F*C[0]*q,p=H*.5+F*C[1]*q
 let left=Math.max(0,Math.ceil(Math.min(x,l,o))),right=Math.min(W-1,Math.floor(Math.max(x,l,o))),top=Math.max(0,Math.ceil(Math.min(y,m,p))),bottom=Math.min(H-1,Math.floor(Math.max(y,m,p)))
 if(right<left||top>bottom)return
 let i=l-x,j=m-y,u=o-x,b=p-y,D=i*b-j*u;if(Math.abs(D)<.001)return
 let dt=b/D,dh=-j/D;
 for(let Y=top;Y<=bottom;Y++){
 let t=((left-x)*b-(Y-y)*u)/D,k=((Y-y)*i-(left-x)*j)/D,idx=Y*W+left
 for(let X=left;X<=right;X++,idx++,t+=dt,k+=dh){
 if(t<-.00001||k<-.00001||k+t>1.00001)continue
 let d=z+(v-z)*t+(q-z)*k;if(d>depth[idx]){depth[idx]=d;pixels[idx]=color}
 }}
}
function face([col,a,b,c],transform){
 if(transform){a=transform(a);b=transform(b);c=transform(c)}
 let A=viewSpace(a),B=viewSpace(b),C=viewSpace(c);
 if(Math.max(A[2],B[2],C[2])<1)return
 if(Math.min(A[2],B[2],C[2])>1){
 let x=W*.5/F,y=H*.5/F;
 if(A[0]>x*A[2]&&B[0]>x*B[2]&&C[0]>x*C[2]||A[0]<-x*A[2]&&B[0]<-x*B[2]&&C[0]<-x*C[2])return
 }
 let i=b[0]-a[0],j=b[1]-a[1],k=b[2]-a[2],u=c[0]-a[0],v=c[1]-a[1],r=c[2]-a[2],X=j*r-k*v,Y=k*u-i*r,Z=i*v-j*u
 let f=.84+.15*(.35*X-.48*Y+.8*Z)/(hypot(X,Y,Z)||1),fog=Math.max(0,Math.min(.86,((A[2]+B[2]+C[2])/3-170)/2250)),rgb=parseInt(col,16)
 let color=0xff000000|((rgb>>16)*f*(1-fog)+226*fog)|((((rgb>>8)&255)*f*(1-fog)+224*fog)<<8)|(((rgb&255)*f*(1-fog)+239*fog)<<16)
 if(Math.min(A[2],B[2],C[2])>=1)return fillTri(A,B,C,color)
 let poly=[],last=C;for(let P of [A,B,C]){
 if((last[2]<1)!=(P[2]<1)){let t=(1-last[2])/(P[2]-last[2]);poly.push([last[0]+t*(P[0]-last[0]),last[1]+t*(P[1]-last[1]),1])}
 if(P[2]>=1)poly.push(P);last=P
 }
 for(let n=2;n<poly.length;n++)fillTri(poly[0],poly[n-1],poly[n],color)
}
function model(u,player,t){
 let [vx,vy,vz]=viewSpace([u.x,u.y,14]);if(vz<-22||Math.abs(vx)>vz*W/(F*2)+28)return
 let a=u.a,co=cos(a),si=sin(a),scale=player?.235:u.boss?.31:.24,step=player?stride*sin(walk):sin(t*(u.kind==="Crab"?8:12)+u.turn*2)
 let liftPhase=skillTime>0?sin(Math.PI*skillTime/({throw:.46,seed:.66,cone:.55,loot:.32}[pose]||1)):0
 let recoil=Math.max(0,(hit-.53)*4),breath=sin(t*2.7),flap=sin(t*10)
 let arm=0;function local([x,z,y]){
 if(player){
 if(z>68){
 let lean=stride*.056+sprint*.115+recoil*(-.13)+(pose==='loot'?.30:pose==='cone'?.12:0)*liftPhase
 x+=(z-68)*(.058*strafe+.017*step);let twist=.09*step+(slash>0?.46*sin((1-slash/.27)*Math.PI*1.35):0);let tx=x*cos(twist)-y*sin(twist);y=x*sin(twist)+y*cos(twist);x=tx;
 y+=(z-68)*lean;z+=breath*.86*Math.min(1,(z-68)/45)-Math.abs(lean)*5
 if(z>125&&y<0)x+=sin(t*2.8+z*.035)*.72
 }
 if(arm){
 let progress=slash>0&&arm>0?1-slash/.27:0,lift=sin(progress*progress*(3-2*progress)*Math.PI),a=lift*1.14-step*arm*(.34+.24*sprint)+(arm<0?liftPhase*(pose==="seed"?2.12:pose==="throw"?1.65:1.25):pose==="cone"?liftPhase*.87:0)+.03*breath
 let dy=y,dz=z-112;y=dy*cos(a)-dz*sin(a);z=112+dy*sin(a)+dz*cos(a)
 let b=lift*(1.15-progress*2.7),dx=x-16*arm
 x=16*arm+dx*cos(b)+y*sin(b);y=y*cos(b)-dx*sin(b)
 }else if(z<66){
 let angle=step*Math.sign(x)*(.36+.21*sprint),d=z-65;z=65+d*cos(angle)+y*sin(angle);y=y*cos(angle)-d*sin(angle)
 }else if(z>79&&z<111&&x>20&&y<-17)x+=sin(3*t+(111-z)*.08)*(111-z)*.085
 }else if(u.kind==="Moth"){z+=flap*Math.max(0,Math.abs(x)-18)*.47+sin(t*4)*7}else {if(z<24)y+=Math.sign(x)*step*(24-z)*.45;z+=Math.abs(step)*2; y-=Math.max(0,u.flash)*58; if(u.kind==="Crab")z+=Math.max(0,Math.abs(x)-29)*.14*sin(t*5+x*.02)}
 return [u.x+(y*co-x*si)*scale,u.y+(y*si+x*co)*scale,z*scale+(player?(stride*(1-cos(walk*2))*(.36+.32*sprint)):Math.abs(step)*.65)]
 }
 let body=models[player?'Explorer':u.kind||'Warden']
 for(let ti=0;ti<body.length;ti++){arm=player?(ti>=388&&ti<924?-1:ti>=1284&&ti<1820?1:ti>=6450&&ti<6926?-1:ti>=7434&&ti<7910?1:ti>=16690&&ti<16978?1:0):0;face(body[ti],local)}
 }
function shade(x,y,r,alpha){
 let [u,v,z]=viewSpace([x,y,.1]);if(z<5)return
 let l=W/2+u*F/z,b=H/2+v*F/z,rx=r*F/z,ry=rx*Math.min(.8,cz/z)
 for(let j=Math.max(0,Math.floor(b-ry));j<Math.min(H,b+ry);j++)for(let i=Math.max(0,Math.floor(l-rx));i<Math.min(W,l+rx);i++){
 let f=1-((j-b)/ry)**2-((i-l)/rx)**2;if(f<=0)continue;
 let n=j*W+i,c=pixels[n],m=1-alpha*f*f;
 pixels[n]=0xff000000|((c&255)*m)|(((c>>8&255)*m)<<8)|(((c>>16&255)*(.44+.56*m))<<16)
 }
}
function draw(t){
 if(state==='title'){landscape(t);return}
 let width=Math.round(Math.min(920,w*.93)),height=Math.round(width*h/w)
 if(W!==width||H!==height){W=screen3.width=width;H=screen3.height=height;frame=ctx3.createImageData(W,H);pixels=new Uint32Array(frame.data.buffer);depth=new Float32Array(W*H)}
 F=H*.91;ca=cos(yaw);sa=sin(yaw);cp=cos(pitch);sp=sin(pitch)
 let back=first?0:87,side=first?0:18;
 let full=back;
 if(!first)for(let b of trees){
 let dx=b.x-hero.x,dy=b.y-hero.y,r=b.r-1,A=-(dx*ca+dy*sa),B=dy*ca-dx*sa
 let t=(A*87+B*18)/(87*87+18*18),perp=dx*dx+dy*dy-t*t*(87*87+18*18)
 if(t>0&&perp<r*r){let length=Math.max(0,87*t-Math.sqrt(r*r-perp)-3);back=Math.min(back,length)}
 }
 side*=first?0:back/87;
 cx=hero.x-back*ca-side*sa;cy=hero.y-back*sa+side*ca;cz=first?33:33+14*back/87
 for(let j=0,n=0;j<H;j++){
 let dy=((j-H/2)/F*cp+sp),d=cz/dy,k=Math.min(1,Math.max(0,.95+dy*1.6)),sky=0xff000000|(146+k*105)|((200+k*35)<<8)|((226-k*4)<<16)
 let fwd=d*(cp-(j-H/2)/F*sp)
 for(let i=0;i<W;i++,n++){
 pixels[n]=sky;depth[n]=0;if(d<=0||d>4200)continue
 let l=(i-W/2)*d/F,x=cx+ca*fwd-sa*l,y=cy+sa*fwd+ca*l
 if(x*x+y*y>2839225)continue
 let tx=x*.302+512,ty=y*.302+512,ii=tx|0,jj=ty|0,idx=ii*1024+jj,U=tx-ii,V=ty-jj;
 let base=meadow[idx],p0=base&255,p1=meadow[idx+1]&255,p2=meadow[idx+1024]&255,p3=meadow[idx+1025]&255
 let diff=Math.round((p1-p0)*V*(1-U)+((p2-p0)*(1-V)+(p3-p0)*V)*U)+(((Math.floor(x*1.5)*221^Math.floor(y*1.5)*653)&3)-1)
 pixels[n]=base+diff*65793;depth[n]=1/d
 }}
 for(let b of trees)if(hypot(b.x-hero.x,b.y-hero.y)<580)shade(b.x+9,b.y-5,b.r*2.7,.32);if(!first)shade(hero.x,hero.y,16,.39)
 for(let u of foes)shade(u.x,u.y,15,.35)
 for(let o of loot)shade(o.x,o.y,8,.27)
 for(let cell of chunks){
 let a=cell.x-cx,b=cell.y-cy,z=a*ca+b*sa,side=b*ca-a*sa;
 if(!cell.far&&(z< -205||Math.abs(side)>Math.max(0,z)*W/F*.68+300))continue
 for(let tri of cell.faces){
 face(tri)
 }}
 for(let o of loot){
 let n=4+o.type%3*2,r=4+Math.floor(o.type/3),p=i=>[o.x+r*cos(i*tau/n+t),o.y+r*sin(i*tau/n+t),8+sin(t*3)]
 for(let i=0;i<n;i++){face([gems[o.type],p(i),p(i+1),[o.x,o.y,16+sin(t*3)]]);face([gems[o.type],p(i+1),p(i),[o.x,o.y,1]])}
}
 if(slash>0){
 let q=1-slash/.27
 for(let i=0;i<18;i++){
 let P=(j,r)=>{let a=slashDir-1.19+2.38*(j/18*.6+.4*q);return [hero.x+r*cos(a),hero.y+r*sin(a),17+3*sin(a-slashDir)]}
 let R=range()*.71+12*sin(q*Math.PI),K=R-(1+i*.36)*(1-q)
 face(['ffda7c',P(i,K),P(i,R),P(i+1,R)]);face(['fff7d9',P(i,K),P(i+1,R),P(i+1,K)])
 }
 }
 for(let u of foes)model(u,false,t)
 if(!first&&back>31)model(hero,true,t)
 for(let b of shots){
 let pt=a=>[b.x+10*cos(a+t*25),b.y+10*sin(a+t*25),17+3*sin(a)]
 for(let i=0;i<7;i++)face(['56e9ff',pt(i*.45),pt(i*.45+.45),[b.x,b.y,16]])
 }
 if(pulse>4.65)for(let i=0;i<50;i++){
 let pt=(a,r)=>[hero.x+cos(coneAim-.7854+a*1.5708/50)*r,hero.y+sin(coneAim-.7854+a*1.5708/50)*r,5],r=(5-pulse)*455
 face(['df9aff',pt(i,r),pt(i+1,r),pt(i,r+5)])
 }
 if(mark){
 let u=mark.target,pt=i=>[u.x+cos(i*tau/8+t*4)*6,u.y+sin(i*tau/8+t*4)*6,36]
 for(let j=0;j<8;j++){face(['ff669e',pt(j),pt(j+1),[u.x,u.y,46]]);face(['d73b6c',pt(j+1),pt(j),[u.x,u.y,29]])}
 }
 if(blast)for(let i=0;i<60;i++){
 let P=(j,r)=>[blast.x+r*cos(j*tau/60),blast.y+r*sin(j*tau/60),7],r=120*(1-blast.t/.42)
 face(['ff6b97',P(i,r),P(i+1,r),P(i,r+9)])
 }
 g.imageSmoothingEnabled=true;ctx3.putImageData(frame,0,0);g.drawImage(screen3,0,0,w,h);
 let edge=g.createRadialGradient(w/2,h*.45,h*.27,w/2,h*.45,w*.66);edge.addColorStop(0,'#19364800');edge.addColorStop(1,'#11264257');g.fillStyle=edge;g.fillRect(0,0,w,h)
 if(first){
 g.save();g.translate(w*.82,h*.92);g.scale(h/700,h/700);g.rotate(.39+(slash>0?(1-slash/.27)*2-1:0)+.03*sin(walk))
 poly('#96bac9',-17,0,-12,-173,10,-243,17,-20,11,0);poly('#fff1bd',-17,0,-12,-173,10,-243,1,-166,-9,0);
 poly('#e7af52',-53,-17,-24,-8,0,-13,28,-7,51,-19,42,3,7,9,-38,3)
 poly('#744641',-11,4,12,4,13,134,-12,134);g.restore()
 }
 
 let [ex,ey,ez]=viewSpace([gate.x,gate.y,72])
 if(unlocked&&ez>0){
 let xx=w/2+ex*h*.91/ez,yy=h/2+ey*h*.91/ez;
 glow(xx,yy,41,'#fff2adad');poly('#fff9dc',xx,yy-9,xx+5,yy,xx,yy+9,xx-5,yy)
 }

 let light=g.createLinearGradient(0,0,w*.5,h);light.addColorStop(0,'#fff2dc28');light.addColorStop(.55,'#ffeed709');light.addColorStop(1,'#6a5a9211');g.fillStyle=light;g.fillRect(0,0,w,h)
 if(settings.fx){
 for(let i=0;i<32;i++){let x=((i*.618+sin(t*.3+i)*.04-yaw/tau)%1+1)%1*w,y=(i*.417+t*.045)%1*h;
 let r=1+(i%4)*.68;poly(i%3?'#fff6d8ad':'#ffd6dcdd',x-r,y,x,y-r,x+r*1.5,y-1,x,y+r*.5)}
 }
for(let q of dust){let [x,y,z]=viewSpace([q.x,q.y,13]);if(z>5)circle(w/2+x*F*w/W/z,h/2+y*F*h/H/z,2,gold)}
 if(hit>.56){g.fillStyle='#ff194528';g.fillRect(0,0,w,h)}
 let cross=h*.5+F*h/H*(Math.tan((first?.1:.15)-pitch))
 circle(w*.5,cross,5,'#233026',3);circle(w*.5,cross,5,'#fffae8',1.6)
 let rx=w-76,ry=h-80;circle(rx,ry,54,'#243144b0');circle(rx,ry,54,'#ffe5ae',1);poly('#fff',rx,ry-6,rx-4,ry+5,rx+4,ry+5)
 let gx=gate.x-hero.x,gy=gate.y-hero.y,dk=Math.min(.024,47/(hypot(gx,gy)||1)),ax=rx+(gy*ca-gx*sa)*dk,ay=ry-(gx*ca+gy*sa)*dk;

 for(let o of loot){let x=o.x-hero.x,y=o.y-hero.y;let k=Math.min(.024,48/(hypot(x,y)||1));circle(rx+(y*ca-x*sa)*k,ry-(x*ca+y*sa)*k,1.8,'#'+gems[o.type])}
 for(let u of foes){let x=u.x-hero.x,y=u.y-hero.y,k=Math.min(.024,48/(hypot(x,y)||1));circle(rx+(y*ca-x*sa)*k,ry-(x*ca+y*sa)*k,3.6,u.boss?'#ffd561':'#ff716d')}
 if(unlocked){poly('#ffffff',ax-6,ay,ax,ay-7,ax+6,ay,ax,ay+7);circle(ax,ay,2,'#294139')}
}


function loop(ms){let previous=clock;clock=ms;if(state==='fight'){let left=Math.min(.25,Math.max(0,(ms-previous)/1000));while(left>0&&state==='fight'){update(Math.min(.033,left));left-=.033}}if(state==='fight'||state==='title'||!previous)draw(state==="fight"?elapsed:ms/1000);requestAnimationFrame(loop)}
g=c.getContext('2d');reset();show('title');requestAnimationFrame(loop)

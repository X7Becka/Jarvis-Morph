/* GrokEyes expression contours, from grokEyesExpressionData.inc
MIT License

Copyright (c) 2026 grokEyes contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.


Third-party notices
===================

Expression data, shape face parameters, state pools/cadences and projection /
spring references: https://github.com/nasawz/GrokBot

BSD 3-Clause License

Copyright (c) 2026, nasawz
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

Additional animation reference: https://github.com/zhulin025/LaoA-GrokBot

MIT License

Copyright (c) 2026 老A玩AI

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
(()=>{
const contours=[[136,52,141,53,145,55,147,59,149,63,152,67,153,72,155,76,157,80,158,85,156,89,153,93,148,94,144,93,140,90,137,86,136,82,134,77,132,73,130,69,128,65,126,60,128,56,131,53],[182,43,186,44,190,47,193,50,195,54,197,58,199,62,201,65,202,70,204,74,204,78,203,82,200,84,195,82,192,80,190,76,188,72,187,68,185,64,183,60,181,56,179,52,178,48,178,44],[92,131,98,131,103,135,105,140,106,146,107,152,108,158,110,164,111,170,112,176,112,182,108,187,102,188,96,187,91,184,88,179,87,173,85,167,84,161,83,155,82,149,81,143,82,137,86,132],[153,119,159,120,163,124,165,130,167,136,168,141,169,147,170,153,171,159,171,165,169,171,165,175,159,177,153,176,149,172,148,166,147,160,146,154,145,148,143,142,142,136,141,130,143,125,147,120],[111,110,119,112,126,119,129,127,128,137,125,146,123,154,120,163,118,172,116,181,113,190,105,196,96,197,88,194,81,188,77,179,79,170,81,161,83,152,86,143,88,134,91,126,94,117,102,111],[180,121,188,125,193,132,194,141,193,150,191,158,189,167,187,176,184,184,180,192,175,199,168,204,159,207,150,205,146,198,148,189,151,181,154,172,157,164,158,155,160,146,161,137,165,129,171,123],[50,109,57,111,62,114,67,119,70,125,73,131,74,137,74,144,72,150,69,156,65,161,59,164,53,165,46,163,41,160,36,155,33,149,31,143,29,137,30,130,31,124,34,118,38,113,44,110],[120,89,128,90,134,93,140,98,145,103,148,110,149,117,148,125,145,132,141,137,135,142,128,145,121,146,113,145,107,142,101,138,96,132,93,125,92,118,93,110,96,104,100,98,106,93,113,90],[96,105,101,106,107,107,112,108,117,109,123,110,128,111,133,112,138,113,143,114,146,119,145,124,141,127,135,126,130,125,125,124,120,123,114,122,109,121,104,120,99,119,93,117,91,113,92,108],[162,118,167,119,171,120,176,121,181,122,185,123,190,124,194,125,199,126,202,128,203,133,202,137,198,140,194,139,189,138,184,137,180,136,175,135,171,134,166,133,162,132,158,129,157,125,158,121],[86,136,92,137,97,141,100,146,101,152,103,158,104,165,105,171,107,177,108,183,108,189,104,194,98,195,92,194,86,191,83,186,81,180,79,174,78,168,77,161,76,155,75,149,76,143,80,138],[175,142,179,144,179,149,176,153,172,155,167,157,162,159,158,160,153,162,148,163,143,164,138,166,134,166,129,164,129,159,132,155,137,154,142,153,146,151,151,150,156,148,161,147,165,145,170,143],[126,111,130,112,133,114,136,117,137,121,137,125,136,130,136,134,135,138,134,142,131,146,128,148,124,149,119,149,116,147,113,143,112,139,112,135,113,131,114,127,115,122,116,118,118,115,121,112],[180,120,184,121,187,124,188,128,189,132,188,136,187,140,186,144,186,148,184,152,181,155,178,157,174,158,170,157,167,154,166,150,166,146,167,142,168,138,169,134,169,130,171,126,173,123,176,120],[111,78,117,80,122,84,126,88,130,93,134,98,138,103,142,108,146,112,148,118,148,124,144,129,138,131,132,130,127,125,123,120,119,116,115,111,111,106,107,101,103,97,101,91,102,85,106,80],[182,69,188,72,192,76,193,81,193,87,192,93,190,98,188,104,187,109,185,115,183,120,179,124,174,126,168,125,165,120,163,115,165,109,167,104,169,98,170,93,172,87,173,82,175,76,177,71],[70,89,75,91,77,96,77,101,75,106,71,110,68,114,65,118,62,122,59,127,56,131,52,135,47,137,43,134,40,130,40,125,42,120,45,115,48,111,51,106,54,102,57,98,61,94,65,90],[110,99,115,101,118,106,120,111,121,117,123,122,124,127,126,133,128,138,129,144,127,149,123,153,117,154,112,152,109,147,107,142,106,136,104,131,103,125,101,120,100,114,98,109,100,103,104,100],[114,142,120,142,125,144,130,148,134,152,137,157,138,163,138,169,135,175,132,179,127,183,121,185,115,185,109,185,104,183,99,180,95,175,92,170,91,164,91,158,94,152,97,148,102,144,108,142],[181,135,184,135,187,136,189,138,190,141,191,144,191,147,190,150,189,152,187,155,185,157,182,158,179,159,176,159,174,157,172,155,170,152,170,149,170,147,171,144,172,141,174,139,176,137,178,135],[109,84,115,85,120,89,122,95,121,101,120,107,118,114,117,120,116,126,114,132,113,138,108,143,102,145,96,144,91,140,89,134,90,127,91,121,92,115,94,109,95,103,97,97,99,90,103,86],[168,97,174,99,178,103,180,109,179,116,178,122,177,128,175,134,174,140,172,146,170,152,166,156,160,158,154,157,150,153,148,147,150,141,151,135,153,129,154,123,156,116,157,110,158,104,162,99],[53,97,61,101,65,109,67,118,69,127,71,136,74,145,77,154,80,162,84,171,83,180,77,187,68,187,60,183,53,177,49,168,46,160,43,151,40,142,38,133,37,124,36,115,38,106,44,99],[115,79,124,81,132,87,135,96,138,105,141,114,144,124,146,133,149,142,151,152,149,161,142,168,133,171,124,169,116,163,112,154,110,145,107,136,104,126,101,117,99,108,97,98,99,89,106,82],[109,135,116,136,122,139,128,143,132,149,135,155,136,162,135,169,132,176,128,181,122,185,115,187,108,188,101,186,94,184,89,179,84,174,81,167,80,160,81,153,84,147,89,142,95,138,102,136],[186,147,192,147,198,150,202,155,203,162,203,168,201,174,198,180,194,185,190,189,185,193,179,195,173,197,167,196,161,193,157,188,156,182,156,176,158,169,161,164,164,159,169,154,174,151,180,148],[92,137,96,139,99,143,98,147,94,150,90,151,85,152,80,153,75,153,70,154,65,154,60,155,56,155,51,154,49,149,49,145,53,142,58,142,63,141,68,141,72,140,77,139,82,139,87,138],[159,123,164,125,164,130,162,135,157,137,152,138,147,139,141,141,136,142,131,143,126,144,121,145,115,146,111,143,110,138,113,134,118,132,123,131,128,130,133,129,138,127,144,126,149,125,154,123],[89,72,95,74,99,79,100,85,99,92,97,98,96,105,94,111,93,118,92,124,90,130,85,135,78,136,72,133,68,128,67,122,68,115,69,109,70,102,71,96,73,89,74,83,77,77,83,73],[125,105,130,106,135,107,140,108,145,109,150,110,155,111,160,112,164,113,169,115,172,119,171,124,167,126,162,125,157,124,152,123,147,122,142,121,137,120,132,119,127,118,123,116,120,112,121,107],[174,91,178,92,182,95,184,98,185,102,186,106,187,110,187,114,188,119,187,123,185,126,182,129,178,130,174,129,171,126,169,123,168,119,167,115,166,111,166,107,165,102,165,98,167,95,170,92],[212,84,215,86,218,88,219,92,220,95,221,99,222,102,222,106,223,110,223,113,222,117,221,120,218,122,215,121,213,118,212,114,211,111,211,107,210,103,209,100,208,96,208,93,208,89,209,86],[46,110,51,112,53,118,55,123,56,129,57,135,58,141,60,147,62,152,64,158,65,164,62,169,57,170,51,168,48,163,45,158,44,152,42,146,40,141,39,135,38,129,37,123,37,117,40,112],[115,131,120,133,125,137,126,143,124,149,121,153,117,158,113,162,109,167,105,171,101,175,96,179,91,181,85,179,81,175,79,169,81,164,85,159,89,155,93,150,97,146,101,141,105,137,109,133],[121,93,126,95,130,100,130,105,129,111,127,116,126,122,124,127,122,133,121,138,119,144,115,147,109,148,104,146,101,142,100,136,102,131,103,125,105,120,106,114,108,109,109,103,111,98,116,94],[161,84,166,86,170,90,174,94,177,98,180,103,184,107,187,112,190,116,191,121,191,127,188,131,183,133,178,131,174,126,171,122,168,117,165,113,161,109,158,104,154,100,152,95,153,90,156,86],[98,82,104,83,110,86,115,90,118,95,120,101,120,107,119,113,116,118,112,123,107,127,101,129,95,129,89,128,83,125,79,121,76,116,74,110,73,104,75,98,78,93,82,88,87,85,92,83],[163,108,167,108,169,109,172,111,174,114,175,117,175,120,175,123,174,126,172,129,170,131,167,132,164,133,161,133,158,131,156,129,154,127,153,124,152,121,152,118,154,115,155,112,158,110,160,108],[64,118,70,119,74,123,76,129,77,135,78,141,79,147,81,153,82,159,84,165,84,171,81,176,75,178,69,176,65,172,62,167,60,161,59,155,57,149,56,143,55,137,54,131,55,125,58,120],[123,107,129,109,134,113,136,119,137,125,139,131,140,137,141,144,143,150,144,156,142,162,137,166,131,168,125,166,120,162,118,156,117,150,116,144,114,137,113,131,111,125,111,119,113,113,117,109],[119,126,128,128,135,134,138,142,137,151,134,160,132,168,129,177,127,185,124,194,121,202,113,207,104,208,96,205,89,200,85,192,87,183,90,175,92,166,95,158,97,149,100,141,104,133,111,127],[187,133,195,136,200,142,200,151,199,159,198,167,196,176,193,184,190,192,186,199,181,206,174,211,166,214,157,213,153,207,156,199,160,191,163,183,165,175,167,167,168,159,170,150,173,143,179,136],[58,118,65,119,71,122,76,126,80,132,83,138,84,144,85,151,83,158,80,164,76,169,70,172,63,173,57,171,51,168,46,164,42,158,39,152,37,146,37,139,38,133,41,126,46,122,52,118],[133,101,140,102,147,105,152,109,157,115,160,122,160,129,159,136,156,143,152,149,146,153,139,156,132,157,125,156,118,153,112,149,108,143,105,136,104,129,105,122,108,115,113,109,119,105,125,102],[78,85,83,86,88,86,94,87,99,88,104,89,109,89,114,90,119,91,123,94,124,99,121,103,116,104,111,103,106,102,101,102,96,101,91,100,85,99,80,99,75,98,71,96,70,90,73,86],[143,96,148,97,152,98,157,99,162,101,167,102,172,103,177,105,182,106,186,109,187,114,185,119,180,120,175,118,170,117,166,116,161,114,156,113,151,112,146,111,141,109,137,107,135,102,138,97],[113,122,119,124,124,128,126,134,127,141,128,147,129,154,130,160,131,167,132,173,129,179,124,183,118,184,111,182,106,178,104,172,103,165,102,159,101,152,100,146,99,139,99,133,101,127,106,123],[195,128,199,130,199,135,197,139,193,141,189,143,184,144,180,146,175,147,171,148,166,150,162,151,157,152,154,149,153,145,155,141,160,139,164,138,169,137,173,135,177,134,182,132,186,131,191,129],[104,127,109,128,112,130,115,133,116,137,116,141,116,145,115,149,115,153,114,158,112,161,108,164,104,165,100,164,96,162,94,159,92,155,92,151,93,147,93,143,94,138,95,134,97,131,100,128],[161,133,165,134,168,136,171,139,171,144,171,148,170,152,170,156,169,160,168,164,165,167,162,169,158,170,154,170,150,167,148,164,148,160,148,156,149,152,149,148,150,143,151,140,154,136,157,134]];
const feelings='Спокойствие|Подозрение|Радость|Удивление|Грусть|Подмигивание|Раздумье|Злость|Уверенность|Дурачество|Сонливость|Смех|Любопытство|Слёзы|Недоумение|Крутой|Веселье|Восторг|Коварство|Вкусно|Любовь|Шок|Расслабленность|Поцелуй|Смущение'.split('|');
const themes=[
 ['Классика',{}],
 ['Сакура',{bg:'#1d1025',eye:'#ff97c3',lip:'#ffe4f2',accent:'#fa6196',cheeks:2,idle:2,gap:137}],
 ['Янтарь',{bg:'#160e05',eye:'#ffc045',lip:'#fff0af',accent:'#f38022',frame:2,mouth:4,think:1,scale:135}],
 ['Полярная ночь',{bg:'#091635',eye:'#92bbff',lip:'#cdeaff',accent:'#4575ea',frame:1,idle:22,blink:55,drift:60}],
 ['Матча',{bg:'#0a2019',eye:'#bbff83',lip:'#eeffdf',accent:'#65db9c',mouth:3,cheeks:1,idle:12,scale:112}],
 ['Киберпанк',{bg:'#10052a',eye:'#b389ff',lip:'#ff5fbd',accent:'#43f4eb',frame:2,idle:18,listen:1,think:15,drift:12,mouth:4,width:30}]
];
let draft,base,version,defaults,editing=false,busy=false,ack='waiting',latest;
const fields={};
const preview=$('faceCanvas').getContext('2d');
const mode=$('simulation');
function status(){
 const stale=version!==latest?.lookVersion;
 $('applyLook').disabled=busy||!editing||stale;
 $('lookStatus').textContent=busy?'Отправка…':stale?'Оформление изменено в другой вкладке. Нажми «Отменить».':
 editing?'Предпросмотр · есть изменения':ack==='applied'?'✓ Применено на кубике':ack==='pending'?'Сохранено · ждём отрисовки':'Сохранено · ждём связи с экраном';
}
function refresh(){
 for(const [key,f] of Object.entries(fields)){
  f.input.value=key==='blink'&&draft[key]?draft[key]-9:draft[key];
  if(f.out)f.out.textContent=f.format(draft[key]);
 }
 editing=Object.keys(base).some(k=>draft[k]!==base[k]);
 for(const [i,b] of [...$('themes').children].entries()){
   const theme={...defaults,...themes[i][1]};
   b.setAttribute('aria-pressed',String(Object.keys(theme).every(k=>theme[k]===draft[k])));
 }
 status();
}
function reset(){
 if(!latest)return;
 if(latest.themes)listThemes(latest.themes,latest.themes.find(t=>Object.keys(latest.look).every(k=>t.look[k]===latest.look[k]))?.id||'');
 base=latest.look;version=latest.lookVersion;draft={...base};refresh();
}
let favorites=[];
function listThemes(items,selected=$('themeList').value){
 favorites=items;
 $('themeList').replaceChildren(new Option('Мои темы',''),...items.map(t=>new Option(t.name,t.id)));
 $('themeList').value=items.some(t=>t.id===+selected)?selected:'';
 $('themeRemove').hidden=!$('themeList').value;
}
$('themeList').onchange=()=>{
 const item=favorites.find(t=>t.id===+$('themeList').value);
 $('themeRemove').hidden=!item;
 if(item){draft={...item.look};mode.value='idle';refresh()}
};
async function themeAction(remove){
 if(!draft||busy)return;
 const item=favorites.find(t=>t.id===+$('themeList').value);
 const name=remove?item?.name:prompt('Название темы, до 60 символов',item?.name||'')?.trim();
 if(!name)return;
 if(Array.from(name).length>60)return notice('Сократи название до 60 символов.');
 const previous=favorites.find(t=>t.name===name);
 if(remove&&!confirm('Удалить тему «'+name+'» из списка? Экран кубика не изменится.'))return;
 if(!remove&&previous&&!confirm('Обновить тему «'+name+'»?'))return;
 try{
   const r=await api(remove?'delete-theme':'theme',{name,id:previous?.id,look:draft});
   listThemes(r.themes,r.themes.find(t=>t.name===name)?.id||'');
   notice(remove?'Тема удалена':'Тема сохранена на сервере');
 }catch(e){notice(e.message)}
}
$('themeSave').onclick=()=>themeAction(false);
$('themeRemove').onclick=()=>themeAction(true);
window.screenUpdate=fresh=>{
 if(busy)return;
 ack=fresh.screenStatus;
 if(fresh.look){
   listThemes(fresh.themes||[]);
   latest=fresh;defaults=fresh.lookDefault;
   if(!editing&&version!==fresh.lookVersion)reset();
 }
 if(draft)status();
};
function bind(parent,key,title,options,format){
 const label=document.createElement('label');
 const row=document.createElement('span');row.className='spread';row.textContent=title;
 const input=document.createElement(Array.isArray(options)&&!format?'select':'input');
 input.id='face-'+key;label.append(row,input);parent.append(label);
 let out;
 if(format){
   out=document.createElement('output');row.append(out);
   input.type='range';[input.min,input.max,input.step]=options;
 }else if(!options)input.type='color';
 else options.forEach((v,i)=>input.add(new Option(...(Array.isArray(v)?v:[v,i]))));
 fields[key]={input,out,format};
 input.oninput=()=>{
   if(!draft||busy)return;
   draft[key]=options?Number(input.value):input.value;
   if(key==='blink'&&draft[key])draft[key]+=9;
   if(['idle','listen','think','speak'].includes(key))mode.value=key;
   refresh();
 };
}
function group(name,opened=false){
 const d=document.createElement('details');d.className='card';d.open=opened;
 const head=document.createElement('summary');head.textContent=name;d.append(head);
 const grid=document.createElement('div');grid.className='lookPair';d.append(grid);
 $('lookTools').append(d);return grid;
}
for(const [name,theme] of themes){
 const b=document.createElement('button'),strip=document.createElement('i');
 const colors=[theme.bg||'#000',theme.eye||'#00ffff',theme.lip||'#ceffff',theme.accent||'#00ffff'];
 strip.style.background='linear-gradient(105deg,'+colors.map((c,i)=>c+' '+i*25+'% '+(i+1)*25+'%').join(',')+')';
 b.append(strip,name);b.onclick=()=>{if(defaults){listThemes(favorites,'');draft={...defaults,...theme};mode.value='idle';refresh()}};
 $('themes').append(b);
}
for(const [k,n] of Object.entries({bg:'Фон',eye:'Глаза',lip:'Рот',accent:'Детали'}))bind($('palette'),k,n);
const percent=v=>v+'%',px=v=>v+' px',yes=['Нет','Да'];
let g=group('Глаза и движение',true);
bind(g,'scale','Размер',[70,150,1],percent);
bind(g,'gap','Расстояние',[90,160,1],percent);
bind(g,'y','Центр',[80,120,1],px);
bind(g,'blink','Моргание',[0,91,1],v=>v?num(v/10)+' с':'Выкл.');
bind(g,'drift','Взгляд',[['Фиксированный',0],['Часто',12],['Живой',33],['Спокойно',60],['Редко',100]]);
bind(g,'motion','Движение лица',yes);
bind(g,'mirror','Зеркальные глаза',yes);
bind(g,'labels','Подписи состояний',yes);
g=group('Эмоции по состояниям',true);
bind(g,'idle','В покое',[...feelings,'Автосмена']);
bind(g,'listen','Слушает',feelings);
bind(g,'think','Думает',feelings);
bind(g,'speak','Говорит',[...feelings,'По ответу модели']);
g=group('Рот и оформление',true);
bind(g,'mouth','Форма рта',['Без рта','По эмоции','Прямой','Улыбка','Эквалайзер']);
bind(g,'cheeks','Щёки',['Нет','Румянец','Штрихи']);
bind(g,'width','Ширина',[9,36,1],v=>px(2*v+1));
bind(g,'baseline','Положение рта',[168,198,1],px);
bind(g,'thick','Толщина линии',[1,4,1],v=>px(2*v+1));
bind(g,'frame','Рамка',['Нет','Контур','Уголки']);
$('defaultLook').onclick=()=>{if(defaults){listThemes(favorites,'');draft={...defaults};refresh()}};
$('undoLook').onclick=reset;
$('applyLook').onclick=async()=>{
 if(!editing||busy)return;
 const rgb=x=>parseInt(x.slice(1),16)&0xf8fcf8;
 if(rgb(draft.bg)===rgb(draft.eye))return notice('Выбери цвет глаз, отличающийся от фона на экране кубика.');
 busy=true;status();$('lookTools').inert=true;
 try{
   const r=await api('look',{version,look:draft});
   latest={...r,themes:favorites};ack='pending';reset();
 }catch(e){notice(e.message)}
 finally{busy=false;$('lookTools').inert=false;status();poll()}
};
const centers=contours.map(e=>[0,1].map(a=>e.filter((_,i)=>i%2===a).reduce((x,y)=>x+y,0)/24));
let last=0;
function render(t){
 if(page!=='appearance')return;
 requestAnimationFrame(render);
 if(!draft||t-last<32)return;
 last=t;
 const c=preview,d=draft,m=mode.value;
 const e=d[m]===25?(m==='idle'?[0,12,22,8,2][Math.floor(t/3700)%5]:2):d[m];
 const left=centers[2*e],right=centers[2*e+1],cx=(left[0]+right[0])/2,cy=(left[1]+right[1])/2;
 const blink=d.blink?Math.min(1,Math.abs((t%(d.blink*100))-150)/135):1;
 const travel=d.drift?t/(d.drift*50):0;
 const dx=d.drift?Math.sin(travel*2)*4:0,dy=d.motion?2*Math.sin(t/550):0;
 c.setTransform(2,0,0,2,0,0);c.fillStyle=d.bg;c.fillRect(0,0,240,240);
 c.fillStyle=d.eye;
 for(const id of [2*e,2*e+1]){
   const [x,y]=centers[id],points=contours[id];
   c.beginPath();
   for(let i=0;i<points.length;i+=2){
    let u=120+(cx-120)*.2+(x-cx)*d.gap/100+dx+(points[i]-x)*d.scale/100;
    let v=d.y+(cy-120)*.2+y-cy+dy+(points[i+1]-y)*d.scale/100*blink;
    c.lineTo(d.mirror?240-u:u,v);
   }
   c.closePath();c.fill();
 }
 c.fillStyle=c.strokeStyle=d.accent;
 if(d.frame===1){c.beginPath();c.roundRect(4,4,232,232,18);c.stroke()}
 if(d.frame===2)for(const x of [9,230])for(const y of [9,230]){
   c.fillRect(x===9?x:x-20,y,21,1);c.fillRect(x,y===9?y:y-20,1,21);
 }
 for(const x of [54,186]){
   if(d.cheeks===1){c.beginPath();c.ellipse(x,158,11,4,0,0,Math.PI*2);c.fill()}
   if(d.cheeks===2)for(const k of [-6,0,6]){c.beginPath();c.moveTo(x+k-2,162);c.lineTo(x+k+2,154);c.stroke()}
 }
 const jaw=m==='speak'?6+4*Math.sin(t/83)+2*Math.cos(t/45):0;
 const bend=d.mouth===2?0:d.mouth===3?1:[4,7,13].includes(e)?-.65:[6,10,14].includes(e)?0:1;
 c.fillStyle=d.lip;
 if(d.mouth)for(let x=-d.width;x<=d.width;x+=d.mouth===4?5:1){
    const k=1-(x/d.width)**2,h=d.thick;
    if(d.mouth===4){
     const n=h+Math.floor(jaw*(.55+.4*Math.cos(x*.5+t*.016)));
     c.fillRect(120+x,d.baseline-n,2,2*n+1);
    }else{
     const y=d.baseline+Math.round((8*bend-jaw*.4)*k);
     for(const a of [0,Math.round(jaw*k)])c.fillRect(120+x,y-h+a,1,h*2+1);
    }
 }
 if(d.labels&&m!=='idle'){
   c.fillStyle=d.accent;c.textAlign='center';c.font='bold 17px monospace';
   c.fillText(({speak:'SPEAKING',listen:'LISTENING',think:'THINKING'})[m],120,233);
 }
 if(m==='listen'){c.fillStyle='#ffab30';c.beginPath();c.arc(120,18,6,0,Math.PI*2);c.fill()}
}
let running=false;
window.drawScreen=()=>{
 if(running)return;
 running=true;
 requestAnimationFrame(render);
};
document.querySelectorAll('[data-page]').forEach(el=>el.addEventListener('click',()=>{if(page!=='appearance')running=false}));
if(state.look)window.screenUpdate(state);
if(page==='appearance')window.drawScreen();
})();

'use strict';
const $=id=>document.getElementById(id);
const token=location.hash.slice(1)||sessionStorage.jarvis||'';
history.replaceState(null,'','/');
if(token) sessionStorage.jarvis=token;
let state={rows:[],rev:-1}, selected=null, detail=null, view='dialog', timer, dirty=false, page='journal', loading=false;
const esc=x=>String(x??'').replace(/[&<>"']/g,ch=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[ch]));
const num=n=>n==null?'—':Number(n).toLocaleString('ru-RU');
const money=n=>n==null?'—':'$'+n.toFixed(6);
const duration=n=>n==null?'—':n<1000?n+' мс':(n/1000).toFixed(2).replace('.',',')+' с';
const stamp=t=>new Date(t*1000).toLocaleString('ru-RU',{timeZone:'Asia/Novosibirsk',month:'2-digit',day:'2-digit',hour:'2-digit',minute:'2-digit',second:'2-digit'});
const sum=(a,f)=>a.reduce((n,x)=>n+(f(x)||0),0);
function notice(s){$('notice').textContent=s;$('notice').hidden=false;clearTimeout(timer);timer=setTimeout(()=>$('notice').hidden=true,3500)}
async function api(action,body={}){
 const r=await fetch('/api/'+action,{method:'POST',headers:{Authorization:'Bearer '+token,'Content-Type':'application/json'},body:JSON.stringify(body),cache:'no-store',signal:AbortSignal.timeout(6000)});
 if(!r.ok)throw Error(({503:'Кубик недоступен. Проверь Wi-Fi и питание.',412:'Настройки изменились в другой вкладке. Скопируй правки и обнови страницу.',403:'Открой панель через ярлык «Джарвис» на ПК.',409:'Кубик отвечает. Повтори действие через несколько секунд.',400:'Проверь данные и обнови страницу.'})[r.status]||'Запрос не выполнен');
 return r.json();
}
function rows(){
 const q=$('search').value.toLowerCase().trim(),t=$('type').value,p=+$('period').value;
 return state.rows.filter(r=>(!q||[r.text,r.reply,r.trace].some(v=>v?.toLowerCase().includes(q)))&&(!p||r.start>Date.now()/1000-p*86400)&&(!t||(t==='local'?r.local:t==='error'?r.error:!r.local)));
}
function renderList(follow=false){
 const a=rows(),timed=a.filter(r=>r.ms?.total!=null),billed=a.filter(r=>r.cost!=null);
 $('count').textContent=num(a.length);$('avg').textContent=timed.length?duration(Math.round(sum(timed,r=>r.ms.total)/timed.length)):'—';
 $('tokens').textContent=num(sum(a,r=>r.tokens));$('cost').textContent=billed.length?money(sum(billed,r=>r.cost)):'—';
 const next=!follow&&a.some(r=>r.id===selected)?selected:a[0]?.id;
 $('list').innerHTML=a.map(r=>'<button class="entry '+(next===r.id?'on':'')+'" data-id="'+r.id+'"><div class="spread"><time>'+stamp(r.start)+'</time><span class="'+(r.error?'danger':r.local?'muted':'tag')+'">'+(r.error?'Ошибка':r.local?'Команда':'DeepSeek')+'</span></div><strong>'+esc(r.text||'Без текста')+'</strong><span class="cut">'+esc(r.reply||r.error||'—')+'</span></button>').join('')||'<div class="empty">'+(state.rows.length?'Совпадений нет':'Нет записей')+'</div>';
 if(follow)$('list').scrollTop=0;
 if(selected!==next||!detail)choose(next);
}
async function choose(id){
 selected=id;detail=null;
 document.querySelectorAll('.entry').forEach(e=>e.classList.toggle('on',+e.dataset.id===id));
 $('detail').innerHTML='<div class="empty">'+(!id?'Здесь появятся подробности выбранного запроса':'Загрузка…')+'</div>';
 if(!id)return;
 try{const item=await api('detail',{id});if(id===selected){detail=item;renderDetail()}}catch(e){if(id===selected)notice(e.message)}
}
const pre=s=>'<pre>'+esc(s)+'</pre>';
const pair=(label,value)=>'<div class="spread tip"><span>'+label+'</span><b>'+esc(value)+'</b></div>';
function renderDetail(){
 const d=detail;if(!d)return;
 const m=d.ms||{},u=d.usage||{},q=d.request;
 let html='<div class="spread"><small>'+stamp(d.start)+'</small><span class="tag">'+esc(q?state.models[q.model]||q.model:'Команда')+'</span></div>';
 if(q?.reasoning_effort)html+=pair('Глубина рассуждений',q.reasoning_effort.toUpperCase());
 if(d.error)html+='<p class="danger">'+esc(d.error)+'</p>';
 if(view==='dialog'){
  if(d.asr)html+='<p class="tip">'+esc(d.asr)+(d.asrFallback?' · резерв после сбоя '+esc(d.asrFallback):'')+'</p>';
  if(d.recognition)html+='<p class="tip">'+recognitionRows(d.recognition).map(([k,v])=>k+' '+v).join(' · ')+'</p>';
  if(d.audioCache)html+='<p class="tip">Озвучка из кеша служебных фраз</p>';
  html+='<h3>'+(d.typed?'Введено в панели':'Распознано')+'</h3><p class="words">'+esc(d.text||'Речь не распознана')+'</p><div class="speech"><h3>Джарвис</h3><p class="words">'+esc(d.spoken||d.reply||'Нет ответа')+'</p></div><div class="spread"><small>'+esc(d.voice)+'</small><code>'+esc(d.mood)+'</code></div>';
  if(d.stopped)html+='<p class="tip">Остановлено кнопкой кубика. Последняя фраза могла прозвучать частично.</p>';
  if(d.limited)html+='<p class="tip">Достигнут предел длины ответа.</p>';
  if(d.morphs?.length)html+=pair('Превращения',d.morphs.map(esc).join(' → '));
  if(d.directions?.length)html+=pair('Мимика и фон',d.directions.map(esc).join(' · '));
  if(d.segments)html+=pair('Фрагментов звука',d.segments);
  if(d.hardware){
   html+='<details open><summary>Кубик в начале запроса</summary>';
   for(const [k,v] of Object.entries(d.hardware))html+=pair(k,v==null?'нет данных':typeof v==='boolean'?(v?'да':'нет'):String(v));
   if(d.sequence?.length)html+=pair('Глаза',[d.mood,...d.sequence].join(' → '));
   if(d.rejected)html+='<p class="danger">Команда отклонена</p>';
   if(d.action&&Object.keys(d.action).length)html+='<h3>Команда кубику</h3>'+pre(d.action);
   html+='</details>';
  }
  if(d.reply&&d.spoken&&d.spoken!==d.reply)html+='<details><summary>Полный ответ</summary>'+pre(d.reply)+'</details>';
  const phases=[['asr','Распознавание','#62e1c9'],['answer',q?'Ответ модели':'Команда','#a79aff'],['tts','Озвучка','#ffc77e'],['send','Отправка','#7ab7ff']];
  html+='<div class="trace spread"><h2>Время на VPS</h2><b>'+duration(m.total)+'</b></div><div class="bar">'+phases.map(([k,l,c])=>'<i style="background:'+c+';flex:'+(m[k]||0)+'"></i>').join('')+'</div><div class="timing">'+phases.map(([k,l,c])=>'<div class="spread"><span><i class="key" style="background:'+c+'"></i>'+l+'</span><b>'+duration(m[k])+'</b></div>').join('')+'</div><p class="tip">Входящий звук · '+duration(m.input)+'. Время VPS отсчитывается с конца приёма записи до отправки последнего пакета. В колонке распознавания учтено только завершение обработки.</p>';
 }else if(!q){html+='<div class="empty">Команда обработана на VPS без запроса к модели. Trace ID и расхода токенов нет.</div>'}
 else if(view==='prompt'){
  html+=q.messages.map((m,i)=>'<h3>'+(i===0?'Системная инструкция':i===q.messages.length-1?'Текущий вопрос':i===q.messages.length-2&&m.role==='user'?'Данные приложения':m.role==='user'?'Контекст · Пользователь':'Контекст · Джарвис')+'</h3>'+pre(m.content)).join('');
 }else if(view==='usage'){
  html+=pair('Входящие токены',num(u.prompt_tokens))+pair('Из кеша',num(u.prompt_tokens_details?.cached_tokens))+pair('Исходящие токены',num(u.completion_tokens))+pair('Из них на рассуждения',num(u.completion_tokens_details?.reasoning_tokens))+pair('Всего токенов',num(u.total_tokens))+pair('Расчётная стоимость',money(d.cost))+'<p class="tip">Оценка в долларах по <a href="https://commandcode.ai/docs/plans/goat" target="_blank" rel="noreferrer">тарифу Command Code</a> на 16.12.2026 с учётом кеша и пиковых часов. Фактическое списание смотри в Studio.</p>';
 }else{
  html+='<h3>Тело запроса</h3>'+pre(JSON.stringify(q,null,2))+'<h3>Ответ модели</h3>'+pre(d.response)+'<h3>Usage</h3>'+pre(JSON.stringify(d.usage,null,2));
 }
 if(q)html='<div class="spread" style="margin-bottom:14px;flex-wrap:wrap"><div><small>Trace ID</small><br><code>'+esc(d.trace||'Не передан')+'</code></div>'+(d.trace?'<button class="tiny" id="copy">Скопировать</button>':'')+'</div>'+html;
 $('detail').innerHTML=html;
 if($('copy'))$('copy').onclick=async()=>{try{await navigator.clipboard.writeText(d.trace);notice('Trace ID скопирован')}catch{notice('Выдели и скопируй ID вручную')}};
}
const promptLimit=Number($('prompt').dataset.limit);
function countPrompt(){
 const length=Array.from($('prompt').value).length;
 $('promptCount').textContent=num(length)+' / '+num(promptLimit)+' символов'+(length>promptLimit?' · сократи на '+num(length-promptLimit):'');
 $('promptCount').classList.toggle('over',length>promptLimit);
}
$('prompt').addEventListener('input',countPrompt);
let editing=null, draftVersion=null, saving=false;
function editPreset(id,copy=false){
 const item=state.presets.find(x=>x.id===id);
 editing=copy?null:id;
 const active=state.config.preset;
 const choices=state.presets.map(x=>new Option(x.name+(x.id===active?' · активна':''),x.id));
 if(editing===null)choices.push(new Option('Новая предустановка',''));
 $('preset').replaceChildren(...choices);
 $('preset').value=editing??'';
 $('presetName').value=copy?'':item?.name||'';
 $('prompt').value=item?.prompt||'';countPrompt();
 $('removePreset').hidden=editing===null||editing===active;
 $('saveOnly').hidden=editing===active;
 $('save').textContent=editing===active?'Сохранить':'Сохранить и активировать';
 $('presetError').hidden=true;
}
function effortHint(){
 $('effortHint').textContent=({
  off:'Для быстрых голосовых ответов. Рассуждения выключены.',
  low:'Для вопросов с коротким расчётом. Возможна небольшая задержка.',
  high:'Для задач в несколько шагов. Ответ может занять больше времени и токенов.',
  max:'Для сложных задач. Самый большой бюджет токенов и ожидание до 45 секунд.'
 })[$('effort').value]+' Выбор действует для всех моделей и характеров после сохранения.';
}
$('effort').onchange=effortHint;
function settings(id=state.config.preset){

 const c=state.config;
 $('model').textContent=state.models[c.model]+' · '+c.effort.toUpperCase();$('summary').textContent=c.days?'Хранение до '+c.days+' дн. · последние 500 запросов':'Запись выключена';
 $('activePreset').textContent='Сейчас активна «'+state.presets.find(x=>x.id===c.preset).name+'»';
 $('technical').textContent=state.technical||'';
 if(dirty)return;
 draftVersion=c.version;
 editPreset(id);
 $('models').innerHTML=Object.entries(state.models).map(([v,n])=>'<option value="'+esc(v)+'">'+esc(n)+'</option>').join('');
 $('asr').replaceChildren(...Object.entries(state.recognizers).map(([v,n])=>new Option(n,v)));
 $('asr').value=c.asr;
 $('depth').value=c.depth;$('lengthMode').value=c.length;
 $('effort').value=c.effort;effortHint();
 $('models').value=c.model;$('days').value=c.days;
}
let ticket='',posting=false,connection={},sentText='';
const message=$('message'),send=$('send'),receipt=$('receipt');
let demoTicket='',modePending=false;
const morphMode=$('morphMode'),morphPlay=$('morphPlay'),morphStatus=$('morphStatus');
morphMode.onchange=async()=>{
 const before=state.config.morph;
 modePending=true;morphMode.disabled=true;
 try{
  const result=await api('morph',{mode:morphMode.value,before});
  state.config.morph=result.mode;
  notice('Режим превращений сохранён');
 }catch(err){morphMode.value=before;notice(err.message)}
 finally{modePending=false;morphMode.disabled=false}
};
morphPlay.onclick=async()=>{
 if(morphPlay.disabled)return;
 posting=true;composeState();
 try{
  const result=await api('text',{text:'Путешествие глаз'});
  demoTicket=ticket=result.id;sentText='';
  morphStatus.textContent='Жду кубик…';
 }catch(err){morphStatus.textContent=err.message}
 finally{posting=false;composeState()}
};
function composeState(){
 const {online,busy,stage}=connection;
 morphPlay.disabled=posting||!!ticket||busy||!online;
 if(demoTicket&&stage==='playing')morphStatus.textContent='Сказка идёт · для остановки нажми основную кнопку кубика';
 send.disabled=posting||!!ticket||busy||!online||!message.value.trim();
 $('sendState').textContent=posting?'Отправляю…':ticket?(stage==='playing'?'Кубик отвечает…':'Жду кубик…'):busy?'Кубик занят…':online?'Enter — отправить · Shift + Enter — новая строка · Ответ прозвучит на кубике':'Для отправки подключи кубик к Wi-Fi';
}
function showReceipt(s){
 receipt.textContent=s;receipt.hidden=!s;
}
message.oninput=()=>{
 message.style.height='auto';
 message.style.height=Math.min(160,message.scrollHeight+2)+'px';
 composeState();
};
message.onkeydown=e=>{
 if(e.key==='Enter'&&!e.shiftKey&&!e.isComposing){
  e.preventDefault();if(!send.disabled)$('compose').requestSubmit();
 }
};
$('compose').onsubmit=async e=>{
 e.preventDefault();
 if(send.disabled||posting)return;
 posting=true;composeState();showReceipt('');
 const raw=message.value;
 try{
  const result=await api('text',{text:raw.trim()});
  ticket=result.id;sentText=raw;
  if(message.value===raw){message.value='';message.oninput()}
  message.focus();
 }catch(err){showReceipt(err.message)}
 finally{posting=false;composeState()}
};
function syncComposer(data,requested){
 connection=data||{};
 if(ticket&&ticket===requested&&!['queued','playing'].includes(connection.stage)){
  const {stage,reply}=connection;
  if(demoTicket===ticket){
   demoTicket='';
   morphStatus.textContent=stage==='done'?'Готово · можно повторить':stage==='stopped'?'Остановлено':'Проверь связь с кубиком';
   ticket='';composeState();return;
  }
  ticket='';
  if(stage==='stopped')showReceipt('Ответ остановлен на кубике.');
  else if(stage==='done')showReceipt('Кубик · '+reply);
  else{
   showReceipt(stage==='expired'?'Кубик не забрал сообщение. Отправь ещё раз.':'Воспроизведение не подтверждено. Проверь журнал.');
   if(!message.value){message.value=sentText;message.oninput()}
  }
  sentText='';
 }
 composeState();
}
async function poll(){
 if(loading)return;loading=true;
 try{
  const requested=ticket;
  const fresh=await api('state',{rev:state.rev,ticket:requested});
  syncComposer(fresh.typed,requested);
  window.screenUpdate?.(fresh);
  if(fresh.perf)performanceView(fresh.perf,fresh.config||state.config);
  $('warning').hidden=true;
  $('status').className='chip'+(fresh.online?'':' off');$('status').textContent=fresh.online?'Кубик в сети':'Нет сигнала';
  $('live').hidden=!fresh.live;
  if(fresh.live)$('live').textContent=[fresh.live.stage,fresh.live.text,fresh.live.reply?.slice(-250)].filter(Boolean).join(' · ');
  if(fresh.rows){
    if(!modePending){morphMode.value=fresh.config.morph;morphMode.disabled=false}
    const follow=page==='journal'&&view==='dialog'&&selected===state.rows[0]?.id;
    const updated=state.config?.version!==fresh.config.version;
    state=fresh;if(updated)settings();renderList(follow);
  }
 }catch(e){connection={};composeState();$('warning').hidden=false;$('warning').textContent=e.message.includes('ярлык')?e.message:'Связь с панелью потеряна. Открой её снова через ярлык «Джарвис».';$('status').className='chip off';$('status').textContent='Нет связи'}
 finally{loading=false}
}
async function memory(){
 const x=await api('memory');
 $('quota').textContent=x.facts.length+' / 12';$('context').textContent='Пар реплик · '+x.context+' / '+x.depth+' · '+num(x.chars)+' из 60 000 символов';
 $('facts').innerHTML=x.facts.map(f=>'<div class="fact row"><p>'+esc(f.text)+'</p><button data-edit="'+f.id+'">Изменить</button><button class="danger" data-delete="'+f.id+'">Удалить</button></div>').join('')||'<p class="tip">Фактов пока нет. Скажи кубику «Запомни…» или добавь факт здесь.</p>';
 $('facts').onclick=e=>{
  const id=+(e.target.dataset.edit||e.target.dataset.delete),f=x.facts.find(v=>v.id===id);if(!f)return;
  if(e.target.dataset.edit){const text=prompt('Изменить факт',f.text);if(text?.trim())change('fact',{id,before:f.text,text})}
  else if(confirm('Удалить этот факт?'))change('forget',{id,before:f.text});
 };
}
async function change(action,data={}){
 try{
   await api(action,data);

   if(action==='fact')$('newfact').value='';
   if(page==='memory')await memory();
   notice('Готово');await poll();
 }catch(e){notice(e.message)}
}
document.querySelectorAll('[data-page]').forEach(b=>b.onclick=()=>{
 page=b.dataset.page;
 if(page==='appearance')window.drawScreen?.();
 for(const el of document.querySelectorAll('[data-page]')){el.classList.toggle('on',el===b);$(el.dataset.page).hidden=el!==b}
 if(page==='memory')memory().catch(e=>notice(e.message));
});
document.querySelectorAll('[data-view]').forEach(b=>b.onclick=()=>{
 view=b.dataset.view;document.querySelectorAll('[data-view]').forEach(v=>v.classList.toggle('on',b===v));renderDetail();
});
$('list').onclick=e=>{const el=e.target.closest('.entry');if(el)choose(+el.dataset.id)};
for(const id of ['search','type','period'])$(id).oninput=()=>renderList();
for(const id of ['models','depth','lengthMode','effort','asr','days','prompt','presetName'])$(id).oninput=()=>dirty=true;
$('reset').onclick=()=>{if(state.config){$('prompt').value='';countPrompt();dirty=true}};
function selectPreset(id,copy=false){
 if(!state.config)return;
 const old=state.presets.find(x=>x.id===editing);
 const changed=$('presetName').value!==(old?.name||'')||$('prompt').value!==(old?.prompt||'');
 if(!copy&&changed&&!confirm('Отменить несохранённые правки промпта и названия?')){
    $('preset').value=editing??'';return;
 }
 const text=$('prompt').value;
 editPreset(id,copy);
 if(copy){$('prompt').value=text;countPrompt()}
 dirty=true;
 if(editing===null)$('presetName').focus();
}
$('preset').onchange=()=>selectPreset(+$('preset').value||null);
$('createPreset').onclick=()=>selectPreset(null);
$('copyPreset').onclick=()=>selectPreset(editing,true);
$('cancelSettings').onclick=()=>{dirty=false;settings()};
function presetError(text){
 $('presetError').textContent=text;$('presetError').hidden=false;
}
async function saveSettings(activate,remove=false){
 if(!state.config||saving)return;
 const name=$('presetName').value.trim(),prompt=$('prompt').value.trim(),days=+$('days').value;
 if(remove){
    if(!confirm('Удалить предустановку «'+state.presets.find(x=>x.id===editing)?.name+'» вместе с её правками?'))return;
 }else{
    if(Array.from($('prompt').value).length>promptLimit)return presetError('Сократи промпт до '+num(promptLimit)+' символов.');
    if(!name)return presetError('Укажи название предустановки.');
    if(state.presets.some(x=>x.id!==editing&&x.name.toLowerCase()===name.toLowerCase()))return presetError('Это название уже занято.');
    if(days<state.config.days&&!confirm(days?'Сократить срок и удалить устаревшие записи?':'Выключить запись и очистить весь журнал?'))return;
 }
 saving=true;
 const fields=document.querySelectorAll('#settings input,#settings textarea,#settings button,#settings select');
 fields.forEach(x=>x.disabled=true);
 try{
    const data={version:draftVersion,preset:editing};
    if(!remove)Object.assign(data,{activate,name,prompt,days,length:$('lengthMode').value,depth:+$('depth').value,effort:$('effort').value,asr:$('asr').value,model:$('models').value});
    const result=await api(remove?'delete-preset':'settings',data);
    state.config=result.config;state.presets=result.presets;
    if(remove){
       draftVersion=result.config.version;
       editPreset(result.selected);
       dirty=['asr','models','effort','days'].some(id=>$(id).value!==String(result.config[id==='models'?'model':id]));
    }else{
       dirty=false;settings(result.selected);
    }
    notice(remove?'Предустановка удалена':activate?'Настройки сохранены':'Сохранено без активации');
 }catch(e){presetError(e.message)}
 finally{saving=false;fields.forEach(x=>x.disabled=false)}
}
$('save').onclick=()=>saveSettings(true);
$('saveOnly').onclick=()=>saveSettings(false);
$('removePreset').onclick=()=>saveSettings(false,true);
$('purge').onclick=()=>confirm('Безвозвратно удалить все запросы из журнала? Память останется.')&&change('purge');
$('clear').onclick=()=>confirm('Забыть последние реплики? Факты и журнал останутся.')&&change('clear-context');
$('add').onclick=()=>{if($('newfact').value.trim())change('fact',{text:$('newfact').value})};
$('newfact').onkeydown=e=>{if(e.key==='Enter')$('add').click()};
poll();setInterval(()=>{if(!document.hidden)poll()},1100);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)poll()});

const flags={preload:'Загружать GigaAM при запуске службы',pressure:'Выгружать при нехватке памяти',vad:'Убирать тишину по краям (VAD)',early:'Начинать распознавание во время паузы',cache:'Кешировать служебную озвучку',repeat:'Антиповтор последних 20 ответов'};
let perfOptions,perfDraft=false,latestOptions;
function recognitionRows(r){
 return [['Загрузка',r.warm?'Уже в памяти':duration(r.load)],['Распознавание',duration(r.decode)],['Речь',duration(r.speech)],['Тишина',duration(r.silence)],['Убрано',duration(r.trimmed)],['Ранний результат',r.early?'Да':'Нет']];
}
function dirtyPerf(){
 perfDraft=true;$('pSave').disabled=false;
 $('p-early').disabled=!$('p-vad').checked;
 if($('p-early').disabled)$('p-early').checked=false;
}
for(const [k,v] of Object.entries(flags)){
 const row=document.createElement('label'),box=document.createElement('input');
 row.className='perfOption';row.textContent=v;box.type='checkbox';box.id='p-'+k;box.onchange=dirtyPerf;
 row.append(box);$('pFlags').append(row);
}
$('pMinutes').oninput=dirtyPerf;
function populatePerf(){
 if(!latestOptions)return;
 perfOptions=latestOptions;perfDraft=false;
 $('pSave').disabled=true;$('pMinutes').value=perfOptions.minutes;
 for(const k of Object.keys(flags))$('p-'+k).checked=perfOptions[k];
 $('p-early').disabled=!perfOptions.vad;
}
function performanceView(x,c){
 latestOptions=x.options;
 if(!perfDraft&&JSON.stringify(perfOptions)!==JSON.stringify(x.options))populatePerf();
 const active=c?.asr==='giga',loaded=x.pid!=null,mb=v=>v==null?'—':num(v)+' МиБ';
 $('pCpu').textContent=x.cpu==null?'—':num(x.cpu)+' %';
 $('pFree').textContent=mb(x.available);$('pMem').textContent=mb(x.memory);
 $('pLimit').textContent='Лимит '+mb(x.limit);$('pRss').textContent=mb(x.rss);
 $('pState').textContent=x.loaded?'Загружена':loaded?'Загрузка':'Выгружена';
 $('pState').className=loaded?'chip':'tag';
 $('pReason').textContent=!active?'В настройках выбран другой движок.':({
   pressure:'Освобождена память VPS.',manual:'Выгружена вручную. Загрузится при следующем вопросе.',
   timeout:'Время ожидания истекло.',error:'Сбой процесса. Следующий вопрос запустит его заново.',
   ready:'Последняя загрузка заняла '+duration(x.load),loading:'Модель загружается…'
 })[x.state]||'Загрузится при первом вопросе.';
 $('pLoad').disabled=!active||loaded||(x.options.pressure&&x.available<600);
 $('pUnload').disabled=!loaded;
 const t=x.remaining;
 $('perfTimer').textContent=t==null?'—':String(Math.floor(t/60)).padStart(2,'0')+':'+String(t%60).padStart(2,'0');
 $('pProgress').value=(t||0)/(x.options.minutes*60);
 $('perfMetrics').innerHTML=x.last.decode==null?'<p class="tip">Пока нет замеров за этот запуск.</p>':recognitionRows(x.last).map(([k,v])=>'<div class="spread"><span>'+k+'</span><b>'+v+'</b></div>').join('');
 $('pCache').textContent='Фраз в памяти · '+x.cache+' / 48. Повторных воспроизведений · '+x.hits+'.';
 $('pFlush').disabled=!x.cache&&!x.hits;
}
$('pSave').onclick=async()=>{
 if(!perfOptions||!$('pMinutes').reportValidity())return;
 const options={minutes:Number($('pMinutes').value)};
 for(const k of Object.keys(flags))options[k]=$('p-'+k).checked;
 try{
   await api('performance',{options,before:perfOptions});
   latestOptions=options;populatePerf();notice('Настройки производительности сохранены');await poll();
 }catch(e){notice(e.message)}
};
$('pCancel').onclick=populatePerf;
for(const [id,cmd] of Object.entries({pLoad:'load',pUnload:'unload',pFlush:'flush'}))$(id).onclick=()=>change('worker',{cmd});

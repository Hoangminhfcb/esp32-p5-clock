'use strict';
const $=s=>document.querySelector(s),root=$('#events'),status=$('#status'),save=$('#save'),add=$('#new-day');
const csrf=$('meta[name="csrf-token"]').content;
let revision=0,loaded=false,dirty=false;
const today=()=>{const p=Object.fromEntries(new Intl.DateTimeFormat('en-CA',{timeZone:'Asia/Ho_Chi_Minh',year:'numeric',month:'2-digit',day:'2-digit'}).formatToParts(new Date()).map(p=>[p.type,p.value]));return `${p.year}-${p.month}-${p.day}`};
const bytes=text=>new TextEncoder().encode(text.normalize('NFC')).length;
function mark(){dirty=true;status.textContent='Có thay đổi chưa gửi.';status.classList.remove('error')}
function update(){const count=root.children.length;$('#count').textContent=`${count} / 8 ngày`;add.disabled=!loaded||count>=8;$('#empty').hidden=count>0;save.disabled=!loaded}
function addMessage(card,text=''){
 const list=card.querySelector('.message-list');if(list.children.length>=4)return;
 const row=document.createElement('div');row.className='message-row';
 const label=document.createElement('label');label.className='message-label';label.append('Lời chúc '+(list.children.length+1));
 const input=document.createElement('textarea');input.rows=2;input.placeholder='Chúc mừng Giáng sinh!';input.value=text;
 const counter=document.createElement('span');counter.className='message-count';
 const recount=()=>{input.value=input.value.replace(/\r?\n/g,' ');counter.textContent=`${bytes(input.value)} / 191 byte`;counter.classList.toggle('over',bytes(input.value)>191)};
 input.addEventListener('input',()=>{recount();mark()});recount();label.append(input,counter);
 const remove=document.createElement('button');remove.type='button';remove.className='ghost danger';remove.textContent='×';remove.setAttribute('aria-label','Xóa lời chúc');
 remove.addEventListener('click',()=>{if(list.children.length===1){input.value='';recount()}else row.remove();card.querySelector('.add-message').disabled=false;mark()});
 row.append(label,remove);list.append(row);card.querySelector('.add-message').disabled=list.children.length>=4;
}
function addEvent(event={date:today(),messages:[''],duration_s:10}){
 if(root.children.length>=8)return;
 const card=$('#event-template').content.firstElementChild.cloneNode(true);
 const day=card.querySelector('.day');day.value=event.date;
 const state=()=>{card.querySelector('.date-state').textContent=day.value<today()?'Đã qua ngày':day.value===today()?'Hôm nay':'Sắp đến'};state();
 day.addEventListener('change',()=>{state();mark()});card.querySelector('.duration').value=String(event.duration_s);
 card.querySelector('.duration').addEventListener('change',mark);
 card.querySelector('.remove-day').addEventListener('click',()=>{card.remove();mark();update()});
 card.querySelector('.add-message').addEventListener('click',()=>{addMessage(card);mark()});
 for(const text of event.messages)addMessage(card,text);
 root.append(card);update();
}
function read(){return [...root.children].map(card=>({date:card.querySelector('.day').value,duration_s:Number(card.querySelector('.duration').value),messages:[...card.querySelectorAll('textarea')].map(input=>input.value.trim().normalize('NFC'))}))}
function broker(connected){$('#broker').textContent=connected?'Broker đã kết nối':'Broker đang kết nối lại'}
async function load(){
 try{const r=await fetch('/api/schedule',{cache:'no-store'});if(r.status===401){location.href='/login';return}if(!r.ok)throw new Error('Không tải được lịch. Tải lại trang để thử lại.');
 const data=await r.json();revision=data.revision;root.replaceChildren();loaded=true;for(const event of data.events)addEvent(event);broker(data.broker_connected);dirty=false;status.textContent='Lịch đã được lưu trên server.';update();
 }catch(error){status.textContent=error.message;status.classList.add('error')}
}
add.addEventListener('click',()=>{addEvent();mark()});
save.addEventListener('click',async()=>{
 const events=read();
 if(events.some(e=>!e.date||e.messages.some(text=>!text||bytes(text)>191))){status.textContent='Chọn ngày và điền lời chúc; mỗi lời tối đa 191 byte.';status.classList.add('error');return}
 if(new Set(events.map(e=>e.date)).size!==events.length){status.textContent='Các ngày không được trùng nhau.';status.classList.add('error');return}
 save.disabled=true;status.textContent='Đang lưu lịch…';status.classList.remove('error');
 try{const r=await fetch('/api/schedule',{method:'PUT',headers:{'Content-Type':'application/json','X-CSRF-Token':csrf},body:JSON.stringify({revision,events})});const data=await r.json();if(!r.ok)throw new Error(data.error||'Chưa lưu được lịch.');
 revision=data.revision;dirty=false;broker(data.broker_connected);status.textContent=data.broker_connected?'Đã lưu. Lịch đang được gửi qua MQTT.':'Đã lưu. Server sẽ gửi lại khi broker kết nối.';
 }catch(error){status.textContent=error.message;status.classList.add('error')}
 finally{save.disabled=!loaded}
});
add.disabled=true;load();

$('#device-settings').addEventListener('click',async()=>{
 const out=$('#device-output');out.hidden=false;out.textContent='Đang tải…';
 try{const r=await fetch('/api/device',{cache:'no-store'});if(!r.ok)throw new Error('Cần đăng nhập lại.');const c=await r.json();out.textContent=`Broker: ${c.uri}\nDevice ID: ${c.device}\nUser: ${c.username}\nPassword: ${c.password}`}
 catch(error){out.textContent=error.message}
});

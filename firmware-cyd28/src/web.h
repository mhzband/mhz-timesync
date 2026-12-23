#pragma once
const char PAGE[] PROGMEM=R"MHZ(<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#000000"><title>MHZ GPS TimeSync</title>
<style>
*{box-sizing:border-box}[hidden]{display:none!important}
body{background:#000;color:#fff;font:600 17px/1.45 system-ui,sans-serif;margin:0 auto;padding:16px 14px 96px;max-width:520px}
header{display:flex;justify-content:space-between;align-items:center;gap:10px;margin-bottom:14px}
.logo b{display:block;font:900 34px/1 Arial,sans-serif;letter-spacing:-1px}
.logo i{display:block;width:72px;height:9px;margin-top:5px;background:repeating-linear-gradient(90deg,transparent 0 6px,#000 6px 8px),linear-gradient(90deg,#ff6b06 0 66.6%,#19c6f0 66.6%)}
header small{color:#c3cede;font-weight:700;text-align:right}
#lang{width:auto;margin:0;padding:8px 14px;border:2px solid #fff;background:#000;font-size:15px}
.card{background:#101826;border:2px solid #2b3a57;border-radius:16px;padding:16px;margin-bottom:12px}
#hero{text-align:center;background:#ffa033;border-color:#ffa033;color:#000}#hero.ok{background:#2ee886;border-color:#2ee886}#hero.bad{background:#ff5563;border-color:#ff5563}
#title{font-size:32px;line-height:1.2;font-weight:900}#hint{font-size:17px;font-weight:700}
.time{text-align:center}#clock{font:900 clamp(52px,18.5vw,90px)/1.05 ui-monospace,Consolas,monospace;letter-spacing:-2px}
.cap,label,small,p{color:#c3cede}#local{font-size:25px;font-weight:800;margin-top:4px}#date{font-size:19px}
.split{display:grid;grid-template-columns:1fr 1fr;gap:10px}.split .card{text-align:center;padding:12px 6px}
.big{font:900 34px/1.15 ui-monospace,Consolas,monospace}
#bar{height:12px;background:#2b3a57;border-radius:6px;overflow:hidden;margin-top:10px}#fill{height:100%;width:0;background:#19c6f0}
.steps{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-bottom:12px}
.steps div{background:#101826;border:3px solid #2b3a57;border-radius:12px;padding:10px 4px;text-align:center;font-weight:800;font-size:15px}
.steps div.ok{border-color:#2ee886}.steps em{display:block;font-style:normal;font-size:20px;font-weight:900}
summary{cursor:pointer;font-weight:900;font-size:19px}
h2{font-size:20px;font-weight:900;margin:0 0 10px}h3{font-size:14px;color:#19c6f0;margin:16px 0 2px;letter-spacing:1px}
.row{display:flex;justify-content:space-between;gap:12px;padding:6px 0;border-bottom:1px solid #2b3a57;color:#c3cede}.row strong{color:#fff;font:800 17px ui-monospace,Consolas,monospace;text-align:right}
input{display:block;width:100%;background:#000;color:#fff;border:2px solid #4a5d82;padding:13px;border-radius:10px;margin:4px 0 14px;font-size:17px;font-weight:700}
button{width:100%;padding:15px;border:0;border-radius:10px;font:800 17px system-ui,sans-serif;background:#2b3a57;color:#fff;margin-top:8px;cursor:pointer}
button.save{background:#19c6f0;color:#000}button.danger{background:none;color:#ff5563;border:2px solid #ff5563}
nav{position:fixed;left:0;right:0;bottom:0;display:flex;background:#101826;border-top:2px solid #2b3a57;padding-bottom:env(safe-area-inset-bottom)}
nav a{flex:1;text-align:center;padding:16px 4px;color:#c3cede;text-decoration:none;font-weight:800}nav a.active{color:#000;background:#19c6f0}
a{color:#19c6f0}svg{width:180px;display:block;margin:12px auto;border-radius:8px}
</style>
<header><div class="logo"><b>MHZ</b><i></i></div><small>GPS TimeSync<br>v0.8.0</small><button id="lang" type="button">ไทย</button></header>
<main id="status" hidden>
<div class="card" id="hero"><div id="title">CONNECTING</div><div id="hint">Please wait</div></div>
<div class="card time"><div class="cap">UTC</div><div id="clock">--:--:--</div><div id="local">&nbsp;</div><div class="cap" id="date">&nbsp;</div></div>
<div class="card"><div class="split" style="grid-template-columns:1fr auto;align-items:center"><div><div class="cap" data-t="ft8">FT8 period</div><div class="big" id="slot">--</div></div><div class="big" id="left">--</div></div><div id="bar"><div id="fill"></div></div></div>
<div class="split"><div class="card"><div class="cap" data-t="grid">Grid locator</div><div class="big" id="grid">------</div></div><div class="card"><div class="cap" data-t="sats">Satellites</div><div class="big" id="sats">--</div></div></div>
<div class="steps"><div id="gps">GPS<em>--</em></div><div id="pps">PPS<em>--</em></div><div id="ntp">NTP<em>--</em></div></div>
<details class="card"><summary data-t="how">How to set your PC clock</summary><p data-t="how1">Open MHZ TimeSync, set GPS box to Wi-Fi 192.168.4.1, press Apply, choose GPS box mode, turn off Enable Tx, then press Sync Now.</p><p data-t="how2">Other software: set the NTP server to 192.168.4.1</p></details>
<details class="card"><summary data-t="tech">Technical data</summary><div id="info"></div></details></main>
<main id="setup" hidden><form class="card" action="/save" method="post"><h2 data-t="wifi">Device Wi-Fi</h2>
<label><span data-t="ssid">Wi-Fi name</span><input name="apssid" required maxlength="32" value="@SSID@"></label>
<label><span data-t="pass">New password (empty = keep current)</span><input name="appass" type="password" minlength="8" maxlength="63" autocomplete="new-password"></label>
<label><span data-t="off">GPS time offset (seconds)</span><input type="number" name="offset" required min="-10" max="10" value="@OFFSET@"></label>
<small data-t="off0">Normally 0. Verify the time again after any change.</small>
<button class="save" name="action" value="confirm" data-t="save">Save and restart</button></form>
<form class="card" method="post"><h2 data-t="care">Maintenance</h2>
<button name="action" value="confirm" formaction="/reboot" data-t="reboot" data-q="qreboot">Restart</button>
<button class="danger" name="action" value="confirm" formaction="/factory-reset" data-t="reset" data-q="qreset">Factory reset</button></form></main>
<main id="about" hidden><div class="card"><h2>MHZ GPS TimeSync</h2><p data-t="abouttext">GPS time for FT8. Works without internet.</p>
<p>ESP32-2432S028 + ATGM336H<br>192.168.4.1 &middot; NTP UDP 123</p><a href="https://mhz.band/timesync"><svg viewBox="0 0 33 33" shape-rendering="crispEdges"><rect width="33" height="33" fill="white"/><path fill="black" d="M4 4h1v1h-1zM5 4h1v1h-1zM6 4h1v1h-1zM7 4h1v1h-1zM8 4h1v1h-1zM9 4h1v1h-1zM10 4h1v1h-1zM12 4h1v1h-1zM13 4h1v1h-1zM14 4h1v1h-1zM15 4h1v1h-1zM16 4h1v1h-1zM17 4h1v1h-1zM22 4h1v1h-1zM23 4h1v1h-1zM24 4h1v1h-1zM25 4h1v1h-1zM26 4h1v1h-1zM27 4h1v1h-1zM28 4h1v1h-1zM4 5h1v1h-1zM10 5h1v1h-1zM12 5h1v1h-1zM13 5h1v1h-1zM16 5h1v1h-1zM17 5h1v1h-1zM20 5h1v1h-1zM22 5h1v1h-1zM28 5h1v1h-1zM4 6h1v1h-1zM6 6h1v1h-1zM7 6h1v1h-1zM8 6h1v1h-1zM10 6h1v1h-1zM12 6h1v1h-1zM13 6h1v1h-1zM15 6h1v1h-1zM17 6h1v1h-1zM22 6h1v1h-1zM24 6h1v1h-1zM25 6h1v1h-1zM26 6h1v1h-1zM28 6h1v1h-1zM4 7h1v1h-1zM6 7h1v1h-1zM7 7h1v1h-1zM8 7h1v1h-1zM10 7h1v1h-1zM14 7h1v1h-1zM17 7h1v1h-1zM19 7h1v1h-1zM20 7h1v1h-1zM22 7h1v1h-1zM24 7h1v1h-1zM25 7h1v1h-1zM26 7h1v1h-1zM28 7h1v1h-1zM4 8h1v1h-1zM6 8h1v1h-1zM7 8h1v1h-1zM8 8h1v1h-1zM10 8h1v1h-1zM12 8h1v1h-1zM13 8h1v1h-1zM14 8h1v1h-1zM17 8h1v1h-1zM18 8h1v1h-1zM22 8h1v1h-1zM24 8h1v1h-1zM25 8h1v1h-1zM26 8h1v1h-1zM28 8h1v1h-1zM4 9h1v1h-1zM10 9h1v1h-1zM14 9h1v1h-1zM20 9h1v1h-1zM22 9h1v1h-1zM28 9h1v1h-1zM4 10h1v1h-1zM5 10h1v1h-1zM6 10h1v1h-1zM7 10h1v1h-1zM8 10h1v1h-1zM9 10h1v1h-1zM10 10h1v1h-1zM12 10h1v1h-1zM14 10h1v1h-1zM16 10h1v1h-1zM18 10h1v1h-1zM20 10h1v1h-1zM22 10h1v1h-1zM23 10h1v1h-1zM24 10h1v1h-1zM25 10h1v1h-1zM26 10h1v1h-1zM27 10h1v1h-1zM28 10h1v1h-1zM13 11h1v1h-1zM17 11h1v1h-1zM20 11h1v1h-1zM4 12h1v1h-1zM7 12h1v1h-1zM8 12h1v1h-1zM9 12h1v1h-1zM10 12h1v1h-1zM11 12h1v1h-1zM12 12h1v1h-1zM13 12h1v1h-1zM14 12h1v1h-1zM15 12h1v1h-1zM18 12h1v1h-1zM19 12h1v1h-1zM20 12h1v1h-1zM21 12h1v1h-1zM24 12h1v1h-1zM26 12h1v1h-1zM27 12h1v1h-1zM28 12h1v1h-1zM4 13h1v1h-1zM6 13h1v1h-1zM9 13h1v1h-1zM12 13h1v1h-1zM14 13h1v1h-1zM15 13h1v1h-1zM17 13h1v1h-1zM18 13h1v1h-1zM19 13h1v1h-1zM23 13h1v1h-1zM24 13h1v1h-1zM25 13h1v1h-1zM26 13h1v1h-1zM27 13h1v1h-1zM4 14h1v1h-1zM5 14h1v1h-1zM6 14h1v1h-1zM8 14h1v1h-1zM9 14h1v1h-1zM10 14h1v1h-1zM11 14h1v1h-1zM13 14h1v1h-1zM14 14h1v1h-1zM15 14h1v1h-1zM19 14h1v1h-1zM21 14h1v1h-1zM23 14h1v1h-1zM24 14h1v1h-1zM25 14h1v1h-1zM28 14h1v1h-1zM4 15h1v1h-1zM6 15h1v1h-1zM9 15h1v1h-1zM11 15h1v1h-1zM13 15h1v1h-1zM18 15h1v1h-1zM19 15h1v1h-1zM21 15h1v1h-1zM22 15h1v1h-1zM23 15h1v1h-1zM24 15h1v1h-1zM25 15h1v1h-1zM26 15h1v1h-1zM27 15h1v1h-1zM28 15h1v1h-1zM4 16h1v1h-1zM5 16h1v1h-1zM7 16h1v1h-1zM10 16h1v1h-1zM16 16h1v1h-1zM20 16h1v1h-1zM22 16h1v1h-1zM23 16h1v1h-1zM28 16h1v1h-1zM4 17h1v1h-1zM5 17h1v1h-1zM6 17h1v1h-1zM7 17h1v1h-1zM9 17h1v1h-1zM12 17h1v1h-1zM14 17h1v1h-1zM17 17h1v1h-1zM18 17h1v1h-1zM19 17h1v1h-1zM20 17h1v1h-1zM21 17h1v1h-1zM24 17h1v1h-1zM27 17h1v1h-1zM4 18h1v1h-1zM5 18h1v1h-1zM7 18h1v1h-1zM10 18h1v1h-1zM11 18h1v1h-1zM13 18h1v1h-1zM15 18h1v1h-1zM16 18h1v1h-1zM17 18h1v1h-1zM18 18h1v1h-1zM19 18h1v1h-1zM24 18h1v1h-1zM25 18h1v1h-1zM26 18h1v1h-1zM27 18h1v1h-1zM28 18h1v1h-1zM4 19h1v1h-1zM8 19h1v1h-1zM9 19h1v1h-1zM11 19h1v1h-1zM14 19h1v1h-1zM15 19h1v1h-1zM20 19h1v1h-1zM23 19h1v1h-1zM25 19h1v1h-1zM26 19h1v1h-1zM28 19h1v1h-1zM4 20h1v1h-1zM7 20h1v1h-1zM10 20h1v1h-1zM14 20h1v1h-1zM16 20h1v1h-1zM17 20h1v1h-1zM19 20h1v1h-1zM20 20h1v1h-1zM21 20h1v1h-1zM22 20h1v1h-1zM23 20h1v1h-1zM24 20h1v1h-1zM26 20h1v1h-1zM27 20h1v1h-1zM12 21h1v1h-1zM13 21h1v1h-1zM14 21h1v1h-1zM15 21h1v1h-1zM16 21h1v1h-1zM18 21h1v1h-1zM20 21h1v1h-1zM24 21h1v1h-1zM26 21h1v1h-1zM27 21h1v1h-1zM4 22h1v1h-1zM5 22h1v1h-1zM6 22h1v1h-1zM7 22h1v1h-1zM8 22h1v1h-1zM9 22h1v1h-1zM10 22h1v1h-1zM12 22h1v1h-1zM13 22h1v1h-1zM14 22h1v1h-1zM15 22h1v1h-1zM18 22h1v1h-1zM20 22h1v1h-1zM22 22h1v1h-1zM24 22h1v1h-1zM28 22h1v1h-1zM4 23h1v1h-1zM10 23h1v1h-1zM12 23h1v1h-1zM14 23h1v1h-1zM15 23h1v1h-1zM16 23h1v1h-1zM17 23h1v1h-1zM19 23h1v1h-1zM20 23h1v1h-1zM24 23h1v1h-1zM27 23h1v1h-1zM28 23h1v1h-1zM4 24h1v1h-1zM6 24h1v1h-1zM7 24h1v1h-1zM8 24h1v1h-1zM10 24h1v1h-1zM12 24h1v1h-1zM14 24h1v1h-1zM16 24h1v1h-1zM18 24h1v1h-1zM19 24h1v1h-1zM20 24h1v1h-1zM21 24h1v1h-1zM22 24h1v1h-1zM23 24h1v1h-1zM24 24h1v1h-1zM4 25h1v1h-1zM6 25h1v1h-1zM7 25h1v1h-1zM8 25h1v1h-1zM10 25h1v1h-1zM12 25h1v1h-1zM13 25h1v1h-1zM14 25h1v1h-1zM15 25h1v1h-1zM17 25h1v1h-1zM22 25h1v1h-1zM27 25h1v1h-1zM28 25h1v1h-1zM4 26h1v1h-1zM6 26h1v1h-1zM7 26h1v1h-1zM8 26h1v1h-1zM10 26h1v1h-1zM13 26h1v1h-1zM15 26h1v1h-1zM16 26h1v1h-1zM18 26h1v1h-1zM19 26h1v1h-1zM21 26h1v1h-1zM24 26h1v1h-1zM25 26h1v1h-1zM26 26h1v1h-1zM27 26h1v1h-1zM28 26h1v1h-1zM4 27h1v1h-1zM10 27h1v1h-1zM18 27h1v1h-1zM23 27h1v1h-1zM24 27h1v1h-1zM26 27h1v1h-1zM27 27h1v1h-1zM28 27h1v1h-1zM4 28h1v1h-1zM5 28h1v1h-1zM6 28h1v1h-1zM7 28h1v1h-1zM8 28h1v1h-1zM9 28h1v1h-1zM10 28h1v1h-1zM12 28h1v1h-1zM13 28h1v1h-1zM14 28h1v1h-1zM16 28h1v1h-1zM20 28h1v1h-1zM21 28h1v1h-1zM25 28h1v1h-1zM28 28h1v1h-1z"/></svg>mhz.band/timesync</a><p style="text-align:center"><a href="https://mhz.band">mhz.band</a> &middot; HS9XKG</p></div></main>
<nav><a href="/" data-t="nstat">Status</a><a href="/setup" data-t="nset">Settings</a><a href="/about" data-t="nabout">About</a></nav>
<script>
const el=id=>document.getElementById(id),page=location.pathname.slice(1)||'status';
const EN={conn:'CONNECTING',connh:'Please wait',ready:'READY',readyh:'You can sync your PC now',search:'SEARCHING SATELLITES',searchh:'Place the antenna where it can see the sky',wpps:'WAITING FOR PPS',wppsh:'Satellites found, one moment',check:'ALMOST READY',checkh:'Checking signal stability',lost:'NO CONNECTION',losth:'Check that you are on the device Wi-Fi',
local:'Thailand ',even:'1st / even',odd:'2nd / odd',ok:'OK',wait:'WAIT',
ft8:'FT8 period',grid:'Grid locator',sats:'Satellites',how:'How to set your PC clock',tech:'Technical data',wifi:'Device Wi-Fi',ssid:'Wi-Fi name',pass:'New password (empty = keep current)',off:'GPS time offset (seconds)',off0:'Normally 0. Verify the time again after any change.',save:'Save and restart',care:'Maintenance',reboot:'Restart',reset:'Factory reset',qreboot:'Restart now?',qreset:'Erase all settings and restore the default password?',abouttext:'GPS time for FT8. Works without internet.',nstat:'Status',nset:'Settings',nabout:'About',
how1:'Open MHZ TimeSync, set GPS box to Wi-Fi 192.168.4.1, press Apply, choose GPS box mode, turn off Enable Tx, then press Sync Now.',how2:'Other software: set the NTP server to 192.168.4.1'};
const TH={conn:'กำลังเชื่อมต่อ',connh:'รอสักครู่',ready:'พร้อมใช้งาน',readyh:'ตั้งเวลาคอมพิวเตอร์ได้เลย',search:'กำลังหาดาวเทียม',searchh:'วางเสาให้เห็นท้องฟ้า',wpps:'รอจังหวะ PPS',wppsh:'พบดาวเทียมแล้ว รอสักครู่',check:'ใกล้พร้อมแล้ว',checkh:'กำลังตรวจว่าสัญญาณนิ่ง',lost:'ติดต่อกล่องไม่ได้',losth:'ตรวจว่ายังต่อ Wi-Fi ของกล่องอยู่',
local:'เวลาไทย ',even:'คาบแรก / คู่',odd:'คาบสอง / คี่',ok:'พร้อม',wait:'รอ',
ft8:'คาบ FT8',grid:'กริดโลเคเตอร์',sats:'ดาวเทียม',how:'วิธีตั้งเวลาคอมพิวเตอร์',tech:'ข้อมูลเทคนิค',wifi:'Wi-Fi ของกล่อง',ssid:'ชื่อ Wi-Fi',pass:'รหัสผ่านใหม่ (เว้นว่าง = ใช้รหัสเดิม)',off:'ชดเชยเวลา GPS (วินาที)',off0:'ปกติใส่ 0 เปลี่ยนแล้วให้ตรวจเทียบเวลาอีกครั้ง',save:'บันทึกและรีสตาร์ต',care:'ดูแลเครื่อง',reboot:'รีสตาร์ต',reset:'คืนค่าโรงงาน',qreboot:'รีสตาร์ตตอนนี้?',qreset:'ล้างค่าทั้งหมด และกลับไปใช้รหัสเริ่มต้น?',abouttext:'เวลาจาก GPS สำหรับ FT8 ใช้ได้โดยไม่มีอินเทอร์เน็ต',nstat:'สถานะ',nset:'ตั้งค่า',nabout:'เกี่ยวกับ',
how1:'เปิด MHZ TimeSync ช่อง GPS box เลือก Wi-Fi 192.168.4.1 กด Apply เลือกโหมด GPS box ปิด Enable Tx แล้วกด Sync Now',how2:'โปรแกรมอื่น ตั้ง NTP server เป็น 192.168.4.1'};
let lang='en',T=EN,last=null,state='conn';
try{if(localStorage.getItem('lang')==='th')lang='th'}catch(e){}
function apply(){
 T=lang==='th'?TH:EN;document.documentElement.lang=lang;el('lang').textContent=lang==='th'?'EN':'ไทย';
 document.querySelectorAll('[data-t]').forEach(e=>e.textContent=T[e.dataset.t]);
 hero();if(last)show(last);
}
el('lang').onclick=()=>{lang=lang==='th'?'en':'th';try{localStorage.setItem('lang',lang)}catch(e){}apply()};
document.querySelectorAll('[data-q]').forEach(b=>b.onclick=()=>confirm(T[b.dataset.q]));
el(page).hidden=false;
document.querySelectorAll('nav a').forEach(a=>a.classList.toggle('active',a.pathname===location.pathname));
function hero(){
 el('hero').className='card '+(state==='ready'?'ok':state==='lost'?'bad':'');
 el('title').textContent=T[state];el('hint').textContent=T[state+'h'];
}
function step(id,ok){const e=el(id);e.className=ok?'ok':'';e.querySelector('em').textContent=ok?T.ok:T.wait}
function locator(lat,lon){
 let x=(lon+180)/20,y=(lat+90)/10;const A=65,a=97;
 let g=String.fromCharCode(A+Math.floor(x),A+Math.floor(y));
 x=x%1*10;y=y%1*10;g+=Math.floor(x)+''+Math.floor(y);
 return g+String.fromCharCode(a+Math.floor(x%1*24),a+Math.floor(y%1*24));
}
function group(name,list){
 const h=document.createElement('h3');h.textContent=name;
 return [h,...list.map(([k,v])=>{const r=document.createElement('div'),s=document.createElement('strong');r.className='row';s.textContent=v;r.append(k,s);return r})];
}
function show(d){
 const ok=/^\d/.test(d.utc),t=ok?d.utc.slice(0,8):'--:--:--';
 el('clock').textContent=t;
 el('local').textContent=T.local+(ok?String((+t.slice(0,2)+7)%24).padStart(2,'0')+t.slice(2):t);
 el('date').textContent=ok?d.date:'';
 if(ok){
  const s=+t.slice(6,8)+(+d.utc.slice(9)||0)/1000,into=s%15;
  el('slot').textContent=Math.floor(s/15)%2?T.odd:T.even;
  el('left').textContent=Math.ceil(15-into)+'s';el('fill').style.width=into/15*100+'%';
 }else{el('slot').textContent=el('left').textContent='--';el('fill').style.width=0}
 el('grid').textContent=d.fix?locator(d.lat,d.lon):'------';
 el('sats').textContent=d.sat||'--';
 step('gps',d.gps);step('pps',d.pps);step('ntp',d.ntp);
 const age=x=>x<0?'--':x+' ms',up=Math.floor(d.uptime/3600)+'h '+Math.floor(d.uptime/60%60)+'m',pos=(v,n)=>d.fix?v.toFixed(n)+'\u00b0':'--';
 el('info').replaceChildren(
  ...group('GNSS',[['Satellites used',d.sat],['HDOP',d.fix?d.hdop:'--'],['Latitude',pos(d.lat,5)],['Longitude',pos(d.lon,5)],['Altitude',d.fix?d.alt+' m':'--'],['Last RMC',age(d.rmcAge)]]),
  ...group('PPS / CLOCK',[['Pulses',d.ppsCount],['Last pulse',age(d.ppsAge)],['Crystal drift',d.samples?d.drift.toFixed(1)+' ppm':'--'],['PPS jitter ('+d.samples+' s)',d.samples?d.jitter+' \u00b5s':'--']]),
  ...group('NTP SERVER',[['Address','192.168.4.1:123'],['Stratum','1 (GPS)'],['Requests served',d.requests],['Rejected',d.rejected],['Last client',d.lastClient||'--']]),
  ...group('SYSTEM',[['Wi-Fi channel',d.channel],['Clients',d.apClients],['Time offset',d.offset+' s'],['Free memory',Math.round(d.heap/1024)+' KB'],['Uptime',up],['Firmware',d.version]]));
}
async function update(){
 const ctrl=new AbortController(),timer=setTimeout(()=>ctrl.abort(),2200);
 try{
  const r=await fetch('/api/status',{cache:'no-store',signal:ctrl.signal});if(!r.ok)throw Error();
  last=await r.json();state=last.ntp?'ready':!last.gps?'search':!last.pps?'wpps':'check';
  hero();show(last);
 }catch(e){
  state='lost';last=null;hero();
  show({utc:'-',sat:0,fix:false,rmcAge:-1,ppsAge:-1,ppsCount:0,samples:0,requests:0,rejected:0,apClients:0,offset:0,heap:0,uptime:0,channel:'--',version:'--'});
 }
 finally{clearTimeout(timer);setTimeout(update,500)}
}
apply();
if(page==='status')update();
</script></html>)MHZ";

#pragma once
const char PAGE[] PROGMEM=R"MHZ(<!doctype html><html lang="th"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#0a1120"><title>MHZ GPS TimeSync</title>
<style>
*{box-sizing:border-box}[hidden]{display:none!important}
body{background:#0a1120;color:#f2f6fb;font:16px/1.55 system-ui,sans-serif;margin:0 auto;padding:18px 16px 96px;max-width:520px}
header{display:flex;justify-content:space-between;align-items:center;margin-bottom:16px}
.logo b{display:block;font:900 30px/1 Arial,sans-serif;letter-spacing:-1px}
.logo i{display:block;width:64px;height:8px;margin-top:5px;background:repeating-linear-gradient(90deg,transparent 0 5px,#0a1120 5px 7.11px),linear-gradient(90deg,#ff6b06 0 66.6%,#19c6f0 66.6%)}
header small{color:#8b9bb0}
.card{background:#121c2f;border-radius:16px;padding:18px;margin-bottom:12px}
#hero{text-align:center;border:2px solid #ff9a3d;--c:#ff9a3d}#hero.ok{border-color:#35d07f;--c:#35d07f}#hero.bad{border-color:#ff6470;--c:#ff6470}
#dot{width:18px;height:18px;border-radius:50%;background:var(--c);margin:0 auto 8px;box-shadow:0 0 18px var(--c)}
#title{font-size:27px;font-weight:700;color:var(--c)}#hint{color:#b7c4d6}
.time{text-align:center}#clock{font:700 clamp(40px,14vw,62px)/1.1 ui-monospace,monospace}
.time span,label,small,p,.row{color:#8b9bb0}#local{font-size:19px;color:#f2f6fb;margin-top:4px}
.steps{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-bottom:12px}
.steps div{background:#121c2f;border-radius:12px;padding:10px 4px;text-align:center;border-bottom:4px solid #33415a;font-size:14px}
.steps div.ok{border-color:#35d07f}.steps em{display:block;font-style:normal;font-size:12px;color:#8b9bb0}
summary{cursor:pointer;font-weight:600}
.row{display:flex;justify-content:space-between;gap:12px;padding:5px 0;border-bottom:1px solid #1f2b42}.row strong{color:#fff;font-weight:500}
h2{font-size:17px;margin:0 0 10px}
input{display:block;width:100%;background:#0a1120;color:#fff;border:1px solid #33415a;padding:13px;border-radius:10px;margin:4px 0 14px;font-size:16px}
button{width:100%;padding:14px;border:0;border-radius:10px;font-size:16px;font-weight:700;background:#24324d;color:#fff;margin-top:8px;cursor:pointer}
button.save{background:#19c6f0;color:#04121c}button.danger{background:none;color:#ff6470;border:1px solid #ff6470}
nav{position:fixed;left:0;right:0;bottom:0;display:flex;background:#121c2f;border-top:1px solid #24324d;padding-bottom:env(safe-area-inset-bottom)}
nav a{flex:1;text-align:center;padding:16px;color:#8b9bb0;text-decoration:none;font-weight:600}nav a.active{color:#19c6f0;box-shadow:inset 0 3px #19c6f0}
a{color:#19c6f0}svg{width:180px;display:block;margin:12px auto;border-radius:8px}
</style>
<header><div class="logo"><b>MHZ</b><i></i></div><small>GPS TimeSync v0.7.1</small></header>
<main id="status" hidden>
<div class="card" id="hero"><div id="dot"></div><div id="title">กำลังเชื่อมต่อ</div><div id="hint">รอสักครู่</div></div>
<div class="card time"><span>เวลาสากล UTC</span><div id="clock">--:--:--</div><div id="local">เวลาไทย --:--:--</div><span id="date">&nbsp;</span></div>
<div class="steps"><div id="gps">ดาวเทียม<em>รอ</em></div><div id="pps">จังหวะ PPS<em>รอ</em></div><div id="ntp">แจกเวลา<em>รอ</em></div></div>
<details class="card"><summary>วิธีตั้งเวลาคอมพิวเตอร์</summary><p>เปิด MHZ TimeSync ช่อง GPS box เลือก <b>Wi-Fi 192.168.4.1</b> กด Apply เลือกโหมด GPS box ปิด Enable Tx แล้วกด Sync Now</p><p>โปรแกรมอื่น ตั้ง NTP server เป็น <b>192.168.4.1</b></p></details>
<details class="card"><summary>ข้อมูลช่าง</summary><div id="info"></div></details></main>
<main id="setup" hidden><form class="card" action="/save" method="post"><h2>Wi-Fi ของกล่อง</h2>
<label>ชื่อ Wi-Fi<input name="apssid" required maxlength="32" value="@SSID@"></label>
<label>รหัสผ่านใหม่<input name="appass" type="password" minlength="8" maxlength="63" autocomplete="new-password" placeholder="เว้นว่าง = ใช้รหัสเดิม"></label>
<label>ชดเชยเวลา GPS (วินาที)<input type="number" name="offset" required min="-10" max="10" value="@OFFSET@"></label>
<small>ปกติใส่ 0 เปลี่ยนแล้วให้ตรวจเทียบเวลาอีกครั้ง</small>
<button class="save" name="action" value="confirm">บันทึกและรีสตาร์ต</button></form>
<form class="card" method="post"><h2>ดูแลเครื่อง</h2>
<button name="action" value="confirm" formaction="/reboot" onclick="return confirm('รีสตาร์ตตอนนี้?')">รีสตาร์ต</button>
<button class="danger" name="action" value="confirm" formaction="/factory-reset" onclick="return confirm('ล้างค่าทั้งหมด และกลับไปใช้รหัสเริ่มต้น?')">คืนค่าโรงงาน</button></form></main>
<main id="about" hidden><div class="card"><h2>MHZ GPS TimeSync</h2><p>เวลาจาก GPS สำหรับ FT8 ใช้ได้โดยไม่มีอินเทอร์เน็ต</p>
<p>ESP32-C3 + ATGM336H<br>192.168.4.1 &middot; NTP UDP 123</p><a href="https://mhz.band/timesync"><svg viewBox="0 0 33 33" shape-rendering="crispEdges"><rect width="33" height="33" fill="white"/><path fill="black" d="M4 4h1v1h-1zM5 4h1v1h-1zM6 4h1v1h-1zM7 4h1v1h-1zM8 4h1v1h-1zM9 4h1v1h-1zM10 4h1v1h-1zM12 4h1v1h-1zM13 4h1v1h-1zM14 4h1v1h-1zM15 4h1v1h-1zM16 4h1v1h-1zM17 4h1v1h-1zM22 4h1v1h-1zM23 4h1v1h-1zM24 4h1v1h-1zM25 4h1v1h-1zM26 4h1v1h-1zM27 4h1v1h-1zM28 4h1v1h-1zM4 5h1v1h-1zM10 5h1v1h-1zM12 5h1v1h-1zM13 5h1v1h-1zM16 5h1v1h-1zM17 5h1v1h-1zM20 5h1v1h-1zM22 5h1v1h-1zM28 5h1v1h-1zM4 6h1v1h-1zM6 6h1v1h-1zM7 6h1v1h-1zM8 6h1v1h-1zM10 6h1v1h-1zM12 6h1v1h-1zM13 6h1v1h-1zM15 6h1v1h-1zM17 6h1v1h-1zM22 6h1v1h-1zM24 6h1v1h-1zM25 6h1v1h-1zM26 6h1v1h-1zM28 6h1v1h-1zM4 7h1v1h-1zM6 7h1v1h-1zM7 7h1v1h-1zM8 7h1v1h-1zM10 7h1v1h-1zM14 7h1v1h-1zM17 7h1v1h-1zM19 7h1v1h-1zM20 7h1v1h-1zM22 7h1v1h-1zM24 7h1v1h-1zM25 7h1v1h-1zM26 7h1v1h-1zM28 7h1v1h-1zM4 8h1v1h-1zM6 8h1v1h-1zM7 8h1v1h-1zM8 8h1v1h-1zM10 8h1v1h-1zM12 8h1v1h-1zM13 8h1v1h-1zM14 8h1v1h-1zM17 8h1v1h-1zM18 8h1v1h-1zM22 8h1v1h-1zM24 8h1v1h-1zM25 8h1v1h-1zM26 8h1v1h-1zM28 8h1v1h-1zM4 9h1v1h-1zM10 9h1v1h-1zM14 9h1v1h-1zM20 9h1v1h-1zM22 9h1v1h-1zM28 9h1v1h-1zM4 10h1v1h-1zM5 10h1v1h-1zM6 10h1v1h-1zM7 10h1v1h-1zM8 10h1v1h-1zM9 10h1v1h-1zM10 10h1v1h-1zM12 10h1v1h-1zM14 10h1v1h-1zM16 10h1v1h-1zM18 10h1v1h-1zM20 10h1v1h-1zM22 10h1v1h-1zM23 10h1v1h-1zM24 10h1v1h-1zM25 10h1v1h-1zM26 10h1v1h-1zM27 10h1v1h-1zM28 10h1v1h-1zM13 11h1v1h-1zM17 11h1v1h-1zM20 11h1v1h-1zM4 12h1v1h-1zM7 12h1v1h-1zM8 12h1v1h-1zM9 12h1v1h-1zM10 12h1v1h-1zM11 12h1v1h-1zM12 12h1v1h-1zM13 12h1v1h-1zM14 12h1v1h-1zM15 12h1v1h-1zM18 12h1v1h-1zM19 12h1v1h-1zM20 12h1v1h-1zM21 12h1v1h-1zM24 12h1v1h-1zM26 12h1v1h-1zM27 12h1v1h-1zM28 12h1v1h-1zM4 13h1v1h-1zM6 13h1v1h-1zM9 13h1v1h-1zM12 13h1v1h-1zM14 13h1v1h-1zM15 13h1v1h-1zM17 13h1v1h-1zM18 13h1v1h-1zM19 13h1v1h-1zM23 13h1v1h-1zM24 13h1v1h-1zM25 13h1v1h-1zM26 13h1v1h-1zM27 13h1v1h-1zM4 14h1v1h-1zM5 14h1v1h-1zM6 14h1v1h-1zM8 14h1v1h-1zM9 14h1v1h-1zM10 14h1v1h-1zM11 14h1v1h-1zM13 14h1v1h-1zM14 14h1v1h-1zM15 14h1v1h-1zM19 14h1v1h-1zM21 14h1v1h-1zM23 14h1v1h-1zM24 14h1v1h-1zM25 14h1v1h-1zM28 14h1v1h-1zM4 15h1v1h-1zM6 15h1v1h-1zM9 15h1v1h-1zM11 15h1v1h-1zM13 15h1v1h-1zM18 15h1v1h-1zM19 15h1v1h-1zM21 15h1v1h-1zM22 15h1v1h-1zM23 15h1v1h-1zM24 15h1v1h-1zM25 15h1v1h-1zM26 15h1v1h-1zM27 15h1v1h-1zM28 15h1v1h-1zM4 16h1v1h-1zM5 16h1v1h-1zM7 16h1v1h-1zM10 16h1v1h-1zM16 16h1v1h-1zM20 16h1v1h-1zM22 16h1v1h-1zM23 16h1v1h-1zM28 16h1v1h-1zM4 17h1v1h-1zM5 17h1v1h-1zM6 17h1v1h-1zM7 17h1v1h-1zM9 17h1v1h-1zM12 17h1v1h-1zM14 17h1v1h-1zM17 17h1v1h-1zM18 17h1v1h-1zM19 17h1v1h-1zM20 17h1v1h-1zM21 17h1v1h-1zM24 17h1v1h-1zM27 17h1v1h-1zM4 18h1v1h-1zM5 18h1v1h-1zM7 18h1v1h-1zM10 18h1v1h-1zM11 18h1v1h-1zM13 18h1v1h-1zM15 18h1v1h-1zM16 18h1v1h-1zM17 18h1v1h-1zM18 18h1v1h-1zM19 18h1v1h-1zM24 18h1v1h-1zM25 18h1v1h-1zM26 18h1v1h-1zM27 18h1v1h-1zM28 18h1v1h-1zM4 19h1v1h-1zM8 19h1v1h-1zM9 19h1v1h-1zM11 19h1v1h-1zM14 19h1v1h-1zM15 19h1v1h-1zM20 19h1v1h-1zM23 19h1v1h-1zM25 19h1v1h-1zM26 19h1v1h-1zM28 19h1v1h-1zM4 20h1v1h-1zM7 20h1v1h-1zM10 20h1v1h-1zM14 20h1v1h-1zM16 20h1v1h-1zM17 20h1v1h-1zM19 20h1v1h-1zM20 20h1v1h-1zM21 20h1v1h-1zM22 20h1v1h-1zM23 20h1v1h-1zM24 20h1v1h-1zM26 20h1v1h-1zM27 20h1v1h-1zM12 21h1v1h-1zM13 21h1v1h-1zM14 21h1v1h-1zM15 21h1v1h-1zM16 21h1v1h-1zM18 21h1v1h-1zM20 21h1v1h-1zM24 21h1v1h-1zM26 21h1v1h-1zM27 21h1v1h-1zM4 22h1v1h-1zM5 22h1v1h-1zM6 22h1v1h-1zM7 22h1v1h-1zM8 22h1v1h-1zM9 22h1v1h-1zM10 22h1v1h-1zM12 22h1v1h-1zM13 22h1v1h-1zM14 22h1v1h-1zM15 22h1v1h-1zM18 22h1v1h-1zM20 22h1v1h-1zM22 22h1v1h-1zM24 22h1v1h-1zM28 22h1v1h-1zM4 23h1v1h-1zM10 23h1v1h-1zM12 23h1v1h-1zM14 23h1v1h-1zM15 23h1v1h-1zM16 23h1v1h-1zM17 23h1v1h-1zM19 23h1v1h-1zM20 23h1v1h-1zM24 23h1v1h-1zM27 23h1v1h-1zM28 23h1v1h-1zM4 24h1v1h-1zM6 24h1v1h-1zM7 24h1v1h-1zM8 24h1v1h-1zM10 24h1v1h-1zM12 24h1v1h-1zM14 24h1v1h-1zM16 24h1v1h-1zM18 24h1v1h-1zM19 24h1v1h-1zM20 24h1v1h-1zM21 24h1v1h-1zM22 24h1v1h-1zM23 24h1v1h-1zM24 24h1v1h-1zM4 25h1v1h-1zM6 25h1v1h-1zM7 25h1v1h-1zM8 25h1v1h-1zM10 25h1v1h-1zM12 25h1v1h-1zM13 25h1v1h-1zM14 25h1v1h-1zM15 25h1v1h-1zM17 25h1v1h-1zM22 25h1v1h-1zM27 25h1v1h-1zM28 25h1v1h-1zM4 26h1v1h-1zM6 26h1v1h-1zM7 26h1v1h-1zM8 26h1v1h-1zM10 26h1v1h-1zM13 26h1v1h-1zM15 26h1v1h-1zM16 26h1v1h-1zM18 26h1v1h-1zM19 26h1v1h-1zM21 26h1v1h-1zM24 26h1v1h-1zM25 26h1v1h-1zM26 26h1v1h-1zM27 26h1v1h-1zM28 26h1v1h-1zM4 27h1v1h-1zM10 27h1v1h-1zM18 27h1v1h-1zM23 27h1v1h-1zM24 27h1v1h-1zM26 27h1v1h-1zM27 27h1v1h-1zM28 27h1v1h-1zM4 28h1v1h-1zM5 28h1v1h-1zM6 28h1v1h-1zM7 28h1v1h-1zM8 28h1v1h-1zM9 28h1v1h-1zM10 28h1v1h-1zM12 28h1v1h-1zM13 28h1v1h-1zM14 28h1v1h-1zM16 28h1v1h-1zM20 28h1v1h-1zM21 28h1v1h-1zM25 28h1v1h-1zM28 28h1v1h-1z"/></svg>mhz.band/timesync</a><p style="text-align:center"><a href="https://mhz.band">mhz.band</a> &middot; HS9XKG</p></div></main>
<nav><a href="/">สถานะ</a><a href="/setup">ตั้งค่า</a><a href="/about">เกี่ยวกับ</a></nav>
<script>
const el=id=>document.getElementById(id),page=location.pathname.slice(1)||'status';
el(page).hidden=false;
document.querySelectorAll('nav a').forEach(a=>a.classList.toggle('active',a.pathname===location.pathname));
function step(id,ok,yes,no){const e=el(id);e.className=ok?'ok':'';e.querySelector('em').textContent=ok?yes:no}
function hero(cls,title,hint){el('hero').className='card '+cls;el('title').textContent=title;el('hint').textContent=hint}
function clock(utc){
 const ok=/^\d/.test(utc),t=ok?utc.slice(0,8):'--:--:--';
 el('clock').textContent=t;
 el('local').textContent='เวลาไทย '+(ok?String((+t.slice(0,2)+7)%24).padStart(2,'0')+t.slice(2):t);
}
function rows(data){
 el('info').replaceChildren(...Object.entries(data).map(([k,v])=>{
 const r=document.createElement('div'),s=document.createElement('strong');r.className='row';s.textContent=v;r.append(k,s);return r}));
}
async function update(){
 const ctrl=new AbortController(),timer=setTimeout(()=>ctrl.abort(),2200);
 try{
 const r=await fetch('/api/status',{cache:'no-store',signal:ctrl.signal});if(!r.ok)throw Error();
 const d=await r.json(),age=x=>x<0?'-':x+' ms';
 clock(d.utc);el('date').textContent=d.ntp?d.date+' (UTC)':'';
 step('gps',d.gps,d.sat?d.sat+' ดวง':'ล็อกแล้ว','กำลังหา');step('pps',d.pps,'มาแล้ว','รอ');step('ntp',d.ntp,'พร้อม','รอ');
 if(d.ntp)hero('ok','พร้อมใช้งาน','ตั้งเวลาคอมพิวเตอร์ได้เลย');
 else if(!d.gps)hero('','กำลังหาดาวเทียม','วางกล่องให้เห็นท้องฟ้า เช่น ริมหน้าต่างหรือกลางแจ้ง');
 else if(!d.pps)hero('','รอจังหวะ PPS','พบดาวเทียมแล้ว รออีกสักครู่');
 else hero('','ใกล้พร้อมแล้ว','กำลังตรวจว่าสัญญาณนิ่ง');
 rows({'ดาวเทียม':d.sat,HDOP:d.hdop,'RMC ล่าสุด':age(d.rmcAge),'PPS ล่าสุด':age(d.ppsAge),'PPS นับได้':d.ppsCount,'ตอบ NTP':d.requests,'ปฏิเสธ':d.rejected,'เครื่องล่าสุด':d.lastClient,'อุปกรณ์ต่อ Wi-Fi':d.apClients,'หน่วยความจำว่าง':Math.round(d.heap/1024)+' KB','เปิดมาแล้ว':Math.floor(d.uptime/3600)+' ชม. '+Math.floor(d.uptime/60%60)+' นาที'});
 }catch(e){
 hero('bad','ติดต่อกล่องไม่ได้','ตรวจว่ายังต่อ Wi-Fi ของกล่องอยู่');clock('');el('date').textContent='';rows({});
 for(const i of ['gps','pps','ntp'])step(i,false,'','-');
 }
 finally{clearTimeout(timer);setTimeout(update,600)}
}
if(page==='status')update();
</script></html>)MHZ";

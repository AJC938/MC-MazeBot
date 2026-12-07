// =====================================================================
//  صفحة المعايرة (تنخدم من الـ ESP32 نفسه على http://192.168.4.1)
// =====================================================================
#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="ar" dir="rtl">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<title>معايرة الروبوت</title>
<style>
  :root { --bg:#111418; --card:#1b2027; --line:#2a313a; --text:#e8ecf1; --mute:#8b95a3;
          --acc:#3b82f6; --ok:#22c55e; --warn:#f59e0b; --bad:#ef4444; }
  * { box-sizing:border-box; }
  body { margin:0; background:var(--bg); color:var(--text);
         font-family:system-ui,-apple-system,"Segoe UI",Tahoma,sans-serif; padding-bottom:90px; }
  header { padding:14px 16px; display:flex; justify-content:space-between; align-items:center;
           border-bottom:1px solid var(--line); position:sticky; top:0; background:var(--bg); z-index:5; }
  header h1 { font-size:18px; margin:0; }
  .badge { font-size:12px; padding:4px 10px; border-radius:99px; background:var(--line); direction:ltr; }
  .badge.run { background:var(--ok); color:#000; }
  .badge.off { background:var(--bad); }
  main { padding:12px; max-width:720px; margin:auto; }
  .card { background:var(--card); border:1px solid var(--line); border-radius:12px; padding:14px; margin-bottom:12px; }
  .card h2 { font-size:15px; margin:0 0 12px; color:var(--mute); font-weight:600; }
  .sensors { display:flex; gap:8px; justify-content:center; direction:ltr; margin-bottom:10px; }
  .s { width:56px; height:56px; border-radius:10px; background:#e5e7eb; border:2px solid var(--line);
       display:flex; align-items:center; justify-content:center; color:#555; font-size:12px; }
  .s.on { background:#000; color:#fff; border-color:var(--acc); }
  .bar { position:relative; height:16px; background:var(--line); border-radius:8px; direction:ltr; margin:6px 0 4px; }
  .bar .mid { position:absolute; left:50%; top:0; bottom:0; width:2px; background:var(--mute); }
  .bar .dot { position:absolute; top:-3px; width:22px; height:22px; margin-left:-11px; border-radius:50%;
              background:var(--acc); transition:left .1s; }
  .row { display:flex; justify-content:space-between; font-size:14px; padding:4px 0; }
  .row b { direction:ltr; }
  canvas { width:100%; height:160px; display:block; background:#0b0e12; border-radius:8px; }
  .legend { font-size:12px; color:var(--mute); margin-top:6px; }
  .p { padding:10px 0; border-bottom:1px solid var(--line); }
  .p:last-child { border-bottom:none; }
  .p .top { display:flex; justify-content:space-between; align-items:center; gap:8px; margin-bottom:6px; }
  .p label { font-size:14px; }
  .p input[type=number] { width:90px; background:#0b0e12; color:var(--text); border:1px solid var(--line);
                          border-radius:8px; padding:6px; font-size:15px; text-align:center; direction:ltr; }
  .p .ctl { display:flex; align-items:center; gap:8px; direction:ltr; }
  .p input[type=range] { flex:1; accent-color:var(--acc); }
  .step { width:36px; height:36px; border-radius:8px; border:1px solid var(--line); background:#0b0e12;
          color:var(--text); font-size:18px; }
  .changed label { color:var(--warn); }
  .btns { display:grid; grid-template-columns:1fr 1fr; gap:8px; }
  button.b { padding:12px; border-radius:10px; border:none; font-size:15px; font-weight:600;
             background:var(--line); color:var(--text); }
  button.b.pri { background:var(--acc); color:#fff; }
  button.b.ok { background:var(--ok); color:#000; }
  .stop { position:fixed; bottom:0; left:0; right:0; padding:10px 12px; background:var(--bg);
          border-top:1px solid var(--line); z-index:10; }
  .stop button { width:100%; padding:16px; font-size:20px; font-weight:800; border:none; border-radius:12px;
                 background:var(--bad); color:#fff; }
  .tabs { display:flex; gap:6px; margin-bottom:12px; }
  .tabs button { flex:1; padding:10px; border-radius:10px; border:1px solid var(--line); background:var(--card);
                 color:var(--mute); font-size:15px; }
  .tabs button.act { background:var(--acc); color:#fff; border-color:var(--acc); }
  .tabs button { font-size:13px; padding:10px 4px; }
  .tog { display:flex; justify-content:space-between; align-items:center; gap:10px; }
  .sw { position:relative; width:52px; height:30px; flex:none; }
  .sw input { opacity:0; width:0; height:0; }
  .sw span { position:absolute; inset:0; background:var(--line); border-radius:99px; transition:.2s; }
  .sw span:before { content:""; position:absolute; width:24px; height:24px; right:3px; top:3px;
                    background:#fff; border-radius:50%; transition:.2s; }
  .sw input:checked + span { background:var(--acc); }
  .sw input:checked + span:before { transform:translateX(-22px); }
  .chk { border-radius:10px; padding:12px; font-size:14px; line-height:1.8; }
  .chk.good { background:rgba(34,197,94,.15); border:1px solid var(--ok); }
  .chk.mid  { background:rgba(245,158,11,.15); border:1px solid var(--warn); }
  .chk.bad  { background:rgba(239,68,68,.15); border:1px solid var(--bad); }
  .chk b { direction:ltr; display:inline-block; }
  .hint { font-size:12px; color:var(--mute); line-height:1.7; margin:8px 0 0; }
  #toast { position:fixed; top:60px; left:50%; transform:translateX(-50%); background:var(--ok); color:#000;
           padding:8px 16px; border-radius:99px; font-weight:600; opacity:0; transition:opacity .3s; z-index:20; }
</style>
</head>
<body>
<header>
  <h1>معايرة الروبوت</h1>
  <span class="badge" id="state">...</span>
</header>

<main>
  <!-- القراءات الحية -->
  <div class="card">
    <h2>الحساسات (من يسار الروبوت ليمينه)</h2>
    <div class="sensors" id="sensors"></div>
    <div class="bar"><div class="mid"></div><div class="dot" id="dot"></div></div>
    <div class="row"><span>مكان الخط</span><b id="pos">-</b></div>
    <div class="row"><span>المسافة قدام</span><b id="front">-</b></div>
    <div class="row"><span>IR يسار</span><b id="irl">-</b></div>
  </div>

  <!-- الرسم البياني -->
  <div class="card">
    <h2>الانحراف عن الخط (Error)</h2>
    <canvas id="chart"></canvas>
    <div class="legend">الخط الأبيض = النص &nbsp;•&nbsp; فوق = الخط يمين &nbsp;•&nbsp; تحت = الخط يسار &nbsp;•&nbsp; أحمر = ضاع الخط</div>
  </div>

  <div class="tabs">
    <button id="tab-line" class="act" onclick="tab('line')">اللاين فولور</button>
    <button id="tab-maze" onclick="tab('maze')">المتاهة</button>
    <button id="tab-sens" onclick="tab('sens')">الحساسات</button>
    <button id="tab-adv" onclick="tab('adv')">متقدم</button>
  </div>

  <!-- اللاين فولور -->
  <div id="grp-line">
    <div class="card">
      <h2>تشغيل</h2>
      <div class="btns">
        <button class="b pri" onclick="cmd('start_line')">▶ ابدأ لاين فولور</button>
        <button class="b" onclick="cmd('start_maze')">▶ ابدأ المتاهة</button>
      </div>
      <p class="hint">
        طريقة المعايرة: 1) صفّر Kd وKi  2) زِد Kp لين يمسك المنعطفات
        3) لو صار يتمايل زِد Kd شوي شوي  4) زِد السرعة وارجع اضبط Kd.
        Ki غالبا خلوه صفر.
      </p>
    </div>
    <div class="card"><h2>قيم الـ PID</h2><div id="params-line"></div></div>
  </div>

  <!-- المتاهة -->
  <div id="grp-maze" style="display:none">
    <div class="card">
      <h2>اختبارات</h2>
      <div class="btns">
        <button class="b" onclick="cmd('test_straight')">⬆ امش سيدا ثانيتين</button>
        <button class="b pri" onclick="cmd('start_maze')">▶ ابدأ المتاهة</button>
        <button class="b" onclick="cmd('test_left')">↺ لفة 90 يسار</button>
        <button class="b" onclick="cmd('test_right')">↻ لفة 90 يمين</button>
      </div>
      <p class="hint">
        المشي السيدا: لو يميل يسار قلّل تصحيح الموتور اليمين (أو زِد اليسار) والعكس.
        اللفة: عدّل "وقت لفة 90" يسار ويمين كل وحدة لحالها لين تطلع 90 درجة بالضبط (والبطارية مشحونة).
      </p>
    </div>
    <div class="card"><h2>قيم المتاهة</h2><div id="params-maze"></div></div>
  </div>

  <!-- الحساسات -->
  <div id="grp-sens" style="display:none">
    <div class="card">
      <h2>هل الـ IR اليسار بيشوف الجدار؟</h2>
      <div class="chk" id="ircheck">...</div>
      <p class="hint">
        الحساب من "أقصى مسافة للـ IR" و"عرض الممر" و"عرض الروبوت" تحت.
        لو المسافة للجدار أكبر من اللي يشوفه الـ IR، الروبوت بيحسب الجدار فتحة ويلف يسار بالغلط.
        حطوا الروبوت في نص الممر وتأكدوا إن "IR يسار" فوق يقول "جدار".
      </p>
    </div>
    <div class="card"><h2>الحساسات والموتورات</h2><div id="params-sens"></div>
      <p class="hint">أماكن حساسات الخط: بالملي من نص الروبوت، سالب = يسار. قيسوا من النقطة اللي بين الـ LED الشفاف والأسود.</p>
    </div>
  </div>

  <!-- متقدم -->
  <div id="grp-adv" style="display:none">
    <div class="card"><h2>إعدادات متقدمة</h2><div id="params-adv"></div>
      <p class="hint">هذي غالبا ما تحتاجون تغيرونها.</p>
    </div>
  </div>

  <div class="card">
    <h2>الحفظ</h2>
    <div class="btns">
      <button class="b ok" onclick="save()">💾 احفظ في الروبوت</button>
      <button class="b" onclick="reloadSaved()">↩ رجّع المحفوظ</button>
      <button class="b" onclick="defaults()" style="grid-column:span 2">القيم الافتراضية</button>
    </div>
    <p class="hint">التعديلات تتطبق على الروبوت فورا، بس ما تنحفظ لو طفيتوه إلا إذا ضغطتوا "احفظ".</p>
  </div>
</main>

<div class="stop"><button onclick="cmd('stop')">■ وقّف</button></div>
<div id="toast"></div>

<script>
const GROUPS = ['line', 'maze', 'sens', 'adv'];
let PARAMS = [];
let saved = {};
let seq = 0;
let hist = [];
const HIST_MAX = 400;
const timers = {};

function toast(t, color) {
  const el = document.getElementById('toast');
  el.textContent = t;
  el.style.background = color || 'var(--ok)';
  el.style.opacity = 1;
  clearTimeout(el._t);
  el._t = setTimeout(() => el.style.opacity = 0, 1200);
}

function tab(g) {
  for (const x of GROUPS) {
    document.getElementById('grp-' + x).style.display = x === g ? '' : 'none';
    document.getElementById('tab-' + x).classList.toggle('act', x === g);
  }
}

async function cmd(c) {
  try {
    await fetch('/cmd?c=' + c);
    if (c === 'stop') toast('وقف', 'var(--bad)');
  } catch (e) { toast('ما فيه اتصال!', 'var(--bad)'); }
}

function decimals(st) { const s = String(st); return s.includes('.') ? s.split('.')[1].length : 0; }

function render() {
  for (const g of GROUPS) {
    const box = document.getElementById('params-' + g);
    box.innerHTML = '';
    for (const p of PARAMS.filter(p => p.g === g)) {
      const d = decimals(p.st);
      const div = document.createElement('div');
      div.className = 'p';
      div.id = 'p-' + p.k;
      if (p.t === 'b') {
        div.innerHTML = '<div class="tog"><label>' + p.l + '</label>' +
          '<label class="sw"><input type="checkbox"' + (p.v ? ' checked' : '') + '><span></span></label></div>';
        const cb = div.querySelector('input');
        cb.onchange = () => {
          p.v = cb.checked ? 1 : 0;
          div.classList.toggle('changed', saved[p.k] !== p.v);
          send(p.k, p.v);
        };
        box.appendChild(div);
        continue;
      }
      div.innerHTML =
        '<div class="top"><label>' + p.l + '</label>' +
        '<input type="number" step="' + p.st + '" min="' + p.min + '" max="' + p.max + '" value="' + p.v.toFixed(d) + '"></div>' +
        '<div class="ctl"><button class="step">−</button>' +
        '<input type="range" step="' + p.st + '" min="' + p.min + '" max="' + p.max + '" value="' + p.v + '">' +
        '<button class="step">+</button></div>';
      const num = div.querySelector('input[type=number]');
      const rng = div.querySelector('input[type=range]');
      const [minus, plus] = div.querySelectorAll('.step');
      const apply = (v, from) => {
        v = Math.min(p.max, Math.max(p.min, parseFloat(v)));
        if (isNaN(v)) return;
        v = parseFloat(v.toFixed(d));
        p.v = v;
        if (from !== num) num.value = v.toFixed(d);
        if (from !== rng) rng.value = v;
        div.classList.toggle('changed', saved[p.k] !== v);
        send(p.k, v);
        irCheck();
      };
      rng.oninput = () => apply(rng.value, rng);
      num.onchange = () => apply(num.value, num);
      minus.onclick = () => apply(p.v - p.st);
      plus.onclick = () => apply(p.v + p.st);
      box.appendChild(div);
    }
  }
  irCheck();
}

function pv(k) { const p = PARAMS.find(p => p.k === k); return p ? p.v : NaN; }

function irCheck() {
  const el = document.getElementById('ircheck');
  const ir = pv('irmax'), corr = pv('corr'), rw = pv('rwidth');
  if ([ir, corr, rw].some(isNaN)) return;
  const center = (corr - rw) / 2;   // الروبوت في نص الممر
  const worst = corr - rw;          // الروبوت لاصق في الجدار اليمين
  let cls, msg;
  if (center <= 0) {
    cls = 'bad'; msg = 'عرض الروبوت أكبر من عرض الممر! تأكدوا من المقاسات.';
  } else if (worst <= ir) {
    cls = 'good'; msg = '✓ ممتاز: حتى لو الروبوت لصق في الجدار اليمين، الـ IR بيشوف الجدار اليسار.';
  } else if (center <= ir) {
    cls = 'mid'; msg = '⚠ يشوف الجدار وهو في النص، بس لو ابتعد عن اليسار أكثر من <b>' + (ir - center).toFixed(0) +
      ' ملي</b> بيحسبه فتحة. خلوا "امشِ لاصق في الجدار اليسار" شغال (تبويب المتاهة).';
  } else {
    cls = pv('hug') ? 'mid' : 'bad';
    msg = (pv('hug') ? '⚠ ' : '✗ ') + 'الـ IR ما يشوف الجدار لو الروبوت في النص. ' +
      (pv('hug') ? '"امشِ لاصق في الجدار اليسار" شغال، فالروبوت بيمشي على بعد أقل من <b>' + ir.toFixed(0) +
        ' ملي</b> من الجدار. تأكدوا في التجربة إنه ما يبعد عن الجدار ولا يحك فيه.'
      : 'لازم تشغلون "امشِ لاصق في الجدار اليسار" من تبويب المتاهة.');
  }
  el.className = 'chk ' + cls;
  el.innerHTML = 'المسافة للجدار وهو في النص: <b>' + center.toFixed(0) + ' ملي</b><br>' +
    'لو لصق في الجدار اليمين: <b>' + worst.toFixed(0) + ' ملي</b><br>' +
    'أقصى مسافة للـ IR: <b>' + ir.toFixed(0) + ' ملي</b><br><br>' + msg;
}

function send(k, v) {
  clearTimeout(timers[k]);
  timers[k] = setTimeout(() => {
    fetch('/set?' + k + '=' + v).catch(() => toast('ما فيه اتصال!', 'var(--bad)'));
  }, 120);
}

async function loadParams() {
  const r = await fetch('/params');
  PARAMS = await r.json();
  saved = {};
  for (const p of PARAMS) saved[p.k] = p.v;
  render();
}

async function save() {
  await cmd('save');
  for (const p of PARAMS) saved[p.k] = p.v;
  document.querySelectorAll('.p.changed').forEach(e => e.classList.remove('changed'));
  toast('انحفظ ✓');
}
async function reloadSaved() { await cmd('reload'); await loadParams(); toast('رجعنا المحفوظ'); }
async function defaults() {
  if (!confirm('ترجع كل القيم للافتراضي؟ (ما تنحفظ إلا إذا ضغطت احفظ)')) return;
  await cmd('defaults');
  const keep = Object.assign({}, saved);
  await loadParams();
  saved = keep;
  for (const p of PARAMS) document.getElementById('p-' + p.k).classList.toggle('changed', saved[p.k] !== p.v);
}

// ---------- القراءات الحية ----------
const sensorsBox = document.getElementById('sensors');
for (let i = 0; i < 4; i++) {
  const d = document.createElement('div');
  d.className = 's'; d.id = 's' + i; d.textContent = i + 1;
  sensorsBox.appendChild(d);
}

async function poll() {
  try {
    const r = await fetch('/status?since=' + seq);
    const s = await r.json();
    const st = document.getElementById('state');
    st.textContent = s.state;
    st.className = 'badge' + (s.state === 'IDLE' ? '' : ' run');
    s.line.forEach((v, i) => document.getElementById('s' + i).classList.toggle('on', v === 1));
    const dot = document.getElementById('dot');
    if (s.pos === null) {
      document.getElementById('pos').textContent = 'ضاع';
      dot.style.background = 'var(--bad)';
    } else {
      document.getElementById('pos').textContent = s.pos.toFixed(1) + ' mm';
      dot.style.background = 'var(--acc)';
      dot.style.left = (50 + Math.max(-30, Math.min(30, s.pos)) / 30 * 50) + '%';
    }
    document.getElementById('front').textContent = s.front >= 199 ? 'بعيد' : s.front.toFixed(1) + ' cm';
    document.getElementById('irl').textContent = s.irL ? 'جدار' : 'مفتوح';
    if (s.seq < seq) hist = [];          // الروبوت رجع اشتغل من جديد
    seq = s.seq;
    for (const e of s.err) hist.push(e);
    if (hist.length > HIST_MAX) hist = hist.slice(hist.length - HIST_MAX);
    draw();
  } catch (e) {
    const st = document.getElementById('state');
    st.textContent = 'غير متصل';
    st.className = 'badge off';
  }
  setTimeout(poll, 200);
}

function draw() {
  const c = document.getElementById('chart');
  const dpr = window.devicePixelRatio || 1;
  const w = c.clientWidth, h = c.clientHeight;
  if (c.width !== w * dpr) { c.width = w * dpr; c.height = h * dpr; }
  const g = c.getContext('2d');
  g.setTransform(dpr, 0, 0, dpr, 0, 0);
  g.clearRect(0, 0, w, h);
  const R = 30;
  const y = v => h / 2 - (v / R) * (h / 2 - 6);
  g.strokeStyle = '#2a313a'; g.lineWidth = 1;
  for (const v of [-20, -10, 10, 20]) { g.beginPath(); g.moveTo(0, y(v)); g.lineTo(w, y(v)); g.stroke(); }
  g.strokeStyle = '#8b95a3';
  g.beginPath(); g.moveTo(0, h / 2); g.lineTo(w, h / 2); g.stroke();
  const dx = w / HIST_MAX;
  const x0 = w - hist.length * dx;
  g.fillStyle = 'rgba(239,68,68,.35)';
  hist.forEach((v, i) => { if (v === 127) g.fillRect(x0 + i * dx, 0, Math.max(dx, 1), h); });
  g.strokeStyle = '#3b82f6'; g.lineWidth = 2;
  g.beginPath();
  let pen = false;
  hist.forEach((v, i) => {
    if (v === 127) { pen = false; return; }
    const px = x0 + i * dx, py = y(Math.max(-R, Math.min(R, v)));
    if (!pen) { g.moveTo(px, py); pen = true; } else g.lineTo(px, py);
  });
  g.stroke();
}

loadParams().catch(() => toast('ما فيه اتصال!', 'var(--bad)'));
poll();
</script>
</body>
</html>
)rawliteral";

// app.js : only draws the map and talks to the C++ backend. No routing happens here.
const $ = (id) => document.getElementById(id);
let state = null;       // latest map from C++
let mode = 'call';      // 'call' or 'close'
let severity = 1;
let type = 0;           // which emergency type is chosen
let answer = null;      // last dispatch answer

const COLORS = ['#2e8b6e', '#d6453a', '#3f66a8'];            // ambulance, fire truck, police
const VEHICLES = ['Ambulance', 'Fire truck', 'Police car'];
const SEVERITY = ['Critical', 'Serious', 'Minor'];
const SEVERITY_COLORS = ['#f28b80', '#f8bd6b', '#f9e58b'];
const INK = '#4a3b2a';
const ICONS = {                                              // little drawings, centred on 0,0
  'Medical': 'M-3-9h6v6h6v6h-6v6h-6v-6h-6v-6h6z',
  'Fire': 'M0-11C7-3 9 1 7 6C5 11-5 11-7 6C-9 1-5-2-3-5C-2-1 0 0 1-1C2-4 1-8 0-11z',
  'Road accident': 'M-3-10h6l-1 12h-4zM-3 5h6v5h-6z',
  'Robbery': 'M-10-3C-6-8 6-8 10-3C9 6 3 6 0 1C-3 6-9 6-10-3zM-6-2a2 2 0 1 0 .1 0zM6-2a2 2 0 1 0 .1 0z',
  'Gas leak': 'M-7 7a5 5 0 0 1 0-10a7 7 0 0 1 13-2a6 6 0 0 1 1 12z',
  'Pet rescue': 'M0 0c4 0 8 4 6 8c-2 2-4 0-6 0s-4 2-6 0c-2-4 2-8 6-8zM-8-4a3 3 0 1 0 .1 0zM-3-10a3 3 0 1 0 .1 0zM3-10a3 3 0 1 0 .1 0zM8-4a3 3 0 1 0 .1 0z',
};

async function ask(url, options) {
  try {
    const response = await fetch(url, options);
    const data = await response.json();
    if (!response.ok) throw new Error(data.error);
    return data;
  } catch (error) {
    say(error instanceof TypeError ? 'Cannot reach the C++ program. Is the server running?' : error.message);
    return null;
  }
}
const post = (url) => ask(url, { method: 'POST' });
const say = (text) => { $('result').textContent = text; };

// ---------- drawing ----------
function shape(tag, attrs, parent = $('map')) {
  const el = document.createElementNS('http://www.w3.org/2000/svg', tag);
  for (const k in attrs) el.setAttribute(k, attrs[k]);
  parent.appendChild(el);
  return el;
}
function label(x, y, text, size = 17) {
  shape('text', { x, y, 'font-size': size, 'text-anchor': 'middle' }).textContent = text;
}
const round = { fill: 'none', 'stroke-linecap': 'round', 'stroke-linejoin': 'round' };
const outline = { stroke: INK, 'stroke-width': 2.5, 'stroke-linejoin': 'round' };
const pathOf = (points) => points.map((p, i) => (i ? 'L' : 'M') + p[0] + ' ' + p[1]).join('');

function tree(x, y) {
  shape('rect', { x: x - 3, y, width: 6, height: 14, fill: '#8a5a3b' });
  shape('circle', { cx: x, cy: y - 5, r: 12, fill: '#7fa865', ...outline });
  shape('circle', { cx: x - 4, cy: y - 8, r: 2.5, fill: '#e98c7c' });
}
function flower(x, y) {
  [[0,-5],[5,0],[0,5],[-5,0]].forEach(([dx, dy]) => shape('circle', { cx: x + dx, cy: y + dy, r: 4, fill: '#fff6f2' }));
  shape('circle', { cx: x, cy: y, r: 3.5, fill: '#f2b84b' });
}
function station(x, y, service) {
  const wall = ['#fffaf0', '#f09a8a', '#a9c4ec'][service];
  const roof = ['#e58b7b', '#b9463b', '#4a6fb0'][service];
  shape('rect', { x: x - 22, y: y - 22, width: 44, height: 36, rx: 5, fill: wall, ...outline });
  shape('path', { d: `M${x - 28} ${y - 20}L${x} ${y - 42}L${x + 28} ${y - 20}Z`, fill: roof, ...outline });
  const sign = shape('g', { transform: `translate(${x} ${y - 4})` });
  if (service === 0) shape('path', { d: ICONS['Medical'], fill: '#c0392b' }, sign);
  if (service === 1) shape('path', { d: ICONS['Fire'], fill: '#ffd35c', ...outline, 'stroke-width': 1.5 }, sign);
  if (service === 2) shape('path', { d: 'M0-11L3-3H11L5 2L7 10L0 5L-7 10L-5 2L-11-3H-3Z', fill: '#ffd35c', ...outline, 'stroke-width': 1.5 }, sign);
}
function vehicle(service, points) {
  const car = shape('g', {});
  shape('rect', { x: -18, y: -13, width: 36, height: 21, rx: 7, fill: service === 0 ? '#fff' : COLORS[service], ...outline }, car);
  if (service === 0) shape('path', { d: 'M0-10v14M-7-3h14', stroke: '#c0392b', 'stroke-width': 5 }, car);
  else shape('rect', { x: -6, y: -18, width: 12, height: 6, rx: 3, fill: '#ffd35c', ...outline }, car);
  [-9, 9].forEach((x) => shape('circle', { cx: x, cy: 9, r: 5, fill: INK }, car));
  shape('animateMotion', { path: pathOf(points), dur: '6s', repeatCount: 'indefinite' }, car);
}

function draw() {
  $('map').replaceChildren();
  const n = state.nodes;
  shape('path', { d: 'M-20 440C150 380 300 470 480 420S760 370 920 430S1130 450 1220 400', stroke: '#9cc7e4', 'stroke-width': 54, ...round });
  [[130,155],[340,135],[700,140],[860,160],[1040,140],[170,260],[525,262],[1030,278],[160,590],[350,585],[862,612],
   [140,735],[520,705],[1045,710],[865,720],[30,140],[1175,590],[680,242]].forEach(([x, y]) => tree(x, y));
  [[340,255],[690,590],[525,130],[30,590],[340,720],[880,255],[1175,140],[700,720],[30,400],[1170,450]].forEach(([x, y]) => flower(x, y));

  let open = '', shut = '';
  state.roads.forEach((r) => {
    const d = pathOf([[n[r.a].x, n[r.a].y], [n[r.b].x, n[r.b].y]]);
    if (r.closed) shut += d; else open += d;
  });
  shape('path', { d: open + shut, stroke: '#8d9c72', 'stroke-width': 19, ...round });
  shape('path', { d: open + shut, stroke: '#fbf3da', 'stroke-width': 15, ...round });
  if (shut) shape('path', { d: shut, stroke: '#8c2f27', 'stroke-width': 9, 'stroke-dasharray': '4 11', ...round });

  if (answer) {
    answer.coming.forEach((t, i) => shape('path', { d: pathOf(t.points), class: 'route', stroke: COLORS[t.service], 'stroke-width': i ? 6 : 11, ...round }));
    if (answer.hospital) shape('path', { d: pathOf(answer.hospital.points), class: 'route', stroke: '#e0892f', 'stroke-width': 4, ...round });
  }

  state.roads.forEach((r) => {
    const a = n[r.a], b = n[r.b], x = (a.x + b.x) / 2, y = (a.y + b.y) / 2;
    if (r.oneWay) {
      const angle = Math.atan2(b.y - a.y, b.x - a.x) * 180 / Math.PI;
      shape('path', { d: 'M-8-7L8 0L-8 7Z', fill: '#6b5a45', transform: `translate(${x} ${y}) rotate(${angle})` });
    }
    if ($('lengths').checked) label(x, y - 8, r.length + ' m', 14);
  });

  const stationNodes = new Set(state.stations.map((s) => s.node));
  n.forEach((p, i) => { if (!stationNodes.has(i)) shape('circle', { cx: p.x, cy: p.y, r: 9, fill: '#fff', ...outline }); });
  state.stations.forEach((s) => station(n[s.node].x, n[s.node].y, s.service));
  n.forEach((p, i) => label(p.x, p.y + (stationNodes.has(i) ? 33 : 28), p.name));
  state.stations.forEach((s) => label(n[s.node].x, n[s.node].y + 49, `${s.free} of ${s.total} free`, 14));

  state.queue.forEach((e) => {
    const g = shape('g', { transform: `translate(${e.x} ${e.y})` });
    shape('circle', { r: 18, fill: SEVERITY_COLORS[e.severity - 1], ...outline, 'stroke-width': 3 }, g);
    shape('path', { d: ICONS[state.types[e.type]], fill: INK }, g);
    label(e.x, e.y - 23, '#' + e.id, 19);
  });

  if (answer) {
    const spot = answer.coming[0].points.at(-1);
    shape('circle', { cx: spot[0], cy: spot[1], r: 24, fill: 'none', stroke: '#c0392b', 'stroke-width': 4, 'stroke-dasharray': '7 6' });
    answer.coming.forEach((t) => {
      const goesOn = t.service === 0 && answer.hospital;       // ambulance carries on to hospital
      vehicle(t.service, goesOn ? t.points.concat(answer.hospital.points) : t.points);
    });
  }
}

function showQueue() {
  $('queue').replaceChildren(...state.queue.map((e) => {
    const li = document.createElement('li');
    li.textContent = `#${e.id} ${SEVERITY[e.severity - 1]} ${state.types[e.type].toLowerCase()} ${e.where}`;
    return li;
  }));
}

function showActive() {
  const items = state.active.map((m) => {
    const li = document.createElement('li');
    li.textContent = `#${m.id} ${state.types[m.type].toLowerCase()} ${m.where}`;
    const done = document.createElement('button');
    done.textContent = 'Done';
    done.setAttribute('aria-label', `Mark incident ${m.id} as done`);
    done.onclick = () => finish(m.id);
    li.appendChild(done);
    return li;
  });
  $('active').replaceChildren(...items);
}

async function finish(id) {
  const s = await post(`/done?id=${id}`);
  if (!s) return;
  if (answer && answer.id === id) answer = null;
  update(s);
  say(`#${id} is done. Its vehicles are back at their stations.`);
}

// ---------- buttons ----------
function press(buttons, chosen) { buttons.forEach((b) => b.setAttribute('aria-pressed', b === chosen)); }

function showTypes() {
  const buttons = state.types.map((name, i) => {
    const b = document.createElement('button');
    b.textContent = name;
    b.setAttribute('aria-pressed', i === type);
    b.onclick = () => { type = i; press(buttons, b); };
    return b;
  });
  $('types').replaceChildren(...buttons);
}

function update(newState) { state = newState; showQueue(); showActive(); draw(); }

$('modeCall').onclick = () => { mode = 'call'; press([$('modeCall'), $('modeClose')], $('modeCall')); };
$('modeClose').onclick = () => { mode = 'close'; press([$('modeCall'), $('modeClose')], $('modeClose')); };
const levels = [...document.querySelectorAll('[data-sev]')];
levels.forEach((b) => { b.onclick = () => { severity = Number(b.dataset.sev); press(levels, b); }; });
$('lengths').onchange = () => { if (state) draw(); };

$('map').onclick = async (event) => {
  if (!state) return;
  const p = new DOMPoint(event.clientX, event.clientY).matrixTransform($('map').getScreenCTM().inverse());
  const url = mode === 'call' ? `/report?x=${p.x}&y=${p.y}&type=${type}&severity=${severity}` : `/block?x=${p.x}&y=${p.y}`;
  const s = await post(url);
  if (!s) return;
  answer = null;
  update(s);
  say(mode === 'call' ? 'Added to the waiting list.' : 'Road changed. Click it again to undo.');
};

$('send').onclick = async () => {
  const a = await post('/send');
  if (!a) return;
  answer = a.message ? null : a;
  update(a.state);
  const waits = a.skipped.map((k) => `#${k.id} has to wait: ${k.problem}.`);
  if (a.message) return say([a.message, ...waits].join('\n'));
  const trip = (t) => `${Math.round(t.length)} m, about ${(t.length / 1000 / 40 * 60).toFixed(1)} min`;
  const lines = [`#${a.id} ${a.type} ${a.where}`];
  a.coming.forEach((t) => lines.push(`${VEHICLES[t.service]} from ${t.station}: ${trip(t)}`));
  if (a.hospital) lines.push(`Patient goes to ${a.hospital.station}: ${trip(a.hospital)}`);
  lines.push(...waits, 'Times assume 40 km/h.');
  say(lines.join('\n'));
};

$('reset').onclick = async () => {
  const s = await post('/reset');
  if (!s) return;
  answer = null; update(s); say('Fresh town. Pick a type and click a road.');
};

ask('/state').then((s) => { if (s) { state = s; showTypes(); update(s); say('Pick a type and click a road.'); } });

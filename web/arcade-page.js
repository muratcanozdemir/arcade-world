'use strict';
// step: one press is one move, so holding an arrow does not repeat it.
const GAMES = {
  traffic:   { size: 32, rate: 8, live: true,  mode: true,
               help: 'Red cars chase you. Make them crash into each other or into wrecks.' },
  bonk:      { size: 16, rate: 8, help: 'Find the green flag. The walls show only after you walk into them.' },
  sheepdog:  { size: 32, rate: 12, live: true, mode: true,
               help: 'Herd every sheep into the tan pen in the north-east corner.' },
  turfwar:   { size: 24, rate: 8, help: 'Each arrow is one move. Fence the red robot in before it does the same to you.' },
  deadcalm:  { size: 24, rate: 8, step: true, mode: true, act: 'Charge',
               help: 'A silent submarine is near. Each move brings one noisy range. Space drops a depth charge where you are.' },
  lockdown:  { size: 16, rate: 8, step: true, act: 'Barricade',
               help: 'Seal the purple vault from the red crew. Space places or lifts a barricade where you stand.' },
  nightwatch: { size: 16, rate: 8, step: true, max: 32, act: 'Wait',
               help: 'Catch the red thief, who plays perfectly but rests every third turn. Space waits.' },
  gasleak:   { size: 16, rate: 8, step: true,
               help: 'Reach the green exit. A number counts the gas in the eight cells around it. Do not step in gas.' },
  blackice:  { size: 16, rate: 8, step: true, mode: true,
               help: 'Cross to the green flag. On ice a step sometimes slips sideways. Blue is water.' },
  loadingbay: { size: 16, rate: 8, step: true, mode: true, act: 'Wait',
               help: 'Order each robot in turn (the ringed one) to its numbered ring. Space makes it wait. They move together and must not collide.' },
  tugofwar:  { size: 8, min: 8, max: 16, rate: 8, step: true, mode: true,
               help: 'Push the brown blocks into the green row at the top. The red robot pushes them down into the red one.' },
  smugglers: { size: 16, max: 24, rate: 8, step: true, mode: true,
               help: 'Walk to a gate to cross. Its number is what contraband pays there. With straw, you gain if searched.' },
  searchlights: { size: 16, max: 64, rate: 8, step: true, mode: true, act: 'Wait',
               help: 'Reach the tan corner without standing in the light. The lamps turn after each move. Space waits.' },
  cargo:     { size: 16, min: 8, max: 24, rate: 8, step: true, mode: true, act: 'Place', turn: true,
               help: 'Fill the truck. Arrows move the crate, T turns it (four turns pick the next). Space sets it down or lifts one under it.' },
  infestation: { size: 16, max: 64, rate: 8, live: true, mode: true, act: 'Trap',
               help: 'Keep the pests from the tan larder. Space sets a trap where you stand.' },
  towline:   { size: 16, max: 64, rate: 30, live: true, mode: true,
               help: 'Drag the green load to the tan pad. The rope catches on posts, and the load must stay out of the water.' },
  shares:    { size: 16, min: 8, max: 32, rate: 8, step: true, mode: true, act: 'Build', turn: true,
               help: 'Space builds a wall across the pen you are in, along the blue line, into two unequal parts. T turns it. The last to build wins.' },
  draught:   { size: 16, max: 24, rows: 24, rate: 10, live: true, mode: true, act: 'Open',
               help: 'Keep the smoke from the sleepers until the fire is out. Space opens or shuts the door or window you walk at.' },
  round:     { size: 16, max: 64, rate: 8, mode: true,
               help: 'Call at every house and come home. Red houses lose you points after the step shown. Stay within a tenth of the rival.' },
};
const TILE = 24, VIEW_W = 28, VIEW_H = 22;
const COLOURS = ['#fd0', '#e33', '#46f', '#1a3', '#888', '#fff'];
const FLOORS = [null, '#d9c59a', '#ffe58a', '#f4a3a3', '#5b9bd5', '#7a9a2e', '#f3f0e6', '#b9a3e3', '#8b5a2b', '#fff3b0',
  '#c9894a', '#6f9e6f', '#7d8fc9', '#c96f7d', '#b7a14a', '#8c7bb0'];
const KEYS = { ArrowRight: 0, ArrowLeft: 1, ArrowUp: 2, ArrowDown: 3 };
// A finger has no arrow keys: a touch screen gets buttons and a board that fits it.
const TOUCH = matchMedia('(pointer: coarse)').matches;

const $ = id => document.getElementById(id);
const ctx = $('board').getContext('2d');
const mini = $('mini').getContext('2d');
let ready = false, latched = -1, held = -1, started = false, timer = 0;

var Module = {
  onRuntimeInitialized() { ready = true; newGame(); },
};

function call(name, ...args) { return Module['_' + name](...args); }

function newGame() {
  if (!ready) return;
  const name = $('game').value, info = GAMES[name];
  const min = info.min || 16, max = info.max || 256;
  for (const o of $('size').options) o.disabled = Number(o.value) < min || Number(o.value) > max;
  if ($('size').selectedOptions[0].disabled) $('size').value = String(info.size);
  const bytes = new TextEncoder().encode(name + '\0');
  const ptr = Module._malloc(bytes.length);
  Module.HEAPU8.set(bytes, ptr);
  const seed = Number(new URLSearchParams(location.search).get('seed')) || (Math.random() * 0xffffffff) >>> 0;
  call('start', ptr, Number($('size').value), seed);
  Module._free(ptr);
  call('setOverlay', $('overlay').checked ? 1 : 0);
  $('mode').hidden = !info.mode;
  $('help').textContent = TOUCH && info.act
    ? info.help.replace('Space', `The ${info.act} button`).replace(/\bT turns/, 'the Turn button turns')
    : info.help;
  $('act').textContent = info.act || '';
  $('act').hidden = !info.act;
  $('turn').hidden = !(TOUCH && info.turn);
  latched = held = -1;
  started = !info.live;
  clearInterval(timer);
  timer = setInterval(step, 1000 / info.rate);
  draw();
}

function step() {
  const key = latched >= 0 ? latched : held;
  latched = -1;
  if (key >= 0) started = true;
  // A live game waits for the first arrow. Bonk's maze replay needs no key.
  if (!started) return;
  call('tick', key);
  draw();
}

// How many cells of the world the board shows. A phone shows fewer, so that they
// stay large enough to read and the arrow buttons stay on the screen.
function view() {
  // A game that is planned over the whole world may ask for more rows.
  if (!TOUCH) return [VIEW_W, GAMES[$('game').value].rows || VIEW_H];
  const clamp = (v, lo, hi) => Math.max(lo, Math.min(Math.floor(v), hi));
  // On its side, the arrows sit beside the board, so it must leave them room.
  if (innerWidth > innerHeight) return [clamp((innerWidth - 360) / TILE, 12, VIEW_W), 12];
  const cols = clamp((innerWidth - 16) / 22, 16, VIEW_W);
  const cell = Math.min(TILE, (innerWidth - 16) / cols);
  // In the book's frame innerHeight can exceed what the phone shows at once.
  const tall = Math.min(innerHeight, screen.height - 160);
  return [cols, clamp((tall - 300) / cell, 12, VIEW_H)];
}

function draw() {
  call('build');
  const w = call('width'), h = call('height'), focus = call('focusCell');
  const [cols, rows] = view();
  const vw = Math.min(w, cols), vh = Math.min(h, rows);
  const board = $('board');
  if (board.width !== vw * TILE || board.height !== vh * TILE) {
    board.width = vw * TILE;
    board.height = vh * TILE;
  }
  // A small world is drawn larger, as far as the screen allows.
  const cell = vw <= 10 ? Math.min(48, (innerWidth - 16) / vw, Math.max(TILE, (innerHeight - 100) / vh)) : 0;
  board.style.width = cell ? `${Math.floor(vw * cell)}px` : '';
  const clamp = (v, max) => Math.max(0, Math.min(v, max));
  const left = clamp((focus % w) - (vw >> 1), w - vw);
  const bottom = clamp(Math.floor(focus / w) - (vh >> 1), h - vh);
  // World y grows northwards, canvas y downwards.
  const px = x => (x - left) * TILE;
  const py = y => (vh - 1 - (y - bottom)) * TILE;

  const floors = call('floorData'), walls = call('wallData');
  ctx.fillStyle = '#ddd';
  ctx.fillRect(0, 0, board.width, board.height);
  ctx.strokeStyle = '#333';
  ctx.lineWidth = 3;
  ctx.beginPath();
  for (let y = bottom; y < bottom + vh; y++) {
    for (let x = left; x < left + vw; x++) {
      const c = y * w + x, floor = Module.HEAPU8[floors + c], wall = Module.HEAPU8[walls + c];
      if (floor) { ctx.fillStyle = FLOORS[floor]; ctx.fillRect(px(x), py(y), TILE, TILE); }
      else { ctx.fillStyle = '#bbb'; ctx.fillRect(px(x), py(y), 1, 1); }
      const X = px(x), Y = py(y);
      if (wall & 1) { ctx.moveTo(X + TILE, Y); ctx.lineTo(X + TILE, Y + TILE); }
      if (wall & 2) { ctx.moveTo(X, Y); ctx.lineTo(X, Y + TILE); }
      if (wall & 4) { ctx.moveTo(X, Y); ctx.lineTo(X + TILE, Y); }
      if (wall & 8) { ctx.moveTo(X, Y + TILE); ctx.lineTo(X + TILE, Y + TILE); }
    }
  }
  ctx.stroke();

  const floats = (ptr, n) => Module.HEAPF32.subarray(ptr >> 2, (ptr >> 2) + n);
  const sprites = floats(call('spriteData'), call('spriteLength'));
  const marks = floats(call('markData'), call('markLength'));
  const mid = TILE / 2;
  // Filled shapes lie under the other marks. One that names a colour is solid.
  ctx.lineWidth = 1;
  ctx.strokeStyle = '#000';
  for (let i = 0; i < marks.length; i += 5) {
    if (marks[i] !== 5) continue;
    ctx.beginPath();
    ctx.moveTo(px(marks[i + 1]) + mid, py(marks[i + 2]) + mid);
    for (let k = i + 5; marks[k] === 6; k += 5) ctx.lineTo(px(marks[k + 1]) + mid, py(marks[k + 2]) + mid);
    ctx.closePath();
    ctx.fillStyle = marks[i + 3] ? FLOORS[marks[i + 3]] : 'rgba(255,200,0,0.3)';
    ctx.fill();
    if (marks[i + 3]) ctx.stroke();
  }
  for (let i = 0; i < marks.length; i += 5) {
    const [kind, x, y, a, b] = marks.subarray(i, i + 5);
    const X = px(x) + mid, Y = py(y) + mid;
    ctx.lineWidth = 2;
    ctx.strokeStyle = '#06c';
    // A tint is blue, or grey smoke if it is negative.
    if (kind === 0) { ctx.fillStyle = a < 0 ? `rgba(50,50,50,${-a})` : `rgba(0,110,220,${a})`; ctx.fillRect(px(x), py(y), TILE, TILE); }
    else if (kind === 1) { ctx.fillStyle = '#a40'; ctx.beginPath(); ctx.arc(X, Y, a * TILE, 0, 7); ctx.fill(); }
    else if (kind === 2) { ctx.beginPath(); ctx.moveTo(X, Y); ctx.lineTo(px(a) + mid, py(b) + mid); ctx.stroke(); }
    else if (kind === 3) { ctx.beginPath(); ctx.arc(X, Y, a * TILE, 0, 7); ctx.stroke(); }
  }
  for (let i = 0; i < sprites.length; i += 4) {
    ctx.fillStyle = COLOURS[sprites[i + 2]];
    ctx.strokeStyle = '#000';
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.arc(px(sprites[i]) + mid, py(sprites[i + 1]) + mid, sprites[i + 2] === 5 ? 7 : 10, 0, 7);
    ctx.fill();
    ctx.stroke();
  }
  // Numbers go on top of the robots.
  ctx.fillStyle = '#036';
  ctx.font = 'bold 11px sans-serif';
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  for (let i = 0; i < marks.length; i += 5)
    if (marks[i] === 4) ctx.fillText(marks[i + 3], px(marks[i + 1]) + mid, py(marks[i + 2]) + mid);

  drawMini(w, h, floors, sprites, left, bottom, vw, vh);
  const end = call('result');
  $('status').textContent = (end === 1 ? 'You won. ' : end === 2 ? 'You lost. ' : '') +
    Module.UTF8ToString(call('statusText'));
}

// The whole world, one pixel per cell, when it does not fit on the board.
function drawMini(w, h, floors, sprites, left, bottom, vw, vh) {
  const canvas = $('mini');
  canvas.hidden = w === vw && h === vh;
  if (canvas.hidden) return;
  if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
  const image = mini.createImageData(w, h);
  const rgb = [[220, 220, 220], [217, 197, 154], [255, 200, 0], [220, 60, 60], [91, 155, 213],
    [122, 154, 46], [250, 248, 240], [185, 163, 227], [139, 90, 43], [255, 243, 176],
    [201, 137, 74], [111, 158, 111], [125, 143, 201], [201, 111, 125], [183, 161, 74], [140, 123, 176]];
  const put = (x, y, c) => image.data.set([...c, 255], ((h - 1 - y) * w + x) * 4);
  for (let y = 0; y < h; y++)
    for (let x = 0; x < w; x++) put(x, y, rgb[Module.HEAPU8[floors + y * w + x]]);
  const dots = [[180, 140, 0], [220, 30, 30], [50, 80, 255], [20, 140, 40], [110, 110, 110], [255, 255, 255]];
  for (let i = 0; i < sprites.length; i += 4)
    put(Math.round(sprites[i]), Math.round(sprites[i + 1]), dots[sprites[i + 2]]);
  mini.putImageData(image, 0, 0);
  mini.strokeStyle = '#000';
  mini.lineWidth = 1;
  mini.strokeRect(left + 0.5, h - bottom - vh + 0.5, vw - 1, vh - 1);
}

// One press from a key or a button. A step game does not repeat while it is held.
function press(dir) {
  latched = dir;
  held = GAMES[$('game').value].step ? -1 : dir;
}
function release(dir) { if (held === dir) held = -1; }

function act() { if (ready) { started = true; call('act'); draw(); } }
function rotate() { if (ready) { started = true; call('rotate'); draw(); } }
function toggleMode() { if (ready && !$('mode').hidden) { call('toggleMode'); draw(); } }
function toggleOverlay() { if (ready) { call('setOverlay', $('overlay').checked ? 1 : 0); draw(); } }

const query = new URLSearchParams(location.search);
if (GAMES[query.get('game')]) $('game').value = query.get('game');
$('size').value = String(GAMES[$('game').value].size);
if ([...$('size').options].some(o => o.value === query.get('size'))) $('size').value = query.get('size');
$('overlay').checked = query.has('overlay');

$('game').addEventListener('change', () => { $('size').value = String(GAMES[$('game').value].size); newGame(); });
$('size').addEventListener('change', newGame);
$('again').addEventListener('click', newGame);
$('overlay').addEventListener('change', toggleOverlay);
$('mode').addEventListener('click', toggleMode);

addEventListener('keydown', e => {
  if (e.ctrlKey || e.metaKey || e.altKey) return;
  if (e.key in KEYS) {
    e.preventDefault();   // the arrows must not scroll the page or change a list
    if (e.repeat) held = GAMES[$('game').value].step ? -1 : KEYS[e.key];
    else press(KEYS[e.key]);
  } else if (e.key === ' ') {
    e.preventDefault();   // nor must space press a button or open a list
    if (!e.repeat) act();
  } else if (e.key === 't' || e.key === 'T') rotate();
  else if (e.key === 'r' || e.key === 'R') newGame();
  else if (e.key === 'f' || e.key === 'F') toggleMode();
  else if (e.key === 'o' || e.key === 'O') { $('overlay').checked = !$('overlay').checked; toggleOverlay(); }
});
addEventListener('keyup', e => {
  if (e.key === ' ') e.preventDefault();   // a focused button clicks on release
  release(KEYS[e.key]);
});
addEventListener('blur', () => { held = -1; });

$('pad').hidden = !TOUCH;
// On a phone the help goes under the arrows, so that they stay on the screen.
if (TOUCH) {
  $('turn').after($('help'));
  // Nor are there letter keys to name.
  for (const e of [$('again'), $('mode'), $('overlay').parentNode])
    e.lastChild.textContent = e.lastChild.textContent.replace(/ \([ROF]\)/, '');
}
$('turn').addEventListener('click', rotate);
for (const button of $('pad').querySelectorAll('button')) {
  const dir = button.dataset.dir === undefined ? -1 : Number(button.dataset.dir);
  const down = () => dir < 0 ? act() : press(dir);
  button.addEventListener('pointerdown', e => { e.preventDefault(); down(); });
  // Enter on a focused button: a click with no pointer behind it.
  button.addEventListener('click', e => { if (!e.detail) { down(); release(dir); } });
  for (const up of ['pointerup', 'pointercancel', 'pointerleave'])
    button.addEventListener(up, () => release(dir));
}
$('pad').addEventListener('contextmenu', e => e.preventDefault());   // a long press
addEventListener('resize', () => { if (ready) draw(); });

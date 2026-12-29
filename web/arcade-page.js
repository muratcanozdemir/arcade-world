'use strict';
// step: one press is one move, so holding an arrow does not repeat it.
const GAMES = {
  traffic:   { size: 32, rate: 8, live: true,  mode: true,
               help: 'Red cars chase you. Make them crash into each other or into wrecks.' },
  bonk:      { size: 16, rate: 8, help: 'Find the green flag. The walls show only after you walk into them.' },
  sheepdog:  { size: 32, rate: 12, live: true, mode: true,
               help: 'Herd every sheep into the tan pen in the north-east corner.' },
  turfwar:   { size: 24, rate: 8, help: 'Each arrow is one move. Fence the red robot in before it does the same to you.' },
  deadcalm:  { size: 24, rate: 8, step: true, mode: true,
               help: 'A silent submarine is near. Each move brings one noisy range. Space drops a depth charge where you are.' },
  lockdown:  { size: 16, rate: 8, step: true,
               help: 'Seal the purple vault from the red crew. Space places or lifts a barricade where you stand.' },
  nightwatch: { size: 16, rate: 8, step: true, max: 32,
               help: 'Catch the red thief, who plays perfectly but rests every third turn. Space waits.' },
  gasleak:   { size: 16, rate: 8, step: true,
               help: 'Reach the green exit. A number counts the gas in the eight cells around it. Do not step in gas.' },
  blackice:  { size: 16, rate: 8, step: true, mode: true,
               help: 'Cross to the green flag. On ice a step sometimes slips sideways. Blue is water.' },
  loadingbay: { size: 16, rate: 8, step: true, mode: true,
               help: 'Order each robot in turn (the ringed one) to its numbered ring. Space makes it wait. They move together and must not collide.' },
};
const TILE = 24, VIEW_W = 28, VIEW_H = 22;
const COLOURS = ['#fd0', '#e33', '#46f', '#1a3', '#888', '#fff'];
const FLOORS = [null, '#d9c59a', '#ffe58a', '#f4a3a3', '#5b9bd5', '#7a9a2e', '#f3f0e6', '#b9a3e3', '#8b5a2b'];
const KEYS = { ArrowRight: 0, ArrowLeft: 1, ArrowUp: 2, ArrowDown: 3 };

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
  for (const o of $('size').options) o.disabled = Number(o.value) > (info.max || 256);
  if (Number($('size').value) > (info.max || 256)) $('size').value = String(info.max);
  const bytes = new TextEncoder().encode(name + '\0');
  const ptr = Module._malloc(bytes.length);
  Module.HEAPU8.set(bytes, ptr);
  const seed = Number(new URLSearchParams(location.search).get('seed')) || (Math.random() * 0xffffffff) >>> 0;
  call('start', ptr, Number($('size').value), seed);
  Module._free(ptr);
  call('setOverlay', $('overlay').checked ? 1 : 0);
  $('mode').hidden = !info.mode;
  $('help').textContent = info.help;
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

function draw() {
  call('build');
  const w = call('width'), h = call('height'), focus = call('focusCell');
  const vw = Math.min(w, VIEW_W), vh = Math.min(h, VIEW_H);
  const board = $('board');
  if (board.width !== vw * TILE || board.height !== vh * TILE) {
    board.width = vw * TILE;
    board.height = vh * TILE;
  }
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
  for (let i = 0; i < marks.length; i += 5) {
    const [kind, x, y, a, b] = marks.subarray(i, i + 5);
    const X = px(x) + mid, Y = py(y) + mid;
    ctx.lineWidth = 2;
    ctx.strokeStyle = '#06c';
    if (kind === 0) { ctx.fillStyle = `rgba(0,110,220,${a})`; ctx.fillRect(px(x), py(y), TILE, TILE); }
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
    [122, 154, 46], [250, 248, 240], [185, 163, 227], [139, 90, 43]];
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

function act() { if (ready) { started = true; call('act'); draw(); } }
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
    if (!e.repeat) latched = KEYS[e.key];
    held = GAMES[$('game').value].step ? -1 : KEYS[e.key];
  } else if (e.key === ' ') {
    e.preventDefault();   // nor must space press a button or open a list
    if (!e.repeat) act();
  } else if (e.key === 'r' || e.key === 'R') newGame();
  else if (e.key === 'f' || e.key === 'F') toggleMode();
  else if (e.key === 'o' || e.key === 'O') { $('overlay').checked = !$('overlay').checked; toggleOverlay(); }
});
addEventListener('keyup', e => {
  if (e.key === ' ') e.preventDefault();   // a focused button clicks on release
  if (KEYS[e.key] === held) held = -1;
});
addEventListener('blur', () => { held = -1; });

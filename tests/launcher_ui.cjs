// Run the shipped script against real DOM controls with a deterministic pad and SSE feed.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {pathToFileURL} = require('node:url');
const {execFileSync} = require('node:child_process');
const html = fs.readFileSync(path.join(__dirname, '../tools/launcher/ui/index.html'), 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
execFileSync(process.execPath, ['--check'], {input: script});
const fixture = JSON.parse(fs.readFileSync(0, 'utf8'));

function check() {
  const byId = id => document.getElementById(id);
  const ok = (condition, message) => { if (!condition) throw Error(message); };
  const actions = [];
  let feed, frame, polls = 0;
  window.EventSource = class { constructor() { feed = this; } };
  window.fetch = async (url, opts) => {
    actions.push(url);
    return {ok:true, json:async () => fixture};
  };
  window.requestAnimationFrame = fn => { frame = fn; };
  const pad = {index:0, connected:true, buttons:[], axes:[0,0]};
  navigator.getGamepads = () => { polls++; return [null, pad]; };
  function tick(time, button, x=0, y=0) {
    pad.axes = [x,y];
    pad.buttons = Array.from({length:16}, (_,i) => ({pressed:button===i}));
    frame(time);
  }
  const emit = patch => feed.onmessage({data: JSON.stringify({...fixture, ...patch})});
  const focus = () => document.activeElement.dataset.focusId;

  window.addEventListener('load', () => {
    try {
      emit({env:{...fixture.env, platform:'win32'}, mutualModels:2});
      ok(!byId('solo').disabled && !byId('couch').disabled, 'Windows local lobbies available');
      ok(byId('models').textContent === '7 Pro AI', 'Plus roster count');
      emit({});
      tick(0);
      ok(focus() === 'host', 'initial focus');
      tick(10, null, .55);
      ok(focus() === 'room-code', 'stick moves to join input');
      tick(359, null, .42);
      ok(focus() === 'room-code', 'no early repeat');
      tick(360, null, .42);
      ok(focus() === 'join', '350 ms repeat with hysteresis');
      tick(484, null, .45);
      ok(focus() === 'join', 'steady repeat waits 125 ms');
      tick(485, null, .45);
      ok(focus() !== 'join', 'steady repeat');
      byId('join').focus();
      tick(486, null, -.2);
      tick(487, 14);
      ok(focus() === 'room-code', 'd-pad left');
      const input = document.activeElement;
      input.value = 'AB23';
      input.setSelectionRange(1, 3);
      emit({statusText:'update'});
      ok(input === document.activeElement && input.value === 'AB23' && input.selectionStart === 1,
         'draft, selection and DOM focus survive SSE');
      byId('setup').click();
      const disc = byId('pref-disc');
      disc.focus();
      disc.value = '/new/disc.iso';
      disc.dispatchEvent(new Event('input', {bubbles:true}));
      emit({});
      ok(disc === document.activeElement && disc.value === '/new/disc.iso', 'setup stays open with draft');
      document.dispatchEvent(new KeyboardEvent('keydown', {key:'Escape'}));
      tick(500, 9);
      emit({view:'connecting', playKind:'host'});
      tick(510, 9);
      emit({view:'lobby', playKind:'host', peerConnected:true});
      tick(520, 9);
      ok(!actions.length, 'held Start cannot ready on entering lobby');
      tick(530);
      tick(540, 9);
      tick(1200, 9);
      ok(actions.length === 1 && actions[0] === '/api/ready', 'Start is edge triggered');
      emit({view:'playing'});
      const before = polls;
      tick(1210);
      ok(polls === before, 'no gamepad polling while playing');
      emit({view:'lobby', playKind:'join', peerConnected:true, lastChanged:['items']});
      tick(1220, 9);
      ok(actions.length === 1, 'held Start cannot ready on return');
      tick(1230);
      tick(1240, 3);
      ok(!byId('custom').hidden && byId('rivals').disabled && byId('mode-allstar').disabled,
         'guest can review but cannot edit');
      ok(byId('changed').textContent.includes('Items'), 'guest sees host changes');
      tick(1250);
      tick(1260, 5);
      ok(actions.length === 1, 'guest shoulder cannot edit');
      emit({view:'lobby', playKind:'solo'});
      byId('seed').focus();
      byId('seed').value = '123';
      const scroll = window.scrollY;
      emit({view:'lobby', playKind:'solo', statusText:'ping'});
      ok(!byId('custom').hidden && focus() === 'seed' && byId('seed').value === '123' && window.scrollY === scroll,
         'customize stays open with focus, scroll and draft');
      tick(1270);
      tick(1280, 1);
      ok(byId('custom').hidden, 'B collapses Customize');
      tick(1290);
      tick(1300, 5);
      ok(focus() === 'mode-doubles' && actions.at(-1) === '/api/config', 'R cycles forward');
      tick(1310);
      tick(1320, 4);
      ok(focus() === 'mode-roguelike', 'L wraps backward');
      tick(1330);
      tick(1340, 3);
      ok(focus() === 'rivals', 'Y enters rules');
      document.dispatchEvent(new KeyboardEvent('keydown', {key:'ArrowDown'}));
      ok(focus() === 'lineup' && byId('help').textContent.includes('third fight'), 'arrow and contextual help');
      document.dispatchEvent(new KeyboardEvent('keydown', {key:'Escape'}));
      ok(focus() === 'customize', 'Escape returns focus');
      tick(1350);
      tick(1360, 0);
      ok(focus() === 'rivals', 'A confirms');
      ok([...byId('stages').options].some(o => o.value === 'chaos' && o.text === 'Classic Chaos'),
         'Classic Chaos is selectable');
      for (const [id, detail] of [['stages', 'Classic Chaos'], ['blitz', '60%'], ['hyper', '35%']]) {
        const input = byId(id);
        ok(!input.disabled && (id === 'stages' || input.checked), id + ' available by default');
        input.focus();
        ok(byId('help').textContent.includes(detail), id + ' contextual help');
      }
      document.body.textContent = 'PASS';
    } catch (error) { document.body.textContent = String(error.stack); }
  });
}

const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'launcher-ui-'));
try {
  const file = path.join(dir, 'test.html');
  fs.writeFileSync(file, html.replace('<script>', () =>
    '<script>const fixture=' + JSON.stringify(fixture) + ';(' + check.toString() + ')();</script><script>'));
  const result = execFileSync(process.argv[2], ['--headless', '--disable-gpu', '--disable-background-networking',
    '--no-first-run', '--user-data-dir=' + path.join(dir, 'profile'), '--window-size=1040,760',
    '--dump-dom', pathToFileURL(file).href], {encoding:'utf8', timeout:15000});
  assert.match(result.match(/<body[^>]*>([\s\S]*?)<\/body>/)[1].slice(0, 500), /^PASS$/);
} finally { fs.rmSync(dir, {recursive:true, force:true, maxRetries:3}); }

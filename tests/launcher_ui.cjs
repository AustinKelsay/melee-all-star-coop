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
  const actions = [], bodies = [], tones = [];
  const errors = [];
  window.addEventListener('error', e => errors.push(e.message));
  window.addEventListener('unhandledrejection', e => errors.push(String(e.reason)));
  console.error = (...args) => errors.push(args.join(' '));
  let copied, denyClipboard = false, hasRecords = false;
  const career = () => ({
    byMode: fixture.career.byMode,
    roguelikeBuilds: hasRecords ? fixture.career.roguelikeBuilds : [],
    totals: {runs:+hasRecords, clears:+hasRecords, fights:hasRecords ? 7 : 0, bestProgress:hasRecords ? 7 : 0},
    medals: fixture.career.medals.map((m,i) => ({...m,earned:hasRecords && !i})),
    finales: ['Elite','Encore','Boss Duo'].map((name,i) => ({name, cleared:hasRecords && i===2})),
    clearWall: {total:26, clearedCount:+hasRecords, mask:hasRecords ? 4 : 0,
      fighters:fixture.catalog.partners.map(({id,label}) => ({id,name:label,cleared:hasRecords && id===2}))},
    sky: {current:0, options:['Starlight','Aurora','Sunrise','Eclipse','Golden Zenith'].map((name,id) =>
      ({id,name,unlocked:!id || (hasRecords && id===1),unlockHint:'Earn medal '+id}))},
    recentRuns: hasRecords ? fixture.career.recentRuns : [],
    latestRunCard: hasRecords ? fixture.career.latestRunCard : null,
    personalBests: hasRecords ? Array(20).fill('Solo · 7/7 · seed 12') : []
  });
  Object.defineProperty(navigator, 'clipboard', {value:{writeText: async text => {
    if (denyClipboard) throw Error('denied');
    copied = text;
  }}});
  window.AudioContext = class {
    state = 'running';
    currentTime = 1;
    createOscillator() {
      return {frequency:{}, connect(){}, start(){tones.push(this.frequency.value);}, stop(){}};
    }
    createGain() {
      return {gain:{setValueAtTime(){}, exponentialRampToValueAtTime(){}}, connect(){}};
    }
  };
  // No real USB access. Feed the same 37-byte port-four reports as the native reader.
  let readPacket, closeDevice;
  const adapter = {
    configuration:{interfaces:[{interfaceNumber:0,alternate:{endpoints:[
      {direction:'in',type:'interrupt',endpointNumber:1},
      {direction:'out',type:'interrupt',endpointNumber:2}
    ]}}]},
    async open(){this.opened = true;},
    async claimInterface(n){ok(n === 0, 'claim active interface');},
    async transferOut(n,data){ok(n === 2 && data[0] === 0x13, 'start adapter'); return {status:'ok'};},
    async transferIn(n,size){
      ok(n === 1 && size === 37, 'read report size');
      return new Promise(resolve => readPacket = resolve);
    },
    async close(){
      await new Promise(resolve => closeDevice = resolve);
      this.opened = false;
      readPacket({status:'stall'});
    }
  };
  Object.defineProperty(navigator,'usb',{value:{
    async requestDevice({filters:[filter]}) {
      ok(filter.vendorId === 0x057e && filter.productId === 0x0337, 'Nintendo filter');
      return adapter;
    }
  }});
  const packet = async (a,b) => {
    const report = new Uint8Array(37);
    report[0] = 0x21;
    report.set([0x14,a,b,128,127,130,129,25,27],28);
    readPacket({status:'ok',data:new DataView(report.buffer)});
    await settle();
  };
  let feed, frame, polls = 0;
  window.EventSource = class { constructor() { feed = this; } };
  window.fetch = async (url, opts) => {
    if (url === '/api/records') {
      ok(!opts.body && (!opts.method || opts.method === 'GET') && opts.headers['X-Launcher-Token'], 'authenticated GET');
      return {ok:true, json:async () => career()};
    }
    actions.push(url);
    bodies.push(JSON.parse(opts.body));
    if (url.startsWith('/api/install-') || url === '/api/bench-ai') {
      ok(opts.method === 'POST' && opts.headers['X-Launcher-Token'], 'authenticated install');
    }
    if (url === '/api/sky') return {ok:true, json:async () => ({sky:{...career().sky,current:bodies.at(-1).sky}})};
    if (url === '/api/open-replays') return {ok:true, json:async () => ({ok:true,message:'Opening folder'})};
    if (url === '/api/open-guide') return {ok:true, json:async () => ({ok:false, message:'Player Guide not found'})};
    const result = url === '/api/report' ? {ok:true, path:'/dist/Last-Heart-Report.txt', summary:'1 Run'} :
      url === '/api/run-code/copy' ? {code:'LHRUN.1.test',rev:2} : fixture;
    return {ok:true, json:async () => result};
  };
  window.requestAnimationFrame = fn => { frame = fn; };
  const pad = {id:"Test Pad", index:0, connected:true, buttons:[], axes:[0,0]};
  navigator.getGamepads = () => { polls++; return [null, pad]; };
  function tick(time, button, x=0, y=0) {
    pad.axes = [x,y];
    pad.buttons = Array.from({length:16}, (_,i) => ({pressed:button===i}));
    frame(time);
  }
  const emit = patch => feed.onmessage({data: JSON.stringify({...fixture, ...patch})});
  const focus = () => document.activeElement.dataset.focusId;

  const key = key => document.dispatchEvent(new KeyboardEvent('keydown', {key}));
  async function settle() { for (let i=0; i<8; i++) await Promise.resolve(); }
  window.addEventListener('load', async () => {
    try {
      emit({env:{...fixture.env, platform:'win32'}, mutualModels:2});
      ok(!byId('solo').disabled && !byId('couch').disabled, 'Windows local lobbies available');
      ok(byId('models').textContent === '7 Pro AI', 'Plus roster count');
      emit({});
      tick(0);
      ok(focus() === 'host', 'initial focus');
      const visible = id => !!byId(id).getClientRects().length;
      ok(!visible('host-direct') && !visible('room-code'), 'home hides connection details');
      key('ArrowDown');
      ok(focus() === 'join-room' && byId('home-description').textContent.includes('code'), 'join explained');
      key('Enter');
      ok(focus() === 'room-code', 'join opens entry');
      key('Escape');
      ok(focus() === 'join-room' && !visible('room-code'), 'back closes entry');
      tick(9);
      tick(10, null, 0, .55);
      ok(focus() === 'solo', 'stick moves to solo');
      tick(359, null, 0, .42);
      ok(focus() === 'solo', 'no early repeat');
      tick(360, null, 0, .42);
      ok(focus() === 'couch', '350 ms repeat with hysteresis');
      tick(484, null, 0, .45);
      ok(focus() === 'couch', 'steady repeat waits 125 ms');
      tick(485, null, 0, .45);
      ok(focus() === 'direct', 'steady repeat');
      key('Enter');
      ok(focus() === 'host-direct', 'direct code fallback available');
      key('Escape');
      byId('join-room').click();
      byId('join').focus();
      tick(486, null, -.2);
      tick(487, 12);
      ok(focus() === 'room-code', 'd-pad up');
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
      key('Escape');
      byId('host').focus();
      key('ArrowUp');
      ok(focus() === 'career', 'Career reachable from Home, found '+focus());
      tick(490);
      tick(491,0);
      await settle();
      ok(byId('career-drawer').open && focus() === 'career-done', 'Career opens by pad');
      ok(!visible('latest-card') && byId('wall-count').textContent.includes('0/26') && byId('best-list').textContent.includes('campaign fight'),
         'empty wall and first fight guidance');
      tick(492);
      tick(493,1);
      ok(focus() === 'career' && !byId('career-drawer').open, 'B returns to Career button');
      tick(500, 9);
      emit({view:'connecting', playKind:'host'});
      tick(510, 9);
      emit({view:'lobby', playKind:'host', peerConnected:true});
      ok(focus() === 'start' && !visible('daily') && !visible('rivals'), 'start first, settings collapsed');
      ok(byId('extras-button').getBoundingClientRect().bottom < byId('hints').getBoundingClientRect().top,
         'all primary choices clear the footer '+innerHeight+' '+byId('extras-button').getBoundingClientRect().bottom+' '+byId('hints').getBoundingClientRect().top);
      key('ArrowDown');
      ok(focus() === 'mode' && byId('tip').textContent.includes('Changing mode'), 'mode explains rules reset');
      key('ArrowDown');
      ok(focus() === 'length' && byId('tip').textContent.includes('Hearts'), 'length explains Hearts');
      key('ArrowDown');
      ok(focus() === 'difficulty' && byId('tip').textContent.includes('continue'), 'difficulty explains retries');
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
      byId('career').focus();
      hasRecords = true;
      tick(1221);
      tick(1222,0);
      await settle();
      ok(byId('by-mode').children.length === 4 && byId('by-mode').textContent.includes('Boss Rush') &&
         byId('medals').textContent.includes('Boss Slayer'), 'four campaigns and Boss Slayer');
      ok(byId('medals').children.length === 9 && byId('medals').querySelectorAll('.earned').length === 1 &&
         byId('finales').children.length === 3 && byId('finales').querySelector('.earned').textContent.includes('Boss Duo'),
         'earned career awards');
      ok(byId('wall').children.length === 26 && byId('wall').querySelectorAll('.earned').length === 1 &&
         byId('wall').querySelector('.earned').textContent.includes('Fox') &&
         byId('wall-count').textContent.includes('1/26'), 'all fighters and correct clear');
      ok(byId('career-body').scrollWidth === byId('career-body').clientWidth, 'career fits drawer width');
      ok(byId('best-list').textContent.includes('seed 12') && byId('totals').textContent.includes('7'), 'bests and totals');
      ok(byId('load-seed-0').disabled && byId('recent-runs').textContent.includes('Fox'), 'guest reviews runs');
      ok(byId('sky-2').disabled && byId('sky-2').textContent.includes('Earn medal 2'), 'locked sky hint');
      const careerBody = byId('career-body');
      careerBody.style.maxHeight = '110px';
      byId('overview-tab').focus();
      key('ArrowDown');
      ok(careerBody.scrollTop > 0 && focus() === 'overview-tab', 'Down pans Overview');
      key('ArrowUp');
      ok(careerBody.scrollTop === 0 && focus() === 'overview-tab', 'Up pans Overview');
      tick(1223);
      tick(1224,9);
      tick(1225);
      tick(1226,5);
      ok(visible('wall') && !visible('medals') && actions.length === 1, 'R pages Career and suppresses Ready');
      tick(1227);
      tick(1228,13);
      ok(careerBody.scrollTop > 0 && focus() === 'wall-tab', 'D-pad pans Clear Wall');
      tick(1229);
      tick(1229.5,12);
      ok(careerBody.scrollTop === 0 && focus() === 'wall-tab', 'D-pad returns to top');
      careerBody.style.maxHeight = '';
      key('PageDown');
      ok(visible('skies') && byId('builds').textContent.includes('Golden Age'), 'keyboard history and builds');
      const runs = byId('recent-runs');
      ok(runs.textContent.includes('14 KOs') && runs.textContent.includes('1050% dealt') &&
         runs.textContent.includes('455% taken') && runs.textContent.includes('7 saved') &&
         runs.textContent.includes('KO Leader') && runs.textContent.includes('Cursed Clear'), 'team stats and highlights');
      for (const id of ['recent-runs','builds']) {
        const build = id === 'recent-runs' ? runs.firstElementChild : byId(id);
        ok(build.querySelectorAll('.cursed').length === 4 &&
           build.querySelectorAll('.synergy').length === 9, id+' builds and curses');
      }
      for (let i=0; i<25 && focus() !== 'view-card-0'; i++) {
        tick(1229.6+i/100);
        tick(1229.605+i/100,13);
      }
      ok(focus() === 'view-card-0' && careerBody.scrollTop > 0, 'guest D-pad reaches card past long builds');
      tick(1229.9);
      tick(1229.91,0);
      ok(visible('run-card-0') && byId('run-card-0').textContent === fixture.career.latestRunCard.cardText,
         'preview exact plain text');
      key('ArrowRight');
      ok(focus() === 'copy-card-0', 'guest can copy');
      key('Enter');
      await settle();
      ok(copied === fixture.career.latestRunCard.cardText && byId('career-status').textContent.includes('copied'),
         'Run Card copied with feedback');
      for (const el of [careerBody, runs, byId('run-card-0'), ...runs.querySelectorAll('button')])
        ok(el.scrollWidth <= el.clientWidth+1, el.id+' fits history');
      for (let i=0; i<15 && byId('run-card-0').getBoundingClientRect().bottom >
             careerBody.getBoundingClientRect().bottom; i++) key('ArrowDown');
      ok(byId('run-card-0').getBoundingClientRect().bottom <= careerBody.getBoundingClientRect().bottom,
         'read entire Run Card with keyboard');
      denyClipboard = true;
      byId('copy-card-0').focus();
      key('Enter');
      await settle();
      ok(getSelection().toString() === fixture.career.latestRunCard.cardText &&
         byId('career-status').textContent.includes('Ctrl+C'), 'clipboard denied selects text');
      denyClipboard = false;
      key('ArrowLeft');
      key('Enter');
      ok(!visible('run-card-0'), 'collapse card');
      for (const i of [1,2]) {
        const row = runs.children[i], card = fixture.career.recentRuns[i];
        ok(row.textContent.includes(i===1 ? 'Solo (1v1)' : 'Solo (Outnumbered)') &&
           row.textContent.includes('P1 Fox · 2 KOs · 150% dealt · 65% taken · 0 deaths · 1 saved') &&
           !row.textContent.includes('P2'), 'one player history '+i);
        byId('view-card-'+i).focus();
        key('Enter');
        ok(visible('run-card-'+i) && byId('run-card-'+i).textContent === card.cardText, 'solo preview');
        key('ArrowRight');
        key('Enter');
        await settle();
        ok(copied === card.cardText && copied.includes('LHRUN.4.') && copied.includes('Crimson Pact') &&
           !copied.includes('P2'), 'solo copy');
        ok(row.scrollWidth <= row.clientWidth+1, 'solo history fits');
      }
      byId('more-best-list').click();
      ok(byId('more-best-list').textContent.includes('2/7'), 'page through long personal bests');
      key('Escape');
      ok(!byId('career-drawer').open && focus() === 'career', 'escape restores focus');
      tick(1230);
      tick(1240, 3);
      ok(!byId('custom').hidden && byId('rivals').disabled && byId('mode').disabled,
         'guest can review but cannot edit');
      ok(byId('changed').textContent.includes('Items'), 'guest sees host changes');
      emit({view:'lobby', playKind:'join', peerConnected:true, lastChanged:['friendly_fire','launch'],
            config:{...fixture.config, friendly_fire:false, launch:'party'}});
      ok(byId('friendly_fire').disabled && byId('friendly_fire').value === 'false' &&
         byId('launch').disabled && byId('launch').value === 'party', 'guest sees frozen match rules');
      ok(byId('changed').textContent.includes('Team Attack, Launch Ratio'), 'guest sees both rule names');
      tick(1250);
      tick(1260, 5);
      ok(actions.length === 1, 'guest shoulder cannot edit');
      emit({view:'lobby', playKind:'solo'});
      ok(visible('special') && !visible('lineup'), 'shoulder pages rules even for guests');
      byId('match-tab').click();
      const soloLobby = (partner_mode, solo_scaling='1v1') => emit({view:'lobby',playKind:'solo',
        summary:fixture.formats[partner_mode==='none' ? solo_scaling : partner_mode],
        config:{...fixture.config,partner_mode,solo_scaling,partner_level:partner_mode==='pro'?'pro':7}});
      function matchFits() {
        for (const el of byId('match-rules').querySelectorAll('input,select')) {
          if (!visible(el.id)) continue;
          const rect = el.getBoundingClientRect();
          ok(rect.top >= 0 && rect.bottom <= byId('hints').getBoundingClientRect().top &&
             rect.right <= innerWidth && el.parentElement.scrollWidth <= el.parentElement.clientWidth+1,
             el.id+' fits Match');
        }
      }
      ok(byId('headline').textContent.includes('True Solo · Pure 1v1') && focus()==='partner_mode' &&
         visible('solo_scaling') && !visible('partner') && !visible('partner_level'), 'True Solo defaults');
      matchFits();
      key('ArrowDown');
      key('ArrowRight');
      ok(bodies.at(-1).patch.solo_scaling === 'outnumbered', 'keyboard scaling');
      soloLobby('none','outnumbered');
      ok(byId('headline').textContent.includes('True Solo · Classic Outnumbered'), 'scaling summary');
      ok(focus()==='solo_scaling' && byId('help').textContent.includes('1v1 → 1v2 → 1v3'), 'scaling explained');
      key('ArrowUp');
      for (const mode of ['cpu','pro']) {
        key('ArrowRight');
        ok(bodies.at(-1).patch.partner_mode===mode, 'keyboard partner '+mode);
        soloLobby(mode);
        ok(visible('partner') && visible('partner_level') && !visible('solo_scaling'), 'AI controls');
        matchFits();
        key('ArrowDown');
        ok(focus()==='partner', 'fighter reached');
        key('ArrowRight');
        ok(bodies.at(-1).patch.partner === 21, 'fighter typed patch');
        key('ArrowDown');
        if (mode==='cpu') {
          key('ArrowRight');
          ok(bodies.at(-1).patch.partner_level === 6, 'CPU strength');
        } else ok(focus()==='review-partner_level' && byId('help').textContent.includes('Pro'), 'Pro level explained');
        key('ArrowUp');
        key('ArrowUp');
      }
      for (const kind of ['couch','host','join']) {
        emit({view:'lobby',playKind:kind});
        ok(!['partner_mode','solo_scaling','partner','partner_level'].some(visible), 'no solo controls in '+kind);
        ok(byId('roster').value==='doubles','native co-op roster');
      }
      soloLobby('none');
      byId('review-roster').focus();
      ok(byId('roster').value==='grid' && byId('help').textContent.includes('single fighter'), 'solo roster');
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
      ok(focus() === 'mode' && bodies.at(-1).patch.mode === 'doubles' && actions.at(-1) === '/api/config', 'R cycles forward');
      tick(1310);
      tick(1320, 4);
      ok(focus() === 'mode' && bodies.at(-1).patch.mode === 'bossrush', 'L wraps backward');
      const bossLobby = {view:'lobby', playKind:'solo', ...fixture.boss};
      emit(bossLobby);
      ok(byId('mode').textContent === 'Boss Rush' && byId('tip').textContent.includes('RL Bosses') &&
         byId('length').textContent === '7 fights' && !visible('practice'), 'Boss Rush mode and tagline');
      for (const scaling of ['1v1','outnumbered']) {
        soloLobby('none',scaling);
        ok(byId('headline').scrollWidth <= byId('headline').clientWidth &&
           byId('tip').getBoundingClientRect().bottom <= byId('hints').getBoundingClientRect().top,
           'summary fits '+scaling);
      }
      for (const mode of fixture.catalog.modes) {
        emit({...bossLobby, config:{...fixture.config,mode:mode.id}, summary:{...fixture.summary,modeName:mode.name}});
        const el = byId('mode');
        const range = document.createRange();
        range.selectNodeContents(el);
        ok(range.getClientRects().length === 1 && el.scrollWidth <= el.clientWidth && el.scrollHeight <= el.clientHeight &&
           byId('extras-button').getBoundingClientRect().bottom < byId('hints').getBoundingClientRect().top,
           mode.name+' fits lobby');
      }
      emit(bossLobby);
      key('ArrowRight');
      ok(bodies.at(-1).patch.mode === 'allstar', 'Boss Rush wraps to All-Star');
      emit({view:'lobby', playKind:'solo'});
      tick(1330);
      tick(1340, 3);
      ok(focus() === 'rivals', 'Y enters rules');
      document.dispatchEvent(new KeyboardEvent('keydown', {key:'ArrowDown'}));
      ok(focus() === 'boss_mode' && byId('help').textContent.includes('Captains'), 'boss help');
      key('ArrowRight');
      ok(bodies.at(-1).patch.boss_mode === 'all' && byId('help').textContent.includes('regular fight'), 'all eligible');
      key('ArrowDown');
      ok(focus() === 'pro_speed' && byId('help').textContent.includes('22f–18f'), 'standard speed');
      for (const [speed, range] of [['chill','26f–22f'],['fast','20f–18f']]) {
        key('ArrowRight');
        ok(bodies.at(-1).patch.pro_speed === speed && byId('help').textContent.includes(range), speed);
      }
      key('ArrowDown');
      ok(focus() === 'lineup' && byId('help').textContent.includes('third fight'), 'arrow and contextual help');
      document.dispatchEvent(new KeyboardEvent('keydown', {key:'Escape'}));
      ok(focus() === 'customize', 'Escape returns focus');
      tick(1350);
      tick(1360, 0);
      ok(focus() === 'rivals', 'A confirms');
      ok(byId('rule-default').textContent.includes('Dynamic Pro AI'), 'mode default visible');
      for (const group of ['battle','twist','match']) {
        byId(group+'-tab').click();
        const panel = byId(group === 'match' ? 'match-rules' : group);
        const last = panel.querySelectorAll('input,select');
        ok(last[last.length-1].getBoundingClientRect().bottom <= byId('hints').getBoundingClientRect().top,
           group+' fits above controller bar');
        for (const ctrl of last) {
          if (!visible(ctrl.id)) continue;
          (ctrl.disabled ? ctrl.parentElement : ctrl).focus();
          ok(byId('help').dataset.rule === ctrl.id && byId('help').textContent.length > 18,
             'explanation available for '+ctrl.id);
        }
      }
      byId('walk').focus();
      key('ArrowRight');
      ok(bodies.at(-1).patch.walk === false && byId('help').textContent.includes('quick menu'), 'quick menu explained');
      byId('twist-tab').click();
      ok(byId('help').textContent.includes('5 of 13'), 'actual surprise count visible');
      byId('battle-tab').click();
      ok([...byId('stages').options].some(o => o.value === 'chaos' && o.text === 'Classic Chaos'),
         'Classic Chaos is selectable');
      for (const [id, detail] of [['stages', 'extra arenas'], ['blitz', '60%'], ['hyper', '35%']]) {
        const input = byId(id);
        if (id === 'blitz') byId('twist-tab').click();
        ok(!input.disabled && (id === 'stages' || input.checked), id + ' available by default');
        input.focus();
        ok(byId('help').textContent.includes(detail), id + ' contextual help');
      }
      byId('battle-tab').click();
      byId('review-friendly_fire').focus();
      ok(byId('friendly_fire').disabled && byId('help').textContent.includes('1v1'), 'no team attack in Pure 1v1');
      byId('goals').focus();
      ok(byId('help').textContent.includes('Solo goals'), 'solo goal help');
      soloLobby('cpu');
      for (const [id, initial, next, detail] of [['friendly_fire','true',false,'teammates'],
                                                ['launch','standard','spicy','knockback']]) {
        const input = byId(id);
        ok(!input.disabled && input.value === initial, id + ' default');
        input.focus();
        ok(byId('help').textContent.includes(detail), id + ' help');
        input.value = String(next);
        input.dispatchEvent(new Event('change'));
        ok(actions.at(-1) === '/api/config' && bodies.at(-1).patch[id] === next, id + ' typed patch');
      }
      ok([...byId('launch').options].map(o => o.text).join('|') ===
         'Standard 1.0x|Spicy 1.25x|Launch Party 1.5x', 'all launch ratios');
      key('Escape');
      key('ArrowDown');
      ok(focus() === 'extras-button', 'down from Rules to Extras');
      key('Enter');
      ok(focus() === 'daily', 'daily reachable from Extras');
      tick(1400);
      tick(1410, 0);
      ok(actions.at(-1) === '/api/daily', 'daily by pad');
      const lobby = {view:'lobby', playKind:'solo', lastRunNote:'Daily Challenge · Chaos All-Star'};
      emit(lobby);
      ok(!byId('note').hidden && byId('note').textContent.includes('Chaos'), 'daily note');
      tick(1420);
      tick(1430, 13);
      ok(focus() === 'boss-rush', 'd-pad to Boss Rush');
      tick(1431);
      tick(1432,0);
      ok(actions.at(-1) === '/api/boss-rush', 'Boss Rush by pad');
      emit({...lobby, lastRunNote:'Boss Rush · 7 fights'});
      ok(byId('note').textContent.includes('Boss Rush'), 'preset feedback');
      key('ArrowDown');
      for (const id of ['launch-party','ironman-pro']) {
        ok(focus() === id, 'preset reachable '+id);
        key('Enter');
        ok(actions.at(-1) === '/api/preset' && bodies.at(-1).id === id.replace('-','_'), 'preset by pad');
        key('ArrowDown');
      }
      tick(1433);
      tick(1434,5);
      ok(focus() === 'favorite-save-0', 'favorites on second tab');
      tick(1435);
      tick(1436,5);
      ok(focus() === 'copy-run', 'copy on third tab');
      key('Enter');
      await settle();
      ok(copied === 'LHRUN.1.test' && actions.at(-1) === '/api/run-code/copy', 'copy code');
      key('ArrowDown');
      ok(focus() === 'paste-run', 'paste reachable');
      key('Enter');
      ok(focus() === 'run-code', 'paste field focus');
      byId('run-code').value = copied;
      emit(lobby);
      ok(byId('run-code').value === copied, 'draft survives SSE');
      key('ArrowDown');
      ok(focus() === 'apply-run', 'apply reachable');
      key('Enter');
      await settle();
      ok(actions.at(-1) === '/api/run-code' && bodies.at(-1).code === copied && focus() === 'paste-run', 'apply code');
      byId('favorites-tab').click();
      key('ArrowDown');
      key('ArrowDown');
      ok(focus() === 'favorite-save-2', 'favorites reachable from Extras');
      key('Enter');
      ok(actions.at(-1) === '/api/favorite' && bodies.at(-1).action === 'save' && bodies.at(-1).slot === 2,
         'save third slot');
      const favorites = [{},{},{name:'My <rules>',config:fixture.config}];
      emit({...lobby,favorites});
      for (const row of [byId('favorites'),document.querySelector('.presets')])
        ok(row.scrollWidth === row.clientWidth, 'lobby controls fit the panel');
      ok(byId('favorites').textContent.includes('My <rules>') && focus() === 'favorite-save-2', 'safe stable slot');
      byId('favorite-load-2').click();
      ok(bodies.at(-1).action === 'load', 'load favorite');
      byId('favorite-delete-2').focus();
      key('Enter');
      ok(bodies.at(-1).action === 'delete', 'clear favorite');
      emit(lobby);
      ok(focus() === 'favorite-save-2', 'clear preserves slot focus');
      key('Escape');
      const peer = {view:'lobby', playKind:'join', peerConnected:true, configRev:1};
      const beforeJoin = tones.length;
      emit(peer);
      const joined = tones.length;
      emit(peer);
      ok(joined > beforeJoin && tones.length === joined, 'join once');
      ok(byId('daily').disabled && byId('boss-rush').disabled && byId('paste-run').disabled && !byId('copy-run').disabled, 'guest permissions');
      emit({...peer,favorites});
      ok(byId('launch-party').disabled && byId('ironman-pro').disabled && byId('favorite-load-2').disabled &&
         !byId('favorite-save-2').disabled, 'guest can save but cannot load');
      denyClipboard = true;
      byId('start').focus();
      key('ArrowDown');
      key('ArrowDown');
      key('Enter');
      ok(!visible('presets-tab') && !visible('practice'), 'guest sees only available Extras');
      byId('codes-tab').click();
      ok(focus() === 'copy-run', 'guest reaches copy from Ready, found '+focus());
      key('Enter');
      await settle();
      emit({...peer, configRev:2});
      ok(byId('run-code').readOnly && byId('run-code').value === copied && focus() === 'run-code',
         'clipboard denied falls back to selected read-only code for guests');
      key('Escape');
      peer.configRev = 2;
      emit({...peer,hostReady:true});
      ok(tones.length > joined, 'partner ready cue');
      const ready = tones.length;
      emit({...peer,hostReady:true,view:'playing'});
      ok(tones.length > ready, 'launch cue');
      emit(peer);
      byId('setup').click();
      tick(1500);
      ok(byId('pads').textContent.includes('Test Pad'), 'pad name');
      function checkGamePage() {
        if (innerHeight < 670) return;
        for (const el of [byId('drawer'),byId('setup-body'),...byId('game-page').querySelectorAll('.pack')]) {
          ok(el.scrollHeight <= el.clientHeight+1 && el.scrollWidth <= el.clientWidth+1, el.id+' fits Setup '+[el.scrollHeight,el.clientHeight,el.scrollWidth,el.clientWidth,focus()]);
        }
      }
      const install = byId('install-plus'), progress = byId('plus-progress'), status = byId('plus-status');
      const models = (models, plusInstall={}, mutualModels=models) =>
        emit({...peer, env:{...fixture.env, models}, mutualModels, plusInstall});
      models(0);
      checkGamePage();
      ok(install.disabled && status.textContent.includes('base game files') && progress.hidden, 'requires base');
      models(1);
      ok(!install.disabled && !install.hidden && install.textContent.includes('121 MB') && byId('plus-card').textContent.includes('Luigi, Sheik and Falcon'),
         'shows Plus size and fighters');
      byId('save-disc').focus();
      tick(1500.1,13);
      ok(focus() === 'install-plus', 'D-pad reaches Plus in Setup');
      tick(1500.2);
      tick(1500.3,0);
      await settle();
      ok(actions.at(-1) === '/api/install-plus', 'A starts install');
      const count = actions.length;
      models(1, {running:true, status:'Downloading Captain Falcon (3/3)', percent:64});
      install.click();
      ok(focus() === 'plus-status' && actions.length === count && install.disabled && !progress.hidden && progress.value === 64 &&
         status.textContent.includes('Downloading Captain Falcon (3/3) · 64%'), 'live progress and no double click');
      models(1, {error:'SHA-256 mismatch'});
      ok(focus() === 'install-plus' && progress.hidden && !install.disabled &&
         status.textContent.includes('SHA-256 mismatch'), 'can retry');
      models(2, {}, 1);
      ok(install.disabled && progress.hidden && status.textContent === '✓ All 7 Pro AI Fighters Installed' &&
         byId('models').textContent === '4 Pro AI', 'local install independent of peer');
      models(2);
      ok(byId('models').textContent === '7 Pro AI', 'updated lobby roster');
      const boss = byId('install-bosses');
      ok(!boss.disabled && boss.textContent.includes('286 MB'), 'optional RL download');
      const expansion = byId('install-bosses-plus');
      ok(expansion.disabled && byId('boss-plus-status').textContent.includes('Core first'), 'requires Core');
      boss.click();
      await settle();
      ok(actions.at(-1) === '/api/install-bosses', 'separate RL install');
      emit({...peer, env:{...fixture.env, models:2}, boss_install:{running:true, percent:41, status:'Verifying Fox'}});
      ok(boss.disabled && byId('boss-progress').value === 41, 'RL progress');
      emit({...peer, env:{...fixture.env, models:2}, boss_models:true, mutualBosses:false});
      ok(boss.hidden && byId('boss-status').textContent.includes('inactive'), 'one peer has RL');
      emit({...peer, env:{...fixture.env, models:2}, boss_models:true, mutualBosses:true});
      ok(byId('boss-status').textContent.includes('ready'), 'both have RL');
      const core = {...peer, env:{...fixture.env,models:2}, boss_models:true, mutualBosses:true};
      expansion.focus();
      key('Enter');
      ok(actions.at(-1) === '/api/install-bosses-plus', 'install expansion');
      emit({...core,boss_plus_install:{running:true,percent:52,status:'Verifying'}});
      checkGamePage();
      ok(focus() === 'boss-plus-status' && visible('boss-plus-progress') &&
         byId('boss-plus-progress').value === 52 && expansion.disabled, 'expansion progress');
      emit({...core,boss_plus_models:true,mutualBossTier:2});
      ok(expansion.hidden && byId('boss-plus-status').textContent.includes('43 matchups'), 'expansion installed');
      key('ArrowDown');
      ok(focus() === 'heavy-ai' && byId('heavy-ai').value === 'auto', 'Auto default');
      key('ArrowRight');
      ok(actions.at(-1) === '/api/prefs' && bodies.at(-1).heavy_ai === 'on', 'heavy override');
      key('ArrowDown');
      key('Enter');
      ok(actions.at(-1) === '/api/bench-ai', 'benchmark');
      emit({...core,benchRunning:true});
      ok(focus() === 'bench-status' && byId('bench-ai').disabled, 'speed test focus');
      for (const [heavySafe, verdict] of [[true,'Safe'],[false,'Caution']]) {
        emit({...core,ai_bench:{ms:5,p95Ms:heavySafe ? 9 : 15,heavySafe}});
        ok(focus() === 'bench-ai' && byId('bench-status').textContent.includes(verdict+' · 5.00 ms avg') &&
           byId('bench-status').textContent.includes('ms p95'), verdict);
      }
      tick(1500.4);
      tick(1500.5,5);
      ok(visible('pref-signal_url'), 'R pages Setup');
      tick(1500.6);
      byId('pref-signal_url').focus();
      for (let i=0; i<12 && focus() !== 'chimes'; i++) key('ArrowDown');
      ok(focus() === 'chimes' && byId('chimes').checked, 'chimes reachable and on');
      key('Enter');
      ok(actions.at(-1) === '/api/prefs' && bodies.at(-1).chimes === false, 'mute stored');
      const muted = tones.length;
      emit({...peer,hostReady:true,prefs:{chimes:false}});
      ok(!byId('chimes').checked && tones.length === muted, 'mute suppresses cues');
      key('ArrowDown');
      const volume = byId('volume');
      ok(focus() === 'volume' && volume.value === '35' && byId('volume-value').textContent === '35%', 'game volume');
      tick(1501,15);
      ok(actions.at(-1) === '/api/prefs' && bodies.at(-1).volume === 36, 'pad adjusts numeric volume');
      tick(1502);
      volume.value = '0';
      volume.dispatchEvent(new Event('input'));
      emit({...peer, prefs:{chimes:false, volume:36}});
      ok(volume.value === '0' && byId('volume-value').textContent.includes('Muted'), 'mute draft survives SSE');
      volume.dispatchEvent(new Event('change'));
      ok(bodies.at(-1).volume === 0, 'mute saved');
      emit({...peer, prefs:{chimes:false, volume:0}});
      key('ArrowDown');
      ok(focus() === 'test-pad', 'controller test reachable');
      key('Enter');
      const beforeTest = actions.length;
      for (const [i,label] of [[0,'A'],[1,'B'],[2,'X'],[3,'Y'],[6,'L'],[5,'R'],[9,'START'],[12,'D-Pad']]) {
        tick(1510+i*10,i,.75,-.32);
        ok(byId('pads').querySelector('.on')?.textContent === label, label+' live input');
        ok(byId('pads').textContent.includes('0.75') && byId('pads').textContent.includes('-0.32'), 'stick axes');
      }
      ok(actions.length === beforeTest && focus() === 'test-pad', 'test isolates pad commands');
      tick(1700);
      ok(!byId('pads').querySelector('.on'), 'released');
      tick(1720,1);
      tick(2600,1);
      ok(byId('test-pad').getAttribute('aria-pressed') === 'false' && byId('drawer').open, 'hold B ends test safely');
      pad.connected = false;
      tick(2610);
      ok(byId('pads').textContent.includes('No browser gamepad'), 'pad disconnect');
      key('PageDown');
      ok(visible('check-update') && byId('update-status').textContent.includes('Add a release URL'), 'updates status');
      byId('check-update').click();
      await settle();
      ok(actions.at(-1) === '/api/check-update', 'authenticated check');
      emit({update:{...fixture.update,available:true,notes:'New route',status:'New release'}});
      ok(visible('apply-update') && byId('update-notes').textContent === 'New route', 'install offered with notes');
      byId('apply-update').click();
      ok(actions.at(-1) === '/api/apply-update', 'install checked update');
      emit({...peer,update:{...fixture.update,running:true,percent:64,status:'Downloading'}});
      ok(byId('update-progress').value === 64 && !visible('apply-update'), 'progress');
      emit(peer);
      byId('check-update').focus();
      key('ArrowDown');
      ok(focus() === 'save-report', 'report reachable');
      key('Enter');
      await settle();
      ok(actions.at(-1) === '/api/report' && byId('setup-status').textContent.includes('/dist/Last-Heart-Report.txt'),
         'report path visible in drawer');
      key('ArrowDown');
      ok(focus() === 'open-guide', 'guide reachable');
      key('Enter');
      await settle();
      ok(actions.at(-1) === '/api/open-guide' && byId('setup-status').textContent === 'Player Guide not found',
         'guide feedback stays in Setup');
      ok(byId('game-card').hidden, 'Linux hides Windows setup');
      const game = (needsFirstSetup,gameInstall) =>
        emit({...peer,env:{...fixture.env,platform:'win32',models:1,needsFirstSetup},gameInstall});
      byId('game-tab').click();
      game(true,{});
      byId('save-disc').focus();
      key('ArrowDown');
      ok(focus() === 'install-game' && !byId('game-card').hidden, 'first setup reachable');
      key('Enter');
      ok(actions.at(-1) === '/api/install-game', 'game install request');
      game(true,{running:true,status:'Downloading',percent:42});
      checkGamePage();
      ok(focus() === 'game-status' && byId('game-progress').value === 42 && byId('install-game').disabled,
         'install progress');
      game(true,{error:'Offline'});
      ok(focus() === 'install-game' && byId('game-status').textContent.includes('Offline'), 'game retry');
      game(false,{running:true,status:'Verifying',percent:95});
      ok(!byId('game-card').hidden, 'install visible through refresh');
      game(false,{running:false,percent:100});
      ok(byId('game-card').hidden && focus() === 'install-plus', 'game ready with stable focus');
      key('Escape');
      emit({});
      byId('career').click();
      await settle();
      key('ArrowLeft');
      ok(focus() === 'open-replays', 'replay button reachable');
      key('Enter');
      await settle();
      ok(actions.at(-1) === '/api/open-replays' && byId('career-status').textContent === 'Opening folder', 'folder');
      byId('history-tab').click();
      key('ArrowDown');
      ok(focus() === 'sky-0', 'sky picker reachable');
      key('ArrowRight');
      key('Enter');
      await settle();
      ok(actions.at(-1) === '/api/sky' && bodies.at(-1).sky === 1 && focus() === 'sky-1' &&
         byId('sky-1').getAttribute('aria-pressed') === 'true', 'select unlocked sky');
      for (let i=0; i<25 && focus() !== 'load-seed-0'; i++) key('ArrowDown');
      ok(focus() === 'load-seed-0', 'load seed reachable');
      key('Enter');
      await settle();
      ok(actions.at(-1) === '/api/load-seed' && bodies.at(-1).config.seed === '12' && !byId('career-drawer').open,
         'load recorded rules from Home');
      emit({view:'lobby',playKind:'solo'});
      key('ArrowDown');
      key('ArrowRight');
      ok(bodies.at(-1).patch.mode === 'doubles', 'step right changes mode');
      byId('mode-prev').click();
      ok(bodies.at(-1).patch.mode === 'bossrush', 'pointer left wraps mode');
      key('ArrowDown');
      key('ArrowRight');
      ok(bodies.at(-1).patch.length === 25, 'numeric length preserved');
      pad.connected = true;
      tick(2700);
      tick(2701,2);
      ok(focus() === 'fight' && visible('practice-go'), 'X opens single fight');
      key('Escape');
      pad.connected = false;
      for (const kind of ['solo','host']) {
        emit({view:'lobby',playKind:kind,peerConnected:kind==='host'});
        byId('setup').click();
        byId('online-tab').click();
        byId('gc-connect').click();
        await settle();
        ok(adapter.opened, 'explicit WebUSB selection');
        await packet(0,0);
        tick(2800);
        ok(byId('pads').textContent.includes('port 4'), 'controller test sees GC port four');
        key('Escape');
        byId('start').focus();
        tick(2810);
        await packet(0x40,0);
        tick(2820);
        ok(focus() === 'mode', 'GC D-pad down');
        let frameTime = 2820;
        async function gcPress(a,b=0) {
          await packet(0,0);
          tick(++frameTime);
          await packet(a,b);
          tick(++frameTime);
          await settle();
        }
        if (kind === 'solo') {
          await gcPress(8);
          await gcPress(0,8);
          ok(focus()==='partner_mode', 'GC Y then L reaches Partner');
          await gcPress(0x40);
          await gcPress(0x20);
          ok(bodies.at(-1).patch.solo_scaling==='outnumbered', 'GC enemy scaling');
          soloLobby('none','outnumbered');
          matchFits();
          await gcPress(0x40);
          ok(focus()==='review-roster', 'GC reads grid explanation');
          await gcPress(0x80);
          await gcPress(0x80);
          await gcPress(0x20);
          ok(bodies.at(-1).patch.partner_mode==='cpu', 'GC selects CPU');
          soloLobby('cpu');
          await gcPress(0x40);
          await gcPress(0x10);
          ok(bodies.at(-1).patch.partner===19, 'GC partner fighter');
          await gcPress(0x40);
          await gcPress(0x20);
          ok(bodies.at(-1).patch.partner_level===6, 'GC CPU level');
          await gcPress(0x80);
          await gcPress(0x80);
          await gcPress(0x20);
          ok(bodies.at(-1).patch.partner_mode==='pro', 'GC selects Pro');
          soloLobby('pro');
          await gcPress(0x40);
          await gcPress(0x40);
          ok(focus()==='review-partner_level', 'GC reads Pro level');
          await gcPress(2);
          soloLobby('none');
          byId('mode').focus();
        }
        await gcPress(0,8);
        ok(bodies.at(-1).patch.mode === 'bossrush', 'GameCube L selects Boss Rush');
        await gcPress(0x80);
        await gcPress(0x80);
        ok(focus() === 'career', 'GC to Career');
        await gcPress(1);
        ok(visible('medals'), 'GC Overview');
        await gcPress(0,4);
        ok(visible('wall'), 'GC R to wall');
        await gcPress(0,4);
        ok(visible('skies'), 'GC R to History');
        await gcPress(0x80);
        await gcPress(0x10);
        await gcPress(0x10);
        ok(focus() === 'latest-card', 'GC to latest Run Card');
        await gcPress(1);
        ok(visible('run-card-0') && focus() === 'view-card-0', 'GC opens latest card');
        await gcPress(0x20);
        denyClipboard = false;
        copied = '';
        await gcPress(1);
        ok(copied === fixture.career.latestRunCard.cardText, 'GC copies latest card');
        for (let i=0; i<22 && focus()!=='view-card-1'; i++) await gcPress(0x40);
        ok(focus()==='view-card-1', 'GC scrolls to solo card');
        await gcPress(1);
        await gcPress(0x20);
        await gcPress(1);
        ok(copied===fixture.career.recentRuns[1].cardText && !copied.includes('P2'), 'GC copies solo card');
        await gcPress(2);
        ok(!byId('career-drawer').open, 'GC exits Career');
        await packet(0,0);
        tick(++frameTime);
        const beforeReady = actions.length;
        await packet(0,1);
        tick(++frameTime);
        ok(adapter.opened && closeDevice && actions.length === beforeReady, 'wait for adapter release');
        closeDevice();
        await settle();
        ok(!adapter.opened && actions.length === beforeReady+1 &&
           actions.at(-1) === (kind === 'solo' ? '/api/launch' : '/api/ready'), 'release before '+kind);
      }
      ok(!errors.length, errors.join(' '));
      document.body.textContent = 'PASS '+innerWidth+','+innerHeight;
    } catch (error) { document.body.textContent = String(error.stack); }
  });
}

const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'launcher-ui-'));
try {
  const file = path.join(dir, 'test.html');
  fs.writeFileSync(file, html.replace('<script>', () =>
    '<script>const fixture=' + JSON.stringify(fixture) + ';(' + check.toString() + ')();</script><script>'));
  const chrome = (size,url) => execFileSync(process.argv[2], ['--headless', '--disable-gpu',
    '--disable-background-networking','--no-first-run','--user-data-dir='+path.join(dir,'profile'),
    '--window-size='+size,'--dump-dom',url], {encoding:'utf8', timeout:15000});
  // Chromium's --window-size includes browser chrome on some platforms.
  const probe = chrome('1040,760','data:text/html,<body><script>document.body.textContent=innerWidth+","+innerHeight</script>');
  const [,w,h] = probe.match(/<body>(\d+),(\d+)<\/body>/);
  for (const [width,height] of [[1040,760],[1024,600],[1280,720],[1280,800]]) {
    const size = [width+1040-w,height+760-h].join(',');
    const result = chrome(size,pathToFileURL(file).href);
    const body = result.match(/<body[^>]*>([\s\S]*?)<\/body>/)[1].slice(0, 500);
    assert.equal(body,'PASS '+width+','+height);
  }
} finally { fs.rmSync(dir, {recursive:true, force:true, maxRetries:3}); }

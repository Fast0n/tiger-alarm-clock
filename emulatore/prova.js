// Prove automatiche sul firmware vero: node prova.js
const assert = require('assert'); global.Scheda = require('./scheda.js'); const crea = require('./hw.js');
const log = []; const h = crea({ suono() {}, log: t => log.push(t) });
let finto = 0; const pn = performance.now.bind(performance), dn = Date.now.bind(Date); const base = dn(); performance.now = () => finto; Date.now = () => base + finto;
h.scarto = -base / 1000; h.t0 = 0;
const vai = async ms => { for (const f = finto + ms; finto < f;) { finto += 20; await h.giro() } };
const ic = () => h.schermo().slice(273).map((v, i) => v ? ['AM', 'PM', 'ORA', 'SV1', 'SV2', 'RETE', 'ZZZ', 'TEMP'][i] : '').filter(Boolean).join(' ');
const vedi = () => { const s = h.schermo(); let o = ''; for (let y = 0; y < 13; y++) o += s.slice(y * 21, y * 21 + 21).map(v => v ? '#' : '.').join('') + '\n'; return o };
const premi = async (k, ms = 100) => { h.val[4] = 1 << k; await vai(ms); h.val[4] = 0; await vai(100) }; const http = (m, u, c, t) => { const r = h.http(m, u, c && JSON.stringify(c), t); return r && { s: r.stato, j: r.tipo.includes('json') ? JSON.parse(r.corpo) : r.corpo } };
(async () => {
  h.memoria(true); await h.avvia(0); await vai(6000); console.log(log.join('\n')); const ok = n => console.log('ok', n);
  assert(Math.abs(h.ora() - h.mondo()) < 2, 'ora da internet'); await vai(6000); console.log(vedi(), ic());
  assert(ic().includes('RETE') && ic().includes('SV1')); ok('rete, ora e icone');
  let r = http('GET', '/api/stato'); assert.equal(r.s, 401); http('POST', '/api/pin', {}); await vai(200); console.log(vedi()); r = http('POST', '/api/login', { pin: 'xxxx' }); assert.equal(r.s, 400); ok('accesso negato senza PIN');
  const T = String.fromCharCode(...h.mem.token); r = http('GET', '/api/stato', null, T); assert.equal(r.s, 200); console.log(JSON.stringify(r.j)); assert.equal(r.j.meteo.nome, 'PIOGGIA'); assert(Math.abs(r.j.stanza - 21.4) < .3); ok('stato e meteo'); await vai(61000);
  await premi(2); r = http('GET', '/api/stato', null, T).j; assert.deepEqual(r.sveglie.map(s => s.attiva), [false, true]); ok('UP cambia le sveglie');
  await premi(3); await vai(200); assert(ic().includes('TEMP')); assert.equal(http('GET', '/api/stato', null, T).j.celsius, false); await premi(3); ok('DOWN gradi');
  await premi(1); await premi(1, 3100); await premi(2); await premi(1); await premi(2); await premi(1); r = http('GET', '/api/stato', null, T).j; assert.deepEqual(r.sveglie[0], { h: 8, m: 1, attiva: true }); ok('ALARM lungo regola la sveglia');
  await vai(16000); h.salto += h.prossima() - h.mondo() - 3; /* i due salti insieme: anche l'orologio della scheda */ await vai(5000); assert(log.length && h.hz !== undefined); let suona = false; for (let i = 0; i < 50; i++) { await vai(40); suona ||= h.hz > 0 } assert(suona, 'suona'); ok('la sveglia suona');
  await premi(4); suona = false; for (let i = 0; i < 50; i++) { await vai(40); suona ||= h.hz > 0 } assert(!suona); await vai(2000); assert(ic().includes('ZZZ')); ok('pulsante sopra rimanda');
  h.val[0] = 0; await vai(12000); assert(h.dorme, 'dorme'); console.log('dorme', Math.round(h.dorme.fino - h.mondo()), 's, tasti che svegliano', h.dorme.chi.toString(2)); assert.equal(h.dorme.chi, 63); assert(h.dorme.fino - h.mondo() < 300); ok('a pile dorme e si sveglia per il rinvio');
  h.salto += h.dorme.fino - h.mondo(); await vai(4000); suona = false; for (let i = 0; i < 50; i++) { await vai(40); suona ||= h.hz > 0 } assert(suona); ok('suona dopo il rinvio, dal sonno'); await premi(0); suona = false; for (let i = 0; i < 50; i++) { await vai(40); suona ||= h.hz > 0 } assert(suona, 'TIME non spegne'); await premi(1); ok('solo ALARM spegne'); await vai(12000); assert(h.dorme); await premi(5, 60); await vai(300); assert(!h.dorme && h.luce > 0); ok('il tocco accende');
  await vai(12000); const q = h.dorme.fino - h.mondo(); console.log('prossimo risveglio fra', (q / 3600).toFixed(1), 'ore'); const prima = h.mondo(); h.salto += q + 1; await vai(3000); assert(h.dorme); ok('risveglio per aggiornare, torna a dormire');
  h.val[0] = 0; h.val[3] = 0; await h.spegni(); await vai(12000); assert(h.dorme.fino - h.mondo() < 3700 && Math.abs(h.ora() - h.mondo()) > 1e6); h.salto += 3601; h.val[3] = 1; await vai(12000); assert(Math.abs(h.ora() - h.mondo()) < 2); ok('senza Wi-Fi riprova dopo un ora');
  await h.spegni(); await vai(500); assert(Math.abs(h.ora() - h.mondo()) < 2); ok('cambio pile: cerca subito l ora');
  h.val[0] = 1; await vai(5000); http('POST', '/api/tasti', {}, T); await vai(200); console.log(vedi()); for (const k of [3, 2, 1, 0]) await premi(k); await vai(300); assert.deepEqual(h.mem.tasti, [10, 6, 9, 5]); ok('abbinamento tasti');
  h.memoria(false); await h.spegni(); await vai(3000); r = http('GET', '/api/mappa'); assert.equal(r.s, 200); http('POST', '/api/calibra', { ind: 0, bit: 2 }); await vai(100); assert.equal(h.schermo().indexOf(1), 2); ok('calibrazione'); console.log('TUTTO OK');
})().catch(e => { console.log(vedi(), ic(), log.slice(-5)); console.error(e); process.exit(1) });

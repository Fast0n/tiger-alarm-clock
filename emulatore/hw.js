// Scheda finta: orologio, LCD, pile, memoria. Ogni risveglio riavvia il firmware, come sull'ESP32 vero.
function creaScheda(ev) {
  const usati = [...Array(28).keys(), ...Array.from({ length: 28 }, (_, i) => 39 + i)], vetro = Array.from({ length: 281 }, (_, i) => [usati[i >> 3], i & 7]);
  const h = { val: [1, 4500, 21.4, 1, 0, 14, 61, 0], mem: {}, efuse: {}, corpo_fuori: '', mod: null, dorme: null, scarto: -Date.now() / 1000, salto: 0, t0: 0, ram: new Uint8Array(68), acceso: false, v5: 0, luce: 0, hz: 0, vetro };
  const byte = s => Array.from(new TextEncoder().encode(s)); let rtc = null, spento = false, ultima = null;
  h.mondo = () => Date.now() / 1000 + h.salto; h.ora = () => h.mondo() + h.scarto; h.ms = () => performance.now() - h.t0; h.regola = s => { h.scarto = s - h.mondo() };
  h.pin = (p, v) => { if (p == 4) h.v5 = v; if (p == 16) h.luce = v; if (p == 17 && h.hz != v) { h.hz = v; ev.suono(v) } };
  h.lcd = b => { if (b[0] == 0x80) h.ram.set(b.slice(2, 70)); if (b[0] == 0x84) h.acceso = b[1] == 3 };
  h.log = t => ev.log(t.trimEnd()); h.risposta = (c, t, b) => { ultima = { stato: c, tipo: t, corpo: b } };
  h.http_fuori = (u, b) => { if (ev.http) { const r = ev.http(u, b); h.corpo_fuori = r.corpo; return r.stato } h.corpo_fuori = JSON.stringify(JSON.parse(b).associa ? { associato: false, codice: '123456' } : { associato: false }); return 200 };
  h.fine = (s, chi) => { const m = h.mod, p = m._emu_rtc(); if (s >= 0) rtc = m.HEAPU8.slice(p, p + m._emu_rtcn()); spento = true; h.dorme = s >= 0 ? { fino: h.mondo() + s, chi } : { fino: 0, chi: 0 }; h.hz && ev.suono(0); h.hz = 0; throw 'fine' };
  const prova = f => { try { return f() } catch (e) { if (e !== 'fine') throw e } };
  let avvio = false;
  h.avvia = async causa => { if (avvio) return; avvio = true; spento = false; h.dorme = null; h.val[7] = causa; h.t0 = performance.now(); h.mod = await Scheda({ hw: h }); const m = h.mod; if (rtc) m.HEAPU8.set(rtc, m._emu_rtc()); prova(() => m._emu_setup()); avvio = false };
  h.giro = async () => { if (avvio) return; if (spento) { const d = h.dorme; if (d.fino <= h.mondo()) await h.avvia(d.fino ? 1 : 0); else if (h.val[0] || h.val[4] & d.chi) await h.avvia(2); return } if (h.mod) prova(() => h.mod._emu_loop()) };
  h.spegni = () => { rtc = null; h.scarto = -h.mondo(); h.luce = 0; h.acceso = false; return h.avvia(0) };
  h.http = (met, u, corpo, token) => { if (spento || avvio || !h.mod || !h.val[0]) return null; ultima = null; prova(() => h.mod.ccall('emu_http', null, ['number', 'string', 'string', 'string'], [met == 'POST' ? 2 : 1, u, corpo || '', token || ''])); return ultima };
  h.prossima = () => h.mod ? h.mod._emu_prossima() : 0;   // resta leggibile anche mentre dorme
  h.avanti = s => { const m = h.prossima() - h.ora(); const p = m > 3 && m - 3 < s; h.salto += p ? m - 3 : s; return p };
  h.schermo = () => vetro.map(([a, b]) => h.acceso && h.v5 ? h.ram[a] >> b & 1 : 0);
  h.memoria = pronta => { h.mem = {}; if (pronta) h.mem = { ssid: byte('Casa'), pass: byte('prova'), sv: [7, 0, 1, 8, 30, 0] }; if (pronta) h.mem.mappa = vetro.flatMap(([a, b]) => { const v = a << 3 | b; return [v & 255, v >> 8] }) };
  return h;
}
if (typeof module !== 'undefined') module.exports = creaScheda;

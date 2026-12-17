// emscripten 3.1 qui accetta solo "function", non le frecce
mergeInto(LibraryManager.library, {
  js_ora: function () { return Module.hw.ora() }, js_mondo: function () { return Module.hw.mondo() }, js_ms: function () { return Module.hw.ms() },
  js_regola: function (s) { Module.hw.regola(s) }, js_val: function (i) { return Module.hw.val[i] }, js_pin: function (p, v) { Module.hw.pin(p, v) },
  js_log: function (p) { Module.hw.log(UTF8ToString(p)) }, js_fine: function (s, k) { Module.hw.fine(s, k) }, js_lcd: function (p, n) { Module.hw.lcd(HEAPU8.slice(p, p + n)) },
  js_risposta: function (c, t, b) { Module.hw.risposta(c, UTF8ToString(t), UTF8ToString(b)) },
  js_http: function (u, b) { return Module.hw.http_fuori(UTF8ToString(u), UTF8ToString(b)) },
  js_httpcorpo: function (p) { var v = new TextEncoder().encode(Module.hw.corpo_fuori); if (p) HEAPU8.set(v, p); return v.length },
  js_leggi: function (k, p, n) { var c = UTF8ToString(k), v = c[0] === '#' ? Module.hw.efuse[c] : Module.hw.mem[c]; if (!v) return -1; if (p) HEAPU8.set(v.slice(0, n), p); return v.length },
  js_scrivi: function (k, p, n) { var c = UTF8ToString(k); (c[0] === '#' ? Module.hw.efuse : Module.hw.mem)[c] = Array.from(HEAPU8.subarray(p, p + n)) },
});

// Offline search over window.HS_INDEX (no network)
(function () {
  var q = document.getElementById('q'), out = document.getElementById('results');
  if (!q || !window.HS_INDEX) return;
  var root = q.getAttribute('data-root') || '';
  function esc(s) { return s.replace(/[&<>]/g, function (c) { return {'&': '&amp;', '<': '&lt;', '>': '&gt;'}[c]; }); }
  q.addEventListener('input', function () {
    var words = q.value.toLowerCase().split(/\s+/).filter(Boolean);
    if (!words.length) { out.innerHTML = ''; return; }
    var hits = [];
    window.HS_INDEX.forEach(function (p) {
      var t = p.t.toLowerCase(), x = p.x.toLowerCase(), score = 0;
      for (var i = 0; i < words.length; i++) {
        var w = words[i], inT = t.indexOf(w) >= 0, at = x.indexOf(w);
        if (!inT && at < 0) return;
        score += (inT ? 10 : 0) + (at >= 0 ? 1 : 0);
      }
      var at0 = x.indexOf(words[0]);
      hits.push({p: p, s: score, snip: at0 >= 0 ? x.substr(Math.max(0, at0 - 60), 160) : ''});
    });
    hits.sort(function (a, b) { return b.s - a.s; });
    out.innerHTML = hits.slice(0, 12).map(function (h) {
      return '<a href="' + root + h.p.u + '"><b>' + esc(h.p.t) + '</b><small>' + esc(h.p.s || '') + ' ' + esc(h.snip) + '</small></a>';
    }).join('') || '<p>No results.</p>';
  });
})();

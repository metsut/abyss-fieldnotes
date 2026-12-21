module.exports = `<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Abyss · Край Бездны</title>
<style>/*STYLES*/</style>
<canvas id="world"></canvas>
<div id="hud" hidden>
 <div id="objective"><div id="zone"></div><div id="status"></div><div id="charge"></div></div>
 <div id="tools">
 <button onclick="openBag()" title="Инвентарь (I)" aria-label="Инвентарь"><svg viewBox="0 0 32 32"><path d="M12 6V3h8v3M6 22H3v-9h3m20 9h3v-9h-3M6 11Q6 6 13 6h6q7 0 7 5v16H6zM6 12q10 8 20 0M16 14v6M10 24h12"/></svg><small>I</small></button>
 <button onclick="toggle()" title="Пауза (P)" aria-label="Пауза"><svg viewBox="0 0 32 32"><path d="M11 6v20M21 6v20" stroke-width="4"/></svg><small>P</small></button></div>
 <div id="health"><svg viewBox="0 0 32 32"><path fill="#ff977c" d="M16 29 3 15C-3 6 9 0 16 9 23 0 35 6 29 15Z"/></svg><div id="bar"><div id="hp"></div></div><b id="life"></b></div>
 <div id="skills"></div>
 <div id="note"></div><div id="tips"></div>
</div>
<main id="menu"><section id="panel"></section></main>
<div id="pack" hidden><div id="sheet" role="dialog" aria-label="Инвентарь"></div></div><script>/*CODE*/</script></html>\r\n`

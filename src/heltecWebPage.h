#pragma once

static const char heltecPage[] = R"WEB(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="color-scheme" content="dark"><title>HelMiner · Mining-Dashboard</title>
<style>
:root{--bg:#111b29;--panel:#192637;--rail:#121e2c;--border:#32445b;--text:#e9f0f8;--dim:#a2b4c9;--blue:#63b3ff;--mint:#68dfc3;--orange:#ffbc78;--mono:ui-monospace,Consolas,monospace}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:15px/1.45 system-ui,sans-serif}button,input,select{font:inherit}button{cursor:pointer}button:focus-visible,a:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--blue);outline-offset:3px}
.layout{display:grid;grid-template-columns:190px minmax(0,1fr);min-height:100vh}aside{background:var(--rail);border-right:1px solid var(--border);padding:28px 15px;display:flex;flex-direction:column;gap:35px}.brand{display:flex;align-items:center;gap:10px;font-weight:750;letter-spacing:-.03em}.coin{display:grid;place-items:center;background:#f5a84c;color:#263043;width:35px;height:35px;border-radius:50%;font-size:24px}.brand small{display:block;font:11px var(--mono);letter-spacing:0;color:var(--dim);margin-top:3px}nav{display:grid;gap:6px}nav a{text-decoration:none;color:var(--dim);padding:10px 12px;border-radius:5px;border:1px solid transparent;font-weight:600}nav a.active{background:#1f3650;color:#a9d7ff;border-color:#365a7f}nav i{font-style:normal;display:inline-block;width:23px;color:var(--blue)}aside footer{font-size:12px;color:var(--dim);margin-top:auto}main{padding:32px clamp(16px,3vw,48px);max-width:1750px;width:100%;margin:auto;align-self:start;margin-top:0}
header,.sectionhead,.controls,.legend,.row{display:flex;align-items:center;gap:12px}.sectionhead,header,.row{justify-content:space-between}header{margin-bottom:24px}h1,h2,h3,p{margin:0}h1{font-size:clamp(25px,3vw,36px);letter-spacing:-.045em}h2{font-size:18px;letter-spacing:-.025em}h3{font-size:14px}.status{font-size:13px;color:var(--dim);display:flex;gap:8px;align-items:center}.dot{width:8px;height:8px;background:var(--orange);border-radius:50%}.dot.ok{background:var(--mint)}.cards,.details{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px}.card,.panel{background:var(--panel);border:1px solid var(--border);border-radius:8px;padding:18px}.label,dt,small,.note{color:var(--dim);font-size:12px}.num{font:600 clamp(24px,2.5vw,38px)/1.3 var(--mono);letter-spacing:-.07em;margin:11px 0}.num em{font:normal 13px var(--mono);color:var(--dim);letter-spacing:0}.sub{font:12px var(--mono);color:var(--dim)}.wide{margin:14px 0}.range button,.action,.secondary{border:1px solid var(--border);border-radius:5px;background:var(--rail);color:var(--text);padding:6px 10px;font-size:13px}.range button.on{background:#284362;border-color:#5483b2;color:#c5e4ff}.legend{margin:15px 0 6px;gap:18px;flex-wrap:wrap;font:12px var(--mono);color:var(--dim)}.legend label{display:flex;gap:5px;align-items:center}.legend input{accent-color:var(--blue)}.legend input.temp{accent-color:var(--mint)}canvas{display:block;width:100%;height:clamp(215px,32vh,385px)}.details{grid-template-columns:repeat(3,minmax(0,1fr))}dl{margin:10px 0 0}.row{border-top:1px solid #2b3b4f;padding:9px 0;gap:6px}dd{margin:0;font:13px var(--mono);text-align:right;overflow-wrap:anywhere}.plotmsg{color:var(--dim);font-size:13px}.notice{color:var(--orange);font-size:13px}.formpanel{max-width:770px}.formgrid{display:grid;grid-template-columns:1fr 150px;gap:14px}label.field{display:grid;gap:6px;font-size:13px;font-weight:600}.span{grid-column:1/-1}.field input,.field select{width:100%;padding:10px;background:#101b29;color:var(--text);border:1px solid var(--border);border-radius:5px}.note{line-height:1.55}.action{background:#85c3ff;color:#102238;font-weight:750;padding:10px 14px}.secondary{padding:8px 12px}.action:disabled,.secondary:disabled{opacity:.5;cursor:wait}.controls{flex-wrap:wrap}.formpanel h2{margin-bottom:14px}.msg{margin-top:12px;font-size:14px;color:var(--mint)}.msg.error{color:var(--orange)}[hidden]{display:none!important}
@media(max-width:1120px){.layout{grid-template-columns:155px minmax(0,1fr)}.card,.panel{padding:14px}.cards{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:760px){.layout{display:block}aside{padding:10px 14px;border:0;border-bottom:1px solid var(--border);flex-direction:row;align-items:center;justify-content:space-between;gap:6px}.brand small,aside footer,nav i{display:none}nav{display:flex;gap:2px}nav a{padding:6px;font-size:13px}main{padding:18px 12px}.details{grid-template-columns:1fr}.sectionhead{flex-wrap:wrap}.card,.panel{padding:12px}.cards{gap:8px}.formgrid{grid-template-columns:1fr 90px}.num{font-size:25px}.status{max-width:48%}}
.program{display:grid;grid-template-columns:minmax(0,1fr) 6em auto auto;align-items:center;gap:6px;border-bottom:1px solid var(--border);padding:6px 0}.program label{padding:6px 0}.program input{accent-color:var(--mint)}.duration{width:100%;padding:5px 6px;color:var(--text);background:var(--rail);border:1px solid var(--border);border-radius:4px}.program button{padding:6px 10px}.program button:disabled{opacity:.35;cursor:default}
@media(max-width:430px){aside{flex-wrap:wrap}nav{flex-wrap:wrap}}
.sysgrid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,300px),1fr));gap:14px}.sysgrid dd{max-width:65%}.sysgrid h2,.auditrow time{color:var(--dim)}#deviceForm{display:grid;gap:13px}#deviceForm h2{margin:10px 0 0}#deviceForm output{font:16px var(--mono);color:var(--mint)}#brightness{accent-color:var(--mint);padding:0}#deviceSave{justify-self:start}.logoedit{display:flex;align-items:center;gap:16px;flex-wrap:wrap}.logoedit canvas{width:72px;height:72px;image-rendering:pixelated;border:1px solid var(--border)}.logoedit input{max-width:100%}.auditrow{display:grid;grid-template-columns:minmax(120px,180px) 76px 1fr;gap:8px;padding:10px 0;border-bottom:1px solid var(--border)}.info,#about a{color:var(--mint)}#about p{margin:12px 0}.auditList{margin-top:14px}@media(max-width:760px){aside{flex-wrap:wrap}nav{flex-wrap:wrap}.auditrow{grid-template-columns:1fr 76px}.auditrow span:last-child{grid-column:1/-1}}
.grouphead{margin:20px 0 8px}.trends{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,260px),1fr));gap:12px}.trend{min-width:0}.trend output{display:block;font:600 1.4rem var(--mono);margin-top:5px}.trend canvas{display:block;width:100%;height:78px}.meter{margin:10px 0 16px}.expert{margin-top:16px}.expert summary{cursor:pointer;font-weight:700}.expert form{display:grid;gap:10px;margin-top:12px}.expert textarea{width:100%;padding:10px;resize:vertical;background:var(--bg);color:var(--text);border:1px solid var(--border);font:14px/1.5 var(--mono)}
[hidden]{display:none!important}.access{display:grid;gap:12px;margin-top:16px}.access code{overflow-wrap:anywhere;font-size:12px}a{color:var(--mint)}.dashboardconfig{margin-bottom:12px}.dashboardconfig summary,.metricPicker summary{cursor:pointer;font-weight:650}.dashboardconfig p{margin:10px 0}#layoutList{max-width:550px}#layoutList>div{display:flex;align-items:center;gap:8px;margin:3px 0}#layoutList label{flex:1}#dashGrid{display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:12px}#dashGrid>.panel,#dashGrid>.card{grid-column:span 4;min-width:0;margin:0}#dashGrid>.smallcard{grid-column:span 3}#dashGrid>.fullchart{grid-column:1/-1}.metricPicker{margin:8px 0}.metricPicker label,#metricValues span{display:inline-block;margin:3px 12px 3px 0}#metricValues{display:flex;flex-wrap:wrap;font:12px var(--mono)}#paperFrame{width:100%;height:78vh;border:0}.swplot{width:100%;height:130px;display:block}#swarmNodes{margin-top:12px}#meterNote{font-size:12px;margin-top:8px}@media(max-width:900px){#dashGrid>.panel,#dashGrid>.card{grid-column:span 6}#dashGrid>.fullchart{grid-column:1/-1}}@media(max-width:560px){#dashGrid>.panel,#dashGrid>.card{grid-column:1/-1}#dashGrid>.smallcard{grid-column:span 6}}
</style></head><body><div class="layout"><aside><div class="brand"><svg width="38" height="38" viewBox="0 0 32 32" role="img" aria-label="HelMiner"><path fill="#8be3ce" d="M19 2h1v1h-1zM20 2h1v1h-1zM21 2h1v1h-1zM16 3h1v1h-1zM17 3h1v1h-1zM18 3h1v1h-1zM19 3h1v1h-1zM20 3h1v1h-1zM21 3h1v1h-1zM22 3h1v1h-1zM23 3h1v1h-1zM15 4h1v1h-1zM16 4h1v1h-1zM17 4h1v1h-1zM18 4h1v1h-1zM19 4h1v1h-1zM20 4h1v1h-1zM21 4h1v1h-1zM22 4h1v1h-1zM23 4h1v1h-1zM24 4h1v1h-1zM14 5h1v1h-1zM15 5h1v1h-1zM16 5h1v1h-1zM17 5h1v1h-1zM18 5h1v1h-1zM19 5h1v1h-1zM20 5h1v1h-1zM21 5h1v1h-1zM22 5h1v1h-1zM23 5h1v1h-1zM24 5h1v1h-1zM25 5h1v1h-1zM26 5h1v1h-1zM1 6h1v1h-1zM2 6h1v1h-1zM3 6h1v1h-1zM4 6h1v1h-1zM5 6h1v1h-1zM6 6h1v1h-1zM7 6h1v1h-1zM13 6h1v1h-1zM14 6h1v1h-1zM15 6h1v1h-1zM16 6h1v1h-1zM17 6h1v1h-1zM18 6h1v1h-1zM19 6h1v1h-1zM20 6h1v1h-1zM21 6h1v1h-1zM22 6h1v1h-1zM23 6h1v1h-1zM24 6h1v1h-1zM25 6h1v1h-1zM26 6h1v1h-1zM27 6h1v1h-1zM1 7h1v1h-1zM2 7h1v1h-1zM3 7h1v1h-1zM4 7h1v1h-1zM5 7h1v1h-1zM6 7h1v1h-1zM7 7h1v1h-1zM12 7h1v1h-1zM13 7h1v1h-1zM14 7h1v1h-1zM15 7h1v1h-1zM16 7h1v1h-1zM17 7h1v1h-1zM18 7h1v1h-1zM19 7h1v1h-1zM20 7h1v1h-1zM21 7h1v1h-1zM22 7h1v1h-1zM23 7h1v1h-1zM24 7h1v1h-1zM25 7h1v1h-1zM26 7h1v1h-1zM27 7h1v1h-1zM28 7h1v1h-1zM1 8h1v1h-1zM2 8h1v1h-1zM3 8h1v1h-1zM4 8h1v1h-1zM5 8h1v1h-1zM6 8h1v1h-1zM7 8h1v1h-1zM11 8h1v1h-1zM12 8h1v1h-1zM13 8h1v1h-1zM14 8h1v1h-1zM18 8h1v1h-1zM19 8h1v1h-1zM20 8h1v1h-1zM21 8h1v1h-1zM25 8h1v1h-1zM26 8h1v1h-1zM27 8h1v1h-1zM28 8h1v1h-1zM29 8h1v1h-1zM1 9h1v1h-1zM2 9h1v1h-1zM3 9h1v1h-1zM4 9h1v1h-1zM5 9h1v1h-1zM6 9h1v1h-1zM7 9h1v1h-1zM11 9h1v1h-1zM18 9h1v1h-1zM19 9h1v1h-1zM20 9h1v1h-1zM21 9h1v1h-1zM27 9h1v1h-1zM28 9h1v1h-1zM29 9h1v1h-1zM30 9h1v1h-1zM1 10h1v1h-1zM2 10h1v1h-1zM3 10h1v1h-1zM4 10h1v1h-1zM5 10h1v1h-1zM6 10h1v1h-1zM7 10h1v1h-1zM18 10h1v1h-1zM19 10h1v1h-1zM20 10h1v1h-1zM21 10h1v1h-1zM29 10h1v1h-1zM30 10h1v1h-1zM1 11h1v1h-1zM2 11h1v1h-1zM3 11h1v1h-1zM4 11h1v1h-1zM5 11h1v1h-1zM6 11h1v1h-1zM7 11h1v1h-1zM18 11h1v1h-1zM19 11h1v1h-1zM20 11h1v1h-1zM21 11h1v1h-1zM30 11h1v1h-1zM1 12h1v1h-1zM2 12h1v1h-1zM3 12h1v1h-1zM4 12h1v1h-1zM5 12h1v1h-1zM6 12h1v1h-1zM7 12h1v1h-1zM18 12h1v1h-1zM19 12h1v1h-1zM20 12h1v1h-1zM21 12h1v1h-1zM1 13h1v1h-1zM2 13h1v1h-1zM3 13h1v1h-1zM4 13h1v1h-1zM5 13h1v1h-1zM6 13h1v1h-1zM7 13h1v1h-1zM18 13h1v1h-1zM19 13h1v1h-1zM20 13h1v1h-1zM21 13h1v1h-1zM1 14h1v1h-1zM2 14h1v1h-1zM3 14h1v1h-1zM4 14h1v1h-1zM5 14h1v1h-1zM6 14h1v1h-1zM7 14h1v1h-1zM18 14h1v1h-1zM19 14h1v1h-1zM20 14h1v1h-1zM21 14h1v1h-1zM1 15h1v1h-1zM2 15h1v1h-1zM3 15h1v1h-1zM4 15h1v1h-1zM5 15h1v1h-1zM6 15h1v1h-1zM7 15h1v1h-1zM8 15h1v1h-1zM9 15h1v1h-1zM10 15h1v1h-1zM11 15h1v1h-1zM12 15h1v1h-1zM13 15h1v1h-1zM14 15h1v1h-1zM15 15h1v1h-1zM16 15h1v1h-1zM17 15h1v1h-1zM18 15h1v1h-1zM19 15h1v1h-1zM20 15h1v1h-1zM21 15h1v1h-1zM1 16h1v1h-1zM2 16h1v1h-1zM3 16h1v1h-1zM4 16h1v1h-1zM5 16h1v1h-1zM6 16h1v1h-1zM7 16h1v1h-1zM8 16h1v1h-1zM9 16h1v1h-1zM10 16h1v1h-1zM11 16h1v1h-1zM12 16h1v1h-1zM13 16h1v1h-1zM14 16h1v1h-1zM15 16h1v1h-1zM16 16h1v1h-1zM17 16h1v1h-1zM18 16h1v1h-1zM19 16h1v1h-1zM20 16h1v1h-1zM21 16h1v1h-1zM1 17h1v1h-1zM2 17h1v1h-1zM3 17h1v1h-1zM4 17h1v1h-1zM5 17h1v1h-1zM6 17h1v1h-1zM7 17h1v1h-1zM8 17h1v1h-1zM9 17h1v1h-1zM10 17h1v1h-1zM11 17h1v1h-1zM12 17h1v1h-1zM13 17h1v1h-1zM14 17h1v1h-1zM15 17h1v1h-1zM16 17h1v1h-1zM17 17h1v1h-1zM18 17h1v1h-1zM19 17h1v1h-1zM20 17h1v1h-1zM21 17h1v1h-1zM1 18h1v1h-1zM2 18h1v1h-1zM3 18h1v1h-1zM4 18h1v1h-1zM5 18h1v1h-1zM6 18h1v1h-1zM7 18h1v1h-1zM8 18h1v1h-1zM9 18h1v1h-1zM10 18h1v1h-1zM11 18h1v1h-1zM12 18h1v1h-1zM13 18h1v1h-1zM14 18h1v1h-1zM15 18h1v1h-1zM16 18h1v1h-1zM17 18h1v1h-1zM18 18h1v1h-1zM19 18h1v1h-1zM20 18h1v1h-1zM21 18h1v1h-1zM1 19h1v1h-1zM2 19h1v1h-1zM3 19h1v1h-1zM4 19h1v1h-1zM5 19h1v1h-1zM6 19h1v1h-1zM7 19h1v1h-1zM8 19h1v1h-1zM9 19h1v1h-1zM10 19h1v1h-1zM11 19h1v1h-1zM12 19h1v1h-1zM13 19h1v1h-1zM14 19h1v1h-1zM15 19h1v1h-1zM16 19h1v1h-1zM17 19h1v1h-1zM18 19h1v1h-1zM19 19h1v1h-1zM20 19h1v1h-1zM21 19h1v1h-1zM1 20h1v1h-1zM2 20h1v1h-1zM3 20h1v1h-1zM4 20h1v1h-1zM5 20h1v1h-1zM6 20h1v1h-1zM17 20h1v1h-1zM18 20h1v1h-1zM19 20h1v1h-1zM20 20h1v1h-1zM21 20h1v1h-1zM1 21h1v1h-1zM2 21h1v1h-1zM3 21h1v1h-1zM4 21h1v1h-1zM5 21h1v1h-1zM6 21h1v1h-1zM17 21h1v1h-1zM18 21h1v1h-1zM19 21h1v1h-1zM20 21h1v1h-1zM21 21h1v1h-1zM1 22h1v1h-1zM2 22h1v1h-1zM3 22h1v1h-1zM4 22h1v1h-1zM5 22h1v1h-1zM6 22h1v1h-1zM17 22h1v1h-1zM18 22h1v1h-1zM19 22h1v1h-1zM20 22h1v1h-1zM21 22h1v1h-1zM1 23h1v1h-1zM2 23h1v1h-1zM3 23h1v1h-1zM4 23h1v1h-1zM5 23h1v1h-1zM6 23h1v1h-1zM17 23h1v1h-1zM18 23h1v1h-1zM19 23h1v1h-1zM20 23h1v1h-1zM21 23h1v1h-1zM1 24h1v1h-1zM2 24h1v1h-1zM3 24h1v1h-1zM4 24h1v1h-1zM5 24h1v1h-1zM6 24h1v1h-1zM17 24h1v1h-1zM18 24h1v1h-1zM19 24h1v1h-1zM20 24h1v1h-1zM21 24h1v1h-1zM1 25h1v1h-1zM2 25h1v1h-1zM3 25h1v1h-1zM4 25h1v1h-1zM5 25h1v1h-1zM6 25h1v1h-1zM17 25h1v1h-1zM18 25h1v1h-1zM19 25h1v1h-1zM20 25h1v1h-1zM21 25h1v1h-1zM1 26h1v1h-1zM2 26h1v1h-1zM3 26h1v1h-1zM4 26h1v1h-1zM5 26h1v1h-1zM6 26h1v1h-1zM17 26h1v1h-1zM18 26h1v1h-1zM19 26h1v1h-1zM20 26h1v1h-1zM21 26h1v1h-1zM1 27h1v1h-1zM2 27h1v1h-1zM3 27h1v1h-1zM4 27h1v1h-1zM5 27h1v1h-1zM6 27h1v1h-1zM17 27h1v1h-1zM18 27h1v1h-1zM19 27h1v1h-1zM20 27h1v1h-1zM21 27h1v1h-1zM1 28h1v1h-1zM2 28h1v1h-1zM3 28h1v1h-1zM4 28h1v1h-1zM5 28h1v1h-1zM6 28h1v1h-1zM17 28h1v1h-1zM18 28h1v1h-1zM19 28h1v1h-1zM20 28h1v1h-1zM21 28h1v1h-1zM1 29h1v1h-1zM2 29h1v1h-1zM3 29h1v1h-1zM4 29h1v1h-1zM5 29h1v1h-1zM6 29h1v1h-1zM17 29h1v1h-1zM18 29h1v1h-1zM19 29h1v1h-1zM20 29h1v1h-1zM21 29h1v1h-1z"/></svg><div>HelMiner<small>ESP32-S3</small></div></div><nav aria-label="Navigation"><a href="#dashboard"><i>▦</i>Dashboard</a><a href="#pool"><i>⇄</i>Pool</a><a href="#display"><i>▣</i>Anzeige</a><a href="#system"><i>≡</i>System</a><a href="#device"><i>⚙</i>Einstellungen</a><a href="#audit"><i>≣</i>Audit</a><a href="#swarm"><i>⌘</i>Swarm</a><a href="#about"><i>ⓘ</i>Open Source</a><a href="#paper"><i>₿</i>Whitepaper Bitcoin</a></nav><footer>ESP32-S3 · Update 10</footer></aside><main>
<header><h1 id="heading">Mining-Dashboard</h1><div class="status" role="status"><span id="dot" class="dot"></span><span id="connection">Verbindung wird aufgebaut</span></div></header>
<section id="dashboard"><details class="panel dashboardconfig"><summary>Übersicht anpassen</summary><p class="note">Kacheln einblenden und mit den Pfeilen anordnen. Die Auswahl wird in diesem Browser gespeichert.</p><label class="field">Zeitfenster<select id="layoutRange"><option value="6">1 Minute</option><option value="60">10 Minuten</option><option value="360">1 Stunde</option></select></label><div id="layoutList"></div></details><div id="dashGrid"></div><div class="cards">
<div class="card"><h3>Hashrate</h3><div class="num"><span id="rate">—</span> <em>kH/s</em></div><div class="sub">Aktuelle lokale Messung</div></div>
<div class="card"><h3>Bestätigte Shares gesamt</h3><div class="num" id="ok">—</div><div class="sub" id="reject">— abgelehnt</div></div>
<div class="card"><h3>Beste Difficulty</h3><div class="num" id="best">—</div><div class="sub" id="session">Sitzung —</div></div>
<div class="card"><h3>Chiptemperatur</h3><div class="num"><span id="temp">—</span> <em>°C</em></div><div class="sub">ESP32-S3</div></div></div>
<div class="panel wide"><div class="sectionhead"><h2>Mining-Verlauf</h2><div class="range" aria-label="Zeitfenster"><button data-n="6">1 min</button> <button data-n="60" class="on">10 min</button> <button data-n="360">1 h</button></div></div>
<details class="metricPicker"><summary>Messreihen auswählen</summary><div id="metricList"></div></details><div id="metricValues" class="legend"></div>
<canvas id="plot" role="img" aria-label="Verlauf der lokalen Hashrate und Chiptemperatur"></canvas><p class="plotmsg" id="plotmsg">Erster Messpunkt nach zehn Sekunden.</p></div>
<h2 class="grouphead">Geräte- und Poolverlauf</h2><p id="operatingRange" class="note"></p><div class="trends"><article class="panel trend"><h3>Akkuanschluss · V</h3><output id="vbatValue">—</output><canvas id="vbat" role="img" aria-label="Akkuanschluss · V, zeitlicher Verlauf"></canvas></article><article class="panel trend"><h3>WLAN-Signal · dBm</h3><output id="signalValue">—</output><canvas id="signal" role="img" aria-label="WLAN-Signal · dBm, zeitlicher Verlauf"></canvas></article><article class="panel trend"><h3>Freier Heap · KiB</h3><output id="memoryValue">—</output><canvas id="memory" role="img" aria-label="Freier Heap · KiB, zeitlicher Verlauf"></canvas></article><article class="panel trend"><h3>Bestätigte Shares seit Start</h3><output id="acceptedValue">—</output><canvas id="accepted" role="img" aria-label="Bestätigte Shares seit Start, zeitlicher Verlauf"></canvas></article><article class="panel trend"><h3>Abgelehnte Shares seit Start</h3><output id="rejectedValue">—</output><canvas id="rejected" role="img" aria-label="Abgelehnte Shares seit Start, zeitlicher Verlauf"></canvas></article><article class="panel trend"><h3>Blockvorlagen seit Start</h3><output id="jobsValue">—</output><canvas id="jobs" role="img" aria-label="Blockvorlagen seit Start, zeitlicher Verlauf"></canvas></article></div>
<h2 class="grouphead">Strom am Netzteil</h2><p class="note" id="meterNote">Ohne Stromsensor kein Messwert. Ein INA226 lässt sich unter Einstellungen direkt aktivieren.</p>
<div class="trends meter"><article class="panel trend"><h3>Wirkleistung · W</h3><output id="wattsValue">—</output><canvas id="watts" role="img" aria-label="Wirkleistung · W, zeitlicher Verlauf"></canvas></article><article class="panel trend"><h3>Stromstärke · A</h3><output id="ampsValue">—</output><canvas id="amps" role="img" aria-label="Stromstärke · A, zeitlicher Verlauf"></canvas></article></div>
<div class="details"><div class="panel"><h2>Durchschnitt</h2><dl id="averages"></dl></div><div class="panel"><h2>Share-Antworten</h2><dl id="reasons"></dl></div><div class="panel"><h2>Pool-Verbindung</h2><dl id="poolinfo"></dl></div></div></section>
<section id="pool" hidden><div class="panel formpanel"><h2>Poolprofil bearbeiten</h2><form id="settings"><div class="formgrid">
<label class="field span">Profil<select id="mode"><option value="0">Solo-Mining</option><option value="1">Gemeinschaftliches Pool-Mining</option></select></label>
<p class="note span" id="hint">Poolzugang für Bitcoin SHA-256d über Stratum V1/TCP.</p>
<label class="field">Poolhost<input id="host" maxlength="80" required autocomplete="off" spellcheck="false" placeholder="pool.example.org"></label>
<label class="field">TCP-Port<input id="port" type="number" required min="1" max="65535"></label>
<label class="field span"><span id="userlabel">Wallet / Worker</span><input id="user" maxlength="79" required spellcheck="false" autocomplete="off"></label>
<div class="controls span"><label><input type="checkbox" id="keep"> Gespeichertes Poolpasswort behalten</label></div>
<label class="field span">Poolpasswort<input id="password" type="password" maxlength="79" autocomplete="off" placeholder="Je nach Pool auch leer oder x"></label>
<label class="field span">Web-PIN vom OLED<input id="pin" inputmode="numeric" pattern="[0-9]{6}" required maxlength="6" autocomplete="off" placeholder="6 Ziffern"></label>
<p class="note span">Vom Durchlauf aus PRG einmal kurz drücken. Die sechs Ziffern stehen auf der Seite Web-PIN. Beim Aktivieren startet der Heltec neu. Der Messverlauf beginnt dann von vorn.</p>
<div class="controls span"><button id="save" class="action" type="submit" disabled>Speichern und aktivieren</button><button id="example" type="button" class="secondary" hidden>Braiins-Zugang einsetzen</button></div></div></form><p id="feedback" role="status" class="msg"></p></div></section>
<section id="display" hidden><div class="panel formpanel"><h2>Programme auf dem OLED</h2>
<form id="oledForm"><div class="formgrid"><label class="span"><input id="auto" type="checkbox"> Seiten automatisch wechseln</label>
<label class="field span">Standarddauer in Sekunden<input id="seconds" type="number" required min="2" max="120" step="1"></label>
<div class="span"><h3>Seiten und Reihenfolge</h3><p class="note">Wähle mindestens eine Seite. Die Pfeile ändern die Reihenfolge. Für einzelne Seiten kannst du eine eigene Dauer in Sekunden eintragen. Ein leeres Feld übernimmt die Standarddauer. Bei ausgeschalteter Automatik bleibt die erste ausgewählte Seite stehen.</p><div id="programList"></div></div>
<div class="span"><h3>Eigener Text</h3><p class="note">Bis zu drei Zeilen mit je 18 Zeichen. Aktiviere oben „Eigener Text“, um die Seite im Durchlauf zu sehen.</p></div>
<label class="field span">Zeile 1<input id="line1" maxlength="18" placeholder="Mein NerdMiner"></label>
<label class="field span">Zeile 2<input id="line2" maxlength="18"></label>
<label class="field span">Zeile 3<input id="line3" maxlength="18"></label>
<label class="field span">Oder aus einer UTF-8-Textdatei übernehmen<input id="importText" type="file" accept=".txt,text/plain"></label>
<label class="field span">Web-PIN vom OLED<input id="displayPin" inputmode="numeric" required pattern="[0-9]{6}" maxlength="6" type="password" autocomplete="off" placeholder="6 Ziffern"></label>
<p class="note span">Vom Durchlauf aus PRG einmal kurz drücken. Die PIN ist nur am Gerät sichtbar.</p>
<div class="span"><button id="displaySave" class="action" disabled>Anzeige speichern</button></div></div></form>
<p id="displayMsg" role="status" class="msg"></p><button id="displayRetry" type="button" class="secondary" hidden>Erneut laden</button></div></section>
<section id="system" hidden><div class="sysgrid">
<article class="panel"><h2>Prozessor</h2><dl id="chipInfo"></dl></article>
<article class="panel"><h2>Stromversorgung</h2><div class="num" id="batteryV">—</div><p class="note">Spannung am Akkuanschluss (VBAT). Bei USB-Betrieb kann auch ohne angeschlossenen Akku Spannung anliegen.</p><dl id="powerInfo"></dl></article>
<article class="panel"><h2>Speicher</h2><dl id="memInfo"></dl></article>
<article class="panel"><h2>Netzwerk</h2><dl id="netInfo"></dl></article>
<article class="panel"><h2>Firmware und Betrieb</h2><dl id="runtimeInfo"></dl></article>
</div><p class="msg" role="status" id="systemMsg"></p></section>
<section id="device" hidden><form id="deviceForm" class="panel formpanel"><h2>OLED und Bootlogo</h2>
<label class="field">OLED-Helligkeit <output id="brightnessValue" for="brightness">—</output><input type="range" min="1" max="100" id="brightness"></label>
<div class="logoedit"><canvas id="logoPreview" width="32" height="32" aria-label="Vorschau des Bootlogos"></canvas><div><label class="field">Eigenes Logo (PNG, JPEG oder WebP)<input id="logoFile" type="file" accept="image/png,image/jpeg,image/webp"></label><button class="secondary" type="button" id="logoReset">HelMiner-Logo verwenden</button></div></div>
<p class="note" id="logoStatus">Das Bild wird für das OLED in 32 × 32 Schwarzweißpixel umgewandelt. Weiße Bildteile leuchten.</p>
<h2>DNS und HTTPS</h2><label class="field">Hostname für HTTP im Heimnetz<input id="deviceHost" maxlength="95" autocomplete="off" placeholder="helminer.home.arpa"></label>
<label class="field">Hostname für HTTPS<input id="tlsHost" maxlength="95" autocomplete="off" placeholder="helminer.example.org"></label>
<p class="note">Zum ersten Speichern die Heimnetz-IP vom OLED öffnen. Für direktes HTTPS den lokalen DNS-Namen auf die Miner-IP zeigen lassen. Beide gespeicherten Namen kommen beim Erstellen ins Gerätezertifikat. Optional kann weiterhin ein separater Reverse Proxy verwendet werden.</p>
<h2>Audit-Export</h2><label class="field">Ziel über den Archivdienst<select id="exportMode"><option value="0">Nur am Gerät</option><option value="1">SFTP</option><option value="2">FTP / FTPS</option><option value="3">Google Drive</option></select></label>
<p class="note">Der Archivdienst aus dem USB-Paket läuft auf deinem Server. Er holt neue Ereignisse ab und verwendet die dort hinterlegten Zugangsdaten. Lokal hält der Miner die letzten 32 Ereignisse im RAM.</p>
<label class="field">Web-PIN vom OLED<input id="devicePin" required inputmode="numeric" type="password" pattern="[0-9]{6}" maxlength="6" autocomplete="off"></label>
<button class="action" id="deviceSave" disabled>Einstellungen speichern</button>
<p id="deviceMsg" role="status" class="msg"></p></form>
<form class="panel formpanel access" id="accessForm"><h2>Lokaler Zugriff</h2>
<p id="accessInfo" class="note"></p><label class="field">Änderung<select id="accessOp">
<option value="cert">Neues Gerätezertifikat erstellen</option><option value="https">Geräte-HTTPS einschalten</option><option value="http">Auf HTTP zurückstellen</option><option value="password">Webpasswort setzen oder entfernen</option><option value="shunt">Direkte Strommessung konfigurieren</option></select></label>
<p class="note">Für HTTPS zuerst den gewünschten DNS-Namen speichern, dann das Zertifikat erstellen. Das Stammzertifikat einmal auf dem eigenen Gerät vertrauen, anschließend HTTPS einschalten. Der .local-Name funktioniert mit mDNS auch ohne DNS-Eintrag.</p>
<a id="rootLink" href="/helminer.crt" download hidden>Öffentliches Stammzertifikat herunterladen</a><code id="rootPrint"></code>
<label class="field" id="pwField" hidden>Webpasswort für Benutzer helminer<input id="newPass" type="password" autocomplete="new-password" maxlength="96" placeholder="Mindestens 12 Zeichen, leer zum Entfernen"></label>
<label class="field" id="shuntField" hidden>INA226 am Messpfad<select id="shunt"><option value="0">Kein Sensor</option><option value="100">R100 · 0,100 Ω</option><option value="10">R010 · 0,010 Ω</option></select></label>
<label class="field">Geräte-PIN<input id="accessPin" required inputmode="numeric" type="password" pattern="[0-9]{6}" maxlength="6"></label><button id="accessApply" class="action">Änderung anwenden</button><p id="accessMsg" role="status"></p></form>

<details class="panel formpanel expert"><summary>Expertenmodus · JSON-Konfiguration</summary>
<form id="expertForm"><label class="field">Bereich<select id="expertArea"><option value="settings">Gerät und Netzwerk</option><option value="display">OLED-Programme</option></select></label>
<button class="secondary" type="button" id="expertLoad">Vom Gerät laden</button>
<label class="field">Konfiguration<textarea id="expertJson" rows="12" spellcheck="false" required></textarea></label>
<p class="note">Gerät: DNS-Namen, Helligkeit (1–100 %) und Audit-Ziel (0–3). OLED: Seitenreihenfolge, Wechselzeiten (2–120 s) und Text. In dwell übernimmt 0 die Standarddauer. Die Seiten-IDs stehen in der Anleitung.</p>
<label class="field">Web-PIN vom OLED<input id="expertPin" required inputmode="numeric" type="password" pattern="[0-9]{6}" maxlength="6" autocomplete="off"></label>
<button class="action" id="expertSave" disabled>Konfiguration speichern</button><p id="expertMsg" role="status"></p></form></details></section>
<section id="audit" hidden><article class="panel"><div class="sectionhead"><h2>Geräteereignisse</h2><button type="button" class="secondary" id="auditDownload">JSON herunterladen</button></div><p class="note">Letzte 32 Ereignisse seit dem Start. Ohne Zeitsynchronisation erscheint die Zeit seit dem Einschalten.</p><div id="auditList" class="auditList"></div><p class="msg" id="auditMsg" role="status"></p></article></section>
<section id="swarm" hidden>
<div class="panel"><div class="sectionhead"><h2>Hashrate im Swarm</h2><span id="swarmCount"></span></div><div class="num" id="swarmRate">—</div><output id="swarmTrendValue" hidden></output><canvas class="swplot" id="swarmTrend" aria-label="Gemeinsame Hashrate der letzten zehn Minuten"></canvas><p class="note">kH/s · letzte zehn Minuten in dieser Ansicht. Geräte ohne Meldung werden nach 30 Sekunden aus der Summe entfernt.</p><dl id="swarmNodes"></dl><p class="msg" id="swarmMsg" role="status"></p></div>
<form id="swarmForm" class="panel formpanel access"><h2>Gruppe und Übernahme</h2>
<label class="field">Betriebsart<select id="swRole"><option value="0">Swarm aus</option><option value="1">Geräte im LAN anzeigen</option><option value="2">Leitgerät · OLED-Programme verteilen</option><option value="3">Mitglied · OLED-Programme übernehmen</option></select></label>
<label class="field">Gruppencode<input id="swCode" maxlength="45" autocomplete="off" spellcheck="false"></label><button class="secondary" type="button" id="swCreate">Neuen Code für dieses Leitgerät erzeugen</button><p class="note">Den Code einmal am Leitgerät speichern und auf den Mitgliedern eintragen. Mit der PIN erlaubst du die laufende Übernahme von Helligkeit, Reihenfolge, Zeiten und OLED-Text. Wallet, Poolzugang und Passwörter bleiben gerätespezifisch.</p>
<label class="field">Geräte-PIN<input id="swPin" required type="password" maxlength="6" pattern="[0-9]{6}" inputmode="numeric"></label><button class="action">Swarm speichern</button><p id="swResult" role="status"></p></form></section>

<section id="paper" hidden><iframe id="paperFrame" title="Bitcoin Whitepaper · Englischer Volltext"></iframe></section>
<section id="about" hidden><article class="panel formpanel"><h2>HelMiner für ESP32-S3</h2><p>HelMiner ist ein eigenständiger Open-Source-Fork von NerdMiner_v2 von BitMaker und der NerdMiner-Community. Das Projekt passt Bitcoin-Mining, Bedienung und Weboberfläche an das integrierte OLED der Heltec WiFi LoRa 32 an.</p><dl id="aboutFacts"><div class="row"><dt>USB-Paket 10</dt><dd>Heltec WiFi LoRa 32 V4 · R2 und R8</dd></div><div class="row"><dt>Display</dt><dd>128 × 64 Pixel · I²C</dd></div><div class="row"><dt>V3</dt><dd>Eigenes Build für WiFi LoRa 32 V3.2 (ESP32-S3FN8). Hardwaretest ausstehend.</dd></div><div class="row"><dt>Upstream-Lizenz</dt><dd>MIT · © 2023 Bitmaker</dd></div></dl>
<p>OSMU (Open Source Miners United) dokumentiert Open-Source-Mininghardware und das NerdMiner-Umfeld. Quellpatch, Build-Anleitung und Lizenztexte liegen im USB-Paket unter „Quellen“.</p><p><a href="https://github.com/BitMaker-hub/NerdMiner_v2" target="_blank" rel="noopener noreferrer">NerdMiner auf GitHub</a> · <a href="https://osmu.wiki/" target="_blank" rel="noopener noreferrer">OSMU-Wiki</a></p></article></section>

</main></div><script>
'use strict';
const $=id=>document.getElementById(id), nf=(v,d=1)=>Number.isFinite(v)?v.toLocaleString('de-DE',{minimumFractionDigits:d,maximumFractionDigits:d}):'—';
const diff=v=>v>0?new Intl.NumberFormat('de-DE',{maximumSignificantDigits:4,notation:v>=1e5?'compact':'standard'}).format(v):'—';
let stats=null,profiles=null,range=60,changing=false,waiting=false,lastSeen=0,previousBoot=null;
function text(id,v){$(id).textContent=v}
function rows(id,values){const dl=$(id);dl.replaceChildren();for(const [k,v] of values){const row=document.createElement('div'),dt=document.createElement('dt'),dd=document.createElement('dd');row.className='row';dt.textContent=k;dd.textContent=v;row.append(dt,dd);dl.append(row)}}
function view(){let page=location.hash.slice(1);if(!['dashboard','pool','display','system','device','audit','about','swarm','paper'].includes(page))page='dashboard';for(const v of ['dashboard','pool','display','system','device','audit','about','swarm','paper'])$(v).hidden=v!==page;document.querySelectorAll('nav a').forEach(a=>a.classList.toggle('active',a.hash==='#'+page));text('heading',{dashboard:'Mining-Dashboard',pool:'Pool-Einstellungen',display:'OLED-Anzeige',system:'System',device:'Einstellungen',audit:'Audit',about:'Open Source',swarm:'Swarm',paper:'Whitepaper Bitcoin'}[page]);if(page==='paper'&&!$('paperFrame').hasAttribute('src'))$('paperFrame').src='/whitepaper';extraTick();if(page==='pool'&&!profiles)loadProfiles();if(page==='display'&&!programs)loadPrograms();if(page==='dashboard')requestAnimationFrame(draw)}
const programNames=['','Hashrate','Shares · gefunden und bestätigt','Uhrzeit und Datum','Bitcoin-Kurs in Euro','Beste Difficulty und 32-Bit-Shares','Blockvorlagen und Kandidaten','Rechenarbeit und Laufzeit','Chiptemperatur und CPU-Takt','Heimnetz-IP und WLAN-Signal','Pool und Port','Wallet / Worker','Eigener Text'];
let programs=null,loadingPrograms=false;
function displayMessage(message,error=false){text('displayMsg',message);$('displayMsg').classList.toggle('error',error)}
function renderPrograms(){
  const list=$('programList');list.replaceChildren();
  programs.forEach((item,i)=>{
    const row=document.createElement('div'),label=document.createElement('label'),check=document.createElement('input');
    row.className='program';check.type='checkbox';check.checked=item.enabled;check.onchange=()=>{item.enabled=check.checked};
    label.append(check,' '+programNames[item.id]);row.append(label);
    const duration=document.createElement('input');duration.type='number';duration.min='2';duration.max='120';duration.step='1';duration.className='duration';
    duration.placeholder='Standard';duration.value=item.seconds||'';duration.setAttribute('aria-label','Sekunden für '+programNames[item.id]);
    duration.oninput=()=>{item.seconds=duration.value};row.append(duration);
    for(const direction of [-1,1]){
      const dest=i+direction,btn=document.createElement('button');
      btn.type='button';btn.className='secondary';btn.textContent=direction<0?'↑':'↓';btn.disabled=dest<0||dest>=programs.length;
      btn.setAttribute('aria-label',programNames[item.id]+(direction<0?' nach oben':' nach unten'));
      btn.onclick=()=>{[programs[i],programs[dest]]=[programs[dest],programs[i]];renderPrograms();list.children[dest].querySelector('input').focus()};
      row.append(btn);
    }
    list.append(row);
  });
}
async function loadPrograms(){
  if(loadingPrograms)return; loadingPrograms=true;$('displayRetry').hidden=true;
  try{
    const p=JSON.parse(await request('/api/display'));
    const remaining=programNames.map((_,i)=>i).slice(1).filter(id=>!p.order.includes(id));
    programs=[...p.order,...remaining].map(id=>({id,enabled:p.order.includes(id),seconds:p.dwell[id-1]}));
    p.lines.forEach((line,i)=>{$('line'+(i+1)).value=line});
    $('auto').checked=p.automatic;$('seconds').value=p.seconds;renderPrograms();$('displaySave').disabled=false;displayMessage('');
  }catch(e){displayMessage('Anzeige konnte nicht geladen werden.',true);$('displayRetry').hidden=false}
  finally{loadingPrograms=false}
}
function validLine(line){return /^[\x20-\x7E\u00A0-\u00FF]{0,18}$/u.test(line)}
$('importText').onchange=async ev=>{
  const input=ev.target,file=input.files[0];
  if(!file)return;
  try{
    if(file.size>256)throw Error('Die Datei ist zu lang.');
    const value=(await file.text()).replace(/^\uFEFF/,'').replace(/\r\n?/g,'\n').replace(/\n$/,'');
    const lines=value.split('\n');
    if(lines.length>3||!lines.every(validLine))throw Error('Bitte höchstens drei Zeilen mit je 18 lateinischen Zeichen verwenden.');
    for(let i=0;i<3;i++)$('line'+(i+1)).value=lines[i]||'';
    displayMessage('Text übernommen. Zum Anwenden die Anzeige speichern.');
  }catch(e){displayMessage(e.message,true)}
  finally{input.value=''}
};
$('displayRetry').onclick=loadPrograms;
$('oledForm').onsubmit=async ev=>{
  ev.preventDefault();if(!programs||$('displaySave').disabled)return;
  const order=programs.filter(p=>p.enabled).map(p=>p.id);
  if(!order.length){displayMessage('Wähle mindestens eine Seite aus.',true);return}
  const dwell=Array(programNames.length-1).fill(0);for(const item of programs)dwell[item.id-1]=Number(item.seconds)||0;
  const lines=[1,2,3].map(i=>$('line'+i).value);
  if(!lines.every(validLine)){displayMessage('Erlaubt sind bis zu 18 lateinische Zeichen je Zeile, einschließlich Umlauten und ß.',true);return}
  const payload={lines,dwell,automatic:$('auto').checked,seconds:Number($('seconds').value),order,pin:$('displayPin').value};
  $('displaySave').disabled=true;
  try{displayMessage(await request('/api/display',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)}));$('displayPin').value=''}
  catch(e){displayMessage(e.message,true)}
  finally{$('displaySave').disabled=false}
};
function chartData(){return stats?stats.history.slice(-range):[]}
const operatingCharts = [
  ['vbat','Akkuanschluss','V',2,0.001,2,'#73ddbe'],
  ['signal','WLAN-Signal','dBm',3,1,0,'#78bcff'],
  ['memory','Freier Heap','KiB',4,1,0,'#c6acff'],
  ['accepted','Bestätigte Shares','Shares',5,1,0,'#73ddbe'],
  ['rejected','Abgelehnte Shares','Shares',6,1,0,'#ffb682'],
  ['jobs','Blockvorlagen','Jobs',7,1,0,'#78bcff']
];
function trend(id, points, digits, color, unit, latest=points[points.length-1]){
  const c=$(id), g=c.getContext('2d'), w=c.clientWidth, h=c.clientHeight;
  if(w<40 || h<20)return;
  const scale=Math.min(devicePixelRatio||1,2);
  c.width=w*scale;c.height=h*scale;g.scale(scale,scale);
  const values=points.filter(Number.isFinite);
  text(id+'Value',Number.isFinite(latest)?nf(latest,digits)+' '+unit:'—');
  if(!values.length)return;
  const low=Math.min(...values),high=Math.max(...values),pad=(high-low)*0.12 || Math.pow(10,-digits);
  const x0=52,x1=w-5,y0=8,y1=h-16;
  const y=v=>y1-(v-low+pad)/(high-low+2*pad)*(y1-y0);
  g.font='10px monospace';g.textAlign='right';
  for(const value of low===high?[low]:[low,high]){
    g.strokeStyle='#314155';g.beginPath();g.moveTo(x0,y(value));g.lineTo(x1,y(value));g.stroke();
    g.fillStyle='#a2b4c9';g.fillText(nf(value,digits),x0-5,y(value)+3);
  }
  g.strokeStyle=g.fillStyle=color;g.lineWidth=2;g.beginPath();let joined=false;
  points.forEach((v,i)=>{
    if(!Number.isFinite(v)){joined=false;return}
    const x=x1-(points.length-1-i)*(x1-x0)/(range-1);
    if(joined)g.lineTo(x,y(v));else{g.moveTo(x,y(v));g.fillRect(x-1,y(v)-1,2,2)}
    joined=true;
  });
  g.stroke();
}
const meterPoints=new Map();
let meterBusy=false,lastMeter=0,currentMeter=null;
function drawOperating(){
  const history=chartData();
  if($('operatingRange'))text('operatingRange','Zeitfenster '+(range===360?'1 Stunde':range===60?'10 Minuten':'1 Minute')+' · ein Punkt alle 10 Sekunden');
  for(const [id,,unit,index,factor,precision,color] of operatingCharts){
    trend(id,history.map(p=>Number.isFinite(p[index])?p[index]*factor:null),precision,color,unit);
  }
  if(stats?.shunt){
    trend('watts',history.map(p=>p[8]),3,'#ffb682','W');trend('amps',history.map(p=>p[9]),3,'#b4a2ff','A');
    text('meterNote',Number.isFinite(history.at(-1)?.[8])?'INA226 · direkt am Messpfad':'INA226 · noch kein gültiger Messwert');return;
  }
  const now=Math.floor(Date.now()/10000);
  const series=Array.from({length:range},(_,i)=>meterPoints.get(now-range+1+i));
  const latest=currentMeter && Date.now()-currentMeter.time<20000 ? currentMeter : {};
  trend('watts',series.map(p=>p?.apower),2,'#ffb682','W',latest.apower??null);
  trend('amps',series.map(p=>p?.current),3,'#c6acff','A',latest.current??null);
}
async function pollMeter(){
  if(stats?.shunt || stats?.nativeTls || location.protocol!=='https:' || $('dashboard').hidden || meterBusy || Date.now()-lastMeter<10000)return;
  meterBusy=true;lastMeter=Date.now();
  try{
    const body=await request('/meter/power');
    if(!body){currentMeter=null;text('meterNote','Kein externer Strommesser am Proxy eingerichtet.');return}
    const reading=JSON.parse(body);
    if(!Number.isFinite(reading.apower) && !Number.isFinite(reading.current))throw Error();
    const bucket=Math.floor(Date.now()/10000);
    currentMeter={apower:reading.apower,current:reading.current,time:Date.now()};
    meterPoints.set(bucket,currentMeter);
    for(const t of meterPoints.keys())if(t<=bucket-360)meterPoints.delete(t);
    text('meterNote','Steckdose inkl. Netzteil · Verlauf dieser Browsersitzung.');
  }catch{ currentMeter=null;text('meterNote','Strommesser über den Proxy nicht erreichbar.'); }
  finally{meterBusy=false;if(!$('dashboard').hidden)drawOperating()}
}
function render(s){stats=s;text('rate',nf(s.rate));text('temp',nf(s.temp));text('ok',nf(s.totalOk,0));text('reject',nf(s.ok,0)+' bestätigt seit Start · '+nf(s.reject,0)+' abgelehnt');text('best',diff(s.best));text('session','Sitzung '+diff(s.session));text('connection',['Pool wird verbunden','Pool-Anmeldung','Am Pool angemeldet','Anmeldung abgelehnt'][s.state]||'Warte auf Pool');$('dot').classList.toggle('ok',s.state===2);
rows('averages',['1 Minute','10 Minuten','1 Stunde'].map((k,i)=>[k,s.means[i]==null?'sammelt Daten':nf(s.means[i])+' kH/s']));
rows('reasons',[['Lokal gefunden',nf(s.found,0)],['Vom Pool bestätigt',nf(s.ok,0)],['Veraltet',nf(s.stale,0)],['Duplikat',nf(s.duplicate,0)],['Difficulty zu niedrig',nf(s.low,0)],['Sonstige Ablehnung',nf(Math.max(0,s.reject-s.stale-s.duplicate-s.low),0)]]);
rows('poolinfo',[['Profil',s.active?'Gemeinschaft':'Solo'],['Server',s.host+':'+s.port],['Pool-Difficulty',diff(s.diff)],['Blockvorlagen',nf(s.jobs,0)]]);
draw();pollMeter()}
async function request(path,opt={}){const ctrl=new AbortController(),id=setTimeout(()=>ctrl.abort(),7000);try{const r=await fetch(path,{cache:'no-store',...opt,signal:ctrl.signal});const v=await r.text();if(!r.ok)throw Error(v||'Anfrage fehlgeschlagen');return v}finally{clearTimeout(id)}}
function feedback(msg,error=false){text('feedback',msg);$('feedback').classList.toggle('error',error)}
function fill(){if(!profiles)return;const m=Number($('mode').value),p=profiles.profiles[m];$('host').value=p.host;$('port').value=p.port;$('user').value=p.user;$('password').value='';$('pin').value='';$('keep').checked=p.hasPassword;$('keep').disabled=!p.hasPassword;$('password').disabled=p.hasPassword;$('example').hidden=!m;text('userlabel',m?'Stratum-Benutzer / Worker':'Öffentliche Wallet / Worker');text('hint',m?'BTC über Stratum V1/TCP. Auszahlung und Mindest-Difficulty bestimmt der Anbieter. Für den ESP32 sind sehr niedrige Share-Ziele wichtig.':'Solo-Endpunkt des Anbieters und öffentliche Auszahlungsadresse eintragen.')}
async function loadProfiles(){if(changing)return;changing=true;try{profiles=JSON.parse(await request('/api/pools'));$('mode').value=profiles.active;fill();$('save').disabled=false}catch(e){feedback('Poolprofile nicht erreichbar.',true)}finally{changing=false}}
$('mode').onchange=()=>{fill();feedback('')};$('keep').onchange=()=>{$('password').disabled=$('keep').checked};
$('example').onclick=()=>{$('host').value='stratum.braiins.com';$('port').value=3333;$('keep').checked=false;$('password').disabled=false;$('password').value='';$('user').value='';$('user').placeholder='konto.worker';$('user').focus();feedback('Eigenes Braiins-Konto und Worker eintragen.')};
$('settings').onsubmit=async ev=>{ev.preventDefault();if(!profiles||waiting)return;const payload={mode:Number($('mode').value),host:$('host').value.trim(),port:Number($('port').value),user:$('user').value.trim(),pin:$('pin').value};if(!$('keep').checked)payload.password=$('password').value;$('save').disabled=true;try{const msg=await request('/api/pools',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)});feedback(msg);waiting=true;previousBoot=stats?stats.boot:null;$('pin').value='';$('password').value='';text('connection','Neustart läuft')}catch(e){feedback(e.message||'Speichern fehlgeschlagen.',true);$('save').disabled=false}};
async function tick(){try{const s=JSON.parse(await request('/api/stats'));if(waiting&&previousBoot!==null&&s.boot!==previousBoot){waiting=false;profiles=null;feedback('Neues Profil aktiv.');location.hash='dashboard';}else if(waiting&&previousBoot===null){previousBoot=s.boot;if(s.ms<10000){waiting=false;profiles=null;location.hash='dashboard'}}render(s);lastSeen=Date.now();if(!$('pool').hidden&&!profiles)loadProfiles()}catch(e){$('dot').classList.remove('ok');text('connection',waiting?'Heltec startet neu':lastSeen?'Verbindung unterbrochen':'Heltec nicht erreichbar')}finally{extraTick();setTimeout(tick,5000)}}
let deviceLoaded=false,readingDevice=false,pendingLogo=null,editingImage=0,auditSnapshot=null,extraBusy=false;
const bootCanvas=$('logoPreview'),logoCtx=bootCanvas.getContext('2d');
let standardLogo='';
function previewLogo(hex){
  hex=hex || standardLogo;
  logoCtx.fillStyle='#091321';logoCtx.fillRect(0,0,32,32);logoCtx.fillStyle='#85e1d0';
  for(let i=0;i<128;i++){const v=parseInt(hex.slice(i*2,i*2+2),16);for(let bit=0;bit<8;bit++)if(v&(1<<bit))logoCtx.fillRect((i%4)*8+bit,i>>2,1,1)}
}
function devMsg(msg,error=false){text('deviceMsg',msg);$('deviceMsg').classList.toggle('error',error)}
$('brightness').oninput=()=>text('brightnessValue',$('brightness').value+' %');
$('logoReset').onclick=()=>{++editingImage;pendingLogo='';$('logoFile').value='';previewLogo(standardLogo);devMsg('HelMiner-Logo ausgewählt.')};
$('logoFile').onchange=async ev=>{
  const sequence=++editingImage,file=ev.target.files[0];if(!file)return;
  if(file.size>2*1024*1024){devMsg('Bitte ein Bild unter 2 MiB wählen.',true);return}
  const url=URL.createObjectURL(file);
  try{
    const img=new Image();img.src=url;await img.decode();if(sequence!==editingImage)return;
    const c=document.createElement('canvas');c.width=c.height=32;const g=c.getContext('2d');
    g.fillStyle='black';g.fillRect(0,0,32,32);const scale=32/Math.max(img.width,img.height),w=img.width*scale,h=img.height*scale;
    g.drawImage(img,(32-w)/2,(32-h)/2,w,h);const rgba=g.getImageData(0,0,32,32).data,bytes=new Uint8Array(128);
    for(let i=0;i<1024;i++)if(rgba[4*i]*.299+rgba[4*i+1]*.587+rgba[4*i+2]*.114>=128)bytes[i>>3]|=1<<(i%8);
    pendingLogo=Array.from(bytes,x=>x.toString(16).padStart(2,'0')).join('');previewLogo(pendingLogo);devMsg('Logo für den nächsten Start vorbereitet.');
  }catch(e){devMsg('Das Bild konnte nicht gelesen werden.',true)}finally{URL.revokeObjectURL(url)}
};
async function loadDevice(){
  if(readingDevice||deviceLoaded)return;readingDevice=true;
  try{const s=JSON.parse(await request('/api/settings'));
    $('brightness').value=s.brightness;$('brightness').oninput();$('deviceHost').value=s.hostname;$('tlsHost').value=s.tlsHost;
    $('exportMode').value=s.exportMode;standardLogo=s.defaultLogo;previewLogo(s.logo);deviceLoaded=true;$('deviceSave').disabled=false;devMsg('');
  }catch(e){devMsg('Einstellungen konnten nicht geladen werden.',true)}finally{readingDevice=false}
}
$('deviceForm').onsubmit=async ev=>{
  ev.preventDefault();if(!deviceLoaded||$('deviceSave').disabled)return;
  const data={hostname:$('deviceHost').value.trim(),tlsHost:$('tlsHost').value.trim(),exportMode:Number($('exportMode').value),brightness:Number($('brightness').value),pin:$('devicePin').value};
  if(pendingLogo!==null)data.logo=pendingLogo;
  $('deviceSave').disabled=true;
  try{devMsg(await request('/api/settings',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(data)}));$('devicePin').value='';pendingLogo=null}
  catch(e){devMsg(e.message,true)}finally{$('deviceSave').disabled=false}
};
const kib=b=>nf(b/1024,0)+' KiB',mib=b=>nf(b/1048576,1)+' MiB';
function hardware(s){
  const rev=Math.trunc(s.revision/100)+'.'+s.revision%100;
  rows('chipInfo',[['Modell',s.chip+(s.psramChipMiB?'R'+s.psramChipMiB:s.profile==='V3.2 FN8'?'FN8':'')],['Architektur','Xtensa LX7 · 32 Bit'],['Kerne / Takt',s.cores+' × '+s.cpuMHz+' MHz'],['Silizium-Revision','v'+rev],['Quarz',s.xtalMHz+' MHz'],['Chiptemperatur',nf(s.temp)+' °C']]);
  text('batteryV',s.vbatMv>=100?nf(s.vbatMv/1000,2)+' V':'Kein Messsignal');
  rows('powerInfo',[['Messpunkt','VBAT · ADC1'],['Strom / Leistung',stats?.shunt?'INA226 · siehe Dashboard':'Kein Stromsensor aktiviert'],['Ladezustand / Restlaufzeit','Kein Ladezustandssensor']]);
  rows('memInfo',[['Heap frei / gesamt',kib(s.heapFree)+' / '+kib(s.heapTotal)],['Minimum / größter freier Block',kib(s.heapMin)+' / '+kib(s.maxAlloc)],['PSRAM im Chip (eFuse)',s.psramChipMiB?s.psramChipMiB+' MiB':'Unbekannt'],['PSRAM für Firmware',s.psramUsable?kib(s.psramFree)+' frei / '+mib(s.psramUsable):'Nicht initialisiert'],['Flash / Takt',mib(s.flash)+' / '+s.flashMHz+' MHz']]);
  rows('netInfo',[['SSID',s.ssid],['WLAN',s.rssi+' dBm · Kanal '+s.channel],['IP / Netzmaske',s.ip+' / '+s.netmask],['Gateway',s.gateway],['DNS-Server',s.dns],['WLAN-MAC',s.mac]]);
  rows('runtimeInfo',[['Firmware','HelMiner 10 · '+s.profile],['ESP-IDF',s.sdk],['App / Partition',mib(s.appBytes)+' / '+mib(s.appCapacity)+' ('+s.partition+')'],['Startgrund',s.reset],['Betriebszeit',Math.floor(s.uptime/3600)+' h '+Math.floor(s.uptime/60)%60+' min']]);
}
function showAudit(s){
  auditSnapshot=s;const list=$('auditList');list.replaceChildren();
  for(const e of [...s.events].reverse()){
    const row=document.createElement('div');row.className='auditrow';
    const stamp=document.createElement('time'),level=document.createElement('span'),msg=document.createElement('span');
    stamp.textContent=e.utc?new Date(e.utc*1000).toLocaleString('de-DE'):'Start + '+e.uptime+' s';
    level.textContent=e.level;level.className=e.level==='Info'?'info':'notice';msg.textContent=e.event;row.append(stamp,level,msg);list.append(row);
  }
}
$('auditDownload').onclick=()=>{if(!auditSnapshot)return;const url=URL.createObjectURL(new Blob([JSON.stringify(auditSnapshot,null,2)],{type:'application/json'}));const a=document.createElement('a');a.href=url;a.download='helminer-audit.json';a.click();setTimeout(()=>URL.revokeObjectURL(url),3000)};
async function extraTick(){
  const p=location.hash.slice(1);if(p==='swarm'){getSwarm();return}if(p==='device'){loadDevice();getAccess();return}
  if(extraBusy||!['system','audit'].includes(p))return;extraBusy=true;
  try{const s=JSON.parse(await request('/api/'+p));if(p==='system')hardware(s);else showAudit(s);text(p+'Msg','')}
  catch(e){text(p+'Msg','Daten nicht erreichbar. Erneuter Versuch in fünf Sekunden.')}
  finally{extraBusy=false}
}

const expertFields={
  settings:['hostname','tlsHost','brightness','exportMode'],
  display:['automatic','seconds','order','dwell','lines']
};
let expertSource='',expertBusy=false;
function expertConfig(area,data){
  return Object.fromEntries(expertFields[area].map(key=>[key,data[key]]));
}
async function loadExpert(){
  if(expertBusy)return;
  expertBusy=true;
  const area=$('expertArea').value;
  $('expertArea').disabled=$('expertLoad').disabled=$('expertSave').disabled=true;
  try{
    expertSource='';const data=JSON.parse(await request('/api/'+area));
    expertSource=JSON.stringify(expertConfig(area,data));
    $('expertJson').value=JSON.stringify(JSON.parse(expertSource),null,2);
    $('expertSave').disabled=false;text('expertMsg','Aktive Konfiguration geladen.');
  }catch{ text('expertMsg','Laden fehlgeschlagen.');}
  finally{expertBusy=false;$('expertArea').disabled=$('expertLoad').disabled=false}
}
$('expertArea').onchange=loadExpert;$('expertLoad').onclick=loadExpert;
$('expertForm').onsubmit=async event=>{
  event.preventDefault();if(expertBusy||!expertSource)return;
  expertBusy=true;
  const area=$('expertArea').value;
  $('expertSave').disabled=$('expertLoad').disabled=$('expertArea').disabled=true;
  try{
    const data=JSON.parse($('expertJson').value);
    if(!data || Object.keys(data).sort().join('|')!==expertFields[area].slice().sort().join('|'))
      throw Error('Die geladenen Feldnamen müssen vollständig erhalten bleiben.');
    const latest=JSON.parse(await request('/api/'+area));
    if(JSON.stringify(expertConfig(area,latest))!==expertSource)
      throw Error('Konfiguration am Gerät geändert. Bitte neu laden und Änderungen prüfen.');
    const message=await request('/api/'+area,{method:'POST',headers:{'Content-Type':'application/json'},
        body:JSON.stringify({...data,pin:$('expertPin').value})});
    $('expertPin').value='';expertSource=JSON.stringify(expertConfig(area,data));text('expertMsg',message);
    if(area==='settings'){pendingLogo=null;deviceLoaded=false;await loadDevice()}else{programs=null}
  }catch(e){text('expertMsg',e instanceof SyntaxError?'JSON-Syntax prüfen.':e.message)}
  finally{expertBusy=false;$('expertSave').disabled=$('expertLoad').disabled=$('expertArea').disabled=false}
};

const metrics=[
 ['rate','Hashrate','kH/s',0,1,1,'#70baff'],['temp','Chiptemperatur','°C',1,1,1,'#6ddfc2'],
 ...operatingCharts.map(([id,title,unit,index,factor,digits,color])=>[id,title,unit,index,factor,digits,color]),
 ['watts','Leistung','W',8,1,3,'#ffb682'],['amps','Stromstärke','A',9,1,3,'#b4a2ff']
];
const layoutIds=['cardRate','cardTotal','cardDiff','cardTemp','mainChart','vbat','signal','memory','accepted','rejected','jobs','watts','amps','averages','reasons','poolinfo'];
const defaults={order:layoutIds,hidden:[],metrics:['rate','temp'],range:60};
let layout;
try{layout=JSON.parse(localStorage.getItem('helminer.layout.v1'))||{}}catch{layout={}}
function keys(input,allowed){return Array.isArray(input)?[...new Set(input.filter(k=>allowed.includes(k)))]:[]}
if(!layout || typeof layout!=='object' || Array.isArray(layout))layout={};
layout.order=keys(layout.order,layoutIds);layout.order.push(...layoutIds.filter(k=>!layout.order.includes(k)));
layout.hidden=keys(layout.hidden,layoutIds);
layout.metrics=Array.isArray(layout.metrics)?keys(layout.metrics,metrics.map(m=>m[0])):[...defaults.metrics];
range=[6,60,360].includes(layout.range)?layout.range:60;
function storeLayout(){layout.range=range;try{localStorage.setItem('helminer.layout.v1',JSON.stringify(layout))}catch{}}
const widgets=new Map();
function mountDashboard(){
 const dash=$('dashboard'),grid=$('dashGrid');
 const cards=[...dash.querySelectorAll('.card')];
 layoutIds.forEach((id,i)=>{
   const element=i<4?cards[i]:id==='mainChart'?$('plot').closest('.panel'):$(id).closest('.panel');
   widgets.set(id,element);if(i<4)element.classList.add('smallcard');if(id==='mainChart')element.classList.add('fullchart');
 });
 for(const e of widgets.values())grid.append(e);
 dash.querySelectorAll(':scope > .cards,:scope > .details,:scope > .trends,:scope > .grouphead,:scope > #operatingRange').forEach(e=>e.remove());
 $('watts').closest('article').append($('meterNote'));
 for(const metric of metrics){
   const label=document.createElement('label'),check=document.createElement('input');
   check.type='checkbox';check.checked=layout.metrics.includes(metric[0]);
   check.onchange=()=>{layout.metrics=[...$('metricList').querySelectorAll('input:checked')].map(e=>e.value);storeLayout();draw()};
   check.value=metric[0];label.style.color=metric[6];label.append(check,' '+metric[1]);$('metricList').append(label);
 }
 $('layoutRange').value=range;$('layoutRange').onchange=()=>document.querySelector('[data-n="'+$('layoutRange').value+'"]').click();
 layoutControls();document.querySelectorAll('[data-n]').forEach(b=>b.classList.toggle('on',Number(b.dataset.n)===range));
}
function layoutControls(){
 const list=$('layoutList');list.replaceChildren();
 layout.order.forEach((id,index)=>{
   const widget=widgets.get(id),label=widget.querySelector('h2,h3').textContent;
   $('dashGrid').append(widget);widget.hidden=layout.hidden.includes(id);
   const row=document.createElement('div'),name=document.createElement('label'),check=document.createElement('input');
   check.type='checkbox';check.checked=!widget.hidden;check.onchange=()=>{layout.hidden=layout.hidden.filter(x=>x!==id);if(!check.checked)layout.hidden.push(id);widget.hidden=!check.checked;storeLayout();draw()};
   name.append(check,' '+label);row.append(name);
   for(const [step,arrow] of [[-1,'↑'],[1,'↓']]){const j=index+step,btn=document.createElement('button');btn.type='button';btn.className='secondary';btn.textContent=arrow;btn.disabled=j<0||j>=layout.order.length;btn.setAttribute('aria-label',label+' '+arrow);btn.onclick=()=>{[layout.order[index],layout.order[j]]=[layout.order[j],layout.order[index]];storeLayout();layoutControls();draw()};row.append(btn)}
   list.append(row);
 });
}
function measurements(metric,data){
 const [id,,,index,factor]=metric,now=Math.floor(Date.now()/10000);
 return data.map((point,i)=>{
   if(Number.isFinite(point[index]))return point[index]*factor;
   if((id==='watts'||id==='amps') && !stats?.shunt){const r=meterPoints.get(now-data.length+1+i);return r?.[id==='watts'?'apower':'current']??null}
   return null;
 });
}
function draw(){
 if($('dashboard').hidden)return;
 drawOperating();
 const c=$('plot');if(c.closest('article,div.panel').hidden)return;
 const data=chartData(),sel=metrics.filter(m=>layout.metrics.includes(m[0]));
 const g=c.getContext('2d'),w=c.clientWidth,h=c.clientHeight;
 if(w<20||h<20)return;const scale=Math.min(devicePixelRatio||1,2);c.width=w*scale;c.height=h*scale;g.scale(scale,scale);
 const left=56,right=w-12,top=15,bottom=h-26,multiple=sel.length>1;
 g.font='11px monospace';const legends=$('metricValues');legends.replaceChildren();
 function labelGrid(lo,hi,digits){
  for(let i=0;i<=4;i++){const y=bottom-(bottom-top)*i/4;g.strokeStyle='#314155';g.beginPath();g.moveTo(left,y);g.lineTo(right,y);g.stroke();g.fillStyle='#b0bfd2';g.textAlign='right';g.fillText(multiple?(i*25)+'%':nf(lo+(hi-lo)*i/4,digits),left-6,y+3)}
 }
 if(multiple)labelGrid(0,100,0);
 for(const metric of sel){
   const [,title,unit,,,digits,color]=metric,points=measurements(metric,data),values=points.filter(Number.isFinite);
   const legend=document.createElement('span');legend.style.color=color;
   let lo=Math.min(...values),hi=Math.max(...values);
   legend.textContent=title+' · '+(values.length?nf(lo,digits)+'–'+nf(hi,digits)+' '+unit:'keine Messung');legends.append(legend);
   if(!values.length)continue;
   if(lo===hi){const margin=Math.max(Math.abs(lo)*.01,10**-digits);lo-=margin;hi+=margin;}
   if(!multiple)labelGrid(lo,hi,digits);
   g.strokeStyle=g.fillStyle=color;g.lineWidth=1.8;g.beginPath();let joined=false;
   points.forEach((v,i)=>{if(!Number.isFinite(v)){joined=false;return}const x=right-(points.length-i-1)*(right-left)/(range-1),y=bottom-(v-lo)*(bottom-top)/(hi-lo);if(joined)g.lineTo(x,y);else{g.moveTo(x,y);g.fillRect(x-1,y-1,2,2)}joined=true});g.stroke();
 }
 g.fillStyle='#a2b4c9';g.textAlign='left';g.fillText(range===360?'−1 h':range===60?'−10 min':'−1 min',left,h-5);g.textAlign='right';g.fillText('zuletzt',right,h-5);
 text('plotmsg',!sel.length?'Messreihen auswählen.':multiple?'Jede Kurve ist zwischen ihrem eigenen Minimum und Maximum skaliert. Die Legende zeigt die Messwerte.':'Achse in '+sel[0][2]+' · ein Messpunkt alle zehn Sekunden.');
}
let accessData=null,accessLoading=false,swarmData=null,swarmLoading=false;
const swarmSamples=new Map();
async function getAccess(){
 if(accessLoading || accessData)return;accessLoading=true;
 try{
  accessData=JSON.parse(await request('/api/access'));const a=accessData;
  text('accessInfo',(a.tls?'Geräte-HTTPS aktiv':'HTTP aktiv')+' · '+a.name+' · Webpasswort '+(a.password?'aktiv':'aus'));
  $('shunt').value=a.shunt;$('rootLink').hidden=!a.fingerprint;text('rootPrint',a.fingerprint?'SHA-256 · '+a.fingerprint:'');
 }catch{ text('accessInfo','Zugriffsdaten werden erneut geladen.');}finally{accessLoading=false}
}
$('accessOp').onchange=()=>{$('pwField').hidden=$('accessOp').value!=='password';$('shuntField').hidden=$('accessOp').value!=='shunt'};
async function accessPost(payload){return request('/api/access',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)})}
$('accessForm').onsubmit=async ev=>{
 ev.preventDefault();const op=$('accessOp').value;
 if(op==='cert' && accessData?.fingerprint && !confirm('Neues Stammzertifikat erstellen? Das neue Zertifikat muss erneut auf deinen Geräten vertraut werden.'))return;
 $('accessApply').disabled=true;
 try{
   const name=accessData?.name||location.hostname;
   const msg=await accessPost({action:op,pin:$('accessPin').value,value:op==='shunt'?Number($('shunt').value):op==='password'?$('newPass').value:null});
   text('accessMsg',msg+(op==='https'?' Danach öffnen: https://'+name:op==='http'?' Danach öffnen: http://'+name:''));
   if(op==='https'||op==='http'){const a=document.createElement('a');a.href=(op==='https'?'https://':'http://')+name+'/';a.textContent=' Dashboard öffnen';$('accessMsg').append(a)}
   $('newPass').value=$('accessPin').value='';accessData=null;if(op!=='https'&&op!=='http')await getAccess();
 }catch(e){text('accessMsg',e.message)}finally{$('accessApply').disabled=false}
};
function renderSwarm(s){
 text('swarmRate',nf(s.total)+' kH/s');text('swarmCount',(s.peers.length+1)+' Geräte inkl. dieses Miners');
 const list=$('swarmNodes');list.replaceChildren();
 for(const p of [{id:s.id,rate:s.localRate},...s.peers]){
   const row=document.createElement('div'),dt=document.createElement('dt'),dd=document.createElement('dd');row.className='row';
   if(p.ip){const a=document.createElement('a');a.href=(p.tls?'https://':'http://')+p.ip+'/';a.textContent='HelMiner '+p.id.slice(-6)+' · '+p.ip;dt.append(a);if(p.pool)dt.append(document.createElement('br'),p.pool)}else dt.textContent='Dieses Gerät · '+p.id.slice(-6);
   dd.textContent=nf(p.rate)+' kH/s';row.append(dt,dd);list.append(row);
 }
 const slot=Math.floor(Date.now()/10000);swarmSamples.set(slot,s.total);
 for(const t of swarmSamples.keys())if(t<slot-60)swarmSamples.delete(t);
 const oldRange=range;try{range=60;trend('swarmTrend',Array.from({length:60},(_,i)=>swarmSamples.get(slot-59+i)),1,'#6ddfc2','kH/s')}finally{range=oldRange}
}
async function getSwarm(){
 if(swarmLoading)return;swarmLoading=true;
 try{const s=JSON.parse(await request('/api/swarm'));if(!swarmData)$('swRole').value=s.role;swarmData=s;renderSwarm(s);text('swarmMsg',s.role===0?'Swarm deaktiviert.':s.role===1?'Lokale Erkennung. Mit Webpasswort eine geschlossene Gruppe koppeln.':'Geschlossene Gruppe aktiv.')}
 catch(e){text('swarmMsg','Swarm nicht erreichbar.')}finally{swarmLoading=false}
}
$('swCreate').onclick=()=>{
 if(!swarmData)return;const key=crypto.getRandomValues(new Uint8Array(16));
 $('swRole').value='2';$('swCode').value=swarmData.id+'-'+Array.from(key,b=>b.toString(16).padStart(2,'0')).join('');
 text('swResult','Code für die Mitglieder kopieren und hier mit der PIN speichern.');
};
$('swarmForm').onsubmit=async ev=>{
 ev.preventDefault();const btn=$('swarmForm').querySelector('button.action');btn.disabled=true;
 try{const msg=await accessPost({action:'swarm',pin:$('swPin').value,role:Number($('swRole').value),code:$('swCode').value.trim().toLowerCase()});text('swResult',msg);$('swPin').value='';swarmSamples.clear();swarmData=null;await getSwarm()}
 catch(e){text('swResult',e.message)}finally{btn.disabled=false}
};

mountDashboard();
document.querySelectorAll('[data-n]').forEach(btn=>btn.onclick=()=>{range=Number(btn.dataset.n);$('layoutRange').value=range;storeLayout();document.querySelectorAll('[data-n]').forEach(b=>b.classList.toggle('on',b===btn));draw()});window.addEventListener('resize',draw);window.addEventListener('hashchange',view);view();tick();
</script></body></html>)WEB";

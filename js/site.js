"use strict";
/* ---- The two addresses. Leave them empty until they are real. While empty, the page shows no such button. ---- */
const PLAY_URL = "";                                            /* a working build of the game */
const GITHUB_URL = "https://github.com/theymightbe/little-guys";                                          /* the project's page on GitHub */

const $ = s => document.querySelector(s), $$ = s => [...document.querySelectorAll(s)], any = a => a[Math.random() * a.length | 0];
document.documentElement.classList.add("yes");
if (PLAY_URL) { $$("[data-play]").forEach(a => { a.href = PLAY_URL; a.hidden = false; }); $$("[data-no-play]").forEach(a => { a.hidden = true; }); $("#sing").classList.remove("big"); }
if (GITHUB_URL) { $("[data-github]").hidden = false; $("[data-github-link]").href = GITHUB_URL; }

/* ---- what he says. Every line here is from the game; "|" is where he takes a breath ---- */
const SAY = {
  hello:["oh, it's you.", "is it always this bright?", "i've been thinking. it's exhausting.", "i like it when you're around.", "so what do you do all day?|i eat.", "is it nice out? nobody tells me.", "thanks for not making it weird.", "what do you do when i'm asleep?", "everybody says be yourself.|have they met everybody?", "you people invented clocks.|now you're always late.", "i know what you're thinking.|i don't. i wish i did.", "i'd run for office, but i don't run.|i'd walk for office.", "i've thought about why we're here.|no idea.", "i've got a good ear. i don't know which one.", "nobody knows what they're doing.|some of them have nicer shoes."],
  born:["i heard you through the shell.", "i was folded up.", "is it morning?", "you're very big.", "you waited for me.", "so this is it?", "i just got here.", "where am i now?"],
  kid:["well? play something.", "i'm hungry. i eat notes. play.", "don't be shy. it's only me. play.", "go on, thumbs. play.", "you do know how this works?|you play. i eat."],
  tease:["that's it? i got up for that.", "i've eaten better.", "were you even looking at the keys?", "did you mean to do that? be honest.", "i've met rocks with more to say.", "i chewed on that. not for long.", "was that the warm-up?", "take a breath. now try it awake."],
  fine:["that'll do. i mean that nicely.", "hm. i've decided i like it.", "go on. i'm listening. i like this.", "that was better than the quiet."],
  praise:["that was delicious. more like that.", "you're good at this. lucky me.", "that was worth hatching for.", "that's my new favorite.", "i could listen to you all day.|i have all day.", "that was beautiful. i went a bit quiet.", "you just made that up? wow."],
  fast:["so you can hurry when you want to.", "oh, now you're in a rush."], slow:["so you do know how to wait.", "the first slow one. i nearly dozed off."],
  cold:["is there a draft? i feel a draft.", "i'm cold. i don't want to make a fuss.|i'm making a fuss.", "i can't feel my feet. i only have the two."], hot:["it's boiling in here. i'm not a soup.", "who touched the heating? was it you?", "i'm sweating. it's not attractive."],
  hungry:["is there any food? actual food?", "my stomach is talking. it's not happy."], full:["stop. no more food. i'm begging you.", "are you fattening me up for something?", "i ate all that. why did i eat all that?"],
  warmed:["it's warm again. you remembered. hm.", "i can feel my feet. thank you for that."], cooled:["that's better. i can think again.", "you turned it down. you're a kind person."], fed:["that food was all right. thank you.", "i ate. i'm nicer when i eat. you'll see."],
  won:["i won. did you see? tell me you saw.", "that's a cup. with handles.|we did that.", "i won. i thanked you in my head."], lost:["i lost. the food was good, though.", "i came second. there were two of us.", "i lost. it's not your fault.|it's a bit your fault."],
  rival:["i've been practicing. in the bath.", "i don't want to win. i want you to lose.", "be gentle. i won't be.", "my mother's in the crowd. don't look.", "i was good once. tonight, again."], champ:["i've won this nine times. i'm tired.", "you're short for a finalist.", "sing well. it makes me look better."],
  wait:["hello? it's your turn.", "are you still there? i'll show you again.", "hello? is your mind somewhere else?"] };
const left = new Map(), line = k => { let a = left.get(k); if (!a || !a.length) left.set(k, a = [...SAY[k]].sort(() => Math.random() - 0.5)); return a.pop(); };   /* none twice until all are used */

/* ---- moving or not ---- */
const wants = matchMedia("(prefers-reduced-motion: reduce)"); let calm = wants.matches, noise = true, paused = false;
const face = (el, mouth, eyes) => { if (mouth !== undefined) el.style.setProperty("--c", mouth); if (eyes !== undefined) el.style.setProperty("--r", eyes); };      /* star.png: mouth shut, ajar, open, chewing; eyes open, shut, left, right, wide */

/* ---- sound: the game's synthesizer, recorded ---- */
let ac, bank, loading; const wake = () => { if (!noise) return Promise.reject(); ac = ac || new (window.AudioContext || window.webkitAudioContext)(); if (ac.state !== "running") ac.resume(); return loading = loading || fetch("audio/sounds.aac").then(r => { if (!r.ok) throw Error(r.status); return r.arrayBuffer(); }).then(b => new Promise((ok, no) => ac.decodeAudioData(b, ok, no))).then(b => { bank = b; }).catch(e => { loading = null; throw e; }); };
const play = (name, rate = 1, vol = 0.8) => wake().then(() => { const s = ac.createBufferSource(), g = ac.createGain(), [at, len] = SOUNDS[name]; s.buffer = bank; s.playbackRate.value = rate; g.gain.value = vol; s.connect(g).connect(ac.destination); s.start(0, at, len); }).catch(() => {});

/* ---- talking: a letter every 38 ms, as in the game ---- */
const talks = new Map();
function say(box, text, guy, quiet) {
  const out = box.firstElementChild, parts = text.split("|"); clearTimeout(talks.get(box)); if (!quiet) $("#live").textContent = parts.join(" ");
  const part = () => { const t = parts.shift(); let n = calm ? t.length : 0; const step = () => { n++; out.textContent = t.slice(0, n); if (guy && !calm) face(guy, n < t.length ? (n >> 1) % 2 * 2 : 0); if (!quiet && !calm && n % 4 === 1 && bank) play("talk", 0.9 + Math.random() * 0.25, 0.35); if (n < t.length) talks.set(box, setTimeout(step, 38)); else { if (guy) face(guy, 0); if (parts.length) talks.set(box, setTimeout(part, 1500)); } }; step(); }; part();
}

/* ---- he blinks, and he watches you ---- */
const eyes = $$("#star .star, #pen-guy, #table-guy, #f-guy"); let mx = -1, my = 0;
addEventListener("pointermove", e => { mx = e.clientX; my = e.clientY; if (!calm && e.pointerType === "mouse" && Math.random() < 0.12) twinkle(mx + 8, my + 10); }, { passive:true });
const look = el => { if (mx < 0) return 0; const b = el.getBoundingClientRect(), d = mx - b.left - b.width / 2; return d < -b.width * 0.6 ? 2 : d > b.width * 0.6 ? 3 : 0; };
setInterval(() => { if (!calm) for (const el of eyes) if (!el.dataset.held) { const blink = Math.random() < 0.05; face(el, undefined, blink ? 1 : look(el)); } }, 130);
function twinkle(x, y) { const t = document.createElement("i"); t.className = "twinkle"; t.style.left = x + "px"; t.style.top = y + "px"; document.body.append(t); setTimeout(() => t.remove(), 600); }
const hold = (el, m, e, ms) => { el.dataset.held = 1; face(el, m, e); setTimeout(() => { delete el.dataset.held; face(el, 0, 0); }, ms); };

/* ---- the one at the top ---- */
const star = $("#star .star"), starSays = $("#star-says"); let song = null, raf = 0, said = -1;
$("#star").onclick = () => { if (song && !song.paused) return; wake().catch(() => {}); play("key" + any([55, 62, 69]), 1, 0.6); hold(star, 2, 4, 260); setTimeout(() => say(starSays, line("hello"), star), 270); };
const stopSong = () => { if (song) song.pause(); };
const ended = () => { cancelAnimationFrame(raf); face(star, 0); document.body.classList.remove("singing"); $("#sing").textContent = "make him sing"; };
function sync() { const ms = song.currentTime * 1000, m = SONG.mouth; let lo = 0, hi = m.length; while (lo < hi) { const k = lo + hi >> 1; if (m[k] <= ms) lo = k + 1; else hi = k; } face(star, lo && ms - m[lo - 1] < 150 ? 2 : 0);
  const solo = ms > SONG.solo[0] && ms < SONG.solo[0] + 3840, k = solo ? 99 : SONG.says.reduce((a, s, i) => s[0] <= ms ? i : a, -1); if (k !== said) { said = k; if (k >= 0) say(starSays, solo ? "your turn" : SONG.says[k][1], null, true); } raf = requestAnimationFrame(sync); }
$("#sing").onclick = () => {
  if (song && !song.paused) return stopSong();
  if (!song) { song = new Audio("audio/song.aac"); song.onpause = ended; song.onended = ended; song.onerror = () => { ended(); $("#now").textContent = "He won't sing in this browser. It isn't personal."; }; }
  song.muted = !noise; said = -1; song.play().then(() => { document.body.classList.add("singing"); $("#sing").textContent = "make him stop"; $("#now").textContent = `Now singing: ${SONG.title}. ${SONG.style[0].toUpperCase() + SONG.style.slice(1)}. A minute and a half, all of it.`; sync(); }).catch(ended); };

/* ---- the keychain ---- */
const clip = $("#clip"), steps = $$("#steps button"), source = clip.parentNode.querySelector("source"); let at = 0;
const rolling = $$("img[data-clip]"), frame = () => { if (source) source.remove(); clip.src = `img/clips/${steps[at].dataset.clip}${calm || paused ? "-still" : ""}.png`; clip.alt = steps[at].dataset.alt; };
const turn = i => { at = (i + steps.length) % steps.length; paused = false; steps.forEach((b, k) => b.setAttribute("aria-pressed", k === at)); frame(); };
steps.forEach((b, i) => { b.onclick = () => { turn(i); const r = clip.getBoundingClientRect(); if (r.top < 0 || r.bottom > innerHeight) clip.scrollIntoView({ block:"center", behavior:calm ? "auto" : "smooth" }); }; });
$("#nub-a").onclick = () => { turn(at - 1); play("pop", 1.2, 0.4); }; $("#nub-b").onclick = () => { turn(at + 1); play("pop", 1.4, 0.4); }; $("#nub-c").onclick = () => { paused = !paused; frame(); };

/* ---- look after him. His heater and his lunch ---- */
const pen = $("#pen"), penGuy = $("#pen-guy"); let warm = 2, food = 5, was = "cold"; const tint = ["#8fb4cc", "#8fb4cc", "#9ab8c2", "#a5bda8", "#b2c48f", "#b8c890", "#c4c487", "#d2b878", "#dca468", "#e08f5c", "#e27a52"];
for (let i = 0; i < 12; i++) { const b = document.createElement("i"); b.style.cssText = `left:${(i * 53 + 7) % 97}%;animation-delay:-${(i * 0.71) % 2.4}s`; $(".bits").append(b); }
function care(fell) {
  const now = warm < 3 ? "cold" : warm > 7 ? "hot" : food < 3 ? "hungry" : food > 8 ? "full" : "ok"; pen.className = "pen " + now; pen.style.backgroundColor = tint[warm]; $(".bits").hidden = now !== "cold" && now !== "hot"; $("#m-warm").value = warm; $("#m-food").value = food;
  const key = now !== "ok" ? now : was === "cold" ? "warmed" : was === "hot" ? "cooled" : fell ? "fed" : "fine"; if (now !== was || fell || Math.random() < 0.4) say($("#pen-says"), line(key), penGuy); was = now; }
$("#b-warm").onclick = () => { wake().catch(() => {}); warm = Math.min(10, warm + 1); food = Math.max(0, food - (Math.random() < 0.5)); care(); }; $("#b-cool").onclick = () => { wake().catch(() => {}); warm = Math.max(0, warm - 1); food = Math.max(0, food - (Math.random() < 0.5)); care(); };
$("#b-food").onclick = () => { food = Math.min(10, food + 2); play("chew"); hold(penGuy, 3, 1, 350); setTimeout(() => care(1), 360); };
pen.className = "pen cold";

/* ---- his language, worked out by the game's own code ---- */
const TONGUE = [[0, "muvu yolo yoyanaki. hata ratitonoke."], [10, "muvu been yoyanaki. hata exhausting."], [40, "muvu been thinking. it's exhausting."], [100, "muvu been thinking. it's exhausting."], [500, "i've been thinking. it's exhausting."]];
$("#songs").oninput = e => { const [n, t] = TONGUE[e.target.value]; $("#songs-n").textContent = n; $("#tongue").textContent = t; e.target.setAttribute("aria-valuetext", n + " songs"); };

/* ---- the adoption center ---- */
const LETTERS = [[63, 64], [125], [4, 63, 68, 64, 32], [4, 63, 68, 64, 32], [63, 64], [56, 84, 84, 84, 24], [], [24, 164, 164, 164, 124], [60, 64, 64, 32, 124], [28, 160, 160, 160, 124], [72, 84, 84, 84, 36]];      /* the title, a number a column of dots */
const pound = $$("#pound button"), names = pound.map(b => b.textContent.trim()), voices = $$("#voices button").map(b => b.dataset.v); let mine = 0;
const choose = (i, loud) => { mine = i; pound.forEach((b, k) => b.setAttribute("aria-pressed", k === i)); $("#chosen").style.setProperty("--r", i); $("#kind").textContent = names[i]; $("#cert").hidden = true; if (loud) { $$(".logo").forEach(l => l.style.setProperty("--g", i + 1));      /* the title takes the colours of whoever it is about, as in the game */ $("#cast-says").textContent = line("hello").split("|").join(" "); $("#chosen").style.setProperty("--c", 4); setTimeout(() => $("#chosen").style.setProperty("--c", 2), 500); play("v-" + voices[i % voices.length], 1, 0.6); } };
pound.forEach((b, i) => { b.onclick = () => choose(i, 1); }); choose(0);
$("#paper").onsubmit = async e => { e.preventDefault(); const name = $("#pet-name").value.trim() || "kevin", c = $("#cert-pic"), q = c.getContext("2d"), art = new Image(), leaf = new Image(), ink = new Image(); ink.src = "img/logo-ink.png"; art.src = "img/cast.png"; leaf.src = "img/garden.png"; await Promise.all([art.decode(), leaf.decode(), ink.decode(), document.fonts.load('16px "Little Guys"')]);
  const write = (t, x, y, s, col) => { q.font = `${s}px "Little Guys", Verdana`; q.fillStyle = col; q.fillText(t, x, y, 330); };
  q.imageSmoothingEnabled = false; q.fillStyle = "#daac6c"; q.fillRect(0, 0, 640, 400); q.drawImage(leaf, 0, 0, 320, 109, 0, 182, 640, 218); q.fillStyle = "#fff7ef"; q.fillRect(24, 24, 592, 290); q.fillStyle = "#212029"; for (const [x, y, w, h] of [[24, 24, 592, 4], [24, 310, 592, 4], [24, 24, 4, 290], [612, 24, 4, 290], [34, 34, 572, 2], [34, 302, 572, 2], [34, 34, 2, 270], [604, 34, 2, 270]]) q.fillRect(x, y, w, h);
  q.drawImage(art, 4 * 88 + 14, mine * 72, 60, 72, 44, 58, 180, 216); write("certificate of adoption", 244, 84, 24, "#b02a48"); write("this is", 244, 122, 16, "#212029"); write(name.toLowerCase(), 244, 164, 40, "#212029"); write("he is a " + names[mine] + ".", 244, 202, 16, "#212029"); write("he lives with you now.", 244, 228, 16, "#212029"); write("feed him notes. no returns.", 244, 254, 16, "#212029");
  let x = 246; LETTERS.forEach((bits, i) => { for (const top of [0, 1]) bits.forEach((v, a) => { for (let b = 0; b < 8; b++) if (v >> b & 1) { if (top) q.drawImage(ink, i * 5 + a, (mine + 1) * 8 + b, 1, 1, x + a * 3, 268 + b * 3, 3, 3); else { q.fillStyle = "#212029"; q.fillRect(x + a * 3 - 2, 266 + b * 3, 7, 9); } } }); x += (bits.length || 3) * 3 + 3; });
  $("#cert").hidden = false; c.setAttribute("aria-label", `certificate of adoption. this is ${name}. he is a ${names[mine]}. he lives with you now. feed him notes. no returns.`); $("#cert-save").href = c.toDataURL(); $("#cert-save").download = (name.replace(/[^\w-]+/g, "-").toLowerCase() || "little-guy") + ".png"; $("#live").textContent = name + " is yours."; play("fanfare"); $("#cert").scrollIntoView({ block:"nearest" }); };

/* ---- play him something ---- */
const NOTES = [67, 69, 71, 72, 74, 76, 78, 79], LETTER = "asdfghjk", SKY = ["#74a898", "#926e7e", "#6892b6", "#a6907a", "#5e749e", "#daac6c", "#b27a8e", "#c8b262"], keys = $("#keys"), table = $("#table"), eater = $("#table-guy"); let got = [], quietFor = 0;
const key = i => { const n = NOTES[i], from = [55, 62, 69, 76].reduce((a, k) => Math.abs(k - n) < Math.abs(a - n) ? k : a); play("key" + from, 2 ** ((n - from) / 12)); stopSong(); const b = keys.children[i]; b.classList.add("on"); setTimeout(() => b.classList.remove("on"), 160); table.style.setProperty("--note", SKY[i]); if (!got.length) $("#cookies").replaceChildren(); got.push([performance.now(), i]); hold(eater, 1, 4, 220); clearTimeout(quietFor); quietFor = setTimeout(eat, 1100); };
function eat() { const p = got; got = []; const n = p.length, gap = n > 1 ? (p[n - 1][0] - p[0][0]) / (n - 1) : 400, kinds = new Set(p.map(x => x[1])).size, leap = p.some((x, i) => i && Math.abs(x[1] - p[i - 1][1]) > 2), c = Math.min(5, 1 + (n > 2) + (n > 4) + (kinds > 2) + leap);
  for (let i = 0; i < c; i++) setTimeout(() => { const s = document.createElement("span"); s.className = "sp icon"; $("#cookies").append(s); play("chew", 1, 0.6); hold(eater, 3, 1, 200); }, i * 260);
  setTimeout(() => say($("#table-says"), line(n > 5 && gap < 200 ? "fast" : n > 2 && gap > 700 ? "slow" : c < 3 ? "tease" : c < 4 ? "fine" : "praise"), eater), c * 260 + 200); }
NOTES.forEach((n, i) => { const b = document.createElement("button"); b.type = "button"; b.textContent = LETTER[i]; b.setAttribute("aria-label", "note " + (i + 1)); b.onpointerdown = e => { e.preventDefault(); if (b.hasPointerCapture && b.hasPointerCapture(e.pointerId)) b.releasePointerCapture(e.pointerId); key(i); }; b.onpointerenter = e => { if (e.buttons & 1 || (e.pointerType === "touch" && e.pressure)) if (e.relatedTarget && keys.contains(e.relatedTarget)) key(i); }; b.onclick = e => { if (!e.detail) key(i); }; keys.append(b); });
let near = false; new IntersectionObserver(a => { near = a[0].isIntersecting; }, { threshold:0.4 }).observe(table);
addEventListener("keydown", e => { if (!near || e.repeat || e.ctrlKey || e.metaKey || e.altKey || /INPUT|TEXTAREA/.test(e.target.tagName) || $("#zoom").open) return; const i = LETTER.indexOf(e.key.toLowerCase()); if (i >= 0) key(i); });

/* ---- voices, hats ---- */
$$("#voices button").forEach(b => { b.onclick = () => { stopSong(); play("v-" + b.dataset.v); }; });
$$("#hats button").forEach((b, i) => { b.onclick = () => { $$("#hats button").forEach((o, k) => o.setAttribute("aria-pressed", k === i)); face($("#hat-big"), i % 8, i / 8 | 0); $("#hat-name").textContent = b.title; play("bell", 0.8 + i / 40, 0.4); }; });

/* ---- the tournament ---- */
const scene = $("#scene"), rival = $("#f-rival"), rivalSays = $("#rival-says"); let place = 2, tired = 0;
const pose = k => { if (place === 2) face(rival, k); else face(rival, k === 1 ? 4 : 2, place ? 7 : 1); };
const go = p => { place = p; scene.dataset.at = p; rival.className = "sp " + (p === 2 ? "champ" : "cast"); rival.style.setProperty("--r", 0); pose(1); clearTimeout(tired); tired = setTimeout(() => pose(0), 1400); $$("#venues button").forEach((b, k) => b.setAttribute("aria-pressed", k === p)); say(rivalSays, line(p === 2 ? "champ" : "rival")); play("claps"); };
$$("#venues button").forEach((b, i) => { b.onclick = () => go(i); });
$$("[data-throw]").forEach(b => { b.onclick = () => { const k = +b.dataset.throw, t = document.createElement("span"), g = $("#f-guy"), top = g.offsetTop + g.offsetHeight * 0.25, x = g.offsetLeft + g.offsetWidth / 2 - 32; t.className = "sp prize thrown"; face(t, k); t.style.left = x + "px"; t.style.top = top + "px"; if (!calm) t.style.transform = `translate(${scene.clientWidth * 0.4}px,${scene.clientHeight * 0.6}px)`; scene.append(t); wake().catch(() => {}); t.getBoundingClientRect(); t.style.transform = "none";
  setTimeout(() => { play(k === 6 ? "claps" : "pop", k === 6 ? 1 : 0.6); hold(g, k === 6 ? 2 : 1, k === 6 ? 0 : 1, 500); setTimeout(() => say(rivalSays, line(k === 6 ? "won" : "lost"), g), 510); }, calm ? 0 : 450); setTimeout(() => t.remove(), 1600); }; });

/* ---- pictures ---- */
const shots = $$("#shots a"), zoom = $("#zoom"); let seen = 0; const open = i => { seen = (i + shots.length) % shots.length; const im = shots[seen].querySelector("img"); zoom.querySelector("img").src = shots[seen].getAttribute("href"); zoom.querySelector("img").alt = im.alt; zoom.querySelector("p").textContent = shots[seen].nextElementSibling.textContent; if (!zoom.open) zoom.showModal(); };
if (zoom.showModal) { shots.forEach((a, i) => { a.onclick = e => { if (e.ctrlKey || e.metaKey || e.shiftKey) return; e.preventDefault(); open(i); }; }); $("#z-prev").onclick = () => open(seen - 1); $("#z-next").onclick = () => open(seen + 1); zoom.onclick = e => { if (e.target === zoom) zoom.close(); }; zoom.onkeydown = e => { if (e.key === "ArrowLeft") open(seen - 1); if (e.key === "ArrowRight") open(seen + 1); }; }

/* ---- the last egg ---- */
const egg = $("#egg-pic"), nest = $("#nest-says"); let taps = 0, /* the ones whose egg is in cast.png */ inside = any([0, 1, 2, 4, 5, 7, 8, 11, 12, 13, 14, 15, 17]); egg.style.setProperty("--r", inside);
$("#egg").onclick = () => { taps++; const b = $("#egg"); b.classList.remove("shake"); void b.offsetWidth; b.classList.add("shake");
  if (taps < 3) { play("pop", 0.8 + taps * 0.2, 0.6); say(nest, taps === 1 ? "zzz" : "hello?"); return; }
  if (taps === 3) { play("pop"); setTimeout(() => play("baby67"), 200); face(egg, 1); b.setAttribute("aria-label", "poke " + names[inside]); say(nest, line("born")); $("#egg-hint").textContent = `It's a ${names[inside]}. Well done. He's your problem now.`; return; }
  if (taps < 6) { play("baby67", 1 + taps / 20, 0.7); say(nest, line("kid")); return; }
  if (taps === 6) { face(egg, 2); play("fanfare"); say(nest, "i used to be an egg. simpler times."); $("#egg-hint").textContent = "He grew up. They do that. You can adopt him further up, if you two got along."; choose(inside); return; }
  face(egg, 4); setTimeout(() => face(egg, 2), 400); play("v-" + voices[inside % voices.length], 1, 0.7); say(nest, line("hello")); };

/* ---- guy of the day: the same one for everybody, until midnight ---- */
const day = Math.floor((Date.now() - new Date().getTimezoneOffset() * 60000) / 86400000); $("#daily").style.setProperty("--r", day * 7 % names.length); $("#daily-name").textContent = names[day * 7 % names.length]; $("#daily-says").textContent = SAY.hello[day * 4 % SAY.hello.length].split("|").join(" ");

/* ---- a button for your website ---- */
$("#copy").onclick = async e => { const base = location.href.split(/[?#]/)[0].replace(/index\.html$/, ""), code = `<a href="${base}"><img src="${base}img/badge-little-guys.png" width="88" height="31" alt="little guys" style="image-rendering:pixelated"></a>`; try { await navigator.clipboard.writeText(code); e.target.textContent = "copied. thanks."; } catch (x) { prompt("copy this:", code); } setTimeout(() => { e.target.textContent = "copy the code"; }, 2500); };

/* ---- switches ---- */
const quieten = on => { calm = on; document.documentElement.classList.toggle("calm", on); $("#t-move").textContent = "wiggling: " + (on ? "off" : "on"); $("#t-move").setAttribute("aria-pressed", !on); if (on) eyes.forEach(el => face(el, 0, 0)); };
quieten(calm); const reel = () => rolling.forEach(i => { const s = i.parentNode.querySelector("source"); if (s) s.remove(); i.src = `img/clips/${i.dataset.clip}${calm ? "-still" : ""}.png`; }); $("#t-move").onclick = () => { quieten(!calm); frame(); reel(); }; wants.addEventListener("change", e => { quieten(e.matches); frame(); reel(); });
$("#t-sound").onclick = e => { noise = !noise; e.target.textContent = "sound: " + (noise ? "on" : "off"); e.target.setAttribute("aria-pressed", noise); if (song) song.muted = !noise; if (!noise && ac) ac.suspend(); };
const title = document.title; document.addEventListener("visibilitychange", () => { document.title = document.hidden ? any(SAY.wait) : title; });

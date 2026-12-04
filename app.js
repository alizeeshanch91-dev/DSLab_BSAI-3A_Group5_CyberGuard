"use strict";

// CyberGuard frontend. All the thinking is done by the C++ program,
// this page only asks it questions and draws the answers.

const $ = (id) => document.getElementById(id);
const term = $("term");
const cmdBox = $("cmd");

const CREAM = "#f0e7cb";
const CREAM2 = "#b9b196";
const GREEN = "#39ff7a";
const GREEN2 = "#22b155";
const GREEN3 = "#145a30";
const FONT = "12px Consolas, 'Lucida Console', 'Courier New', monospace";

const reduceMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

let state = null;
let graph = { nodes: [], edges: [] };
let near = [];            // near[i] = list of nodes linked to node i
let selected = -1;        // node picked on the map
let busy = false;
const typed = [];         // commands typed before
let typedPos = 0;

// ---------- small helpers ----------

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
const pad2 = (n) => String(n).padStart(2, "0");
const bar = (n) => "█".repeat(n) + "░".repeat(10 - n);

function el(tag, cls, text) {
  const e = document.createElement(tag);
  if (cls) e.className = cls;
  if (text !== undefined) e.textContent = text;
  return e;
}

function levelClass(sev) {
  if (sev >= 9) return "crit";
  if (sev >= 7) return "high";
  if (sev >= 5) return "med";
  return "low";
}

function kindName(k) {
  if (k === "I") return "IP";
  if (k === "U") return "USER";
  return "SERVER";
}

async function api(path, method) {
  const options = { method: method || "GET" };
  if (options.method === "POST") options.headers = { "X-CyberGuard": "1" };
  const res = await fetch(path, options);
  return res.json();
}

// ---------- terminal ----------

function print(text, cls) {
  term.appendChild(el("div", "line " + (cls || ""), text));
  term.scrollTop = term.scrollHeight;
}

function warn(text) {
  print("!! " + text, "warn");
}

function printAlert(a) {
  print("#" + pad2(a.id) + " [" + a.label + "] " + bar(a.severity) + " " + a.severity + "/10", "alert " + levelClass(a.severity));
  print("    event " + a.eventId + " @ " + pad2(a.hour) + ":00  " + a.ip + "  " + a.user + " -> " + a.server + "  " + a.type, "dim");
  print("    " + a.reason, "dim");
}

function showHelp() {
  print("commands:", "cream");
  print("  load              read events.txt into the queue");
  print("  process           check every queued event against the rules");
  print("  review            take the most urgent alert (heap -> stack)");
  print("  undo              put the last reviewed alert back");
  print("  history           show reviewed alerts");
  print("  trace <name>      BFS and DFS from an IP, user or server");
  print("  report            suspicious activity report");
  print("  blacklist <ip>    add an IP to the blacklist");
  print("  status            show the counters");
  print("  clear             clear this screen");
  print("keys: 1 load  2 process  3 review  4 undo  5 report  / prompt", "dim");
}

// ---------- panels ----------

const counterBoxes = {};

function setCounter(name, value) {
  if (!counterBoxes[name]) {
    const box = el("div", "counter");
    box.appendChild(el("span", "", name));
    counterBoxes[name] = box.appendChild(el("b", "", "0"));
    $("counters").appendChild(box);
  }
  const b = counterBoxes[name];
  if (b.textContent !== String(value)) {
    b.textContent = value;
    b.classList.remove("bump");
    void b.offsetWidth;
    b.classList.add("bump");
  }
}

function alertItem(a, first) {
  const box = el("div", "item " + levelClass(a.severity) + (first ? " first" : ""));
  const head = el("div", "head");
  head.appendChild(el("span", "", "#" + pad2(a.id) + " [" + a.label + "] " + bar(a.severity) + " " + a.severity));
  if (first) head.appendChild(el("span", "next", "  < NEXT"));
  box.appendChild(head);
  box.appendChild(el("div", "meta", a.ip + "  " + a.user + " -> " + a.server + "  " + a.type + " " + pad2(a.hour) + ":00"));
  box.appendChild(el("div", "reason", a.reason));
  box.addEventListener("click", () => run("trace " + a.ip));
  return box;
}

function fillList(id, alerts, emptyText, markFirst) {
  const box = $(id);
  box.textContent = "";
  if (alerts.length === 0) {
    box.appendChild(el("div", "empty", emptyText));
    return;
  }
  alerts.forEach((a, i) => box.appendChild(alertItem(a, markFirst && i === 0)));
}

function levelLine(name, count, max) {
  let filled = max === 0 ? 0 : Math.round((count / max) * 10);
  if (count > 0 && filled === 0) filled = 1;
  return name.padEnd(9) + bar(filled) + " " + count;
}

function renderState(s) {
  state = s;
  setCounter("QUEUE", s.queue);
  setCounter("PROCESSED", s.processed);
  setCounter("ALERTS", s.raised);
  setCounter("PENDING", s.pendingCount);
  setCounter("REVIEWED", s.reviewed);

  const max = Math.max(s.critical, s.high, s.medium, s.low);
  $("levels").textContent = [
    levelLine("CRITICAL", s.critical, max),
    levelLine("HIGH", s.high, max),
    levelLine("MEDIUM", s.medium, max),
    levelLine("LOW", s.low, max)
  ].join("\n");

  fillList("pending", s.pending, "-- no pending alerts --", true);
  fillList("history", s.history, "-- nothing reviewed yet --", false);
}

function setLink(online) {
  $("dot").className = "dot " + (online ? "on" : "off");
  $("linkText").textContent = online ? "BACKEND ONLINE" : "BACKEND OFFLINE";
}

async function refresh() {
  const results = await Promise.all([api("/api/state"), api("/api/graph")]);
  graph = results[1];
  near = graph.nodes.map(() => []);
  graph.edges.forEach((e) => {
    near[e[0]].push(e[1]);
    near[e[1]].push(e[0]);
  });
  if (selected >= graph.nodes.length) selected = -1;
  renderState(results[0]);
  layout();
  draw();
}

// ---------- commands ----------

async function doLoad() {
  const r = await api("/api/load", "POST");
  if (!r.ok) {
    warn(r.error);
    return;
  }
  print(r.loaded + " events pushed into the queue.", "ok");
  await refresh();
}

async function doProcess() {
  const r = await api("/api/process", "POST");
  if (!r.ok) {
    warn(r.error);
    return;
  }
  print("scanning " + r.processed + " events...", "dim");
  for (const a of r.alerts) {
    printAlert(a);
    await sleep(reduceMotion ? 0 : 130);
  }
  print("done. " + r.alerts.length + " alerts raised.", "ok");
  await refresh();
}

async function doReview() {
  const r = await api("/api/review", "POST");
  if (!r.ok) {
    warn(r.error);
    return;
  }
  printAlert(r.alert);
  print("marked as reviewed.", "ok");
  await refresh();
}

async function doUndo() {
  const r = await api("/api/undo", "POST");
  if (!r.ok) {
    warn(r.error);
    return;
  }
  print("alert #" + pad2(r.alert.id) + " moved back to pending.", "ok");
  await refresh();
}

async function doHistory() {
  const s = await api("/api/state");
  if (s.history.length === 0) {
    print("nothing reviewed yet.", "dim");
    return;
  }
  print("reviewed alerts (latest first):", "cream");
  s.history.forEach((a) => print("  #" + pad2(a.id) + " " + a.label + "  " + a.ip + "  " + a.reason, "dim"));
}

async function doTrace(name) {
  if (!name) {
    warn("usage: trace <ip | user | server>");
    return;
  }
  const r = await api("/api/trace?name=" + encodeURIComponent(name));
  if (!r.ok) {
    warn(r.error);
    return;
  }
  print("BFS from " + r.start + " (closest first):", "cream");
  r.bfs.forEach((n) => {
    print("  " + n.dist + " hop  " + n.name + "  [" + kindName(n.kind) + "]" + (n.suspicious ? "  <SUSPICIOUS>" : ""), n.suspicious ? "cream" : "");
  });
  print("DFS from " + r.start + " (deep first):", "cream");
  print("  " + r.dfs.join(" > "), "dim");

  selected = graph.nodes.findIndex((n) => n.name === r.start);
  draw();
}

async function doReport() {
  const r = await api("/api/report");
  if (r.items.length === 0) {
    print("no suspicious nodes yet. load and process the events first.", "dim");
    return;
  }
  r.items.forEach((item) => {
    print("SUSPICIOUS IP " + item.name, "cream");
    print("  touched: " + item.touched.join("  "), "dim");
    if (item.shares.length > 0) print("  shares a server/user with: " + item.shares.join("  "), "dim");
    else print("  shares nothing with other suspicious nodes.", "dim");
  });
}

async function doBlacklist(ip) {
  if (!ip) {
    warn("usage: blacklist <ip>");
    return;
  }
  const r = await api("/api/blacklist?ip=" + encodeURIComponent(ip), "POST");
  if (!r.ok) {
    warn(r.error);
    return;
  }
  print(r.ip + " blacklisted (applies to events processed from now on).", "ok");
}

function doStatus() {
  if (!state) return;
  print("queue " + state.queue + "  processed " + state.processed + "  alerts " + state.raised +
        "  pending " + state.pendingCount + "  reviewed " + state.reviewed, "dim");
}

async function run(text) {
  const line = text.trim();
  if (line === "" || busy) return;

  print("$ " + line, "cmd");
  const parts = line.split(/\s+/);
  const name = parts[0].toLowerCase();
  const arg = parts[1] || "";

  busy = true;
  try {
    if (name === "help") showHelp();
    else if (name === "load") await doLoad();
    else if (name === "process") await doProcess();
    else if (name === "review") await doReview();
    else if (name === "undo") await doUndo();
    else if (name === "history") await doHistory();
    else if (name === "trace") await doTrace(arg);
    else if (name === "report") await doReport();
    else if (name === "blacklist") await doBlacklist(arg);
    else if (name === "status") doStatus();
    else if (name === "clear") term.textContent = "";
    else warn("unknown command: " + name + "  (type help)");
  } catch (err) {
    warn("lost the link to the C++ program. is it still running?");
    setLink(false);
  }
  busy = false;
}

// ---------- attack map (canvas) ----------

const canvas = $("map");
const ctx = canvas.getContext("2d");
let W = 300;
let H = 200;
let cols = { U: 0, I: 0, S: 0 };
let pos = [];
let hits = [];

function resizeCanvas() {
  const box = canvas.parentElement.getBoundingClientRect();
  const dpr = window.devicePixelRatio || 1;
  W = Math.max(200, Math.floor(box.width));
  H = Math.max(140, Math.floor(box.height));
  canvas.width = W * dpr;
  canvas.height = H * dpr;
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  layout();
  draw();
}

// users on the left, IPs in the middle, servers on the right
function layout() {
  cols = { U: W * 0.12, I: W * 0.5, S: W * 0.88 };
  const groups = { U: [], I: [], S: [] };
  graph.nodes.forEach((n, i) => groups[n.kind].push(i));

  pos = [];
  ["U", "I", "S"].forEach((k) => {
    const list = groups[k];
    list.forEach((index, j) => {
      const t = list.length === 1 ? 0.5 : j / (list.length - 1);
      pos[index] = { x: cols[k], y: 38 + (H - 74) * t };
    });
  });
}

function nodeText(n) {
  if (n.kind === "I") return "[ " + n.name + " ]";
  if (n.kind === "U") return "(" + n.name + ")";
  return "<" + n.name + ">";
}

function draw() {
  ctx.clearRect(0, 0, W, H);
  ctx.font = FONT;
  ctx.textBaseline = "middle";
  ctx.textAlign = "center";
  hits = [];

  if (graph.nodes.length === 0) {
    ctx.fillStyle = GREEN3;
    ctx.fillText("NO DATA  //  LOAD AND PROCESS THE EVENTS", W / 2, H / 2);
    return;
  }

  ctx.fillStyle = CREAM2;
  ctx.fillText("USERS", cols.U, 12);
  ctx.fillText("SOURCE IPs", cols.I, 12);
  ctx.fillText("SERVERS", cols.S, 12);

  graph.edges.forEach((e) => {
    const a = pos[e[0]];
    const b = pos[e[1]];
    const hot = selected >= 0 && (e[0] === selected || e[1] === selected);
    ctx.strokeStyle = hot ? CREAM : "rgba(57, 255, 122, 0.25)";
    ctx.lineWidth = hot ? 1.6 : 1;
    ctx.beginPath();
    ctx.moveTo(a.x, a.y);
    ctx.lineTo(b.x, b.y);
    ctx.stroke();
  });

  const pulse = reduceMotion ? 1 : 0.5 + 0.5 * Math.sin(Date.now() / 350);

  graph.nodes.forEach((n, i) => {
    const text = nodeText(n);
    const w = ctx.measureText(text).width + 14;
    const h = 20;
    const x = Math.min(Math.max(pos[i].x - w / 2, 4), W - w - 4);
    const y = pos[i].y - h / 2;
    const isSelected = i === selected;
    const isNear = selected >= 0 && near[selected].indexOf(i) >= 0;

    ctx.fillStyle = "#050c07";
    ctx.fillRect(x, y, w, h);

    if (n.suspicious) {
      ctx.shadowColor = CREAM;
      ctx.shadowBlur = 4 + 10 * pulse;
      ctx.fillStyle = CREAM;
      ctx.fillRect(x, y, w, h);
      ctx.shadowBlur = 0;
    }

    ctx.lineWidth = isSelected ? 2 : 1;
    ctx.strokeStyle = isSelected || isNear ? CREAM : (n.kind === "I" ? GREEN : GREEN3);
    ctx.strokeRect(x + 0.5, y + 0.5, w - 1, h - 1);

    if (n.suspicious) ctx.fillStyle = "#050c07";
    else if (n.kind === "I") ctx.fillStyle = GREEN;
    else if (n.kind === "S") ctx.fillStyle = GREEN2;
    else ctx.fillStyle = CREAM2;
    ctx.fillText(text, x + w / 2, y + h / 2 + 1);

    hits.push({ i: i, x: x, y: y, w: w, h: h });
  });

  ctx.textAlign = "left";
  ctx.fillStyle = GREEN3;
  ctx.fillText("cream block = suspicious IP   click a node to trace it", 8, H - 8);
}

function nodeAt(ev) {
  const r = canvas.getBoundingClientRect();
  const x = ev.clientX - r.left;
  const y = ev.clientY - r.top;
  for (const h of hits) {
    if (x >= h.x && x <= h.x + h.w && y >= h.y && y <= h.y + h.h) return h.i;
  }
  return -1;
}

canvas.addEventListener("click", (ev) => {
  const i = nodeAt(ev);
  if (i >= 0) run("trace " + graph.nodes[i].name);
});

canvas.addEventListener("mousemove", (ev) => {
  canvas.style.cursor = nodeAt(ev) >= 0 ? "pointer" : "default";
});

new ResizeObserver(resizeCanvas).observe(canvas.parentElement);
if (!reduceMotion) setInterval(draw, 70);

// ---------- buttons and keys ----------

document.querySelectorAll("button[data-cmd]").forEach((b) => {
  b.addEventListener("click", () => run(b.dataset.cmd));
});

function addToBlacklist() {
  const box = $("ip");
  const value = box.value.trim();
  box.value = "";
  run("blacklist " + value);
}

$("blBtn").addEventListener("click", addToBlacklist);
$("ip").addEventListener("keydown", (ev) => {
  if (ev.key === "Enter") addToBlacklist();
});

const shortcuts = { "1": "load", "2": "process", "3": "review", "4": "undo", "5": "report" };

cmdBox.addEventListener("keydown", (ev) => {
  if (cmdBox.value === "" && shortcuts[ev.key] && !ev.ctrlKey && !ev.metaKey && !ev.altKey) {
    ev.preventDefault();
    run(shortcuts[ev.key]);
  } else if (ev.key === "Enter") {
    const text = cmdBox.value;
    cmdBox.value = "";
    if (text.trim() !== "") {
      typed.push(text);
      typedPos = typed.length;
    }
    run(text);
  } else if (ev.key === "ArrowUp" && typedPos > 0) {
    typedPos--;
    cmdBox.value = typed[typedPos];
    ev.preventDefault();
  } else if (ev.key === "ArrowDown") {
    typedPos = Math.min(typedPos + 1, typed.length);
    cmdBox.value = typedPos < typed.length ? typed[typedPos] : "";
    ev.preventDefault();
  }
});

document.addEventListener("keydown", (ev) => {
  if (ev.target.tagName === "INPUT" || ev.ctrlKey || ev.metaKey || ev.altKey) return;
  if (shortcuts[ev.key]) run(shortcuts[ev.key]);
  else if (ev.key === "/") {
    ev.preventDefault();
    cmdBox.focus();
  }
});

term.addEventListener("click", () => {
  if (!window.getSelection().toString()) cmdBox.focus();
});

// ---------- clock and start-up ----------

function tick() {
  const d = new Date();
  $("clock").textContent = pad2(d.getHours()) + ":" + pad2(d.getMinutes()) + ":" + pad2(d.getSeconds());
}
tick();
setInterval(tick, 1000);

async function boot() {
  const lines = [
    "CYBERGUARD OS v1.0  //  BOOT SEQUENCE",
    "memory test ............. 640K OK",
    "[ OK ] event queue ...... linked list",
    "[ OK ] rule engine ...... hash table",
    "[ OK ] alert core ....... max heap",
    "[ OK ] review log ....... stack",
    "[ OK ] attack map ....... graph"
  ];
  for (let i = 0; i < lines.length; i++) {
    print(lines[i], i === 0 ? "cream" : "dim");
    await sleep(reduceMotion ? 0 : 110);
  }

  try {
    await refresh();
  } catch (err) {
    setLink(false);
    print("link to backend ......... OFFLINE", "warn");
    warn("start the C++ program, then reload this page.");
    return;
  }
  setLink(true);
  print("link to backend ......... ONLINE", "ok");
  print("");
  print("type help, or press 1 to load the events.", "cream");
  cmdBox.focus();
}

boot();

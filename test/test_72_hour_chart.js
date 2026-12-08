const assert = require("node:assert/strict");
const nodes = require("../plant-72-hour-chart-flow.json");
const ids = new Set(nodes.map(n => n.id));
for (const n of nodes) {
  for (const id of (n.wires || []).flat()) assert(ids.has(id), id);
}
const chart = nodes.find(n => n.id === "plant72chart");
assert.notEqual(chart.removeOlder, "");
assert.equal(Number(chart.removeOlder), 0);
const values = new Map();
const flow = {get: k => values.get(k), set: (k, v) => values.set(k, v)};
const errors = [], warnings = [], sent = [];
const node = {error: e => errors.push(e), warn: e => warnings.push(e), send: msg => sent.push(msg)};
let now = Date.parse("2026-12-07T10:00:00Z");
class Clock extends Date {
  constructor(...args) { super(...(args.length ? args : [now])); }
  static now() { return now; }
}
const run = (id, msg = {}) => new Function("msg", "flow", "node", "Date",
  nodes.find(n => n.id === id).func)(msg, flow, node, Clock);

assert.equal(run("plant72start"), null);
assert.match(errors.at(-1), /not ready/);
let result = run("plant72load", {payload: ""});
assert.equal(result[1].payload, "Not started");
assert.deepEqual(sent[0][0].payload, []);
assert.equal(run("plant72point", {payload: {soil_pct: 50}}), null);
const start = run("plant72start");
assert.equal(JSON.parse(start.payload).timestamp, "2026-12-07T10:00:00.000Z");
assert.equal(run("plant72start"), null);
assert.equal(run("plant72point", {payload: {soil_pct: 50}}), null);
result = run("plant72saved", start);
assert.match(result[1].payload, /2026-12-10T10:00:00.000Z/);
assert.equal(run("plant72start"), null);
assert.match(warnings.at(-1), /already running/);
now += 5 * 60 * 1000;
const point = run("plant72point", {payload: '{"soil_pct":42.5}'})[0];
assert.equal(JSON.parse(point.payload).soil_pct, 42.5);
assert.equal(run("plant72saved", point)[0].payload, 42.5);
const file = start.payload + "\n" + point.payload + "\n";
values.clear();
sent.length = 0;
result = run("plant72load", {payload: file});
assert.match(result[1].payload, /^Running/);
assert.equal(sent[1][0].payload, 42.5);
assert.equal(sent[1][0].timestamp, now);
assert.equal(run("plant72start"), null);
now = Date.parse("2026-12-10T10:00:00Z");
assert.equal(run("plant72point", {payload: {soil_pct: 30}}), null);
assert.match(sent.at(-1)[1].payload, /^Complete/);
const next = run("plant72start");
assert(next);
run("plant72saved", next);
result = run("plant72load", {payload: file + next.payload + "\n"});
assert.match(result[1].payload, /^Running/);
assert.equal(flow.get("plant72start"), JSON.parse(next.payload).timestamp);
assert.equal(run("plant72load", {payload: "{broken\n"}), null);
assert.match(errors.at(-1), /Unable to restore/);
assert.equal(flow.get("plant72ready"), false);
assert.equal(run("plant72start"), null);
console.log("72-hour chart behavior tests passed");

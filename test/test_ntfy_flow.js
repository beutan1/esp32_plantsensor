const assert = require("node:assert/strict");
const nodes = require("../plant-ntfy-alert-flow.json");
const ids = new Set(nodes.map(n => n.id));
for (const n of nodes) {
  for (const id of (n.wires || []).flat()) assert(ids.has(id), id);
}
const values = new Map();
const flow = {get: k => values.get(k), set: (k, v) => values.set(k, v)};
const errors = [];
const node = {error: e => errors.push(e), status: () => {}};
const env = {get: k => k === "NTFY_TOPIC" ? "test-topic" : undefined};
let now = 1000000000;
const clock = {now: () => now};
const run = (id, msg) => new Function("msg", "flow", "node", "env", "Date",
  nodes.find(n => n.id === id).func)(msg, flow, node, env, clock);
const reading = value => ({payload: {soil_state: value}});

run("ntfy19load", {payload: ""});
const first = run("ntfy19evaluate", reading("dry"));
assert(first[0]);
assert(first[1]);
assert.equal(run("ntfy19evaluate", reading("dry"))[0], null);
let saved = run("ntfy19result", {statusCode: 200, alertEpisode: first[0].alertEpisode});
assert.equal(JSON.parse(saved.payload).lastSent, now);
assert.equal(run("ntfy19evaluate", reading("dry"))[0], null);
now += 4 * 60 * 60 * 1000 - 1;
assert.equal(run("ntfy19evaluate", reading("dry"))[0], null);
now++;
const reminder = run("ntfy19evaluate", reading("dry"));
assert(reminder[0]);
assert.equal(run("ntfy19result", {statusCode: 503, alertEpisode: reminder[0].alertEpisode}), null);
assert.match(errors.at(-1), /request failed/);
now += 5 * 60 * 1000 - 1;
assert.equal(run("ntfy19evaluate", reading("dry"))[0], null);
now++;
const retry = run("ntfy19evaluate", reading("dry"));
assert(retry[0]);
saved = run("ntfy19result", {statusCode: 200, alertEpisode: retry[0].alertEpisode});
values.clear();
run("ntfy19load", {payload: saved.payload + "\n"});
assert.equal(run("ntfy19evaluate", reading("dry"))[0], null);
assert(run("ntfy19evaluate", reading("normal"))[1]);
assert(run("ntfy19evaluate", reading("dry"))[0]);
values.clear();
run("ntfy19load", {payload: "{bad json\n"});
assert.match(errors.at(-1), /invalid JSON/);
assert.equal(run("ntfy19evaluate", reading("dry")), null);
assert.match(errors.at(-1), /not loaded/);
console.log("ntfy alert flow tests passed");

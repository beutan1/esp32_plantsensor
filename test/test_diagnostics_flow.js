const assert = require("node:assert/strict");
const nodes = require("../plant-diagnostics-flow.json");
const ids = new Set(nodes.map(n => n.id));
for (const n of nodes) {
  for (const id of (n.wires || []).flat()) assert(ids.has(id), id);
}
const errors = [];
const node = {error: e => errors.push(e)};
const run = (id, msg) => new Function("msg", "node",
  nodes.find(n => n.id === id).func)(msg, node);
const record = (id, msg) => JSON.parse(run(id, msg).payload);

let event = record("plantdiag19error", {error: {
  message: "ENOSPC: failed to write https://ntfy.sh/private-topic",
  source: {id: "plant19file01", type: "file", name: "private-topic"}
}});
assert.equal(event.event, "node_red_error");
assert.equal(event.error_code, "ENOSPC");
assert.equal(event.source_id, "plant19file01");
assert(!JSON.stringify(event).includes("private-topic"));
assert(!Number.isNaN(Date.parse(event.timestamp)));
event = record("plantdiag19error", {error: {message: "Invalid telemetry JSON"}});
assert.equal(event.reason, "Invalid telemetry JSON");
event = record("plantdiag19error", {error: {message: "unknown private-topic"}});
assert(!JSON.stringify(event).includes("private-topic"));
assert.equal(run("plantdiag19error", {}), null);
assert.match(errors.at(-1), /missing msg.error/);

for (const [fill, expected] of [["green", "connected"], ["yellow", "connecting"], ["red", "disconnected"], ["blue", "unknown"]]) {
  event = record("plantdiag19status", {status: {fill, text: "private-topic", source: {id: "mqtt1"}}});
  assert.equal(event.event, "mqtt_status");
  assert.equal(event.state, expected);
  assert.equal(event.source_id, "mqtt1");
  assert(!JSON.stringify(event).includes("private-topic"));
}
assert.equal(run("plantdiag19status", {}), null);
assert.match(errors.at(-1), /missing msg.status/);
const file = nodes.find(n => n.id === "plantdiag19write");
assert.equal(file.filename, "/data/plant-diagnostics.jsonl");
assert.equal(file.appendNewline, true);
assert.equal(file.overwriteFile, "false");
console.log("diagnostics flow tests passed");

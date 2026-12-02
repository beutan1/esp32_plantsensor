const assert = require("node:assert/strict");
const nodes = require("../plant-alert-event-log-flow.json");
const ids = new Set(nodes.map(n => n.id));
for (const n of nodes) {
  for (const id of (n.wires || []).flat()) assert(ids.has(id), id);
}
const values = new Map();
const context = {get: k => values.get(k), set: (k, v) => values.set(k, v)};
const errors = [];
const node = {error: e => errors.push(e)};
const run = (id, msg) => new Function("msg", "context", "node",
  nodes.find(n => n.id === id).func)(msg, context, node);
const record = (id, msg) => JSON.parse(run(id, msg).payload);

let event = record("plantlog19state", {payload: '{"soil_state":"dry","soil_pct":20,"raw_adc":2300}'});
assert.equal(event.event, "soil_state_observed");
assert.equal(event.soil_state, "dry");
assert.equal(event.soil_pct, 20);
assert(!Number.isNaN(Date.parse(event.timestamp)));
assert.equal(run("plantlog19state", {payload: {soil_state: "dry"}}), null);
event = record("plantlog19state", {payload: {soil_state: "normal"}});
assert.equal(event.event, "soil_state_changed");
assert.equal(event.previous_state, "dry");
assert.equal(event.soil_state, "normal");
assert.equal(run("plantlog19state", {payload: "bad JSON"}), null);
assert.match(errors.at(-1), /Invalid telemetry/);
assert.equal(run("plantlog19state", {payload: {soil_state: "unknown"}}), null);
assert.match(errors.at(-1), /Invalid soil state/);

const request = {alertEpisode: 7, url: "https://ntfy.sh/private-topic", payload: "notification"};
event = record("plantlog19attempt", request);
assert.equal(event.event, "ntfy_request_started");
assert.equal(event.alert_episode, 7);
assert(!JSON.stringify(event).includes("private-topic"));
event = record("plantlog19result", {...request, statusCode: 200});
assert.equal(event.event, "ntfy_accepted");
assert.equal(event.http_status, 200);
event = record("plantlog19result", {...request, statusCode: 503});
assert.equal(event.event, "ntfy_failed");
event = record("plantlog19result", {...request, statusCode: "ECONNRESET"});
assert.equal(event.event, "ntfy_failed");
assert.equal(event.error_code, "ECONNRESET");
event = record("plantlog19error", {error: {message: "private-topic", source: {id: "ntfy19http", type: "http request"}}});
assert.equal(event.event, "alert_flow_error");
assert.equal(event.source_id, "ntfy19http");
assert(!JSON.stringify(event).includes("private-topic"));
const file = nodes.find(n => n.id === "plantlog19write");
assert.equal(file.filename, "/data/plant-alert-events.jsonl");
assert.equal(file.appendNewline, true);
assert.equal(file.overwriteFile, "false");
console.log("alert event log flow tests passed");

const assert = require("node:assert/strict");

for (const file of ["../plant-dashboard-flow.json", "../plant-dashboard-railway-flow.json"]) {
  const flow = require(file);
  const format = flow.find(item => item.id === "plant19parse1");
  for (const [instant, expected] of [
    ["2026-12-02T10:59:21Z", "12/2/2026, 2:59:21 AM PST"],
    ["2026-07-01T12:00:00Z", "7/1/2026, 5:00:00 AM PDT"]
  ]) {
    class Clock extends Date {
      static now() { return Date.parse(instant); }
    }
    const reading = {soil_pct: 3.8, raw_adc: 2491, soil_state: "dry"};
    const [display, point] = new Function("msg", "node", "Date", format.func)(
      {payload: reading}, {error: error => { throw new Error(error); }}, Clock
    );
    assert.equal(display.received_at, expected);
    assert.equal(display.payload.soil_pct, reading.soil_pct);
    assert.equal(point.timestamp, Date.parse(instant));
  }
}
console.log("Dashboard Pacific time tests passed");

const assert = require("node:assert/strict");

for (const [file, railway] of [
  ["../plant-dashboard-flow.json", false],
  ["../plant-dashboard-railway-flow.json", true]
]) {
  const flow = require(file);
  const node = flow.find(item => item.id === "plant19clear1");
  const original = {payload: "history trigger"};
  const outputs = new Function("msg", node.func)(original);
  const options = outputs[0].ui_update.chartOptions;
  assert.deepEqual(outputs[0].payload, []);
  assert.deepEqual(outputs[1], railway ? {payload: ""} : original);
  assert.equal(options.xAxis.minInterval, 60000);
  assert.equal(options.dataZoom.length, 2);
  for (const zoom of options.dataZoom) assert.equal(zoom.minValueSpan, 60000);
}
console.log("Chart zoom configuration tests passed");

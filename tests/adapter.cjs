// Run the actual offline guest decoder, including unplug and stick recentering.
const assert = require("node:assert/strict");
const html = require("node:fs").readFileSync("tools/remote/guest.html", "utf8");
const decoder = Function(html.split('<script id="pad">')[1].split("</script>")[0] + ";return adapter()")();
const data = new Uint8Array(37);
data[0] = 0x21;
assert.equal(decoder(data), null);
const port = data.subarray(28);
port.set([0x14,0,0,128,127,130,129,25,27]);
assert.deepEqual(decoder(data), [0,0,0,0,0,0,0]);
port.set([0x14,0x21,0x0f,37,252,250,1,255,0]);
assert.deepEqual(decoder(data), [0x172,-91,125,120,-128,230,0]);
port[0] = 0;
assert.equal(decoder(data), null);
port[0] = 0x14;
assert.deepEqual(decoder(data), [0x172,0,0,0,0,0,0]);
assert.equal(decoder(data.slice(1)), null);
console.log("PASS GameCube port 4, buttons, sticks, triggers and reconnect");

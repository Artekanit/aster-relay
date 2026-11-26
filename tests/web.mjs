import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import vm from "node:vm";

const [wasmPath, enginePath] = process.argv.slice(2);
const binary = await readFile(wasmPath);
const sandbox = { window: {} };
vm.runInNewContext(await readFile(enginePath, "utf8"), sandbox);
assert.deepEqual(Buffer.from(sandbox.window.ASTER_WASM, "base64"), binary);

const { instance } = await WebAssembly.instantiate(binary);
const game = instance.exports;
assert.equal(game.init(), 1);
assert.equal(game.phase(), 0);
assert.equal(game.sector(), 1);
assert.equal(game.battery(), 28);

const frame = () => new Uint32Array(game.memory.buffer, game.frame(), game.width() * game.height());
const menuPixel = frame()[246 * game.width() + 87];
assert.equal(game.press(160, 260), 1);
assert.equal(game.phase(), 1);
assert.notEqual(frame()[246 * game.width() + 87], menuPixel);
assert.equal(game.action(3), 1);
assert.equal(game.press(96, 415), 1);
assert.equal(game.battery(), 26);
assert.equal(game.signalsLeft(), 2);

for (const move of "DDDRRRRRRUUUUUR") {
  assert.equal(game.action({ D: 3, U: 1, R: 4 }[move]), 1);
}
assert.equal(game.phase(), 2);
assert.equal(game.action(5), 1);
assert.equal(game.sector(), 2);

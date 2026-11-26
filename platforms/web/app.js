"use strict";

const canvas = document.querySelector("#relay");
const loading = document.querySelector("#loading");
const gameState = document.querySelector("#game-state");

// Commands are the shared input IDs declared in logic/relay.asm.
const keys = {
  ArrowUp: 1, KeyW: 1, ArrowLeft: 2, KeyA: 2, ArrowDown: 3, KeyS: 3,
  ArrowRight: 4, KeyD: 4, Enter: 5, NumpadEnter: 5, Space: 5, KeyR: 6,
};
const phaseLabels = ["Ready", "Playing", "Sector clear", "Out of power", "Short circuit", "Relay online"];

async function start() {
  const wasm = Uint8Array.from(atob(window.ASTER_WASM), (char) => char.charCodeAt(0));
  const { instance } = await WebAssembly.instantiate(wasm);
  const relay = instance.exports;
  if (!relay.init()) {
    throw new Error("Could not load the relay rules.");
  }

  canvas.width = relay.width();
  canvas.height = relay.height();
  const context = canvas.getContext("2d", { alpha: false });
  const image = context.createImageData(canvas.width, canvas.height);

  function redraw() {
    const source = new Uint32Array(relay.memory.buffer, relay.frame(), canvas.width * canvas.height);
    for (let i = 0; i < source.length; i++) {
      const argb = source[i];
      const offset = i * 4;
      image.data[offset] = (argb >>> 16) & 255;
      image.data[offset + 1] = (argb >>> 8) & 255;
      image.data[offset + 2] = argb & 255;
      image.data[offset + 3] = 255;
    }
    context.putImageData(image, 0, 0);
    const description = `${phaseLabels[relay.phase()]}. Sector ${relay.sector()}. Charge ${relay.battery()}. Signals left ${relay.signalsLeft()}.`;
    if (gameState.textContent !== description) {
      gameState.textContent = description;
    }
  }

  canvas.addEventListener("keydown", (event) => {
    const action = keys[event.code];
    if (action && !event.altKey && !event.ctrlKey && !event.metaKey) {
      event.preventDefault();
      if (!event.repeat && relay.action(action)) {
        redraw();
      }
    }
  });

  canvas.addEventListener("pointerup", (event) => {
    if (!event.isPrimary || event.button !== 0) {
      return;
    }
    canvas.focus({ preventScroll: true });
    const bounds = canvas.getBoundingClientRect();
    const x = Math.floor((event.clientX - bounds.left) * canvas.width / bounds.width);
    const y = Math.floor((event.clientY - bounds.top) * canvas.height / bounds.height);
    if (relay.press(x, y)) {
      redraw();
    }
  });

  redraw();
  loading.hidden = true;
}

start().catch((error) => {
  loading.textContent = "Could not start Aster Relay. Open this folder in a browser with WebAssembly support.";
  console.error(error);
});

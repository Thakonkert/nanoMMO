// Plays the browser client offline with a pretend gamepad, and reads what a screen reader would.
//
//   cmake --build --preset web
//   npm ci --prefix tools/accessibility
//   node tools/accessibility/play.mjs build-web/bin
//
// It takes the Chrome of this computer, or the program in CHROME, and half a minute.
import { createReadStream } from 'node:fs';
import { createServer } from 'node:http';
import { extname, join, normalize } from 'node:path';
import { chromium } from 'playwright-core';

// The buttons and axes of https://www.w3.org/TR/gamepad/#remapping.
const A = 0;
const B = 1;
const RB = 5;
const START = 9;
const R3 = 11;
const DOWN = 13;
const LEFT_Y = 1;
const RIGHT_X = 2;
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm' };

const folder = process.argv[2];
if (!folder) {
  console.error('usage: node tools/accessibility/play.mjs FOLDER_OF_THE_CLIENT');
  process.exit(2);
}

const server = createServer((request, response) => {
  const path = normalize(new URL(request.url, 'http://localhost').pathname);
  createReadStream(join(folder, path))
    .on('open', () => response.setHeader('content-type', TYPES[extname(path)] ?? 'application/octet-stream'))
    .on('error', () => response.writeHead(404).end())
    .pipe(response);
});
await new Promise((ready) => server.listen(0, '127.0.0.1', ready));

const browser = await chromium.launch({
  args: ['--mute-audio'],
  ...(process.env.CHROME ? { executablePath: process.env.CHROME } : { channel: 'chrome' }),
});
const tab = await browser.newPage({ viewport: { width: 960, height: 540 }, reducedMotion: 'reduce' });
await tab.addInitScript(() => {
  const pad = {
    id: 'Pretend gamepad',
    index: 0,
    connected: true,
    mapping: 'standard',
    timestamp: 0,
    axes: [0, 0, 0, 0],
    buttons: Array.from({ length: 17 }, () => ({ pressed: false, touched: false, value: 0 })),
  };
  const tell = (type) => window.dispatchEvent(Object.assign(new Event(type), { gamepad: pad }));
  let plugged = false;
  navigator.getGamepads = () => (plugged ? [pad] : []);
  window.pretend = {
    plug() {
      plugged = true;
      tell('gamepadconnected');
    },
    unplug() {
      plugged = false;
      pad.connected = false;
      tell('gamepaddisconnected');
    },
    button(index, pressed) {
      pad.buttons[index] = { pressed, touched: pressed, value: pressed ? 1 : 0 };
    },
    axis(index, value) {
      pad.axes[index] = value;
    },
  };
  // What the live regions have said.
  window.said = [];
  document.addEventListener('DOMContentLoaded', () => {
    for (const id of ['focus', 'news']) {
      new MutationObserver((changes) => {
        for (const { addedNodes } of changes) {
          for (const line of addedNodes) {
            window.said.push(line.textContent);
          }
        }
      }).observe(document.getElementById(id), { childList: true });
    }
  });
});

const failures = [];
function expect(what, holds) {
  console.log(`${holds ? 'ok  ' : 'FAIL'} ${what}`);
  if (!holds) {
    failures.push(what);
  }
}
const wait = (ms) => tab.waitForTimeout(ms);
const heard = (words, ms = 5000) =>
  tab
    .waitForFunction((text) => window.said.some((line) => line.includes(text)), words, { timeout: ms })
    .then(() => true, () => false);
const forget = () => tab.evaluate(() => window.said.splice(0));
async function press(button) {
  await tab.evaluate((index) => window.pretend.button(index, true), button);
  await wait(150);
  await tab.evaluate((index) => window.pretend.button(index, false), button);
  await wait(350);
}
const push = (axis, value) =>
  tab.evaluate(([index, to]) => window.pretend.axis(index, to), [axis, value]);

// Share of the picture that changed over `ms`, from 0 to 1.
async function moved(ms) {
  const grab = async () => (await tab.screenshot({ type: 'jpeg', quality: 60 })).toString('base64');
  const before = await grab();
  await wait(ms);
  const after = await grab();
  return tab.evaluate(async (pictures) => {
    const [a, b] = await Promise.all(
      pictures.map(async (picture) => {
        const image = new Image();
        image.src = `data:image/jpeg;base64,${picture}`;
        await image.decode();
        const canvas = new OffscreenCanvas(96, 54);
        const context = canvas.getContext('2d');
        context.drawImage(image, 0, 0, 96, 54);
        return context.getImageData(0, 0, 96, 54).data;
      }),
    );
    let changed = 0;
    for (let i = 0; i < a.length; i += 4) {
      changed += Math.abs(a[i] - b[i]) + Math.abs(a[i + 1] - b[i + 1]) + Math.abs(a[i + 2] - b[i + 2]) > 60;
    }
    return changed / (96 * 54);
  }, [before, after]);
}

await tab.goto(`http://127.0.0.1:${server.address().port}/nanommo_client.html?offline=1`);
expect('the story is told to a screen reader', await heard('Kindlewick', 60000));
await tab.evaluate(() => window.pretend.plug());
await press(START);
await wait(3000);
await forget();

await press(R3);
expect('R3 opens the bag', await heard('Your bag'));
await press(DOWN);
expect('the d-pad goes into it', await heard('Empty'));
await press(DOWN);
await forget();
await press(B);
await wait(500);

await press(START);
await press(A);
expect('Start opens the menu', await heard('Character'));
await forget();
await press(RB);
expect('RB turns to the next page', await heard('Skills'));
await press(START);
await wait(1000);

const still = await moved(700);
await push(RIGHT_X, 0.8);
const turning = await moved(700);
await push(RIGHT_X, 0);
expect(`the right stick turns the camera (${still.toFixed(2)} to ${turning.toFixed(2)})`, turning > still + 0.2);

await wait(700);
await push(LEFT_Y, 1);
await wait(300);
const walking = await moved(700);
await tab.evaluate(() => window.pretend.unplug());
await wait(1200);
const stopped = await moved(700);
expect(`the left stick walks (${still.toFixed(2)} to ${walking.toFixed(2)})`, walking > still + 0.1);
expect(`taking the gamepad out stops the walk (${stopped.toFixed(2)})`, stopped < walking / 2);

if (process.env.SHOT) {
  await tab.screenshot({ path: process.env.SHOT });
}
if (failures.length > 0) {
  console.log('heard:', await tab.evaluate(() => window.said));
}
await browser.close();
server.close();
process.exit(failures.length > 0 ? 1 : 0);

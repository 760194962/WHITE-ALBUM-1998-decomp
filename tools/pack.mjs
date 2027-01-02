/* Makes the Switch folder on this machine, with the packager page itself: docs/index.html is
 * opened in a headless Edge or Chrome, given the files, and its zip unpacked. Nothing of the
 * packing is written a second time here. Node 22 or later, no packages.
 *
 *   node tools/pack.mjs --game <folder, or its files> [--exe <WhiteAlb.exe Ver.2.01>]
 *        [--font <msgothic.ttc>] [--nro <whitealbum-nx.nro>] [--out dist] [--browser <exe>]
 *
 * --exe  the program to pack instead of the one in the folder (any file name)
 * --nro  the build to pack; without it, the one already in <out>/switch/whitealbum-nx
 * The page is served on 127.0.0.1 only. Files of <out> that the zip does not have are left alone. */
import { createServer } from 'node:http';
import { spawn } from 'node:child_process';
import { createHash } from 'node:crypto';
import { crc32 } from 'node:zlib';
import { parseArgs } from 'node:util';
import { tmpdir } from 'node:os';
import { dirname, join, resolve, sep } from 'node:path';
import { fileURLToPath } from 'node:url';
import * as fs from 'node:fs';

const SHA1_V201 = '4041676dc83a9ce40d57c11a57126617e6540b38';
const SD = 'switch/whitealbum-nx';
const PAGE = join(dirname(fileURLToPath(import.meta.url)), '..', 'docs', 'index.html');

const { values: opt } = parseArgs({ options: {
  game: { type: 'string' }, exe: { type: 'string' }, font: { type: 'string' },
  nro: { type: 'string' }, out: { type: 'string', default: 'dist' }, browser: { type: 'string' },
} });
if (!opt.game) { console.error('usage: see the top of tools/pack.mjs (--game is needed)'); process.exit(2); }

const out = resolve(opt.out);
const nroPath = resolve(opt.nro ?? join(out, SD, 'whitealbum-nx.nro'));
const nro = fs.readFileSync(nroPath);

function findBrowser() {
  const roots = [process.env['ProgramFiles(x86)'], process.env.ProgramFiles, process.env.LOCALAPPDATA].filter(Boolean);
  const list = opt.browser ? [opt.browser] : [
    ...roots.map(r => join(r, 'Microsoft/Edge/Application/msedge.exe')),
    ...roots.map(r => join(r, 'Google/Chrome/Application/chrome.exe')),
    '/usr/bin/google-chrome', '/usr/bin/chromium', '/usr/bin/chromium-browser',
    '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',
  ];
  const hit = list.find(p => fs.existsSync(p));
  if (!hit) throw new Error('no Edge or Chrome found; name one with --browser');
  return hit;
}

/* the files the page would be given: a folder is taken with all that is in it, as its button does */
function gameFiles(path) {
  const all = fs.readdirSync(path, { recursive: true, withFileTypes: true });
  return all.filter(e => e.isFile()).map(e => join(e.parentPath, e.name));
}

/* the page's zip: stored files only; sizes and CRCs are checked before anything is written */
function readZip(z) {
  const end = z.length - 22;
  if (z.readUInt32LE(end) !== 0x06054b50) throw new Error('the zip has no end record');
  const files = [];
  for (let n = z.readUInt16LE(end + 10), p = z.readUInt32LE(end + 16); n > 0; n--) {
    if (z.readUInt32LE(p) !== 0x02014b50 || z.readUInt16LE(p + 10) !== 0) throw new Error('unexpected zip entry');
    const size = z.readUInt32LE(p + 24), nlen = z.readUInt16LE(p + 28), at = z.readUInt32LE(p + 42);
    const name = z.toString('utf8', p + 46, p + 46 + nlen);
    const from = at + 30 + z.readUInt16LE(at + 26) + z.readUInt16LE(at + 28);
    const data = z.subarray(from, from + size);
    if (crc32(data) !== z.readUInt32LE(p + 16)) throw new Error('wrong CRC: ' + name);
    if (!resolve(out, name).startsWith(resolve(out, SD) + sep)) throw new Error('path outside ' + SD + ': ' + name);
    files.push({ name, data });
    p += 46 + nlen + z.readUInt16LE(p + 30) + z.readUInt16LE(p + 32);
  }
  return files;
}

const tmp = fs.mkdtempSync(join(tmpdir(), 'wa-pack-'));
const server = createServer((q, r) => {
  const body = q.url === '/' ? fs.readFileSync(PAGE) : q.url === '/whitealbum-nx.nro' ? nro : null;
  r.writeHead(body ? 200 : 404, { 'Content-Type': q.url === '/' ? 'text/html; charset=utf-8' : 'application/octet-stream' });
  r.end(body ?? '');
});
let browser, ws;
try {
  await new Promise(ok => server.listen(0, '127.0.0.1', ok));
  const url = `http://127.0.0.1:${server.address().port}/`;

  browser = spawn(findBrowser(), ['--headless=new', '--remote-debugging-port=0', '--no-first-run',
    '--no-default-browser-check', '--disable-extensions', '--lang=en', '--user-data-dir=' + join(tmp, 'profile'), 'about:blank'],
    { stdio: ['ignore', 'ignore', 'pipe'] });
  const wsUrl = await new Promise((ok, no) => {
    let text = '';
    const late = setTimeout(() => no(new Error('the browser did not start')), 30000);
    browser.on('error', no);
    browser.stderr.on('data', d => {
      const m = (text += d).match(/DevTools listening on (ws:\S+)/);
      if (m) { clearTimeout(late); ok(m[1]); }
    });
  });

  ws = new WebSocket(wsUrl);
  await new Promise((ok, no) => { ws.onopen = ok; ws.onerror = () => no(new Error('no connection to the browser')); });
  let id = 0;
  const waiting = new Map(), heard = [];
  ws.onmessage = e => {
    const m = JSON.parse(e.data);
    if (!m.id) { heard.push(m); return; }
    const w = waiting.get(m.id);
    waiting.delete(m.id);
    if (m.error) w.no(new Error(m.error.message)); else w.ok(m.result);
  };
  ws.onclose = () => { for (const w of waiting.values()) w.no(new Error('the browser closed')); waiting.clear(); };
  const send = (method, params = {}, sessionId) => new Promise((ok, no) => {
    waiting.set(++id, { ok, no });
    ws.send(JSON.stringify({ id, method, params, sessionId }));
  });

  const { targetId } = await send('Target.createTarget', { url });
  const { sessionId } = await send('Target.attachToTarget', { targetId, flatten: true });
  const evaluate = async expression => {
    const r = await send('Runtime.evaluate', { expression, returnByValue: true }, sessionId);
    if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description ?? r.exceptionDetails.text);
    return r.result.value;
  };
  const until = async (what, test) => {
    for (const end = Date.now() + 300000; Date.now() < end;) {
      const v = await test();
      if (v) return v;
      await new Promise(ok => setTimeout(ok, 200));
    }
    throw new Error('waited in vain for ' + what);
  };
  const give = async (input, files) => {
    const { root } = await send('DOM.getDocument', {}, sessionId);
    const { nodeId } = await send('DOM.querySelector', { nodeId: root.nodeId, selector: input }, sessionId);
    await send('DOM.setFileInputFiles', { files, nodeId }, sessionId);
  };
  /* what the page writes in its log is shown here; an error there ends this */
  let shown = 0;
  const pageLog = async () => {
    const lines = await evaluate(`[...document.querySelectorAll('#logBox span')].map(s => [s.className, s._m.en.trimEnd()])`);
    if (lines.length < shown) shown = 0;
    for (const [, t] of lines.slice(shown)) console.log('  ' + t);
    shown = lines.length;
    const bad = lines.find(([c]) => c === 'err');
    if (bad) throw new Error('the page stopped: ' + bad[1]);
    return lines.map(([, t]) => t);
  };

  await until('the page', () => evaluate(`document.readyState === 'complete' && !!document.querySelector('#logBox span')`));
  await give('#fileInput', gameFiles(resolve(opt.game)));
  await until('the game files', async () => { await pageLog(); return evaluate('!btnBuild.disabled'); });
  if (opt.exe) {
    /* the page goes by the name */
    fs.mkdirSync(join(tmp, 'exe'));
    const named = join(tmp, 'exe', 'WhiteAlb.exe');
    fs.copyFileSync(resolve(opt.exe), named);
    await give('#patchInput', [named]);
    await until('the program', async () => (await pageLog()).some(t => t.startsWith('[Patch] Loaded WhiteAlb.exe')));
  }
  if (opt.font) await give('#fontInput', [resolve(opt.font)]);

  const down = join(tmp, 'zip');
  fs.mkdirSync(down);
  await send('Browser.setDownloadBehavior', { behavior: 'allow', downloadPath: down, eventsEnabled: true });
  await evaluate('btnBuild.click()');
  await until('the zip', async () => { await pageLog(); return heard.some(m => m.method === 'Browser.downloadProgress' && m.params.state === 'completed'); });
  await pageLog();

  const files = readZip(fs.readFileSync(join(down, 'whitealbum-nx.zip')));
  for (const f of files) {
    const to = resolve(out, f.name);
    fs.mkdirSync(dirname(to), { recursive: true });
    fs.writeFileSync(to, f.data);
  }
  const total = files.reduce((n, f) => n + f.data.length, 0);
  console.log(`${files.length} files, ${total} bytes -> ${join(out, SD)}`);
  const exe = files.find(f => /\/whitealb\.exe$/i.test(f.name));
  const sha = createHash('sha1').update(exe.data).digest('hex');
  console.log(sha === SHA1_V201 ? 'WhiteAlb.exe: the official Ver.2.01' : `WhiteAlb.exe: NOT the official Ver.2.01 (SHA-1 ${sha})`);
  const made = new Set(files.map(f => resolve(out, f.name).toLowerCase()));
  for (const f of gameFiles(join(out, SD))) if (!made.has(resolve(f).toLowerCase())) console.log('was there before, not from the zip: ' + f);
} finally {
  if (ws?.readyState === 1) ws.send(JSON.stringify({ id: 0, method: 'Browser.close' }));
  if (browser?.pid && browser.exitCode === null) {
    await Promise.race([new Promise(ok => browser.once('exit', ok)), new Promise(ok => setTimeout(ok, 5000))]);
    if (browser.exitCode === null) browser.kill();
  }
  server.close();
  server.closeAllConnections();
  fs.rmSync(tmp, { recursive: true, force: true, maxRetries: 10, retryDelay: 300 });
}

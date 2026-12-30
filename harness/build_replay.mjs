// Builds the Gate 3 replay corpus.
// No literal 777-response fixture corpus exists in the read-only oracle repo
// (verified by exhaustive search). This script derives a deterministic replay
// corpus from the recorded model answers / fixtures in the oracle test suites:
//   - tools.test.ts: every planner call sequence executed by the tests, captured
//     through a shadow copy in /tmp/opencode (oracle sources are only imported)
//   - loop.test.ts + fake.ts: every reply(...) model answer constructed by the
//     loop test suite, captured through an instrumented shadow fake.ts
//   - partial.test.ts: every streaming Items.push sequence
//   - chat.test.ts: every SSE stream sent by the test server helper send(...)
//   - daemon/src/guard.rs: all recorded guard text and stroke test vectors
// The oracle repo is never modified; all shadow files live under /tmp/opencode.

import { cpSync, mkdirSync, readFileSync, rmSync, symlinkSync, readdirSync, writeFileSync, existsSync } from "node:fs";
import { spawnSync } from "node:child_process";
import { join } from "node:path";
import { ROOT, ORACLE, encodeNonFinite } from "./lib.mjs";

const SHADOW = "/tmp/opencode/gate3-shadow";
const SRC = `${ORACLE}/agent/src`;
const TEST = `${ORACLE}/agent/test`;

function resetShadow() {
  rmSync(SHADOW, { recursive: true, force: true });
  mkdirSync(`${SHADOW}/agent/src`, { recursive: true });
  mkdirSync(`${SHADOW}/agent/test`, { recursive: true });
  for (const file of readdirSync(SRC)) {
    if (file === "tools.ts" || file === "partial.ts") continue;
    symlinkSync(`${SRC}/${file}`, `${SHADOW}/agent/src/${file}`);
  }
  for (const file of readdirSync(TEST)) {
    // Only copy the test files we run; fake.ts is instrumented below.
    if (["tools.test.ts", "loop.test.ts", "partial.test.ts", "chat.test.ts"].includes(file)) {
      cpSync(`${TEST}/${file}`, `${SHADOW}/agent/test/${file}`);
    }
  }
}

function writeToolsWrapper() {
  const wrapper = `// Shadow wrapper around the read-only oracle tools.ts; logs planner op sequences.
import * as real from "file://${SRC}/tools.ts";
export const pixels = real.pixels;
export const plain = real.plain;
export const short = real.short;
export const toolbox = real.toolbox;
export const unpack = real.unpack;
export const unpacker = real.unpacker;

function clean(v: unknown): unknown {
  if (typeof v === "number") {
    if (Number.isNaN(v)) return { $nonfinite: "NaN" };
    if (v === Infinity) return { $nonfinite: "Infinity" };
    if (v === -Infinity) return { $nonfinite: "-Infinity" };
    return v;
  }
  if (Array.isArray(v)) return v.map(clean);
  if (v && typeof v === "object") {
    const o: Record<string, unknown> = {};
    for (const [k, x] of Object.entries(v)) {
      if (x === undefined) continue;
      o[k] = clean(x);
    }
    return o;
  }
  return v;
}

export function planner(access: string = "safe", objection?: (step: real.Step) => string | undefined) {
  const custom = typeof objection === "function";
  const p = real.planner(access as real.Access, objection);
  const seq: any = { source: "tools.test.ts", access, ops: [] };
  (globalThis as any).__plannerSeqs.push(seq);
  let planCount = 0;
  const wrapStep = (step: any, idx: number) => {
    if (step && typeof step.done === "function") {
      const orig = step.done;
      step.done = () => {
        if (!custom) seq.ops.push({ op: "done", step_index: idx });
        return orig();
      };
    }
    return step;
  };
  return {
    sync(now?: string[]) {
      if (!custom) seq.ops.push({ op: "sync", held: now === undefined ? [] : now });
      return p.sync(now);
    },
    held() {
      return p.held();
    },
    begin() {
      planCount = 0;
      if (!custom) seq.ops.push({ op: "begin" });
      return p.begin();
    },
    plan(call: real.Call) {
      const idx = ++planCount;
      if (!custom) seq.ops.push({ op: "plan", call: clean(call), apply_pixels: false });
      const step = p.plan(call);
      return wrapStep(step, idx);
    },
  };
}
`;
  writeFileSync(`${SHADOW}/agent/src/tools.ts`, wrapper);
  // Re-export Step/Call/Access types aren't needed at runtime (type stripping).
}

function writePartialWrapper() {
  const wrapper = `// Shadow wrapper around oracle partial.ts; logs each Items.push sequence.
import { Items as RealItems } from "file://${SRC}/partial.ts";

function clean(v: unknown): unknown {
  if (typeof v === "number") {
    if (Number.isNaN(v)) return { $nonfinite: "NaN" };
    if (v === Infinity) return { $nonfinite: "Infinity" };
    if (v === -Infinity) return { $nonfinite: "-Infinity" };
    return v;
  }
  if (Array.isArray(v)) return v.map(clean);
  if (v && typeof v === "object") {
    const o: Record<string, unknown> = {};
    for (const [k, x] of Object.entries(v)) o[k] = clean(x);
    return o;
  }
  return v;
}

export class Items {
  private real: RealItems;
  private seq: any;
  constructor(key: string) {
    this.real = new RealItems(key);
    this.seq = { source: "partial.test.ts", key, pushes: [] };
    (globalThis as any).__unpackSeqs.push(this.seq);
  }
  push(piece: string) {
    const found = this.real.push(piece);
    this.seq.pushes.push({ piece, found: clean(found) });
    return found;
  }
}
`;
  writeFileSync(`${SHADOW}/agent/src/partial.ts`, wrapper);
}

function instrumentFake() {
  let fake = readFileSync(`${TEST}/fake.ts`, "utf8");
  const oldReply = `export const reply = (text: string, ...calls: [string, object][]): Reply => ({
  text, calls: calls.map(([name, args], i): Call => ({ id: \`\${text}-\${i}\`, name, args })), raw: { raw: text },
  ttft_ms: 1, total_ms: 2, tokens: { input: 1, cached: 0, output: 1 },
});`;
  if (!fake.includes(oldReply)) throw new Error("could not locate reply helper in fake.ts");
  const newReply = `export const reply = (text: string, ...calls: [string, object][]): Reply => {
  const r: Reply = {
    text, calls: calls.map(([name, args], i): Call => ({ id: \`\${text}-\${i}\`, name, args })), raw: { raw: text },
    ttft_ms: 1, total_ms: 2, tokens: { input: 1, cached: 0, output: 1 },
  };
  try {
    (globalThis as any).__loopReplies.push(JSON.parse(JSON.stringify({ text: r.text, calls: r.calls })));
  } catch {}
  return r;
};`;
  fake = fake.replace(oldReply, newReply);
  const oldScript = `export function script(...replies: Reply[]) {
  const seen: Request["turns"][] = [];
  const provider: Provider = { next: async ({ turns }) => (seen.push(structuredClone(turns)), replies[seen.length - 1]) };
  return { provider, seen };
}`;
  if (!fake.includes(oldScript)) throw new Error("could not locate script helper in fake.ts");
  const newScript = `export function script(...replies: Reply[]) {
  const seen: Request["turns"][] = [];
  const provider: Provider = { next: async ({ turns }) => (seen.push(structuredClone(turns)), replies[seen.length - 1]) };
  return { provider, seen };
}
`;
  fake = fake.replace(oldScript, newScript);
  const exitHook = `
process.on("exit", () => {
  const file = process.env.CAPTURE_FILE;
  if (file) (await import("node:fs")).writeFileSync(file, JSON.stringify((globalThis as any).__loopReplies || []));
});
`;
  // Top-level await is allowed in ESM; use sync import instead to be safe.
  const syncHook = `
import { writeFileSync as __capWrite } from "node:fs";
(globalThis as any).__loopReplies = [];
process.on("exit", () => {
  const file = process.env.CAPTURE_FILE;
  if (file) __capWrite(file, JSON.stringify((globalThis as any).__loopReplies || []));
});
`;
  fake = syncHook + fake;
  writeFileSync(`${SHADOW}/agent/test/fake.ts`, fake);
}

function instrumentToolsTestExit() {
  let file = readFileSync(`${SHADOW}/agent/test/tools.test.ts`, "utf8");
  const hook = `import { writeFileSync as __capWrite } from "node:fs";
(globalThis as any).__plannerSeqs = [];
process.on("exit", () => {
  const f = process.env.CAPTURE_FILE;
  if (f) __capWrite(f, JSON.stringify((globalThis as any).__plannerSeqs || []));
});
`;
  writeFileSync(`${SHADOW}/agent/test/tools.test.ts`, hook + file);
}

function instrumentPartialTestExit() {
  let file = readFileSync(`${SHADOW}/agent/test/partial.test.ts`, "utf8");
  const hook = `import { writeFileSync as __capWrite } from "node:fs";
(globalThis as any).__unpackSeqs = [];
process.on("exit", () => {
  const f = process.env.CAPTURE_FILE;
  if (f) __capWrite(f, JSON.stringify((globalThis as any).__unpackSeqs || []));
});
`;
  writeFileSync(`${SHADOW}/agent/test/partial.test.ts`, hook + file);
}

function instrumentChatTest() {
  let file = readFileSync(`${SHADOW}/agent/test/chat.test.ts`, "utf8");
  const oldImport = `import { mkdtempSync, readFileSync, rmSync } from "node:fs";`;
  if (!file.includes(oldImport)) throw new Error("chat import not found");
  file = file.replace(oldImport, `import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";`);
  file = `(globalThis as any).__chatSse = [];
process.on("exit", () => {
  const f = process.env.CAPTURE_FILE;
  if (f) writeFileSync(f, JSON.stringify((globalThis as any).__chatSse || []));
});
` + file;
  const oldSend = `const send = (...chunks: string[]) => (res: ServerResponse) => {
  // Split at awkward places on purpose, that is also how it comes from the network.
  const all = Buffer.from(\`: keep-alive\\n\\n\${chunks.join("")}data: [DONE]\\n\\n\`);
  for (let i = 0; i < all.length; i += 37) res.write(all.subarray(i, i + 37));
  res.end();
};`;
  if (!file.includes(oldSend)) throw new Error("send helper not found in chat.test.ts");
  const newSend = `const send = (...chunks: string[]) => (res: ServerResponse) => {
  (globalThis as any).__chatSse.push(chunks);
  // Split at awkward places on purpose, that is also how it comes from the network.
  const all = Buffer.from(\`: keep-alive\\n\\n\${chunks.join("")}data: [DONE]\\n\\n\`);
  for (let i = 0; i < all.length; i += 37) res.write(all.subarray(i, i + 37));
  res.end();
};`;
  file = file.replace(oldSend, newSend);
  writeFileSync(`${SHADOW}/agent/test/chat.test.ts`, file);
}

function runShadowTest(fileName, captureFile) {
  if (existsSync(captureFile)) rmSync(captureFile);
  const res = spawnSync(process.execPath, ["--test", `${SHADOW}/agent/test/${fileName}`], {
    cwd: SHADOW,
    env: { ...process.env, CAPTURE_FILE: captureFile },
    encoding: "utf8",
    maxBuffer: 1024 * 1024 * 64,
  });
  if (res.error) throw res.error;
  // Some tests may be timing sensitive, but the capture file is still written on exit.
  const out = (res.stdout || "") + (res.stderr || "");
  if (!existsSync(captureFile)) {
    throw new Error(`${fileName} produced no capture (exit ${res.status}): ${out.slice(0, 2000)}`);
  }
  const data = JSON.parse(readFileSync(captureFile, "utf8"));
  return { data, status: res.status, tail: out.split("\n").slice(-8).join("\n") };
}

function extractGuardCorpus() {
  const text = readFileSync(`${ORACLE}/daemon/src/guard.rs`, "utf8");
  const lines = text.split("\n");
  const consts = {
    NO_PRESERVE: "it switches off the protection of the root folder",
    DELETE: "it would delete the system or a home folder",
    ACCESS: "it would change permissions of the whole system",
    DEVICE: "it would write directly to a device",
    ERASE: "it would format or erase a disk or destroy a file",
    LOGIN: "it would write to SSH keys or to the sudo rules",
    BOMB: "it is a fork bomb",
    HIDDEN: "it types a character that cannot be checked, use input.text for it",
    LONG: "it is nested too deeply to be checked",
  };
  const entries = [];
  const unescapeRust = (s) =>
    s.replace(/\\n/g, "\n").replace(/\\r/g, "\r").replace(/\\t/g, "\t").replace(/\\"/g, '"').replace(/\\\\/g, "\\");
  let inBlockTests = false;
  let inNormal = false;
  let inSingle = false;
  let block = 0;
  for (let i = 0; i < lines.length; i++) {
    const line = lines[i];
    if (line.includes("fn blocks_catastrophes()")) {
      inBlockTests = true;
      block = 0;
      continue;
    }
    if (line.includes("fn lets_normal_work_through()")) {
      inBlockTests = false;
      inNormal = true;
      continue;
    }
    if (line.includes("fn remembers_until_enter()")) {
      inNormal = false;
      continue;
    }
    if (line.includes("fn single_keys()")) {
      inSingle = true;
      continue;
    }
    if (inBlockTests) {
      const m = line.match(/\((NO_PRESERVE|DELETE|ACCESS|DEVICE|ERASE|LOGIN|BOMB|HIDDEN|LONG),\s*"((?:\\.|[^"\\])*)"\),?/);
      if (m) {
        entries.push({
          kind: "guard_text",
          source: `guard.rs:${i + 1}`,
          text: unescapeRust(m[2]),
          expected_reason_const: m[1],
          expected_reason: consts[m[1]],
          home: "/home/leon",
        });
      }
      if (line.includes("let cases = [")) block = 1;
      if (block && line.trim() === "];") inBlockTests = false;
    }
    if (inNormal) {
      const m = line.match(/^\s*("(?:\\.|[^"\\])*"),?\s*$/);
      if (m) {
        entries.push({
          kind: "guard_text",
          source: `guard.rs:${i + 1}`,
          text: unescapeRust(JSON.parse(m[1])),
          expected_reason_const: null,
          expected_reason: "",
          home: "/home/leon",
        });
      }
    }
    if (inSingle) {
      if (line.includes('for (typed, stroke) in [')) {
        for (let j = i + 1; j < Math.min(i + 12, lines.length); j++) {
          const m = lines[j].match(/^\s*\("((?:\\.|[^"\\])*)",\s*Stroke::(Back|Delete|Word|Tab)\)/);
          if (m) {
            entries.push({
              kind: "guard_stroke",
              source: `guard.rs:${j + 1}`,
              setup_text: unescapeRust(m[1]),
              strokes: [{ stroke: m[2].toLowerCase() }],
              home: "/home/leon",
            });
          }
        }
      }
      if (line.includes("fn long_text_is_quick")) inSingle = false;
    }
  }
  // Additional stroke vectors from remembers_until_enter / single_keys.
  const lineOf = (needle) => {
    const idx = text.indexOf(needle);
    return idx < 0 ? 0 : text.slice(0, idx).split("\n").length;
  };
  entries.push(
    {
      kind: "guard_stroke",
      source: `guard.rs:${lineOf('guard.text("rm -rf ")')} (remembered pieces)`,
      setup_text: "rm -rf ",
      strokes: [{ stroke: "other" }],
      extra_text: "/",
      expected_reason_const: "DELETE",
      home: "/home/leon",
    },
    {
      kind: "guard_stroke",
      source: `guard.rs:${lineOf("guard.text(\"rm -rf \\\\\")")} (backslash continuation)`,
      setup_text: "rm -rf \\",
      strokes: [{ stroke: "enter" }],
      extra_text: "/",
      expected_reason_const: "DELETE",
      home: "/home/leon",
    },
    {
      kind: "guard_stroke",
      source: `guard.rs:${lineOf('guard.text("cd /tmp/x")')} (folder after cd)`,
      steps: [
        { op: "text", text: "cd /tmp/x" },
        { op: "stroke", stroke: "enter" },
        { op: "text", text: "rm -rf *" },
        { op: "stroke", stroke: "enter" },
        { op: "text", text: "cd" },
        { op: "stroke", stroke: "enter" },
        { op: "text", text: "rm -rf *" },
      ],
      expected_reason_const: "DELETE",
      home: "/home/leon",
    },
    {
      kind: "guard_stroke",
      source: `guard.rs:${lineOf("assert_eq!(guard.stroke(Stroke::Hidden), Err(HIDDEN))")}`,
      setup_text: "rm -rf build",
      strokes: [{ stroke: "back" }, { stroke: "tab" }, { stroke: "other" }, { stroke: "enter" }, { stroke: "hidden" }],
      expected_reason_const: "HIDDEN",
      expected_last: true,
      home: "/home/leon",
    }
  );
  return entries;
}

function main() {
  resetShadow();
  writeToolsWrapper();
  writePartialWrapper();
  instrumentFake();
  instrumentToolsTestExit();
  instrumentPartialTestExit();
  instrumentChatTest();

  const report = { runs: {} };
  const corpus = [];

  // 1. tools.test.ts planner sequences
  const toolsRun = runShadowTest("tools.test.ts", "/tmp/opencode/cap-tools.json");
  report.runs.tools = { exit: toolsRun.status, rawSequences: toolsRun.data.length };
  let toolsCount = 0;
  toolsRun.data.forEach((seq, idx) => {
    const ops = seq.ops.filter((o) => o.op !== "sync" || true);
    if (!ops.some((o) => o.op === "plan")) return;
    corpus.push({
      id: `tools-${idx}`,
      kind: "planner",
      source: `agent/test/tools.test.ts (captured planner #${idx + 1}, ${seq.ops.length} ops)`,
      home: "/home/leon",
      ops: [{ op: "init", access: seq.access }, ...ops],
    });
    toolsCount++;
  });
  report.runs.tools.entries = toolsCount;

  // 2. partial.test.ts Items sequences
  const partialRun = runShadowTest("partial.test.ts", "/tmp/opencode/cap-partial.json");
  report.runs.partial = { exit: partialRun.status, rawSequences: partialRun.data.length };
  let partialCount = 0;
  partialRun.data.forEach((seq, idx) => {
    if (!seq.pushes.length) return;
    corpus.push({
      id: `partial-${idx}`,
      kind: "unpack",
      source: `agent/test/partial.test.ts (captured Items #${idx + 1}, key=${seq.key})`,
      key: seq.key,
      call_id: `c${idx + 1}`,
      pieces: seq.pushes.map((p) => p.piece),
    });
    partialCount++;
  });
  report.runs.partial.entries = partialCount;

  // 3. loop.test.ts replies (captured through shadow fake.ts reply helper)
  const loopRun = runShadowTest("loop.test.ts", "/tmp/opencode/cap-loop.json");
  const uniqueReplies = new Map();
  for (const r of loopRun.data) {
    const key = JSON.stringify(r);
    if (!uniqueReplies.has(key)) uniqueReplies.set(key, r);
  }
  report.runs.loop = {
    exit: loopRun.status,
    rawReplies: loopRun.data.length,
    uniqueReplies: uniqueReplies.size,
  };
  let loopCount = 0;
  let loopIndex = 0;
  for (const [key, rep] of uniqueReplies) {
    loopIndex++;
    const calls = (rep.calls || []).map((c) => ({
      id: c.id,
      name: c.name,
      ...(c.args === undefined ? {} : { args: encodeNonFinite(c.args) }),
    }));
    if (!calls.length) {
      // Text-only recorded model answer: still include for unpack_whole/planner
      // consistency as a no-action sequence? Keep only call-bearing replies in
      // the planner replay; text-only replies are reported as count.
      continue;
    }
    corpus.push({
      id: `loop-${loopIndex}`,
      kind: "loop_reply",
      source: `agent/test/loop.test.ts + fake.ts (reply capture #${loopIndex}; text=${JSON.stringify(rep.text).slice(0, 60)})`,
      home: "/home/leon",
      access: "safe",
      shot: { width: 1600, height: 900, image_width: 1600, image_height: 900 },
      calls,
      reply_text: rep.text,
    });
    loopCount++;
  }
  report.runs.loop.entries = loopCount;
  report.runs.loop.textOnlyUnique = uniqueReplies.size - loopCount;

  // 4. chat.test.ts SSE streams
  const chatRun = runShadowTest("chat.test.ts", "/tmp/opencode/cap-chat.json");
  const uniqueSse = new Map();
  for (const chunks of chatRun.data) {
    if (!Array.isArray(chunks) || !chunks.length) continue;
    const key = JSON.stringify(chunks);
    if (!uniqueSse.has(key)) uniqueSse.set(key, chunks);
  }
  report.runs.chat = { exit: chatRun.status, rawStreams: chatRun.data.length, uniqueStreams: uniqueSse.size };
  let chatCount = 0;
  let chatIndex = 0;
  for (const [, chunks] of uniqueSse) {
    chatIndex++;
    corpus.push({
      id: `chat-${chatIndex}`,
      kind: "sse",
      source: `agent/test/chat.test.ts (captured send(...) stream #${chatIndex})`,
      usage_optional: false,
      chunks: [": keep-alive\n\n", ...chunks, "data: [DONE]\n\n"],
    });
    chatCount++;
  }
  report.runs.chat.entries = chatCount;

  // 5. guard.rs test vectors
  const guardEntries = extractGuardCorpus();
  for (let i = 0; i < guardEntries.length; i++) {
    corpus.push({ id: `guard-${i + 1}`, ...guardEntries[i] });
  }
  report.runs.guard = { entries: guardEntries.length };

  report.total = corpus.length;
  report.byKind = {};
  for (const e of corpus) report.byKind[e.kind] = (report.byKind[e.kind] || 0) + 1;
  report.counts = {
    "tools.test.ts planner sequences": toolsCount,
    "partial.test.ts Items sequences": partialCount,
    "loop.test.ts/fake.ts reply sequences": loopCount,
    "chat.test.ts SSE streams": chatCount,
    "guard.rs text/stroke vectors": guardEntries.length,
  };
  report.generatedAt = new Date().toISOString();
  report.oracleHead = spawnSync("git", ["-C", ORACLE, "rev-parse", "HEAD"], { encoding: "utf8" }).stdout.trim();

  writeFileSync(`${ROOT}/harness/replay_corpus.json`, JSON.stringify({ meta: report, entries: corpus }, null, 1));
  writeFileSync(`${ROOT}/harness/replay_corpus_meta.json`, JSON.stringify(report, null, 2));
  console.log(JSON.stringify(report, null, 2));
  console.log(`Wrote ${corpus.length} replay sequences to harness/replay_corpus.json`);
}

main();

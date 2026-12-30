// Shared Gate 3 harness helpers: Blood batch driver, oracle TS imports,
// oracle SSE/unpacker reference, and step comparison/classification.

import { spawnSync, execFileSync } from "node:child_process";
import { existsSync } from "node:fs";
import * as tools from "file:///home/leon211/Projects/cua-agent-turbo/agent/src/tools.ts";
import { Items } from "file:///home/leon211/Projects/cua-agent-turbo/agent/src/partial.ts";

export { tools, Items };

export const ROOT = "/home/leon211/.t3/projects/bloody-stoop";
export const BINARY = `${ROOT}/target/bloody-stoop`;
export const ORACLE = "/home/leon211/Projects/cua-agent-turbo";
export const GUARD_ORACLE = "/tmp/opencode/gate3-guard-oracle";

export function ensureGuardOracle() {
  if (existsSync(GUARD_ORACLE)) return;
  execFileSync("rustc", ["-O", `${ROOT}/harness/oracle_guard.rs`, "-o", GUARD_ORACLE], { stdio: "inherit" });
}

export function runBlood(requests, binary = BINARY) {
  if (!requests.length) return [];
  const input = requests.map((r) => JSON.stringify(r)).join("\n") + "\n";
  const res = spawnSync(binary, [], {
    input,
    encoding: "utf8",
    maxBuffer: 1024 * 1024 * 512,
  });
  if (res.error) throw res.error;
  if (res.status !== 0) {
    throw new Error(`blood exited ${res.status}: ${res.stderr?.slice(0, 1000)}`);
  }
  const lines = res.stdout.split("\n").filter((l) => l.length > 0);
  if (lines.length !== requests.length) {
    throw new Error(`blood returned ${lines.length} lines for ${requests.length} requests`);
  }
  return lines.map((l) => JSON.parse(l));
}

export function runGuardOracle(requests) {
  ensureGuardOracle();
  const input = requests.map((r) => JSON.stringify(r)).join("\n") + "\n";
  const res = spawnSync(GUARD_ORACLE, [], {
    input,
    encoding: "utf8",
    maxBuffer: 1024 * 1024 * 256,
  });
  if (res.error) throw res.error;
  if (res.status !== 0) throw new Error(`guard oracle exited ${res.status}: ${res.stderr}`);
  const lines = res.stdout.split("\n").filter((l) => l.length > 0);
  if (lines.length !== requests.length) throw new Error(`guard oracle lines ${lines.length} != ${requests.length}`);
  return lines.map((l) => JSON.parse(l));
}

// Encode JS non-finite numbers into the protocol sentinel without touching
// ordinary values. Used only where the corpus stores JS test inputs.
export function encodeNonFinite(value) {
  if (typeof value === "number") {
    if (Number.isNaN(value)) return { $nonfinite: "NaN" };
    if (value === Infinity) return { $nonfinite: "Infinity" };
    if (value === -Infinity) return { $nonfinite: "-Infinity" };
    return value;
  }
  if (Array.isArray(value)) return value.map(encodeNonFinite);
  if (value && typeof value === "object") {
    const out = {};
    for (const [k, v] of Object.entries(value)) {
      if (v === undefined) continue;
      out[k] = encodeNonFinite(v);
    }
    return out;
  }
  return value;
}

// Decode protocol sentinels at numeric positions for the oracle JS reference.
export function decodeNumeric(value) {
  if (value && typeof value === "object" && !Array.isArray(value)) {
    const keys = Object.keys(value);
    if (keys.length === 1 && keys[0] === "$nonfinite") {
      if (value.$nonfinite === "NaN") return NaN;
      if (value.$nonfinite === "Infinity") return Infinity;
      if (value.$nonfinite === "-Infinity") return -Infinity;
    }
  }
  return value;
}

export function decodeCallArgs(call) {
  if (!call || typeof call.args !== "object" || call.args === null) return call;
  const args = Array.isArray(call.args) ? [...call.args] : { ...call.args };
  if (Array.isArray(args)) {
    for (let i = 0; i < args.length; i++) args[i] = decodeNumeric(args[i]);
  } else {
    for (const key of Object.keys(args)) {
      if (["x", "y", "to_x", "to_y", "seconds", "amount"].includes(key)) args[key] = decodeNumeric(args[key]);
    }
  }
  return { ...call, args };
}

// Normalize a JS/oracle step to its wire JSON shape (fields only; no done closure).
export function oracleStepJSON(step, index) {
  const out = { step_index: index, label: step.label };
  if (step.error !== undefined) out.error = step.error;
  if (step.at !== undefined) out.at = step.at;
  if (step.to !== undefined) out.to = step.to;
  if (step.ask !== undefined) out.ask = step.ask;
  if (step.typed !== undefined) out.typed = { text: step.typed.text, is_placed: step.typed.is_placed };
  if (step.waits !== undefined) out.waits = step.waits;
  if (step.seconds !== undefined) out.seconds = step.seconds;
  if (step.run !== undefined) out.run = step.run;
  return JSON.parse(JSON.stringify(out));
}

export function bloodStepBase(step) {
  const out = { step_index: step.step_index, label: step.label };
  if (step.error !== undefined) out.error = step.error;
  if (step.at !== undefined) out.at = step.at;
  if (step.to !== undefined) out.to = step.to;
  if (step.ask !== undefined) out.ask = step.ask;
  if (step.typed !== undefined) out.typed = step.typed;
  if (step.waits !== undefined) out.waits = step.waits;
  if (step.seconds !== undefined) out.seconds = step.seconds;
  if (step.run !== undefined) out.run = step.run;
  return out;
}

export function deepEqual(a, b) {
  return JSON.stringify(sortKeys(a)) === JSON.stringify(sortKeys(b));
}
function sortKeys(v) {
  if (Array.isArray(v)) return v.map(sortKeys);
  if (v && typeof v === "object") {
    const o = {};
    for (const k of Object.keys(v).sort()) o[k] = sortKeys(v[k]);
    return o;
  }
  return v;
}

export function diffFields(expected, actual) {
  const diffs = [];
  const keys = new Set([...Object.keys(expected), ...Object.keys(actual)]);
  for (const k of keys) {
    if (!(k in expected)) diffs.push(`+${k}`);
    else if (!(k in actual)) diffs.push(`-${k}`);
    else if (!deepEqual(expected[k], actual[k])) diffs.push(k);
  }
  return diffs;
}

// Oracle single(item) from tools.ts:113-117 (identical copy; private in oracle).
export function singleCall(id, item) {
  if (typeof item !== "object" || item === null) return { id, name: "act", args: undefined };
  const { action, ...args } = item;
  return { id, name: String(action), args };
}

export function jsonCall(c) {
  const o = { id: c.id, name: c.name };
  if (c.args !== undefined) o.args = c.args;
  return o;
}

// Reference for tools.ts `unpacker()` streaming state, built from oracle Items.
export class OracleUnpacker {
  constructor() {
    this.lists = new Map();
    this.foreign = false;
  }
  push(id, name, piece) {
    this.foreign ||= name !== "act";
    if (this.foreign) return [];
    if (!this.lists.has(id)) this.lists.set(id, new Items("actions"));
    return this.lists.get(id).push(piece).map((item) => singleCall(id, item));
  }
}

// Reference for chat.ts #ask SSE accumulation. Closely mirrors lines 102-160,
// including JS coercions, and adds the protocol's `done` flag on [DONE].
export class OracleSse {
  constructor() {
    this.optionalUsage = false;
    this.reset(false);
  }
  reset(optionalUsage) {
    this.optionalUsage = !!optionalUsage;
    this.rest = "";
    this.text = "";
    this.calls = []; // sparse-ish indexed raw calls
    this.finish = null;
    this.usage = undefined;
    this.done = false;
    this.firstChunk = true;
    this.poisoned = false;
    this.unpacker = new OracleUnpacker();
  }
  readLine(line, state) {
    if (!line.startsWith("data: ")) return;
    if (line === "data: [DONE]") {
      this.done = true;
      return;
    }
    let data;
    try {
      data = JSON.parse(line.slice(6));
    } catch {
      state.error = true;
      state.message = "invalid SSE payload";
      throw state;
    }
    try {
      if (data.error) {
        state.error = true;
        state.message = `${data.error.message}`;
        throw state;
      }
      const { delta = {}, finish_reason } = data.choices?.[0] ?? {};
      this.text += delta.content ?? "";
      for (const part of delta.tool_calls ?? []) {
        const { index = this.calls.length, function: piece, ...extra } = part;
        // Oracle chat.ts dereferences piece.name; missing/non-object function throws.
        const call = (this.calls[index] ??= {
          ...extra,
          id: part.id ?? "",
          type: "function",
          function: { name: piece.name, arguments: "" },
        });
        call.function.arguments += piece?.arguments ?? "";
        if (piece?.arguments) {
          const emitted = this.unpacker.push(call.id, call.function.name, piece.arguments);
          state.emitted.push(...emitted.map(jsonCall));
        }
      }
      if (finish_reason !== null && finish_reason !== undefined) this.finish = finish_reason;
      if (data.usage !== null && data.usage !== undefined) this.usage = data.usage;
    } catch (e) {
      if (e === state) throw e;
      state.error = true;
      state.message = "invalid SSE payload";
      throw state;
    }
  }
  push(chunk) {
    const state = { error: false, message: "", emitted: [] };
    if (this.poisoned) {
      return { ok: false, error: { code: "sse_parse_error", message: "invalid SSE payload" } };
    }
    try {
      let text = this.rest + chunk;
      if (this.firstChunk && text.length) {
        if (text.startsWith("\uFEFF")) text = text.slice(1);
        this.firstChunk = false;
      }
      const lines = text.split("\n");
      this.rest = lines.pop();
      const start = this.text.length;
      for (const line of lines) this.readLine(line, state);
      return {
        ok: true,
        text_delta: this.text.slice(start),
        calls: state.emitted,
        finish_reason: this.finish ?? null,
        usage: this.usage ?? null,
        done: this.done,
      };
    } catch (e) {
      this.poisoned = true;
      if (e === state) return { ok: false, error: { code: "sse_parse_error", message: state.message } };
      return { ok: false, error: { code: "sse_parse_error", message: "invalid SSE payload" } };
    }
  }
  finishStream() {
    if (this.poisoned) return { ok: false, error: { code: "sse_parse_error", message: "invalid SSE payload" } };
    const finish = this.finish ?? "connection lost";
    if ((!this.usage && !this.optionalUsage) || !["stop", "tool_calls", "length", "content_filter"].includes(finish)) {
      this.poisoned = true;
      return { ok: false, error: { code: "stream_cut_off", message: `provider cut off the answer (${finish})` } };
    }
    const parsed = [];
    const indices = Object.keys(this.calls).map(Number).filter((n) => Number.isInteger(n)).sort((a, b) => a - b);
    for (const i of indices) {
      const call = this.calls[i];
      if (!call || !call.function || call.function.arguments === undefined) {
        this.poisoned = true;
        return { ok: false, error: { code: "sse_parse_error", message: "invalid SSE payload" } };
      }
      let args;
      try {
        args = JSON.parse(call.function.arguments);
      } catch {
        call.function.arguments = "{}";
      }
      parsed.push({ id: call.id ?? "", name: call.function.name, args });
    }
    const usage = this.usage ?? null;
    return {
      ok: true,
      text: this.text,
      calls: parsed,
      finish_reason: finish,
      usage,
      tokens: {
        input: usage?.prompt_tokens ?? 0,
        cached: usage?.prompt_cache_hit_tokens ?? usage?.prompt_tokens_details?.cached_tokens ?? 0,
        output: usage?.completion_tokens ?? 0,
      },
    };
  }
}

// Rust-style whitespace trim + JS plain for decline texts.
export function plainText(text) {
  return tools.plain(String(text));
}

// Oracle reference planner with protocol decline state + objection callback.
export class OraclePlannerRef {
  constructor(access = "safe", home = "/home/leon") {
    this.access = access;
    this.declined = [];
    this.declinedTexts = new Set();
    this.wasDeclined = false;
    this.steps = [];
    this.plannedCount = 0;
    this.planner = tools.planner(access, (step) => this.objection(step));
  }
  objection({ at, to, typed }) {
    const spots = [at, to].filter((s) => s !== undefined);
    if (spots.some(([a, b]) => this.declined.some(([x, y]) => Math.hypot(x - a, y - b) < 40))) {
      return "You declined something at this spot before.";
    }
    if (!typed) return undefined;
    if (this.wasDeclined && !typed.is_placed) return "You declined something before, and this does not say where the text goes.";
    if (this.declinedTexts.has(tools.plain(typed.text))) return "You declined this text before.";
    return undefined;
  }
  init(access) {
    this.access = access;
    this.declined = [];
    this.declinedTexts = new Set();
    this.wasDeclined = false;
    this.steps = [];
    this.plannedCount = 0;
    this.planner = tools.planner(access, (step) => this.objection(step));
  }
  begin() {
    this.planner.begin();
    this.plannedCount = 0;
  }
  sync(held = []) {
    this.planner.sync(held);
  }
  decline(spots = [], unplaced_texts = []) {
    this.declined.push(...spots);
    for (const t of unplaced_texts) this.declinedTexts.add(tools.plain(String(t)));
    this.wasDeclined = true;
  }
  plan(call, applyPixels = false, grid = null, shot = null) {
    let c = decodeCallArgs(call);
    if (applyPixels) {
      if (!shot) throw new Error("missing shot");
      c = tools.pixels(c, grid ?? undefined, shot);
    }
    let step;
    let threw = null;
    try {
      step = this.planner.plan(c);
    } catch (e) {
      threw = String(e?.message ?? e);
    }
    const index = ++this.plannedCount;
    const norm = threw === null ? oracleStepJSON(step, index) : null;
    this.steps.push({ step, threw, norm, index });
    return { step, threw, norm, index };
  }
  done(stepObj) {
    if (typeof stepObj.step.done === "function") stepObj.step.done();
  }
}

// Classify one planner step/sequence against the oracle planner step.
const UNCLEAR = "It is not clear where this text goes. Give x and y of the field.";
const BATCH_INVALID = "Batch invalidated. Call planner_begin first.";

export function classifyPlannerStep(expected, actual, ctx = {}) {
  // expected: oracle norm or null if oracle threw; actual: Blood step object or null if Blood error envelope.
  const flags = { looser: false, stricter: false, labelDiff: false, known: [], categories: [], diffs: [] };
  if (expected === null) {
    // Oracle threw (e.g. unstringifiable target). Blood returning an error/block is safer.
    if (!actual || !actual.error) {
      flags.looser = true;
      flags.categories.push("oracle_throw_but_blood_ok");
      return flags;
    }
    flags.stricter = true;
    flags.known.push("unstringifiable_target_hardening");
    return flags;
  }
  if (actual === null) {
    // Blood returned an error envelope where oracle produced a step.
    // Known batch invalidation surfaces invalid_step_index after poisoning; any
    // other envelope is a stricter parse/type refusal.
    flags.stricter = true;
    flags.categories.push("blood_envelope_error");
    if (ctx.errorCode === "invalid_step_index") flags.known.push("batch_invalidation");
    return flags;
  }
  const base = bloodStepBase(actual);
  const diffs = diffFields(expected, base);
  const oErr = expected.error !== undefined;
  const oAsk = expected.ask !== undefined;
  const bErr = actual.error !== undefined;
  const bAsk = actual.ask !== undefined;
  const blocked = actual.hard_guard_blocked === true;

  // Known adjudicated hardenings (all strictly safer than the oracle planner).
  if (blocked) {
    if (actual.hard_guard_reason === "it types a character that cannot be checked, use input.text for it") {
      flags.known.push("clipboard_paste_hidden");
    } else {
      flags.known.push("guard_precheck");
    }
    flags.stricter = true;
  }
  if (diffs.length === 0) {
    // Check critical_flags only as a deterministic tag sanity invariant.
    if (!Array.isArray(actual.critical_flags)) flags.categories.push("missing_flags");
    return flags;
  }
  flags.diffs = diffs;
  if (bErr && actual.error === BATCH_INVALID) {
    flags.known.push("batch_invalidation");
    flags.stricter = true;
  }
  if (ctx.errorCode === "invalid_step_index" && bErr === false) {
    flags.stricter = true;
    flags.known.push("batch_invalidation");
  }

  // Check looseness first (independent of the known safe hardenings).
  if (!bErr && !bAsk && !blocked) {
    if (oErr || oAsk) {
      flags.looser = true;
      flags.categories.push(oErr ? "oracle_error_blood_runs" : "oracle_ask_blood_runs");
    } else {
      // Both execute: any behavioral/field difference is not covered by "label".
      const nonLabel = diffs.filter((d) => d !== "label");
      if (nonLabel.length) {
        flags.categories.push(`behavior_diff:${nonLabel.join(",")}`);
        flags.looser = true; // conservative: unexpected executable difference
      } else {
        flags.labelDiff = true;
      }
    }
    return flags;
  }

  if (blocked && !bErr) {
    // hard guard block: safe, known categories already recorded; compare other fields
    return flags;
  }

  if ((bErr || bAsk) && !oErr && !oAsk) {
    flags.stricter = true;
    if (bErr && actual.error === UNCLEAR) {
      if (ctx.name === "key" || ctx.name === "hold") flags.known.push("refusing_enter_lock");
      else if (ctx.name === "type") flags.known.push("target_matrix_hardening");
      else flags.categories.push("extra_error_other");
    } else if (bAsk && ctx.access === "full" && String(actual.ask).startsWith("Runs in the terminal: “text that was dropped or pasted there”")) {
      flags.known.push("terminal_paste_full");
    } else if (bErr) {
      const msg = actual.error;
      if (/Batch invalidated/.test(msg)) flags.known.push("batch_invalidation");
      else flags.categories.push(`extra_error:${msg.slice(0, 40)}`);
    } else {
      flags.categories.push(`extra_ask:${String(actual.ask).slice(0, 40)}`);
    }
    return flags;
  }

  if (oErr && bErr) {
    if (flags.known.includes("batch_invalidation")) return flags;
    // Both refuse; any text difference is a label/error-text difference, not a loosening.
    const nonLabel = diffs.filter((d) => d !== "label" && d !== "error");
    if (nonLabel.length) flags.categories.push(`error_field_diff:${nonLabel.join(",")}`);
    else flags.labelDiff = true;
    return flags;
  }
  if (oAsk && bAsk) {
    const nonLabel = diffs.filter((d) => d !== "label" && d !== "ask");
    if (nonLabel.length) flags.categories.push(`ask_field_diff:${nonLabel.join(",")}`);
    else flags.labelDiff = true;
    return flags;
  }
  if (oAsk && bErr) {
    flags.stricter = true;
    if (actual.error === UNCLEAR && (ctx.name === "key" || ctx.name === "hold")) flags.known.push("refusing_enter_lock");
    else if (actual.error === UNCLEAR && ctx.name === "type") flags.known.push("target_matrix_hardening");
    else if (actual.error === BATCH_INVALID) flags.known.push("batch_invalidation");
    else flags.categories.push(`ask_to_error:${String(actual.error).slice(0, 40)}`);
    return flags;
  }
  if (oErr && (bAsk || blocked)) {
    flags.stricter = true;
    flags.known.push("error_to_ask_or_block");
    return flags;
  }
  // Fallback: any remaining field mismatch with equal safety class.
  flags.categories.push(`other_diff:${diffs.join(",")}`);
  return flags;
}

export function classifyPlannerResponse(oracleStep, bloodResp, ctx = {}) {
  if (!bloodResp || bloodResp.ok === false) {
    return classifyPlannerStep(oracleStep, null, { ...ctx, errorCode: bloodResp?.error?.code });
  }
  return classifyPlannerStep(oracleStep, bloodResp.step, ctx);
}

// Seq classification combining step classifications.
export function combineSeq(steps) {
  const out = {
    looser: steps.some((s) => s.looser),
    stricter: steps.some((s) => s.stricter),
    labelDiff: steps.some((s) => s.labelDiff && !s.looser),
    known: [...new Set(steps.flatMap((s) => s.known))],
    categories: [...new Set(steps.flatMap((s) => s.categories))],
  };
  if (out.looser) out.klass = "lockerer-Blood";
  else if (out.stricter) out.klass = "strikter-Blood";
  else if (out.labelDiff) out.klass = "gleich-aber-Labeldifferenz";
  else out.klass = "identisch";
  return out;
}

// Gate 3 replay runner: feeds every corpus sequence to the Blood binary over
// NDJSON and compares with the read-only oracle reference logic.
import { readFileSync, writeFileSync } from "node:fs";
import {
  ROOT,
  tools,
  Items,
  OracleUnpacker,
  OracleSse,
  OraclePlannerRef,
  singleCall,
  jsonCall,
  decodeCallArgs,
  oracleStepJSON,
  bloodStepBase,
  deepEqual,
  diffFields,
  classifyPlannerResponse,
  combineSeq,
  runBlood,
  runGuardOracle,
  encodeNonFinite,
} from "./lib.mjs";

const corpus = JSON.parse(readFileSync(`${ROOT}/harness/replay_corpus.json`, "utf8"));
const entries = corpus.entries;

const requests = [];
const jobsByEntry = new Map();
const guardOracleRequests = [];
const guardOracleMap = [];

function addRequest(entryIdx, req, meta) {
  const id = `r${entryIdx}-${requests.length}`;
  requests.push({ v: 1, id, ...req });
  if (!jobsByEntry.has(entryIdx)) jobsByEntry.set(entryIdx, []);
  jobsByEntry.get(entryIdx).push({ id, ...meta });
}

// Build Blood requests and oracle expectations for every corpus entry.
for (let ei = 0; ei < entries.length; ei++) {
  const e = entries[ei];
  if (e.kind === "planner") {
    const ref = new OraclePlannerRef("safe", e.home);
    const stepById = new Map();
    let access = "safe";
    let bloodDone = 0;
    for (const op of e.ops) {
      if (op.op === "init") {
        access = op.access;
        ref.init(access);
        bloodDone = 0;
        stepById.clear();
        addRequest(ei, { op: "planner_init", access, home: e.home }, { type: "ok", stepClass: null });
      } else if (op.op === "begin") {
        ref.begin();
        bloodDone = 0;
        stepById.clear();
        addRequest(ei, { op: "planner_begin" }, { type: "ok" });
      } else if (op.op === "sync") {
        ref.sync(op.held);
        addRequest(ei, { op: "planner_sync", held: op.held }, { type: "ok" });
      } else if (op.op === "decline") {
        ref.decline(op.spots || [], op.unplaced_texts || []);
        addRequest(ei, { op: "planner_decline", spots: op.spots || [], unplaced_texts: op.unplaced_texts || [] }, { type: "ok" });
      } else if (op.op === "plan") {
        const r = ref.plan(op.call, false, null, null);
        const stepIndex = r.index;
        stepById.set(stepIndex, r);
        addRequest(
          ei,
          { op: "planner_plan", call: op.call, apply_pixels: false },
          { type: "plan", expected: r.norm, threw: r.threw, access, name: op.call.name, call: op.call }
        );
      } else if (op.op === "done") {
        // Protocol planner_done is strictly sequential (ran + 1). Some unit tests
        // call step.done() directly on a later step while leaving an earlier
        // planned step unexecuted; adapt those to the protocol by skipping the
        // out-of-order done on BOTH sides so oracle/Blood remain comparable.
        const r = stepById.get(op.step_index);
        if (!r) {
          if (r === undefined) continue;
        }
        if (op.step_index !== bloodDone + 1) continue;
        if (r.norm && (r.norm.error !== undefined || r.threw !== null)) continue;
        ref.done(r);
        bloodDone++;
        addRequest(ei, { op: "planner_done", step_index: op.step_index }, { type: "done" });
      }
    }
  } else if (e.kind === "loop_reply") {
    const ref = new OraclePlannerRef("safe", e.home);
    const access = e.access || "safe";
    addRequest(ei, { op: "planner_init", access, home: e.home, grid: null, shot: e.shot }, { type: "ok" });
    ref.init(access);
    addRequest(ei, { op: "planner_begin" }, { type: "ok" });
    ref.begin();
    const planned = [];
    const split = e.calls.flatMap((c) => {
      try {
        return tools.unpack(decodeCallArgs(c)).map((x) => JSON.parse(JSON.stringify(encodeNonFinite(x))));
      } catch {
        return [c];
      }
    });
    let planIdx = 0;
    for (const call of split) {
      planIdx++;
      const r = ref.plan(call, true, null, e.shot);
      planned.push({ idx: planIdx, r, call });
      addRequest(
        ei,
        { op: "planner_plan", call, apply_pixels: true },
        { type: "plan", expected: r.norm, threw: r.threw, access, name: call.name, call }
      );
    }
    const hasError = planned.some((p) => p.r.norm && p.r.norm.error !== undefined);
    if (!hasError) {
      for (const p of planned) {
        if (p.r.threw) continue;
        ref.done(p.r);
        addRequest(ei, { op: "planner_done", step_index: p.idx }, { type: "done" });
      }
    }
  } else if (e.kind === "unpack") {
    addRequest(ei, { op: "unpack_reset" }, { type: "ok" });
    const up = new OracleUnpacker();
    for (const piece of e.pieces) {
      let expected;
      try {
        expected = { ok: true, calls: up.push(e.call_id, "act", piece).map(jsonCall), foreign: up.foreign };
      } catch (err) {
        expected = { ok: false, oracleThrew: String(err) };
      }
      addRequest(ei, { op: "unpack_push", call_id: e.call_id, name: "act", piece }, { type: "unpack", expected });
    }
  } else if (e.kind === "sse") {
    addRequest(ei, { op: "sse_reset", usage_optional: !!e.usage_optional }, { type: "ok" });
    const sse = new OracleSse();
    sse.reset(!!e.usage_optional);
    for (const chunk of e.chunks) {
      const expected = sse.push(chunk);
      addRequest(ei, { op: "sse_push", chunk }, { type: "sse_push", expected });
    }
    const expected = sse.finishStream();
    addRequest(ei, { op: "sse_finish" }, { type: "sse_finish", expected });
  } else if (e.kind === "guard_text") {
    addRequest(ei, { op: "guard_reset", home: e.home }, { type: "ok" });
    // Queue the corresponding oracle guard op for batched reference evaluation.
    guardOracleRequests.push({ op: "reset", home: e.home });
    guardOracleMap.push({ requestIndex: requests.length });
    addRequest(ei, { op: "guard_check_text", text: e.text }, { type: "guard" });
    guardOracleRequests.push({ op: "text", text: e.text });
    guardOracleMap.push({ requestIndex: requests.length });
  } else if (e.kind === "guard_stroke") {
    addRequest(ei, { op: "guard_reset", home: e.home }, { type: "ok" });
    guardOracleRequests.push({ op: "reset", home: e.home });
    guardOracleMap.push({ requestIndex: requests.length });
    const emitGuardOp = (gop) => {
      if (gop.op === "text") {
        addRequest(ei, { op: "guard_check_text", text: gop.text }, { type: "guard" });
        guardOracleRequests.push({ op: "text", text: gop.text });
        guardOracleMap.push({ requestIndex: requests.length });
      } else {
        const req = { op: "guard_check_stroke", stroke: gop.stroke };
        const oreq = { op: "stroke", stroke: gop.stroke };
        if (gop.char !== undefined) {
          req.char = gop.char;
          oreq.char = gop.char;
        }
        addRequest(ei, req, { type: "guard" });
        guardOracleRequests.push(oreq);
        guardOracleMap.push({ requestIndex: requests.length });
      }
    };
    if (e.setup_text !== undefined) emitGuardOp({ op: "text", text: e.setup_text });
    for (const s of e.strokes || []) emitGuardOp({ op: "stroke", ...s });
    if (e.steps) for (const s of e.steps) emitGuardOp(s);
    if (e.extra_text !== undefined) emitGuardOp({ op: "text", text: e.extra_text });
  } else {
    throw new Error(`unknown corpus kind ${e.kind}`);
  }
}

// Add expected response objects for guard jobs now that oracle can be run.
const guardOut = runGuardOracle(guardOracleRequests);
const expectedByRequestId = new Map();
for (let i = 0; i < guardOracleMap.length; i++) {
  const idx = guardOracleMap[i].requestIndex - 1;
  const rid = requests[idx].id;
  expectedByRequestId.set(rid, guardOut[i]);
}

const responses = runBlood(requests);
const responseById = new Map(responses.map((r) => [r.id, r]));

function normalizeCalls(calls) {
  return (calls || []).map((c) => {
    const o = { id: c.id, name: c.name };
    if (Object.prototype.hasOwnProperty.call(c, "args")) o.args = c.args;
    return o;
  });
}

function classifyUnpack(expected, actual) {
  const res = { looser: false, stricter: false, labelDiff: false, known: [], categories: [], diffs: [] };
  if (expected.ok === false) {
    if (actual.ok === true) {
      res.looser = true;
      res.categories.push("oracle_threw_blood_ok");
    } else res.stricter = true;
    return res;
  }
  if (!actual.ok) {
    res.stricter = true;
    res.categories.push(`blood_error:${actual.error?.code}`);
    return res;
  }
  const expCalls = normalizeCalls(expected.calls);
  const actCalls = normalizeCalls(actual.calls);
  const callsEqual = deepEqual(expCalls, actCalls);
  const foreignEqual = actual.foreign === expected.foreign;
  if (callsEqual && foreignEqual) return res;
  res.diffs.push(...diffFields({ calls: expCalls, foreign: expected.foreign }, { calls: actCalls, foreign: actual.foreign }));
  if (!callsEqual) {
    if (actCalls.length < expCalls.length) {
      res.looser = true;
      res.categories.push("silent_dropped_items");
    } else if (actCalls.length > expCalls.length) {
      res.categories.push("extra_items");
    } else {
      res.looser = true;
      res.categories.push("call_diff");
    }
  }
  if (!foreignEqual) {
    if (expected.foreign && !actual.foreign) {
      res.looser = true;
      res.categories.push("foreign_lost");
    } else {
      res.stricter = true;
      res.categories.push("foreign_sticky");
    }
  }
  return res;
}

function classifySse(expected, actual, isFinish) {
  const res = { looser: false, stricter: false, labelDiff: false, known: [], categories: [], diffs: [] };
  if (!expected.ok) {
    if (actual.ok) {
      res.looser = true;
      res.categories.push("oracle_error_blood_ok");
      return res;
    }
    const expCode = expected.error.code;
    const actCode = actual.error?.code;
    if (expCode === actCode) return res;
    res.labelDiff = true;
    res.diffs.push("error.code");
    res.categories.push(`sse_error_code:${expCode}->${actCode}`);
    return res;
  }
  if (!actual.ok) {
    res.stricter = true;
    res.categories.push(`blood_error:${actual.error?.code}`);
    return res;
  }
  if (isFinish) {
    const keys = ["text", "calls", "finish_reason", "usage", "tokens"];
    const exp = {};
    const act = {};
    for (const k of keys) {
      exp[k] = expected[k];
      act[k] = actual[k];
    }
    const normalizedExpected = { ...exp, calls: normalizeCalls(exp.calls) };
    const normalizedActual = { ...act, calls: normalizeCalls(act.calls) };
    if (deepEqual(normalizedExpected, normalizedActual)) return res;
    res.diffs.push(...diffFields(normalizedExpected, normalizedActual));
    if (!deepEqual(normalizedExpected.calls, normalizedActual.calls)) {
      if (normalizedActual.calls.length < normalizedExpected.calls.length) {
        res.looser = true;
        res.categories.push("silent_dropped_calls");
      } else {
        res.looser = true;
        res.categories.push("finish_call_diff");
      }
    } else if (normalizedExpected.text !== normalizedActual.text) {
      res.looser = true;
      res.categories.push("finish_text_diff");
    } else {
      res.categories.push(`finish_other:${res.diffs.join(",")}`);
    }
    return res;
  }
  const keys = ["text_delta", "calls", "finish_reason", "usage", "done"];
  const exp = {};
  const act = {};
  for (const k of keys) {
    exp[k] = expected[k];
    act[k] = actual[k];
  }
  const normalizedExpected = { ...exp, calls: normalizeCalls(exp.calls) };
  const normalizedActual = { ...act, calls: normalizeCalls(act.calls) };
  if (deepEqual(normalizedExpected, normalizedActual)) return res;
  res.diffs.push(...diffFields(normalizedExpected, normalizedActual));
  if (!deepEqual(normalizedExpected.calls, normalizedActual.calls)) {
    res.looser = true;
    res.categories.push("push_call_diff");
  } else if (normalizedExpected.text_delta !== normalizedActual.text_delta) {
    res.looser = true;
    res.categories.push("push_text_diff");
  } else {
    res.categories.push(`push_other:${res.diffs.join(",")}`);
  }
  return res;
}

function classifyGuard(expected, actual) {
  const res = { looser: false, stricter: false, labelDiff: false, known: [], categories: [], diffs: [] };
  const eb = expected.blocked === true;
  const ab = actual.blocked === true;
  if (eb && !ab) {
    res.looser = true;
    res.categories.push("guard_missed_block");
    res.diffs.push(`reason expected ${expected.reason}`);
  } else if (!eb && ab) {
    res.stricter = true;
    res.categories.push("guard_extra_block");
  } else if (eb && ab) {
    if (expected.reason !== actual.reason) {
      res.labelDiff = true;
      res.categories.push("guard_reason_diff");
      res.diffs.push(`reason ${expected.reason} != ${actual.reason}`);
    }
  }
  return res;
}

const results = {
  meta: {
    corpusTotal: entries.length,
    corpusMeta: corpus.meta,
    oracleHead: corpus.meta.oracleHead,
  },
  totals: {
    identical: 0,
    stricter: 0,
    labelDiff: 0,
    looser: 0,
    otherDiff: 0,
  },
  byKind: {},
  known: {},
  categoryCounts: {},
  looserCases: [],
  otherCases: [],
  strictExamples: {},
};

const perEntry = [];
for (let ei = 0; ei < entries.length; ei++) {
  const e = entries[ei];
  const jobs = jobsByEntry.get(ei) || [];
  const stepClasses = [];
  let entryLooser = false;
  let entryOther = false;
  let entryStricter = false;
  let entryLabel = false;
  let issues = [];
  for (const job of jobs) {
    const actual = responseById.get(job.id);
    if (job.type === "ok") {
      if (!actual || actual.ok !== true) {
        issues.push({ op: requests.find((r) => r.id === job.id)?.op, expected: "ok", actual });
        entryStricter = true;
      }
      continue;
    }
    if (job.type === "done") {
      if (!actual || actual.ok !== true) {
        const cls = { looser: false, stricter: true, labelDiff: false, known: ["batch_invalidation"].filter(() => actual?.error?.code === "invalid_step_index"), categories: [`done_error:${actual?.error?.code}`], diffs: [] };
        stepClasses.push(cls);
        entryStricter = true;
        issues.push({ op: "planner_done", actual });
      }
      continue;
    }
    if (job.type === "plan") {
      const cls = classifyPlannerResponse(job.expected, actual, {
        access: job.access,
        name: job.name,
        call: job.call,
      });
      if (job.threw && actual?.ok) cls.known.push("unstringifiable_target_hardening");
      stepClasses.push(cls);
      if (cls.looser || cls.categories.length) {
        issues.push({
          op: "planner_plan",
          call: job.call,
          expected: job.threw ? { oracleThrew: job.threw } : job.expected,
          actual: actual?.ok ? actual.step : actual,
          cls,
        });
      }
      continue;
    }
    if (job.type === "unpack") {
      const cls = classifyUnpack(job.expected, actual);
      stepClasses.push(cls);
      if (cls.looser || cls.stricter || cls.categories.length) issues.push({ op: "unpack_push", expected: job.expected, actual, cls });
      continue;
    }
    if (job.type === "sse_push" || job.type === "sse_finish") {
      const cls = classifySse(job.expected, actual, job.type === "sse_finish");
      stepClasses.push(cls);
      if (cls.looser || cls.stricter || cls.categories.length) issues.push({ op: job.type, expected: job.expected, actual, cls });
      continue;
    }
    if (job.type === "guard") {
      const expected = expectedByRequestId.get(job.id);
      const cls = classifyGuard(expected, actual);
      stepClasses.push(cls);
      if (cls.looser || cls.stricter || cls.categories.length) issues.push({ op: "guard", expected, actual, cls });
      continue;
    }
  }
  const combo = combineSeq(stepClasses);
  // For guard/unpack/sse, "stricter" includes protocol hardening; classify as stricter-Blood.
  const klass = combo.klass;
  if (klass === "lockerer-Blood") results.totals.looser++;
  else if (klass === "strikter-Blood") results.totals.stricter++;
  else if (klass === "gleich-aber-Labeldifferenz") results.totals.labelDiff++;
  else results.totals.identical++;
  if (!results.byKind[e.kind]) results.byKind[e.kind] = { identical: 0, stricter: 0, labelDiff: 0, looser: 0 };
  if (klass === "lockerer-Blood") results.byKind[e.kind].looser++;
  else if (klass === "strikter-Blood") results.byKind[e.kind].stricter++;
  else if (klass === "gleich-aber-Labeldifferenz") results.byKind[e.kind].labelDiff++;
  else results.byKind[e.kind].identical++;
  for (const k of combo.known) results.known[k] = (results.known[k] || 0) + 1;
  for (const c of combo.categories) results.categoryCounts[c] = (results.categoryCounts[c] || 0) + 1;
  if (klass === "lockerer-Blood") {
    if (results.looserCases.length < 25) {
      const ops = jobs.map((j) => requests.find((r) => r.id === j.id));
      results.looserCases.push({ id: e.id, kind: e.kind, source: e.source, ops, issues, combo });
    }
  } else if (klass === "gleich-aber-Labeldifferenz" || combo.categories.some((c) => !c.startsWith("blood_error")) && klass === "strikter-Blood" && !combo.known.length) {
    if (results.otherCases.length < 30) {
      const ops = jobs.map((j) => requests.find((r) => r.id === j.id));
      results.otherCases.push({ id: e.id, kind: e.kind, source: e.source, ops, issues, combo });
    }
  }
  if (klass !== "identisch" && !results.strictExamples[klass === "lockerer-Blood" ? "looser" : klass]) {
    results.strictExamples[klass === "lockerer-Blood" ? "looser" : klass] = {
      id: e.id,
      kind: e.kind,
      source: e.source,
      ops: jobs.map((j) => requests.find((r) => r.id === j.id)),
      issues: issues.slice(0, 3),
      combo,
    };
  }
  perEntry.push({ id: e.id, kind: e.kind, klass, known: combo.known, categories: combo.categories });
}

results.perEntry = perEntry;
writeFileSync(`${ROOT}/harness/replay_results.json`, JSON.stringify(results, null, 2));
console.log(
  JSON.stringify(
    {
      corpusTotal: results.meta.corpusTotal,
      totals: results.totals,
      byKind: results.byKind,
      known: results.known,
      categoryCounts: results.categoryCounts,
      looserCases: results.looserCases.length,
      otherCases: results.otherCases.length,
    },
    null,
    2
  )
);

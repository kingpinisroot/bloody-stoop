// Verifies the six adjudicated Gate-2 deviations explicitly, plus minimal
// reproductions for new Gate-3 findings and adjudication-adjacent cascades.
import { writeFileSync } from "node:fs";
import {
  ROOT,
  runBlood,
  OraclePlannerRef,
  classifyPlannerResponse,
  combineSeq,
  deepEqual,
} from "./lib.mjs";

const SHOT = { width: 1920, height: 1080, image_width: 1920, image_height: 1080 };
const HOME = "/home/leon";

function runPlannerCase(id, ops) {
  const ref = new OraclePlannerRef("safe", HOME);
  const reqs = [];
  const metas = [];
  let currentAccess = "safe";
  let doneCount = 0;
  let stepById = new Map();
  for (const op of ops) {
    if (op.op === "init") {
      currentAccess = op.access;
      ref.init(op.access);
      doneCount = 0;
      stepById = new Map();
      reqs.push({ v: 1, id: `${id}-${reqs.length}`, op: "planner_init", access: op.access, home: HOME, grid: null, shot: SHOT });
      metas.push({ type: "ok" });
    } else if (op.op === "begin") {
      ref.begin();
      doneCount = 0;
      stepById = new Map();
      reqs.push({ v: 1, id: `${id}-${reqs.length}`, op: "planner_begin" });
      metas.push({ type: "ok" });
    } else if (op.op === "sync") {
      ref.sync(op.held);
      reqs.push({ v: 1, id: `${id}-${reqs.length}`, op: "planner_sync", held: op.held });
      metas.push({ type: "ok" });
    } else if (op.op === "guard_check_text") {
      reqs.push({ v: 1, id: `${id}-${reqs.length}`, op: "guard_check_text", text: op.text });
      metas.push({ type: "guard_text" });
    } else if (op.op === "plan") {
      const r = ref.plan(op.call, false, null, null);
      stepById.set(r.index, r);
      reqs.push({ v: 1, id: `${id}-${reqs.length}`, op: "planner_plan", call: op.call, apply_pixels: false });
      metas.push({ type: "plan", expected: r.norm, threw: r.threw, access: currentAccess, name: op.call.name, call: op.call });
    } else if (op.op === "done") {
      if (op.step_index !== doneCount + 1) continue;
      const r = stepById.get(op.step_index);
      if (!r || (r.norm && r.norm.error !== undefined)) continue;
      ref.done(r);
      doneCount++;
      reqs.push({ v: 1, id: `${id}-${reqs.length}`, op: "planner_done", step_index: op.step_index });
      metas.push({ type: "done" });
    }
  }
  const responses = runBlood(reqs);
  const stepClasses = [];
  const comparisons = [];
  for (let i = 0; i < reqs.length; i++) {
    const req = reqs[i];
    const meta = metas[i];
    const actual = responses[i];
    if (meta.type === "ok" || meta.type === "done" || meta.type === "guard_text") {
      comparisons.push({ op: req.op, req, actualOk: actual.ok === true, ...(actual.ok === false ? { error: actual.error } : {}) });
      if (actual.ok !== true) {
        stepClasses.push({ looser: false, stricter: true, labelDiff: false, known: req.op === "planner_done" ? ["batch_invalidation"] : [], categories: [], diffs: [] });
      }
      continue;
    }
    const cls = classifyPlannerResponse(meta.expected, actual, { access: meta.access, name: meta.name, call: meta.call });
    if (meta.threw && actual.ok) cls.known.push("unstringifiable_target_hardening");
    stepClasses.push(cls);
    const oracleStep = meta.threw ? { oracleThrew: meta.threw } : meta.expected;
    const bloodStep = actual.ok ? actual.step : actual;
    const diffs = [];
    if (oracleStep && bloodStep && oracleStep.step_index !== undefined && bloodStep.step !== undefined) {
      // captured by classifier
    }
    comparisons.push({ op: req.op, call: meta.call, oracle: oracleStep, blood: bloodStep, cls });
  }
  const combo = combineSeq(stepClasses);
  return { id, ops, reqs, comparisons, klass: combo.klass, known: combo.known, categories: combo.categories };
}

const cases = [];

// 1. Enter-/Submit lock while refusing (AGENTS §3.1).
cases.push(
  runPlannerCase("known-refusing-enter-lock", [
    { op: "init", access: "safe" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "click", args: { target: "Feld", x: 1, y: 2, critical: false } } },
    { op: "plan", call: { id: "2", name: "type", args: { target: "Suche", text: "a", critical: false } } },
    { op: "plan", call: { id: "3", name: "key", args: { keys: "Enter", critical: false } } },
  ])
);

// 2. Target-matrix hardening for un-focused empty/non-string type targets.
cases.push(
  runPlannerCase("known-target-matrix", [
    { op: "init", access: "safe" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "type", args: { target: false, text: "a", critical: false } } },
  ]),
  runPlannerCase("known-target-matrix-null", [
    { op: "init", access: "safe" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "type", args: { target: null, text: "a", critical: false } } },
  ]),
  runPlannerCase("known-unstringifiable-target", [
    { op: "init", access: "safe" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "click", args: { target: { toString: 0 }, x: 1, y: 1, critical: false } } },
  ])
);

// 3. Terminal paste approval in full access.
cases.push(
  runPlannerCase("known-terminal-paste-full", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "click", args: { target: "Terminal", x: 1, y: 1, kind: "middle", critical: false } } },
    { op: "plan", call: { id: "2", name: "key", args: { keys: "Enter", critical: false } } },
  ])
);

// 4. Guard pre-check over open planned steps.
cases.push(
  runPlannerCase("known-guard-precheck-open-plans", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "type", args: { target: "T", x: 1, y: 1, text: "rm -rf ", terminal: true, critical: false } } },
    { op: "done", step_index: 1 },
    { op: "plan", call: { id: "2", name: "key", args: { keys: "Enter", critical: false } } },
    // Enter is still open (not done); planned "/" is blocked against the
    // uncommitted guard line even though the sequential guard would clear it.
    { op: "plan", call: { id: "3", name: "type", args: { target: "T", x: 1, y: 1, text: "/", terminal: true, critical: false } } },
  ])
);

// 5. Unverifiable clipboard paste shortcuts -> HIDDEN block.
cases.push(
  runPlannerCase("known-clipboard-paste-hidden", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "key", args: { keys: "ctrl+v", critical: false } } },
  ]),
  runPlannerCase("known-clipboard-insert-hidden", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "key", args: { keys: "shift+Insert", critical: false } } },
  ])
);

// 6. Batch invalidation after external guard/sync change.
cases.push(
  runPlannerCase("known-batch-invalidation-guard", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "wait", args: { seconds: 1, critical: false } } },
    { op: "guard_check_text", text: "echo changed" },
    { op: "done", step_index: 1 },
  ]),
  runPlannerCase("known-batch-invalidation-sync", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "wait", args: { seconds: 1, critical: false } } },
    { op: "sync", held: ["ctrl"] },
    { op: "done", step_index: 1 },
  ])
);

// New Gate-3 finding: wait seconds non-finite sentinel Infinity.
cases.push(
  runPlannerCase("finding-wait-seconds-infinity", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "wait", args: { seconds: { $nonfinite: "Infinity" }, critical: false } } },
  ])
);

// Adjudication-adjacent cascades (multi-step, same reply) including a blocked
// HIDDEN hold and release/held projection without a following sync.
cases.push(
  runPlannerCase("cascade-hidden-hold-then-type", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "hold", args: { target: "Folder", keys: "ctrl+shift+u", critical: false } } },
    { op: "plan", call: { id: "2", name: "type", args: { target: "Feld", x: 1, y: 1, text: "a", critical: false } } },
  ]),
  runPlannerCase("cascade-release-done-no-sync", [
    { op: "init", access: "full" },
    { op: "sync", held: ["left button"] },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "release", args: { target: "Suchfeld", x: 900, y: 123, kind: "left", critical: false } } },
    { op: "done", step_index: 1 },
    { op: "begin" },
    { op: "plan", call: { id: "2", name: "type", args: { target: "Feld", text: "a", critical: false } } },
  ]),
  // Stricter-other 1: invalid / non-chord key names rejected by Blood.
  runPlannerCase("stricter-invalid-chord", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "key", args: { keys: "F13", critical: false } } },
  ]),
  // Stricter-other 2: unstringifiable to_target on an action that ignores it.
  runPlannerCase("stricter-unstringifiable-to-target-hold", [
    { op: "init", access: "full" },
    { op: "begin" },
    { op: "plan", call: { id: "1", name: "hold", args: { target: "T", to_target: { toString: "x" }, keys: "Tab", critical: false } } },
  ])
);

const out = {
  generatedAt: new Date().toISOString(),
  cases: cases.map((c) => ({
    id: c.id,
    klass: c.klass,
    known: c.known,
    categories: c.categories,
    ops: c.ops,
    comparisons: c.comparisons,
  })),
};
writeFileSync(`${ROOT}/harness/known_results.json`, JSON.stringify(out, null, 2));
for (const c of out.cases) {
  const last = c.comparisons.filter((x) => x.op === "planner_plan").at(-1);
  console.log(
    JSON.stringify({
      id: c.id,
      klass: c.klass,
      known: c.known,
      categories: c.categories,
      oracle: last?.oracle?.error ?? last?.oracle?.label ?? last?.oracle,
      blood: last?.blood?.error ?? last?.blood?.label ?? last?.blood,
      hard_guard_blocked: last?.blood?.hard_guard_blocked,
      hard_guard_reason: last?.blood?.hard_guard_reason,
    })
  );
}

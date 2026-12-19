"use strict";
const fs = require("fs");
const path = require("path");

const root = path.resolve(__dirname, "..");
require(path.join(root, "Akilli_Rota_Sistemi_HTML", "generated_data.js"));
const RA = require(path.join(root, "Akilli_Rota_Sistemi_HTML", "algorithms.js"));

const mapData = globalThis.ANKARA_MAP_DATA;
const refRows = JSON.parse(fs.readFileSync(path.join(root, "build", "c_ankara_ref.json"), "utf8"));

let passed = 0;
let failed = 0;
function check(cond, msg) {
    if (cond) passed++;
    else { failed++; console.error("FAIL:", msg); }
}
function approxEq(a, b, eps = 1e-8) {
    if (!Number.isFinite(a) || !Number.isFinite(b)) return false;
    const d = Math.abs(a - b);
    const s = Math.max(Math.abs(a), Math.abs(b));
    return d <= eps || d <= eps * s;
}

const algos = ["array", "lazy", "indexed", "bidirectional"];
const { adj, rev } = RA.buildAdjacencyFromEdges(mapData.nodes.length, mapData.edges, false);

// 1. 35 x 35 x 3 x 4 = 14,700 C-JS cross-validation comparisons
let cjsChecks = 0;
for (const row of refRows) {
    for (const algo of algos) {
        cjsChecks++;
        const r = RA.runAlgorithm(algo, mapData.nodes.length, adj, rev, row.s, row.t, row.m, mapData.modeCoefficients, false);
        const ok = r.found === (row.ok === 1) &&
            r.path[0] === row.s &&
            r.path[r.path.length - 1] === row.t &&
            approxEq(r.totalCost, row.c, 1e-8) &&
            approxEq(r.totalDistance, row.d, 1e-8) &&
            approxEq(r.estimatedTime, row.tm, 1e-8) &&
            approxEq(r.totalFuel, row.fl, 1e-8);
        if (!ok) {
            failed++;
            console.error(`C-JS MISMATCH: algo=${algo} mode=${row.m} ${row.s}->${row.t} c=${row.c} js=${r.totalCost}`);
        } else {
            passed++;
        }
    }
}

// 2. Parallel edges (cheaper edge deeper in list)
{
    const edges = [
        { source: 0, target: 1, distance: 1.0, averageSpeed: 100.0, trafficDensity: 0.0, roadWork: 0, accidentRisk: 0.0, fuelConsumption: 5.0 },
        { source: 0, target: 1, distance: 10.0, averageSpeed: 20.0, trafficDensity: 0.9, roadWork: 1, accidentRisk: 0.8, fuelConsumption: 15.0 }
    ];
    const g = RA.buildAdjacencyFromEdges(2, edges, false);
    for (const algo of algos) {
        const r = RA.runAlgorithm(algo, 2, g.adj, g.rev, 0, 1, "FASTEST", mapData.modeCoefficients, false);
        check(r.found && approxEq(r.totalCost, 5.05) && approxEq(r.totalDistance, 1.0) && approxEq(r.totalFuel, 0.05), `parallel ${algo}`);
    }
}

// 3. Directed graph asymmetry + disconnected + same node + zero-cost
{
    const edges = [
        { source: 0, target: 1, distance: 0.0, averageSpeed: 60.0, trafficDensity: 0.0, roadWork: 0, accidentRisk: 0.0, fuelConsumption: 0.0 },
        { source: 1, target: 2, distance: 3.0, averageSpeed: 60.0, trafficDensity: 0.0, roadWork: 0, accidentRisk: 0.0, fuelConsumption: 5.0 }
    ];
    const g = RA.buildAdjacencyFromEdges(4, edges, true);
    for (const algo of algos) {
        const rFwd = RA.runAlgorithm(algo, 4, g.adj, g.rev, 0, 2, "FASTEST", mapData.modeCoefficients, false);
        const rRev = RA.runAlgorithm(algo, 4, g.adj, g.rev, 2, 0, "FASTEST", mapData.modeCoefficients, false);
        const rDis = RA.runAlgorithm(algo, 4, g.adj, g.rev, 0, 3, "FASTEST", mapData.modeCoefficients, false);
        const rSame = RA.runAlgorithm(algo, 4, g.adj, g.rev, 1, 1, "SAFEST", mapData.modeCoefficients, false);
        check(rFwd.found && rFwd.path.length === 3, `directed fwd ${algo}`);
        check(!rRev.found, `directed rev unreachable ${algo}`);
        check(!rDis.found, `disconnected ${algo}`);
        check(rSame.found && rSame.path.length === 1 && rSame.totalCost === 0, `same node ${algo}`);
    }
}

// 4. Bidirectional first-meeting node is NOT optimal (0-1-4 = 40 vs 0-2-3-4 = 36)
{
    const edges = [
        { source: 0, target: 1, distance: 2.0, averageSpeed: 60.0, trafficDensity: 0.0, roadWork: 1, accidentRisk: 0.0, fuelConsumption: 0.0 },
        { source: 1, target: 4, distance: 2.0, averageSpeed: 60.0, trafficDensity: 0.0, roadWork: 1, accidentRisk: 0.0, fuelConsumption: 0.0 },
        { source: 0, target: 2, distance: 1.5, averageSpeed: 60.0, trafficDensity: 0.0, roadWork: 0, accidentRisk: 0.0, fuelConsumption: 0.0 },
        { source: 2, target: 3, distance: 1.5, averageSpeed: 60.0, trafficDensity: 0.0, roadWork: 0, accidentRisk: 0.0, fuelConsumption: 0.0 },
        { source: 3, target: 4, distance: 1.5, averageSpeed: 60.0, trafficDensity: 0.0, roadWork: 0, accidentRisk: 0.0, fuelConsumption: 0.0 }
    ];
    const g = RA.buildAdjacencyFromEdges(5, edges, false);
    const rb = RA.runAlgorithm("bidirectional", 5, g.adj, g.rev, 0, 4, "FASTEST", mapData.modeCoefficients, true);
    check(rb.found && approxEq(rb.totalCost, 36.0) && rb.path.join("-") === "0-2-3-4", "bidirectional suboptimal first meet avoided");
}

// 5. IndexedMinHeap invariants
{
    const h = new RA.IndexedMinHeap(10);
    h.insert(0, 10);
    h.insert(1, 5);
    h.insert(2, 8);
    check(h.validateInvariants(), "iheap invariants after insert");
    check(h.insert(0, 1) === false, "iheap reject duplicate");
    check(h.decreaseKey(0, 2) === true && h.peek().vertex === 0 && h.validateInvariants(), "iheap decrease-key");
    let prev = -1;
    while (!h.isEmpty()) {
        const n = h.pop();
        check(n.distance >= prev && h.validateInvariants(), "iheap pop order + invariant");
        prev = n.distance;
    }
}

console.log(`C-JS Cross-Validation: comparisons=${cjsChecks}, passed=${passed}, failed=${failed}`);
process.exit(failed === 0 ? 0 : 1);

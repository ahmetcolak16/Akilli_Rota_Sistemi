// Dört gerçek Dijkstra uygulaması (Tarayıcı + Node.js ortak modülü)
// 1. Dizi Tabanlı Dijkstra (doğrusal tarama)
// 2. Min-Heap Dijkstra (gerçek binary Min-Heap, lazy deletion)
// 3. Indexed Min-Heap Dijkstra (position[] + O(log V) decrease-key, <= V aktif kayıt)
// 4. Çift Yönlü Dijkstra (ileri/geri ayrı arama, min(Qf) + min(Qb) >= mu durdurma koşulu)
(function (root, factory) {
    if (typeof module === "object" && module.exports) {
        module.exports = factory();
    } else {
        root.RouteAlgorithms = factory();
    }
})(typeof window !== "undefined" ? window : globalThis, function () {
    "use strict";

    const DEFAULT_COEFFS = {
        FASTEST:    { timeCoefficient: 8.0, trafficCoefficient: 3.0, roadWorkPenalty: 4.0,  accidentCoefficient: 1.0,  fuelCoefficient: 5.0 },
        ECONOMICAL: { timeCoefficient: 1.0, trafficCoefficient: 0.5, roadWorkPenalty: 1.0,  accidentCoefficient: 0.3,  fuelCoefficient: 100.0 },
        SAFEST:     { timeCoefficient: 1.0, trafficCoefficient: 0.5, roadWorkPenalty: 25.0, accidentCoefficient: 35.0, fuelCoefficient: 1.0 }
    };

    const ALGORITHM_META = {
        array: {
            id: "array",
            name: "Dizi Tabanlı Dijkstra",
            shortName: "Dizi",
            description: "Basit yapı, küçük graflarda uygun."
        },
        lazy: {
            id: "lazy",
            name: "Min-Heap Dijkstra",
            shortName: "Lazy Heap",
            description: "Hızlı minimum erişimi, tekrarlı kayıtlar."
        },
        indexed: {
            id: "indexed",
            name: "Indexed Min-Heap Dijkstra",
            shortName: "Indexed Heap",
            description: "Decrease-key ve sınırlı heap boyutu."
        },
        bidirectional: {
            id: "bidirectional",
            name: "Çift Yönlü Dijkstra",
            shortName: "Bidirectional",
            description: "İki yönden arama, uygun graflarda daha az keşif."
        }
    };

    function isValidEdge(edge) {
        return !!edge &&
            Number.isFinite(edge.distance) && edge.distance >= 0 &&
            Number.isFinite(edge.averageSpeed) && edge.averageSpeed > 0 &&
            Number.isFinite(edge.trafficDensity) && edge.trafficDensity >= 0 && edge.trafficDensity <= 1 &&
            (edge.roadWork === 0 || edge.roadWork === 1) &&
            Number.isFinite(edge.accidentRisk) && edge.accidentRisk >= 0 && edge.accidentRisk <= 1 &&
            Number.isFinite(edge.fuelConsumption) && edge.fuelConsumption >= 0;
    }

    function computeEdgeCost(edge, mode, coeffsMap) {
        const table = coeffsMap || DEFAULT_COEFFS;
        const c = table[mode];
        if (!c || !isValidEdge(edge)) return Number.POSITIVE_INFINITY;
        const baseTime = (edge.distance / edge.averageSpeed) * 60.0;
        const trafficPenalty = baseTime * edge.trafficDensity * c.trafficCoefficient;
        const workPenalty = edge.roadWork ? c.roadWorkPenalty : 0.0;
        const accidentPenalty = edge.accidentRisk * c.accidentCoefficient;
        const fuelAmount = (edge.distance * edge.fuelConsumption) / 100.0;
        const fuelPenalty = fuelAmount * c.fuelCoefficient;
        const totalCost = (baseTime * c.timeCoefficient) + trafficPenalty + workPenalty + accidentPenalty + fuelPenalty;
        return Number.isFinite(totalCost) && totalCost >= 0 ? totalCost : Number.POSITIVE_INFINITY;
    }

    function buildAdjacencyFromEdges(nodeCount, edges, directed) {
        const adj = Array.from({ length: nodeCount }, () => []);
        const rev = Array.from({ length: nodeCount }, () => []);
        edges.forEach((e, idx) => {
            const fwd = { ...e, id: e.id !== undefined ? e.id : idx, from: e.source, to: e.target };
            adj[e.source].push(fwd);
            rev[e.target].push({ ...e, id: fwd.id, from: e.source, to: e.target, revFrom: e.target, revTo: e.source });
            if (!directed) {
                const bwd = { ...e, id: fwd.id, from: e.target, to: e.source };
                adj[e.target].push(bwd);
                rev[e.source].push({ ...e, id: fwd.id, from: e.target, to: e.source, revFrom: e.source, revTo: e.target });
            }
        });
        return { adj, rev };
    }

    /* Gerçek Binary Min-Heap (Lazy deletion için tekrarlı kayıtlara izin verir) */
    class BinaryMinHeap {
        constructor() { this.items = []; }
        get size() { return this.items.length; }
        isEmpty() { return this.items.length === 0; }
        peek() { return this.items.length > 0 ? this.items[0] : null; }
        push(vertex, distance) {
            this.items.push({ vertex, distance });
            this._siftUp(this.items.length - 1);
        }
        pop() {
            if (this.items.length === 0) return null;
            const min = this.items[0];
            const last = this.items.pop();
            if (this.items.length > 0) {
                this.items[0] = last;
                this._siftDown(0);
            }
            return min;
        }
        _siftUp(idx) {
            while (idx > 0) {
                const p = (idx - 1) >> 1;
                if (this.items[p].distance > this.items[idx].distance) {
                    const tmp = this.items[p];
                    this.items[p] = this.items[idx];
                    this.items[idx] = tmp;
                    idx = p;
                } else break;
            }
        }
        _siftDown(idx) {
            const n = this.items.length;
            while (true) {
                let s = idx;
                const l = (idx << 1) + 1;
                const r = l + 1;
                if (l < n && this.items[l].distance < this.items[s].distance) s = l;
                if (r < n && this.items[r].distance < this.items[s].distance) s = r;
                if (s !== idx) {
                    const tmp = this.items[s];
                    this.items[s] = this.items[idx];
                    this.items[idx] = tmp;
                    idx = s;
                } else break;
            }
        }
    }

    /* Gerçek Indexed Min-Heap (position[] + O(log V) decrease-key) */
    class IndexedMinHeap {
        constructor(capacity) {
            this.capacity = capacity;
            this.nodes = [];
            this.position = new Int32Array(capacity).fill(-1);
        }
        get size() { return this.nodes.length; }
        isEmpty() { return this.nodes.length === 0; }
        contains(v) { return v >= 0 && v < this.capacity && this.position[v] !== -1; }
        peek() { return this.nodes.length > 0 ? this.nodes[0] : null; }
        insert(v, distance) {
            if (v < 0 || v >= this.capacity || this.position[v] !== -1 || !Number.isFinite(distance)) return false;
            const idx = this.nodes.length;
            this.nodes.push({ vertex: v, distance });
            this.position[v] = idx;
            this._siftUp(idx);
            return true;
        }
        decreaseKey(v, newDist) {
            if (!this.contains(v) || !Number.isFinite(newDist)) return false;
            const idx = this.position[v];
            if (newDist >= this.nodes[idx].distance) return false;
            this.nodes[idx].distance = newDist;
            this._siftUp(idx);
            return true;
        }
        pushOrDecrease(v, newDist) {
            if (!this.contains(v)) return this.insert(v, newDist) ? 1 : 0;
            return this.decreaseKey(v, newDist) ? 2 : 0;
        }
        pop() {
            if (this.nodes.length === 0) return null;
            const min = this.nodes[0];
            this.position[min.vertex] = -1;
            const last = this.nodes.pop();
            if (this.nodes.length > 0) {
                this.nodes[0] = last;
                this.position[last.vertex] = 0;
                this._siftDown(0);
            }
            return min;
        }
        _swap(i, j) {
            const tmp = this.nodes[i];
            this.nodes[i] = this.nodes[j];
            this.nodes[j] = tmp;
            this.position[this.nodes[i].vertex] = i;
            this.position[this.nodes[j].vertex] = j;
        }
        _siftUp(idx) {
            while (idx > 0) {
                const p = (idx - 1) >> 1;
                if (this.nodes[p].distance > this.nodes[idx].distance) {
                    this._swap(p, idx);
                    idx = p;
                } else break;
            }
        }
        _siftDown(idx) {
            const n = this.nodes.length;
            while (true) {
                let s = idx;
                const l = (idx << 1) + 1;
                const r = l + 1;
                if (l < n && this.nodes[l].distance < this.nodes[s].distance) s = l;
                if (r < n && this.nodes[r].distance < this.nodes[s].distance) s = r;
                if (s !== idx) {
                    this._swap(s, idx);
                    idx = s;
                } else break;
            }
        }
        validateInvariants() {
            let count = 0;
            for (let v = 0; v < this.capacity; v++) {
                const pos = this.position[v];
                if (pos !== -1) {
                    if (pos < 0 || pos >= this.nodes.length || this.nodes[pos].vertex !== v) return false;
                    count++;
                }
            }
            if (count !== this.nodes.length) return false;
            for (let i = 0; i < this.nodes.length; i++) {
                const v = this.nodes[i].vertex;
                if (this.position[v] !== i) return false;
                if (i > 0 && this.nodes[(i - 1) >> 1].distance > this.nodes[i].distance) return false;
            }
            return true;
        }
    }

    function summarizeEdgeMetrics(chosenEdges, mode, coeffsMap) {
        let totalDistance = 0;
        let estimatedTime = 0;
        let totalFuel = 0;
        let totalRisk = 0;
        let roadWorkCount = 0;
        let totalCost = 0;
        for (const e of chosenEdges) {
            const bt = (e.distance / e.averageSpeed) * 60.0;
            const fa = (e.distance * e.fuelConsumption) / 100.0;
            totalDistance += e.distance;
            estimatedTime += bt;
            totalFuel += fa;
            totalRisk += e.accidentRisk;
            roadWorkCount += e.roadWork ? 1 : 0;
            totalCost += computeEdgeCost(e, mode, coeffsMap);
        }
        return { totalDistance, estimatedTime, totalFuel, totalRisk, roadWorkCount, totalCost };
    }

    function reconstructUni(start, target, prev, prevEdge, mode, coeffsMap) {
        const path = [];
        const chosenEdges = [];
        let cur = target;
        while (cur !== -1 && cur !== null) {
            path.push(cur);
            if (cur === start) break;
            if (prevEdge[cur]) chosenEdges.push(prevEdge[cur]);
            cur = prev[cur];
        }
        path.reverse();
        chosenEdges.reverse();
        return { path, chosenEdges, ...summarizeEdgeMetrics(chosenEdges, mode, coeffsMap) };
    }

    function emptyStats() {
        return {
            settledNodes: 0,
            inspectedEdges: 0,
            successfulRelaxations: 0,
            heapPushes: null,
            heapPops: null,
            stalePops: null,
            decreaseKeys: null,
            maxHeapSize: null
        };
    }

    function runArray(nodeCount, adj, start, target, mode, coeffsMap, recordSteps) {
        const dist = new Float64Array(nodeCount).fill(Infinity);
        const prev = new Int32Array(nodeCount).fill(-1);
        const prevEdge = new Array(nodeCount).fill(null);
        const settled = new Uint8Array(nodeCount);
        const stats = emptyStats();
        const trace = recordSteps ? [] : null;
        dist[start] = 0;

        for (let iter = 0; iter < nodeCount; iter++) {
            let u = -1;
            let best = Infinity;
            for (let i = 0; i < nodeCount; i++) {
                if (!settled[i] && dist[i] < best) { best = dist[i]; u = i; }
            }
            if (u === -1 || !Number.isFinite(best)) break;
            settled[u] = 1;
            stats.settledNodes++;
            if (trace) trace.push({ type: "SETTLE", dir: "fwd", node: u, edgeId: prevEdge[u] ? prevEdge[u].id : null, cost: best });
            if (u === target) break;

            for (const e of adj[u]) {
                const v = e.to;
                stats.inspectedEdges++;
                if (settled[v]) continue;
                const w = computeEdgeCost(e, mode, coeffsMap);
                if (!Number.isFinite(w)) continue;
                const nd = dist[u] + w;
                if (nd < dist[v]) {
                    dist[v] = nd;
                    prev[v] = u;
                    prevEdge[v] = e;
                    stats.successfulRelaxations++;
                    if (trace) trace.push({ type: "RELAX", dir: "fwd", from: u, node: v, edgeId: e.id, cost: nd });
                }
            }
        }

        if (!Number.isFinite(dist[target])) return { found: false, algorithm: "array", mode, stats, trace };
        const rec = reconstructUni(start, target, prev, prevEdge, mode, coeffsMap);
        return { found: true, algorithm: "array", mode, ...rec, totalCost: dist[target], stats, trace, meetNode: null };
    }

    function runLazyHeap(nodeCount, adj, start, target, mode, coeffsMap, recordSteps) {
        const dist = new Float64Array(nodeCount).fill(Infinity);
        const prev = new Int32Array(nodeCount).fill(-1);
        const prevEdge = new Array(nodeCount).fill(null);
        const settled = new Uint8Array(nodeCount);
        const heap = new BinaryMinHeap();
        const stats = { settledNodes: 0, inspectedEdges: 0, successfulRelaxations: 0, heapPushes: 1, heapPops: 0, stalePops: 0, decreaseKeys: null, maxHeapSize: 1 };
        const trace = recordSteps ? [] : null;

        dist[start] = 0;
        heap.push(start, 0);

        while (!heap.isEmpty()) {
            const cur = heap.pop();
            stats.heapPops++;
            const u = cur.vertex;
            if (settled[u] || cur.distance > dist[u]) {
                stats.stalePops++;
                continue;
            }
            settled[u] = 1;
            stats.settledNodes++;
            if (trace) trace.push({ type: "SETTLE", dir: "fwd", node: u, edgeId: prevEdge[u] ? prevEdge[u].id : null, cost: cur.distance });
            if (u === target) break;

            for (const e of adj[u]) {
                const v = e.to;
                stats.inspectedEdges++;
                if (settled[v]) continue;
                const w = computeEdgeCost(e, mode, coeffsMap);
                if (!Number.isFinite(w)) continue;
                const nd = dist[u] + w;
                if (nd < dist[v]) {
                    dist[v] = nd;
                    prev[v] = u;
                    prevEdge[v] = e;
                    stats.successfulRelaxations++;
                    heap.push(v, nd);
                    stats.heapPushes++;
                    if (heap.size > stats.maxHeapSize) stats.maxHeapSize = heap.size;
                    if (trace) trace.push({ type: "RELAX", dir: "fwd", from: u, node: v, edgeId: e.id, cost: nd });
                }
            }
        }

        if (!Number.isFinite(dist[target])) return { found: false, algorithm: "lazy", mode, stats, trace };
        const rec = reconstructUni(start, target, prev, prevEdge, mode, coeffsMap);
        return { found: true, algorithm: "lazy", mode, ...rec, totalCost: dist[target], stats, trace, meetNode: null };
    }

    function runIndexedHeap(nodeCount, adj, start, target, mode, coeffsMap, recordSteps) {
        const dist = new Float64Array(nodeCount).fill(Infinity);
        const prev = new Int32Array(nodeCount).fill(-1);
        const prevEdge = new Array(nodeCount).fill(null);
        const settled = new Uint8Array(nodeCount);
        const heap = new IndexedMinHeap(nodeCount);
        const stats = { settledNodes: 0, inspectedEdges: 0, successfulRelaxations: 0, heapPushes: 1, heapPops: 0, stalePops: null, decreaseKeys: 0, maxHeapSize: 1 };
        const trace = recordSteps ? [] : null;

        dist[start] = 0;
        heap.insert(start, 0);

        while (!heap.isEmpty()) {
            const cur = heap.pop();
            stats.heapPops++;
            const u = cur.vertex;
            if (settled[u]) continue;
            settled[u] = 1;
            stats.settledNodes++;
            if (trace) trace.push({ type: "SETTLE", dir: "fwd", node: u, edgeId: prevEdge[u] ? prevEdge[u].id : null, cost: cur.distance });
            if (u === target) break;

            for (const e of adj[u]) {
                const v = e.to;
                stats.inspectedEdges++;
                if (settled[v]) continue;
                const w = computeEdgeCost(e, mode, coeffsMap);
                if (!Number.isFinite(w)) continue;
                const nd = dist[u] + w;
                if (nd < dist[v]) {
                    dist[v] = nd;
                    prev[v] = u;
                    prevEdge[v] = e;
                    stats.successfulRelaxations++;
                    const op = heap.pushOrDecrease(v, nd);
                    if (op === 1) {
                        stats.heapPushes++;
                        if (heap.size > stats.maxHeapSize) stats.maxHeapSize = heap.size;
                    } else if (op === 2) {
                        stats.decreaseKeys++;
                    }
                    if (trace) trace.push({ type: "RELAX", dir: "fwd", from: u, node: v, edgeId: e.id, cost: nd });
                }
            }
        }

        if (!Number.isFinite(dist[target])) return { found: false, algorithm: "indexed", mode, stats, trace };
        const rec = reconstructUni(start, target, prev, prevEdge, mode, coeffsMap);
        return { found: true, algorithm: "indexed", mode, ...rec, totalCost: dist[target], stats, trace, meetNode: null };
    }

    function runBidirectional(nodeCount, adj, rev, start, target, mode, coeffsMap, recordSteps) {
        const stats = { settledNodes: 0, inspectedEdges: 0, successfulRelaxations: 0, heapPushes: 0, heapPops: 0, stalePops: null, decreaseKeys: 0, maxHeapSize: 0 };
        const trace = recordSteps ? [] : null;

        if (start === target) {
            stats.settledNodes = 1;
            if (trace) trace.push({ type: "SETTLE", dir: "fwd", node: start, edgeId: null, cost: 0 });
            return {
                found: true, algorithm: "bidirectional", mode,
                path: [start], chosenEdges: [], totalCost: 0,
                totalDistance: 0, estimatedTime: 0, totalFuel: 0, totalRisk: 0, roadWorkCount: 0,
                stats, trace, meetNode: start
            };
        }

        const distF = new Float64Array(nodeCount).fill(Infinity);
        const distB = new Float64Array(nodeCount).fill(Infinity);
        const prevF = new Int32Array(nodeCount).fill(-1);
        const prevB = new Int32Array(nodeCount).fill(-1);
        const prevEdgeF = new Array(nodeCount).fill(null);
        const prevEdgeB = new Array(nodeCount).fill(null);
        const settledF = new Uint8Array(nodeCount);
        const settledB = new Uint8Array(nodeCount);
        const heapF = new IndexedMinHeap(nodeCount);
        const heapB = new IndexedMinHeap(nodeCount);

        distF[start] = 0;
        distB[target] = 0;
        heapF.insert(start, 0);
        heapB.insert(target, 0);
        stats.heapPushes = 2;
        stats.maxHeapSize = 2;

        let mu = Infinity;
        let meetNode = -1;

        while (!heapF.isEmpty() && !heapB.isEmpty()) {
            const minF = heapF.peek().distance;
            const minB = heapB.peek().distance;
            // Matematiksel olarak doğru durdurma koşulu: min(Qf) + min(Qb) >= mu
            if (Number.isFinite(mu) && minF + minB >= mu) break;

            if (minF <= minB) {
                const cur = heapF.pop();
                stats.heapPops++;
                const u = cur.vertex;
                if (settledF[u]) continue;
                settledF[u] = 1;
                stats.settledNodes++;
                if (trace) trace.push({ type: "SETTLE", dir: "fwd", node: u, edgeId: prevEdgeF[u] ? prevEdgeF[u].id : null, cost: cur.distance });
                if (Number.isFinite(distB[u]) && distF[u] + distB[u] < mu) {
                    mu = distF[u] + distB[u];
                    meetNode = u;
                    if (trace) trace.push({ type: "MEET", dir: "both", node: u, edgeId: null, cost: mu });
                }

                for (const e of adj[u]) {
                    const v = e.to;
                    stats.inspectedEdges++;
                    if (settledF[v]) continue;
                    const w = computeEdgeCost(e, mode, coeffsMap);
                    if (!Number.isFinite(w)) continue;
                    const nd = distF[u] + w;
                    if (nd < distF[v]) {
                        distF[v] = nd;
                        prevF[v] = u;
                        prevEdgeF[v] = e;
                        stats.successfulRelaxations++;
                        const op = heapF.pushOrDecrease(v, nd);
                        if (op === 1) {
                            stats.heapPushes++;
                            if (heapF.size + heapB.size > stats.maxHeapSize) stats.maxHeapSize = heapF.size + heapB.size;
                        } else if (op === 2) stats.decreaseKeys++;
                        if (trace) trace.push({ type: "RELAX", dir: "fwd", from: u, node: v, edgeId: e.id, cost: nd });
                        if (Number.isFinite(distB[v]) && nd + distB[v] < mu) {
                            mu = nd + distB[v];
                            meetNode = v;
                            if (trace) trace.push({ type: "MEET", dir: "both", node: v, edgeId: null, cost: mu });
                        }
                    }
                }
            } else {
                const cur = heapB.pop();
                stats.heapPops++;
                const v = cur.vertex;
                if (settledB[v]) continue;
                settledB[v] = 1;
                stats.settledNodes++;
                if (trace) trace.push({ type: "SETTLE", dir: "bwd", node: v, edgeId: prevEdgeB[v] ? prevEdgeB[v].id : null, cost: cur.distance });
                if (Number.isFinite(distF[v]) && distF[v] + distB[v] < mu) {
                    mu = distF[v] + distB[v];
                    meetNode = v;
                    if (trace) trace.push({ type: "MEET", dir: "both", node: v, edgeId: null, cost: mu });
                }

                for (const e of rev[v]) {
                    const u = e.revTo; // Orijinal kenar: u -> v
                    stats.inspectedEdges++;
                    if (settledB[u]) continue;
                    const w = computeEdgeCost(e, mode, coeffsMap);
                    if (!Number.isFinite(w)) continue;
                    const nd = distB[v] + w;
                    if (nd < distB[u]) {
                        distB[u] = nd;
                        prevB[u] = v;
                        prevEdgeB[u] = e;
                        stats.successfulRelaxations++;
                        const op = heapB.pushOrDecrease(u, nd);
                        if (op === 1) {
                            stats.heapPushes++;
                            if (heapF.size + heapB.size > stats.maxHeapSize) stats.maxHeapSize = heapF.size + heapB.size;
                        } else if (op === 2) stats.decreaseKeys++;
                        if (trace) trace.push({ type: "RELAX", dir: "bwd", from: v, node: u, edgeId: e.id, cost: nd });
                        if (Number.isFinite(distF[u]) && distF[u] + nd < mu) {
                            mu = distF[u] + nd;
                            meetNode = u;
                            if (trace) trace.push({ type: "MEET", dir: "both", node: u, edgeId: null, cost: mu });
                        }
                    }
                }
            }
        }

        if (!Number.isFinite(mu) || meetNode < 0) return { found: false, algorithm: "bidirectional", mode, stats, trace };

        const fwdPath = [];
        const fwdEdges = [];
        let cur = meetNode;
        while (cur !== -1) {
            fwdPath.push(cur);
            if (cur === start) break;
            if (prevEdgeF[cur]) fwdEdges.push(prevEdgeF[cur]);
            cur = prevF[cur];
        }
        fwdPath.reverse();
        fwdEdges.reverse();

        const bwdPath = [];
        const bwdEdges = [];
        cur = meetNode;
        while (cur !== target) {
            const next = prevB[cur];
            if (prevEdgeB[cur]) bwdEdges.push(prevEdgeB[cur]);
            bwdPath.push(next);
            cur = next;
        }

        const path = fwdPath.concat(bwdPath);
        const chosenEdges = fwdEdges.concat(bwdEdges);
        return {
            found: true, algorithm: "bidirectional", mode,
            path, chosenEdges, ...summarizeEdgeMetrics(chosenEdges, mode, coeffsMap),
            totalCost: mu, stats, trace, meetNode
        };
    }

    function runAlgorithm(algoId, nodeCount, adj, rev, start, target, mode, coeffsMap, recordSteps) {
        if (algoId === "lazy") return runLazyHeap(nodeCount, adj, start, target, mode, coeffsMap, recordSteps);
        if (algoId === "indexed") return runIndexedHeap(nodeCount, adj, start, target, mode, coeffsMap, recordSteps);
        if (algoId === "bidirectional") return runBidirectional(nodeCount, adj, rev, start, target, mode, coeffsMap, recordSteps);
        return runArray(nodeCount, adj, start, target, mode, coeffsMap, recordSteps);
    }

    return {
        DEFAULT_COEFFS,
        ALGORITHM_META,
        computeEdgeCost,
        buildAdjacencyFromEdges,
        BinaryMinHeap,
        IndexedMinHeap,
        runAlgorithm
    };
});

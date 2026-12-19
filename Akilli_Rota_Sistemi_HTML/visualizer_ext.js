// Phase 7/8 Visualizer Extension (conflict-free):
// - Adds 4 real JS Dijkstra algorithms via RouteAlgorithms
// - Renders live JS algorithm metrics into dedicated #algoLiveStats (never overwrites #inspectorPanel)
// - For Bidirectional Dijkstra: intercepts #calculateBtn (capture phase) so ONLY the true two-color
//   forward/backward animation runs (zero competing timers, zero class wiping!)
// - Stops any active animation cleanly on algorithm/mode/start/target/reset change
// - Renders Phase 6 C scientific benchmark data (strictly separated from live JS timing)
(function () {
    "use strict";

    if (typeof window === "undefined" || !window.RouteAlgorithms || !window.ANKARA_MAP_DATA) {
        return;
    }

    const RA = window.RouteAlgorithms;
    const mapData = window.ANKARA_MAP_DATA;
    const { adj, rev } = RA.buildAdjacencyFromEdges(mapData.nodes.length, mapData.edges, false);

    const algoSelect = document.getElementById("algoSelect");
    const algoHint = document.getElementById("algoHint");
    const algoCards = Array.from(document.querySelectorAll(".algo-card"));
    const liveStatsEl = document.getElementById("algoLiveStats");
    const benchSelect = document.getElementById("benchScenarioSelect");
    const benchBars = document.getElementById("benchmarkBars");

    let activeAlgo = (algoSelect && algoSelect.value) || "lazy";
    let activeRunId = 0;
    let activeTimer = null;

    function cancelBiAnimation() {
        activeRunId++;
        if (activeTimer !== null) {
            clearInterval(activeTimer);
            activeTimer = null;
        }
    }

    function clearBiClasses() {
        document.querySelectorAll(".is-fwd-settled, .is-bwd-settled, .is-meet-node, .is-bidir-path").forEach((el) => {
            el.classList.remove("is-fwd-settled", "is-bwd-settled", "is-meet-node", "is-bidir-path");
        });
    }

    function stopBaseSimulation() {
        if (typeof window.resetSimulation === "function") {
            window.resetSimulation();
        }
    }

    function setAlgorithm(algoId) {
        if (!RA.ALGORITHM_META[algoId]) return;
        cancelBiAnimation();
        clearBiClasses();
        stopBaseSimulation();
        activeAlgo = algoId;
        if (algoSelect) algoSelect.value = algoId;
        if (algoHint) {
            const meta = RA.ALGORITHM_META[algoId];
            if (algoId === "bidirectional") {
                algoHint.innerHTML = `${meta.description}<div class="bench-legend">` +
                    `<span><i class="legend-dot" style="background:#0284c7"></i>İleri</span>` +
                    `<span><i class="legend-dot" style="background:#d97706"></i>Geri</span>` +
                    `<span><i class="legend-dot" style="background:#a855f7"></i>Bağlantı</span></div>`;
            } else {
                algoHint.textContent = meta.description;
            }
        }
        algoCards.forEach((btn) => btn.classList.toggle("is-selected", btn.dataset.algo === algoId));
        if (liveStatsEl) liveStatsEl.innerHTML = "";
        const msg = document.getElementById("messageText");
        if (msg) msg.textContent = `${RA.ALGORITHM_META[algoId].name} seçildi. Başlat ile canlı görselleştirmeyi çalıştırın.`;
    }

    if (algoSelect) {
        algoSelect.addEventListener("change", () => setAlgorithm(algoSelect.value));
    }
    algoCards.forEach((btn) => {
        btn.addEventListener("click", () => setAlgorithm(btn.dataset.algo));
    });

    function fmtOpt(val) {
        return val === null || val === undefined ? "—" : String(val);
    }

    function renderLiveStats(res, jsElapsedMs) {
        if (!liveStatsEl) return;
        const meta = RA.ALGORITHM_META[res.algorithm];
        const st = res.stats;
        const pathNames = res.found
            ? res.path.map((id) => mapData.nodes[id].name).join(" → ")
            : "Rota bulunamadı";

        liveStatsEl.innerHTML = `
            <div class="stats-title">${meta.name} · ${res.mode}</div>
            <div><strong>Rota:</strong> ${pathNames}</div>
            ${res.found ? `<div><strong>Maliyet:</strong> ${res.totalCost.toFixed(2)} · <strong>Mesafe:</strong> ${res.totalDistance.toFixed(2)} km · <strong>Süre:</strong> ${res.estimatedTime.toFixed(2)} dk · <strong>Yakıt:</strong> ${res.totalFuel.toFixed(3)} L</div>` : ""}
            <div><strong>Canlı JS süresi (animasyonsuz):</strong> ${jsElapsedMs.toFixed(3)} ms</div>
            <div><strong>Kesinleştirilen:</strong> ${st.settledNodes} · <strong>İncelenen kenar:</strong> ${st.inspectedEdges} · <strong>Gevşetme:</strong> ${st.successfulRelaxations}</div>
            <div><strong>Heap ekle/çıkar:</strong> ${fmtOpt(st.heapPushes)} / ${fmtOpt(st.heapPops)} · <strong>Decrease-key:</strong> ${fmtOpt(st.decreaseKeys)} · <strong>Eski kayıt:</strong> ${fmtOpt(st.stalePops)} · <strong>Maks. heap:</strong> ${fmtOpt(st.maxHeapSize)}</div>
            ${res.meetNode !== null && res.meetNode !== undefined ? `<div><strong>Bağlantı noktası:</strong> ${mapData.nodes[res.meetNode].name}</div>` : ""}
        `;
    }

    function highlightBiFinalPath(res) {
        if (!res.found || !res.chosenEdges) return;
        const edgeIds = new Set(res.chosenEdges.map((e) => e.id));
        document.querySelectorAll(".base-edge").forEach((el) => {
            const eid = Number(el.getAttribute("data-edge-id"));
            if (edgeIds.has(eid)) {
                el.classList.add("is-bidir-path");
            }
        });
        if (res.meetNode !== null && res.meetNode !== undefined) {
            const mg = document.querySelector(`[data-node-id="${res.meetNode}"]`);
            if (mg) mg.classList.add("is-meet-node");
        }
    }

    function runBidirectionalExclusive() {
        const startEl = document.getElementById("startSelect");
        const targetEl = document.getElementById("targetSelect");
        const modeEl = document.getElementById("modeSelect");
        const stepChip = document.getElementById("stepChip");
        const stateChip = document.getElementById("stateChip");
        const resultPanel = document.getElementById("resultPanel");
        const inspectorPanel = document.getElementById("inspectorPanel");
        const msgEl = document.getElementById("messageText");
        if (!startEl || !targetEl || !modeEl) return;

        const start = Number(startEl.value);
        const target = Number(targetEl.value);
        const mode = modeEl.value;

        cancelBiAnimation();
        clearBiClasses();
        stopBaseSimulation();

        // Consistent same-node handling (0 -> 0)
        if (start === target) {
            if (liveStatsEl) liveStatsEl.innerHTML = "";
            if (resultPanel) resultPanel.innerHTML = `<p class="empty-state">Farklı iki düğüm seçin (başlangıç ve hedef aynı).</p>`;
            if (msgEl) msgEl.textContent = "Başlangıç ve hedef aynı olamaz.";
            return;
        }

        const myRunId = activeRunId;
        const t0 = performance.now();
        const res = RA.runAlgorithm("bidirectional", mapData.nodes.length, adj, rev, start, target, mode, mapData.modeCoefficients, true);
        const jsElapsedMs = performance.now() - t0;

        renderLiveStats(res, jsElapsedMs);

        if (stateChip) stateChip.innerHTML = `ÇİFT YÖNLÜ ARAMA<br><small>Çalışıyor</small>`;
        if (inspectorPanel) {
            inspectorPanel.innerHTML = `<p class="empty-state">İleri arama (mavi) ve geri arama (amber) birlikte ilerliyor. Durdurma koşulu: <code>min(Qf) + min(Qb) ≥ μ</code>.</p>`;
        }

        const trace = res.trace || [];
        let idx = 0;
        if (stepChip) stepChip.innerHTML = `ADIM<br><small>0 / ${trace.length}</small>`;

        const speedSlider = document.getElementById("speedSlider");
        const mult = speedSlider ? Number(speedSlider.value) : 1.25;
        const intervalMs = Math.max(40, Math.round(140 / Math.max(0.5, mult)));

        activeTimer = setInterval(() => {
            if (myRunId !== activeRunId) {
                clearInterval(activeTimer);
                activeTimer = null;
                return;
            }
            if (idx >= trace.length) {
                clearInterval(activeTimer);
                activeTimer = null;
                highlightBiFinalPath(res);
                if (stateChip) stateChip.innerHTML = `TAMAMLANDI<br><small>Bidirectional</small>`;
                if (resultPanel && res.found) {
                    const names = res.path.map((id) => mapData.nodes[id].name).join(" → ");
                    resultPanel.innerHTML = `<div style="font-size:12px;line-height:1.5"><strong>${names}</strong><br>` +
                        `Maliyet: ${res.totalCost.toFixed(2)} · Mesafe: ${res.totalDistance.toFixed(2)} km · ` +
                        `Süre: ${res.estimatedTime.toFixed(2)} dk · Yakıt: ${res.totalFuel.toFixed(3)} L</div>`;
                }
                if (inspectorPanel && res.found) {
                    inspectorPanel.innerHTML = `<p class="empty-state">Çift yönlü arama <strong>${res.stats.settledNodes}</strong> düğüm kesinleştirerek <strong>${mapData.nodes[res.meetNode].name}</strong> üzerinden optimal rotayı doğruladı.</p>`;
                }
                return;
            }
            const ev = trace[idx++];
            if (stepChip) stepChip.innerHTML = `ADIM<br><small>${idx} / ${trace.length}</small>`;
            const ng = document.querySelector(`[data-node-id="${ev.node}"]`);
            if (ng) {
                if (ev.type === "SETTLE") {
                    ng.classList.add(ev.dir === "bwd" ? "is-bwd-settled" : "is-fwd-settled");
                } else if (ev.type === "MEET") {
                    ng.classList.add("is-meet-node");
                }
            }
        }, intervalMs);
    }

    // Intercept #calculateBtn in capture phase so ONLY ONE animation runs!
    const calcBtn = document.getElementById("calculateBtn");
    if (calcBtn) {
        calcBtn.addEventListener("click", (ev) => {
            const startEl = document.getElementById("startSelect");
            const targetEl = document.getElementById("targetSelect");
            const modeEl = document.getElementById("modeSelect");
            if (!startEl || !targetEl || !modeEl) return;

            cancelBiAnimation();
            clearBiClasses();

            if (activeAlgo === "bidirectional") {
                ev.stopImmediatePropagation();
                ev.preventDefault();
                runBidirectionalExclusive();
                return;
            }

            // Single-direction algos (array, lazy, indexed): let map_viewer.js run its animation,
            // and update #algoLiveStats with exact algorithm stats (no #inspectorPanel overwrite!)
            const start = Number(startEl.value);
            const target = Number(targetEl.value);
            if (start === target) {
                if (liveStatsEl) liveStatsEl.innerHTML = "";
                return;
            }
            const t0 = performance.now();
            const res = RA.runAlgorithm(activeAlgo, mapData.nodes.length, adj, rev, start, target, modeEl.value, mapData.modeCoefficients, false);
            const jsElapsedMs = performance.now() - t0;
            renderLiveStats(res, jsElapsedMs);
        }, true);
    }

    // Ensure reset/pause/mode/start/target cleanly cancel bidirectional timer & classes
    const resetBtn = document.getElementById("resetBtn");
    const topResetBtn = document.getElementById("topResetBtn");
    const pauseBtn = document.getElementById("pauseBtn");
    const topPauseBtn = document.getElementById("topPauseBtn");
    const startEl = document.getElementById("startSelect");
    const targetEl = document.getElementById("targetSelect");
    const modeEl = document.getElementById("modeSelect");

    [resetBtn, topResetBtn].forEach((b) => b && b.addEventListener("click", () => {
        cancelBiAnimation();
        clearBiClasses();
        if (liveStatsEl) liveStatsEl.innerHTML = "";
    }));
    [pauseBtn, topPauseBtn].forEach((b) => b && b.addEventListener("click", cancelBiAnimation));
    [startEl, targetEl, modeEl].forEach((el) => el && el.addEventListener("change", () => {
        cancelBiAnimation();
        clearBiClasses();
        if (liveStatsEl) liveStatsEl.innerHTML = "";
    }));
    document.querySelectorAll(".mode-card").forEach((c) => c.addEventListener("click", () => {
        cancelBiAnimation();
        clearBiClasses();
        if (liveStatsEl) liveStatsEl.innerHTML = "";
    }));

    // Render Phase 6 C Benchmark Panel
    function renderBenchmarkPanel() {
        const data = window.C_BENCHMARK_DATA;
        if (!data || !data.benchmarks || !benchSelect || !benchBars) return;

        const scenarios = Array.from(new Set(data.benchmarks.map((r) => r.scenario)));
        benchSelect.innerHTML = scenarios.map((s) => `<option value="${s}">${s}</option>`).join("");

        const colors = {
            Array: "#64748b",
            LazyHeap: "#0ea5e9",
            IndexedHeap: "#10b981",
            Bidirectional: "#f59e0b"
        };

        const update = () => {
            const sc = benchSelect.value;
            const rows = data.benchmarks.filter((r) => r.scenario === sc);
            if (!rows.length) return;
            const maxLog = Math.max(...rows.map((r) => Math.log10(Math.max(r.phase5MedianMs, 0.0001)) + 4.5));
            const note = sc === "dense_1000_p05" ? " (sınırlı örneklem: seed=42, 10 çift)" : "";
            benchBars.innerHTML = rows.map((r) => {
                const pct = Math.max(4, Math.min(100, ((Math.log10(Math.max(r.phase5MedianMs, 0.0001)) + 4.5) / maxLog) * 100));
                return `
                    <div class="bench-card">
                        <div class="bench-card-title">${r.algorithm} <span style="opacity:0.65;font-weight:400">(${r.vertices} düğüm${note})</span></div>
                        <div class="bench-bar-wrap"><div class="bench-bar" style="width:${pct.toFixed(1)}%;background:${colors[r.algorithm] || "#38bdf8"}"></div></div>
                        <div class="bench-stats">
                            Sıcak medyan: <span class="mono">${r.phase5MedianMs.toFixed(4)} ms</span> (P95: ${r.phase5P95Ms.toFixed(4)} ms)<br>
                            Aşama 4 medyan: ${r.phase4MedianMs.toFixed(4)} ms (${r.speedupMedian.toFixed(2)}×)<br>
                            CSR Build: ${r.csrBuildMs.toFixed(3)} ms · WS Init: ${r.wsInitMs.toFixed(3)} ms<br>
                            Ort. kesinleştirilen: <span class="mono">${r.avgSettledNodes.toFixed(1)}</span> · Maks. heap: ${r.maxHeapSize}<br>
                            Aşama 4 tek sorgu tepe: ${(r.phase4QueryPeakBytes / 1024).toFixed(1)} KB
                        </div>
                    </div>
                `;
            }).join("");
        };

        benchSelect.addEventListener("change", update);
        update();
    }

    setAlgorithm(activeAlgo);
    renderBenchmarkPanel();
})();

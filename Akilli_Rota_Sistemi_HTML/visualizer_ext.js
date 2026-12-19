// Phase 7 Visualizer Extension:
// - Connects the 4 real JS algorithms (RouteAlgorithms) to the existing UI
// - Adds query-id cancellation safety for animations
// - Distinguishes forward vs backward search colors for Bidirectional Dijkstra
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
    const benchSelect = document.getElementById("benchScenarioSelect");
    const benchBars = document.getElementById("benchmarkBars");

    let activeAlgo = (algoSelect && algoSelect.value) || "lazy";
    let activeRunId = 0;
    let activeTimer = null;

    function cancelActiveAnimation() {
        activeRunId++;
        if (activeTimer !== null) {
            clearInterval(activeTimer);
            activeTimer = null;
        }
    }

    function clearBidirectionalClasses() {
        document.querySelectorAll(".is-fwd-settled, .is-bwd-settled, .is-meet-node").forEach((el) => {
            el.classList.remove("is-fwd-settled", "is-bwd-settled", "is-meet-node");
        });
    }

    function setAlgorithm(algoId) {
        if (!RA.ALGORITHM_META[algoId]) return;
        cancelActiveAnimation();
        clearBidirectionalClasses();
        activeAlgo = algoId;
        if (algoSelect) algoSelect.value = algoId;
        if (algoHint) algoHint.textContent = RA.ALGORITHM_META[algoId].description;
        algoCards.forEach((btn) => btn.classList.toggle("is-selected", btn.dataset.algo === algoId));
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

    function renderAlgorithmOverlayStats(res, jsElapsedMs) {
        const inspector = document.getElementById("inspectorPanel");
        if (!inspector) return;
        const meta = RA.ALGORITHM_META[res.algorithm];
        const st = res.stats;
        const pathNames = res.found
            ? res.path.map((id) => mapData.nodes[id].name).join(" → ")
            : "Rota bulunamadı";

        inspector.innerHTML = `
            <div style="font-size:12px;line-height:1.55">
                <div style="font-weight:700;color:#7dd3fc;margin-bottom:4px">${meta.name} (${res.mode})</div>
                <div style="color:#94a3b8;font-size:11px;margin-bottom:8px">${meta.description}</div>
                <div><strong>Rota:</strong> ${pathNames}</div>
                ${res.found ? `
                <div><strong>Toplam Maliyet:</strong> ${res.totalCost.toFixed(2)}</div>
                <div><strong>Mesafe / Süre / Yakıt:</strong> ${res.totalDistance.toFixed(2)} km · ${res.estimatedTime.toFixed(2)} dk · ${res.totalFuel.toFixed(3)} L</div>
                ` : ""}
                <hr style="border-color:rgba(148,163,184,0.2);margin:8px 0">
                <div style="font-size:11px;color:#cbd5e1">
                    <div><strong>Canlı JS süresi (animasyonsuz):</strong> ${jsElapsedMs.toFixed(3)} ms</div>
                    <div><strong>Kesinleştirilen düğüm:</strong> ${st.settledNodes}</div>
                    <div><strong>İncelenen kenar:</strong> ${st.inspectedEdges}</div>
                    <div><strong>Başarılı gevşetme:</strong> ${st.successfulRelaxations}</div>
                    <div><strong>Heap ekleme / çıkarma:</strong> ${fmtOpt(st.heapPushes)} / ${fmtOpt(st.heapPops)}</div>
                    <div><strong>Decrease-key / Eski kayıt:</strong> ${fmtOpt(st.decreaseKeys)} / ${fmtOpt(st.stalePops)}</div>
                    <div><strong>Maks. eşzamanlı heap boyutu:</strong> ${fmtOpt(st.maxHeapSize)}</div>
                    ${res.meetNode !== null && res.meetNode !== undefined ? `<div><strong>Bağlantı noktası:</strong> ${mapData.nodes[res.meetNode].name}</div>` : ""}
                </div>
            </div>
        `;
    }

    function runLiveOverlay(animate) {
        const startEl = document.getElementById("startSelect");
        const targetEl = document.getElementById("targetSelect");
        const modeEl = document.getElementById("modeSelect");
        if (!startEl || !targetEl || !modeEl) return;

        const start = Number(startEl.value);
        const target = Number(targetEl.value);
        const mode = modeEl.value;

        cancelActiveAnimation();
        clearBidirectionalClasses();
        const myRunId = activeRunId;

        const t0 = performance.now();
        const res = RA.runAlgorithm(activeAlgo, mapData.nodes.length, adj, rev, start, target, mode, mapData.modeCoefficients, true);
        const jsElapsedMs = performance.now() - t0;

        renderAlgorithmOverlayStats(res, jsElapsedMs);

        if (!animate || !res.trace || res.trace.length === 0) return;

        let idx = 0;
        activeTimer = setInterval(() => {
            if (myRunId !== activeRunId) {
                clearInterval(activeTimer);
                activeTimer = null;
                return;
            }
            if (idx >= res.trace.length) {
                clearInterval(activeTimer);
                activeTimer = null;
                if (res.meetNode !== null && res.meetNode !== undefined) {
                    const mg = document.querySelector(`[data-node-id="${res.meetNode}"]`);
                    if (mg) mg.classList.add("is-meet-node");
                }
                return;
            }
            const ev = res.trace[idx++];
            const ng = document.querySelector(`[data-node-id="${ev.node}"]`);
            if (ng) {
                if (ev.type === "SETTLE") {
                    ng.classList.add(ev.dir === "bwd" ? "is-bwd-settled" : "is-fwd-settled");
                } else if (ev.type === "MEET") {
                    ng.classList.add("is-meet-node");
                }
            }
        }, 65);
    }

    // Hook into existing controls without breaking map_viewer.js
    const calcBtn = document.getElementById("calculateBtn");
    const resetBtn = document.getElementById("resetBtn");
    const topResetBtn = document.getElementById("topResetBtn");
    const pauseBtn = document.getElementById("pauseBtn");
    const topPauseBtn = document.getElementById("topPauseBtn");
    const startEl = document.getElementById("startSelect");
    const targetEl = document.getElementById("targetSelect");
    const modeEl = document.getElementById("modeSelect");

    if (calcBtn) calcBtn.addEventListener("click", () => setTimeout(() => runLiveOverlay(true), 0));
    [resetBtn, topResetBtn].forEach((b) => b && b.addEventListener("click", () => { cancelActiveAnimation(); clearBidirectionalClasses(); }));
    [pauseBtn, topPauseBtn].forEach((b) => b && b.addEventListener("click", () => cancelActiveAnimation()));
    [startEl, targetEl, modeEl].forEach((el) => el && el.addEventListener("change", () => { cancelActiveAnimation(); clearBidirectionalClasses(); }));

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

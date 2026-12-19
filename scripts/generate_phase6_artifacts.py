import csv
import json
import pathlib
import math
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = pathlib.Path(__file__).resolve().parent.parent
PERF_DIR = ROOT / "docs" / "performance"
CHART_DIR = PERF_DIR / "charts"
CHART_DIR.mkdir(parents=True, exist_ok=True)

def read_csv(name):
    with open(PERF_DIR / name, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))

summary = read_csv("benchmark_summary.csv")
memory  = read_csv("memory_results.csv")
ops     = read_csv("operation_counts.csv")
be      = read_csv("break_even_results.csv")

# Filter seed=42, mode=FASTEST for clean primary charts
s42 = [r for r in summary if r["seed"] == "42" and r["mode"] == "FASTEST"]
by_sc_algo = {(r["scenario"], r["algorithm"]): r for r in s42}
algos = ["Array", "LazyHeap", "IndexedHeap", "Bidirectional"]
colors = {"Array": "#64748b", "LazyHeap": "#0ea5e9", "IndexedHeap": "#10b981", "Bidirectional": "#f59e0b"}

plt.rcParams.update({"font.size": 10, "figure.dpi": 150})

# 1. Sparse graphs runtime (log scale)
sparse_sc = ["ankara_35", "sparse_100", "sparse_1000", "sparse_10000"]
fig, ax = plt.subplots(figsize=(8.5, 4.8))
for a in algos:
    ys = [float(by_sc_algo[(sc, a)]["p5_median_ms"]) for sc in sparse_sc if (sc, a) in by_sc_algo]
    ax.plot(sparse_sc[:len(ys)], ys, marker="o", linewidth=2, color=colors[a], label=f"{a} (CSR+WS)")
ax.set_yscale("log")
ax.set_title("Seyrek Graflarda Medyan Sorgu Süresi (Logaritmik Eksen, seed=42, FASTEST)")
ax.set_ylabel("Medyan Süre (ms, log)")
ax.grid(True, which="both", linestyle="--", alpha=0.35)
ax.legend()
fig.tight_layout()
fig.savefig(CHART_DIR / "sparse_runtime.png")
plt.close(fig)

# 2. Dense graphs runtime (log scale)
dense_sc = ["dense_100_p05", "dense_500_p05", "dense_1000_p05"]
dense_present = [sc for sc in dense_sc if (sc, "Array") in by_sc_algo]
fig, ax = plt.subplots(figsize=(7.5, 4.6))
x = list(range(len(dense_present)))
w = 0.2
for i, a in enumerate(algos):
    ys = [float(by_sc_algo[(sc, a)]["p5_median_ms"]) for sc in dense_present]
    ax.bar([xi + (i - 1.5) * w for xi in x], ys, width=w, color=colors[a], label=f"{a} (CSR+WS)")
ax.set_xticks(x)
ax.set_xticklabels(dense_present)
ax.set_yscale("log")
ax.set_title("Yoğun Graflarda Medyan Sorgu Süresi (Logaritmik Eksen, seed=42, FASTEST)")
ax.set_ylabel("Medyan Süre (ms, log)")
ax.grid(True, axis="y", which="both", linestyle="--", alpha=0.35)
ax.legend()
fig.tight_layout()
fig.savefig(CHART_DIR / "dense_runtime.png")
plt.close(fig)

# 3. Speedup (Phase 4 AdjList vs Phase 5 CSR+WS, median-based)
sc_order = ["ankara_35", "sparse_100", "sparse_1000", "sparse_10000", "dense_100_p05", "dense_500_p05", "dense_1000_p05"]
sc_present = [sc for sc in sc_order if (sc, "Array") in by_sc_algo]
fig, ax = plt.subplots(figsize=(9.5, 5.0))
x = list(range(len(sc_present)))
w = 0.2
for i, a in enumerate(algos):
    ys = [float(by_sc_algo[(sc, a)]["speedup_median"]) for sc in sc_present]
    ax.bar([xi + (i - 1.5) * w for xi in x], ys, width=w, color=colors[a], label=a)
ax.set_xticks(x)
ax.set_xticklabels(sc_present, rotation=20, ha="right")
ax.set_yscale("log")
ax.set_title("Aşama 4 → Aşama 5 (CSR+WS) Medyan Hızlanma Oranı (Logaritmik Eksen)")
ax.set_ylabel("Hızlanma (x, log)")
ax.grid(True, axis="y", which="both", linestyle="--", alpha=0.35)
ax.legend()
fig.tight_layout()
fig.savefig(CHART_DIR / "speedup_p4_vs_p5.png")
plt.close(fig)

# 4. Settled nodes comparison (operation_counts.csv)
ops_map = {(r["scenario"], r["algorithm"]): r for r in ops}
ops_sc = [sc for sc in ["ankara_35", "sparse_1000", "sparse_10000", "dense_500_p05", "chain_1000", "dir_sparse_1000"] if (sc, "Array") in ops_map]
fig, ax = plt.subplots(figsize=(9.5, 4.8))
x = list(range(len(ops_sc)))
w = 0.2
for i, a in enumerate(algos):
    ys = [float(ops_map[(sc, a)]["avg_settled_nodes"]) for sc in ops_sc]
    ax.bar([xi + (i - 1.5) * w for xi in x], ys, width=w, color=colors[a], label=a)
ax.set_xticks(x)
ax.set_xticklabels(ops_sc, rotation=20, ha="right")
ax.set_yscale("log")
ax.set_title("Ortalama Kesinleştirilen Düğüm Sayısı (Logaritmik Eksen, seed=42, FASTEST)")
ax.set_ylabel("Kesinleştirilen Düğüm (log)")
ax.grid(True, axis="y", which="both", linestyle="--", alpha=0.35)
ax.legend()
fig.tight_layout()
fig.savefig(CHART_DIR / "settled_nodes.png")
plt.close(fig)

# 5. Memory consumption (peak live bytes per query: Phase 4 vs Phase 5)
mem_sc = ["ankara_35", "sparse_1000", "sparse_10000", "dense_500_p05"]
mem_map = {(r["scenario"], r["component"], r["phase"]): int(r["peak_live_bytes"]) for r in memory}
fig, ax = plt.subplots(figsize=(9.0, 4.8))
x = list(range(len(mem_sc)))
w = 0.2
for i, a in enumerate(algos):
    ys = [mem_map.get((sc, a, "phase4_query"), 0) / 1024.0 for sc in mem_sc]
    ax.bar([xi + (i - 1.5) * w for xi in x], ys, width=w, color=colors[a], label=f"{a} (Aşama 4 tek sorgu tepe)")
ax.set_xticks(x)
ax.set_xticklabels(mem_sc)
ax.set_yscale("log")
ax.set_title("Aşama 4 Sorgu Başına Tepe Canlı Tahsis (KB, Logaritmik Eksen)")
ax.set_ylabel("Tepe Canlı Tahsis (KB, log)")
ax.grid(True, axis="y", which="both", linestyle="--", alpha=0.35)
ax.legend()
fig.tight_layout()
fig.savefig(CHART_DIR / "memory_comparison.png")
plt.close(fig)

# 6. Cold vs Warm (Bidirectional, break_even_results.csv)
be_bi = [r for r in be if r["algorithm"] == "Bidirectional" and r["scenario"] in ["ankara_35", "sparse_1000", "sparse_10000", "dense_500_p05", "dense_1000_p05"]]
fig, ax = plt.subplots(figsize=(9.0, 4.8))
x = list(range(len(be_bi)))
w = 0.26
ax.bar([xi - w for xi in x], [float(r["p4_query_ms"]) for r in be_bi], width=w, color="#64748b", label="Phase 4 (1q, rev build dahil)")
ax.bar(x, [float(r["p5_1q_cold_ms"]) for r in be_bi], width=w, color="#ef4444", label="Phase 5 CSR (1q soğuk, CSR build dahil)")
ax.bar([xi + w for xi in x], [float(r["p5_query_ms"]) for r in be_bi], width=w, color="#10b981", label="Phase 5 CSR (1q sıcak)")
ax.set_xticks(x)
ax.set_xticklabels([r["scenario"] for r in be_bi], rotation=15, ha="right")
ax.set_yscale("log")
ax.set_title("Bidirectional Dijkstra: Soğuk vs Sıcak Sorgu Süresi (ms, Logaritmik Eksen)")
ax.set_ylabel("Süre (ms, log)")
ax.grid(True, axis="y", which="both", linestyle="--", alpha=0.35)
ax.legend()
fig.tight_layout()
fig.savefig(CHART_DIR / "cold_vs_warm.png")
plt.close(fig)

# 7. Multi-query break-even (1, 10, 100, 1000 queries on sparse_1000 & dense_500_p05)
fig, axes = plt.subplots(1, 2, figsize=(10.5, 4.5))
for ax, sc in zip(axes, ["sparse_1000", "dense_500_p05"]):
    row = next((r for r in be if r["scenario"] == sc and r["algorithm"] == "Bidirectional"), None)
    if row:
        qs = [1, 10, 100, 1000]
        p4_tot = [float(row["p4_query_ms"]) * q for q in qs]
        p5_tot = [float(row["csr_build_ms"]) + float(row["ws_init_ms"]) + float(row["p5_query_ms"]) * q for q in qs]
        ax.plot(qs, p4_tot, marker="o", color="#ef4444", label="Phase 4 (her sorguda ters graf)")
        ax.plot(qs, p5_tot, marker="s", color="#10b981", label="Phase 5 CSR+WS (hazırlama dahil)")
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_title(f"Başabaş: {sc} (BE≈{row['break_even_queries']} sorgu)")
        ax.set_xlabel("Sorgu Sayısı (log)")
        ax.set_ylabel("Toplam Süre (ms, log)")
        ax.grid(True, which="both", linestyle="--", alpha=0.35)
        ax.legend()
fig.tight_layout()
fig.savefig(CHART_DIR / "break_even.png")
plt.close(fig)

# Structured JSON summary for Phase 7 visualizer
json_out = {
    "environment": {
        "os": "Windows 11 Home Single Language (64-bit)",
        "cpu": "12th Gen Intel(R) Core(TM) i5-12450H",
        "ram_kb": 8106040,
        "compiler": "gcc.exe (tdm64-1) 9.2.0",
        "flags": "-std=c99 -O2",
        "timer": "QueryPerformanceCounter"
    },
    "benchmarks": []
}
for r in s42:
    if r["scenario"] in ["ankara_35", "sparse_1000", "sparse_10000", "dense_500_p05"]:
        om = ops_map.get((r["scenario"], r["algorithm"]), {})
        mm = mem_map.get((r["scenario"], r["algorithm"], "phase4_query"), 0)
        json_out["benchmarks"].append({
            "algorithm": r["algorithm"],
            "scenario": r["scenario"],
            "vertices": int(r["vertices"]),
            "directedEdges": int(r["directed_edges"]),
            "mode": r["mode"],
            "preparationIncluded": False,
            "csrBuildMs": float(r["csr_build_ms"]),
            "wsInitMs": float(r["ws_init_ms"]),
            "phase4MedianMs": float(r["p4_median_ms"]),
            "phase4P95Ms": float(r["p4_p95_ms"]),
            "phase5MedianMs": float(r["p5_median_ms"]),
            "phase5P95Ms": float(r["p5_p95_ms"]),
            "speedupMedian": float(r["speedup_median"]),
            "phase4QueryPeakBytes": mm,
            "avgSettledNodes": float(om.get("avg_settled_nodes", 0)),
            "avgInspectedEdges": float(om.get("avg_inspected_edges", 0)),
            "avgDecreaseKeys": float(om.get("avg_decrease_keys", 0)),
            "maxHeapSize": int(om.get("max_heap_size", 0))
        })

with open(PERF_DIR / "benchmark_summary.json", "w", encoding="utf-8") as f:
    json.dump(json_out, f, indent=2)

print("Generated 7 charts and docs/performance/benchmark_summary.json")

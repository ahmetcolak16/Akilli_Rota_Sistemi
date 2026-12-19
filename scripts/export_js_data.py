import json
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
DATA_C = ROOT / "data.c"
COST_C = ROOT / "cost.c"
MAP_JS = ROOT / "Akilli_Rota_Sistemi_HTML" / "map_viewer.js"
BENCH_JSON = ROOT / "docs" / "performance" / "benchmark_summary.json"
OUT_JS = ROOT / "Akilli_Rota_Sistemi_HTML" / "generated_data.js"

def extract_names_from_c(text):
    m = re.search(r"static const char\* locationNames\[\]\s*=\s*\{([^}]+)\};", text, re.S)
    if not m:
        raise RuntimeError("Could not find locationNames[] in data.c")
    return re.findall(r'"([^"]+)"', m.group(1))

def extract_edges_from_c(text):
    pat = re.compile(
        r"addUndirectedEdge\(graph,\s*(\d+),\s*(\d+),\s*([-\d.]+),\s*([-\d.]+),\s*([-\d.]+),\s*(\d+),\s*([-\d.]+),\s*([-\d.]+)\)"
    )
    rows = []
    for m in pat.finditer(text):
        rows.append({
            "source": int(m.group(1)),
            "target": int(m.group(2)),
            "distance": float(m.group(3)),
            "averageSpeed": float(m.group(4)),
            "trafficDensity": float(m.group(5)),
            "roadWork": int(m.group(6)),
            "accidentRisk": float(m.group(7)),
            "fuelConsumption": float(m.group(8)),
        })
    return rows

def extract_coords_from_existing_js(text):
    coords = {}
    for m in re.finditer(r'\{\s*id:\s*(\d+),\s*name:\s*"[^"]+",\s*x:\s*(\d+),\s*y:\s*(\d+)\s*\}', text):
        coords[int(m.group(1))] = (int(m.group(2)), int(m.group(3)))
    return coords

def extract_coeffs_from_cost_c(text):
    coeffs = {}
    for mode in ("FASTEST", "ECONOMICAL", "SAFEST"):
        m = re.search(
            rf"mode\s*==\s*{mode}\)\s*\{{([^}}]+)\}}", text, re.S
        )
        if not m:
            raise RuntimeError(f"Could not find coeffs for {mode}")
        body = m.group(1)
        def get_val(name):
            vm = re.search(rf"{name}\s*=\s*([-\d.]+);", body)
            if not vm:
                raise RuntimeError(f"Missing {name} in {mode}")
            return float(vm.group(1))
        coeffs[mode] = {
            "timeCoefficient": get_val("timeCoefficient"),
            "trafficCoefficient": get_val("trafficCoefficient"),
            "roadWorkPenalty": get_val("roadWorkPenalty"),
            "accidentCoefficient": get_val("accidentCoefficient"),
            "fuelCoefficient": get_val("fuelCoefficient"),
        }
    return coeffs

def main():
    data_c = DATA_C.read_text(encoding="utf-8")
    cost_c = COST_C.read_text(encoding="utf-8")
    old_js = MAP_JS.read_text(encoding="utf-8")

    names = extract_names_from_c(data_c)
    edges = extract_edges_from_c(data_c)
    coords = extract_coords_from_existing_js(old_js)
    coeffs = extract_coeffs_from_cost_c(cost_c)
    bench = json.loads(BENCH_JSON.read_text(encoding="utf-8"))

    if len(names) != 35:
        raise RuntimeError(f"Expected 35 nodes, got {len(names)}")
    if len(edges) != 80:
        raise RuntimeError(f"Expected 80 edges, got {len(edges)}")

    nodes = []
    for i, name in enumerate(names):
        x, y = coords.get(i, (100, 100))
        nodes.append({"id": i, "name": name, "x": x, "y": y})

    map_data = {"nodes": nodes, "edges": edges, "modeCoefficients": coeffs}

    out = (
        "// Auto-generated from data.c, cost.c, and docs/performance/benchmark_summary.json\n"
        "// Run: python scripts/export_js_data.py\n"
        "(function(global) {\n"
        f"  global.ANKARA_MAP_DATA = {json.dumps(map_data, indent=2)};\n"
        f"  global.C_BENCHMARK_DATA = {json.dumps(bench, indent=2)};\n"
        "})(typeof window !== 'undefined' ? window : globalThis);\n"
    )
    OUT_JS.write_text(out, encoding="utf-8")
    print(f"Wrote {OUT_JS} ({len(nodes)} nodes, {len(edges)} edges, {len(bench['benchmarks'])} benchmark rows)")

if __name__ == "__main__":
    main()

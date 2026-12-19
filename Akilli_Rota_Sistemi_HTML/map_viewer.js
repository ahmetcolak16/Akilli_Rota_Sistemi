const nodes = [
    { id: 0, name: "Kizilay", x: 565, y: 340 },
    { id: 1, name: "Ulus", x: 520, y: 235 },
    { id: 2, name: "Sihhiye", x: 545, y: 285 },
    { id: 3, name: "Tandogan", x: 430, y: 355 },
    { id: 4, name: "Bestepe", x: 335, y: 395 },
    { id: 5, name: "Sogutozu", x: 245, y: 430 },
    { id: 6, name: "ASTI", x: 150, y: 470 },
    { id: 7, name: "Emek", x: 335, y: 515 },
    { id: 8, name: "Bahcelievler", x: 430, y: 540 },
    { id: 9, name: "Besevler", x: 365, y: 465 },
    { id: 10, name: "Gazi", x: 300, y: 585 },
    { id: 11, name: "Demetevler", x: 345, y: 170 },
    { id: 12, name: "Yenimahalle", x: 240, y: 255 },
    { id: 13, name: "Batikent", x: 110, y: 220 },
    { id: 14, name: "Ostim", x: 145, y: 335 },
    { id: 15, name: "Ivedik", x: 245, y: 110 },
    { id: 16, name: "Etimesgut", x: 50, y: 465 },
    { id: 17, name: "Eryaman", x: 45, y: 120 },
    { id: 18, name: "Cankaya", x: 730, y: 460 },
    { id: 19, name: "Dikimevi", x: 720, y: 295 },
    { id: 20, name: "Ayranci", x: 780, y: 535 },
    { id: 21, name: "GOP", x: 815, y: 415 },
    { id: 22, name: "Kavaklidere", x: 655, y: 225 },
    { id: 23, name: "Kolej", x: 650, y: 315 },
    { id: 24, name: "Kurtulus", x: 705, y: 370 },
    { id: 25, name: "Cebeci", x: 815, y: 345 },
    { id: 26, name: "Mamak", x: 955, y: 365 },
    { id: 27, name: "Siteler", x: 760, y: 170 },
    { id: 28, name: "Akkopru", x: 500, y: 125 },
    { id: 29, name: "Kecioren", x: 545, y: 60 },
    { id: 30, name: "Pursaklar", x: 735, y: 55 },
    { id: 31, name: "Bilkent", x: 120, y: 585 },
    { id: 32, name: "ODTU", x: 290, y: 650 },
    { id: 33, name: "Incek", x: 675, y: 640 },
    { id: 34, name: "Golbasi", x: 930, y: 625 }
];

// This data is copied from data.c loadSampleMap().
// Keep it synchronized manually if data.c changes.
const edges = [
    { source: 0, target: 1, distance: 2.4, averageSpeed: 35.0, trafficDensity: 0.75, roadWork: 0, accidentRisk: 0.30, fuelConsumption: 5.8 },
    { source: 0, target: 2, distance: 1.2, averageSpeed: 28.0, trafficDensity: 0.82, roadWork: 0, accidentRisk: 0.18, fuelConsumption: 4.3 },
    { source: 0, target: 18, distance: 4.5, averageSpeed: 45.0, trafficDensity: 0.20, roadWork: 0, accidentRisk: 0.01, fuelConsumption: 5.0 },
    { source: 0, target: 19, distance: 3.0, averageSpeed: 80.0, trafficDensity: 0.10, roadWork: 0, accidentRisk: 0.90, fuelConsumption: 9.2 },
    { source: 1, target: 2, distance: 2.0, averageSpeed: 32.0, trafficDensity: 0.80, roadWork: 1, accidentRisk: 0.35, fuelConsumption: 5.7 },
    { source: 1, target: 11, distance: 5.5, averageSpeed: 55.0, trafficDensity: 0.45, roadWork: 0, accidentRisk: 0.22, fuelConsumption: 6.2 },
    { source: 2, target: 3, distance: 1.7, averageSpeed: 35.0, trafficDensity: 0.70, roadWork: 0, accidentRisk: 0.20, fuelConsumption: 4.9 },
    { source: 2, target: 19, distance: 2.6, averageSpeed: 30.0, trafficDensity: 0.50, roadWork: 0, accidentRisk: 0.10, fuelConsumption: 4.4 },
    { source: 3, target: 9, distance: 2.2, averageSpeed: 35.0, trafficDensity: 0.72, roadWork: 0, accidentRisk: 0.22, fuelConsumption: 5.4 },
    { source: 3, target: 4, distance: 4.0, averageSpeed: 55.0, trafficDensity: 0.40, roadWork: 0, accidentRisk: 0.16, fuelConsumption: 6.4 },
    { source: 4, target: 5, distance: 2.6, averageSpeed: 65.0, trafficDensity: 0.35, roadWork: 0, accidentRisk: 0.20, fuelConsumption: 7.4 },
    { source: 5, target: 6, distance: 2.1, averageSpeed: 55.0, trafficDensity: 0.28, roadWork: 0, accidentRisk: 0.08, fuelConsumption: 5.0 },
    { source: 6, target: 16, distance: 7.8, averageSpeed: 95.0, trafficDensity: 0.16, roadWork: 0, accidentRisk: 0.05, fuelConsumption: 10.0 },
    { source: 16, target: 17, distance: 4.6, averageSpeed: 85.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.38, fuelConsumption: 8.4 },
    { source: 5, target: 7, distance: 2.4, averageSpeed: 42.0, trafficDensity: 0.40, roadWork: 0, accidentRisk: 0.06, fuelConsumption: 4.7 },
    { source: 7, target: 8, distance: 1.9, averageSpeed: 35.0, trafficDensity: 0.65, roadWork: 0, accidentRisk: 0.10, fuelConsumption: 4.5 },
    { source: 8, target: 9, distance: 1.4, averageSpeed: 32.0, trafficDensity: 0.70, roadWork: 0, accidentRisk: 0.09, fuelConsumption: 4.3 },
    { source: 9, target: 10, distance: 2.8, averageSpeed: 40.0, trafficDensity: 0.60, roadWork: 1, accidentRisk: 0.18, fuelConsumption: 5.5 },
    { source: 10, target: 12, distance: 3.4, averageSpeed: 48.0, trafficDensity: 0.35, roadWork: 0, accidentRisk: 0.06, fuelConsumption: 4.6 },
    { source: 11, target: 12, distance: 3.0, averageSpeed: 45.0, trafficDensity: 0.58, roadWork: 0, accidentRisk: 0.18, fuelConsumption: 5.1 },
    { source: 12, target: 13, distance: 5.2, averageSpeed: 62.0, trafficDensity: 0.24, roadWork: 0, accidentRisk: 0.14, fuelConsumption: 3.8 },
    { source: 13, target: 14, distance: 3.6, averageSpeed: 65.0, trafficDensity: 0.35, roadWork: 0, accidentRisk: 0.24, fuelConsumption: 6.5 },
    { source: 14, target: 15, distance: 2.2, averageSpeed: 55.0, trafficDensity: 0.48, roadWork: 0, accidentRisk: 0.20, fuelConsumption: 5.8 },
    { source: 15, target: 11, distance: 4.1, averageSpeed: 60.0, trafficDensity: 0.42, roadWork: 0, accidentRisk: 0.16, fuelConsumption: 5.7 },
    { source: 14, target: 16, distance: 9.0, averageSpeed: 78.0, trafficDensity: 0.25, roadWork: 0, accidentRisk: 0.12, fuelConsumption: 6.2 },
    { source: 13, target: 17, distance: 8.4, averageSpeed: 75.0, trafficDensity: 0.24, roadWork: 0, accidentRisk: 0.18, fuelConsumption: 6.9 },
    { source: 18, target: 7, distance: 6.0, averageSpeed: 48.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.02, fuelConsumption: 4.6 },
    { source: 18, target: 8, distance: 5.4, averageSpeed: 70.0, trafficDensity: 0.15, roadWork: 0, accidentRisk: 0.50, fuelConsumption: 8.8 },
    { source: 19, target: 18, distance: 3.5, averageSpeed: 42.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.01, fuelConsumption: 4.5 },
    { source: 19, target: 1, distance: 3.1, averageSpeed: 36.0, trafficDensity: 0.62, roadWork: 0, accidentRisk: 0.12, fuelConsumption: 4.9 },
    { source: 7, target: 12, distance: 4.8, averageSpeed: 50.0, trafficDensity: 0.22, roadWork: 0, accidentRisk: 0.16, fuelConsumption: 3.9 },
    { source: 8, target: 10, distance: 3.3, averageSpeed: 75.0, trafficDensity: 0.15, roadWork: 0, accidentRisk: 0.60, fuelConsumption: 8.7 },
    { source: 4, target: 14, distance: 8.5, averageSpeed: 95.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.42, fuelConsumption: 8.9 },
    { source: 6, target: 13, distance: 10.2, averageSpeed: 105.0, trafficDensity: 0.08, roadWork: 0, accidentRisk: 0.90, fuelConsumption: 9.5 },
    { source: 15, target: 17, distance: 11.0, averageSpeed: 90.0, trafficDensity: 0.20, roadWork: 1, accidentRisk: 0.36, fuelConsumption: 8.2 },
    { source: 18, target: 20, distance: 2.2, averageSpeed: 38.0, trafficDensity: 0.35, roadWork: 0, accidentRisk: 0.02, fuelConsumption: 8.0 },
    { source: 20, target: 21, distance: 2.8, averageSpeed: 42.0, trafficDensity: 0.30, roadWork: 0, accidentRisk: 0.05, fuelConsumption: 4.7 },
    { source: 21, target: 22, distance: 1.9, averageSpeed: 35.0, trafficDensity: 0.55, roadWork: 0, accidentRisk: 0.08, fuelConsumption: 4.9 },
    { source: 22, target: 0, distance: 2.1, averageSpeed: 32.0, trafficDensity: 0.65, roadWork: 0, accidentRisk: 0.12, fuelConsumption: 5.2 },
    { source: 22, target: 23, distance: 2.0, averageSpeed: 30.0, trafficDensity: 0.70, roadWork: 0, accidentRisk: 0.15, fuelConsumption: 5.1 },
    { source: 23, target: 24, distance: 1.6, averageSpeed: 32.0, trafficDensity: 0.62, roadWork: 0, accidentRisk: 0.10, fuelConsumption: 4.6 },
    { source: 24, target: 25, distance: 2.4, averageSpeed: 34.0, trafficDensity: 0.58, roadWork: 0, accidentRisk: 0.09, fuelConsumption: 4.5 },
    { source: 25, target: 26, distance: 4.8, averageSpeed: 45.0, trafficDensity: 0.42, roadWork: 0, accidentRisk: 0.12, fuelConsumption: 5.4 },
    { source: 26, target: 27, distance: 5.0, averageSpeed: 55.0, trafficDensity: 0.38, roadWork: 0, accidentRisk: 0.28, fuelConsumption: 6.5 },
    { source: 27, target: 1, distance: 4.4, averageSpeed: 60.0, trafficDensity: 0.45, roadWork: 0, accidentRisk: 0.34, fuelConsumption: 7.2 },
    { source: 27, target: 28, distance: 3.5, averageSpeed: 60.0, trafficDensity: 0.48, roadWork: 1, accidentRisk: 0.30, fuelConsumption: 7.0 },
    { source: 28, target: 29, distance: 4.2, averageSpeed: 55.0, trafficDensity: 0.50, roadWork: 0, accidentRisk: 0.18, fuelConsumption: 6.2 },
    { source: 29, target: 30, distance: 8.0, averageSpeed: 55.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.03, fuelConsumption: 5.0 },
    { source: 30, target: 17, distance: 11.5, averageSpeed: 90.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.55, fuelConsumption: 9.4 },
    { source: 28, target: 11, distance: 3.3, averageSpeed: 45.0, trafficDensity: 0.55, roadWork: 0, accidentRisk: 0.14, fuelConsumption: 5.3 },
    { source: 29, target: 11, distance: 5.2, averageSpeed: 48.0, trafficDensity: 0.52, roadWork: 0, accidentRisk: 0.10, fuelConsumption: 5.0 },
    { source: 30, target: 15, distance: 9.0, averageSpeed: 85.0, trafficDensity: 0.20, roadWork: 0, accidentRisk: 0.35, fuelConsumption: 8.1 },
    { source: 5, target: 31, distance: 5.6, averageSpeed: 65.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.08, fuelConsumption: 4.8 },
    { source: 31, target: 32, distance: 3.0, averageSpeed: 45.0, trafficDensity: 0.25, roadWork: 0, accidentRisk: 0.04, fuelConsumption: 4.4 },
    { source: 32, target: 3, distance: 6.5, averageSpeed: 65.0, trafficDensity: 0.35, roadWork: 0, accidentRisk: 0.18, fuelConsumption: 6.0 },
    { source: 31, target: 33, distance: 8.5, averageSpeed: 75.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.45, fuelConsumption: 3.2 },
    { source: 33, target: 34, distance: 10.0, averageSpeed: 70.0, trafficDensity: 0.12, roadWork: 0, accidentRisk: 0.03, fuelConsumption: 8.0 },
    { source: 18, target: 33, distance: 9.0, averageSpeed: 60.0, trafficDensity: 0.20, roadWork: 0, accidentRisk: 0.55, fuelConsumption: 3.0 },
    { source: 20, target: 33, distance: 5.5, averageSpeed: 55.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.01, fuelConsumption: 9.0 },
    { source: 18, target: 34, distance: 13.0, averageSpeed: 90.0, trafficDensity: 0.10, roadWork: 0, accidentRisk: 0.95, fuelConsumption: 15.0 },
    { source: 31, target: 34, distance: 16.0, averageSpeed: 95.0, trafficDensity: 0.12, roadWork: 0, accidentRisk: 0.06, fuelConsumption: 12.0 },
    { source: 32, target: 34, distance: 14.5, averageSpeed: 70.0, trafficDensity: 0.14, roadWork: 0, accidentRisk: 0.04, fuelConsumption: 9.0 },
    { source: 5, target: 32, distance: 6.0, averageSpeed: 55.0, trafficDensity: 0.24, roadWork: 0, accidentRisk: 0.20, fuelConsumption: 3.8 },
    { source: 6, target: 31, distance: 6.2, averageSpeed: 65.0, trafficDensity: 0.28, roadWork: 0, accidentRisk: 0.18, fuelConsumption: 6.5 },
    { source: 1, target: 28, distance: 3.8, averageSpeed: 50.0, trafficDensity: 0.62, roadWork: 1, accidentRisk: 0.25, fuelConsumption: 6.5 },
    { source: 2, target: 23, distance: 2.5, averageSpeed: 30.0, trafficDensity: 0.75, roadWork: 0, accidentRisk: 0.12, fuelConsumption: 4.7 },
    { source: 19, target: 25, distance: 3.2, averageSpeed: 40.0, trafficDensity: 0.50, roadWork: 0, accidentRisk: 0.08, fuelConsumption: 4.4 },
    { source: 25, target: 0, distance: 5.0, averageSpeed: 45.0, trafficDensity: 0.48, roadWork: 0, accidentRisk: 0.10, fuelConsumption: 5.2 },
    { source: 26, target: 30, distance: 12.0, averageSpeed: 85.0, trafficDensity: 0.20, roadWork: 0, accidentRisk: 0.48, fuelConsumption: 8.9 },
    { source: 10, target: 28, distance: 5.0, averageSpeed: 60.0, trafficDensity: 0.35, roadWork: 0, accidentRisk: 0.18, fuelConsumption: 6.1 },
    { source: 12, target: 29, distance: 7.2, averageSpeed: 55.0, trafficDensity: 0.38, roadWork: 0, accidentRisk: 0.22, fuelConsumption: 4.1 },
    { source: 13, target: 31, distance: 11.0, averageSpeed: 90.0, trafficDensity: 0.18, roadWork: 0, accidentRisk: 0.55, fuelConsumption: 3.5 },
    { source: 16, target: 31, distance: 10.5, averageSpeed: 80.0, trafficDensity: 0.22, roadWork: 0, accidentRisk: 0.06, fuelConsumption: 10.5 },
    { source: 21, target: 34, distance: 15.0, averageSpeed: 85.0, trafficDensity: 0.12, roadWork: 0, accidentRisk: 0.42, fuelConsumption: 8.7 },
    { source: 1, target: 33, distance: 15.0, averageSpeed: 105.0, trafficDensity: 0.08, roadWork: 0, accidentRisk: 0.60, fuelConsumption: 3.5 },
    { source: 29, target: 32, distance: 13.0, averageSpeed: 100.0, trafficDensity: 0.10, roadWork: 0, accidentRisk: 0.62, fuelConsumption: 3.2 },
    { source: 30, target: 34, distance: 18.0, averageSpeed: 105.0, trafficDensity: 0.08, roadWork: 0, accidentRisk: 0.03, fuelConsumption: 20.0 },
    { source: 16, target: 26, distance: 20.0, averageSpeed: 110.0, trafficDensity: 0.08, roadWork: 0, accidentRisk: 0.02, fuelConsumption: 18.0 },
    { source: 17, target: 25, distance: 19.0, averageSpeed: 105.0, trafficDensity: 0.09, roadWork: 0, accidentRisk: 0.04, fuelConsumption: 18.0 },
    { source: 18, target: 14, distance: 12.0, averageSpeed: 100.0, trafficDensity: 0.08, roadWork: 0, accidentRisk: 0.03, fuelConsumption: 16.0 }
];

const modes = {
    FASTEST: { label: "FASTEST", displayName: "En Hizli", className: "fastest" },
    SAFEST: { label: "SAFEST", displayName: "En Guvenli", className: "safest" },
    ECONOMICAL: { label: "ECONOMICAL", displayName: "En Ekonomik", className: "economical" }
};

const EPSILON = 0.000001;

const svg = document.getElementById("mapSvg");
const startSelect = document.getElementById("startSelect");
const targetSelect = document.getElementById("targetSelect");
const modeSelect = document.getElementById("modeSelect");
const calculateBtn = document.getElementById("calculateBtn");
const nextBtn = document.getElementById("nextBtn");
const autoPlayBtn = document.getElementById("autoPlayBtn");
const pauseBtn = document.getElementById("pauseBtn");
const resetBtn = document.getElementById("resetBtn");
const speedSlider = document.getElementById("speedSlider");
const speedValue = document.getElementById("speedValue");
const compareBtn = document.getElementById("compareBtn");
const resultPanel = document.getElementById("resultPanel");
const debugPanel = document.getElementById("debugPanel");
const inspectorPanel = document.getElementById("inspectorPanel");
const messageText = document.getElementById("messageText");
const edgeInfo = document.getElementById("edgeInfo");
const modeChip = document.getElementById("modeChip");
const stateChip = document.getElementById("stateChip");
const stepChip = document.getElementById("stepChip");
const timeChip = document.getElementById("timeChip");
const dockDrawer = document.getElementById("dockDrawer");
const telemetryPanel = document.getElementById("telemetryPanel");
const topPauseBtn = document.getElementById("topPauseBtn");
const topResetBtn = document.getElementById("topResetBtn");
const modeCards = document.querySelectorAll ? Array.from(document.querySelectorAll(".mode-card")) : [];

const nodeById = new Map(nodes.map((node) => [node.id, node]));
const adjacency = buildAdjacency();
const graphElements = {
    baseEdges: new Map(),
    nodes: new Map(),
    inspectedLayer: null,
    tentativeLayer: null,
    finalLayer: null
};

let simulation = {
    steps: [],
    currentStepIndex: -1,
    isPlaying: false,
    playTimer: null,
    speedMs: 720,
    mode: "FASTEST",
    start: null,
    target: null,
    finalResult: null,
    validation: null
};

function buildAdjacency() {
    const map = new Map(nodes.map((node) => [node.id, []]));

    edges.forEach((edge, index) => {
        map.get(edge.source).push({ ...edge, id: index, from: edge.source, to: edge.target });
        map.get(edge.target).push({ ...edge, id: index, from: edge.target, to: edge.source });
    });

    return map;
}

function calculateBaseTime(edge) {
    if (!edge || edge.averageSpeed <= 0) {
        return Number.POSITIVE_INFINITY;
    }

    return (edge.distance / edge.averageSpeed) * 60.0;
}

function calculateCostBreakdown(edge, mode) {
    const invalidBreakdown = {
        baseTime: Number.POSITIVE_INFINITY,
        timeCoefficient: 0,
        trafficCoefficient: 0,
        roadWorkPenalty: 0,
        accidentCoefficient: 0,
        fuelCoefficient: 0,
        trafficPenalty: 0,
        accidentPenalty: 0,
        fuelAmount: 0,
        fuelPenalty: 0,
        totalCost: Number.POSITIVE_INFINITY
    };

    if (!edge) {
        return invalidBreakdown;
    }

    const baseTime = calculateBaseTime(edge);
    if (!Number.isFinite(baseTime)) {
        return { ...invalidBreakdown, baseTime };
    }

    let timeCoefficient;
    let trafficCoefficient;
    let roadWorkPenalty;
    let accidentCoefficient;
    let fuelCoefficient;

    if (mode === "FASTEST") {
        timeCoefficient = 8.0;
        trafficCoefficient = 3.0;
        roadWorkPenalty = 4.0;
        accidentCoefficient = 1.0;
        fuelCoefficient = 5.0;
    } else if (mode === "ECONOMICAL") {
        timeCoefficient = 1.0;
        trafficCoefficient = 0.5;
        roadWorkPenalty = 1.0;
        accidentCoefficient = 0.3;
        fuelCoefficient = 100.0;
    } else if (mode === "SAFEST") {
        timeCoefficient = 1.0;
        trafficCoefficient = 0.5;
        roadWorkPenalty = 25.0;
        accidentCoefficient = 35.0;
        fuelCoefficient = 1.0;
    } else {
        return invalidBreakdown;
    }

    const trafficPenalty = baseTime * edge.trafficDensity * trafficCoefficient;
    const accidentPenalty = edge.accidentRisk * accidentCoefficient;
    const fuelAmount = (edge.distance * edge.fuelConsumption) / 100.0;
    const fuelPenalty = fuelAmount * fuelCoefficient;
    const totalCost = (baseTime * timeCoefficient)
        + trafficPenalty
        + (edge.roadWork ? roadWorkPenalty : 0.0)
        + accidentPenalty
        + fuelPenalty;

    return {
        baseTime,
        timeCoefficient,
        trafficCoefficient,
        roadWorkPenalty,
        accidentCoefficient,
        fuelCoefficient,
        trafficPenalty,
        accidentPenalty,
        fuelAmount,
        fuelPenalty,
        totalCost
    };
}

function calculateCost(edge, mode) {
    return calculateCostBreakdown(edge, mode).totalCost;
}

function dijkstra(start, target, mode) {
    const dist = new Map();
    const previous = new Map();
    const visited = new Set();

    nodes.forEach((node) => {
        dist.set(node.id, Number.POSITIVE_INFINITY);
        previous.set(node.id, null);
    });
    dist.set(start, 0);

    while (visited.size < nodes.length) {
        let current = null;
        let best = Number.POSITIVE_INFINITY;

        nodes.forEach((node) => {
            const value = dist.get(node.id);
            if (!visited.has(node.id) && value < best) {
                best = value;
                current = node.id;
            }
        });

        if (current === null || !Number.isFinite(best)) {
            break;
        }

        visited.add(current);
        if (current === target) {
            break;
        }

        adjacency.get(current).forEach((edge) => {
            if (visited.has(edge.to)) {
                return;
            }

            const nextCost = dist.get(current) + calculateCost(edge, mode);
            if (nextCost < dist.get(edge.to)) {
                dist.set(edge.to, nextCost);
                previous.set(edge.to, current);
            }
        });
    }

    if (!Number.isFinite(dist.get(target))) {
        return null;
    }

    const path = [];
    let cursor = target;
    while (cursor !== null) {
        path.unshift(cursor);
        cursor = previous.get(cursor);
    }

    const edgeRows = collectRouteEdges(path, mode);
    const totals = edgeRows.reduce((sum, row) => ({
        distance: sum.distance + row.distance,
        time: sum.time + row.edgeTime,
        fuel: sum.fuel + row.edgeFuel,
        risk: sum.risk + row.accidentRisk,
        roadWorks: sum.roadWorks + (row.roadWork ? 1 : 0),
        cost: sum.cost + row.edgeCost
    }), { distance: 0, time: 0, fuel: 0, risk: 0, roadWorks: 0, cost: 0 });

    return {
        mode,
        path,
        pathKey: path.join("-"),
        edgeRows,
        totalCost: dist.get(target),
        totalDistance: totals.distance,
        estimatedTime: totals.time,
        totalFuel: totals.fuel,
        totalRisk: totals.risk,
        roadWorkCount: totals.roadWorks,
        edgeCount: edgeRows.length
    };
}

function buildDijkstraSteps(start, target, mode) {
    const steps = [];
    const dist = new Map();
    const previous = new Map();
    const visited = new Set();
    let selectedCurrent = null;
    let selectedNeighbor = null;
    let selectedEdgeId = null;
    let finalResult = null;
    let relaxationCount = 0;
    let visitedNodeCount = 0;

    nodes.forEach((node) => {
        dist.set(node.id, Number.POSITIVE_INFINITY);
        previous.set(node.id, null);
    });
    dist.set(start, 0);

    const pushStep = (type, details = {}) => {
        const step = {
            index: steps.length,
            type,
            mode,
            current: details.current ?? selectedCurrent,
            neighbor: details.neighbor ?? selectedNeighbor,
            edgeId: details.edgeId ?? selectedEdgeId,
            distanceBefore: details.distanceBefore,
            candidateDistance: details.candidateDistance,
            edgeCost: details.edgeCost,
            formulaParts: details.formulaParts ? { ...details.formulaParts } : null,
            distancesSnapshot: new Map(dist),
            previousSnapshot: new Map(previous),
            visitedSnapshot: new Set(visited),
            pathSnapshot: details.pathSnapshot ? [...details.pathSnapshot] : [],
            message: details.message || getDefaultStepMessage(type, details.current ?? selectedCurrent, details.neighbor ?? selectedNeighbor),
            logLevel: details.logLevel || "info",
            relaxationCount,
            visitedNodeCount
        };
        steps.push(step);
        return step;
    };

    pushStep("INIT", {
        current: start,
        neighbor: target,
        message: `Initialized distances. ${getNodeLabel(start)} starts at 0 and all other nodes are infinity.`
    });

    while (visited.size < nodes.length) {
        let current = null;
        let best = Number.POSITIVE_INFINITY;

        nodes.forEach((node) => {
            const value = dist.get(node.id);
            if (!visited.has(node.id) && value < best) {
                best = value;
                current = node.id;
            }
        });

        if (current === null || !Number.isFinite(best)) {
            break;
        }

        selectedCurrent = current;
        selectedNeighbor = null;
        selectedEdgeId = null;

        pushStep("SELECT_CURRENT_NODE", {
            current,
            message: `Selected ${getNodeLabel(current)} as the unvisited node with the smallest known distance (${formatValue(best)}).`
        });

        visited.add(current);
        visitedNodeCount += 1;

        if (current === target) {
            pushStep("TARGET_REACHED", {
                current,
                message: `Target ${getNodeLabel(target)} reached with total cost ${formatValue(dist.get(target))}.`
            });
            break;
        }

        adjacency.get(current).forEach((edge) => {
            if (visited.has(edge.to)) {
                return;
            }

            selectedNeighbor = edge.to;
            selectedEdgeId = edge.id;
            const distanceBefore = dist.get(edge.to);

            pushStep("INSPECT_EDGE", {
                current,
                neighbor: edge.to,
                edgeId: edge.id,
                distanceBefore,
                message: `Inspecting edge ${getNodeLabel(current)} -> ${getNodeLabel(edge.to)}.`
            });

            const breakdown = calculateCostBreakdown(edge, mode);
            const edgeCost = breakdown.totalCost;
            const candidateDistance = dist.get(current) + edgeCost;

            pushStep("CALCULATE_EDGE_COST", {
                current,
                neighbor: edge.to,
                edgeId: edge.id,
                distanceBefore,
                candidateDistance,
                edgeCost,
                formulaParts: breakdown,
                message: `Calculated weighted edge cost ${formatValue(edgeCost)} and candidate distance ${formatValue(candidateDistance)}.`
            });

            if (Number.isFinite(edgeCost) && Number.isFinite(dist.get(current))) {
                relaxationCount += 1;

                if (candidateDistance < dist.get(edge.to)) {
                    dist.set(edge.to, candidateDistance);
                    previous.set(edge.to, current);
                    pushStep("RELAX_SUCCESS", {
                        current,
                        neighbor: edge.to,
                        edgeId: edge.id,
                        distanceBefore,
                        candidateDistance,
                        edgeCost,
                        formulaParts: breakdown,
                        message: `✅ Updated ${getNodeLabel(edge.to)} from ${formatValue(distanceBefore)} to ${formatValue(candidateDistance)}.`,
                        logLevel: "success"
                    });
                } else {
                    pushStep("RELAX_FAIL", {
                        current,
                        neighbor: edge.to,
                        edgeId: edge.id,
                        distanceBefore,
                        candidateDistance,
                        edgeCost,
                        formulaParts: breakdown,
                        message: `❌ No update for ${getNodeLabel(edge.to)} because ${formatValue(candidateDistance)} is not better than ${formatValue(distanceBefore)}.`,
                        logLevel: "failure"
                    });
                }
            }
        });

        selectedNeighbor = null;
        selectedEdgeId = null;
        pushStep("MARK_VISITED", {
            current,
            message: `${getNodeLabel(current)} is finalized and marked visited.`
        });
    }

    if (Number.isFinite(dist.get(target))) {
        const path = [];
        let cursor = target;
        while (cursor !== null) {
            path.unshift(cursor);
            cursor = previous.get(cursor);
        }

        for (let i = path.length - 1; i >= 0; i--) {
            pushStep("RECONSTRUCT_PATH", {
                current: path[i],
                pathSnapshot: path.slice(i),
                message: `Reconstructing path: ${path.slice(i).map(getNodeLabel).join(" -> ")}.`
            });
        }

        const edgeRows = collectRouteEdges(path, mode);
        finalResult = buildResultFromPath(path, mode, dist.get(target), edgeRows, {
            visitedNodeCount,
            relaxationCount
        });

        pushStep("FINAL_ROUTE", {
            current: target,
            pathSnapshot: path,
            message: `Final route ready: ${path.map(getNodeLabel).join(" -> ")}.`
        });
    }

    const validation = validateStepResultAgainstDijkstra(start, target, mode, finalResult);
    steps.validation = validation;
    steps.finalResult = finalResult;
    return steps;
}

function validateStepResultAgainstDijkstra(start, target, mode, finalResult) {
    const reference = dijkstra(start, target, mode);
    const stepPath = finalResult ? finalResult.path : null;
    const referencePath = reference ? reference.path : null;
    const pathMatches = arraysEqual(stepPath || [], referencePath || []);
    const costMatches = finalResult && reference
        ? Math.abs(finalResult.totalCost - reference.totalCost) <= EPSILON
        : finalResult === reference;
    const ok = pathMatches && costMatches;

    if (!ok) {
        console.warn("[Dijkstra step validation mismatch]", {
            start,
            target,
            mode,
            stepPath,
            referencePath,
            stepCost: finalResult ? finalResult.totalCost : null,
            referenceCost: reference ? reference.totalCost : null
        });
    }

    return {
        ok,
        pathMatches,
        costMatches,
        stepPath: stepPath ? [...stepPath] : null,
        referencePath: referencePath ? [...referencePath] : null,
        stepCost: finalResult ? finalResult.totalCost : null,
        referenceCost: reference ? reference.totalCost : null
    };
}

function buildResultFromPath(path, mode, totalCost, edgeRows, counters = {}) {
    const totals = edgeRows.reduce((sum, row) => ({
        distance: sum.distance + row.distance,
        time: sum.time + row.edgeTime,
        fuel: sum.fuel + row.edgeFuel,
        risk: sum.risk + row.accidentRisk,
        roadWorks: sum.roadWorks + (row.roadWork ? 1 : 0),
        cost: sum.cost + row.edgeCost
    }), { distance: 0, time: 0, fuel: 0, risk: 0, roadWorks: 0, cost: 0 });

    return {
        mode,
        path: [...path],
        pathKey: path.join("-"),
        edgeRows: edgeRows.map((row) => ({ ...row })),
        totalCost,
        totalDistance: totals.distance,
        estimatedTime: totals.time,
        totalFuel: totals.fuel,
        totalRisk: totals.risk,
        roadWorkCount: totals.roadWorks,
        edgeCount: edgeRows.length,
        visitedNodeCount: counters.visitedNodeCount || 0,
        relaxationCount: counters.relaxationCount || 0
    };
}

function arraysEqual(a, b) {
    if (!a || !b || a.length !== b.length) {
        return false;
    }

    return a.every((value, index) => value === b[index]);
}

function getDefaultStepMessage(type, current, neighbor) {
    const currentText = current !== null && current !== undefined ? getNodeLabel(current) : "none";
    const neighborText = neighbor !== null && neighbor !== undefined ? getNodeLabel(neighbor) : "none";
    return `${type}: current=${currentText}, neighbor=${neighborText}.`;
}

function collectRouteEdges(path, mode) {
    const rows = [];

    for (let i = 0; i < path.length - 1; i++) {
        const source = path[i];
        const target = path[i + 1];
        const edge = findEdge(source, target);

        if (edge) {
            const breakdown = calculateCostBreakdown(edge, mode);
            rows.push({
                edgeId: edge.id,
                source,
                target,
                sourceName: nodeById.get(source).name,
                targetName: nodeById.get(target).name,
                distance: edge.distance,
                averageSpeed: edge.averageSpeed,
                trafficDensity: edge.trafficDensity,
                roadWork: edge.roadWork,
                accidentRisk: edge.accidentRisk,
                fuelConsumption: edge.fuelConsumption,
                edgeCost: breakdown.totalCost,
                edgeTime: calculateBaseTime(edge),
                edgeFuel: (edge.distance * edge.fuelConsumption) / 100.0,
                formulaParts: { ...breakdown }
            });
        }
    }

    return rows;
}

function findEdge(a, b) {
    const index = edges.findIndex((edge) =>
        (edge.source === a && edge.target === b) ||
        (edge.source === b && edge.target === a)
    );

    return index === -1 ? null : { ...edges[index], id: index };
}

function populateSelects() {
    nodes.forEach((node) => {
        const label = `${node.id} - ${node.name}`;
        startSelect.add(new Option(label, String(node.id)));
        targetSelect.add(new Option(label, String(node.id)));
    });

    startSelect.value = "0";
    targetSelect.value = "17";
}

function renderMap(results = []) {
    svg.innerHTML = "";
    graphElements.baseEdges.clear();
    graphElements.nodes.clear();

    const baseLayer = createSvgElement("g", { class: "base-layer" });
    graphElements.inspectedLayer = createSvgElement("g", { class: "inspected-layer" });
    graphElements.tentativeLayer = createSvgElement("g", { class: "tentative-layer" });
    graphElements.finalLayer = createSvgElement("g", { class: "final-route-layer" });
    const nodeLayer = createSvgElement("g", { class: "node-layer" });
    const labelLayer = createSvgElement("g", { class: "label-layer" });

    edges.forEach((edge, index) => {
        const source = nodeById.get(edge.source);
        const target = nodeById.get(edge.target);
        const line = createSvgElement("line", {
            class: "base-edge",
            "data-edge-id": String(index),
            x1: source.x,
            y1: source.y,
            x2: target.x,
            y2: target.y
        });

        line.addEventListener("click", () => showEdgeInfo({ ...edge, id: index }));
        line.addEventListener("mouseenter", () => showEdgeInfo({ ...edge, id: index }));
        graphElements.baseEdges.set(index, line);
        baseLayer.appendChild(line);
    });

    nodes.forEach((node) => {
        const group = createSvgElement("g", {
            class: "node",
            "data-node-id": String(node.id)
        });
        group.appendChild(createSvgElement("title", {}, `${node.id} - ${node.name}`));
        group.appendChild(createSvgElement("circle", {
            class: "node-dot",
            cx: node.x,
            cy: node.y,
            r: 9
        }));
        graphElements.nodes.set(node.id, group);
        nodeLayer.appendChild(group);

        const labelText = `${node.id} ${node.name}`;
        const labelWidth = Math.max(34, labelText.length * 6.2 + 10);
        const labelGroup = createSvgElement("g", { class: "label" });
        labelGroup.appendChild(createSvgElement("rect", {
            class: "node-label-bg",
            x: node.x + 11,
            y: node.y - 26,
            width: labelWidth,
            height: 17,
            rx: 4
        }));
        labelGroup.appendChild(createSvgElement("text", {
            class: "node-label",
            x: node.x + 16,
            y: node.y - 13
        }, labelText));
        labelLayer.appendChild(labelGroup);
    });

    svg.appendChild(baseLayer);
    svg.appendChild(graphElements.tentativeLayer);
    svg.appendChild(graphElements.inspectedLayer);
    svg.appendChild(graphElements.finalLayer);
    svg.appendChild(nodeLayer);
    svg.appendChild(labelLayer);

    if (results.length > 0) {
        renderComparisonRoutes(results);
    } else {
        applyIdleSelectionHighlights();
    }
}

function applyIdleSelectionHighlights() {
    if (!graphElements.nodes.size) {
        return;
    }

    const start = Number(startSelect.value);
    const target = Number(targetSelect.value);
    graphElements.nodes.forEach((nodeElement) => {
        nodeElement.classList.remove("node--start", "node--target", "node--idle-focus");
    });
    markNode(start, "node--start");
    markNode(start, "node--idle-focus");
    markNode(target, "node--target");
    markNode(target, "node--idle-focus");
}

function renderComparisonRoutes(results) {
    clearLayer(graphElements.finalLayer);
    results.forEach((result, resultIndex) => {
        const mode = modes[result.mode];
        result.edgeRows.forEach((row) => {
            const line = createEdgeLine(row.edgeId, `route-edge comparison-edge ${mode.className}`, {
                "stroke-width": String(8 - Math.min(resultIndex, 2) * 2),
                "stroke-dasharray": resultIndex === 1 ? "12 7" : resultIndex === 2 ? "4 8" : ""
            });
            graphElements.finalLayer.appendChild(line);
        });
    });
}

function applyStep() {
    const step = simulation.steps[simulation.currentStepIndex] || null;
    resetGraphState();

    if (!step) {
        renderInspector(null);
        renderStepLog();
        updateStatusChips("IDLE");
        updateControlState();
        return;
    }

    markNode(simulation.start, "node--start");
    markNode(simulation.target, "node--target");
    step.visitedSnapshot.forEach((nodeId) => markNode(nodeId, "node--visited"));

    if (step.type !== "FINAL_ROUTE") {
        renderTentativeEdges(step.previousSnapshot);
    }

    if (step.current !== null && step.current !== undefined) {
        markNode(step.current, "node--current");
    }

    if (step.neighbor !== null && step.neighbor !== undefined) {
        markNode(step.neighbor, "node--candidate");
    }

    if (step.edgeId !== null && step.edgeId !== undefined && ["INSPECT_EDGE", "CALCULATE_EDGE_COST", "RELAX_SUCCESS", "RELAX_FAIL"].includes(step.type)) {
        graphElements.inspectedLayer.appendChild(createEdgeLine(step.edgeId, "state-edge inspected-edge"));
    }

    if (step.type === "RELAX_SUCCESS" && step.neighbor !== null && step.neighbor !== undefined) {
        markNode(step.neighbor, "node--success");
    }

    if (step.type === "RELAX_FAIL" && step.neighbor !== null && step.neighbor !== undefined) {
        markNode(step.neighbor, "node--failure");
    }

    if (step.type === "RECONSTRUCT_PATH") {
        renderReconstructionPath(step.pathSnapshot);
        step.pathSnapshot.forEach((nodeId) => markNode(nodeId, "node--path"));
    }

    if (step.type === "FINAL_ROUTE") {
        renderFinalRoute(step.pathSnapshot, simulation.mode);
        step.pathSnapshot.forEach((nodeId) => markNode(nodeId, "node--path"));
        renderResults([simulation.finalResult], simulation.start, simulation.target);
        if (simulation.playTimer) {
            window.clearInterval(simulation.playTimer);
            simulation.playTimer = null;
        }
        simulation.isPlaying = false;
        autoPlayBtn.classList.remove("is-active");
        if (dockDrawer) {
            dockDrawer.open = true;
        }
    }

    renderInspector(step);
    renderStepLog();
    renderTelemetry(step);
    updateStatusChips(step.type);
    updateControlState();
}

function resetGraphState() {
    clearLayer(graphElements.inspectedLayer);
    clearLayer(graphElements.tentativeLayer);
    clearLayer(graphElements.finalLayer);
    graphElements.nodes.forEach((nodeElement) => {
        nodeElement.setAttribute("class", "node");
    });
}

function renderTentativeEdges(previousSnapshot) {
    previousSnapshot.forEach((from, to) => {
        if (from === null || from === undefined) {
            return;
        }
        const edge = findEdge(from, to);
        if (edge) {
            graphElements.tentativeLayer.appendChild(createEdgeLine(edge.id, "state-edge tentative-edge"));
        }
    });
}

function renderReconstructionPath(path) {
    for (let i = 0; i < path.length - 1; i++) {
        const edge = findEdge(path[i], path[i + 1]);
        if (edge) {
            graphElements.finalLayer.appendChild(createEdgeLine(edge.id, "state-edge reconstruct-edge"));
        }
    }
}

function renderFinalRoute(path, mode) {
    clearLayer(graphElements.finalLayer);
    for (let i = 0; i < path.length - 1; i++) {
        const edge = findEdge(path[i], path[i + 1]);
        if (edge) {
            const line = createEdgeLine(edge.id, `route-edge final-edge ${modes[mode].className}`);
            graphElements.finalLayer.appendChild(line);
            const length = line.getTotalLength ? line.getTotalLength() : 400;
            line.style.setProperty("--route-length", String(length));
            line.setAttribute("stroke-dasharray", String(length));
            line.setAttribute("stroke-dashoffset", String(length));
        }
    }
}

function createEdgeLine(edgeId, className, extraAttrs = {}) {
    const edge = edges[edgeId];
    const source = nodeById.get(edge.source);
    const target = nodeById.get(edge.target);
    return createSvgElement("line", {
        class: className,
        "data-edge-id": String(edgeId),
        x1: source.x,
        y1: source.y,
        x2: target.x,
        y2: target.y,
        ...extraAttrs
    });
}

function markNode(nodeId, className) {
    const nodeElement = graphElements.nodes.get(nodeId);
    if (!nodeElement) {
        return;
    }
    nodeElement.classList.add(className);
}

function clearLayer(layer) {
    if (layer) {
        layer.innerHTML = "";
    }
}

function showEdgeInfo(edge) {
    const source = nodeById.get(edge.source);
    const target = nodeById.get(edge.target);

    edgeInfo.textContent =
        `${source.id} - ${source.name} <-> ${target.id} - ${target.name} | ` +
        `distance: ${format(edge.distance)} km, averageSpeed: ${format(edge.averageSpeed)} km/h, ` +
        `trafficDensity: ${format(edge.trafficDensity)}, roadWork: ${edge.roadWork}, ` +
        `accidentRisk: ${format(edge.accidentRisk)}, fuelConsumption: ${format(edge.fuelConsumption)}`;
}

function calculateSingle() {
    startSimulation();
}

function startSimulation() {
    prepareSimulation(true);
}

function prepareSimulation(shouldPlay) {
    const start = Number(startSelect.value);
    const target = Number(targetSelect.value);
    const mode = modeSelect.value;

    if (!validateSelection(start, target)) {
        return false;
    }

    pauseSimulation();
    simulation.speedMs = getSpeedMs();
    simulation.start = start;
    simulation.target = target;
    simulation.mode = mode;
    simulation.steps = buildDijkstraSteps(start, target, mode);
    simulation.currentStepIndex = 0;
    simulation.finalResult = simulation.steps.finalResult || null;
    simulation.validation = simulation.steps.validation || null;

    if (!simulation.finalResult) {
        showNoRoute();
        return false;
    }

    renderMap();
    resultPanel.innerHTML = `<p class="empty-state">The final route will appear only when the simulation reaches FINAL_ROUTE.</p>`;
    debugPanel.innerHTML = "";
    if (dockDrawer) {
        dockDrawer.open = false;
    }
    messageText.textContent = shouldPlay
        ? `${modes[mode].label} theatre is playing. Pause for manual stepping.`
        : `${modes[mode].label} simulation initialized. Use Next Step or Auto Play.`;
    applyStep();
    if (shouldPlay) {
        autoPlay();
    }
    return true;
}

function nextStep() {
    if (simulation.isPlaying) {
        return;
    }

    advanceOneStep();
}

function advanceOneStep() {
    if (simulation.steps.length === 0) {
        prepareSimulation(false);
        return;
    }

    if (simulation.currentStepIndex < simulation.steps.length - 1) {
        simulation.currentStepIndex += 1;
        applyStep();
    } else {
        pauseSimulation();
        updateControlState();
    }
}

function autoPlay() {
    if (simulation.steps.length === 0) {
        startSimulation();
    }

    if (simulation.steps.length === 0 || simulation.isPlaying) {
        return;
    }

    simulation.isPlaying = true;
    autoPlayBtn.classList.add("is-active");
    updateControlState();
    window.setTimeout(() => {
        if (simulation.isPlaying && simulation.currentStepIndex < simulation.steps.length - 1) {
            advanceOneStep();
        }
    }, Math.min(220, simulation.speedMs));
    simulation.playTimer = window.setInterval(() => {
        if (simulation.currentStepIndex >= simulation.steps.length - 1) {
            pauseSimulation();
            return;
        }
        advanceOneStep();
    }, simulation.speedMs);
}

function pauseSimulation() {
    if (simulation.playTimer) {
        window.clearInterval(simulation.playTimer);
        simulation.playTimer = null;
    }
    simulation.isPlaying = false;
    if (autoPlayBtn) {
        autoPlayBtn.classList.remove("is-active");
    }
    updateControlState();
}

function resetSimulation() {
    pauseSimulation();
    simulation = {
        steps: [],
        currentStepIndex: -1,
        isPlaying: false,
        playTimer: null,
        speedMs: getSpeedMs(),
        mode: modeSelect.value,
        start: Number(startSelect.value),
        target: Number(targetSelect.value),
        finalResult: null,
        validation: null
    };
    renderMap();
    renderInspector(null);
    renderStepLog();
    renderTelemetry(null);
    resultPanel.innerHTML = `<p class="empty-state">Select a route and start the simulation.</p>`;
    debugPanel.innerHTML = `<p class="empty-state">No algorithm steps yet.</p>`;
    if (dockDrawer) {
        dockDrawer.open = false;
    }
    messageText.textContent = "Simulation reset. Final route is hidden.";
    updateStatusChips("IDLE");
    updateControlState();
}

function compareAll() {
    pauseSimulation();
    const start = Number(startSelect.value);
    const target = Number(targetSelect.value);

    if (!validateSelection(start, target)) {
        return;
    }

    const results = ["FASTEST", "SAFEST", "ECONOMICAL"]
        .map((mode) => dijkstra(start, target, mode))
        .filter(Boolean);

    if (results.length === 0) {
        showNoRoute();
        return;
    }

    renderMap(results);
    renderResults(results, start, target);
    renderDebug(results);
    renderTelemetry(null);
    if (dockDrawer) {
        dockDrawer.open = true;
    }
    renderInspector(null);
    renderComparisonMessage(results, start, target);
    updateStatusChips("COMPARE");
    updateControlState();
}

function validateSelection(start, target) {
    if (start === target) {
        messageText.textContent = "Baslangic ve hedef ayni olamaz.";
        resultPanel.innerHTML = `<p class="empty-state">Farkli iki dugum secin.</p>`;
        debugPanel.innerHTML = "";
        renderMap();
        return false;
    }

    return true;
}

function showNoRoute() {
    messageText.textContent = "Rota bulunamadi.";
    resultPanel.innerHTML = `<p class="empty-state">Rota bulunamadi.</p>`;
    debugPanel.innerHTML = "";
    renderMap();
}

function renderResults(results, start, target) {
    const directEdge = findEdge(start, target);
    const directText = directEdge
        ? `<p><strong>Dogrudan kenar:</strong> Var (${format(directEdge.distance)} km)</p>`
        : "";

    resultPanel.innerHTML = directText + results.map((result) => {
        const mode = modes[result.mode];
        const pathText = result.path.map((id) => `${id} - ${nodeById.get(id).name}`).join(" -> ");

        return `
            <section class="result-card ${mode.className}">
                <h3>${mode.label} <span>${mode.displayName}</span></h3>
                <p class="route-path">${pathText}</p>
                <div class="route-metrics">
                    <span><small>Toplam Maliyet</small><strong>${format(result.totalCost)}</strong></span>
                    <span><small>Tahmini Sure</small><strong>${format(result.estimatedTime)} dk</strong></span>
                    <span><small>Mesafe</small><strong>${format(result.totalDistance)} km</strong></span>
                    <span><small>Kenar</small><strong>${result.edgeCount}</strong></span>
                </div>
            </section>
        `;
    }).join("");
}

function renderDebug(results) {
    const rows = results.flatMap((result) => result.edgeRows.map((row) => ({ ...row, mode: result.mode })));

    if (rows.length === 0) {
        debugPanel.innerHTML = `<p class="empty-state">Debug verisi yok.</p>`;
        return;
    }

    debugPanel.innerHTML = `
        <table>
            <thead>
                <tr>
                    <th>Mod</th>
                    <th>Kaynak</th>
                    <th>Hedef</th>
                    <th>distance</th>
                    <th>averageSpeed</th>
                    <th>trafficDensity</th>
                    <th>roadWork</th>
                    <th>accidentRisk</th>
                    <th>fuelConsumption</th>
                    <th>edge cost</th>
                    <th>edge time</th>
                    <th>edge fuel</th>
                </tr>
            </thead>
            <tbody>
                ${rows.map((row) => `
                    <tr>
                        <td>${modes[row.mode].label}</td>
                        <td>${row.source} - ${row.sourceName}</td>
                        <td>${row.target} - ${row.targetName}</td>
                        <td>${format(row.distance)}</td>
                        <td>${format(row.averageSpeed)}</td>
                        <td>${format(row.trafficDensity)}</td>
                        <td>${row.roadWork}</td>
                        <td>${format(row.accidentRisk)}</td>
                        <td>${format(row.fuelConsumption)}</td>
                        <td>${format(row.edgeCost)}</td>
                        <td>${format(row.edgeTime)}</td>
                        <td>${format(row.edgeFuel)}</td>
                    </tr>
                `).join("")}
            </tbody>
        </table>
    `;
}

function renderInspector(step) {
    if (!step) {
        inspectorPanel.innerHTML = `
            <section class="inspector-card">
                <span class="badge">READY</span>
                <h3>Simulasyon baslamaya hazir.</h3>
                <p>Mevcut dugum, incelenen komsu, mesafe karsilastirmasi ve karar sonucu burada canli olarak gosterilecek.</p>
                <p>Final rota yalnizca FINAL_ROUTE asamasinda ortaya cikar.</p>
            </section>
            <section class="metric-grid">
                <div class="metric"><span>Mevcut asama</span><strong>IDLE</strong></div>
                <div class="metric"><span>Mevcut dugum</span><strong>n/a</strong></div>
                <div class="metric"><span>Incelenen komsu</span><strong>n/a</strong></div>
                <div class="metric"><span>Karar</span><strong>bekliyor</strong></div>
            </section>
            <section class="formula-grid">
                <div class="formula-item"><span>🕒 Temel Sure</span><strong>n/a</strong></div>
                <div class="formula-item"><span>🚦 Trafik Cezasi</span><strong>n/a</strong></div>
                <div class="formula-item"><span>🚧 Yol Calismasi</span><strong>n/a</strong></div>
                <div class="formula-item"><span>⚠️ Kaza Riski</span><strong>n/a</strong></div>
                <div class="formula-item"><span>⛽ Yakit Tuketimi</span><strong>n/a</strong></div>
                <div class="formula-item"><span>Σ Toplam Yol Maliyeti</span><strong>n/a</strong></div>
            </section>
        `;
        return;
    }

    const currentDistance = step.current !== null && step.current !== undefined
        ? step.distancesSnapshot.get(step.current)
        : Number.POSITIVE_INFINITY;
    const neighborDistance = step.neighbor !== null && step.neighbor !== undefined
        ? step.distancesSnapshot.get(step.neighbor)
        : Number.POSITIVE_INFINITY;
    const decisionClass = step.logLevel === "success" ? "decision-success" : step.logLevel === "failure" ? "decision-failure" : "";
    const formula = step.formulaParts;

    inspectorPanel.innerHTML = `
        <section class="inspector-card">
            <span class="badge">${step.type}</span>
            <h3>${escapeHtml(getPhaseTitle(step.type))}</h3>
            <div class="progress-dots">${renderProgressDots(step)}</div>
            <p><strong>Mevcut Dugum:</strong> ${formatNode(step.current)}</p>
            <p><strong>Incelenen Komsu:</strong> ${formatNode(step.neighbor)}</p>
            <p class="${decisionClass}"><strong>Karar:</strong> ${escapeHtml(getDecisionText(step))}</p>
        </section>

        <section class="metric-grid">
            <div class="metric"><span>Mevcut mesafe</span><strong>${formatValue(currentDistance)}</strong></div>
            <div class="metric"><span>Komsu mesafesi</span><strong>${formatValue(neighborDistance)}</strong></div>
            <div class="metric"><span>Eski mesafe</span><strong>${formatValue(step.distanceBefore)}</strong></div>
            <div class="metric"><span>Yeni mesafe</span><strong>${formatValue(step.candidateDistance)}</strong></div>
            <div class="metric"><span>Kenar maliyeti</span><strong>${formatValue(step.edgeCost)}</strong></div>
            <div class="metric"><span>Ziyaret edilen</span><strong>${step.visitedSnapshot.size}</strong></div>
        </section>

        ${formula ? `
            <section class="formula-grid">
                <div class="formula-item"><span>🕒 Temel Sure</span><strong>${formatValue(formula.baseTime)}</strong></div>
                <div class="formula-item"><span>🚦 Trafik Cezasi</span><strong>${formatValue(formula.trafficPenalty)}</strong></div>
                <div class="formula-item"><span>🚧 Yol Calismasi</span><strong>${formatValue(formula.roadWorkPenalty)}</strong></div>
                <div class="formula-item"><span>⚠️ Kaza Riski</span><strong>${formatValue(formula.accidentPenalty)}</strong></div>
                <div class="formula-item"><span>⛽ Yakit Tuketimi</span><strong>${formatValue(formula.fuelPenalty)}</strong></div>
                <div class="formula-item"><span>Σ Toplam Yol Maliyeti</span><strong>${formatValue(formula.totalCost)}</strong></div>
            </section>
        ` : ""}
    `;
}

function renderStepLog() {
    if (simulation.steps.length === 0) {
        debugPanel.innerHTML = `<p class="empty-state">Simulasyon olaylari burada zaman cizelgesi olarak gorunecek.</p>`;
        return;
    }

    const startIndex = Math.max(0, simulation.currentStepIndex - 4);
    const visibleSteps = simulation.steps.slice(startIndex, simulation.currentStepIndex + 1);
    debugPanel.innerHTML = `
        <div class="timeline-log">
            ${visibleSteps.map((step) => `
                <div class="timeline-row ${getTimelineClass(step)} ${step.index === simulation.currentStepIndex ? "is-current" : ""}">
                    <span class="event-dot"></span>
                    <span class="timeline-time">${formatElapsed(step.index)}</span>
                    <span class="timeline-message">${escapeHtml(getCompactStepMessage(step))}</span>
                    <span>›</span>
                </div>
            `).join("")}
        </div>
    `;
}

function renderTelemetry(step) {
    if (!telemetryPanel) {
        return;
    }

    if (!step) {
        telemetryPanel.innerHTML = `
            <section class="telemetry-section">
                <h3>GECICI MESAFELER</h3>
                <p class="empty-state">Dijkstra mesafe tablosu simulasyon baslayinca burada dolacak.</p>
            </section>
            <section class="telemetry-section">
                <h3>ZIYARET EDILEN DUGUMLER</h3>
                <div class="visited-pills"><span class="visited-pill">0</span><span class="visited-pill">...</span></div>
            </section>
        `;
        return;
    }

    const candidateIds = nodes
        .map((node) => ({ id: node.id, distance: step.distancesSnapshot.get(node.id) }))
        .filter((item) => Number.isFinite(item.distance) && !step.visitedSnapshot.has(item.id))
        .sort((a, b) => a.distance - b.distance)
        .slice(0, 5);
    const visitedIds = Array.from(step.visitedSnapshot).slice(-9);

    telemetryPanel.innerHTML = `
        <section class="telemetry-section">
            <h3>GECICI MESAFELER</h3>
            <div class="distance-pills">
                ${candidateIds.map((item) => `
                    <div class="distance-pill ${item.id === step.neighbor ? "active" : ""}">
                        <strong>${item.id}</strong>
                        <span>${escapeHtml(nodeById.get(item.id).name)}</span>
                        <span>${formatValue(item.distance)}</span>
                    </div>
                `).join("") || `<p class="empty-state">Gecici mesafe yok.</p>`}
                ${candidateIds.length >= 5 ? `<div class="distance-pill"><strong>...</strong><span>digerleri</span></div>` : ""}
            </div>
        </section>
        <section class="telemetry-section">
            <h3>ZIYARET EDILEN DUGUMLER</h3>
            <div class="visited-pills">
                ${visitedIds.map((id) => `<span class="visited-pill ${id === step.current ? "current" : ""}">${id}</span>`).join("") || `<span class="visited-pill">-</span>`}
                ${step.visitedSnapshot.size > visitedIds.length ? `<span class="visited-pill">...</span>` : ""}
            </div>
        </section>
    `;
}

function updateStatusChips(state) {
    const mode = modes[modeSelect.value];
    const currentStep = simulation.currentStepIndex + 1 < 0 ? 0 : simulation.currentStepIndex + 1;
    modeChip.className = `status-chip mode ${mode.className}`;
    modeChip.innerHTML = `${mode.label}<br><small>${mode.displayName}</small>`;
    stateChip.innerHTML = `${getStateLabel(state)}<br><small>${simulation.isPlaying ? "Otomatik oynatma" : "Manuel kontrol"}</small>`;
    stepChip.innerHTML = `ADIM<br><small>${currentStep} / ${simulation.steps.length}</small>`;
    if (timeChip) {
        timeChip.innerHTML = `SURE<br><small>${formatElapsed(Math.max(0, currentStep - 1))}</small>`;
    }
    updateModeCards();
}

function updateControlState() {
    const hasSteps = simulation.steps.length > 0;
    const atEnd = hasSteps && simulation.currentStepIndex >= simulation.steps.length - 1;
    nextBtn.disabled = simulation.isPlaying || (hasSteps && atEnd);
    autoPlayBtn.disabled = simulation.isPlaying || (hasSteps && atEnd);
    pauseBtn.disabled = !simulation.isPlaying;
    if (topPauseBtn) {
        topPauseBtn.disabled = !simulation.isPlaying;
    }
}

function getDecisionText(step) {
    if (step.type === "RELAX_SUCCESS") {
        return "✅ successful relaxation";
    }
    if (step.type === "RELAX_FAIL") {
        return "❌ no update";
    }
    if (step.type === "FINAL_ROUTE") {
        return "Final route is now revealed.";
    }
    return "Inspect the current algorithm event.";
}

function getSpeedMs() {
    const multiplier = Number(speedSlider.value) || 1;
    return Math.max(120, Math.round(650 / multiplier));
}

function updateModeCards() {
    modeCards.forEach((card) => {
        card.classList.toggle("is-selected", card.dataset.mode === modeSelect.value);
    });
}

function getStateLabel(state) {
    if (state === "IDLE") {
        return "SIMULASYON HAZIR";
    }
    if (state === "COMPARE") {
        return "MODLAR KARSILASTIRILDI";
    }
    if (state === "FINAL_ROUTE") {
        return "ROTA TAMAMLANDI";
    }
    if (simulation.isPlaying) {
        return "SIMULASYON CALISIYOR";
    }
    return "SIMULASYON DURAKLATILDI";
}

function formatElapsed(stepIndex) {
    const seconds = Math.max(0, Math.round(stepIndex * 0.5));
    const minutes = Math.floor(seconds / 60);
    const remainingSeconds = seconds % 60;
    return `00:${String(minutes).padStart(2, "0")}:${String(remainingSeconds).padStart(2, "0")}`;
}

function getTimelineClass(step) {
    if (step.logLevel === "success") {
        return "success";
    }
    if (step.logLevel === "failure") {
        return "failure";
    }
    if (step.type === "INSPECT_EDGE" || step.type === "CALCULATE_EDGE_COST") {
        return "inspect";
    }
    if (step.type === "SELECT_CURRENT_NODE" || step.type === "TARGET_REACHED") {
        return "current";
    }
    return "";
}

function getCompactStepMessage(step) {
    if (step.type === "SELECT_CURRENT_NODE") {
        return `${formatNode(step.current)} dugumu secildi`;
    }
    if (step.type === "INSPECT_EDGE") {
        return `${formatNode(step.neighbor)} komsusu incelendi`;
    }
    if (step.type === "CALCULATE_EDGE_COST") {
        return `Yol maliyeti hesaplandi: ${formatValue(step.edgeCost)}`;
    }
    if (step.type === "RELAX_SUCCESS") {
        return `Mesafe guncellendi: ${formatValue(step.distanceBefore)} -> ${formatValue(step.candidateDistance)}`;
    }
    if (step.type === "RELAX_FAIL") {
        return `Guncelleme yok: ${formatValue(step.candidateDistance)}`;
    }
    if (step.type === "FINAL_ROUTE") {
        return "Final rota cizildi";
    }
    return step.message;
}

function getPhaseTitle(type) {
    const titles = {
        INIT: "Baslatma",
        SELECT_CURRENT_NODE: "Mevcut Dugum Secimi",
        INSPECT_EDGE: "Komsu Yol Inceleme",
        CALCULATE_EDGE_COST: "Yol Maliyeti Hesaplama",
        RELAX_SUCCESS: "Mesafe Guncellendi",
        RELAX_FAIL: "Guncelleme Yapilmadi",
        MARK_VISITED: "Dugum Kesinlesti",
        TARGET_REACHED: "Hedefe Ulasildi",
        RECONSTRUCT_PATH: "Rota Geri Kuruluyor",
        FINAL_ROUTE: "Final Rota"
    };
    return titles[type] || type;
}

function renderProgressDots(step) {
    const phases = ["INIT", "SELECT_CURRENT_NODE", "INSPECT_EDGE", "CALCULATE_EDGE_COST", "RELAX_SUCCESS", "MARK_VISITED", "FINAL_ROUTE"];
    const activeIndex = Math.max(0, phases.indexOf(step.type));
    return phases.map((phase, index) => `<span class="${index <= activeIndex ? "is-on" : ""}" title="${phase}"></span>`).join("");
}

function renderComparisonMessage(results, start, target) {
    const uniquePaths = new Set(results.map((result) => result.pathKey));
    const directEdge = findEdge(start, target);
    const prefix = directEdge
        ? `Dogrudan baslangic-hedef kenari var (${format(directEdge.distance)} km). `
        : "Dogrudan baslangic-hedef kenari yok. ";

    if (uniquePaths.size === 1 && results.length === 3) {
        messageText.textContent =
            prefix + "Uc mod da ayni rotayi secti. Bu durum harita verisinde yeterli trade-off olmadigini gosterebilir.";
    } else if (uniquePaths.size === 3 && results.length === 3) {
        messageText.textContent =
            prefix + "Modlar farkli rotalar uretmistir. Harita verisi ayrismayi gosteriyor.";
    } else {
        messageText.textContent =
            prefix + "Modlardan bazilari ayni rotayi, bazilari farkli rotayi secti.";
    }
}

function createSvgElement(tag, attrs, text) {
    const element = document.createElementNS("http://www.w3.org/2000/svg", tag);
    Object.entries(attrs || {}).forEach(([key, value]) => {
        if (value !== "") {
            element.setAttribute(key, value);
        }
    });
    if (text !== undefined) {
        element.textContent = text;
    }
    return element;
}

function getNodeLabel(id) {
    const node = nodeById.get(id);
    return node ? `${node.id} - ${node.name}` : "none";
}

function formatNode(id) {
    return id === null || id === undefined ? "none" : getNodeLabel(id);
}

function formatValue(value) {
    if (value === undefined || value === null) {
        return "n/a";
    }

    if (value === Number.POSITIVE_INFINITY || value === Number.NEGATIVE_INFINITY || !Number.isFinite(value)) {
        return "∞";
    }

    return Number(value).toFixed(2);
}

function format(value) {
    return formatValue(value);
}

function escapeHtml(value) {
    return String(value)
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;")
        .replace(/"/g, "&quot;")
        .replace(/'/g, "&#039;");
}

populateSelects();
simulation.speedMs = getSpeedMs();
speedValue.textContent = `${Number(speedSlider.value).toFixed(2)}x`;
renderMap();
renderInspector(null);
renderStepLog();
renderTelemetry(null);
resultPanel.innerHTML = `<p class="empty-state">Final veya gecici en iyi rota burada ozetlenecek.</p>`;
updateStatusChips("IDLE");
updateControlState();

calculateBtn.addEventListener("click", calculateSingle);
nextBtn.addEventListener("click", nextStep);
autoPlayBtn.addEventListener("click", autoPlay);
pauseBtn.addEventListener("click", pauseSimulation);
resetBtn.addEventListener("click", resetSimulation);
compareBtn.addEventListener("click", compareAll);
if (topPauseBtn) {
    topPauseBtn.addEventListener("click", pauseSimulation);
}
if (topResetBtn) {
    topResetBtn.addEventListener("click", resetSimulation);
}
modeSelect.addEventListener("change", () => {
    simulation.mode = modeSelect.value;
    if (simulation.isPlaying || simulation.steps.length > 0) {
        resetSimulation();
    }
    updateModeCards();
    updateStatusChips("IDLE");
});
startSelect.addEventListener("change", () => {
    if (simulation.isPlaying || simulation.steps.length > 0) {
        resetSimulation();
    }
    applyIdleSelectionHighlights();
});
targetSelect.addEventListener("change", () => {
    if (simulation.isPlaying || simulation.steps.length > 0) {
        resetSimulation();
    }
    applyIdleSelectionHighlights();
});
modeCards.forEach((card) => {
    card.addEventListener("click", () => {
        modeSelect.value = card.dataset.mode;
        simulation.mode = modeSelect.value;
        if (simulation.isPlaying || simulation.steps.length > 0) {
            resetSimulation();
        }
        updateModeCards();
        updateStatusChips("IDLE");
    });
});
speedSlider.addEventListener("input", () => {
    simulation.speedMs = getSpeedMs();
    speedValue.textContent = `${Number(speedSlider.value).toFixed(2)}x`;
    if (simulation.isPlaying) {
        pauseSimulation();
        autoPlay();
    }
});

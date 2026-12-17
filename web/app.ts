declare const L: any;

interface LocationRecord {
  id: number;
  name: string;
  latitude: number;
  longitude: number;
}

interface RouteResult {
  algorithm: string;
  cost_mode: string;
  start_id: number;
  destination_id: number;
  found: boolean;
  cost: number;
  distance_m: number;
  time_s: number;
  vertices_expanded: number;
  route: LocationRecord[];
}

interface RoadRecord {
  road_id: number;
  from_id: number;
  to_id: number;
  one_way: boolean;
  status: number;
}

interface LocalGraphNetwork {
  locations: LocationRecord[];
  roads: RoadRecord[];
}

interface LocalRouteDefinition {
  points: LocationRecord[];
  color: string;
}

const projectBounds = L.latLngBounds([
  [31.4200, 74.2400],
  [31.4750, 74.3250]
]);
const map = L.map("map", {
  maxBounds: projectBounds,
  maxBoundsViscosity: 1.0,
  minZoom: 12,
  maxZoom: 19,
  zoomSnap: 0.25
}).fitBounds(projectBounds, { padding: [4, 4] });

const localGraphSvg = document.createElementNS("http://www.w3.org/2000/svg", "svg");
localGraphSvg.id = "local-graph-map";
localGraphSvg.setAttribute("aria-label", "Local GeoRoute road graph");
const localRoadGroup = document.createElementNS("http://www.w3.org/2000/svg", "g");
const localRouteGroup = document.createElementNS("http://www.w3.org/2000/svg", "g");
const localNodeGroup = document.createElementNS("http://www.w3.org/2000/svg", "g");
localRoadGroup.id = "local-roads";
localRouteGroup.id = "local-route";
localNodeGroup.id = "local-nodes";
localGraphSvg.append(localRoadGroup, localRouteGroup, localNodeGroup);
document.querySelector("#map")!.appendChild(localGraphSvg);

const routeLayer = L.layerGroup().addTo(map);
const markerLayer = L.layerGroup().addTo(map);
const startInput = document.querySelector<HTMLInputElement>("#start-input")!;
const destinationInput = document.querySelector<HTMLInputElement>("#destination-input")!;
const algorithmSelect = document.querySelector<HTMLSelectElement>("#algorithm-select")!;
const costSelect = document.querySelector<HTMLSelectElement>("#cost-select")!;
const resultBox = document.querySelector<HTMLDivElement>("#result")!;
const statusPill = document.querySelector<HTMLSpanElement>("#server-status")!;

async function api(path: string, options?: RequestInit): Promise<any> {
  const response = await fetch(path, options);
  const data = await response.json();
  if (!response.ok || data.ok === false) {
    throw new Error(data.error || `Request failed: ${response.status}`);
  }
  return data;
}

function setResult(message: string, isError = false): void {
  resultBox.className = isError ? "result error" : "result";
  resultBox.innerHTML = message;
}

function escapeHtml(value: unknown): string {
  const element = document.createElement("div");
  element.textContent = String(value);
  return element.innerHTML;
}

function errorMessage(error: unknown): string {
  return error instanceof Error ? error.message : String(error);
}

function formatMeters(value: number): string {
  return value >= 1000 ? `${(value / 1000).toFixed(2)} km` : `${value.toFixed(1)} m`;
}

function formatSeconds(value: number): string {
  const minutes = Math.floor(value / 60);
  const seconds = Math.round(value % 60);
  return `${minutes} min ${seconds} sec`;
}

function algorithmColor(algorithm: string): string {
  if (algorithm === "astar") return "#f97316";
  if (algorithm === "bfs") return "#7c3aed";
  if (algorithm === "dfs") return "#16a34a";
  return "#e11d48";
}

function renderStats(data: any): void {
  document.querySelector<HTMLDivElement>("#stats")!.innerHTML = `
    <div class="stats-row"><span>Locations</span><span>${data.locations}</span></div>
    <div class="stats-row"><span>Directed roads</span><span>${data.directed_roads}</span></div>
    <div class="stats-row"><span>Open roads</span><span>${data.open_roads}</span></div>
    <div class="stats-row"><span>Congested roads</span><span>${data.congested_roads}</span></div>
    <div class="stats-row"><span>Blocked roads</span><span>${data.blocked_roads}</span></div>
    <div class="stats-row"><span>Max modeled speed</span><span>${data.maximum_speed_kmh.toFixed(2)} km/h</span></div>`;
}

function drawRoute(result: RouteResult, color: string, clear = true): void {
  if (clear) {
    routeLayer.clearLayers();
    markerLayer.clearLayers();
    activeLocalRoutes = [];
  }
  const coordinates = result.route.map(point => [point.latitude, point.longitude]);
  if (coordinates.length === 0) return;
  activeLocalRoutes.push({ points: result.route, color });
  renderLocalRoutes();
  result.route.forEach((point, index) => {
    const marker = L.circleMarker([point.latitude, point.longitude], {
      radius: index === 0 || index === result.route.length - 1 ? 8 : 4,
      color: index === 0 || index === result.route.length - 1 ? "#b42318" : color,
      fillColor: index === 0 || index === result.route.length - 1 ? "#ef4444" : "#fff",
      fillOpacity: 1,
      weight: 2
    });
    const popup = document.createElement("div");
    const title = document.createElement("strong");
    title.textContent = point.name;
    popup.append(title, document.createElement("br"),
      document.createTextNode(`ID: ${point.id}`));
    marker.bindPopup(popup);
    marker.addTo(markerLayer);
    marker.bringToFront();
  });
  map.fitBounds(L.latLngBounds(coordinates), { padding: [28, 28], maxZoom: 17 });
  map.panInsideBounds(projectBounds, { animate: false });
}

function svgElement(name: string, attributes: Record<string, string | number>): SVGElement {
  const element = document.createElementNS("http://www.w3.org/2000/svg", name);
  Object.entries(attributes).forEach(([key, value]) => element.setAttribute(key, String(value)));
  return element;
}

let localGraphNetwork: LocalGraphNetwork | null = null;
let activeLocalRoutes: LocalRouteDefinition[] = [];

function roadStatusClass(status: number): string {
  if (status === 2) return "blocked";
  if (status === 1) return "congested";
  return "open";
}

function updateLocalGraphPositions(): void {
  if (!localGraphNetwork) return;
  const byId = new Map(localGraphNetwork.locations.map(location => [location.id, location]));
  localGraphNetwork.roads.forEach((road, index) => {
    const from = byId.get(road.from_id);
    const to = byId.get(road.to_id);
    const line = localRoadGroup.children[index];
    if (!from || !to || !line) return;
    const fromPoint = map.latLngToContainerPoint([from.latitude, from.longitude]);
    const toPoint = map.latLngToContainerPoint([to.latitude, to.longitude]);
    line.setAttribute("x1", String(fromPoint.x));
    line.setAttribute("y1", String(fromPoint.y));
    line.setAttribute("x2", String(toPoint.x));
    line.setAttribute("y2", String(toPoint.y));
  });
  localGraphNetwork.locations.forEach((location, index) => {
    const node = localNodeGroup.children[index];
    if (!node) return;
    const point = map.latLngToContainerPoint([location.latitude, location.longitude]);
    node.setAttribute("cx", String(point.x));
    node.setAttribute("cy", String(point.y));
  });
  renderLocalRoutes();
}

function renderLocalRoutes(): void {
  localRouteGroup.replaceChildren();
  activeLocalRoutes.forEach(route => {
    if (route.points.length === 0) return;
    const points = route.points.map(point => {
      const position = map.latLngToContainerPoint([point.latitude, point.longitude]);
      return `${position.x},${position.y}`;
    }).join(" ");
    localRouteGroup.appendChild(svgElement("polyline", {
      class: "local-route-path",
      points,
      stroke: route.color
    }));
    [route.points[0], route.points[route.points.length - 1]].forEach(point => {
      const position = map.latLngToContainerPoint([point.latitude, point.longitude]);
      localRouteGroup.appendChild(svgElement("circle", {
        class: "local-route-endpoint",
        cx: position.x,
        cy: position.y,
        r: 7,
        fill: route.color
      }));
    });
  });
}

function renderLocalGraph(network: LocalGraphNetwork): void {
  const byId = new Map(network.locations.map(location => [location.id, location]));
  localRoadGroup.replaceChildren();
  localNodeGroup.replaceChildren();
  network.roads.forEach(road => {
    const from = byId.get(road.from_id);
    const to = byId.get(road.to_id);
    if (!from || !to) return;
    localRoadGroup.appendChild(svgElement("line", {
      class: `local-road local-road-${roadStatusClass(road.status)}`
    }));
  });
  network.locations.forEach(location => {
    const special = location.name.toLowerCase().includes("ucp");
    const node = svgElement("circle", {
      r: special ? 6 : 2.2,
      class: special ? "local-node local-node-special" : "local-node"
    });
    node.appendChild(svgElement("title", {})).textContent = `${location.name} [${location.id}]`;
    localNodeGroup.appendChild(node);
  });
  localGraphNetwork = network;
  updateLocalGraphPositions();
}

async function loadLocalGraph(): Promise<void> {
  try {
    renderLocalGraph(await api("/api/network"));
  } catch (error) {
    setResult(escapeHtml(`Local graph map could not load: ${errorMessage(error)}`), true);
  }
}

function renderResult(result: RouteResult, heading: string): void {
  const items = result.route.map(point =>
    `<li>${escapeHtml(point.name)} <small>[${point.id}]</small></li>`).join("");
  setResult(`
    <strong>${heading}</strong>
    <div>Distance: ${formatMeters(result.distance_m)}</div>
    <div>Estimated time: ${formatSeconds(result.time_s)}</div>
    <div>Cost: ${result.cost.toFixed(2)}</div>
    <div>Vertices expanded: ${result.vertices_expanded}</div>
    <ol class="route-list">${items}</ol>`);
}

async function searchLocations(query: string): Promise<LocationRecord[]> {
  if (!query.trim()) return [];
  const data = await api(`/api/locations?query=${encodeURIComponent(query.trim())}`);
  return data.locations as LocationRecord[];
}

async function updateSuggestions(value: string): Promise<void> {
  if (value.trim().length < 2) return;
  try {
    const matches = await searchLocations(value);
    const list = document.querySelector<HTMLDataListElement>("#location-suggestions")!;
    list.replaceChildren(...matches.slice(0, 20).map(location => {
      const option = document.createElement("option");
      option.value = location.name;
      option.label = String(location.id);
      return option;
    }));
  } catch (_) {
    // Suggestions are optional; routing will still report a useful error.
  }
}

async function resolveLocation(value: string): Promise<LocationRecord> {
  const trimmed = value.trim();
  if (/^-?\d+$/.test(trimmed)) {
    const all = await api("/api/locations");
    const numericId = Number(trimmed);
    const exact = all.locations.find((location: LocationRecord) => location.id === numericId);
    if (exact) return exact;
    throw new Error(`Location ID ${trimmed} was not found.`);
  }
  const matches = await searchLocations(trimmed);
  const exact = matches.find(location => location.name.toLowerCase() === trimmed.toLowerCase());
  if (exact) return exact;
  if (matches.length === 1) return matches[0];
  if (matches.length > 1) throw new Error("Multiple locations match. Choose a suggestion or use its ID.");
  throw new Error(`No location matched “${trimmed}”.`);
}

async function getRouteIdentifiers(): Promise<{ start_id: number; destination_id: number }> {
  const start = await resolveLocation(startInput.value);
  const destination = await resolveLocation(destinationInput.value);
  return { start_id: start.id, destination_id: destination.id };
}

async function routeRequest(algorithm: string): Promise<void> {
  try {
    setResult("Running the C++ engine…");
    const identifiers = await getRouteIdentifiers();
    const data = await api("/api/route", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ ...identifiers, algorithm, cost_mode: costSelect.value })
    });
    const result = data.result as RouteResult;
    drawRoute(result, algorithmColor(algorithm));
    renderResult(result, `${algorithm.toUpperCase()} route`);
  } catch (error) {
    setResult(escapeHtml(errorMessage(error)), true);
  }
}

async function compareRoutes(): Promise<void> {
  try {
    setResult("Comparing Dijkstra and A*…");
    const identifiers = await getRouteIdentifiers();
    const data = await api("/api/compare", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ ...identifiers, cost_mode: costSelect.value })
    });
    const dijkstra = data.dijkstra as RouteResult;
    const astar = data.astar as RouteResult;
    drawRoute(dijkstra, "#1769aa");
    drawRoute(astar, "#f97316", false);
    setResult(`
      <strong>Dijkstra vs A*</strong>
      <div>Dijkstra: ${formatMeters(dijkstra.distance_m)}, ${formatSeconds(dijkstra.time_s)}, ${dijkstra.vertices_expanded} expanded</div>
      <div>A*: ${formatMeters(astar.distance_m)}, ${formatSeconds(astar.time_s)}, ${astar.vertices_expanded} expanded</div>
      <div>Cost difference: ${data.cost_difference.toFixed(6)}</div>
      <div class="route-list">Blue: Dijkstra · Orange: A*</div>`);
  } catch (error) {
    setResult(escapeHtml(errorMessage(error)), true);
  }
}

async function updateRoadStatus(): Promise<void> {
  try {
    const roadId = Number(document.querySelector<HTMLInputElement>("#road-id-input")!.value);
    const status = document.querySelector<HTMLSelectElement>("#road-status-select")!.value;
    const multiplier = Number(document.querySelector<HTMLInputElement>("#multiplier-input")!.value);
    if(!Number.isInteger(roadId) || roadId <= 0) {
      throw new Error("Road ID must be a positive integer.");
    }
    if(status === "congested" && (!Number.isFinite(multiplier) || multiplier < 1)) {
      throw new Error("Congestion multiplier must be at least 1.");
    }
    await api("/api/road-status", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ road_id: roadId, status, multiplier })
    });
    renderStats(await api("/api/stats"));
    await loadLocalGraph();
    setResult(`Road ${roadId} is now ${status}.`);
  } catch (error) {
    setResult(escapeHtml(errorMessage(error)), true);
  }
}

async function resetRoadStatuses(): Promise<void> {
  try {
    await api("/api/reset-status", { method: "POST" });
    renderStats(await api("/api/stats"));
    await loadLocalGraph();
    setResult("All road statuses reset to open.");
  } catch (error) {
    setResult(escapeHtml(errorMessage(error)), true);
  }
}

async function loadStats(): Promise<void> {
  try {
    renderStats(await api("/api/stats"));
    statusPill.textContent = "C++ engine online";
    statusPill.className = "status-pill ok";
  } catch (error) {
    statusPill.textContent = "Engine offline";
    statusPill.className = "status-pill error";
    setResult(escapeHtml(errorMessage(error)), true);
  }
}

startInput.addEventListener("input", () => updateSuggestions(startInput.value));
destinationInput.addEventListener("input", () => updateSuggestions(destinationInput.value));
document.querySelector<HTMLButtonElement>("#route-button")!.addEventListener("click", () => routeRequest(algorithmSelect.value));
document.querySelector<HTMLButtonElement>("#compare-button")!.addEventListener("click", compareRoutes);
document.querySelector<HTMLButtonElement>("#bfs-button")!.addEventListener("click", () => routeRequest("bfs"));
document.querySelector<HTMLButtonElement>("#dfs-button")!.addEventListener("click", () => routeRequest("dfs"));
document.querySelector<HTMLButtonElement>("#status-button")!.addEventListener("click", updateRoadStatus);
document.querySelector<HTMLButtonElement>("#reset-button")!.addEventListener("click", resetRoadStatuses);

loadStats();
loadLocalGraph();
map.on("move zoom resize", updateLocalGraphPositions);

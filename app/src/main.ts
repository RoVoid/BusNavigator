/**
 * @file
 * @brief карта маршрутов: список слева, выбранный маршрут на карте
 */

import L from 'leaflet';
import 'leaflet/dist/leaflet.css';
import './style.css';
import { lang } from './lang';

interface Point {
    lat: number;
    lon: number;
}

interface Stop {
    id: number; ///< id узла в OSM
    role: string; ///< роль в маршруте
    position: Point;
}

/** @brief маршрут, как его отдаёт сервер на /routes */
interface BusRoute {
    id: number; ///< id relation в OSM
    ref: string; ///< номер маршрута
    name: string;
    from: string;
    to: string;
    operatorName: string;
    segments: Point[][]; ///< отрезки пути
    stops: Stop[]; ///< остановки по порядку
}

/** @brief адрес сервера. в браузере пусто - тот же сервер, в приложении задаётся при сборке */
const kServer = import.meta.env.VITE_SERVER_URL ?? '';

const search = document.querySelector<HTMLInputElement>('#search')!;
const info = document.querySelector<HTMLDivElement>('#info')!;
const list = document.querySelector<HTMLUListElement>('#list')!;

const map = L.map('map').setView([40.4, 49.87], 11);
L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png', {
    maxZoom: 19,
    attribution: '&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a>',
}).addTo(map);
const layer = L.layerGroup().addTo(map);

let routes: BusRoute[] = [];
let selected: BusRoute | null = null;

/**
 * @brief берёт цвет из css-переменной
 * @param name имя переменной, например --accent
 * @returns цвет
 */
function color(name: string): string {
    return getComputedStyle(document.body).getPropertyValue(name);
}

/**
 * @brief создаёт элемент с текстом
 * @details текст из OSM вставляем только так, чтобы html из названий не выполнился
 * @param tag тег
 * @param text текст
 * @param className класс, если нужен
 * @returns элемент
 */
function element<K extends keyof HTMLElementTagNameMap>(tag: K, text = '', className = ''): HTMLElementTagNameMap[K] {
    const node = document.createElement(tag);
    node.textContent = text;
    node.className = className;
    return node;
}

/**
 * @brief ставит на карту кружок с подписью
 * @param point где
 * @param text подпись внутри
 * @param background цвет
 * @param title подсказка при наведении
 */
function dot(point: Point, text: string, background: string, title: string): void {
    const icon = L.divIcon({
        className: '',
        iconSize: [20, 20],
        html: `<div class="dot" style="background:${background}">${text}</div>`,
    });
    L.marker([point.lat, point.lon], { icon }).bindTooltip(title).addTo(layer);
}

/** @brief перерисовывает список с учётом поиска */
function showList(): void {
    const query = search.value.trim().toLowerCase();
    list.replaceChildren();

    for (const route of routes) {
        if (query && !`${route.ref} ${route.name}`.toLowerCase().includes(query)) continue;

        const item = element('li');
        item.classList.toggle('selected', route === selected);
        item.append(element('span', route.ref, 'ref'), element('span', route.name || `${route.from} — ${route.to}`, 'name'));
        item.onclick = () => showRoute(route);
        list.append(item);
    }
}

/**
 * @brief рисует маршрут на карте и пишет о нём слева
 * @param route маршрут
 */
function showRoute(route: BusRoute): void {
    selected = route;
    layer.clearLayers();

    const bounds = L.latLngBounds([]);
    for (const segment of route.segments) {
        const line = L.polyline(
            segment.map((p) => [p.lat, p.lon] as L.LatLngTuple),
            { color: color('--accent'), weight: 5 },
        ).addTo(layer);
        bounds.extend(line.getBounds());
    }
    if (route.segments.length > 0) {
        dot(route.segments[0][0], 'A', color('--good'), lang.pathStart);
        dot(route.segments.at(-1)!.at(-1)!, 'B', color('--bad'), lang.pathEnd);
    }
    route.stops.forEach((stop, i) => {
        dot(stop.position, String(i + 1), color('--accent'), lang.stop(i + 1));
        bounds.extend([stop.position.lat, stop.position.lon]);
    });
    if (bounds.isValid()) map.fitBounds(bounds, { padding: [30, 30] });

    const link = element('a', lang.openInOsm);
    link.href = `https://www.openstreetmap.org/relation/${route.id}`;
    link.target = '_blank';

    const about = element('p');
    about.append(
        element('b', `${route.ref} · ${route.from} → ${route.to}`),
        element('br'),
        lang.stops(route.stops.length),
        element('br'),
        link,
    );
    info.replaceChildren(about);

    showList();
}

/** @brief загружает маршруты с сервера и показывает список */
async function load(): Promise<void> {
    try {
        const response = await fetch(`${kServer}/routes`);
        routes = ((await response.json()) as BusRoute[]).sort((a, b) => a.ref.localeCompare(b.ref, undefined, { numeric: true }));
        info.replaceChildren(element('p', lang.summary(routes.length)));
        showList();
    } catch {
        info.replaceChildren(element('p', lang.loadFailed, 'error'));
    }
}

document.title = lang.title;
document.querySelector('#title')!.textContent = lang.title;
search.placeholder = lang.search;
info.replaceChildren(element('p', lang.loading));

search.oninput = showList;

load();

# Устройство сервера

## Запуск

```mermaid
flowchart TD
    Start([noname.exe]) --> HasCache{есть кэш<br>и нет --refresh?}
    HasCache -->|да| Load[loadBusRoutes<br>читаем data/baku_bus_routes.json]
    HasCache -->|нет| Fetch[fetchBakuBusRoutes<br>скачиваем из OSM]
    Fetch --> Save[saveBusRoutes<br>пишем в кэш]
    Load --> Remove[removeBrokenRoutes<br>проверка маршрутов]
    Save --> Remove
    Remove --> Json[toJson<br>один раз в память]
    Json --> Run([Crow на порту 8080])
    Load -.->|ошибка| Fail([код 1])
    Fetch -.->|ошибка| Fail
```

## Модули

```mermaid
flowchart LR
    main[main.cpp] --> bus[bus_routes]
    main --> check[route_check]
    main --> lang[lang.h]
    check --> bus
    bus --> overpass[overpass_client]
    bus --> lang
    overpass --> lang
    main --> crow([Crow])
    bus --> json([nlohmann/json])
    overpass --> curl([curl])
```

| Файл                                                                                  | Что делает                                          |
| ------------------------------------------------------------------------------------- | --------------------------------------------------- |
| [main.cpp](../main.cpp)                                                               | запуск, HTTP-адреса                                 |
| [bus_routes.h](../include/bus_routes.h)                                               | `Point`, `Stop`, `BusRoute` и функции для маршрутов |
| [bus_routes.cpp](../src/bus_routes.cpp)                                               | загрузка из OSM, разбор, склейка пути, кэш в JSON   |
| [route_check.cpp](../src/route_check.cpp)                                             | `isBroken`: проверка маршрута                       |
| [overpass_client.h](../include/overpass_client.h), [.cpp](../src/overpass_client.cpp) | HTTP-запрос к Overpass через curl, с повторами      |
| [lang.h](../include/lang.h)                                                           | все тексты для консоли                              |

## Функции

### Публичные (`include/`)

| Функция                       | Что делает                                                                      | Ошибки                                                                 |
| ----------------------------- | ------------------------------------------------------------------------------- | ---------------------------------------------------------------------- |
| `fetchBakuBusRoutes()`        | скачивает все маршруты Баку из OSM                                              | `runtime_error`, если Overpass не ответил, ответил с ошибкой или пусто |
| `loadBusRoutes(path)`         | читает маршруты из файла                                                        | `runtime_error`, если файл не открылся                                 |
| `saveBusRoutes(path, routes)` | пишет маршруты в файл, папку создаёт сам                                        | `runtime_error`, если файл не открылся                                 |
| `isBroken(route)`             | `true`, если маршрут не проходит проверку, см. [route_check.md](route_check.md) | —                                                                      |
| `toJson(routes)`              | маршруты в JSON одной строкой                                                   | —                                                                      |
| `runOverpassQuery(query)`     | отправляет запрос в Overpass, повторяет при перегрузке                          | `runtime_error`, если так и не ответил                                 |

### Внутренние

| Где                   | Функция                       | Что делает                                                                                    |
| --------------------- | ----------------------------- | --------------------------------------------------------------------------------------------- |
| `main.cpp`            | `obtainBusRoutes(refresh)`    | кэш или OSM, см. схему выше                                                                   |
| `main.cpp`            | `removeBrokenRoutes(routes)`  | оставляет только маршруты, которые прошли проверку                                            |
| `bus_routes.cpp`      | `parseRoute(relation)`        | relation из ответа Overpass → `BusRoute`                                                      |
| `bus_routes.cpp`      | `stitchWays(ways)`            | склеивает дороги в путь, см. [osm.md](osm.md#склейка-пути)                                    |
| `overpass_client.cpp` | `post(query)`                 | один POST без повторов                                                                        |
| `overpass_client.cpp` | `isRetryable(response)`       | стоит ли повторять                                                                            |
| `route_check.cpp`     | `findOnPath(point, segments)` | где точка относительно пути, см. [route_check.md](route_check.md#положение-остановки-на-пути) |

## Тексты

Всё, что сервер пишет пользователю, лежит в [lang.h](../include/lang.h) — строки формата для `std::format`:

```cpp
namespace lang {
	inline namespace ru {
		inline constexpr std::string_view kRoutesSummary = "Маршрутов: {}";
	}
}

std::cout << std::format(lang::kRoutesSummary, routes.size());
```

`inline` делает русский текущим языком, поэтому пишется просто `lang::kRoutesSummary`
Чтобы добавить язык, нужен `namespace en` с теми же именами, и `inline` переносится на него
Если какого-то имени в новом языке не будет, сборка сразу упадёт

## Что где менять

| Задача              | Где                                                                                          |
| ------------------- | -------------------------------------------------------------------------------------------- |
| порт, путь к кэшу   | константы в начале `main.cpp`                                                                |
| новый адрес         | `CROW_ROUTE` в `main.cpp`                                                                    |
| новое поле маршрута | `BusRoute` в `bus_routes.h` и макрос `NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE` в `bus_routes.cpp` |
| другой город        | запрос `kBakuBusRoutesQuery` в `bus_routes.cpp`                                              |
| пороги проверки     | константы в начале `route_check.cpp`                                                         |
| тексты              | `lang.h`                                                                                     |

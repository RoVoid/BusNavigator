/// @file
/// @brief сервер: страница, маршруты, websocket

#include "bus_routes.h"
#include "lang.h"

#include <crow.h>

#include <algorithm>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {
	const std::filesystem::path kRoutesCachePath = "data/baku_bus_routes.json";
	const std::string kSiteDirectory = "app/dist/";
	constexpr std::uint16_t kPort = 8080;

	/// @brief берёт маршруты из кэша, а если его нет - из OSM, и сразу кладёт в кэш
	/// @param refresh true - не смотреть в кэш, скачать заново
	/// @return маршруты, в том числе проблемные
	/// @throw std::runtime_error если не удалось ни прочитать, ни скачать
	std::vector<osm::BusRoute> obtainBusRoutes(bool refresh) {
		if (!refresh && std::filesystem::exists(kRoutesCachePath)) return osm::loadBusRoutes(kRoutesCachePath);
		auto routes = osm::fetchBakuBusRoutes();
		osm::saveBusRoutes(kRoutesCachePath, routes);
		return routes;
	}

	/// @brief убирает проблемные маршруты
	/// @param routes маршруты, проблемные из них удаляются
	/// @return номера убранных маршрутов через запятую, без повторов
	std::string removeBrokenRoutes(std::vector<osm::BusRoute>& routes) {
		std::vector<std::string> refs;
		std::erase_if(routes, [&refs](const osm::BusRoute& route) {
			if (!osm::isBroken(route)) return false;
			refs.push_back(route.ref);
			return true;
		});

		std::ranges::sort(refs);
		refs.erase(std::unique(refs.begin(), refs.end()), refs.end());

		std::string list;
		for (const auto& ref : refs)
			list += list.empty() ? ref : ", " + ref;
		return list;
	}
}

/// @brief запускает сервер: сайт из app/dist, маршруты на /routes, пустой websocket на /ws
/// @param argc число аргументов
/// @param argv аргументы, --refresh скачивает маршруты заново
/// @return 1, если маршруты не загрузились, иначе работает до остановки
int main(int argc, char** argv) {
	const bool refresh = argc > 1 && std::string_view(argv[1]) == "--refresh";

	std::vector<osm::BusRoute> routes;
	try {
		routes = obtainBusRoutes(refresh);
	} catch (const std::exception& error) {
		std::cerr << error.what() << "\n";
		return 1;
	}

	const std::string broken = removeBrokenRoutes(routes);
	if (!broken.empty()) std::cout << std::format(lang::kBrokenRoutes, broken) << "\n";
	std::cout << std::format(lang::kRoutesSummary, routes.size()) << "\n";

	const std::string routesJson = osm::toJson(routes);

	crow::SimpleApp app;
	app.loglevel(crow::LogLevel::Warning);

	CROW_ROUTE(app, "/")([] {
	    crow::response response;
	    response.set_static_file_info(kSiteDirectory + "index.html");
	    return response;
		});

	CROW_ROUTE(app, "/assets/<path>")([](const std::string& file) {
	    crow::response response;
	    response.set_static_file_info(kSiteDirectory + "assets/" + file);
	    return response;
		});

	CROW_ROUTE(app, "/routes")([&routesJson] {
	    crow::response response(routesJson);
	    response.set_header("Content-Type", "application/json");
	    response.set_header("Access-Control-Allow-Origin", "*");
	    return response;
		});

	CROW_WEBSOCKET_ROUTE(app, "/ws");

	std::cout << std::format(lang::kServerStarted, kPort) << "\n";
	app.port(kPort).multithreaded().run();
}

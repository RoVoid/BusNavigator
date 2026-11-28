/// @file
/// @brief загрузка маршрутов из OSM, склейка пути, кэш в JSON

#include "bus_routes.h"

#include "lang.h"
#include "overpass_client.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <format>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace osm {
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Point, lat, lon)
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Stop, id, role, position)
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(BusRoute, id, ref, name, from, to, operatorName, segments, stops)

	namespace {
		/// @brief все автобусные relation, у которых хоть что-то внутри границы Баку
		constexpr auto kBakuBusRoutesQuery =
		    R"([out:json][timeout:180];area["boundary"="administrative"]["name:en"="Baku"]->.city;relation["type"="route"]["route"="bus"](area.city);out geom;)";

		inline bool isStopRole(std::string_view role) {
			return role.starts_with("platform") || role.starts_with("stop");
		}

		inline bool samePoint(const Point& a, const Point& b) {
			return a.lat == b.lat && a.lon == b.lon;
		}

		/// @brief склеивает дороги маршрута в сплошной путь
		/// @details дороги идут по порядку, но каждая может быть развёрнута,
		/// поэтому разворачиваем по стыку. не стыкуется - начинаем новый отрезок
		/// @param ways дороги в порядке relation
		/// @return отрезки пути, обычно один
		std::vector<std::vector<Point>> stitchWays(std::vector<std::vector<Point>> ways) {
			std::vector<std::vector<Point>> segments;
			size_t waysInSegment = 0;

			for (auto& way : ways) {
				if (way.size() < 2) continue;
				if (!segments.empty()) {
					auto& current = segments.back();
					const bool tailTouches = samePoint(current.back(), way.front()) || samePoint(current.back(), way.back());
					const bool headTouches = samePoint(current.front(), way.front()) || samePoint(current.front(), way.back());
					if (waysInSegment == 1 && !tailTouches && headTouches) std::ranges::reverse(current);
					if (samePoint(current.back(), way.back())) std::ranges::reverse(way);
					if (samePoint(current.back(), way.front())) {
						current.insert(current.end(), way.begin() + 1, way.end());
						++waysInSegment;
						continue;
					}
				}
				segments.push_back(std::move(way));
				waysInSegment = 1;
			}
			return segments;
		}

		/// @brief разбирает один relation из ответа Overpass
		/// @param relation relation с тегами и участниками, после out geom
		/// @return маршрут со склеенным путём и остановками
		BusRoute parseRoute(const nlohmann::json& relation) {
			const auto& tags = relation.at("tags");

			BusRoute route;
			route.id = relation.at("id").get<std::int64_t>();
			route.ref = tags.value("ref", "");
			route.name = tags.value("name", "");
			route.from = tags.value("from", "");
			route.to = tags.value("to", "");
			route.operatorName = tags.value("operator", "");

			std::vector<std::vector<Point>> ways;
			for (const auto& member : relation.at("members")) {
				const auto type = member.at("type").get<std::string>();
				const auto role = member.at("role").get<std::string>();
				if (type == "way" && !isStopRole(role)) ways.push_back(member.at("geometry").get<std::vector<Point>>());
				else if (type == "node" && isStopRole(role)) route.stops.push_back({ member.at("ref").get<std::int64_t>(),
					                                                                 role,
																					 { member.at("lat").get<double>(),
																					   member.at("lon").
																					   get<double>()
																					 } });
			}
			route.segments = stitchWays(std::move(ways));
			return route;
		}
	}

	std::vector<BusRoute> fetchBakuBusRoutes() {
		const auto response = nlohmann::json::parse(runOverpassQuery(kBakuBusRoutesQuery));
		if (response.contains("remark")) throw std::runtime_error(std::format(lang::kOverpassError, response.at("remark").get<std::string>()));

		std::vector<BusRoute> routes;
		for (const auto& element : response.at("elements"))
			if (element.at("type") == "relation") routes.push_back(parseRoute(element));

		if (routes.empty()) throw std::runtime_error(std::string(lang::kOverpassNoRoutes));
		return routes;
	}

	std::vector<BusRoute> loadBusRoutes(const std::filesystem::path& path) {
		std::ifstream file(path, std::ios::binary);
		if (!file) throw std::runtime_error(std::format(lang::kCannotOpenFile, path.string()));
		return nlohmann::json::parse(file).get<std::vector<BusRoute>>();
	}

	void saveBusRoutes(const std::filesystem::path& path, const std::vector<BusRoute>& routes) {
		if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());

		std::ofstream file(path, std::ios::binary);
		if (!file) throw std::runtime_error(std::format(lang::kCannotOpenFile, path.string()));

		file << toJson(routes);
	}

	std::string toJson(const std::vector<BusRoute>& routes) {
		return nlohmann::json(routes).dump();
	}
}

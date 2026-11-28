/// @file
/// @brief маршруты автобусов: загрузка из OSM, кэш, проверка

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace osm {
	struct Point {
		double lat = 0;
		double lon = 0;
	};

	struct Stop {
		std::int64_t id = 0; ///< id узла в OSM
		std::string role;    ///< роль в маршруте: platform, stop, platform_entry_only и т.д.
		Point position;
	};

	/// @brief автобусный маршрут, одно направление
	struct BusRoute {
		std::int64_t id = 0;                      ///< id relation в OSM
		std::string ref;                          ///< номер маршрута
		std::string name;
		std::string from;
		std::string to;
		std::string operatorName;
		std::vector<std::vector<Point>> segments; ///< путь, склеенный из дорог. больше одного отрезка, если в OSM есть разрывы
		std::vector<Stop> stops;                  ///< остановки по порядку
	};

	/// @brief скачивает все автобусные маршруты Баку из OSM
	/// @return маршруты, в том числе проблемные
	/// @throw std::runtime_error если Overpass не ответил или вернул пусто
	std::vector<BusRoute> fetchBakuBusRoutes();

	/// @brief читает маршруты из файла
	/// @param path файл, который сохранил saveBusRoutes
	/// @return маршруты из файла
	/// @throw std::runtime_error если файл не открылся
	std::vector<BusRoute> loadBusRoutes(const std::filesystem::path& path);

	/// @brief сохраняет маршруты в файл, папку создаёт сам
	/// @param path куда писать
	/// @param routes что писать
	/// @throw std::runtime_error если файл не открылся
	void saveBusRoutes(const std::filesystem::path& path, const std::vector<BusRoute>& routes);

	/// @brief проверяет, можно ли работать с маршрутом
	/// @details проблемный - нет тегов, пути или остановок, разрыв в пути, остановки далеко от пути или не по порядку
	/// @param route маршрут
	/// @return true, если с данными в OSM что-то не так
	bool isBroken(const BusRoute& route);

	/// @brief переводит маршруты в JSON, в том же виде, что и в файле
	/// @param routes что переводить
	/// @return JSON одной строкой
	std::string toJson(const std::vector<BusRoute>& routes);
}

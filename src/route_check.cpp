/// @file
/// @brief проверка маршрутов: разрывы, остановки далеко от пути и не по порядку

#include "bus_routes.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace osm {
	namespace {
		constexpr double kMetersPerDegree = 111320; ///< метров в градусе широты
		constexpr double kMaxStopDistance = 100;    ///< остановка дальше этого от пути - проблема, м
		constexpr double kMaxEndDistance = 300;     ///< первая/последняя остановка дальше этого от конца пути - проблема, м
		constexpr double kMaxBacktrack = 200;       ///< откат назад по пути больше этого - остановка не по порядку, м

		/// @brief где точка относительно пути
		struct PathPosition {
			double distance = std::numeric_limits<double>::infinity(); ///< до пути, м
			double alongPath = 0;                                      ///< от начала пути до ближайшего места на нём, м
		};

		/// @brief считает, сколько метров в градусе долготы
		/// @param lat широта, на ней и считаем
		/// @return метров в градусе долготы
		inline double lonMeters(double lat) {
			return kMetersPerDegree * std::cos(lat * std::numbers::pi / 180);
		}

		/// @brief считает расстояние между точками
		/// @details по плоскости, для города точности хватает
		/// @param a первая точка
		/// @param b вторая точка
		/// @return расстояние, м
		inline double distance(const Point& a, const Point& b) {
			return std::hypot((a.lat - b.lat) * kMetersPerDegree, (a.lon - b.lon) * lonMeters(a.lat));
		}

		/// @brief ищет на пути ближайшее к точке место
		/// @details разрывы между отрезками в длину пути не входят
		/// @param point точка, обычно остановка
		/// @param segments отрезки пути маршрута
		/// @return расстояние до пути и сколько метров от начала пути до этого места
		PathPosition findOnPath(const Point& point, const std::vector<std::vector<Point>>& segments) {
			const double xScale = lonMeters(point.lat);
			PathPosition best;
			double travelled = 0;

			for (const auto& segment : segments) {
				for (size_t i = 1; i < segment.size(); ++i) {
					const double ax = (segment[i - 1].lon - point.lon) * xScale;
					const double ay = (segment[i - 1].lat - point.lat) * kMetersPerDegree;
					const double dx = (segment[i].lon - point.lon) * xScale - ax;
					const double dy = (segment[i].lat - point.lat) * kMetersPerDegree - ay;
					const double length = std::hypot(dx, dy);
					const double t = length > 0 ? std::clamp(-(ax * dx + ay * dy) / (length * length), 0.0, 1.0) : 0.0;
					const double d = std::hypot(ax + t * dx, ay + t * dy);
					if (d < best.distance) best = { d, travelled + t * length };
					travelled += length;
				}
			}
			return best;
		}
	}

	bool isBroken(const BusRoute& route) {
		if (route.name.empty() || route.from.empty() || route.to.empty()) return true;
		if (route.segments.size() != 1 || route.stops.empty()) return true;

		const auto& path = route.segments.front();
		if (distance(route.stops.front().position, path.front()) > kMaxEndDistance || distance(route.stops.back().position, path.back()) > kMaxEndDistance) return true;

		double previous = 0;
		for (const auto& stop : route.stops) {
			const PathPosition position = findOnPath(stop.position, route.segments);
			if (position.distance > kMaxStopDistance || position.alongPath < previous - kMaxBacktrack) return true;
			previous = position.alongPath;
		}
		return false;
	}
}

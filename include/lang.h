#pragma once

#include <string_view>

namespace lang {
	inline namespace ru {
		inline constexpr std::string_view kBrokenRoutes = "Проблемные маршруты, не используются: {}";
		inline constexpr std::string_view kRoutesSummary = "Маршрутов: {}";
		inline constexpr std::string_view kServerStarted = "Сервер запущен: http://localhost:{}";

		inline constexpr std::string_view kOverpassRetry = "Overpass: попытка {} из {} не удалась ({}), повтор через {} с";
		inline constexpr std::string_view kOverpassFailed = "Overpass: запрос не удался ({})";
		inline constexpr std::string_view kOverpassError = "Overpass вернул ошибку: {}";
		inline constexpr std::string_view kOverpassNoRoutes = "Overpass не вернул ни одного маршрута";
		inline constexpr std::string_view kHttpStatus = "HTTP {}";
		inline constexpr std::string_view kCurlInitFailed = "не удалось запустить curl";
		inline constexpr std::string_view kCurlEscapeFailed = "не удалось закодировать запрос";
		inline constexpr std::string_view kCannotOpenFile = "не удалось открыть файл {}";
	}
}

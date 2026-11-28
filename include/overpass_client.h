/// @file
/// @brief запросы к Overpass API

#pragma once

#include <string>

namespace osm {
	/// @brief отправляет запрос в Overpass API
	/// @details если сервер занят, повторяет до 5 раз с паузой 5, 10, 20, 40 с
	/// @param query запрос на языке Overpass QL
	/// @return тело ответа как есть
	/// @throw std::runtime_error если так и не ответил
	std::string runOverpassQuery(const std::string& query);
}

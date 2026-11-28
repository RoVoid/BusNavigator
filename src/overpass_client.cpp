/// @file
/// @brief запросы к Overpass API

#include "overpass_client.h"

#include "lang.h"

#include <curl/curl.h>

#include <chrono>
#include <format>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

namespace osm {
	namespace {
		constexpr auto kEndpoint = "https://overpass-api.de/api/interpreter";
		constexpr auto kUserAgent = "NoName/0.1";
		constexpr long kRequestTimeoutSeconds = 300;
		constexpr int kMaxAttempts = 5;

		struct Response {
			CURLcode code = CURLE_OK; ///< ошибка curl, если запрос вообще не дошёл
			long status = 0;          ///< код HTTP
			std::string body;
		};

		using CurlHandle = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;

		/// @brief колбэк curl, дописывает пришедший кусок в строку
		/// @param data пришедшие байты
		/// @param size размер одного элемента
		/// @param count сколько элементов
		/// @param target строка, куда дописываем
		/// @return сколько байт приняли, иначе curl считает это ошибкой
		inline size_t appendToBody(char* data, size_t size, size_t count, void* target) {
			static_cast<std::string*>(target)->append(data, size * count);
			return size * count;
		}

		/// @brief отправляет один POST в Overpass, без повторов
		/// @param query запрос на Overpass QL
		/// @return что ответил сервер, даже если с ошибкой
		/// @throw std::runtime_error если curl не запустился
		Response post(const std::string& query) {
			const CurlHandle curl(curl_easy_init(), curl_easy_cleanup);
			if (!curl) throw std::runtime_error(std::string(lang::kCurlInitFailed));

			const std::unique_ptr<char, decltype(& curl_free)> encoded(
				curl_easy_escape(curl.get(), query.c_str(), static_cast<int>(query.size())), curl_free);
			if (!encoded) throw std::runtime_error(std::string(lang::kCurlEscapeFailed));
			const std::string form = "data=" + std::string(encoded.get());

			Response response;
			curl_easy_setopt(curl.get(), CURLOPT_URL, kEndpoint);
			curl_easy_setopt(curl.get(), CURLOPT_USERAGENT, kUserAgent);
			curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, form.c_str());
			curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, kRequestTimeoutSeconds);
			curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, appendToBody);
			curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &response.body);

			response.code = curl_easy_perform(curl.get());
			curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &response.status);
			return response;
		}

		/// @brief решает, стоит ли повторять
		/// @param response ответ на неудачный запрос
		/// @return true, если сеть отвалилась или сервер перегружен
		inline bool isRetryable(const Response& response) {
			return response.code != CURLE_OK || response.status == 429 || response.status == 502 || response.status == 503 || response.status == 504;
		}

		/// @brief описывает, почему запрос не удался
		/// @param response ответ на неудачный запрос
		/// @return ошибка curl или код HTTP, для лога
		inline std::string describe(const Response& response) {
			return response.code != CURLE_OK ? curl_easy_strerror(response.code) : std::format(lang::kHttpStatus, response.status);
		}
	}

	std::string runOverpassQuery(const std::string& query) {
		auto delay = std::chrono::seconds(5);
		for (int attempt = 1;; ++attempt) {
			Response response = post(query);
			if (response.code == CURLE_OK && response.status == 200) return std::move(response.body);
			if (attempt == kMaxAttempts || !isRetryable(response)) throw std::runtime_error(std::format(lang::kOverpassFailed, describe(response)));
			std::cerr << std::format(lang::kOverpassRetry, attempt, kMaxAttempts, describe(response), delay.count()) << "\n";
			std::this_thread::sleep_for(delay);
			delay *= 2;
		}
	}
}

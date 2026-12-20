/**
 * @author Alain Barbier alias "Metroidzeta"
 * Copyright © 2026 Alain Barbier (Metroidzeta) - All rights reserved.
 *
 * This file is part of the project covered by the
 * "Educational and Personal Use License / Licence d’Utilisation Personnelle et Éducative".
 *
 * Permission is granted to fork and use this code for educational and personal purposes only.
 *
 * Commercial use, redistribution, or public republishing of modified versions
 * is strictly prohibited without the express written consent of the author.
 *
 * Coded with SDL2 (Simple DirectMedia Layer 2).
 */
#pragma once

#include <utility> // std::in_range
#include <filesystem>
#include <string>
#include <string_view>
#include <nlohmann/json.hpp>

namespace JsonUtil {
	inline bool isValidInt(const nlohmann::json& value) {
		if (!value.is_number_integer()) return false;

		if (value.is_number_unsigned()) {
			return std::in_range<int>(value.get<nlohmann::json::number_unsigned_t>());
		}

		return std::in_range<int>(value.get<nlohmann::json::number_integer_t>());
	}

	inline bool isIntKey(const nlohmann::json& obj, const char* key) {
		const auto it = obj.find(key);
		return it != obj.end() && isValidInt(*it);
	}

	inline bool isStringKey(const nlohmann::json& obj, const char* key) {
		const auto it = obj.find(key);
		return it != obj.end() && it->is_string();
	}

	inline bool isArrayKey(const nlohmann::json& obj, const char* key) {
		const auto it = obj.find(key);
		return it != obj.end() && it->is_array();
	}

	inline std::string extractGameMapName(const std::filesystem::path& path, std::string_view suffix) {
		const std::string fileName = path.filename().string();

		return fileName.ends_with(suffix)
			? fileName.substr(0, fileName.size() - suffix.size())
			: fileName;
	}
}

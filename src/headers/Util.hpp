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

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef> // std::size_t
#include <string>
#include <string_view>
#include <stdexcept>
#include <SDL2/SDL.h>

namespace Util {
	inline constexpr std::array<int, 11> VB {112, 57, 15, 232, 214, 177, 147, 108, 80, 32, 18};
	constexpr int keyForIndex(int i) noexcept { return (i * 31 + 7) & 0xFF; }

	/** Retourne true si la chaîne est vide OU uniquement composée d'espaces blancs */
	inline bool isBlank(const std::string& s) noexcept {
		return std::all_of(s.begin(), s.end(),
			[](unsigned char c) { return std::isspace(c); });
	}

	inline void setLocation(SDL_Rect& rect, int x, int y) noexcept { rect.x = x; rect.y = y; }

	inline std::u32string utf8ToUtf32(std::string_view utf8) {
		std::u32string out;
		out.reserve(utf8.size());

		for (std::size_t i = 0; i < utf8.size();) {
			const auto first = static_cast<unsigned char>(utf8[i]);

			char32_t cp;
			char32_t minCodePoint;
			std::size_t length;

			if (first < 0x80) {
				cp = first;
				minCodePoint = 0;
				length = 1;
			}
			else if ((first & 0xE0) == 0xC0) {
				cp = first & 0x1F;
				minCodePoint = 0x80;
				length = 2;
			}
			else if ((first & 0xF0) == 0xE0) {
				cp = first & 0x0F;
				minCodePoint = 0x800;
				length = 3;
			}
			else if ((first & 0xF8) == 0xF0) {
				cp = first & 0x07;
				minCodePoint = 0x10000;
				length = 4;
			}
			else {
				throw std::invalid_argument("Sequence UTF-8 invalide");
			}

			if (length > utf8.size() - i)
				throw std::invalid_argument("Sequence UTF-8 incomplete");

			for (std::size_t j = 1; j < length; ++j) {
				const auto byte = static_cast<unsigned char>(utf8[i + j]);

				if ((byte & 0xC0) != 0x80)
					throw std::invalid_argument("Sequence UTF-8 invalide");

				cp = (cp << 6) | (byte & 0x3Fu);
			}

			if (cp < minCodePoint || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
				throw std::invalid_argument("Caractere Unicode invalide");

			out.push_back(cp);
			i += length;
		}

		return out;
	}

	inline std::string utf32ToUtf8(std::u32string_view u32) {
		std::string out;
		out.reserve(u32.size());

		for (const char32_t c : u32) {
			if (c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) {
				throw std::invalid_argument("Caractere Unicode invalide");
			}
			if (c <= 0x7F) {
				out.push_back(static_cast<char>(c));
			}
			else if (c <= 0x7FF) {
				out.push_back(static_cast<char>(0xC0 | (c >> 6)));
				out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
			}
			else if (c <= 0xFFFF) {
				out.push_back(static_cast<char>(0xE0 | (c >> 12)));
				out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
				out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
			}
			else {
				out.push_back(static_cast<char>(0xF0 | (c >> 18)));
				out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
				out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
				out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
			}
		}
		return out;
	}

	inline std::string trim(std::string s) {
		auto notSpace = [](unsigned char c) { return !std::isspace(c); };

		s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
		s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());

		return s;
	}
}

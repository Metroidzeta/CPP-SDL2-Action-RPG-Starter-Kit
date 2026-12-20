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
#include <array>
#include <stdexcept>

#include "headers/TilesetsLoader.hpp"

namespace {
	struct TilesetData {
		const char* fileName;
		int tileSize;
	};

	/** Liste des tilesets **/
	constexpr auto TILESETS_LIST = std::to_array<TilesetData>({ // Création des tilesets : TilesetData(fileName, tileSize [par défaut : 16])
		{"BZ.png",                     16},       // 0
		{"VillageTangaFinal.png",      16},       // 1
		{"grey_cas42.png",             16},       // 2
		{"PalaisRoland2.png",          16},       // 3
		{"PalaisRolandInt.png",        16},       // 4
		{"PalaisRolandNouveauHD.png", 128},       // 5
		{"MaraisTangaHD.png",         128},       // 6
		{"marais2HD.png",             128},       // 7
		{"Coacville_exterieur.png",    16},       // 8
		{"chipset173HD.png",          128},       // 9
		{"chipset175HD.png",          128},       // 10
		{"HunterArene.png",            16},       // 11
		{"grassHD.png",               128},       // 12
		{"chipset5c.png",              16},       // 13
		{"forest03.png",               16}        // 14
	});
}

/** Charge et retourne tous les tilesets **/
std::unordered_map<std::string, Tileset> TilesetsLoader::load(SDL_Renderer* renderer) {
	if (!renderer) throw std::invalid_argument("TilesetsLoader::load : renderer NULL");
	std::unordered_map<std::string, Tileset> tilesets;
	tilesets.reserve(TILESETS_LIST.size());

	for (const auto& data : TILESETS_LIST) {
		tilesets.try_emplace(data.fileName, renderer, data.fileName, data.tileSize);
	}

	return tilesets;
}

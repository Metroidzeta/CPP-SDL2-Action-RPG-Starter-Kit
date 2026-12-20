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

#include "headers/EnemiesDataLoader.hpp"

namespace {
	struct EnemyDataInfo {
		const char* fileName;
		const char* name;
		int hpMax;
		int xp;
		int goldCoins;
	};

	/** Liste des données des ennemis. */
	constexpr auto ENEMIES_DATA_LIST = std::to_array<EnemyDataInfo>({
		{"blob_bleuHD.png", "Blob Bleu",        432,   33,  9}, // 0 (Blob bleu)
		{"lapinHD.png",     "Lapin",            609,  163, 14}, // 1 (Lapin)
		{"0330HD.png",      "Flamme Bleue",    1816, 1036, 82}  // 2 (Flamme bleue)
	});
}

/** Charge et retourne toutes les données des ennemis. */
std::unordered_map<std::string, EnemyData> EnemiesDataLoader::load(SDL_Renderer* renderer) {
	if (!renderer) throw std::invalid_argument("EnemiesDataLoader::load : renderer NULL");

	std::unordered_map<std::string, EnemyData> enemiesData;
	enemiesData.reserve(ENEMIES_DATA_LIST.size());

	for (const auto& data : ENEMIES_DATA_LIST) {
		auto [it, inserted] = enemiesData.try_emplace(data.name, renderer, data.fileName, data.name, data.hpMax, data.xp, data.goldCoins);
		if (!inserted) throw std::invalid_argument(std::string("Nom d'ennemi en double : ") + data.name);
	}

	return enemiesData;
}

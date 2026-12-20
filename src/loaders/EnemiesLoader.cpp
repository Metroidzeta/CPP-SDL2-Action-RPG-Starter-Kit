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
#include <format>
#include <utility> // std::move().

#include "headers/EnemiesLoader.hpp"
#include "../headers/Enemy.hpp"

namespace {
	struct EnemyInfo {
		const char* gameMapName;
		const char* enemyDataName;
		int xCell;
		int yCell;
	};

	/** Liste des ennemis */
	constexpr auto ENEMIES_LIST = std::to_array<EnemyInfo>({
		{"Sarosa_Foret_Est", "Blob Bleu",     9, 23},
		{"Sarosa_Foret_Est", "Blob Bleu",    34, 13},
		{"Sarosa_Foret_Est", "Lapin",        33, 24},
		{"Arene_Hunter",     "Blob Bleu",     9,  9},
		{"Arene_Hunter",     "Lapin",        10,  9},
		{"Arene_Hunter",     "Blob Bleu",     9, 10},
		{"Arene_Hunter",     "Lapin",        10, 10},
		{"Donjon1_Entree",   "Flamme Bleue",  2,  9},
		{"Donjon1_Entree",   "Flamme Bleue",  5,  6},
		{"Donjon1_Entree",   "Flamme Bleue", 14,  9}
	});

	void addEnemy(const EnemyInfo& info, std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, EnemyData>& enemiesData) {
		const auto gameMapIt = gameMaps.find(info.gameMapName);
		if (gameMapIt == gameMaps.end()) {
			throw std::invalid_argument(std::format("Carte introuvable : {} pour y insérer un ennemi", info.gameMapName));
		}
		GameMap& gameMap = gameMapIt->second;

		const auto enemyDataIt = enemiesData.find(info.enemyDataName);
		if (enemyDataIt == enemiesData.end()) {
			throw std::invalid_argument(std::format("Données d'ennemi introuvables : {}", info.enemyDataName));
		}
		const EnemyData& enemyData = enemyDataIt->second;

		Enemy enemy(enemyData, info.xCell, info.yCell);
		gameMap.addEnemy(std::move(enemy));
	}
}

/** Charge et ajoute les ennemis aux cartes */
void EnemiesLoader::load(std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, EnemyData>& enemiesData) {
	for (const auto& info : ENEMIES_LIST) {
		addEnemy(info, gameMaps, enemiesData);
	}
}

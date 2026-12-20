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
#include <stdexcept>
#include <cstddef> //std::size_t

#include "headers/Config.hpp"
#include "headers/EnemyData.hpp"
#include "headers/Util.hpp"

namespace {
	std::string validateFileName(const std::string& fileName) {
		if (Util::isBlank(fileName)) throw std::invalid_argument("Nom du fichier de l'image dans la data de l'ennemi vide");
		return fileName;
	}

	std::string validateName(const std::string& name) {
		if (Util::isBlank(name)) throw std::invalid_argument("Nom dans la data de l'ennemi vide");
		return name;
	}

	void checkArguments(int hpMax, int xp, int goldCoins) {
		if (hpMax < 1) throw std::invalid_argument("hpMax < 1");
		if (xp < 0) throw std::invalid_argument("xp < 0");
		if (goldCoins < 0) throw std::invalid_argument("goldCoins < 0");
	}
}

/** Constructeur */
EnemyData::EnemyData(SDL_Renderer* renderer, const std::string& fileName, const std::string& name, int hpMax, int xp, int goldCoins)
	 : name_(validateName(name)),
	   texture_(renderer, std::string(Config::ENEMIES_DIRECTORY) + '/' + validateFileName(fileName)),
	   hpMax_(hpMax), xp_(xp), goldCoins_(goldCoins) {
	checkArguments(hpMax, xp, goldCoins);

	// Filtrage linéaire des sprites HD des ennemis
	if (SDL_SetTextureScaleMode(texture_.get(), SDL_ScaleModeLinear) != 0) {
		throw std::runtime_error("Echec SDL_SetTextureScaleMode pour " + fileName + " : " + SDL_GetError());
	}

	for (int i = 0; i < ROWS; ++i) {
		const int y = i * REGION_HEIGHT;
		const int rowIndex = i * COLS;
		for (int j = 0; j < COLS; ++j) {
			const auto index = static_cast<std::size_t>(rowIndex + j);
			textureRegions_[index] = {j * REGION_WIDTH, y, REGION_WIDTH, REGION_HEIGHT};
		}
	}
}

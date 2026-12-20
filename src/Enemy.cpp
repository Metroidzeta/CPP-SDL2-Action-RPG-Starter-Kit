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
#include <string>
#include <stdexcept>
#include <limits> // std::numeric_limits

#include "headers/Config.hpp"
#include "headers/Enemy.hpp"
#include "headers/EnemyData.hpp"
#include "resources/headers/Texture.hpp"

namespace {
	int cellToPixel(int cell) {
		if (cell < 0) throw std::invalid_argument("Coordonnée de cellule négative");
		if (cell > std::numeric_limits<int>::max() / Config::CELL_SIZE) {
			throw std::invalid_argument("Overflow position cellule");
		}
		return cell * Config::CELL_SIZE;
	}
}

/** Constructeur */
Enemy::Enemy(const EnemyData& data, int xCell, int yCell)
	 : data_(data),
	   position_(cellToPixel(xCell), cellToPixel(yCell)),
	   hitbox_{position_.getX(), position_.getY(), Config::CELL_SIZE, Config::CELL_SIZE},
	   hpGauge_(data.getHpMax(), data.getHpMax()) {}

/** Affichage de l'ennemi */
void Enemy::draw(SDL_Renderer* renderer, std::size_t regionIndex, const SDL_Rect& dstRect) const {
	if (!renderer) throw std::invalid_argument("Renderer NULL");

	const auto& regions = data_.getTextureRegions();
	if (regionIndex >= regions.size()) throw std::out_of_range("Indice region ennemi invalide : " + std::to_string(regionIndex));

	const SDL_Rect& srcRect = regions[regionIndex];
	if (SDL_RenderCopy(renderer, data_.getTexture().get(), &srcRect, &dstRect) != 0) {
		throw std::runtime_error(std::string("Echec SDL_RenderCopy ennemi : ") + SDL_GetError());
	}
}

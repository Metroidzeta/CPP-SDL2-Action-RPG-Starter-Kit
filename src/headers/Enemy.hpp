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

#include <cstddef> // std::size_t
#include <SDL2/SDL.h>

#include "Position.hpp"
#include "Gauge.hpp"

class EnemyData;

class Enemy final {
private:
	const EnemyData& data_;
	Position position_;
	SDL_Rect hitbox_;
	Gauge hpGauge_;

public:
	/** Constructeur */
	Enemy(const EnemyData& data, int xCell, int yCell);

	/** Getters */
	int getX()                  const noexcept { return position_.getX(); }
	int getY()                  const noexcept { return position_.getY(); }
	int getXCell()              const noexcept { return position_.getXCell(); }
	int getYCell()              const noexcept { return position_.getYCell(); }
	const SDL_Rect& getHitbox() const noexcept { return hitbox_; }
	Gauge& getHpGauge()               noexcept { return hpGauge_; }
	const Gauge& getHpGauge()   const noexcept { return hpGauge_; }
	const EnemyData& getData()  const noexcept { return data_; }

	/** Affichage de l'ennemi */
	void draw(SDL_Renderer* renderer, std::size_t regionIndex, const SDL_Rect& dstRect) const;
};

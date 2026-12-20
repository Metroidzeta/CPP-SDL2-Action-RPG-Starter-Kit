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

#include <array>
#include <string>
#include <SDL2/SDL.h>

#include "../resources/headers/Texture.hpp"

/** Données partagées entre les ennemis d'un même type. */
class EnemyData final {
private:
	static constexpr int REGION_WIDTH = 128;
	static constexpr int REGION_HEIGHT = 128;
	static constexpr int ROWS = 4;
	static constexpr int COLS = 9;
	static constexpr int TOTAL_REGIONS = ROWS * COLS;

	std::string name_;
	Texture texture_;
	std::array<SDL_Rect, TOTAL_REGIONS> textureRegions_{};
	int hpMax_;
	int xp_;
	int goldCoins_;

public:
	/** Constructeur */
	EnemyData(SDL_Renderer* renderer, const std::string& fileName, const std::string& name, int hpMax, int xp, int goldCoins);

	/** Copie et déplacement interdits */
	EnemyData(const EnemyData&) = delete;
	EnemyData& operator=(const EnemyData&) = delete;
	EnemyData(EnemyData&&) = delete;
	EnemyData& operator=(EnemyData&&) = delete;

	/** Getters */
	const std::string& getName()                                   const noexcept { return name_; }
	const Texture& getTexture()                                    const noexcept { return texture_; }
	const std::array<SDL_Rect, TOTAL_REGIONS>& getTextureRegions() const noexcept { return textureRegions_; }
	int getHpMax()                                                 const noexcept { return hpMax_; }
	int getXp()                                                    const noexcept { return xp_; }
	int getGoldCoins()                                             const noexcept { return goldCoins_; }
};

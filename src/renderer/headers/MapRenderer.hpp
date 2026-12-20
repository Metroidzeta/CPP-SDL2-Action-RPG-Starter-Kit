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

#include <unordered_map>
#include <span>
#include <cstddef> // std::size_t
#include <SDL2/SDL.h> // SDL_Rect

#include "../../headers/GameMap.hpp"
#include "../../resources/headers/Texture.hpp"

class Camera; // déclaration anticipée
class Hero;
class RendererContext;

/**
 * Gestion du rendu de la carte.
 */
class MapRenderer final {
private:
	static constexpr std::size_t MAX_DAMAGE_CACHE_ENTRIES = 128;

	const Camera& camera_;
	const Hero& hero_;
	RendererContext& ctx_;
	GameMap::CellBounds bounds_{};

	mutable std::unordered_map<int, Texture> redDamageCache_;
	mutable std::unordered_map<int, Texture> whiteDamageCache_;

public:
	/** Constructeur **/
	MapRenderer(const Camera& camera, const Hero& hero, RendererContext& ctx) noexcept;

	/** Calcule les bornes d'affichage visibles par la caméra. **/
	void calculateDisplayBounds();

	/** Affichage - Carte **/
	void drawLayer(std::size_t layerIndex) const;
	void drawWalls() const;
	void drawEnemies() const;
	void drawDamage(int number, bool isCritical, double t, std::span<const SDL_Rect> enemyHitboxes) const;

	void clearTextCache() noexcept;
};

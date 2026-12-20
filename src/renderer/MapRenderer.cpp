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
#include <string> // std::to_string
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "headers/MapRenderer.hpp"
#include "../headers/Enemy.hpp"
#include "../headers/Util.hpp"
#include "../headers/Camera.hpp"
#include "../headers/Hero.hpp"
#include "../headers/Tileset.hpp"
#include "../headers/Config.hpp"
#include "headers/RendererContext.hpp"
#include "headers/RenderMetrics.hpp"

using namespace RenderMetrics;

/** Constructeur **/
MapRenderer::MapRenderer(const Camera& camera, const Hero& hero, RendererContext& ctx) noexcept
	 : camera_(camera), hero_(hero), ctx_(ctx) {}

/** Calcule les bornes d'affichage visibles par la caméra. **/
void MapRenderer::calculateDisplayBounds() {
	const int xCellCam = static_cast<int>(std::floor(-camera_.getX() / static_cast<double>(Config::CELL_SIZE)));
	const int yCellCam = static_cast<int>(std::floor(-camera_.getY() / static_cast<double>(Config::CELL_SIZE)));
	const GameMap& gameMap = hero_.getCurrentGameMap();

	bounds_ = GameMap::CellBounds{
		std::max(xCellCam - 1, 0), // x0
		std::min(xCellCam + Config::WINDOW_WIDTH_CELLS + 2, gameMap.getWidth()), // x1
		std::max(yCellCam - 1, 0), // y0
		std::min(yCellCam + Config::WINDOW_HEIGHT_CELLS + 2, gameMap.getHeight()) // y1
	};

	if (Config::DEBUG_MODE) std::printf("displayBounds xCells: %d-%d, yCells: %d-%d\n", bounds_.x0, bounds_.x1, bounds_.y0, bounds_.y1);
}

/** Affichage - Carte **/
void MapRenderer::drawLayer(std::size_t layerIndex) const {
	const int xCam = static_cast<int>(camera_.getX()), yCam = static_cast<int>(camera_.getY());
	const GameMap& gameMap = hero_.getCurrentGameMap();
	const Tileset& tileset = gameMap.getTileset();

	const int cellSize = Config::CELL_SIZE;
	SDL_Rect dstRect{0, 0, cellSize, cellSize};

	for (int i = bounds_.y0; i < bounds_.y1; ++i) {
		for (int j = bounds_.x0; j < bounds_.x1; ++j) {
			const int numTile = gameMap.getTileNumber(layerIndex, i, j) - 1;
			if (numTile >= 0) {
				const auto tileIndex = static_cast<std::size_t>(numTile);
				Util::setLocation(dstRect, j * cellSize + xCam, i * cellSize + yCam);
				ctx_.drawTexture(tileset.getTexture(), tileset.getTile(tileIndex), dstRect);
			}
		}
	}
}

void MapRenderer::drawWalls() const {
	const int xCam = static_cast<int>(camera_.getX()), yCam = static_cast<int>(camera_.getY());
	const GameMap& gameMap = hero_.getCurrentGameMap();

	const int cellSize = Config::CELL_SIZE;
	SDL_Rect wallRect{0, 0, cellSize, cellSize};

	for (int i = bounds_.y0; i < bounds_.y1; ++i) {
		for (int j = bounds_.x0; j < bounds_.x1; ++j) {
			if (gameMap.isWall(i, j)) {
				Util::setLocation(wallRect, j * cellSize + xCam, i * cellSize + yCam);
				ctx_.drawRectangle(wallRect, Config::PURPLE_TRANSPARENT);
			}
		}
	}
}

void MapRenderer::drawEnemies() const {
	const int xCam = static_cast<int>(camera_.getX()), yCam = static_cast<int>(camera_.getY());
	const GameMap& gameMap = hero_.getCurrentGameMap();

	SDL_Rect dstRect{0, 0, Config::CELL_SIZE, Config::CELL_SIZE};

	for (const Enemy& enemy : gameMap.getEnemies()) {
		const int xCell = enemy.getXCell(), yCell = enemy.getYCell();

		if (xCell >= bounds_.x0 && xCell < bounds_.x1 &&
			yCell >= bounds_.y0 && yCell < bounds_.y1) {
			Util::setLocation(dstRect, enemy.getX() + xCam, enemy.getY() + yCam);
			enemy.draw(ctx_.getRenderer(), 28, dstRect);
		}
	}
}

void MapRenderer::drawDamage(int number, bool isCritical, double t, std::span<const SDL_Rect> enemyHitboxes) const {
	if (enemyHitboxes.empty() || !std::isfinite(t) || t < 0.0 || t >= 1.0) return;

	auto& cache = isCritical ? redDamageCache_ : whiteDamageCache_;
	auto it = cache.find(number);

	if (it == cache.end()) {
		const SDL_Color color = isCritical ? Config::RED : Config::WHITE;
		if (cache.size() >= MAX_DAMAGE_CACHE_ENTRIES) cache.clear();

		it = cache.try_emplace(number, ctx_.createTextureFromText(ctx_.getDefaultFont(), std::to_string(number), color)).first;
	}

	const Texture& texture = it->second;

	int width = 0, height = 0;
	texture.querySize(width, height);

	const int xCam = static_cast<int>(camera_.getX()), yCam = static_cast<int>(camera_.getY());
	const float yOffset = static_cast<float>(WH_20PERCENT * t);

	for (const SDL_Rect& hitbox : enemyHitboxes) {
		const float x = static_cast<float>(hitbox.x) + static_cast<float>(xCam) + static_cast<float>(hitbox.w) / 2.0f;
		const float y = static_cast<float>(hitbox.y) + static_cast<float>(yCam) - static_cast<float>(hitbox.h) / 2.0f - yOffset;

		const SDL_Rect dstRect{ctx_.toWindowX(x) - width / 2, ctx_.toWindowY(y), width, height};
		ctx_.drawTexture(texture, dstRect);
	}
}

void MapRenderer::clearTextCache() noexcept {
	redDamageCache_.clear();
	whiteDamageCache_.clear();
}

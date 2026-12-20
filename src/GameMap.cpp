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
#include <algorithm> // std::max, std::min
#include <cstdio> // std::printf
#include <format>
#include <stdexcept>
#include <utility> // std::move

#include "headers/Config.hpp"
#include "events/Event.hpp"
#include "headers/GameMap.hpp"
#include "headers/Util.hpp"
#include "headers/Tileset.hpp"

namespace {
	template<typename Matrix>
	bool hasDimensions(const Matrix& matrix, std::size_t width, std::size_t height) {
		if (matrix.size() != height) return false;

		return std::all_of(matrix.begin(), matrix.end(),
			[width](const auto& row) {
				return row.size() == width;
			}
		);
	}

	void validateLayerTileNumbers(const GameMap::IntMatrix& layer, std::size_t layerIndex, const std::string& gameMapName, const Tileset& tileset) {
		for (std::size_t row = 0; row < layer.size(); ++row) {
			for (std::size_t column = 0; column < layer[row].size(); ++column) {
				const int tileNumber = layer[row][column];

				if (!tileset.isValidLayerTileNumber(tileNumber)) {
					throw std::invalid_argument(std::format(
						"Carte[{}] : numéro de tuile invalide {} dans la couche {} à la position [colonne={}, ligne={}] | valeur attendue entre {} et {}",
						gameMapName, tileNumber, layerIndex, column, row, Tileset::EMPTY_TILE, tileset.getTileCount()
					));
				}
			}
		}
	}
}

const GameMap::RectMatrix GameMap::GLOBAL_RECT_MATRIX = GameMap::createGlobalRectMatrix();

/** Méthodes statiques privées **/
GameMap::RectMatrix GameMap::createGlobalRectMatrix() {
	RectMatrix matrix{};
	const int cellSize = Config::CELL_SIZE;
	for (std::size_t i = 0; i < MATRIX_SIZE_MAX; ++i) {
		const int y = static_cast<int>(i) * cellSize;
		for (std::size_t j = 0; j < MATRIX_SIZE_MAX; ++j) {
			matrix[i][j] = { static_cast<int>(j) * cellSize, y, cellSize, cellSize };
		}
	}
	return matrix;
}

void GameMap::checkArguments(const std::string& name, int width, int height) {
	if (Util::isBlank(name)) throw std::invalid_argument("Carte: nom null ou vide");
	if (width < 1 || width > MATRIX_SIZE_MAX) throw std::invalid_argument(std::format("Carte[{}] : largeur invalide {} ; valeur attendue entre 1 et {}", name, width, MATRIX_SIZE_MAX));
	if (height < 1 || height > MATRIX_SIZE_MAX) throw std::invalid_argument(std::format("Carte[{}] : hauteur invalide {} ; valeur attendue entre 1 et {}", name, height, MATRIX_SIZE_MAX));
}

/** Constructeurs **/
GameMap::GameMap(const std::string& name, int width, int height, const Tileset& tileset, const Music* music, IntMatrix l0, IntMatrix l1, IntMatrix l2, BoolMatrix walls)
	 : name_(name), width_(width), height_(height), tileset_(&tileset), music_(music) {
	checkArguments(name, width, height);

	const auto cols = static_cast<std::size_t>(width_);
	const auto rows = static_cast<std::size_t>(height_);

	std::array<IntMatrix, LAYERS_COUNT> srcLayers { std::move(l0), std::move(l1), std::move(l2) };
	for (std::size_t l = 0; l < LAYERS_COUNT; ++l) {
		if (srcLayers[l].empty()) {
			layers_[l] = IntMatrix(rows, std::vector<int>(cols, Tileset::EMPTY_TILE));
		} else {
			if (!hasDimensions(srcLayers[l], cols, rows)) {
				throw std::invalid_argument(std::format("Carte[{}]: dimensions invalides pour la couche {}", name_, l));
			}
			validateLayerTileNumbers(srcLayers[l], l, name_, tileset);
			layers_[l] = std::move(srcLayers[l]);
		}
	}

	if (walls.empty()) {
		walls_ = BoolMatrix(rows, std::vector<bool>(cols, false));
	} else {
		if (!hasDimensions(walls, cols, rows)) {
			throw std::invalid_argument("Carte[" + name_ + "]: dimensions invalides pour la matrice de murs");
		}
		walls_ = std::move(walls);
	}
}

GameMap GameMap::createEmptyGameMap(const std::string& name, int width, int height, const Tileset& tileset, const Music* music) {
	return GameMap(name, width, height, tileset, music, {}, {}, {}, {});
}

bool GameMap::isInvalidMatrixIndex(int i, int j) const noexcept { return i < 0 || i >= height_ || j < 0 || j >= width_; }

GameMap::CellBounds GameMap::getCellBounds(const SDL_Rect& rect) const noexcept {
	const int cellSize = Config::CELL_SIZE;

	return CellBounds{
		std::max(0, rect.x / cellSize),
		std::min(width_, (rect.x + rect.w - 1) / cellSize + 1),
		std::max(0, rect.y / cellSize),
		std::min(height_, (rect.y + rect.h - 1) / cellSize + 1)
	};
}

/** Getters **/
int GameMap::getTileNumber(std::size_t layerIndex, int i, int j) const {
	if (layerIndex >= LAYERS_COUNT) throw std::out_of_range("couche >= " + std::to_string(LAYERS_COUNT));
	if (isInvalidMatrixIndex(i, j)) throw std::out_of_range("i < 0 ou i >= " + std::to_string(height_) + " ou j < 0 ou j >= " + std::to_string(width_));
	const auto row = static_cast<std::size_t>(i);
	const auto col = static_cast<std::size_t>(j);
	return layers_[layerIndex][row][col];
}

bool GameMap::isWall(int i, int j) const {
	if (isInvalidMatrixIndex(i, j)) throw std::out_of_range("i < 0 ou i >= " + std::to_string(height_) + " ou j < 0 ou j >= " + std::to_string(width_));
	const auto row = static_cast<std::size_t>(i);
	const auto col = static_cast<std::size_t>(j);
	return walls_[row][col];
}

/** Méthodes utilitaires **/
// --- Collisions murs ---
bool GameMap::hasWallCollision(const SDL_Rect& rect) const noexcept {
	const CellBounds b = getCellBounds(rect);
	if (Config::DEBUG_MODE) std::printf("x0: %d, x1: %d, y0: %d, y1: %d\n", b.x0, b.x1, b.y0, b.y1);

	for (int y = b.y0; y < b.y1; ++y) {
		const auto row = static_cast<std::size_t>(y);
		for (int x = b.x0; x < b.x1; ++x) {
			const auto col = static_cast<std::size_t>(x);
			if (walls_[row][col] && SDL_HasIntersection(&rect, &GLOBAL_RECT_MATRIX[row][col])) return true;
		}
	}
	return false;
}

// --- Collisions events ---
std::array<const EventGroup*, 4> GameMap::findCollidingEvents(const SDL_Rect& heroHitbox) const noexcept {
	std::array<const EventGroup*, 4> eventGroups{};
	std::size_t count = 0;
	const CellBounds b = getCellBounds(heroHitbox);

	for (int y = b.y0; y < b.y1; ++y) {
		const auto row = static_cast<std::size_t>(y);
		for (int x = b.x0; x < b.x1; ++x) {
			const auto col = static_cast<std::size_t>(x);
			const auto it = events_.find(CellCoord{x, y});
			if (it == events_.end() || !SDL_HasIntersection(&heroHitbox, &GLOBAL_RECT_MATRIX[row][col])) continue; // s'il n'y a pas de groupe d'events ou de collision avec ce groupe

			eventGroups[count++] = &it->second;
			if (count == eventGroups.size()) return eventGroups;
		}
	}

	return eventGroups;
}

// --- Ajouter un event ---
void GameMap::addEvent(std::size_t numPage, int xCell, int yCell, std::unique_ptr<Event> ev) {
	if (isInvalidMatrixIndex(yCell, xCell)) {
		throw std::invalid_argument(std::format("Carte[{}] : coordonnées d’événement hors limites [xCell:{}, yCell:{}]", name_, xCell, yCell));
	}
	if (!ev) throw std::invalid_argument("Event null ajouté à la carte " + name_);
	CellCoord coord{xCell, yCell};
	auto& eventGroup = events_[coord];
	eventGroup.add(numPage, std::move(ev));
}

// --- Ajouter un ennemi ---
void GameMap::addEnemy(Enemy&& enemy) {
	const int xCell = enemy.getXCell();
	const int yCell = enemy.getYCell();

	if (isInvalidMatrixIndex(yCell, xCell)) {
		throw std::invalid_argument(std::format("Carte[{}] : coordonnées de l'ennemi hors limites [xCell:{}, yCell:{}]", name_, xCell, yCell));
	}

	enemies_.push_back(std::move(enemy));
}

/** Égalité **/
bool GameMap::operator==(const GameMap& other) const {
	return name_     == other.name_
		&& width_    == other.width_
		&& height_   == other.height_
		&& tileset_  == other.tileset_ // même pointeur de tileset
		&& music_    == other.music_  // même pointeur de musique (ou nullptr)
		&& layers_   == other.layers_
		&& walls_    == other.walls_;
		//&& events_ == other.events_;  // nécessite operator== sur CellCoord et EventGroup
}

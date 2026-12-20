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
#include "headers/Hero.hpp"
#include "headers/GameMap.hpp"
#include "headers/Util.hpp"

#include <cassert> // assert
#include <cstddef> // std::size_t
#include <cmath> // std::isfinite
#include <cstdio> // std::printf
#include <format>
#include <ostream>
#include <sstream> // std::ostringstream
#include <stdexcept>

namespace {
	int checkedCellToPixel(int cell, int limit) {
		if (cell < 0 || cell >= limit) throw std::invalid_argument("Coordonnee de cellule invalide");
		return cell * Config::CELL_SIZE;
	}
}

/** Méthodes statiques **/
void Hero::checkArguments(const std::string& name, int level, int goldCoins, float critChancePercent) {
	if (Util::isBlank(name)) throw std::invalid_argument("Nom du héros null ou vide");
	if (Util::utf8ToUtf32(name).size() > static_cast<std::size_t>(Config::HERO_NAME_SIZE_MAX)) throw std::invalid_argument("Nom du héros trop long");
	if (level < 1 || level > Config::LEVEL_MAX) throw std::invalid_argument("Niveau du héros " + name + " < 1 ou > " + std::to_string(Config::LEVEL_MAX));
	if (goldCoins < 0) throw std::invalid_argument("Pieces d'or du héros " + name + " < 0");
	if (!std::isfinite(critChancePercent) || critChancePercent < 0.0f || critChancePercent > 100.0f) {
		throw std::invalid_argument(std::format("Pourcentage de chance de coups critiques du héros {} invalide : {:.2f}", name, critChancePercent));
	}
}

int Hero::alignToTile(int value) noexcept { return value - (value % Config::CELL_SIZE); }

/** Constructeur **/
Hero::Hero(const std::string& name, const Skin& skin, HeroClass hc, int level, int goldCoins, int xCell, int yCell, GameMap& gameMap, float critChancePercent)
	 : name_(name), skin_(&skin), heroClass_(hc), level_(level), goldCoins_(goldCoins), position_(checkedCellToPixel(xCell, gameMap.getWidth()), checkedCellToPixel(yCell, gameMap.getHeight())),
	   screenPosition_(alignToTile(Config::WINDOW_WIDTH / 2), alignToTile(Config::WINDOW_HEIGHT / 2)), currentGameMap_(&gameMap) {
	checkArguments(name, level, goldCoins, critChancePercent);

	hitbox_ = SDL_Rect{ getX(), getY(), Config::CELL_SIZE, Config::CELL_SIZE };
	proposedHitbox_ = hitbox_;
	critChanceRatio_ = critChancePercent / 100.0f; // divise par 100 (pour obtenir un ratio)
	updateOffset();
}

/** Méthodes privées **/
void Hero::incrementMoveFrame() noexcept { moveFrame_ = (moveFrame_ + 1) % MOVE_FRAME_COUNT; }

void Hero::updateOffset() noexcept {
	xOffset_ = getXScreen() - getX();
	yOffset_ = getYScreen() - getY();
}

void Hero::updateSwordHitbox() noexcept {
	constexpr int cellSize = Config::CELL_SIZE;
	constexpr int halfCell = cellSize / 2;
	const int x = getX(), y = getY();

	switch (direction_) {
		case Direction::DOWN:  swordHitbox_ = {x, y + halfCell + OFFSET_SWORD_PX, cellSize, halfCell}; break;
		case Direction::LEFT:  swordHitbox_ = {x - OFFSET_SWORD_PX, y, halfCell, cellSize};            break;
		case Direction::RIGHT: swordHitbox_ = {x + halfCell + OFFSET_SWORD_PX, y, halfCell, cellSize}; break;
		case Direction::UP:    swordHitbox_ = {x, y - halfCell + OFFSET_SWORD_PX, cellSize, halfCell}; break;
	}
}

/** Méthodes utilitaires publiques **/
void Hero::updatePosition(int x, int y) noexcept { position_.set(x, y); Util::setLocation(hitbox_, x, y); updateOffset(); }
void Hero::addAlignment(int value)      noexcept { alignGauge_.add(value); }
void Hero::addHp(int value)             noexcept { hpGauge_.add(value); }
void Hero::addMp(int value)             noexcept { mpGauge_.add(value); }
void Hero::levelUp()                    noexcept { if (level_ < Config::LEVEL_MAX) ++level_; }

bool Hero::move(Direction d) {
	assert(static_cast<std::size_t>(d) < DIRECTION_COUNT);
	Util::setLocation(proposedHitbox_, getX(), getY()); // Copie la position actuelle dans la hitbox temporaire
	const int delta = Config::HERO_MOVE_STEP;
	switch (d) {
		case Direction::DOWN:  proposedHitbox_.y += delta; break;
		case Direction::LEFT:  proposedHitbox_.x -= delta; break;
		case Direction::RIGHT: proposedHitbox_.x += delta; break;
		case Direction::UP:    proposedHitbox_.y -= delta; break;
	}

	direction_ = d;
	if (proposedHitbox_.x >= 0 && proposedHitbox_.y >= 0
		&& proposedHitbox_.x <= (currentGameMap_->getWidth() - 1) * Config::CELL_SIZE
		&& proposedHitbox_.y <= (currentGameMap_->getHeight() - 1) * Config::CELL_SIZE
		&& !currentGameMap_->hasWallCollision(proposedHitbox_)) {

		updatePosition(proposedHitbox_.x, proposedHitbox_.y);
		incrementMoveFrame();
		std::printf("%s s'est deplacé vers %-6s : %s\n", name_.c_str(), ::toString(direction_).data(), position_.toStringCells().c_str());
		return true;
	}

	return false;
}

/** toString() **/
std::string Hero::toString() const {
	std::ostringstream oss;
	oss << "Hero[nom: " << name_ << ", classe: " << heroClass_ << ", niveau: " << level_ << ", HP: " << hpGauge_ << ", MP: " << mpGauge_ << ", position: " << position_ << ']';
	return oss.str();
}

/** Operator << pour cout **/
std::ostream& operator<<(std::ostream& os, const Hero& hero) {
	return os << hero.toString();
}

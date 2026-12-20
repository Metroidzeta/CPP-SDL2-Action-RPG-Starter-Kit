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

#include <stdexcept>
#include <string> // comparaison et affichage des noms
#include <format>
#include <iostream> // std::cout

#include "Event.hpp"
#include "../headers/GameMap.hpp"
#include "../headers/AudioManager.hpp"
#include "../headers/Config.hpp"
#include "../headers/GameContext.hpp"
#include "../headers/Hero.hpp"

/**
 * Événement de téléportation.
 * Stocke la carte de destination + les coordonnées x et y en pixels.
 */
class Event_TP final : public Event {
private:
	int x_, y_; // en pixels
	GameMap& gameMap_;

public:
	/** Constructeur **/
	Event_TP(int xCell, int yCell, GameMap& gameMap): gameMap_(gameMap) {
		if (xCell < 0 || xCell >= gameMap.getWidth() || yCell < 0 || yCell >= gameMap.getHeight()) {
			throw std::invalid_argument(std::format(
				"Event_TP : coordonnées [{}, {}] hors limites dans la carte \"{}\"",
				xCell, yCell, gameMap.getName()
			));
		}
		x_ = xCell * Config::CELL_SIZE; // vraie valeur de x : il faut multiplier par CELL_SIZE
		y_ = yCell * Config::CELL_SIZE; // vraie valeur de y : il faut multiplier par CELL_SIZE
	}

	/** Autres méthodes **/
	void execute(GameContext& gc) const override {
		//damageVisible = 0;
		gc.getAudioManager().playMusic(gameMap_.getMusic());
		Hero& hero = gc.getHero();
		hero.setCurrentGameMap(gameMap_);
		hero.updatePosition(x_, y_);
		std::cout << "Teleportation de " << hero.getName() << " vers " << gameMap_.getName() << " " << hero.getPositionCellsString() << '\n';
	}

	bool operator==(const Event_TP& other) const noexcept {
		return x_ == other.x_
			&& y_ == other.y_
			&& gameMap_.getName() == other.gameMap_.getName();
	}

	bool operator!=(const Event_TP& other) const noexcept {
		return !(*this == other);
	}
};

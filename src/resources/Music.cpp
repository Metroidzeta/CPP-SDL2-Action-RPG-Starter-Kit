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
#include <format> // std::format

#include "../headers/Config.hpp"
#include "../headers/Util.hpp"
#include "headers/Music.hpp"

/** Constructeur **/
Music::Music(const std::string& fileName)
	 : name_(fileName) {
	if (Util::isBlank(name_)) throw std::invalid_argument("Nom fichier de la musique vide");

	const std::string path = std::string(Config::MUSIC_DIRECTORY) + '/' + fileName;
	track_ = Mix_LoadMUS(path.c_str());
	if (!track_) throw std::runtime_error(std::format("Echec chargement musique : {} | Mix_GetError: {}", fileName, Mix_GetError()));
}

/** Destructeur **/
Music::~Music() noexcept { Mix_FreeMusic(track_); }

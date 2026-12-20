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

#include "Event.hpp"
#include "../headers/AudioManager.hpp"
#include "../headers/GameContext.hpp"

class Music;

/**
 * Événement : jouer une musique.
 * Stocke une référence vers une Musique.
 */
class Event_PLAY_MUSIC final : public Event {
private:
	const Music& music_;

public:
	/** Constructeur **/
	explicit Event_PLAY_MUSIC(const Music& music) : music_(music) {}

	/** Autres méthodes **/
	void execute(GameContext& gc) const override { gc.getAudioManager().playMusic(&music_); }
};

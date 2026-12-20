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
#include <optional>

#include "headers/Util.hpp"
#include "headers/Controls.hpp"

namespace {
	using GameKey = Controls::GameKey;
}

/** Conversion des codes SDL en commandes du jeu. */
constexpr std::optional<GameKey> fromSDLKey(SDL_Keycode key) noexcept {
	switch (key) {
		case SDLK_UP:        return GameKey::UP;
		case SDLK_DOWN:      return GameKey::DOWN;
		case SDLK_LEFT:      return GameKey::LEFT;
		case SDLK_RIGHT:     return GameKey::RIGHT;
		case SDLK_a:         return GameKey::A;
		case SDLK_b:         return GameKey::B;
		case SDLK_q:         return GameKey::Q;
		case SDLK_s:         return GameKey::S;
		case SDLK_SPACE:     return GameKey::SPACE;
		case SDLK_RETURN:    return GameKey::ENTER;
		case SDLK_ESCAPE:    return GameKey::ESCAPE;
		case SDLK_BACKSPACE: return GameKey::BACKSPACE;
		case SDLK_F1:        return GameKey::F1;
		case SDLK_F3:        return GameKey::F3;
		case SDLK_F5:        return GameKey::F5;
		default:             return std::nullopt;
	}
}

/** Collecte les événements SDL2. */
void Controls::handleEvent(const SDL_Event& event) {
	if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) { // Si une touche est pressée ou relâchée
		const auto key = fromSDLKey(event.key.keysym.sym);
		if (!key) return;

		KeyState& state = pendingStates_[toIndex(*key)];

		if (event.type == SDL_KEYDOWN) { // Si une touche est pressée
			const bool repeat = event.key.repeat != 0;

			if (!repeat && !state.held) {
				state.pressed = true;
			}

			// Enregistrer chaque suppression, répétitions comprises.
			if (textInputEnabled_ && *key == GameKey::BACKSPACE) {
				pendingTextInputOperations_.push_back({TextInputAction::BACKSPACE});
			}

			state.held = true;
		} else {
			if (state.held) {
				state.released = true;
			}

			state.held = false;
		}
	} else if (event.type == SDL_TEXTINPUT && textInputEnabled_) {
		for (const char32_t ch : Util::utf8ToUtf32(event.text.text)) {
			if (ch < 32 || (ch >= 127 && ch <= 159)) continue; // caractère UTF-8 autorisé

			pendingTextInputOperations_.push_back({TextInputAction::INSERT, ch});
		}
	}
}

/** Publie les états pour le tick courant. */
void Controls::beginTick() noexcept {
	for (std::size_t i = 0; i < KEY_COUNT; ++i) {
		tickStates_[i] = pendingStates_[i];

		pendingStates_[i].pressed = false;
		pendingStates_[i].released = false;
	}

	tickTextInputOperations_.swap(pendingTextInputOperations_);
	pendingTextInputOperations_.clear();
}

/** Touche maintenue enfoncée. */
bool Controls::isHeld(GameKey key) const noexcept { return tickStates_[toIndex(key)].held; }

/** Touche nouvellement pressée. */
bool Controls::isPressed(GameKey key) const noexcept { return tickStates_[toIndex(key)].pressed; }

/** Touche relâchée. */
bool Controls::isReleased(GameKey key) const noexcept { return tickStates_[toIndex(key)].released; }

/** Active ou désactive la saisie de texte. */
void Controls::setTextInputEnabled(bool enabled) noexcept {
	if (textInputEnabled_ == enabled) return;

	textInputEnabled_ = enabled;

	if (enabled) {
		SDL_StartTextInput();
	} else {
		SDL_StopTextInput();
		pendingTextInputOperations_.clear();
	}
}

/** Réinitialise tous les états clavier. */
void Controls::clear() noexcept {
	pendingStates_.fill({});
	tickStates_.fill({});

	pendingTextInputOperations_.clear();
	tickTextInputOperations_.clear();
}

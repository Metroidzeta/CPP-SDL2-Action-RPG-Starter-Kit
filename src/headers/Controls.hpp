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
#include <cassert> // assert
#include <cstddef>
#include <vector>
#include <SDL2/SDL.h>

/**
 * Gère l’ensemble des contrôles clavier du jeu.
 *
 * Cette classe centralise l’état des touches pressées.
 * Elle traduit les codes clavier SDL2 (SDL_Event) en touches logiques du jeu.
 */
class Controls final {

public:
	/** Touches reconnues **/
	enum class GameKey {
		UP, DOWN, LEFT, RIGHT,
		A, B, Q, S,
		SPACE, ENTER, ESCAPE, BACKSPACE,
		F1, F3, F5,
		COUNT
	};

	enum class TextInputAction {
		INSERT, BACKSPACE
	};

	struct TextInputOperation {
		TextInputAction action;
		char32_t character = U'\0';
	};

	Controls() = default;
	/** Copie et affectation interdites **/
	Controls(const Controls&) = delete;
	Controls& operator=(const Controls&) = delete;

	/** Méthodes utilitaires **/
	void handleEvent(const SDL_Event& event); // Détection des touches
	void beginTick() noexcept;

	bool isHeld(GameKey key) const noexcept;
	bool isPressed(GameKey key) const noexcept;
	bool isReleased(GameKey key) const noexcept;

	/** Getters **/
	const std::vector<TextInputOperation>& getTextInputOperations() const noexcept { return tickTextInputOperations_; }

	/** Setters **/
	void setTextInputEnabled(bool enabled) noexcept;

	void clear() noexcept;

private:
	struct KeyState {
		bool held = false;
		bool pressed = false;
		bool released = false;
	};

	static constexpr std::size_t KEY_COUNT = static_cast<std::size_t>(GameKey::COUNT);
	static constexpr std::size_t toIndex(GameKey key) noexcept {
		const auto index = static_cast<std::size_t>(key);
		assert(index < KEY_COUNT);
		return index;
	}

	std::array<KeyState, KEY_COUNT> pendingStates_{};
	std::array<KeyState, KEY_COUNT> tickStates_{};

	std::vector<TextInputOperation> pendingTextInputOperations_;
	std::vector<TextInputOperation> tickTextInputOperations_;

	bool textInputEnabled_ = false;
};

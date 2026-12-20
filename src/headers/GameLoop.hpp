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
#include <vector>
#include <unordered_map>
#include <SDL2/SDL.h>

#include "../resources/headers/Font.hpp"

class Controls;
class GameWindow;
class Hero;
class GameContext;
class Renderer;
class Camera;
class EventGroup;
class Event;
class Event_MSG;

/**
 * Classe principale de la boucle de rendu
 */
class GameLoop final {
private:
	static constexpr Uint64 ATTACK_NANOS_COOLDOWN = 666'666'666ULL; // environ 667 ms (2/3 seconde)
	static constexpr Uint64 ATTACK_ACTIVE_NANOS = 50'000'000ULL; // 50 ms
	static constexpr int FLASK_ANIMATION_FRAME_COUNT = 3;
	static constexpr int MAX_UPDATES_PER_FRAME = 5;

	GameContext& gc_;
	GameWindow& gameWindow_;
	Renderer& renderer_;
	Controls& controls_;

	bool isRunning_ = false;
	bool wallsVisible_ = false, menuVisible_ = false;
	int flaskFrame_ = 0, messageCooldown_ = 0;
	Uint64 frames_ = 0ULL, attackStartedAt_ = 0ULL, damageStartTimeNanos_ = 0ULL;
	bool showDamage_ = false;
	bool lastHitWasCritical_ = false;
	bool refreshNextFrame_ = false;
	std::array<const EventGroup*, 4> triggeredEventGroups_{};
	const EventGroup* currentEventGroup_ = nullptr;
	const Event_MSG* currentMessageEvent_ = nullptr;

	Hero& hero_;
	Camera& camera_;
	std::vector<SDL_Rect> hitEnemyHitboxes_;
	std::unordered_map<std::string, Font>& fonts_;
	float loadedFontScale_ = 1.0f;

	/** Méthodes privées **/
	void updateWindowTitle(double fps);
	void refreshWindowDependentRendering();
	void renderImmediately();
	void executeEvent(const Event& ev);
	void resetEventContacts() noexcept;
	void tryStartEventGroup() noexcept;
	void updateEvents(const bool moving);
	void updateCooldowns(Uint64 now) noexcept;
	bool updateHeroMovement();
	void executeSwordAttack(Uint64 now);
	void updateUPS(Uint64 frameStartTime);
	void render();
	void updateFPS();

public:
	/** Constructeur **/
	GameLoop(GameContext& gc, GameWindow& gameWindow, Renderer& renderer, Controls& controls, std::unordered_map<std::string, Font>& fonts);

	/** Copie interdite **/
	GameLoop(const GameLoop&) = delete;
	GameLoop& operator=(const GameLoop&) = delete;

	/** Méthodes utilitaires **/
	void start();
};

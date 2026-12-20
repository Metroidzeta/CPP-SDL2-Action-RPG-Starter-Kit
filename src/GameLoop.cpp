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
#include <algorithm> // std::clamp, std::min, std::ranges::find
#include <format>
#include <ios> // std::fixed
#include <iomanip> // std::setprecision
#include <iostream> // std::cout
#include <random> // std::random_device, std::uniform_real_distribution
#include <string_view>
#include <sstream> // std::ostringstream
#include <thread> // std::this_thread

#include "headers/GameLoop.hpp"
#include "headers/Config.hpp"
#include "headers/Controls.hpp"
#include "headers/GameWindow.hpp"
#include "headers/Hero.hpp"
#include "headers/GameContext.hpp"
#include "headers/Camera.hpp"
#include "headers/EventGroup.hpp"
#include "headers/AudioManager.hpp"
#include "headers/Direction.hpp"
#include "headers/Enemy.hpp"
#include "headers/GameMap.hpp"
#include "headers/Tileset.hpp"

#include "renderer/headers/Renderer.hpp"
#include "renderer/headers/RendererContext.hpp"

#include "events/Event.hpp"
#include "events/Event_MSG.hpp"
#include "events/Event_TP.hpp"

#include "loaders/headers/FontsLoader.hpp"

namespace {
	using GameKey = Controls::GameKey;
	using TextInputAction = Controls::TextInputAction;

	Uint64 nowNanos() noexcept {
		static const long double invFreq = 1'000'000'000.0L / static_cast<long double>(SDL_GetPerformanceFrequency());
		return static_cast<Uint64>(SDL_GetPerformanceCounter() * invFreq);
	}

	bool randomChance(float probability) {
		if (probability <= 0.0f) return false;
		if (probability >= 1.0f) return true;

		static thread_local std::mt19937 generator{std::random_device{}()};
		std::uniform_real_distribution<double> distribution(0.0, 1.0);

		const double randomValue = distribution(generator);

		if (Config::DEBUG_MODE) {
			std::cout << std::format(
				"randomValue = {:.2f} < probability = {:.2f}\n",
				randomValue, probability
			);
		}

		return randomValue < probability;
	}
}

GameLoop::GameLoop(GameContext& gc, GameWindow& gameWindow, Renderer& renderer, Controls& controls, std::unordered_map<std::string, Font>& fonts)
	 : gc_(gc), gameWindow_(gameWindow), renderer_(renderer), controls_(controls),
	   hero_(gc_.getHero()), camera_(gc_.getCamera()), fonts_(fonts), loadedFontScale_(gameWindow.getUniformScale()) {}

void GameLoop::updateWindowTitle(double fps) {
	std::ostringstream oss;
	oss << Config::WINDOW_TITLE << " | FPS : " << std::fixed << std::setprecision(2) << fps;
	gameWindow_.setTitle(oss.str());
}

void GameLoop::refreshWindowDependentRendering() {
	const float scale = gameWindow_.getUniformScale();
	renderer_.setWindowTransform(scale, scale, gameWindow_.getOffsetX(), gameWindow_.getOffsetY());
	if (scale == loadedFontScale_) return;

	fonts_ = FontsLoader::load(scale);
	renderer_.setFonts(fonts_.at("Base"), fonts_.at("FPS"));
	renderer_.clearTextCache();
	renderer_.setFPSText(0.0);
	renderer_.setAlignmentText(hero_.getAlignment());

	if (currentEventGroup_ && hero_.isInEvent()) {
		if (currentMessageEvent_) renderer_.setEventMessage(currentMessageEvent_->getMessage());
	}

	loadedFontScale_ = scale;
}

void GameLoop::renderImmediately() {
	gc_.resetCamera();
	camera_.interpolate(1.0); // interpolation complète
	render(); // afficher directement la nouvelle carte
	refreshNextFrame_ = true;
}

void GameLoop::executeEvent(const Event& ev) {
	hero_.setBlocked(true);
	hero_.setInEvent(true);
	ev.execute(gc_);

	currentMessageEvent_ = dynamic_cast<const Event_MSG*>(&ev);
	if (currentMessageEvent_) {
		gc_.clearMessage();
		renderer_.setEventMessage(currentMessageEvent_->getMessage());
	}
	if (dynamic_cast<const Event_TP*>(&ev)) {
		resetEventContacts();
		hero_.setSwordAttack(false);
		showDamage_ = false;
		renderImmediately();
	}

	if (!currentMessageEvent_) {
		gc_.incrementEventIndex();
		hero_.setInEvent(false);
	}
}

void GameLoop::resetEventContacts() noexcept {
	triggeredEventGroups_ = hero_.getCurrentGameMap().findCollidingEvents(hero_.getHitbox()); // Au tout début et après un TP, ignorer la case d'arrivée jusqu'à sa sortie.
}

void GameLoop::tryStartEventGroup() noexcept {
	const auto contacts = hero_.getCurrentGameMap().findCollidingEvents(hero_.getHitbox());

	// Réarmer uniquement les cases que le héros a complètement quittées.
	for (auto& eventGroup : triggeredEventGroups_) {
		if (eventGroup && std::ranges::find(contacts, eventGroup) == contacts.end()) eventGroup = nullptr; // Si le groupe existe dans la mémoire des événements déclenchés et que le héros ne le touche plus, alors on le retire
	}

	const auto slot = std::ranges::find(triggeredEventGroups_, nullptr); // On recherche le premier emplacement libre du tableau triggeredEventGroups
	if (slot == triggeredEventGroups_.end()) return;

	// Les autres groupes touchés resteront disponibles au prochain déplacement.
	for (const EventGroup* eventGroup : contacts) {
		if (!eventGroup) break;
		if (std::ranges::find(triggeredEventGroups_, eventGroup) != triggeredEventGroups_.end()) continue; // Si le groupe a déjà été déclenché, passer au groupe suivant.
		if (eventGroup->isFinished(0, 0)) continue; // si le groupe n'a pas au moins un événement à exécuter, passer au groupe suivant

		currentEventGroup_ = eventGroup;
		*slot = eventGroup;
		return;
	}
}

void GameLoop::updateEvents(const bool moving) {
	if (moving && !hero_.isBlocked() && !currentEventGroup_) tryStartEventGroup();
	if (currentEventGroup_ && !hero_.isInEvent()) {
		const Event* ev = currentEventGroup_->getEventIfExists(0, gc_.getEventIndex());
		if (ev) executeEvent(*ev);
	}
}

void GameLoop::updateCooldowns(Uint64 now) noexcept {
	const Uint64 elapsed = now >= attackStartedAt_ ? now - attackStartedAt_ : 0ULL;
	if (hero_.isSwordAttacking() && elapsed >= ATTACK_ACTIVE_NANOS) hero_.setSwordAttack(false);
	if (!hero_.canSwordAttack() && elapsed >= ATTACK_NANOS_COOLDOWN) hero_.setCanSwordAttack(true);
}

bool GameLoop::updateHeroMovement() {
	// --- Déplacements avec flèches ---
	const bool arrowsPressed = controls_.isHeld(GameKey::UP) || controls_.isHeld(GameKey::DOWN) || controls_.isHeld(GameKey::LEFT) || controls_.isHeld(GameKey::RIGHT);
	bool moving = false;
	if (arrowsPressed && !hero_.isBlocked()) {
		if (controls_.isHeld(GameKey::UP)    && !controls_.isHeld(GameKey::DOWN))  moving = hero_.move(Direction::UP);
		if (controls_.isHeld(GameKey::DOWN)  && !controls_.isHeld(GameKey::UP))    moving = hero_.move(Direction::DOWN)  || moving; // Ou moving car les autres directions peuvent fausser le résultat
		if (controls_.isHeld(GameKey::LEFT)  && !controls_.isHeld(GameKey::RIGHT)) moving = hero_.move(Direction::LEFT)  || moving;
		if (controls_.isHeld(GameKey::RIGHT) && !controls_.isHeld(GameKey::LEFT))  moving = hero_.move(Direction::RIGHT) || moving;
	}
	if (!moving) hero_.resetMoveFrame();
	return moving;
}

void GameLoop::executeSwordAttack(Uint64 now) {
	gc_.getAudioManager().playSound("Blow1.wav");

	hero_.updateSwordHitbox();
	const SDL_Rect swordHitbox = hero_.getSwordHitbox();

	const auto& enemies = hero_.getCurrentGameMap().getEnemies();
	hitEnemyHitboxes_.reserve(enemies.size());

	bool hasHit = false;

	for (const Enemy& enemy : enemies) {
		const SDL_Rect& enemyHitbox = enemy.getHitbox();
		if (!SDL_HasIntersection(&swordHitbox, &enemyHitbox)) continue;

		if (!hasHit) {
			lastHitWasCritical_ = randomChance(hero_.getCritChanceRatio());
			hitEnemyHitboxes_.clear();
			hasHit = true;
		}

		if (Config::DEBUG_MODE) {
			std::cout << (lastHitWasCritical_ ? "Coup critique" : "Coup normal") << " sur l'ennemi\n";
		}

		gc_.getAudioManager().playSound(lastHitWasCritical_ ? "Damage3.ogg" : "Kill1.wav");
		hitEnemyHitboxes_.push_back(enemyHitbox);
	}

	if (hasHit) {
		showDamage_ = true;
		damageStartTimeNanos_ = now;
	}

	hero_.setSwordAttack(true);
	hero_.setCanSwordAttack(false);
	attackStartedAt_ = now;
}

void GameLoop::updateUPS(Uint64 frameStartTime) {
	SDL_Event event;
	bool refreshDisplay = false;
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_WINDOWEVENT) {
			switch (event.window.event) {
				case SDL_WINDOWEVENT_DISPLAY_CHANGED: gameWindow_.refreshPhysicalSize(); refreshDisplay = true; break;
				case SDL_WINDOWEVENT_SIZE_CHANGED:    refreshDisplay = true; break;
				case SDL_WINDOWEVENT_RESTORED:        refreshDisplay = true; break;
				case SDL_WINDOWEVENT_FOCUS_LOST:      controls_.clear(); break; // Si la fenêtre perd le focus, l'état des touches est réinitialisé (pour éviter une touche qui reste bloquée)
				default:                              break;
			}
		}
		if (event.type == SDL_QUIT) { isRunning_ = false; return; } // ferme le programme lorsqu'on clique sur la croix rouge
		controls_.handleEvent(event);
	}

	if (refreshDisplay) refreshWindowDependentRendering();
	controls_.beginTick();

	if (hero_.isWriting()) {
		for (const auto& operation : controls_.getTextInputOperations()) {
			switch (operation.action) {
				case TextInputAction::INSERT: gc_.appendMessage(std::u32string_view(&operation.character, 1)); break;
				case TextInputAction::BACKSPACE: gc_.deleteLastMessageCharacter(); break;
			}
		}
	}

	// --- Déplacements avec flèches ---
	const bool moving = updateHeroMovement();
	camera_.update();
	updateEvents(moving);

	if (!hero_.isWriting()) {
		if (controls_.isPressed(GameKey::A)) {
			wallsVisible_ = !wallsVisible_;
			if (Config::DEBUG_MODE) std::cout << (wallsVisible_ ? "Activation" : "Desactivation") << " de l'affichage des murs!\n";
		}

		if (controls_.isPressed(GameKey::B)) {
			gameWindow_.setFullscreen(!gameWindow_.isFullscreen());
			refreshWindowDependentRendering();
		}

		if (controls_.isPressed(GameKey::Q)) {
			isRunning_ = false;
			return;
		}

		if (!hero_.isBlocked() && controls_.isHeld(GameKey::S) && hero_.canSwordAttack()) {
			executeSwordAttack(frameStartTime);
		}
	}

	if (controls_.isPressed(GameKey::ENTER)) {
		if (!hero_.isBlocked()) {
			const bool isWriting = hero_.isWriting();
			gc_.setWritingMode(!isWriting);
			if (isWriting && !gc_.getMessage().empty()) {
				messageCooldown_ = 0;
				hero_.setHasOverheadMessage(true);
				//addMessageHistoric();
				gc_.saveMessage();
				gc_.clearMessage();
				std::cout << hero_.getName() << " : " << gc_.getLastMessageUtf8() << '\n';
			}
		}
	}

	if (controls_.isPressed(GameKey::SPACE)) {
		if (hero_.isInEvent() && currentMessageEvent_) {
			currentMessageEvent_ = nullptr;
			gc_.incrementEventIndex();
			hero_.setInEvent(false);
		}
	}

	if (controls_.isPressed(GameKey::ESCAPE)) {
		if (!currentEventGroup_) {
			//afficherRecap = 0;
			menuVisible_ = !menuVisible_;
			if (menuVisible_) {
				gc_.setWritingMode(false);
				gc_.clearMessage();
				hero_.resetMoveFrame();
			}
			hero_.setBlocked(!hero_.isBlocked());
		}
	}

	if (!hero_.isBlocked()) {
		//if (controls_.isPressed(GameKey::F1)) {}
		if (controls_.isPressed(GameKey::F3)) {
			gc_.setWritingMode(true);
			gc_.clearMessage();
			gc_.restoreLastMessage();
		}
	}

	if (controls_.isPressed(GameKey::F5)) {
		renderer_.getContext().nextBoxColor();
	}

	if (currentEventGroup_ && currentEventGroup_->isFinished(0, gc_.getEventIndex())) {
		gc_.resetEventIndex();
		currentEventGroup_ = nullptr;
		currentMessageEvent_ = nullptr;
		hero_.setBlocked(false);
	}
}

void GameLoop::render() {
	// 1. Monde pixel-art sur texture
	const int tileSize = hero_.getCurrentGameMap().getTileset().getTileSize();
	gameWindow_.beginWorld1Render(static_cast<float>(tileSize) / static_cast<float>(Config::CELL_SIZE));
	renderer_.updateMapDisplayBounds();
	renderer_.drawLayer(0); // couche 0 tileset
	renderer_.drawLayer(1); // couche 1 tileset
	if (wallsVisible_) renderer_.drawWalls();
	renderer_.drawHero();
	gameWindow_.flushWorld1Render();

	// Afficher le nom du héros directement dans la fenêtre
	renderer_.drawHeroName();

	// 2. Overlay monde/HUD images sur texture
	gameWindow_.beginWorld2Render();
	renderer_.drawEnemies();
	renderer_.drawLayer(2); // couche 2 tileset

	if (hero_.isSwordAttacking()) {
		renderer_.drawHeroSwordHitbox();
	}

	renderer_.drawHpFlask(flaskFrame_);
	renderer_.drawMpFlask(flaskFrame_);
	renderer_.drawXpBar();

	gameWindow_.flushWorld2Render();

	// 3. UI directe fenêtre
	if (showDamage_) {
		const Uint64 elapsedNanos = nowNanos() - damageStartTimeNanos_;
		const double t = std::clamp(static_cast<double>(elapsedNanos) / 1'000'000'000.0, 0.0, 1.0);

		if (t >= 1.0) {
			showDamage_ = false;
		} else {
			const int damage = lastHitWasCritical_ ? 64 : 32;
			renderer_.drawDamage(damage, lastHitWasCritical_, t, hitEnemyHitboxes_);
		}
	}

	if (hero_.isWriting()) {
		renderer_.setTextInputMessage(gc_.getMessage());
		renderer_.drawTextInputBox();
	}
	if (hero_.hasOverheadMessage()) renderer_.drawHeroOverheadMessage(gc_.getLastMessageUtf8());
	if (hero_.isInEvent() && currentEventGroup_) {
		if (currentMessageEvent_) renderer_.drawEventMessage();
	}

	if (menuVisible_) {
		renderer_.drawNavigationMenu(); // affiche menu de navigation
		renderer_.updateStatsMenuTextures();
		renderer_.drawStatsMenu(); // affiche sous-menu: statistiques
	}
	renderer_.drawAlignment();
	renderer_.drawFPS();
	if (refreshNextFrame_) {
		renderer_.drawComputePalette();
		refreshNextFrame_ = false;
	}

	gameWindow_.present(); // mettre à jour l'écran (afficher le rendu de la frame)
}

void GameLoop::updateFPS() {
	render();
	++frames_;
}

/** Boucle de jeu **/
void GameLoop::start() {
	// --- Constantes temporelles ---
	static constexpr Uint64 NANOS_PER_RENDER     = 1'000'000'000ULL / Config::FPS;
	static constexpr Uint64 NANOS_PER_TICK       = 1'000'000'000ULL / Config::UPS;
	static constexpr Uint64 NANOS_588MS          = 588'000'000ULL;    // 588 ms
	static constexpr Uint64 NANOS_1SEC           = 1'000'000'000ULL;  // 1 seconde
	static constexpr Uint64 NANOS_1MIN           = 60'000'000'000ULL; // 1 minute
	static constexpr Uint64 MAX_FRAME_SKIP_NANOS = 5'000'000'000ULL;  // 5 secondes
	static constexpr int    NO_DELAYS_PER_YIELD  = 16;

	// --- Variables de synchronisation ---
	Uint64 now = nowNanos();
	Uint64 nextRender = now, nextTick = now;

	// --- Timers secondaires ---
	Uint64 lastFlaskTime = now, lastMinute = now, lastSecond = now;
	Uint64 lastFpsMeasurement = now;
	Uint64 overSleepNanos = 0ULL;
	int noDelays = 0;

	// --- Initialisation ---
	Uint64 lastFrameCount = frames_;
	resetEventContacts();
	gc_.getAudioManager().playMusic(hero_.getCurrentGameMap().getMusic());
	isRunning_ = true;

	// --- Boucle principale ---
	while (isRunning_) {
		now = nowNanos();

		// --- Détection d'une longue pause (veille, freeze, etc.) ---
		if (now > nextTick && now - nextTick > MAX_FRAME_SKIP_NANOS) {
			nextTick = now + NANOS_PER_TICK;
			nextRender = now + NANOS_PER_RENDER;

			lastFlaskTime = now;
			lastMinute = now;
			lastSecond = now;
			lastFpsMeasurement = now;
			lastFrameCount = frames_;

			overSleepNanos = 0ULL;
			noDelays = 0;
		}

		// --- Logique globale ---
		updateCooldowns(now);
		//updateTimers(now);

		// --- Animation des fioles ---
		if (now - lastFlaskTime >= NANOS_588MS) {
			flaskFrame_ = (flaskFrame_ + 1) % FLASK_ANIMATION_FRAME_COUNT;
			lastFlaskTime += NANOS_588MS;
		}

		// --- Chaque seconde ---
		if (now - lastSecond >= NANOS_1SEC) {
			if (hero_.hasOverheadMessage() && ++messageCooldown_ == 6) { // s'il y a déjà un message sur la tête de notre héros
				messageCooldown_ = 0;
				hero_.setHasOverheadMessage(false);
			}

			lastSecond += NANOS_1SEC;
		}

		// --- Mesure des FPS ---
		if (now - lastFpsMeasurement >= NANOS_1SEC) {
			const Uint64 elapsedFrames = frames_ - lastFrameCount;
			const double elapsedSec = static_cast<double>(now - lastFpsMeasurement) / 1e9;
			const double fpsResult = static_cast<double>(elapsedFrames) / elapsedSec;

			renderer_.setFPSText(fpsResult);
			updateWindowTitle(fpsResult); // afficher FPS dans le titre de la fenêtre
			if (Config::DEBUG_MODE) std::cout << "FPS = " << fpsResult << "\n";

			lastFrameCount = frames_;
			lastFpsMeasurement = now;
		}

		// --- Chaque minute ---
		if (now - lastMinute >= NANOS_1MIN) {
			hero_.addAlignment(1);
			renderer_.setAlignmentText(hero_.getAlignment());
			lastMinute += NANOS_1MIN;
		}

		// --- Updates logiques (UPS) ---
		int updates = 0;
		while (now >= nextTick && updates < MAX_UPDATES_PER_FRAME) {
			updateUPS(now);
			if (!isRunning_) break;
			nextTick += NANOS_PER_TICK;
			updates++;
			now = nowNanos(); // antidérive
		}
		if (updates == MAX_UPDATES_PER_FRAME && now >= nextTick) {
			nextTick = now + NANOS_PER_TICK;
		}

		if (!isRunning_) break; // quitte la boucle principale avant le rendu

		// --- Rendu graphique (FPS) ---
		if (now >= nextRender) {
			// calcul du facteur d'interpolation entre deux updates logiques
			double interpolation = static_cast<double>(now - (nextTick - NANOS_PER_TICK)) / static_cast<double>(NANOS_PER_TICK);
			interpolation = std::clamp(interpolation, 0.0, 1.0); // intervalle [0..1]

			camera_.interpolate(interpolation);
			updateFPS();
			nextRender += NANOS_PER_RENDER;

			now = nowNanos(); // important avant le calcul du sleep

			if (now >= nextRender) {
				const Uint64 missedFrames = (now - nextRender) / NANOS_PER_RENDER + 1ULL;
				nextRender += missedFrames * NANOS_PER_RENDER;
			}
		}

		// --- Gestion CPU ---
		const Uint64 nextAction = std::min(nextTick, nextRender);
		const Uint64 diff = nextAction > now ? nextAction - now : 0ULL;
		const Uint64 sleepNanos = diff > overSleepNanos ? diff - overSleepNanos : 0ULL;

		if (sleepNanos > 0) {
			const Uint32 sleepMillis = static_cast<Uint32>(sleepNanos / 1'000'000ULL);
			const Uint64 before = nowNanos();
			if (sleepMillis > 0) SDL_Delay(sleepMillis);

			// Micro-attente propre sans 100% CPU
			const Uint64 remain = sleepNanos % 1'000'000ULL;
			if (remain > 0) {
				const Uint64 start = nowNanos();
				while (nowNanos() - start < remain) { std::this_thread::yield(); } // yield CPU
			}

			const Uint64 after = nowNanos();
			const Uint64 elapsed = after - before;
			overSleepNanos = elapsed > sleepNanos ? elapsed - sleepNanos : 0ULL; // léger ajustement possible
			noDelays = 0;
		} else {
			overSleepNanos = 0ULL;
			if (++noDelays >= NO_DELAYS_PER_YIELD) {
				SDL_Delay(1); // yield
				std::this_thread::yield();
				noDelays = 0;
			}
		}
	}
}

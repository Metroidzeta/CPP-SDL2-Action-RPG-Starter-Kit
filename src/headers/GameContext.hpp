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

#include <cstddef>
#include <string>
#include <unordered_map>
#include <utility>
#include <string_view>

#include "Hero.hpp"
#include "AudioManager.hpp"
#include "Camera.hpp"
#include "Controls.hpp"
#include "Config.hpp"
#include "Util.hpp"

class SoundEffect;

class GameContext final {
private:
	Hero& hero_;
	AudioManager audioManager_;
	Camera camera_;
	Controls& controls_;

	std::u32string message_, lastMessage_;
	std::string lastMessageUtf8_;
	std::size_t eventIndex_ = 0;

public:
	/** Constructeur **/
	GameContext(Hero& hero, std::unordered_map<std::string, const SoundEffect*> soundEffects, Controls& controls)
		 : hero_(hero), audioManager_(std::move(soundEffects)), controls_(controls) {}

	/** Copie interdite **/
	GameContext(const GameContext&) = delete;
	GameContext& operator=(const GameContext&) = delete;

	/** Move interdit **/
	GameContext(GameContext&&) = delete;
	GameContext& operator=(GameContext&&) = delete;

	/** Getters **/
	Hero&                 getHero()                  noexcept { return hero_; }
	AudioManager&         getAudioManager()          noexcept { return audioManager_; }
	Camera&               getCamera()                noexcept { return camera_; }
	std::size_t           getEventIndex()      const noexcept { return eventIndex_; }
	const std::u32string& getMessage()         const noexcept { return message_; }
	const std::u32string& getLastMessage()     const noexcept { return lastMessage_; }
	std::string_view      getLastMessageUtf8() const noexcept { return lastMessageUtf8_; }

	/** Méthodes utilitaires **/
	void setWritingMode(bool enabled) noexcept {
		hero_.setWriting(enabled);
		controls_.setTextInputEnabled(enabled);
	}
	void incrementEventIndex() noexcept { ++eventIndex_; }
	void resetEventIndex() noexcept { eventIndex_ = 0; }

	void resetCamera() noexcept {
		camera_.setTarget(&hero_);
		camera_.update(); // recalculer immédiatement l'offset caméra
		camera_.sync(); // synchroniser la caméra pour empêcher un glissement
	}

	void appendMessage(std::u32string_view text) {
		const std::size_t maxLength = static_cast<std::size_t>(Config::MSG_SIZE_MAX);
		if (message_.size() >= maxLength) return;

		message_.append(text.substr(0, maxLength - message_.size()));
	}

	void clearMessage() noexcept { message_.clear(); }
	void saveMessage() { lastMessage_ = message_; lastMessageUtf8_ = Util::utf32ToUtf8(lastMessage_); }
	void restoreLastMessage() { message_ = lastMessage_; }
	void deleteLastMessageCharacter() noexcept { if (!message_.empty()) message_.pop_back(); }
};

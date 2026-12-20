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
#include <iostream>
#include <stdexcept>
#include <utility>
#include <format>
#include <SDL2/SDL_mixer.h>

#include "headers/AudioManager.hpp"
#include "resources/headers/Music.hpp"
#include "resources/headers/SoundEffect.hpp"
#include "headers/Util.hpp"

AudioManager::AudioManager(std::unordered_map<std::string, const SoundEffect*> soundEffects)
	 : soundEffects_(std::move(soundEffects)) {
	for (const auto& [name, sound] : soundEffects_) {
		if (Util::isBlank(name)) throw std::invalid_argument("SoundEffect name vide");
		if (!sound) throw std::invalid_argument("Sound effect est null " + name);
	}
}

/** Destructeur **/
AudioManager::~AudioManager() noexcept { stopMusic(); }

void AudioManager::playMusic(const Music* music) {
	if (!music) { stopMusic(); return; }
	if (currentMusic_ == music && Mix_PlayingMusic()) return;

	stopMusic();
	if (Mix_PlayMusic(music->getTrack(), -1) != 0) {
		throw std::runtime_error(std::format("Echec Mix_PlayMusic : {}", Mix_GetError()));
	}

	currentMusic_ = music;
}

void AudioManager::stopMusic() noexcept {
	if (!currentMusic_) return;
	Mix_HaltMusic();
	currentMusic_ = nullptr;
}

void AudioManager::pauseMusic() noexcept {
	if (isMusicPlaying() && !isMusicPaused()) {
		Mix_PauseMusic();
	}
}

void AudioManager::resumeMusic() noexcept {
	if (isMusicPaused()) {
		Mix_ResumeMusic();
	}
}

bool AudioManager::isMusicPlaying() const noexcept {
	return currentMusic_ && Mix_PlayingMusic() != 0;
}

bool AudioManager::isMusicPaused() const noexcept {
	return currentMusic_ && Mix_PausedMusic() != 0;
}

void AudioManager::playSound(const std::string& name) {
	const auto it = soundEffects_.find(name);

	if (it == soundEffects_.end()) {
		std::cerr << "Missing sound effect: " << name << '\n';
		return;
	}

	it->second->play();
}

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
#include <string>

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>

class SDLContext final {
public:
	/** Constructeur **/
	SDLContext() {
		#ifdef _WIN32
			SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
		#endif

		SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0"); // Pour ne pas avoir un jeu flou

		bool imageInitCalled = false;
		bool ttfInitialized = false;
		bool mixerInitCalled = false;

		try {
			if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
				throw std::runtime_error(std::string("Echec SDL_Init : ") + SDL_GetError());
			}

			constexpr int imageFlags = IMG_INIT_PNG;
			imageInitCalled = true;

			if ((IMG_Init(imageFlags) & imageFlags) != imageFlags) { // init img
				throw std::runtime_error(std::string("Echec IMG_Init : ") + IMG_GetError());
			}

			if (TTF_Init() != 0) { // init ttf
				throw std::runtime_error(std::string("Echec TTF_Init : ") + TTF_GetError());
			}

			ttfInitialized = true;
			constexpr int mixerFlags = MIX_INIT_MP3 | MIX_INIT_OGG;
			mixerInitCalled = true;

			if ((Mix_Init(mixerFlags) & mixerFlags) != mixerFlags) { // init mix
				throw std::runtime_error(std::string("Echec Mix_Init : ") + Mix_GetError());
			}

			if (Mix_OpenAudio(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, 2048) != 0) { // init mixer audio
				throw std::runtime_error(std::string("Echec Mix_OpenAudio : ") + Mix_GetError());
			}
		}
		catch (...) {
			if (mixerInitCalled) Mix_Quit();
			if (ttfInitialized) TTF_Quit();
			if (imageInitCalled) IMG_Quit();

			SDL_Quit();
			throw;
		}
	}

	/** Destructeur **/
	~SDLContext() noexcept {
		Mix_CloseAudio();
		Mix_Quit();
		TTF_Quit();
		IMG_Quit();
		SDL_Quit();
	}

	/** Copie interdite **/
	SDLContext(const SDLContext&) = delete;
	SDLContext& operator=(const SDLContext&) = delete;

	/** Move interdit **/
	SDLContext(SDLContext&&) = delete;
	SDLContext& operator=(SDLContext&&) = delete;
};

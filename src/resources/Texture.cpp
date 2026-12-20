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
#include <utility> // pour std::exchange
#include <format> // std::format
#include <memory> // std::unique_ptr
#include <SDL2/SDL_image.h>

#include "../headers/Util.hpp"
#include "headers/Surface.hpp"
#include "headers/Texture.hpp"

namespace {
	using TextureGuard = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
}

/** Constructeurs **/
Texture::Texture(SDL_Renderer* renderer, const std::string& path) {
	if (!renderer) throw std::invalid_argument("Renderer NULL");
	if (Util::isBlank(path)) throw std::invalid_argument("Chemin de la texture vide");

	TextureGuard texture(IMG_LoadTexture(renderer, path.c_str()), &SDL_DestroyTexture);
	if (!texture) {
		throw std::runtime_error(std::format("Echec chargement texture depuis image : {} | IMG_GetError : {}", path, IMG_GetError()));
	}
	if (SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND) != 0) {
		throw std::runtime_error(std::string("Echec SDL_SetTextureBlendMode : ") + SDL_GetError());
	}
	if (SDL_SetTextureScaleMode(texture.get(), SDL_ScaleModeNearest) != 0) {
		throw std::runtime_error(std::string("Echec SDL_SetTextureScaleMode : ") + SDL_GetError());
	}
	if (SDL_QueryTexture(texture.get(), nullptr, nullptr, &width_, &height_) != 0) {
		throw std::runtime_error(std::string("Echec SDL_QueryTexture : ") + SDL_GetError());
	}
	tex_ = texture.release();
}

Texture::Texture(SDL_Renderer* renderer, const Surface& surface) {
	if (!renderer) throw std::invalid_argument("Renderer NULL");

	TextureGuard texture(SDL_CreateTextureFromSurface(renderer, surface.get()), &SDL_DestroyTexture);
	if (!texture) {
		throw std::runtime_error(std::format("Echec creation texture depuis surface | SDL_GetError: {}", SDL_GetError()));
	}
	if (SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND) != 0) {
		throw std::runtime_error(std::string("Echec SDL_SetTextureBlendMode : ") + SDL_GetError());
	}
	if (SDL_QueryTexture(texture.get(), nullptr, nullptr, &width_, &height_) != 0) {
		throw std::runtime_error(std::string("Echec SDL_QueryTexture : ") + SDL_GetError());
	}
	tex_ = texture.release();
}

/** Destructeur **/
Texture::~Texture() noexcept { if (tex_) SDL_DestroyTexture(tex_); }

void Texture::querySize(int& width, int& height) const {
	if (!tex_) throw std::runtime_error("Texture::querySize() appelée sur une texture NULL");
	width = width_;
	height = height_;
}

/** Move constructor **/
Texture::Texture(Texture&& other) noexcept
	 : tex_(std::exchange(other.tex_, nullptr)),
	   width_(std::exchange(other.width_, 0)),
	   height_(std::exchange(other.height_, 0)) {}

/** Move assignment **/
Texture& Texture::operator=(Texture&& other) noexcept {
	if (this != &other) {
		if (tex_) SDL_DestroyTexture(tex_); // Libère l'ancienne ressource
		tex_ = std::exchange(other.tex_, nullptr); // Move de la texture
		width_ = std::exchange(other.width_, 0);
		height_ = std::exchange(other.height_, 0);
	}
	return *this;
}

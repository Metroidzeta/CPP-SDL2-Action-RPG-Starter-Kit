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
#include "headers/GameWindow.hpp"

#include <algorithm> // std::min
#include <cmath> // std::lround
#include <memory> // std::unique_ptr
#include <stdexcept>

namespace {
	void checkSDL(int result, const char* operation) {
		if (result != 0) throw std::runtime_error(std::string(operation) + " : " + SDL_GetError());
	}

	float getDpiScale([[maybe_unused]] int displayIndex) noexcept {
#ifdef _WIN32 // Windows only
		float ddpi = 96.0f;
		if (displayIndex >= 0 && SDL_GetDisplayDPI(displayIndex, &ddpi, nullptr, nullptr) == 0 && ddpi > 0.0f) return ddpi / 96.0f;
#endif
		return 1.0f;
	}

	int toPhysicalSize(int logicalSize, int displayIndex) noexcept {
		return static_cast<int>(
			std::lround(static_cast<float>(logicalSize) * getDpiScale(displayIndex))
		);
	}
}

/** Constructeur **/
GameWindow::GameWindow(const std::string& title, int width, int height, bool fullscreen, bool vsync)
	 : title_(title), width_(width), height_(height), fullscreenEnabled_(fullscreen), vsyncEnabled_(vsync) {
	if (title.empty()) throw std::invalid_argument("Titre de fenêtre vide");
	if (width <= 0 || height <= 0) throw std::invalid_argument("Dimensions de fenêtre invalides");

	try {
		Uint32 windowFlags = SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI;
		if (fullscreen) windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;

		const int physicalWidth = toPhysicalSize(width_, 0);
		const int physicalHeight = toPhysicalSize(height_, 0);

		window_ = SDL_CreateWindow(title_.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, physicalWidth, physicalHeight, windowFlags);
		if (!window_) throw std::runtime_error(std::string("Echec SDL_CreateWindow: ") + SDL_GetError());

		Uint32 rendererFlags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE;
		if (vsyncEnabled_) rendererFlags |= SDL_RENDERER_PRESENTVSYNC;

		renderer_ = SDL_CreateRenderer(window_, -1, rendererFlags);
		if (!renderer_) throw std::runtime_error(std::string("Echec SDL_CreateRenderer : ") + SDL_GetError());

		// Blending alpha par défaut
		checkSDL(SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND), "SDL_SetRenderDrawBlendMode");
	}
	catch (...) {
		destroyResources();
		throw;
	}
}

void GameWindow::destroyResources() noexcept {
	if (worldTarget2_) SDL_DestroyTexture(worldTarget2_);
	if (worldTarget1_) SDL_DestroyTexture(worldTarget1_);
	if (renderer_) SDL_DestroyRenderer(renderer_);
	if (window_) SDL_DestroyWindow(window_);

	worldTarget2_ = nullptr;
	worldTarget1_ = nullptr;
	renderer_ = nullptr;
	window_ = nullptr;
}

/** Destructeur **/
GameWindow::~GameWindow() noexcept {
	destroyResources();
}

/** Getters **/
SDL_Rect GameWindow::getRenderViewport() const noexcept {
	int outputWidth = 0, outputHeight = 0;
	if (!renderer_ || SDL_GetRendererOutputSize(renderer_, &outputWidth, &outputHeight) != 0 || outputWidth <= 0 || outputHeight <= 0) {
		return SDL_Rect{0, 0, width_, height_};
	}

	const float scale = std::min(
		static_cast<float>(outputWidth) / static_cast<float>(width_),
		static_cast<float>(outputHeight) / static_cast<float>(height_)
	);

	const int renderWidth = static_cast<int>(std::lround(static_cast<double>(width_) * scale));
	const int renderHeight = static_cast<int>(std::lround(static_cast<double>(height_) * scale));
	const int offsetX = (outputWidth - renderWidth) / 2;
	const int offsetY = (outputHeight - renderHeight) / 2;

	return SDL_Rect{offsetX, offsetY, renderWidth, renderHeight};
}

float GameWindow::getUniformScale() const noexcept {
	const SDL_Rect viewport = getRenderViewport();
	return static_cast<float>(viewport.w) / static_cast<float>(width_);
}

int GameWindow::getOffsetX() const noexcept { return getRenderViewport().x; }
int GameWindow::getOffsetY() const noexcept { return getRenderViewport().y; }

/** Setters **/
void GameWindow::setTitle(const std::string& title) {
	if (title.empty()) throw std::invalid_argument("Titre de fenêtre vide");
	title_ = title;
	SDL_SetWindowTitle(window_, title_.c_str());
}

void GameWindow::setFullscreen(bool enabled) {
	if (fullscreenEnabled_ == enabled) return;
	const Uint32 flags = enabled ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0;
	if (SDL_SetWindowFullscreen(window_, flags) != 0) {
		throw std::runtime_error(std::string("Echec SDL_SetWindowFullscreen : ") + SDL_GetError());
	}
	fullscreenEnabled_ = enabled;
	if (!fullscreenEnabled_) refreshPhysicalSize();
}

void GameWindow::refreshPhysicalSize() noexcept {
	if (fullscreenEnabled_) return;
	int displayIndex = SDL_GetWindowDisplayIndex(window_);
	if (displayIndex < 0) displayIndex = 0;
	const int physicalWidth = toPhysicalSize(width_, displayIndex), physicalHeight = toPhysicalSize(height_, displayIndex);
	SDL_SetWindowSize(window_, physicalWidth, physicalHeight);
}

/** Rendu **/
void GameWindow::prepareWorldTargets(float sourceScale) {
	worldViewport_ = getRenderViewport();

	const bool hd = sourceScale > 1.0f;
	const float outputScale = static_cast<float>(worldViewport_.h) / static_cast<float>(height_);

	// Supersampling si la réduction dépasse un facteur 2
	const bool supersample = hd && sourceScale > 2.0f * outputScale;
	const int factor = supersample ? 2 : 1;

	const int w = hd ? worldViewport_.w * factor : width_;
	const int h = hd ? worldViewport_.h * factor : height_;

	// Évite de recréer inutilement les textures à chaque frame
	if (w == targetWidth_ && h == targetHeight_ && supersample == supersampled_) return;

	using TextureGuard = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;

	const auto makeTarget = [this, w, h, supersample]() {
		TextureGuard target(SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h), &SDL_DestroyTexture);
		if (!target) throw std::runtime_error(std::string("Echec SDL_CreateTexture pour le monde : ") + SDL_GetError());

		const auto filter = supersample ? SDL_ScaleModeLinear : SDL_ScaleModeNearest;
		checkSDL(SDL_SetTextureScaleMode(target.get(), filter), "SDL_SetTextureScaleMode monde");

		return target;
	};

	auto first = makeTarget();
	auto second = makeTarget();

	// Alpha prémultiplié pour la seconde couche
	const SDL_BlendMode premultipliedAlpha = SDL_ComposeCustomBlendMode(
		SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
		SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD
	);

	checkSDL(SDL_SetTextureBlendMode(second.get(), premultipliedAlpha), "SDL_SetTextureBlendMode worldTarget2");
	if (worldTarget1_) SDL_DestroyTexture(worldTarget1_);
	if (worldTarget2_) SDL_DestroyTexture(worldTarget2_);

	worldTarget1_ = first.release();
	worldTarget2_ = second.release();

	targetWidth_ = w;
	targetHeight_ = h;
	supersampled_ = supersample;
}

void GameWindow::bindWorldTarget(SDL_Texture* target) {
	checkSDL(SDL_SetRenderTarget(renderer_, target), "SDL_SetRenderTarget world");

	const float sx = static_cast<float>(targetWidth_) / static_cast<float>(width_);
	const float sy = static_cast<float>(targetHeight_) / static_cast<float>(height_);

	checkSDL(SDL_RenderSetScale(renderer_, sx, sy), "SDL_RenderSetScale world");
}

void GameWindow::beginWorld1Render(float sourceScale) {
	if (!renderer_) throw std::logic_error("Renderer non initialise");
	prepareWorldTargets(sourceScale);
	bindWorldTarget(worldTarget1_); // On dessine sur worldTarget1
	checkSDL(SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255), "SDL_SetRenderDrawColor"); // noir par défaut
	checkSDL(SDL_RenderClear(renderer_), "SDL_RenderClear worldTarget1");
}

void GameWindow::flushWorld1Render() {
	if (!renderer_ || !worldTarget1_) throw std::logic_error("Renderer ou worldTarget1 non initialise");
	checkSDL(SDL_SetRenderTarget(renderer_, nullptr), "SDL_SetRenderTarget fenetre"); // On dessine sur la fenêtre directement
	checkSDL(SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255), "SDL_SetRenderDrawColor"); // noir par défaut
	checkSDL(SDL_RenderClear(renderer_), "SDL_RenderClear fenetre");
	checkSDL(SDL_RenderCopy(renderer_, worldTarget1_, nullptr, &worldViewport_), "SDL_RenderCopy worldTarget1"); // Rendu de worldTarget1 dans la fenêtre
}

void GameWindow::beginWorld2Render() {
	if (!renderer_ || !worldTarget2_) throw std::logic_error("Renderer ou worldTarget2 non initialise");
	bindWorldTarget(worldTarget2_); // On dessine sur worldTarget2
	checkSDL(SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 0), "SDL_SetRenderDrawColor"); // noir transparent par défaut
	checkSDL(SDL_RenderClear(renderer_), "SDL_RenderClear worldTarget2");
}

void GameWindow::flushWorld2Render() {
	if (!renderer_ || !worldTarget2_) throw std::logic_error("Renderer ou worldTarget2 non initialise");
	checkSDL(SDL_SetRenderTarget(renderer_, nullptr), "SDL_SetRenderTarget fenetre"); // On dessine sur la fenêtre directement
	checkSDL(SDL_RenderCopy(renderer_, worldTarget2_, nullptr, &worldViewport_), "SDL_RenderCopy worldTarget2"); // Rendu de worldTarget2 dans la fenêtre
}

void GameWindow::clear() {
	if (!renderer_) throw std::logic_error("Renderer non initialise");
	checkSDL(SDL_RenderClear(renderer_), "SDL_RenderClear");
}

void GameWindow::present() {
	if (!renderer_) throw std::logic_error("Renderer non initialise");
	SDL_RenderPresent(renderer_);
}

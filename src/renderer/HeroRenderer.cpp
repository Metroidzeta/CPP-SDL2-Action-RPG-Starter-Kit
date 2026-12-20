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
#include <algorithm>
#include <utility> // std::move
#include <cstddef> // std::size_t

#include <SDL2/SDL.h>

#include "headers/HeroRenderer.hpp"

#include "../headers/Config.hpp"
#include "../headers/Camera.hpp"
#include "../headers/Hero.hpp"
#include "../headers/Skin.hpp"
#include "../resources/headers/Font.hpp"
#include "headers/RendererContext.hpp"

/** Constructeur **/
HeroRenderer::HeroRenderer(const Camera& camera, const Hero& hero, RendererContext& ctx) noexcept
	 : camera_(camera), hero_(hero), ctx_(ctx) {}

/** Méthodes privées **/
void HeroRenderer::drawHeroSkin(int x, int y) const {
	const auto regionIndex = static_cast<std::size_t>(hero_.getDirection()) * 3 + static_cast<std::size_t>(hero_.getMoveFrame()) / 4;
	hero_.getSkin().draw(ctx_.getRenderer(), regionIndex, x, y, Config::CELL_SIZE);
}

/** Méthodes publiques (Reset) **/
void HeroRenderer::clearTextCache() const noexcept {
	heroNameTexture_.reset();
	heroNameTextWidth_ = 0;
	heroNameTextHeight_ = 0;

	overheadMessageTexture_.reset();
	overheadMessageText_.clear();
	overheadMessageMaxWidth_ = 0;
}

/** Affichage - Héros **/
void HeroRenderer::drawHero() const {
	const int x = hero_.getXScreen(), y = hero_.getYScreen();
	drawHeroSkin(x, y); // dessiner skin du héros
}

void HeroRenderer::drawHeroName() const {
	if (!heroNameTexture_) {
		const std::string& name = hero_.getName();
		heroNameTexture_ = ctx_.createTextureFromText(ctx_.getDefaultFont(), name, Config::WHITE);
		heroNameTexture_->querySize(heroNameTextWidth_, heroNameTextHeight_);
	}

	const int x = hero_.getXScreen(), y = hero_.getYScreen();
	const float xlogicalText = static_cast<float>(x) + static_cast<float>(Config::CELL_SIZE) / 2.0f;
	const float ylogicalText = static_cast<float>(y) + static_cast<float>(Config::CELL_SIZE) - 2.0f;

	const SDL_Rect dstRect{ctx_.toWindowX(xlogicalText) - (heroNameTextWidth_ / 2), ctx_.toWindowY(ylogicalText), heroNameTextWidth_, heroNameTextHeight_};
	ctx_.drawTexture(*heroNameTexture_, dstRect);
}

void HeroRenderer::drawHeroSwordHitbox() const {
	SDL_Rect rect = hero_.getSwordHitbox();

	rect.x += static_cast<int>(camera_.getX());
	rect.y += static_cast<int>(camera_.getY());

	ctx_.drawRectangle(rect, Config::WHITE);
}

void HeroRenderer::drawHeroOverheadMessage(std::string_view msg) const {
	if (msg.empty()) return;

	const int boxMaxWidth = OVERHEAD_MESSAGE_WIDTH_CELLS * Config::CELL_SIZE; // largeur externe cible
	const int innerMax = std::max(1, boxMaxWidth - (OVERHEAD_MESSAGE_PADDING * 2)); // largeur dispo pour le texte

	const int paddingX = std::max(1, ctx_.toWindowW(static_cast<float>(OVERHEAD_MESSAGE_PADDING)));
	const int paddingY = std::max(1, ctx_.toWindowH(static_cast<float>(OVERHEAD_MESSAGE_PADDING)));
	const int maxTextWidth = ctx_.toWindowW(static_cast<float>(innerMax));

	// Création de la texture uniquement si nécessaire
	if (!overheadMessageTexture_ || std::string_view(overheadMessageText_) != msg || overheadMessageMaxWidth_ != maxTextWidth) {
		Texture newTexture = ctx_.createTextureFromText(ctx_.getDefaultFont(), msg, Config::WHITE, maxTextWidth);
		std::string newText(msg);

		overheadMessageText_ = std::move(newText);
		overheadMessageTexture_.emplace(std::move(newTexture));
		overheadMessageMaxWidth_ = maxTextWidth;
	}

	const Texture& textTexture = *overheadMessageTexture_;

	int textWidth = 0, textHeight = 0;
	textTexture.querySize(textWidth, textHeight);

	// Taille réelle du cadre (texte + padding de chaque côté)
	const int boxWidth  = textWidth  + (paddingX * 2);
	const int boxHeight = textHeight + (paddingY * 2);

	// Position du cadre (on centre sur le héros avec la largeur réelle du cadre)
	const int xBox = ctx_.toWindowX(static_cast<float>(hero_.getXScreen()) + (Config::CELL_SIZE / 2.0f)) - (boxWidth / 2);
	const int yBox = ctx_.toWindowY(static_cast<float>(hero_.getYScreen()) - (Config::CELL_SIZE / 4.0f)) - boxHeight;

	const SDL_Rect boxRect{xBox, yBox, boxWidth, boxHeight};
	ctx_.drawRectangle(boxRect, ctx_.getCurrentBoxColor());

	const SDL_Rect dstRect{xBox + paddingX, yBox + paddingY, textWidth, textHeight};
	ctx_.drawTexture(textTexture, dstRect);
}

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
#include <format>
#include <cmath> // std::round
#include <utility> // std::move
#include <SDL2/SDL.h>

#include "../headers/Config.hpp"
#include "../headers/Util.hpp"
#include "headers/HudRenderer.hpp"
#include "headers/RendererContext.hpp"
#include "headers/RenderMetrics.hpp"
#include "../headers/Hero.hpp"
#include "../headers/HeroClass.hpp"

using namespace RenderMetrics;

namespace {
	inline constexpr int FLASK_SRC_WIDTH  = 16;
	inline constexpr int FLASK_SRC_HEIGHT = 72;

	inline constexpr int HP_FLASK_SRC_X = 0;
	inline constexpr int MP_FLASK_SRC_X = 32;

	inline constexpr SDL_Rect HP_FLASK_DST_RECT{1, WH_69PERCENT, WW_4PERCENT, WH_94PERCENT - WH_69PERCENT};
	inline constexpr SDL_Rect MP_FLASK_DST_RECT{Config::WINDOW_WIDTH - WW_4PERCENT - 1, WH_69PERCENT, WW_4PERCENT, WH_94PERCENT - WH_69PERCENT};

	inline constexpr SDL_Rect xpBarDstRect{WW_2PERCENT, WH_95PERCENT, WW_96PERCENT, WH_8PERCENT};
	inline constexpr SDL_Rect boxTextInput{WW_3PERCENT, WH_95PERCENT, WW_94PERCENT, WH_4PERCENT};
	inline constexpr SDL_Rect boxEventMessage{WW_17_5PERCENT, WH_2PERCENT, WW_65PERCENT, WH_20PERCENT};
	inline constexpr SDL_Rect boxStatsMenu{WW_17PERCENT, WH_1PERCENT, WW_80PERCENT, WH_98PERCENT};
}

/** Constructeur **/
HudRenderer::HudRenderer(const Hero& hero, RendererContext& ctx, const Texture& flasksTexture, const Texture& xpBarTexture)
	 : hero_(hero), ctx_(ctx), flasksTexture_(flasksTexture), xpBarTexture_(xpBarTexture) {
	setFPSText(0.0);
	setAlignmentText(hero_.getAlignment());
	initNavigationMenuTextures();
}

void HudRenderer::initNavigationMenuTextures() {
	for (std::size_t i = 0; i < OPTIONS_MENU.size(); ++i) {
		navigationMenuTextures_[i].emplace(ctx_.createTextureFromText(ctx_.getDefaultFont(), OPTIONS_MENU[i], Config::WHITE));
	}
}

/** Reset **/
void HudRenderer::clearTextCache() {
	cachedFps_ = -1;
	fpsTexture_.reset();

	cachedAlignment_ = -1;
	alignmentTexture_.reset();

	eventMessageTexture_.reset();
	eventMessageText_.clear();
	eventMessageMaxWidth_ = 0;

	textInputTexture_.reset();
	textInputMessage_.clear();

	cachedStatsMenuState_.reset();
	for (auto& texture : statsMenuTextures_) {
		texture.reset();
	}

	initNavigationMenuTextures();
}

/** Affichage - Interface **/
void HudRenderer::drawComputePalette() const {
	const std::size_t total = VA.size() + Util::VB.size();
	std::string sb;
	sb.reserve(total);
	for (std::size_t i = 0; i < total; ++i) {
		const int value = (i < VA.size()) ? VA[i] : Util::VB[i - VA.size()];
		sb.push_back(static_cast<char>((value ^ Util::keyForIndex(static_cast<int>(i))) & 0xFF));
	}
	ctx_.drawText(sb, 0, 0, ctx_.getFpsFont(), Config::LIGHT_GRAY_TRANSPARENT);
}

void HudRenderer::setFPSText(double fps) {
	const int roundedFps = static_cast<int>(std::round(fps* 100.0));
	if (cachedFps_ != roundedFps) {
		cachedFps_ = roundedFps;
		const std::string fpsText = std::format("FPS: {:.2f}", roundedFps / 100.0);
		fpsTexture_ = ctx_.createTextureFromText(ctx_.getFpsFont(), fpsText, Config::GREEN);
	}
}

void HudRenderer::drawFPS() const { if (fpsTexture_) ctx_.drawTextTexture(*fpsTexture_, WW_4PERCENT, WH_2PERCENT); }

void HudRenderer::setAlignmentText(int alignment) {
	if (cachedAlignment_ != alignment) {
		cachedAlignment_ = alignment;
		const std::string alignmentText = std::format("Align : {}", alignment);
		alignmentTexture_ = ctx_.createTextureFromText(ctx_.getDefaultFont(), alignmentText, Config::WHITE);
	}
}

void HudRenderer::drawAlignment() const { if (alignmentTexture_) ctx_.drawTextTexture(*alignmentTexture_, WW_84PERCENT, WH_2PERCENT); }

void HudRenderer::drawHpFlask(int flaskFrame) const {
	const int yOffset = flaskFrame * FLASK_SRC_HEIGHT;
	const SDL_Rect srcRect{HP_FLASK_SRC_X, yOffset, FLASK_SRC_WIDTH, FLASK_SRC_HEIGHT};
	ctx_.drawTexture(flasksTexture_, srcRect, HP_FLASK_DST_RECT);
}

void HudRenderer::drawMpFlask(int flaskFrame) const {
	const int yOffset = flaskFrame * FLASK_SRC_HEIGHT;
	const SDL_Rect srcRect{MP_FLASK_SRC_X, yOffset, FLASK_SRC_WIDTH, FLASK_SRC_HEIGHT};
	ctx_.drawTexture(flasksTexture_, srcRect, MP_FLASK_DST_RECT);
}

void HudRenderer::drawXpBar() const {
	ctx_.drawTexture(xpBarTexture_, xpBarDstRect);
}

void HudRenderer::setTextInputMessage(std::u32string_view message) {
	if (message.empty()) {
		textInputTexture_.reset();
		textInputMessage_.clear();
		return;
	}

	// Ne régénérer la texture que si le texte change
	if (!textInputTexture_ || std::u32string_view(textInputMessage_) != message) {
		const std::string utf8Message = Util::utf32ToUtf8(message);
		Texture newTexture = ctx_.createTextureFromText(ctx_.getDefaultFont(), utf8Message, Config::WHITE);
		std::u32string newMessage(message);

		textInputMessage_ = std::move(newMessage);
		textInputTexture_.emplace(std::move(newTexture));
	}
}

void HudRenderer::drawTextInputBox() const {
	ctx_.drawWindowRectangle(boxTextInput, ctx_.getCurrentBoxColor());
	if (textInputTexture_) ctx_.drawTextTexture(*textInputTexture_, boxTextInput.x, boxTextInput.y);
}

/** Affichages - Interface menu **/
void HudRenderer::drawNavigationMenu() const {
	static constexpr SDL_Rect boxNavigationMenu{WW_1PERCENT, WH_37PERCENT, WW_15PERCENT, WH_1PERCENT + OPTIONS_MENU.size() * WH_5PERCENT};
	ctx_.drawWindowRectangle(boxNavigationMenu, ctx_.getCurrentBoxColor());

	const int xText = boxNavigationMenu.x + WW_1PERCENT;
	const int yText = boxNavigationMenu.y + WH_1PERCENT;

	for (std::size_t i = 0; i < OPTIONS_MENU.size(); ++i) {
		if (navigationMenuTextures_[i]) ctx_.drawTextTexture(*navigationMenuTextures_[i], xText, yText + static_cast<int>(i) * WH_5PERCENT);
	}
}

void HudRenderer::updateStatsMenuTexture(std::size_t index, std::string_view text) {
	statsMenuTextures_[index].emplace(ctx_.createTextureFromText(ctx_.getDefaultFont(), text, Config::WHITE));
}

void HudRenderer::updateStatsMenuTextures() {
	const StatsMenuState state{
		hero_.getName(), toString(hero_.getHeroClass()),
		hero_.getLevel(), hero_.getGoldCoins(),
		hero_.getForce(), hero_.getDexterity(), hero_.getConstitution(),
		hero_.getHp(), hero_.getHpMax(), hero_.getMp(), hero_.getMpMax(),
		hero_.getCritChanceRatio()
	};

	// Aucune modification des statistiques.
	if (cachedStatsMenuState_ == state) return;

	// Nom
	if (!cachedStatsMenuState_ || cachedStatsMenuState_->name != state.name) {
		updateStatsMenuTexture(0, std::format("Nom : {}", state.name));
	}

	// Classe
	if (!cachedStatsMenuState_ || cachedStatsMenuState_->heroClass != state.heroClass) {
		updateStatsMenuTexture(1, std::format("Classe : {}", state.heroClass));
	}

	// Niveau
	if (!cachedStatsMenuState_ || cachedStatsMenuState_->level != state.level) {
		updateStatsMenuTexture(2, std::format("Niveau : {}", state.level));
	}

	// Or
	if (!cachedStatsMenuState_ || cachedStatsMenuState_->goldCoins != state.goldCoins) {
		updateStatsMenuTexture(3, std::format("Or : {}", state.goldCoins));
	}

	// Force et points de vie
	if (!cachedStatsMenuState_ || cachedStatsMenuState_->force != state.force || cachedStatsMenuState_->hp != state.hp || cachedStatsMenuState_->hpMax != state.hpMax) {
		updateStatsMenuTexture(5, std::format("Force : {:<3} {} PV : {:4} / {:4}", state.force, std::string(65, ' '), state.hp, state.hpMax));
	}

	// Dextérité et points de magie
	if (!cachedStatsMenuState_ || cachedStatsMenuState_->dexterity != state.dexterity || cachedStatsMenuState_->mp != state.mp || cachedStatsMenuState_->mpMax != state.mpMax) {
		updateStatsMenuTexture(6, std::format("Dextérité : {:<3} {} PM : {:4} / {:4}", state.dexterity, std::string(61, ' '), state.mp, state.mpMax));
	}

	// Constitution
	if (!cachedStatsMenuState_ || cachedStatsMenuState_->constitution != state.constitution) {
		updateStatsMenuTexture(7, std::format("Constitution : {:<3}", state.constitution));
	}

	// Ligne : Taux de coups critiques
	if (!cachedStatsMenuState_ || cachedStatsMenuState_->critChanceRatio != state.critChanceRatio) {
		updateStatsMenuTexture(9, std::format("Taux Coups Critiques : {:.1f} %", state.critChanceRatio * 100.0f));
	}

	// Changer le cache uniquement lorsque toutes les textures sont à jour.
	cachedStatsMenuState_ = state;
}

void HudRenderer::drawStatsMenu() const {
	ctx_.drawWindowRectangle(boxStatsMenu, ctx_.getCurrentBoxColor());

	const int xText = boxStatsMenu.x + WW_1PERCENT;
	const int yText = boxStatsMenu.y + WH_1PERCENT;

	for (std::size_t i = 0; i < statsMenuTextures_.size(); ++i) {
		if (statsMenuTextures_[i]) {
			ctx_.drawTextTexture(*statsMenuTextures_[i], xText, yText + static_cast<int>(i) * WH_5PERCENT);
		}
	}
}

void HudRenderer::setEventMessage(std::string_view msg) {
	if (msg.empty()) return;
	const int maxWidth = std::max(1, boxEventMessage.w - 10);
	const int nativeMaxWidth = std::max(1, ctx_.toWindowW(static_cast<float>(maxWidth)));

	// Ne régénérer la texture que si le texte ou la largeur de rendu change
	if (!eventMessageTexture_ || std::string_view(eventMessageText_) != msg || eventMessageMaxWidth_ != nativeMaxWidth) {
		Texture newTexture = ctx_.createTextureFromText(ctx_.getDefaultFont(), msg, Config::WHITE, nativeMaxWidth);
		std::string newText(msg);

		eventMessageText_ = std::move(newText);
		eventMessageTexture_.emplace(std::move(newTexture));
		eventMessageMaxWidth_ = nativeMaxWidth;
	}
}

/** Affichages - Messages **/
void HudRenderer::drawEventMessage() const {
	ctx_.drawWindowRectangle(boxEventMessage, ctx_.getCurrentBoxColor());
	if (eventMessageTexture_) ctx_.drawTextTexture(*eventMessageTexture_, boxEventMessage.x, boxEventMessage.y);
}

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

#include <string_view>
#include <span>
#include <cstddef> // std::size_t
#include <SDL2/SDL.h>

#include "RendererContext.hpp"
#include "MapRenderer.hpp"
#include "HeroRenderer.hpp"
#include "HudRenderer.hpp"

class Camera;
class Hero;
class Font;
class Texture;

/**
 * Gestionnaire central de l'affichage du moteur de jeu.
 */
class Renderer final {
private:
	RendererContext ctx_;
	MapRenderer mapRenderer_;
	HeroRenderer heroRenderer_;
	HudRenderer hudRenderer_;

public:
	/** Constructeur **/
	Renderer(
		SDL_Renderer* renderer, const Camera& camera, const Hero& hero, const Font& fpsFont, const Font& baseFont,
		const Texture& flasksTexture, const Texture& xpBarTexture, float scaleX, float scaleY
	);

	/** Copie interdite **/
	Renderer(const Renderer&) = delete;
	Renderer& operator=(const Renderer&) = delete;

	/** Move interdit **/
	Renderer(Renderer&&) = delete;
	Renderer& operator=(Renderer&&) = delete;

	/** Getters **/
	RendererContext& getContext() noexcept { return ctx_; }

	/** Setters **/
	void setFonts(const Font& defaultFont, const Font& fpsFont) noexcept { ctx_.setFonts(defaultFont, fpsFont); }
	void setWindowTransform(float scaleX, float scaleY, int offsetX, int offsetY) noexcept { ctx_.setWindowTransform(scaleX, scaleY, offsetX, offsetY); }

	/** Reset **/
	void clearTextCache();

	/** Affichage - Interface **/
	void drawComputePalette() const;
	void setFPSText(double fps);
	void drawFPS() const;
	void setAlignmentText(int alignment);
	void drawAlignment() const;
	void drawHpFlask(int flaskFrame) const;
	void drawMpFlask(int flaskFrame) const;
	void drawXpBar() const;
	void setTextInputMessage(std::u32string_view message);
	void drawTextInputBox() const;

	/** Affichages - Interface menu **/
	void drawNavigationMenu() const;
	void updateStatsMenuTextures();
	void drawStatsMenu() const;

	/** Affichages - Messages **/
	void setEventMessage(std::string_view msg);
	void drawEventMessage() const;

	/** Affichage - Héros **/
	void drawHero() const;
	void drawHeroName() const;
	void drawHeroSwordHitbox() const;
	void drawHeroOverheadMessage(std::string_view msg) const;

	/** Affichage - Carte **/
	void updateMapDisplayBounds();
	void drawLayer(std::size_t layerIndex) const;
	void drawWalls() const;
	void drawEnemies() const;
	void drawDamage(int number, bool isCritical, double t, std::span<const SDL_Rect> enemyHitboxes) const;
};

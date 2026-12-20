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
#include <cstddef> // std::size_t
#include <string>
#include <string_view>
#include <optional>

#include "../../resources/headers/Texture.hpp"

class Hero;
class RendererContext;

/**
 * Gestion du rendu de l'interface utilisateur.
 */
class HudRenderer final {
private:
	static constexpr std::array<int, 10> VA{68, 73, 53, 29, 241, 203, 166, 136, 139, 62};
	static constexpr std::array<std::string_view, 5> OPTIONS_MENU{"Inventaire", "Magie", "Statistiques", "Echanger", "Quitter"};

	int cachedFps_ = -1;
	std::optional<Texture> fpsTexture_;

	int cachedAlignment_ = -1;
	std::optional<Texture> alignmentTexture_;

	std::optional<Texture> eventMessageTexture_;
	std::string eventMessageText_;
	int eventMessageMaxWidth_ = 0;

	std::optional<Texture> textInputTexture_;
	std::u32string textInputMessage_;

	const Hero& hero_;
	RendererContext& ctx_;
	const Texture& flasksTexture_;
	const Texture& xpBarTexture_;

	/** Affichages - Interface menu **/
	std::array<std::optional<Texture>, OPTIONS_MENU.size()> navigationMenuTextures_;
	void initNavigationMenuTextures();

	struct StatsMenuState {
		std::string_view name, heroClass;
		int level, goldCoins;
		int force, dexterity, constitution;
		int hp, hpMax, mp, mpMax;
		float critChanceRatio;

		bool operator==(const StatsMenuState&) const noexcept = default;
	};

	std::optional<StatsMenuState> cachedStatsMenuState_;
	std::array<std::optional<Texture>, 10> statsMenuTextures_;
	void updateStatsMenuTexture(std::size_t index, std::string_view text);

public:
	/** Constructeur **/
	HudRenderer(const Hero& hero, RendererContext& ctx, const Texture& flasksTexture, const Texture& xpBarTexture);

	/** Copie interdite **/
	HudRenderer(const HudRenderer&) = delete;
	HudRenderer& operator=(const HudRenderer&) = delete;

	/** Move interdit **/
	HudRenderer(HudRenderer&&) = delete;
	HudRenderer& operator=(HudRenderer&&) = delete;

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
};

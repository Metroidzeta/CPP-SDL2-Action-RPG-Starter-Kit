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

#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <nlohmann/json.hpp>

#include "../../headers/GameMap.hpp"
#include "../../resources/headers/Music.hpp"
#include "../../events/Event.hpp"

/**
 * Charge tous les events depuis le GAME_MAP_DIRECTORY et les ajoute dans les cartes correspondantes
 */
class EventsLoader final {
private:
	struct EventData {
		std::string gameMapName;
		int xCell = 0;
		int yCell = 0;
		std::unique_ptr<Event> event;
	};

	EventsLoader() = delete;

	static std::vector<EventData> getEvents(std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Music>& musics);
	static std::unique_ptr<Event> createEvent(const nlohmann::json& ev, std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Music>& musics);
	static void readJsonFile(const std::filesystem::path& path, std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Music>& musics, std::vector<EventData>& events);
	static void addEvent(EventData& elem, std::unordered_map<std::string, GameMap>& gameMaps);

public:
	static void load(std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Music>& musics);
};

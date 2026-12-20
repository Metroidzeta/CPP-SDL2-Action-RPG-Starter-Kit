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

#include <string>
#include <unordered_map>
#include <filesystem>
#include <vector>
#include <optional>
#include <nlohmann/json.hpp>

#include "../../headers/GameMap.hpp"

class Tileset;
class Music;

class GameMapsLoader final {
public:
	struct GameMapData {
		std::string gameMapName;
		int width = 0;
		int height = 0;
		std::string tilesetName;
		std::optional<std::string> musicName;

		GameMap::IntMatrix l0;
		GameMap::IntMatrix l1;
		GameMap::IntMatrix l2;
		GameMap::BoolMatrix walls;
	};

private:
	GameMapsLoader() = delete;

	static GameMap::IntMatrix readIntMatrix(const nlohmann::json& matrix, int height, int width, const std::string& gameMapName, const char* layerName);
	static GameMap::BoolMatrix convertIntToBoolMatrix(const GameMap::IntMatrix& src, int height, int width);
	static GameMap::BoolMatrix readWalls(const std::string& gameMapName, int height, int width);
	static void readJsonFile(const std::filesystem::path& path, std::vector<GameMapData>& gameMapsData);
	static std::vector<GameMapData> getGameMapsData();
	static void addGameMap(GameMapData& elem, std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Tileset>& tilesets, const std::unordered_map<std::string, Music>& musics);

public:
	/** Charge et retourne toutes les cartes **/
	static std::unordered_map<std::string, GameMap> load(const std::unordered_map<std::string, Tileset>& tilesets, const std::unordered_map<std::string, Music>& musics);
};

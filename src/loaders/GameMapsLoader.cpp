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
#include <cstddef> // std::size_t
#include <exception>
#include <format>
#include <fstream>
#include <stdexcept>
#include <ios> // std::ios::in
#include <utility> // std::move

#include "headers/JsonUtil.hpp"
#include "headers/GameMapsLoader.hpp"
#include "../headers/Tileset.hpp"
#include "../resources/headers/Music.hpp"
#include "../headers/Config.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;
using JsonUtil::isIntKey;
using JsonUtil::isStringKey;
using JsonUtil::extractGameMapName;

namespace {
	bool hasValidMusic(const json& obj) { const auto it = obj.find("music"); return it != obj.end() && (it->is_null() || it->is_string()); }
}

GameMap::IntMatrix GameMapsLoader::readIntMatrix(const json& matrix, int height, int width, const std::string& gameMapName, const char* layerName) {
	if (matrix.empty() || !matrix.is_array()) {
		throw std::invalid_argument(std::format(
			"Carte[{}] : {} matrice manquante ou invalide",
			gameMapName, layerName
		));
	}

	if (matrix.size() != static_cast<std::size_t>(height)) {
		throw std::invalid_argument(std::format(
			"Carte[{}] : hauteur de {} incorrecte ({} au lieu de {})",
			gameMapName, layerName, matrix.size(), height
		));
	}

	GameMap::IntMatrix result;
	result.reserve(static_cast<std::size_t>(height));

	for (const auto& row : matrix) {
		const std::size_t rowIndex = result.size();
		if (!row.is_array()) {
			throw std::invalid_argument(std::format(
				"Carte[{}] : la ligne {} de {} n'est pas un tableau",
				gameMapName, rowIndex, layerName
			));
		}

		if (row.size() != static_cast<std::size_t>(width)) {
			throw std::invalid_argument(std::format(
				"Carte[{}] : largeur de {} incorrecte à la ligne {} ({} au lieu de {})",
				gameMapName, layerName, rowIndex, row.size(), width
			));
		}

		auto& dstRow = result.emplace_back();
		dstRow.reserve(static_cast<std::size_t>(width));

		for (const auto& value : row) {
			if (!JsonUtil::isValidInt(value)) {
				throw std::invalid_argument(std::format(
					"Carte[{}] : entier invalide dans {} à la position [{}, {}]",
					gameMapName, layerName, rowIndex, dstRow.size()
				));
			}

			dstRow.push_back(value.get<int>());
		}
	}

	return result;
}

GameMap::BoolMatrix GameMapsLoader::convertIntToBoolMatrix(const GameMap::IntMatrix& src, int height, int width) {
	const auto rows = static_cast<std::size_t>(height);
	const auto cols = static_cast<std::size_t>(width);

	GameMap::BoolMatrix dst(rows, std::vector<bool>(cols, false));

	for (std::size_t i = 0; i < rows; ++i) {
		for (std::size_t j = 0; j < cols; ++j) {
			const int value = src[i][j];

			if (value != 0 && value != 1) {
				throw std::invalid_argument(std::format(
					"Valeur de mur invalide {} à la position [ligne: {}, colonne: {}]",
					value, i, j
				));
			}

			dst[i][j] = (value == 1);
		}
	}
	return dst;
}

GameMap::BoolMatrix GameMapsLoader::readWalls(const std::string& gameMapName, int height, int width) {
	const fs::path fileME = fs::path(Config::GAME_MAP_DIRECTORY) / (gameMapName + "_ME.json");
	if (!fs::exists(fileME)) {
		return GameMap::BoolMatrix(static_cast<std::size_t>(height), std::vector<bool>(static_cast<std::size_t>(width), false));
	}
	try {
		std::ifstream f(fileME, std::ios::in);
		if (!f) throw std::runtime_error("impossible d'ouvrir le fichier");

		json root;
		f >> root;

		const auto wallsInt = readIntMatrix(root.at("walls"), height, width, gameMapName, "walls");
		return convertIntToBoolMatrix(wallsInt, height, width);
	} catch (const std::exception& e) {
		throw std::runtime_error(std::format(
			"Impossible de charger les murs de la carte {} : {}",
			gameMapName, e.what()
		));
	}
}

void GameMapsLoader::readJsonFile(const fs::path& path, std::vector<GameMapsLoader::GameMapData>& gameMapsData) {
	const std::string gameMapName = extractGameMapName(path, "_BC.json");

	try {
		std::ifstream f(path, std::ios::in);
		if (!f) throw std::runtime_error("Impossible d'ouvrir le fichier");

		json root;
		f >> root;

		if (!isIntKey(root, "width") || !isIntKey(root, "height") || !isStringKey(root, "tileset") || !hasValidMusic(root)) {
			throw std::invalid_argument("Champs manquants ou invalides (width, height, tileset, music)");
		}

		const int width = root.at("width").get<int>();
		const int height = root.at("height").get<int>();
		if (width < 1 || width > GameMap::MATRIX_SIZE_MAX || height < 1 || height > GameMap::MATRIX_SIZE_MAX) {
			throw std::invalid_argument("Dimensions invalides (width, height)");
		}
		std::string tilesetName = root.at("tileset").get<std::string>(); // pas de const pour le std::move d'après
		std::optional<std::string> musicName;
		if (!root.at("music").is_null()) {
			musicName = root.at("music").get<std::string>();
		}

		auto l0 = readIntMatrix(root.at("layer0"), height, width, gameMapName, "layer0");
		auto l1 = readIntMatrix(root.at("layer1"), height, width, gameMapName, "layer1");
		auto l2 = readIntMatrix(root.at("layer2"), height, width, gameMapName, "layer2");

		auto walls = readWalls(gameMapName, height, width);

		GameMapsLoader::GameMapData gmd;
		gmd.gameMapName = gameMapName;
		gmd.width       = width;
		gmd.height      = height;
		gmd.tilesetName = std::move(tilesetName);
		gmd.musicName   = std::move(musicName);
		gmd.l0          = std::move(l0);
		gmd.l1          = std::move(l1);
		gmd.l2          = std::move(l2);
		gmd.walls       = std::move(walls);

		gameMapsData.push_back(std::move(gmd));
	} catch (const std::exception& e) {
		throw std::runtime_error(std::format(
			"Impossible de charger la carte {} (fichier {}) : {}",
			gameMapName, path.string(), e.what()
		));
	}
}

std::vector<GameMapsLoader::GameMapData> GameMapsLoader::getGameMapsData() {
	std::vector<GameMapsLoader::GameMapData> gameMapsData;

	const fs::path gameMapDirectory = fs::path(Config::GAME_MAP_DIRECTORY);
	if (!fs::is_directory(gameMapDirectory)) {
		throw std::runtime_error(
			"Répertoire des cartes introuvable ou invalide : " + gameMapDirectory.string()
		);
	}

	try {
		for (const auto& entry : fs::directory_iterator(gameMapDirectory)) {
			if (!entry.is_regular_file()) continue;

			const auto& p = entry.path();
			const std::string fileName = p.filename().string();

			if (fileName.size() > 8 && fileName.ends_with("_BC.json")) readJsonFile(p, gameMapsData);
		}
	} catch (const std::exception& e) {
		throw std::runtime_error(std::string("Lecture des fichiers de cartes : ") + e.what());
	}

	return gameMapsData;
}

void GameMapsLoader::addGameMap(GameMapsLoader::GameMapData& elem, std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Tileset>& tilesets, const std::unordered_map<std::string, Music>& musics) {
	const auto tilesetIt = tilesets.find(elem.tilesetName);
	if (tilesetIt == tilesets.end()) {
		throw std::invalid_argument(std::format(
			"Tileset \"{}\" introuvable pour la carte \"{}\"",
			elem.tilesetName, elem.gameMapName
		));
	}
	const Tileset& tileset = tilesetIt->second;

	const Music* music = nullptr;
	if (elem.musicName) {
		const auto musicIt = musics.find(*elem.musicName);
		if (musicIt == musics.end()) {
			throw std::invalid_argument(std::format(
				"Musique \"{}\" introuvable pour la carte \"{}\"",
				*elem.musicName, elem.gameMapName
			));
		}
		music = &musicIt->second;
	}

	const bool inserted = gameMaps.try_emplace(elem.gameMapName, elem.gameMapName, elem.width, elem.height, tileset, music,
		std::move(elem.l0), std::move(elem.l1), std::move(elem.l2), std::move(elem.walls)).second;

	if (!inserted) {
		throw std::invalid_argument("Nom de carte en double : " + elem.gameMapName);
	}
}

/** Charge et retourne toutes les cartes **/
std::unordered_map<std::string, GameMap> GameMapsLoader::load(const std::unordered_map<std::string, Tileset>& tilesets, const std::unordered_map<std::string, Music>& musics) {
	auto gameMapsData = getGameMapsData();

	std::unordered_map<std::string, GameMap> gameMaps;
	gameMaps.reserve(gameMapsData.size());

	for (auto& elem : gameMapsData) {
		addGameMap(elem, gameMaps, tilesets, musics);
	}
	return gameMaps;
}

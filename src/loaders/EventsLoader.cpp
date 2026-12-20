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
#include <fstream>
#include <stdexcept>
#include <format>
#include <ios> // std::ios::in
#include <utility> // std::move
#include <exception>

#include "headers/JsonUtil.hpp"
#include "headers/EventsLoader.hpp"
#include "../headers/Config.hpp"
#include "../events/Event_STOP_MUSIC.hpp"
#include "../events/Event_PLAY_MUSIC.hpp"
#include "../events/Event_LVL_UP.hpp"
#include "../events/Event_MSG.hpp"
#include "../events/Event_ADD_HP.hpp"
#include "../events/Event_ADD_MP.hpp"
#include "../events/Event_TP.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;
using JsonUtil::isArrayKey;
using JsonUtil::isIntKey;
using JsonUtil::isStringKey;
using JsonUtil::extractGameMapName;

std::vector<EventsLoader::EventData> EventsLoader::getEvents(std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Music>& musics) {
	std::vector<EventData> events;

	try {
		const fs::path gameMapDirectory = fs::path(Config::GAME_MAP_DIRECTORY);
		if (!fs::is_directory(gameMapDirectory)) {
			throw std::runtime_error("Repertoire des cartes introuvable ou invalide : " + gameMapDirectory.string());
		}

		for (const auto& entry : fs::directory_iterator(gameMapDirectory)) {
			if (!entry.is_regular_file()) continue;

			const fs::path& path = entry.path();
			const std::string fileName = path.filename().string();

			if (fileName.size() > 8 && fileName.ends_with("_ME.json")) {
				readJsonFile(path, gameMaps, musics, events);
			}
		}
	} catch (const std::exception& e) {
		throw std::runtime_error(std::string("Lecture des fichiers d'evenements : ") + e.what());
	}

	return events;
}

std::unique_ptr<Event> EventsLoader::createEvent(const json& ev, std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Music>& musics) {
	if (!ev.is_object()) throw std::invalid_argument("Event invalide");

	if (!isStringKey(ev, "type")) throw std::invalid_argument("Event sans type");
	const std::string& type = ev.at("type").get_ref<const std::string&>();

	if (type == "MSG") {
		if (!isStringKey(ev, "msg")) throw std::invalid_argument("Event MSG sans message");
		std::string msg = ev.at("msg").get<std::string>();
		return std::make_unique<Event_MSG>(std::move(msg));
	}
	else if (type == "TP") {
		if (!isIntKey(ev, "x") || !isIntKey(ev, "y") || !isStringKey(ev, "map")) {
			throw std::invalid_argument("Event TP incomplet (x, y ou map)");
		}

		const int xCellTp = ev.at("x").get<int>();
		const int yCellTp = ev.at("y").get<int>();
		const std::string& gameMapDstName = ev.at("map").get_ref<const std::string&>();
		const auto it = gameMaps.find(gameMapDstName);

		if (it == gameMaps.end()) {
			throw std::invalid_argument("Event TP: Carte de destination introuvable \"" + gameMapDstName + "\"");
		}

		return std::make_unique<Event_TP>(xCellTp, yCellTp, it->second);
	}
	else if (type == "PLAY_MUSIC") {
		if (!isStringKey(ev, "music")) throw std::invalid_argument("Event PLAY_MUSIC sans musique");

		const std::string& musicName = ev.at("music").get_ref<const std::string&>();
		const auto it = musics.find(musicName);

		if (it == musics.end()) {
			throw std::invalid_argument("Event PLAY_MUSIC: musique introuvable \"" + musicName + "\"");
		}

		return std::make_unique<Event_PLAY_MUSIC>(it->second);
	}
	else if (type == "STOP_MUSIC") {
		return std::make_unique<Event_STOP_MUSIC>();
	}
	else if (type == "ADD_HP") {
		if (!isIntKey(ev, "value")) throw std::invalid_argument("Event ADD_HP sans valeur");
		const int value = ev.at("value").get<int>();
		return std::make_unique<Event_ADD_HP>(value);
	}
	else if (type == "ADD_MP") {
		if (!isIntKey(ev, "value")) throw std::invalid_argument("Event ADD_MP sans valeur");
		const int value = ev.at("value").get<int>();
		return std::make_unique<Event_ADD_MP>(value);
	}
	else if (type == "LVL_UP") {
		return std::make_unique<Event_LVL_UP>();
	}

	throw std::invalid_argument("Type d'evenement inconnu : " + type);
}

void EventsLoader::readJsonFile(const fs::path& path, std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Music>& musics, std::vector<EventData>& events) {
	try {
		std::ifstream file(path, std::ios::in);
		if (!file) throw std::runtime_error("impossible d'ouvrir le fichier");

		json root;
		file >> root;

		if (!root.is_object()) throw std::invalid_argument("Racine JSON invalide");
		if (!isArrayKey(root, "eventGroups")) throw std::invalid_argument("Champ eventGroups absent ou invalide");

		const json& eventGroups = root.at("eventGroups");
		if (eventGroups.empty()) return;

		const std::string gameMapName = extractGameMapName(path, "_ME.json");
		for (const json& bloc : eventGroups) {
			if (!bloc.is_object() || !isIntKey(bloc, "x") || !isIntKey(bloc, "y") || !isArrayKey(bloc, "events")) {
				throw std::invalid_argument("Bloc d'evenements incomplet");
			}

			const int xCell = bloc.at("x").get<int>();
			const int yCell = bloc.at("y").get<int>();
			const json& eventArray = bloc.at("events");
			if (eventArray.empty()) {
				throw std::invalid_argument(std::format(
					"Groupe d'événements vide aux coordonnées [{}, {}]",
					xCell, yCell
				));
			}

			for (const json& ev : eventArray) {
				std::unique_ptr<Event> event;

				try {
					event = createEvent(ev, gameMaps, musics);
				} catch (const std::exception& e) {
					throw std::runtime_error(std::format("Event invalide [{}, {}] : {}", xCell, yCell, e.what()));
				}

				events.push_back(EventData{gameMapName, xCell, yCell, std::move(event)});
			}
		}
	} catch (const std::exception& e) {
		throw std::runtime_error(std::format("Impossible de charger les evenements du fichier {} : {}", path.string(), e.what()));
	}
}

void EventsLoader::addEvent(EventData& elem, std::unordered_map<std::string, GameMap>& gameMaps) {
	if (!elem.event) throw std::invalid_argument("Event null");

	const auto gameMapIt = gameMaps.find(elem.gameMapName);
	if (gameMapIt == gameMaps.end()) {
		throw std::invalid_argument("Carte introuvable : \"" + elem.gameMapName + "\" pour y inserer un event");
	}

	gameMapIt->second.addEvent(0, elem.xCell, elem.yCell, std::move(elem.event));
}

void EventsLoader::load(std::unordered_map<std::string, GameMap>& gameMaps, const std::unordered_map<std::string, Music>& musics) {
	auto events = getEvents(gameMaps, musics);

	for (auto& elem : events) {
		addEvent(elem, gameMaps);
	}
}

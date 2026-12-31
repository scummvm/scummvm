/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef MM_MM2_VIEWS_VIEWS_H
#define MM_MM2_VIEWS_VIEWS_H

#include "mm/mm2/views/combat.h"
#include "mm/mm2/views/encounter.h"
#include "mm/mm2/views/full_map.h"
#include "mm/mm2/views/game_options.h"
#include "mm/mm2/views/interactions/caves.h"
#include "mm/mm2/views/interactions/control_room.h"
#include "mm/mm2/views/intro.h"
#include "mm/mm2/views/locations/arena.h"
#include "mm/mm2/views/locations/blacksmith.h"
#include "mm/mm2/views/locations/detox.h"
#include "mm/mm2/views/locations/tavern.h"
#include "mm/mm2/views/locations/temple.h"
#include "mm/mm2/views/locations/training.h"
#include "mm/mm2/views/main_menu.h"
#include "mm/mm2/views/menu/character_creation.h"
#include "mm/mm2/views/menu/character_menu.h"
#include "mm/mm2/views/menu/character_sheet.h"
#include "mm/mm2/views/menu/inn.h"
#include "mm/mm2/views/menu/transfer.h"
#include "mm/mm2/views/menu/view_characters.h"
#include "mm/mm2/views/party_order.h"
#include "mm/mm2/views/party_recovery.h"
#include "mm/mm2/views/party_sheet.h"
#include "mm/mm2/views/play.h"
#include "mm/mm2/views/quit_prompt.h"
#include "mm/mm2/views/rest.h"
#include "mm/mm2/views/search.h"
#include "mm/mm2/views/tile_prompt.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Persistent MM2 screens registered with the shared Views event manager.
 * The engine owns one instance of each view for the session.
 * Focus can pass to a child without destroying its caller.
 */
struct Views {
	/**
	 * Report whether a registered view is advancing an animation.
	 */
	bool isAnimating() const;

	/**
	 * Choose the first screen for a new session or for a pending restore.
	 */
	void openStartingView(bool resume);

	Training _training;                   ///< Level advancement and training fees.
	Rest _rest;                           ///< Party rest and interruptions.
	Caves _caves;                         ///< Cave quests, trades and special destinations.
	ControlRoom _controlRoom;             ///< Control Room challenge and conclusion.
	Temple _temple;                       ///< Temple services and guild spells.
	Detox _detox;                         ///< Condition treatment at the detox service.
	Arena _arena;                         ///< Arena admission and challenges.
	Blacksmith _blacksmith;               ///< Equipment purchases, sales and identification.
	Tavern _tavern;                       ///< Food, drinks and news.
	Search _search;                       ///< Search and chest actions.
	PartySheet _partySheet;               ///< Party member details and commands.
	PartyOrder _partyOrder;               ///< Rearrange party positions.
	PartyRecovery _partyRecovery;         ///< Recovery after losing the party.
	Encounter _encounter;                 ///< Encounter choices before combat.
	Combat _combat;                       ///< Turn and target selection in battle.
	FullMap _fullMap;                     ///< Full-screen map.
	GameOptions _gameOptions;             ///< In-game settings.
	QuitPrompt _quitPrompt;               ///< Confirmation before leaving the game.
	TilePrompt _tilePrompt;               ///< Continuation of a tile script waiting for input or services.
	Intro _intro;                         ///< Opening sequence.
	MainMenu _mainMenu;                   ///< Title menu.
	AboutBookTwo _aboutBookTwo;           ///< Game information screen.
	CopyDisk _copyDisk;                   ///< Disk copy menu entry.
	CharacterMenu _characterMenu;         ///< Character management menu.
	CharacterSheet _characterSheet;       ///< Details of one roster character.
	CharacterCreation _characterCreation; ///< New character generation.
	ViewCharacters _viewCharacters;       ///< Browse the roster.
	Transfer _transfer;                   ///< Import characters from the first game.
	Inn _inn;                             ///< Inn party selection.
	PlayView _play;                       ///< Exploration, turn processing and the map view.
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

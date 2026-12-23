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

/** Persistent MM2 screens registered with the shared Views event manager. */
struct Views {
	bool isAnimating() const;

	void openStartingView(bool resume);

	Training _training;
	Rest _rest;
	Caves _caves;
	ControlRoom _controlRoom;
	Temple _temple;
	Detox _detox;
	Arena _arena;
	Blacksmith _blacksmith;
	Tavern _tavern;
	Search _search;
	PartySheet _partySheet;
	PartyOrder _partyOrder;
	PartyRecovery _partyRecovery;
	Encounter _encounter;
	Combat _combat;
	FullMap _fullMap;
	GameOptions _gameOptions;
	QuitPrompt _quitPrompt;
	TilePrompt _tilePrompt;
	Intro _intro;
	MainMenu _mainMenu;
	AboutBookTwo _aboutBookTwo;
	CopyDisk _copyDisk;
	CharacterMenu _characterMenu;
	CharacterSheet _characterSheet;
	CharacterCreation _characterCreation;
	ViewCharacters _viewCharacters;
	Transfer _transfer;
	Inn _inn;
	PlayView _play;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

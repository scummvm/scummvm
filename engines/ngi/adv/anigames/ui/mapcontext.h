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

#ifndef NGI_ANIGAMES_UI_MAPCONTEXT_H
#define NGI_ANIGAMES_UI_MAPCONTEXT_H

#include "common/str.h"

#include "ngi/adv/anigames/model/dealtable.h"
#include "ngi/adv/anigames/model/events.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/grid.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/model/mapview.h"
#include "ngi/adv/anigames/model/mathconst.h"
#include "ngi/adv/anigames/model/savegame.h"
#include "ngi/adv/anigames/model/status.h"
#include "ngi/adv/anigames/model/yeardata.h"

namespace NGI {

namespace AniGames {

// The screens that the map opens (the objects 482E38 to 482E6C) and the rest of the program
class BookArticles;
class IniFile;
class LeoGame;

class MapHost {
public:
	enum Screen {
		kGoals = 0,
		kFeedback = 1,
		kDeals = 2,
		kStats = 3,
		kOptions = 4,
		kSave = 5,
		kLoad = 6,
		kPause = 7
	};

	virtual ~MapHost() {}

	// the links are counted and not opened while a self test runs
	bool _openLinks = true;
	int _links = 0;

	// Goal_select (42D080): the dialog of a deal or goal
	virtual void selectGoal(int goal);
	// Screen_show of one of the screens
	virtual void showScreen(int screen);
	// HelpScreen_open (426D30): the name of the article, null for the book
	virtual void showHelp(const char *name);
	// the terrain dialog (482E54) and the village dialog (482E50, VillageDialog_showFor 4256A0)
	virtual void showTerra();
	virtual void showVillage(MapObject *village);
	// ShellExecute of an address of Leo.ini
	virtual void openUrl(const Common::String &url);
	// the system menu (StateMachine_set 3)
	virtual void showSystemMenu();
	// Game_saveLoad (4217F0): the six places of the screens are the slots 1 to 6 of the engine
	virtual bool readSlotHeader(int row, SaveHeader &header);
	virtual void saveSlot(int row);
	virtual void loadSlot(int row);
	// the score table and the report: files of the save area, named as in the original
	virtual bool readFile(const Common::String &name, Common::String &text);
	virtual bool writeFile(const Common::String &name, const Common::Array<byte> &data);
};

// What the screens of the map reach: the objects behind the singletons 482CA4 to 482CD8
struct MapContext {
	GameClock *_clock = nullptr;
	Grid *_grid = nullptr;
	LeoStatus *_leo = nullptr;
	MapObjects *_objects = nullptr;
	Funds *_funds = nullptr;
	YearData *_year = nullptr;
	ScenarioState *_state = nullptr;
	DealTable *_table = nullptr;
	const MiscConstants *_misc = nullptr;
	const MathConstants *_math = nullptr;
	ViewFlags *_flags = nullptr;
	MapView *_view = nullptr;
	Selection *_selection = nullptr;
	StatusText *_status = nullptr;
	MapQuery *_query = nullptr;
	MapHost *_host = nullptr;
	const IniFile *_ini = nullptr;
	LeoGame *_game = nullptr;
	BookArticles *_book = nullptr;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

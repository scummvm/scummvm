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


#ifndef NGI_ANIGAMES_UI_UI_H
#define NGI_ANIGAMES_UI_UI_H

#include "common/ptr.h"

#include "ngi/adv/anigames/app.h"
#include "ngi/adv/anigames/ui/screen.h"

namespace NGI {

namespace AniGames {

class Control;
class GameClock;
class Resources;
class SaveArchive;
class Tooltip;
struct MapContext;

// The globals of Leo.exe the widgets reach: screen 482D38, Resources 482C5C,
// application 482C70, tooltip 482C6C, game clock 482C64
class Ui {
public:
	Ui(App *app, Resources *resources, Screen *screen);
	~Ui();

	Screen &screen() { return *_screen; }
	Resources &resources() { return *_resources; }
	App &app() { return *_app; }
	Dispatcher &dispatcher() { return _app->dispatcher(); }
	FrameList &frames() { return _app->frames(); }
	CursorStack &cursors() { return _app->cursors(); }

	// Tooltip_create (40DED0): the tooltip exists once a widget needs it
	Tooltip *tooltip();
	Tooltip *existingTooltip() const { return _tooltip.get(); }

	// the six places of the saved games (SaveArchive 482CA8)
	SaveArchive &saves();

	// the object at App+152 (41CF30) that the dialogs are children of
	Control *mainScreen() const { return _mainScreen; }
	void setMainScreen(Control *screen) { _mainScreen = screen; }

	// the clock that a modal window stops (Dialog_ctor 4089C0, GameClock_resume 41F2A0)
	GameClock *gameClock() const { return _clock; }
	void setGameClock(GameClock *clock) { _clock = clock; }

	// the objects of the strategy that its screens reach
	MapContext *map() const { return _map; }
	void setMap(MapContext *map) { _map = map; }

	// Sound_play (411C30)
	void playSound(int id, bool restart) { _app->host()->playSound(id, restart); }
	bool soundPlaying(int id) { return _app->host()->soundPlaying(id); }
	void stopSound(int id) { _app->host()->stopSound(id); }

private:
	App *_app;
	Resources *_resources;
	Screen *_screen;
	Common::ScopedPtr<Tooltip> _tooltip;
	Common::ScopedPtr<SaveArchive> _saves;
	Control *_mainScreen = nullptr;
	GameClock *_clock = nullptr;
	MapContext *_map = nullptr;
};

// The widgets reach the singletons through this one
Ui *ui();
void setUi(Ui *instance);

} // End of namespace AniGames

} // End of namespace NGI

#endif

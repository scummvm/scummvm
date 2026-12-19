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

#ifndef NGI_BARMALEI2000_MENU_H
#define NGI_BARMALEI2000_MENU_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The interface menu (40E8C0): the topic -1 is the menu, 0 to 150 a help, above it the question */
class InterfaceMenu {
public:
	/** The states of the first dword (Game_tick 440630); -1 and -2: the panel closes */
	enum State {
		kClosing = -1,
		kClosingToExit = -2,
		kActive = 0,
		kClosed = 1,
		kQuit = 2,
		kHelp = 3,
		kMenu = 4
	};

	enum {
		kTypes = 5,
		kButtons = 4,
		kRects = 9,
		kSlots = 20,
		kTopicMenu = -1,
		kTopicExit = 160,
		/** The ids of the animations of the panels: 2317 to 2320, and 4785 for the type 4 */
		kPanelFirst = 2317,
		kPanelLast = 2320,
		kPanelExtra = 4785
	};

	/** InterfaceMenu_ctor (40E8C0): the type is the panel (menuType), the topic as above */
	InterfaceMenu(Game &game, int type, int topic);
	/** InterfaceMenu_dtor (40F1E0) */
	~InterfaceMenu();

	/** InterfaceMenu_drawText (40C130): the question of the exit dialog, or the lines of the help */
	void drawText();
	/** InterfaceMenu_updateFrame (40C0F0) */
	void updateFrame();
	/** InterfaceMenu_draw (40C430): the objects of the menu without the scene */
	void draw();
	/** InterfaceMenu_closeAnimation (40F010): the menu starts to close */
	void closeAnimation();
	/** InterfaceMenu_hitTest (40F4A0): 0 to 3 buttons, 4 and 5 sliders, 6 to 8 levels, -1 nothing */
	int hitTest(int x, int y);
	/** InterfaceMenu_getOrigin (40DBF0): the top left of the panel */
	Common::Point origin() const;
	/** HelpText_load (40FBD0): the lines of Help\N.st of the topic */
	void loadHelpText();

	/** The handlers of the menu (40C590), of the question (40E2F0) and of the help (40EDA0) */
	static void handleMessage(Game &game, Message *message);
	static void handleExit(Game &game, Message *message);
	static void handleHelp(Game &game, Message *message);

	/** The id of the animation of the panel for the type (word_4CD190) and the others of its tables */
	static int panelId(int type);
	static int sliderId(int type);
	static int sliderPictureId(int type);
	static int yesId(int type);
	static int noId(int type);
	static int buttonId(int type, int button);
	/** The animation is a panel of the menu (parent of the messages 285 and 1012) */
	static bool isPanelId(int id);
	/** The rectangle of a hit test of the table of the main menu or of the exit dialog */
	static Common::Rect rectOf(bool exitDialog, int index);
	/** The place of a button from the top left of the panel (dword_4E9910, dword_4E98E0) */
	static Common::Point buttonPlace(bool exitDialog, int index);
	/** The place of a level of the difficulty from the top left of the panel (dword_4E98F8) */
	static Common::Point levelPlace(int level);

	/** [0]: the state of the menu */
	int _state = kActive;
	/** [1]: the cursor that was there */
	int _oldCursor = 0;
	/** [2], [3]: the pictures of the sliders of the music and of the sounds */
	PictureObject *_music = nullptr;
	PictureObject *_sounds = nullptr;
	/** [4], [5]: the point of the last click and of the last move of a slider */
	Common::Point _click = Common::Point(-1, -1);
	/** [6], [7]: where the slider is held, [8]: the one that is dragged */
	Common::Point _hold;
	PictureObject *_dragged = nullptr;
	/** [9] to [12]: the buttons */
	AniObject *_buttons[kButtons] = { nullptr, nullptr, nullptr, nullptr };
	/** [13]: what the last click hit, [14]: the topic */
	int _hover = -1;
	int _topic = kTopicMenu;
	/** [15], [16]: the lines of the help */
	Common::Array<Common::String> _helpLines;
	/** menuFrameIndex (4E9780): the type of the panel */
	int _type = 0;
	/** dword_4E9818, dword_4E981C: the hit test table and the places of the buttons that are in use */
	bool _exitTables = false;
	bool _hasTables = false;
	/** The handler that was there (dword_4E98B8) and the scroll of the scene (dword_4E98D8/DC) */
	MessageHandler _saved = nullptr;
	float _sceneX = 0;
	float _sceneY = 0;

	Game &_game;
};

/** InterfaceMenu_run (40F6D0): the menu over a movie, ESC closes it; 3 ends the game, 0 goes on */
int runInterfaceMenu(Game &game);
/** The screen of the saved games: the slot that is picked, -1 for none (a save is written) */
int pickSlot(Game &game, bool saving);
/** PeekMessage of the key messages and of the mouse messages, with the removal */
bool takeKey(Game &game, bool &down, int &key);
bool takeMouse(Game &game, int &kind, int &x, int &y);
/** The loops that wait for input read the clock as often as the main loop does (recorded runs) */
void settleClock();
/** The load screen (button 0): the picked game is loaded; the save screen (button 1) */
bool loadScreen(Game &game);
void saveScreen(Game &game);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif

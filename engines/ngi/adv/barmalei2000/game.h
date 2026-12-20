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

#ifndef NGI_BARMALEI2000_GAME_H
#define NGI_BARMALEI2000_GAME_H

#include "common/array.h"
#include "common/events.h"
#include "common/list.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/app.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/hero.h"
#include "ngi/adv/barmalei2000/parrot.h"

namespace NGI {

namespace Barmalei2000 {

using namespace Barmalei;
// names that the engine has too
using Barmalei::Scene;
using Barmalei::Sound;
using Barmalei::SoundList;

class Game;
class InterfaceMenu;
class StatusBar;

/** off_4E4070 (stageHandler): the message handler of a stage; the message stays the caller's */
typedef void (*MessageHandler)(Game &game, Message *message);
/** The init of a stage (Scene1673_init and the others): it sets the handler of the stage */
typedef void (*StageCode)(Game &game);

/** Barmaley Returns: the application, the stages, the inventory strip and the status bar */
class Game : public App {
public:
	enum {
		kStages = 30
	};

	Game();
	~Game() override;

	/** The data of a stage; a stage number outside the table asks for the first one */
	static const StageTable &table(int stage);
	/** A stage and its init */
	void registerStage(int stage, StageCode code);
	/** The code of every stage registers itself (scenes.cpp) */
	void registerScenes();

	/** Stage_unloadScene (43C570): what the scene holds goes back, the scenes not needed go */
	void unloadScene() override;
	/** Sound2709_stop (402360): the sound 2709 of the scene 842 stops */
	void stopSound2709();
	/** WatchSea_leave (455CD0): the scene, handler and view put aside by the sea view come back */
	void leaveSea();
	/** WatchSea_enter (456030): scene, handler and view are put aside for the sea view (scene 3486) */
	void enterSea();
	/** WatchSea_handleMessage (455E60): the sea picture follows the mouse, the click goes back */
	static void seaHandler(Game &game, Message *message);
	/** Scene_end (43E3B0): the scene is over, the next stage follows with the next tick */
	void sceneEnd() override;
	/** Stage_updateCursorVisibility (43ACB0): hidden in the stages 22 and 24 */
	void updateCursorVisibility() override;
	/**
	 * Fade_loadTables (440EF0): the first member of a library of tables; no name takes them away
	 */
	void loadFadeTables(const Common::String &library, bool apply);
	/** Help_getTopicId (43A220) */
	int helpTopic();
	bool helpFlag(int stage) const;
	/** The sound lists of a stage */
	void buildSoundStack() override;
	/** Menu_getTypeForScene (440E00) */
	int menuType() const;

	/** Subtitle_draw (43FA70): the text of the hint line in two lines above the scene */
	void drawSubtitles();
	/** Screen_wipe (4401A0): the picture of the scene is wiped away in blocks */
	void wipeScreen();
	/** Fade_loadTables (440EF0): the first member of a library of tables; no name takes them away */
	void loadDialogTexts();

	/** Game_tick (440630) */
	void tick() override;
	/** The end screen of the Polish demo (442D20): the logo, then a key or a click */
	void showDemoEnd();

	/** InterfaceTexts_loadDlgSt (40BFB0): the texts of the exit, load and save screens, the credits */
	InterfaceMenu *createMenu(int type, int topic);
	void openMenu(int topic);
	void closeMenu();
	/** The menu object goes (the first lines of Movie_play, Stage_unloadScene) */
	void dropMenu();

	/** globalMessageHandler (47D240) */
	static void globalHandler(Game &game, Message *message);

	/** The stage handler gets the message (off_4E4070) */
	void dispatch(Message *message) override;
	const StageTable &stageTable(int stage) const override;
	void resetHandler() override;
	/** InterfaceMenu_run (40F6D0): the menu of the escape key in a movie */
	int movieEscape() override;
	/** Movie_play (411320): the menu object goes */
	void movieStarted() override;
	/** Movie_onFrame (411690): the hint line */
	void movieCue() override;

	/** word_4EFA68: the id of the picture of the stage that stays at the top of the view */
	int _stagePictureId = 0;
	/** heroWithParrot (4F0DA8): the parrot is with the hero */
	bool _parrotPresent = false;
	/** dword_4EAAF0: the menu of the scene 106 (stage 22) after the scene set it */
	bool _menuVariant = false;
	/** off_4E4070 (stageHandler): the global one until a stage sets its own */
	MessageHandler _handler = nullptr;
	/** The parrot, the birds and the borrowed movements of the hero (the library scene 429) */
	Parrot _parrot;
	Flock _flock;
	Borrow _borrow;
	/** statusBar (4F07F4): the status bar and, in it, the inventory */
	Common::ScopedPtr<StatusBar> _statusBar;
	/** menu (4F07E0): the open menu, none without */
	Common::ScopedPtr<InterfaceMenu> _menu;
	/** faList: the .FA objects of the scene, removed when it goes */
	const Fa *_faList = nullptr;
	/** What WatchSea_enter (456030) puts aside (dword_4F0D68, 6C, 50, xmmword_4F0D58, dword_4E2EE4) */
	Scene *_seaScene = nullptr;
	Scene *_seaStatus = nullptr;
	MessageHandler _seaHandler = nullptr;
	Common::Rect _seaView;
	bool _seaMenuAllowed = false;

	/** The lines of dlg.st: exit, yes, no, load, save; the credits (debugLineCount lines) */
	Common::String _dialogTexts[5];
	Common::Array<Common::String> _creditLines;
	/** debugText: the credits show */
	bool _showCredits = false;
	/** subtitleLine: the two lines of the hint line that show */
	Common::String _hintLines[2];
	bool _hintShown = false;

protected:
	void openDisplay() override;
	const char *cursorFile() const override;
	int firstStage(int stage) override;
	void createStatusBar(const Common::String &inventory) override;
	void loadTexts() override;
	bool showIntro() override;
	void begun() override;
	void keyDown(const Common::Event &event) override;
	void rightButton(const Common::Event &event) override;
	void windowClosing() override;
	void selectScene() override;
	void initStaticScene() override;
	void runStageInit() override;
	int mainSceneOf(int stage) override;
	void musicLoaded(Sound *music) override;
	void changeStage(int stage, int next) override;

private:
	StageCode _stageInits[kStages];
};

/** The game that runs, null when the running game is not Barmaley Returns */
Game *activeGame();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif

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

#ifndef NGI_HALGE_GAME_H
#define NGI_HALGE_GAME_H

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

namespace NGI {

namespace Halge {

using namespace Barmalei;
// names that the engine has too
using Barmalei::Scene;
using Barmalei::Sound;
using Barmalei::SoundList;

class Game;
class HelpManager;
class MainRoom;
class ScreenFrame;
class MusicShuffler;
class StatusBar;

/** stageHandler (4FE5AC): the handler of the messages of a stage; the message stays the caller's */
typedef void (*MessageHandler)(Game &game, Message *message);
/** The init of a stage (Scene0123_init and the others): it sets the handler of the stage */
typedef void (*StageCode)(Game &game);

/** The variables of the scenes that survive from one stage to the next (gameGlobals 502874) */
struct Globals {
	enum {
		kTowers = 7
	};

	/** +28: the kind of the cut scene of the stage 54 */
	int _selector = 0;
	/** +60: the stage that follows a cut scene */
	int _returnStage = 0;
	/** +64: the tower that is played, 0 to 6 */
	int _tower = 0;
	/** +3436: the tower the owl shows, -1 for none; +3440: 1 the owl waits, 2 a tower, 3 speaks */
	int _selectedTower = -1;
	int _owlState = 1;
	/** +3448: the page of the hint that shows; +3516: the question (3 quit, 4 load a tower) */
	int _hintPage = 0;
	int _question = 0;
	/** +3520: the ticks that the owl speaks; +3560: the tower of the question */
	int _owlTicks = 0;
	int _questionTower = 0;
	/** +3508: the towers that are open (save.dat); +3524: the state of every tower */
	int _opened = 0;
	int _towerState[kTowers] = {0, 0, 0, 0, 0, 0, 0};
	/** +3556: the line of link.txt */
	Common::String _link;
	/** +3568: the scene takes the clicks (the message 2100) */
	bool _inputEnabled = true;
	/** +4824: the rounds that were won in the games of the stages 48 and 43 */
	int _rounds = 0;
	/** +5992: the lever of the stage 49 was pulled right; the stage 47 reads it */
	bool _leverWon = false;
	/** +3616: the stage that the scene asks for, 0 for none */
	int _nextStage = 0;
};

/** The game of Halge: the application, the stage machinery, the status bar and the inventory */
class Game : public App {
public:
	enum {
		kStages = 56,
		/** The stage of the owl menu: the one that starts */
		kStartStage = 55,
		/** The first stage of Halge: the ones before it are the scenes of Barmaley Returns */
		kFirstStage = 32
	};

	Game();
	~Game() override;

	/** The data of a stage; a stage number outside the table asks for the first one */
	static const StageTable &table(int stage);
	/** A stage and its init */
	void registerStage(int stage, StageCode code);
	/** The code of every stage registers itself (scenes.cpp) */
	void registerScenes();
	/** MainRoom_ctor (4183A0) on the state of the main rooms */
	void resetMainRoom();

	/** Stage_unload (40AB60): what the scene holds goes back, the scenes not needed go */
	void unloadScene() override;
	/** The sound lists of a stage (Stage_loadSceneThread 409290) */
	void buildSoundStack() override;

	/** save.dat (the towers that are open and their state), link.txt */
	void readProgress();
	void writeProgress();
	void readLink();
	/** The web button of the owl opens the address of link.txt */
	void openLink();
	/** The escape key and the help button of the strip open the page 37 */
	void openHelp();
	void openHelpFromBar();
	/** Game_tick (40CDB0) */
	void tick() override;

	/** globalMessageHandler (47D240) */
	static void globalHandler(Game &game, Message *message);

	/** The stage handler gets the message (stageHandler 4FE5AC) */
	void dispatch(Message *message) override;
	const StageTable &stageTable(int stage) const override;
	void resetHandler() override;
	/** Movie_escapeCallback (440450): the waiting keys go and the movie ends */
	int movieEscape() override;

	/** dword_5017BC: 0, or the scene asks for the loading screen (1: none, else: shown) */
	int _loadScreenOverride = 0;
	/** dword_50B0B8: the volume that the owl sets, 0 is the loudest */
	int _volumeSetting = 0;
	/** dword_4FA624: the level of the volume that the owl shows, 0 to 22 */
	int _volumeLevel = 22;
	/** dword_4F9DC4: the scenes tick; the help pages stop it */
	bool _ticksOn = true;
	/** dword_4FA084: the number of towers that are done, the picture of the progress in the strip */
	int _progress = 6;
	/** stageHandler: the global one until a stage sets its own */
	MessageHandler _handler = nullptr;
	/** statusBar (50257C): the status bar and, in it, the inventory */
	Common::ScopedPtr<StatusBar> _statusBar;
	/** dword_501908 */
	Common::ScopedPtr<HelpManager> _help;
	/** gameGlobals+164: the room object of the main rooms */
	Common::ScopedPtr<MainRoom> _mainRoom;
	/** gameGlobals+1652: the frame of the tower scenes */
	Common::ScopedPtr<ScreenFrame> _frame;
	/** The random music of the tower scene that plays */
	Common::ScopedPtr<MusicShuffler> _shuffler;
	/** gameGlobals: the state of the scenes */
	Globals _globals;
	/** dword_502568 (-c): the key F2 goes to the stage 32 */
	bool _cheatKey = false;

protected:
	void openDisplay() override;
	const char *cursorFile() const override;
	void createStatusBar(const Common::String &inventory) override;
	bool showIntro() override;
	bool parseSwitch(const Common::String &token) override;
	void keyDown(const Common::Event &event) override;
	void rightButton(const Common::Event &event) override;
	void selectScene() override;
	void initStaticScene() override;
	void runStageInit() override;
	void changeStage(int stage, int next) override;
	void stageEntered() override;

private:
	StageCode _stageInits[kStages];
};

/** The game that runs, null when the running game is not Halge */
Game *activeGame();

} // End of namespace Halge

} // End of namespace NGI

#endif

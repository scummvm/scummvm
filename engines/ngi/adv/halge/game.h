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
#include "ngi/adv/barmalei/core.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scene.h"

namespace NGI {

namespace Halge {

using namespace Barmalei;
// names that the engine has too
using Barmalei::Scene;
using Barmalei::Sound;
using Barmalei::SoundList;

enum {
	/** The colour 0x10000 is never mapped by a fade table */
	kColorBlack = 0x10000
};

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

/** The static tables of a stage (word_4F9804, unk_4E5FB8, dword_4E5AE0, dword_4E5EC8) */
struct StageTable {
	enum {
		kScenes = 9,
		kExits = 5
	};

	/** The main scene, then the scenes that are loaded with it (0 ends the list) */
	uint16 _scenes[kScenes];
	/** The scenes whose sounds stay when the stage is left */
	uint16 _keep[kScenes];
	/** The stage after the exit 0 to 4, -1 for none */
	int _next[kExits];
	/** The loading screen shows when the stage is entered from another one */
	bool _loadScreen;
};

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
class Game : public Core {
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

	/** App_createWindowAndInit (40E480): the display, the cursors, the sounds */
	bool init();
	/** App_createWindowAndInit: Stage_start (409FF0) with the first stage */
	bool start(int stage);
	/** App_createWindowAndInit after Stage_start: the clocks, the intro movie, the palette */
	bool begin();

	/** The data of a stage; a stage number outside the table asks for the first one */
	static const StageTable &table(int stage);
	/** A stage and its init */
	void registerStage(int stage, StageCode code);
	/** The code of every stage registers itself (scenes.cpp) */
	void registerScenes();
	/** MainRoom_ctor (4183A0) on the state of the main rooms */
	void resetMainRoom();

	/** Stage_change (409830): the loading screen, the scenes of the stage, the music */
	void startStage();
	/** Stage_loadSceneThread (409290): what the thread of the original does, on the main thread */
	void loadStageScenes();
	/** Stage_unload (40AB60): what the scene holds goes back, the scenes not needed go */
	void unloadScene();
	/** Stage_advance (40AFA0): the stage after the exit code, or the one asked for (-1: by exit) */
	void advance(int stage);
	/** Scene_end (40AF50): the scene is over, the next stage follows with the next tick */
	void sceneEnd();
	/** Stage_drawLoadingScreen (409160) */
	void drawLoadingScreen(bool fade, bool fadeToBlack);
	/** The bar of the loading screen (Stage_change), its end is at 790 */
	void drawLoadingBar(int position);
	/** The first line of game.lvl (Stage_start), the font of the texts, the sound lists */
	void loadDifficulty();
	void loadFont();
	void buildSoundStack();
	/** Movie_play (442810) */
	int playMovie(const Common::String &name, bool fadeIn, bool menuOnEscape);
	/** Cursor_setWait: the hourglass */
	void setWaitCursor();

	/** Game_drawStatusBar (40CA40): the status bar is drawn in its area, or the area is cleared */
	void renderStatusPanel(bool clear = true);
	/** The fps overlay of Game_tick */
	void drawFps();

	/** save.dat (the towers that are open and their state), link.txt */
	void readProgress();
	void writeProgress();
	void readLink();
	/** The escape key and the help button of the strip open the page 37 */
	void openHelp();
	void openHelpFromBar();
	/** The message goes to the handler of the stage; the game deletes it when it owns it */
	void post(Message *message, bool owned = true) override;
	/** Game_tick (40CDB0) */
	void tick() override;
	/** App_onIdle (40F4C0) */
	void onIdle(uint32 now);
	/** The events of the window become the messages of the handler (App_WndProc 40D520) */
	void pumpEvents();
	void handleEvent(const Common::Event &event);
	/** Messages of the scenes to the window: 0x464, 0x484 (click), 0x4A8/9 (moves), 0x10 (close) */
	void postWindowMessage(int message, int value);
	/** The game asks the window to close (PostMessage WM_CLOSE, windowActive = 0) */
	void postClose();
	/** WM_CLOSE: the window is destroyed and the game ends */
	void closeWindow();
	/** PeekMessage of the key messages: the virtual key of the first one, and its removal */
	bool peekKey(int &key);
	void removeKey();
	/** The keys that were pressed while the scenes were read are dropped */
	void dropKeys();
	/** A message of the mouse or of a key for the handler */
	void sendWindowInput(int kind, int x, int y, int z = 0);
	/** SetCursorPos: the mouse pointer goes to a place of the screen */
	void setCursorPos(int x, int y);
	/** App_InitInstance (40ECD0): the switches of the command line, separated by blanks */
	void parseSwitches(const Common::String &switches);

	/** globalMessageHandler (47D240) */
	static void globalHandler(Game &game, Message *message);

	/** game.lvl, written when the application ends (App_ExitInstance 40F3C0) */
	void saveProgress();

	/** stageNumber (50178C), dword_501790: the stage that plays and the one before it */
	int _stage = 0;
	int _prevStage = 0;
	/** dword_501794: the scene of the stage, 0 takes the first of the table */
	int _sceneOfStage = 0;
	/** dword_4F9800 (exitCode): the exit of the scene that leaves it, -1 for none */
	int _exitCode = -1;
	/** dword_4F9BF8: the loading screen shows at the next stage; dword_501770: it was forced */
	bool _loadScreen = true;
	bool _forced = false;
	/** dword_5017BC: 0, or the scene asks for the loading screen (1: none, else: shown) */
	int _loadScreenOverride = 0;
	/** byte_501774 (keepMusic): the music goes on in the next stage */
	bool _keepMusic = false;
	/** dword_5017C0: the picture of the loading screen follows the mouse */
	PictureObject *_loadingPicture = nullptr;
	/** dword_501728: the loading screen is up */
	bool _loadingActive = false;
	/** stageLoaded, stageBelow121 */
	bool _stageLoaded = true;
	bool _menuAllowed = true;
	/** idleLock: the game does not tick (a movie plays) */
	bool _paused = false;
	/** tickInProgress: the stage ends with the next tick (Scene_end) */
	bool _advancePending = false;
	/** progressFlags (50A8F4): the switch -r */
	int _progressFlags = 0;
	/** level (4F9BF4): game.lvl, 1 to 3 */
	int _difficulty = 1;
	/** dword_501738: the music volume of the stage that is left */
	int _volumeSaved = 0;
	/** dword_50B0B8: the volume that the owl sets, 0 is the loudest */
	int _volumeSetting = 0;
	/** dword_4FA624: the level of the volume that the owl shows, 0 to 22 */
	int _volumeLevel = 22;
	/** dword_4F9DC4: the scenes tick; the help pages stop it */
	bool _ticksOn = true;
	/** a0000Inv: the file of the inventory; byte_502518: the project */
	/** dword_4FA084: the number of towers that are done, the picture of the progress in the strip */
	int _progress = 6;
	Common::String _inventoryFile = "0000.inv";
	Common::String _projectName = "Halge.gam";
	/** The stage of the switch -sc (default 55, the owl) */
	int _startStage = kStartStage;
	/** dword_501760: the numbers 0 to 8 in random order */
	Common::ScopedPtr<RandomPicker> _picker;
	/** stageHandler: the global one until a stage sets its own */
	MessageHandler _handler = nullptr;
	/** dword_502514: the font of the texts (small.nft of the library of the scene 123) */
	Common::Array<byte> _font;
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
	/** entryQueue: the queue that the init of a scene made, the unload deletes it */
	MessageQueue *_entryQueue = nullptr;
	/** dword_50175C: the second music of a stage */
	Sound *_music2 = nullptr;
	/** gameGlobals: the state of the scenes */
	Globals _globals;

	/** The switches of the command line */
	bool _showFps = false;
	bool _useMmx = true;
	bool _frameLimiter = true;
	bool _soundWanted = true;
	bool _playIntro = true;
	bool _autoAdvance = true;
	bool _switchM = false;
	bool _tuneDirectDraw = true;
	/** dword_502568 (-c): the key F2 goes to the stage 32 */
	bool _cheatKey = false;
	/** dword_5025A8: the palette is set again for some ticks; dword_502504: mouse moves are sent */
	int _redrawCount = 0;
	bool _active = true;
	bool _mouseEnabled = true;
	/** The window is closing: a second close message does nothing */
	bool _closing = false;
	/** dword_50259C, the frames of the fps display */
	uint32 _frameCount = 0;
	/** dword_5024A0: the time of the last arrow key */
	uint32 _lastKeyTime = 0;
	/** The position of the mouse in the play area (X, Y) */
	Common::Point _mouse;
	/** dword_5024A4: the timed message of the idle time; it is started by the mouse and the keys */
	TimedCommand *_idleTimer = nullptr;
	/** The waiting events of the window: the movies look at the keys before the main loop does */
	Common::List<Common::Event> _events;
	Common::Array<Common::Pair<int, int> > _posted;
	/** The clock, the frames and the last rate of the fps overlay */
	uint32 _fpsStart = 0;
	int _fpsFrames = 0;
	int _fps = 0;

private:
	StageCode _stageInits[kStages];
	uint32 _lastTick = 0;
};

/** The game that runs, null when the running game is not Halge */
Game *activeGame();

} // End of namespace Halge

} // End of namespace NGI

#endif

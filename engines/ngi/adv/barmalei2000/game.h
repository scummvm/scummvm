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
#include "ngi/adv/barmalei/core.h"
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

enum {
	/** The colour 0x10000 is never mapped by a fade table */
	kColorBlack = 0x10000
};

class Game;
class InterfaceMenu;
class StatusBar;

/** off_4E4070 (stageHandler): the message handler of a stage; the message stays the caller's */
typedef void (*MessageHandler)(Game &game, Message *message);
/** The init of a stage (Scene1673_init and the others): it sets the handler of the stage */
typedef void (*StageCode)(Game &game);

/** The static tables of a stage (word_4CDE50, unk_4CE0A8, dword_4CDB28, dword_4CDDD0) */
struct StageTable {
	enum {
		kScenes = 9,
		kExits = 5
	};

	/** The main scene, then the scenes that are loaded with it (0 ends the list) */
	uint16 _scenes[kScenes];
	/** The scenes that stay in memory when the stage is left */
	uint16 _keep[kScenes];
	/** The stage after the exit 0 to 4, -1 for none */
	int _next[kExits];
	/** The loading screen shows when the stage is entered from another one */
	bool _loadScreen;
};

/** Barmaley Returns: the application, the stages, the inventory strip and the status bar */
class Game : public Core {
public:
	enum {
		kStages = 30
	};

	Game();
	~Game() override;

	/**
	 * App_createGame (4432D0) and Game_start (43B690): the display, the sounds, the texts, the
	 * inventory, the first stage
	 */
	bool init();
	/** Game_start (43B690) */
	bool start(int stage);
	/**
	 * App_createGame (4432D0) after Game_start: the clocks, the intro movies, the palette, the
	 * music
	 */
	bool begin();

	/** The data of a stage; a stage number outside the table asks for the first one */
	static const StageTable &table(int stage);
	/** A stage and its init */
	void registerStage(int stage, StageCode code);
	/** The code of every stage registers itself (scenes.cpp) */
	void registerScenes();

	/** Stage_start (43AD00): the loading screen, the scenes of the stage, the music, the palette */
	void startStage();
	/** Stage_loadScenes (43A4B0): what the thread of the original does, on the main thread */
	void loadStageScenes();
	/** Stage_unloadScene (43C570): what the scene holds goes back, the scenes not needed go */
	void unloadScene();
	/** Sound2709_stop (402360): the sound 2709 of the scene 842 stops */
	void stopSound2709();
	/** WatchSea_leave (455CD0): the scene, handler and view put aside by the sea view come back */
	void leaveSea();
	/** WatchSea_enter (456030): scene, handler and view are put aside for the sea view (scene 3486) */
	void enterSea();
	/** WatchSea_handleMessage (455E60): the sea picture follows the mouse, the click goes back */
	static void seaHandler(Game &game, Message *message);
	/**
	 * Stage_advance (43E420): the stage after the exit code, or the stage that is asked for (-1:
	 * by exit)
	 */
	void advance(int stage);
	/** Scene_end (43E3B0): the scene is over, the next stage follows with the next tick */
	void sceneEnd();
	/** Stage_drawLoadingScreen (43A300) */
	void drawLoadingScreen(bool fade, bool fadeToBlack);
	/** Stage_updateCursorVisibility (43ACB0): hidden in the stages 22 and 24 */
	void updateCursorVisibility();
	/**
	 * Fade_loadTables (440EF0): the first member of a library of tables; no name takes them away
	 */
	void loadFadeTables(const Common::String &library, bool apply);
	/** Movie_play (411320) */
	int playMovie(const Common::String &name, bool fadeIn, bool menuOnEscape);
	/** Help_getTopicId (43A220) */
	int helpTopic();
	bool helpFlag(int stage) const;
	/**
	 * The first line of game.lvl (Game_start), the font of the texts, the sound lists of a stage
	 */
	void loadDifficulty();
	void loadFont();
	void buildSoundStack();
	/** The bar of the loading screen (Stage_start), its end is at 790 */
	void drawLoadingBar(int position);
	/** Menu_getTypeForScene (440E00) */
	int menuType() const;
	/** Cursor_setWait (456F20): the hourglass */
	void setWaitCursor();

	/** Status_renderPanel (43F870): the status bar is drawn in its area, or the area is cleared */
	void renderStatusPanel(bool clear = true);
	/** Subtitle_draw (43FA70): the text of the hint line in two lines above the scene */
	void drawSubtitles();
	/** Debug_drawFps (43F6B0) */
	void drawFps();
	/** Screen_wipe (4401A0): the picture of the scene is wiped away in blocks */
	void wipeScreen();
	/** Fade_loadTables (440EF0): the first member of a library of tables; no name takes them away */
	void loadDialogTexts();

	/**
	 * The message goes to the handler of the stage; it is deleted after it when the game owns it
	 */
	void post(Message *message, bool owned = true) override;
	/** Game_tick (440630) */
	void tick() override;
	/** App_onIdle (444D60) */
	void onIdle(uint32 now);
	/** The events of the window become the messages of the handler (App_windowProc 441050) */
	void pumpEvents();
	void handleEvent(const Common::Event &event);
	/** Messages of the scenes to the window: 0x464, 0x484 (click), 0x4A8/9 (moves), 0x10 (close) */
	void postWindowMessage(int message, int value);
	/** The game asks the window to close (PostMessage WM_CLOSE, windowActive = 0) */
	void postClose();
	/** App_windowProc (441050) WM_CLOSE: the Polish demo shows its end screen, then the game ends */
	void closeWindow();
	/** The end screen of the Polish demo (442D20): the logo, then a key or a click */
	void showDemoEnd();
	/** PeekMessage of the key messages: the virtual key of the first one, and its removal */
	bool peekKey(int &key);
	void removeKey();
	/** The keys that were pressed while the scenes were read are dropped */
	void dropKeys();
	/** A message of the mouse or of a key for the handler */
	void sendWindowInput(int kind, int x, int y, int z = 0);
	/** SetCursorPos: the mouse pointer goes to a place of the screen */
	void setCursorPos(int x, int y);
	/**
	 * App_parseCommandLine (444558): the switches of the command line, separated by
	 * blanks
	 */
	void parseSwitches(const Common::String &switches);

	/** InterfaceTexts_loadDlgSt (40BFB0): the texts of the exit, load and save screens, the credits */
	InterfaceMenu *createMenu(int type, int topic);
	void openMenu(int topic);
	void closeMenu();
	/** The menu object goes (the first lines of Movie_play, Stage_unloadScene) */
	void dropMenu();

	/** globalMessageHandler (47D240) */
	static void globalHandler(Game &game, Message *message);

	/** game.lvl, written when the application ends (App_exitInstance 444BD0) */
	void saveProgress();

	/** stageNumber (4EFA5C), previousStage: the stage that plays and the one before it */
	int _stage = 0;
	int _prevStage = 0;
	/** mainSceneId (4EFA64): the scene of the stage, 0 takes the first of the table */
	int _sceneOfStage = 0;
	/** word_4EFA68: the id of the picture of the stage that stays at the top of the view */
	int _stagePictureId = 0;
	/** dword_4E1BC4 (exitCode): the exit of the scene that leaves it, -1 for none */
	int _exitCode = -1;
	/**
	 * showLoadingScreen: the loading screen shows when the next stage is entered; stageForced: it
	 * was asked for
	 */
	bool _loadScreen = true;
	bool _forced = false;
	/** keepMusicOnLeave (4EFA44): the music goes on in the next stage */
	bool _keepMusic = false;
	/** loadingPicture: the picture of the loading screen follows the mouse */
	PictureObject *_loadingPicture = nullptr;
	/** loadingActive, stageLoaded, stageBelow121 */
	bool _loadingActive = false;
	bool _stageLoaded = true;
	bool _menuAllowed = true;
	/** idleLock: the game does not tick (a movie plays) */
	bool _paused = false;
	/** tickInProgress: the stage ends with the next tick (Scene_end) */
	bool _advancePending = false;
	/** progressFlags (4F0DAC): the bits of the help topics and of the saved variables */
	int _progressFlags = 0;
	/** heroWithParrot (4F0DA8): the parrot is with the hero */
	bool _parrotPresent = false;
	/** level (4E1BC8): game.lvl, 1 to 3 */
	int _difficulty = 1;
	/** musicVolumeSaved (4F1BC8) */
	int _volumeSaved = 0;
	/** a0000Inv (4F0690): the file of the inventory; byte_4F0790: the project */
	Common::String _inventoryFile = "0000.inv";
	Common::String _projectName = "b2000.gam";
	/** The stage of the switch -sc (default 10, the intro) */
	int _startStage = 10;
	/** dword_4EAAF0: the menu of the scene 106 (stage 22) after the scene set it */
	bool _menuVariant = false;
	/** randomPicker (4F07FC): the numbers 0 to 8 in random order */
	Common::ScopedPtr<RandomPicker> _picker;
	/** off_4E4070 (stageHandler): the global one until a stage sets its own */
	MessageHandler _handler = nullptr;
	/** The font of the texts (small.nft of the scene 1658) */
	Common::Array<byte> _font;
	/** The parrot, the birds and the borrowed movements of the hero (the library scene 429) */
	Parrot _parrot;
	Flock _flock;
	Borrow _borrow;
	/** statusBar (4F07F4): the status bar and, in it, the inventory */
	Common::ScopedPtr<StatusBar> _statusBar;
	/** menu (4F07E0): the open menu, none without */
	Common::ScopedPtr<InterfaceMenu> _menu;
	/** entryQueue (4EFA38): the queue that the init of a scene made, the unload deletes it */
	MessageQueue *_entryQueue = nullptr;
	/** secondMusic: the second music of a stage */
	Sound *_music2 = nullptr;
	/** faList: the .FA objects of the scene, removed when it goes */
	const Fa *_faList = nullptr;
	/** What WatchSea_enter (456030) puts aside (dword_4F0D68, 6C, 50, xmmword_4F0D58, dword_4E2EE4) */
	Scene *_seaScene = nullptr;
	Scene *_seaStatus = nullptr;
	MessageHandler _seaHandler = nullptr;
	Common::Rect _seaView;
	bool _seaMenuAllowed = false;

	/** The switches of the command line */
	bool _showFps = false;
	bool _useMmx = true;
	bool _frameLimiter = true;
	bool _soundWanted = true;
	bool _playIntro = true;
	bool _autoAdvance = true;
	bool _switchM = false;
	bool _tuneDirectDraw = true;
	/**
	 * activateTicks: the palette is set again for some ticks; windowActive; altKeyHandling: the
	 * mouse moves are sent
	 */
	int _redrawCount = 0;
	bool _active = true;
	bool _mouseEnabled = true;
	/** The window is closing: a second close message does nothing */
	bool _closing = false;
	/** tickCounter, the frames of the fps display */
	uint32 _frameCount = 0;
	/** lastKeyTime (4F07F0): the time of the last arrow key */
	uint32 _lastKeyTime = 0;
	/** The position of the mouse in the play area (X, mouseY) */
	Common::Point _mouse;
	/** tickCommand: the timed message of the idle time; it is started by the mouse and the keys */
	TimedCommand *_idleTimer = nullptr;
	/** The waiting events of the window: the movies look at the keys before the main loop does */
	Common::List<Common::Event> _events;
	Common::Array<Common::Pair<int, int> > _posted;
	/** Debug_drawFps: the clock, the frames, the last rate */
	uint32 _fpsStart = 0;
	int _fpsFrames = 0;
	int _fps = 0;
	/** The lines of dlg.st: exit, yes, no, load, save; the credits (debugLineCount lines) */
	Common::String _dialogTexts[5];
	Common::Array<Common::String> _creditLines;
	/** debugText: the credits show */
	bool _showCredits = false;
	/** subtitleLine: the two lines of the hint line that show */
	Common::String _hintLines[2];
	bool _hintShown = false;

private:
	StageCode _stageInits[kStages];
	uint32 _lastTick = 0;
};

/** The game that runs, null when the running game is not Barmaley Returns */
Game *activeGame();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif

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

#ifndef NGI_BARMALEI_APP_H
#define NGI_BARMALEI_APP_H

#include "common/array.h"
#include "common/events.h"
#include "common/list.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/messages.h"
#include "ngi/adv/barmalei/core.h"
#include "ngi/adv/barmalei/picker.h"

namespace NGI {

namespace Barmalei {

enum {
	/** The colour 0x10000 is never mapped by a fade table */
	kColorBlack = 0x10000
};

/** The static tables of a stage: scenes, keep list, exits and the loading screen flag */
struct StageTable {
	enum {
		kScenes = 9,
		kExits = 5
	};

	/** The main scene, then the scenes that are loaded with it (0 ends the list) */
	uint16 _scenes[kScenes];
	/** The scenes that stay in memory (or whose sounds stay) when the stage is left */
	uint16 _keep[kScenes];
	/** The stage after the exit 0 to 4, -1 for none */
	int _next[kExits];
	/** The loading screen shows when the stage is entered from another one */
	bool _loadScreen;
};

/** The application of Barmaley Returns and Halge: events, idle timer, stage machinery, game.lvl */
class App : public Core {
public:
	/** What the games differ in as plain data */
	struct Layout {
		/** The scene of the status bar and the scene whose library holds small.nft */
		int _statusScene;
		int _fontScene;
		/** The scene and the picture of the loading screen */
		int _loadingScene;
		int _loadingPicture;
		/** The rows of the window above the play area; the rows that the bottom area clears */
		int _mouseTop;
		int _clearHeight;
		/** The stage of the switch -sc and the project that the command line names */
		int _startStage;
		const char *_project;
	};

	explicit App(const Layout &layout);

	/** The display, the cursors, the sounds */
	bool init();
	/** The first stage: game.lvl, the status bar and the inventory, the font, the stage */
	bool start(int stage);
	/** After the first stage: the clocks, the intro, the palette */
	bool begin();

	/** The data of a stage */
	virtual const StageTable &stageTable(int stage) const = 0;
	/** The message goes to the handler of the stage, if there is one */
	virtual void dispatch(Message *message) = 0;
	/** The global handler is the handler of the stage again */
	virtual void resetHandler() = 0;
	/** Stage_unload: what the scene holds goes back, the scenes that the stage does not need go */
	virtual void unloadScene() = 0;
	/** Scene_end: the scene is over, the next stage follows with the next tick */
	virtual void sceneEnd();

	/** Stage_change: the loading screen, the scenes of the stage, the music, the palette */
	void startStage();
	/** What the loader thread of the original does, on the main thread */
	void loadStageScenes();
	/** Stage_advance: the stage after the exit code, or the stage that is asked for (-1: by exit) */
	void advance(int stage);
	/** Stage_drawLoadingScreen */
	void drawLoadingScreen(bool fade, bool fadeToBlack);
	/** The bar of the loading screen, its end is at 790 */
	void drawLoadingBar(int position);
	/** The first line of game.lvl, the font of the texts */
	void loadDifficulty();
	void loadFont();
	/** The hourglass */
	void setWaitCursor();
	/** Movie_play */
	int playMovie(const Common::String &name, bool fadeIn, bool menuOnEscape);

	/** The status scene in the bottom area, or the area is cleared */
	void renderStatusPanel(bool clear = true);
	/** The fps overlay: the frames a second and the global queues */
	void drawFps();

	/** The message goes to the handler of the stage; it is deleted after it when the game owns it */
	void post(Message *message, bool owned = true) override;
	/** App_onIdle: 1/24 s, a recorded run ticks at every call */
	void onIdle(uint32 now);
	/** The events of the window become the messages of the handler (App_WndProc) */
	void pumpEvents();
	void handleEvent(const Common::Event &event);
	/** Messages of the scenes to the window: 0x464, 0x484 (click), 0x4A8/9 (moves), 0x10 (close) */
	void postWindowMessage(int message, int value);
	/** The game asks the window to close (PostMessage WM_CLOSE, windowActive = 0) */
	void postClose();
	/** WM_CLOSE: the game ends */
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
	/** The switches of the command line, separated by blanks */
	void parseSwitches(const Common::String &switches);
	/** game.lvl, written when the application ends */
	void saveProgress();

	/** stageNumber, previousStage: the stage that plays and the one before it */
	int _stage = 0;
	int _prevStage = 0;
	/** mainSceneId: the scene of the stage, 0 takes the first of the table */
	int _sceneOfStage = 0;
	/** exitCode: the exit of the scene that leaves it, -1 for none */
	int _exitCode = -1;
	/** showLoadingScreen: the loading screen shows at the next stage; stageForced: it was asked for */
	bool _loadScreen = true;
	bool _forced = false;
	/** keepMusic: the music goes on in the next stage */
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
	/** progressFlags: the switch -r, the bits that the stages test */
	int _progressFlags = 0;
	/** level: game.lvl, 1 to 3 */
	int _difficulty = 1;
	/** The music volume of the stage that is left */
	int _volumeSaved = 0;
	/** The file of the inventory and the project */
	Common::String _inventoryFile = "0000.inv";
	Common::String _projectName;
	/** The stage of the switch -sc */
	int _startStage = 0;
	/** randomPicker: the numbers 0 to 8 in random order */
	Common::ScopedPtr<RandomPicker> _picker;
	/** The font of the texts (small.nft) */
	Common::Array<byte> _font;
	/** entryQueue: the queue that the init of a scene made, the unload deletes it */
	MessageQueue *_entryQueue = nullptr;
	/** secondMusic: the second music of a stage */
	Sound *_music2 = nullptr;

	/** The switches of the command line */
	bool _showFps = false;
	bool _useMmx = true;
	bool _frameLimiter = true;
	bool _soundWanted = true;
	bool _playIntro = true;
	bool _autoAdvance = true;
	bool _switchM = false;
	bool _tuneDirectDraw = true;
	/** activateTicks: the palette is set again for some ticks; windowActive; altKeyHandling */
	int _redrawCount = 0;
	bool _active = true;
	bool _mouseEnabled = true;
	/** The window is closing: a second close message does nothing */
	bool _closing = false;
	/** tickCounter, the frames of the fps display */
	uint32 _frameCount = 0;
	/** lastKeyTime: the time of the last arrow key */
	uint32 _lastKeyTime = 0;
	/** The position of the mouse in the play area */
	Common::Point _mouse;
	/** tickCommand: the timed message of the idle time; it is started by the mouse and the keys */
	TimedCommand *_idleTimer = nullptr;
	/** The waiting events of the window: the movies look at the keys before the main loop does */
	Common::List<Common::Event> _events;
	Common::Array<Common::Pair<int, int> > _posted;
	/** The clock, the frames and the last rate of the fps overlay */
	uint32 _fpsStart = 0;
	int _fpsFrames = 0;
	int _fps = 0;

	/** The movies ask the game: the stage starts (Movie_play) */
	virtual void movieStarted() {}
	/** A cue of a movie went to the handler (Movie_onFrame) */
	virtual void movieCue() {}
	/** The key Escape in a movie: not 0 ends it */
	virtual int movieEscape() = 0;

protected:
	/** The play area and the bottom area */
	virtual void openDisplay() = 0;
	/** The exe that holds the cursors */
	virtual const char *cursorFile() const = 0;
	/** The stage that the game starts with, for the one that the switch asks for */
	virtual int firstStage(int stage) { return stage; }
	/** The status bar of the stage and its inventory, read from the file */
	virtual void createStatusBar(const Common::String &inventory) = 0;
	/** The texts of the game, read when the first stage starts */
	virtual void loadTexts() {}
	/** The intro movies; false when the game ends during them */
	virtual bool showIntro() = 0;
	/** The end of begin() */
	virtual void begun() {}
	/** A switch of the game; true when the token was one */
	virtual bool parseSwitch(const Common::String &token) { return false; }
	/** A key of the game (the keys of the application are handled) */
	virtual void keyDown(const Common::Event &event) = 0;
	/** The right button */
	virtual void rightButton(const Common::Event &event) = 0;
	/** The window closes: what the game does before it ends */
	virtual void windowClosing() {}

	/** The scene of the stage is read: the scenes and the fade tables of the stage */
	virtual void selectScene() = 0;
	/** The sounds of the scene and of the scenes that share theirs */
	virtual void buildSoundStack() = 0;
	/** The switch -m: the animations of the scene stand still */
	virtual void initStaticScene() = 0;
	/** The init of the stage, set after the status scene */
	virtual void runStageInit() = 0;
	/** The main scene of a stage, 0 takes the first scene of the table */
	virtual int mainSceneOf(int stage) { return 0; }
	/** The music of the stage was loaded behind the loading screen */
	virtual void musicLoaded(Sound *music) {}
	/** The cursor shows when a stage is entered */
	virtual void updateCursorVisibility() { showCursor(true); }
	/** The stage is entered: what the game does after the common part */
	virtual void stageEntered() {}
	/** The loading screen, the handler and the number of the next stage */
	virtual void changeStage(int stage, int next) = 0;

	/** The palette is set again for some ticks after the window got the focus */
	void refreshPalette();
	/** The idle timer starts again while the hero moves */
	void watchHero();

	Layout _layout;
	uint32 _lastTick = 0;
};

} // End of namespace Barmalei

} // End of namespace NGI

#endif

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

#ifndef NGI_NEWBARMALEI_NEWBARMALEI_H
#define NGI_NEWBARMALEI_NEWBARMALEI_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/str.h"
#include "common/events.h"
#include "common/queue.h"
#include "common/stream.h"

#include "graphics/managed_surface.h"

#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/ngi32vrt.h"
#include "ngi/adv/newbarmalei/borrow.h"
#include "ngi/adv/newbarmalei/cursor.h"
#include "ngi/adv/newbarmalei/flock.h"
#include "ngi/adv/newbarmalei/parrot.h"
#include "ngi/adv/newbarmalei/scroll.h"
#include "ngi/adv/newbarmalei/sound.h"

namespace NGI {

namespace Newbarmalei {

enum {
	kScreenWidth = 800,
	kScreenHeight = 600
};

/** The project file names the scenes; the data of a scene is read when it is asked for */
class Loader : public GameLoader {
public:
	bool load(MfcArchive &file) override;
	bool loadScene(int sceneId) override;
};

/** A text of the tables (TextEntry, 8 bytes): the id and the text */
struct TextEntry {
	uint16 _id = 0;
	Common::String _text;
};

/** The texts of the project: the lines of 0000.st, then the riddles of tasks.000 (project_load) */
class ProjectTexts {
public:
	/** project_load (47C380): the files of the game folder; a missing file leaves its part empty */
	void load();

	const Common::Array<TextEntry> &entries() const { return _entries; }
	/** dword_4E9FBC before the riddles: the lines of 0000.st */
	uint fixedCount() const { return _fixedCount; }
	/** g_riddleCount: the lines of tasks.000 */
	uint riddleCount() const { return _riddleCount; }
	/** g_riddleBase: the id of the first line of tasks.000 */
	uint riddleBase() const { return _riddleBase; }

private:
	Common::Array<TextEntry> _entries;
	uint _fixedCount = 0;
	uint _riddleCount = 0;
	uint _riddleBase = 0;
};

/** The groups of hero.000: a count and the ids of the pictures of a hero (heroes_load, 47DBA0) */
class Heroes {
public:
	void load();

	uint count() const { return _groups.size(); }
	const Common::Array<uint16> &group(uint index) const { return _groups[index]; }

private:
	Common::Array<Common::Array<uint16> > _groups;
};

/** A cue of an .fls file (FlsList_load, 47DA60): the frame, a number, the message */
struct FlsCue {
	int32 _frame = 0;
	int32 _track = 0;
	uint16 _message = 0;
};

/** FlsList_load: the count, then 10 bytes for every cue; false when the stream ends early */
bool loadFlsCues(Common::SeekableReadStream &stream, Common::Array<FlsCue> &cues);

class Scene;
class Game;
class InterfaceMenu;
class Quiz;
class StatusBar;

/** A handler of the messages of a scene (off_4E1D98): the message stays the caller's */
typedef void (*MessageHandler)(Game &game, Message *message);
/** The code of a stage: enters it (Scene0009_init and the others) */
typedef void (*StageCode)(Game &game);

/** What a stage does that is not the load of its scenes; empty slots warn when they are used */
struct StageHandler {
	StageCode _init = nullptr;
};

/** TimedCommand (47D5D0): a message that is sent after a number of ticks of another message */
struct TimedCommand {
	/** The kind of message that counts the ticks (+32) and the number of ticks (+36) */
	int _trigger = 0;
	int _limit = 0;
	/** +44: sent once; +40: the counter at the start; +48: counting; +56: the counter */
	bool _once = false;
	int _start = 0;
	bool _running = false;
	int _counter = 0;
	/** +52: the message that is sent, kept by the command */
	Message *_message = nullptr;

	/** TimedCommand_start (47D6C0), TimedCommand_stop (47D720) */
	void start();
	void stop();
	/** sub_47D6A0: the command runs; a counter other than -1 is set */
	void startAt(int counter);
};

/** RandomPicker (44AF20): the numbers 0 to count - 1 in random order, each once, then again */
class RandomPicker {
public:
	explicit RandomPicker(int count);

	/** RandomPicker_pick (44B010) */
	int pick();
	/** FlagSet_getSize (44AFF0): the count of numbers */
	int size() const { return _count; }
	/** FlagSet_mark (44B0A0): the number is taken now and in every later round */
	void mark(int number);
	/** FlagSet_reset (44B120): nothing is taken, nothing stays out */
	void reset();
	/** FlagSet_refill (44B160): a new round when none is left, without the numbers that stay out */
	void refill();

private:
	int _count;
	int _left;
	/** +8: taken in this round; +12: out of every round */
	Common::Array<int> _taken;
	Common::Array<int> _out;
};

/** The variables of the run through the stages and the levels (Stage_advance, Game_initLevels) */
struct Progress {
	enum {
		/** g_levelCount: the levels of the run */
		kLevels = 6,
		/** the arrays of the original are a little longer than the levels */
		kSlots = 18,
		/** the places of the marker of the status bar (g_markerX) */
		kMarkers = 6
	};

	int _exitSide = 1;
	int _riddleResult = 1;
	int _extraRun = 0;
	int _extraCount = 0;
	int _creatureCaught = 0;
	int _bottleCaught = 0;
	int _levelDone = 0;
	int _ship = 1;
	int _shipSkipIntro = 0;
	int _shipReturn = 0;
	int _scrollLevel = 0;
	bool _lateGame = false;
	/** g_levelVariant, g_levelHero, dword_4E88A8 (the riddle), g_levelScroll, g_levelState */
	int _levelVariant[kSlots] = {};
	int _levelHero[kSlots] = {};
	int _levelRiddle[kSlots] = {};
	int _levelScroll[kSlots] = {};
	int _levelState[kSlots] = {};
	/** g_levelQueue: the words of the queues of the levels; g_extraQueue the one of the extra run */
	uint16 _levelQueue[kSlots] = {};
	uint16 _extraQueue = 0;
	/** g_markerX and g_markerY of every level (initStatic_markerPositions) */
	Common::Point _markers[kMarkers];

	Progress() {
		for (int i = 0; i < kMarkers; i++)
			_markers[i] = Common::Point(480, 570);
	}
};

/** array_hasDuplicateAt (464760): another of the first elements equals the one at index */
bool hasDuplicateAt(const int *array, int index, int count);
/** rand() of the exe: 0 to 32767 */
int randomNumber();

/** staticANIObjectCallback (47C370): the frame goes back instead of forward */
void staticAniCallback(int *frame);

/** palette_fadeIn (479C30): the colours without the darkest component; one step (level 255 to 0) */
void fadeInLower(const byte *bgr0, byte *lower);
void fadeInStepOf(const byte *bgr0, const byte *lower, byte *shown, int level);

/** The state of the game that the files of the folder keep */
class Game : public SoundHost {
public:
	enum {
		kStages = 24,
		kSteps = 22,
		kTable = 24
	};

	Game();
	~Game() override;

	/** App_createWindowAndInit (462E70), Game_start (45B3A0): display, texts, heroes, game.lvl */
	bool init();
	/** App_createWindowAndInit after Game_start: the disc, idle timer, start movies, the palette */
	bool begin();

	/** The part of the display goes to the screen in the colours that are set now */
	void show(const Common::Rect &area);
	/** vrtFlush */
	void flush(Vrt &ctx);
	/** The host shows what the loops of the original that wait for a key have drawn */
	void present();
	/** ngiSetPalette: 256 entries of four bytes, blue first */
	void setPalette(const byte *bgr0);

	/** Game_loadFadeTables (461A30): the first member of a library of tables */
	bool loadFadeTables(const Common::String &library, bool apply = false);

	/** The picture of the display as the palette indices */
	Graphics::ManagedSurface _indexed;
	/** The area above the scenes (0, 0, 800, 40) */
	Common::SharedPtr<Vrt> _top;
	/** The area of the scenes (0, 40, 800, 480) */
	Common::SharedPtr<Vrt> _play;
	/** The status bar (0, 520, 800, 80) */
	Common::SharedPtr<Vrt> _bottom;
	FadeTable _fade;
	ProjectTexts _texts;
	Heroes _heroes;
	/** difficulty (4E1404): 1 to 3, the first line of game.lvl */
	int _difficulty = 1;
	/** dword_4E1400: -1 or more, the second line of game.lvl */
	int _progress = -1;
	byte _colors[256][3] = {};

	/** setVrtContext (477A30): the area the drawing goes to (dword_4E9714) */
	Vrt *_ctx = nullptr;
	/** g_scrollX, g_scrollY: added to every picture */
	int _scrollX = 0;
	int _scrollY = 0;
	/** scrollStep (4E17A8): the pixels the view scrolls by in a tick, set by the scenes that scroll */
	int _scrollStep = 4;
	/** the edges the view may scroll to (the object of ScrollLimits_ctor 42B3E0) */
	ScrollLimits _scrollLimits;
	/** The colour of the key in the 256 entries (palette_findColor of white), 0 without one */
	int keyColor() const;
	/** palette_set (479990): the start palette of the fades, 256 entries of four bytes, blue first */
	void setCurrentPalette(const byte *bgr0);
	const byte *currentPalette() const { return _hasCurrent ? _current : nullptr; }

	/** currentScene and statusScene (dword_4E9BAC) */
	Scene *_scene = nullptr;
	Scene *_status = nullptr;
	/** dword_4E89B4: the step of the story, dword_4E8988: the stage that is loaded, g_prevStep */
	int _step = 0;
	int _stage = 0;
	int _prevStep = 0;
	/** g_sceneIdOfStage */
	int _sceneOfStage = 0;
	/** g_altStart, g_firstStage, g_loadScreenEnabled, g_advancePending, g_paused */
	bool _altStart = false;
	bool _firstStage = true;
	bool _loadScreen = true;
	bool _advancePending = false;
	bool _paused = false;
	/** dword_4E1D84 is SoundSystem::_ticksPerSecond: the animation speed of the frame, 12 or 24 */
	/** The loading screen was shown by the change of the stage that runs (dword_4E8808) */
	bool _loadingScreenShown = false;
	/** dword_4E93A8: the menu may be called; dword_4E92E8: its state (1 to 4), 0 without */
	bool _menuAllowed = true;
	/** dword_4E92E8: the open menu, none without; g_menuKind (4E7DE0): the panel of the scene 106 */
	Common::ScopedPtr<InterfaceMenu> _menu;
	int _menuKind = 0;
	/** g_hintText: the text that waits for the hint line, g_hintLines: the two lines that show */
	Common::String _hintLine;
	Common::String _hintLines[2];
	/** dword_4E9FCC: the ticks before the next text, g_hintShown: a rest of the text waits */
	int _hintCountdown = 0;
	bool _hintShown = false;
	/** g_frameCount, g_redrawCount */
	uint32 _frameCount = 0;
	int _redrawCount = 0;
	Progress _progressState;
	/** off_4E1D98: the handler of the messages, the global one until a stage sets its own */
	MessageHandler _handler = nullptr;
	/** the font of the texts (small.nft), read from the library of the scene */
	Common::Array<byte> _font;
	StageHandler _stages[kStages];

	/** Game_start (45B3A0) after the files: the status bar, pickers, levels, the first stage */
	bool start(int stage);
	/** Game_initLevels (459E80): the variant, the queue and the hero of the levels, the riddles */
	void initLevels();
	/** dword_4E1540: the whole game; the switch -a turns it off, then the game ends after a run */
	bool _fullGame = true;
	/** statusBar (4E938C), g_pool9, g_pool10 */
	Common::ScopedPtr<StatusBar> _statusBar;
	/** The riddle of the scene (Quiz_*) */
	Common::ScopedPtr<Quiz> _quiz;
	Common::ScopedPtr<RandomPicker> _pool9;
	Common::ScopedPtr<RandomPicker> _pool10;
	/** Project_getSceneById (477290): the scene, read when it is not there */
	Scene *sceneById(int sceneId);
	/** The scene a stage is played in (Stage_change) */
	int sceneOfStage(int stage) const;
	/** Stage_getMusicTrack (45B..): the number of the CD track of the stage */
	int musicTrack() const;
	/** Stage_change (45AC20) and Stage_loadSceneThread (45A1A0) */
	void changeStage(int stage);
	/** Stage_advance (45E130): a step of the story, start 1 begins a run, -1 goes to the next */
	void advance(int start);
	/** The end of the whole game in Stage_advance: the picture, the wait for a key, the menu */
	void playEnding();
	/** Scene_end (45E0C0): the scene is over, the next step follows; the menu of the end quits */
	void sceneEnd();
	/** Sound2709_stop (402190): the sound of the sea of the scene 842 */
	void stopSound2709();
	/** Sound2709_resume (4021E0): the sound of the sea plays again when it does not loop */
	void resumeSound2709();
	/** SetCursorPos: the mouse pointer goes to a place of the screen */
	void setCursorPos(int x, int y);
	void enterStep();
	/** Stage_unloadScene (45C130): what the scene holds is freed */
	void unloadScene();

	/** The start queue goes and the global list forgets its queues, before the scenes go */
	void dropQueues();
	/** Scene_clearTempList (45BA80): the animations of the temporary list are removed and freed */
	void clearTempList();
	/** g_tempAniList (4E8938) */
	Common::List<AniObject *> _tempAnis;
	/** Scene_removeAniById (45BEF0): the animation of the current scene goes out of it and is reset */
	void removeAniById(int id);
	/** Scene0568_resetScene (45BF60): the animations of the scene 568 that the stage added go */
	void resetScene568();
	void unloadUnused();
	/** the part of Stage_unloadScene that depends on the scene, and the scenes 568 and 702 in it */
	void cleanScene();
	void clean568();
	void clean702();
	/** the animations of the scene 568 go when the step came from 8 */
	void cleanRobbers();
	/** Stage sound lists (Stage_loadSceneThread 45A1A0) and music (Stage_change 45AC20) */
	void buildSoundStack();
	void startStageMusic(bool silent);
	/** cursorHookOn (4E91F8): the scenes choose the cursor; the end of the game turns it off */
	bool _cursorHookOn = false;
	/** word_4E89C0: the id of the picture of the stage that stays at the top of the view */
	int _stagePictureId = 0;
	/** Game_saveProgress (4609D0) */
	void saveProgress();
	/** Game_drawStatusBar (460BE0): without the scene of the bar the area is cleared if set */
	void drawStatusBar(bool clear = true);
	/** ShowCursor: the mouse pointer of the window */
	void showCursor(bool shown);
	/** SetCursor: one of the CursorKind */
	void setCursor(int kind);
	/** Stage_drawLoadingScreen (459FF0): the screen goes dark and the picture of the waiting shows */
	void drawLoadingScreen(bool fade, bool fadeToBlack);
	/** Scene_setPalette (46B9C0): the colours of the scene, faded in when fade is set */
	void setScenePalette(bool fade, bool render);
	void setScenePalette(Scene *scene, bool fade, bool render);
	/** palette_fade (4799C0): steps of delta on the colours that are not 0; the fades start at 0,
	    mode is the one of the volume, tick runs the game every fifth step */
	void fadePalette(int mode, int steps, int delta, bool tick);
	/** palette_fadeIn (479C30): the palette grows to the one of the scene */
	void fadeInPalette(const byte *bgr0, int mode);
	/** App_onIdle (464690): a tick when it is due */
	void onIdle(uint32 now);
	/** Game_tick (461460) */
	void tick();
	/** off_4E1D98: the message goes to the handler; it is deleted after it when the game owns it */
	void post(Message *message, bool owned = true);
	/** TimedCommand_ctor (47D5D0): the command is kept in the list the game handler counts */
	TimedCommand *addTimedCommand(Message *message, int limit, int trigger, bool once, int start);
	Common::Array<TimedCommand *> _timedCommands;
	/** dword_4E9FC0: the hint line shows the text of the message */
	bool _hintsOn = false;
	/** dword_4E9280: the hint line may be switched on (F3) */
	bool _hintLineAllowed = false;
	/** ExCommand_handle (47C840): the command of a queue; false for a kind that is not known */
	bool handleCommand(Command *cmd, MessageQueue *queue);
	/** The part of ExCommand_handle that plays an animation as many times as a sound lasts */
	void startSoundAnimation(Command *cmd, MessageQueue *queue, AniObject *ani);
	/** Sound length in ticks, -1 for none (sound_findById 47C800, Sound_getDurationMs 47BBE0) */
	int soundDurationMs(int soundId);
	/** dword_4E832C, dword_4E8328: the messages that play now and then in a scene, and their count */
	const uint16 *_ambientList = nullptr;
	int _ambientCount = 0;
	/** Scene_playRandomAmbientMessage (44B1B0): one tick in thirty sends an ambient message */
	void playRandomAmbientMessage();
	/** The handler of the game itself (globalMessageHandler 47D240) */
	static void globalHandler(Game &game, Message *message);
	/** The events of the window (WndProc 461B20) become the messages of the handler */
	void pumpEvents();
	void handleEvent(const Common::Event &event);
	/** Messages the scenes post to the window: 0x464, 0x484 (click), 0x4A8, 0x4A9 (mouse moves) */
	void postWindowMessage(int message, int value);
	/** SoundHost: Scene_getAniById (4771F0) */
	bool aniPosition(uint16 aniId, int &x, int &y) override;
	/** PeekMessage of the movie key messages: the virtual key of the first one, and its removal */
	bool peekKey(int &key);
	void removeKey();
	/** InterfaceMenu_run (4064B0): the menu of the key ESC in a movie, not 0 ends it */
	int runMenu();
	/** The panel of the scene for the menu and the menu states of Game_tick (461460) */
	int menuKindOfScene() const;
	void tickMenu();
	/** Game_wipeOut (4611E0) */
	void wipeOut();
	/** The next key message (down or up), removed, and the next mouse message (0x200 to 0x205) */
	bool takeKey(bool &down, int &key);
	bool takeMouse(int &kind, int &x, int &y);
	/** The level choice (InterfaceMenu_handleMessage 403A80): the slot 0 to 19, -1 for none */
	int pickLevel();
	/** LevelPick_isSlotAvailable (404F60), LevelPick_hitTest (404E90),
	    LevelPick_moveCursor (404DC0) */
	bool levelAvailable(int slot);
	int levelHitTest(Scene *scene, int x, int y);
	void levelMoveCursor(int id, int x, int y);
	/** Movie_play (4074C0): the result of the menu, 3 ends the game */
	int playMovie(const Common::String &name, bool fadeIn, bool menuOnEscape, bool skipOnSpace);
	/** Game_drawHintText (460D60) */
	void drawHintText();
	/** Game_updateFps (460A20) */
	void updateFps();
	/** Stage_updateCursorVisibility: the mouse pointer for the step */
	void updateCursorVisibility();
	/** The keys that were pressed while the scenes were read are dropped */
	void dropKeys();
	/** The menu: ESC and F12 open it with -1, F1 with the track; the menu object is dword_4E92E8 */
	void openMenu(int track);
	void closeMenu();
	void dropMenu();
	/** TimedCommand_tick (47D6D0) */
	void tickTimed(TimedCommand *command);
	/** A message of the mouse or of a key for the handler */
	void sendWindowInput(int kind, int x, int y, int z = 0);
	/** g_music2: the second music of a stage */
	Sound *_music2 = nullptr;
	/** startQueue (4E8998): the queue that the init of a scene made, the unload deletes it */
	MessageQueue *_startQueue = nullptr;
	/** engineSound (4E7530): the sound of the engine in the scenes 9 and 83 */
	Sound *_engineSound = nullptr;
	/** The sounds of the game, the groups of the heroes and the music of the stage (dword_4E96EC) */
	SoundSystem _sound;
	Common::ScopedPtr<HeroGroups> _groups;
	/** heroAni (4E74D4) */
	AniObject *_hero = nullptr;
	/** the cursors of the exe */
	Cursors _cursors;
	/** the parrot of the library scene, the statics and movements taken over from it */
	Parrot _parrot;
	Flock _flock;
	Borrow _borrow;
	/** dword_4E91F8: the window is active */
	bool _active = true;
	/** g_playIntro: the movies and the sounds of the start */
	bool _playIntro = true;
	/** The sounds are wanted (dword_4E1B40 before DirectSoundCreate) */
	bool _soundWanted = true;
	/** g_frameLimiter: the frames are 1/24 s apart; the stage of the switch sc N (1 without it) */
	bool _frameLimiter = true;
	int _startStage = 1;
	/** App_InitInstance (463AE0): the switches of the command line, separated by blanks */
	void parseSwitches(const Common::String &switches);
	/** dword_4E9398 (-f): the frames a second are shown; g_useMmx (-x): the text of them */
	bool _showFps = false;
	bool _useMmx = true;
	void drawFps();
	/** g_mouseX, g_mouseY: the point in the play area; dword_4E931C: mouse moves are sent */
	Common::Point _mouse;
	bool _mouseEnabled = true;
	/** dword_4E92B8: time of the last arrow key; dword_4E92BC: the hint timer, restarted by keys */
	uint32 _lastKeyTime = 0;
	/** The waiting events of the window: the movies look at the keys before the main loop does */
	Common::List<Common::Event> _events;
	Common::Array<Common::Pair<int, int> > _posted;
	/** The clock of Game_updateFps: qword_4E9200, dword_4E9FC... in milliseconds */
	uint32 _fpsStart = 0;
	int _fpsFrames = 0;
	int _fps = 0;
	TimedCommand *_idleTimer = nullptr;
	/** A stage and its code: the stage handlers are entered through this */
	void registerStage(int stage, StageCode enter);
	/** The code of every scene registers itself for its stages */
	void registerScenes();

private:
	byte _current[1024] = {};
	bool _hasCurrent = false;
	uint32 _lastTick = 0;
	void loadStageScenes();
	void loadLevels();
};

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif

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

/** A handler of the messages of a scene (off_4E1D98): the message stays the caller's */
typedef void (*MessageHandler)(Game &game, Message *message);
/** The code of a stage: enters it (Scene0009_init ...) and leaves it (Stage_unloadScene) */
typedef void (*StageCode)(Game &game);

/** What a stage does that is not the load of its scenes; empty slots warn when they are used */
struct StageHandler {
	StageCode _init = nullptr;
	StageCode _unload = nullptr;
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
};

/** RandomPicker (44AF20): the numbers 0 to count - 1 in random order, each once, then again */
class RandomPicker {
public:
	explicit RandomPicker(int count);

	/** RandomPicker_pick (44B010) */
	int pick();
	/** The numbers that stay out of the next round (the array at +12), marked before the pick */
	void keepOut(int number, bool out);

private:
	int _count;
	int _left;
	/** +8: taken in this round; +12: out of every round */
	Common::Array<int> _taken;
	Common::Array<int> _out;
};

/** The variables of the run through the stages (g_exitSide and the others of Stage_advance) */
struct Progress {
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
	Common::Array<int> _levelScroll;
	Common::Array<int> _levelState;
	Common::Array<int> _levelQueue;
};

/** The state of the game that the files of the folder keep */
class Game {
public:
	enum {
		kStages = 24,
		kSteps = 22,
		kTable = 24
	};

	/** App_createWindowAndInit (462E70), Game_start (45B3A0): display, texts, heroes, game.lvl */
	bool init();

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
	/** dword_4E1D84: the animation speed of the frame, 12 or 24 */
	int _pace = 24;
	/** The loading screen was shown by the change of the stage that runs (dword_4E8808) */
	bool _loadingScreenShown = false;
	/** dword_4E93A8: the menu may be called; dword_4E92E8: its state (1 to 4), 0 without */
	bool _menuAllowed = true;
	int _menuState = 0;
	/** g_hintText of the hint line (dword_4E9FCC) */
	Common::String _hintLine;
	/** g_frameCount, g_redrawCount */
	uint32 _frameCount = 0;
	int _redrawCount = 0;
	Progress _progressState;
	/** off_4E1D98: the handler of the messages, the global one until a stage sets its own */
	MessageHandler _handler = nullptr;
	/** the font of the texts (small.nft), read from the library of the scene */
	Common::Array<byte> _font;
	StageHandler _stages[kStages];

	/** Game_start (45B3A0) after the files: the status bar, its scene, the first stage */
	bool start(int stage);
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
	void enterStep();
	/** The part of Stage_unloadScene (45C130) that frees the scenes that the step does not need */
	void unloadUnused();
	/** Game_saveProgress (4609D0) */
	void saveProgress();
	/** Game_drawStatusBar (460BE0) */
	void drawStatusBar();
	/** ShowCursor: the mouse pointer of the window */
	void showCursor(bool shown);
	/** Stage_drawLoadingScreen (459FF0): the screen goes dark and the picture of the waiting shows */
	void drawLoadingScreen(bool fade, bool fadeToBlack);
	/** Scene_setPalette (46B9C0): the colours of the scene, faded in when fade is set */
	void setScenePalette(bool fade, bool render);
	/** palette_fade (4799C0): steps of delta on the colours that are not 0; the fades start at 0 */
	void fadePalette(int steps, int delta);
	/** palette_fadeIn (479C30): the palette grows to the one of the scene */
	void fadeInPalette(const byte *bgr0);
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
	/** Sound length in ms, -1 for none (SoundList_getSoundById 47C020, Sound_getDurationMs 47BBE0) */
	int soundDurationMs(int soundId);
	/** heroGroup_fadeOut (47DE40) and heroGroup_setFlag (47E170) */
	void heroGroupFadeOut(int groupId);
	void heroGroupSetFlag(int groupId, bool flag);
	/** The handler of the game itself (globalMessageHandler 47D240) */
	static void globalHandler(Game &game, Message *message);
	/** The events of the window (WndProc 461B20) become the messages of the handler */
	void pumpEvents();
	void handleEvent(const Common::Event &event);
	/** g_mouseX, g_mouseY: the point in the play area; dword_4E931C: mouse moves are sent */
	Common::Point _mouse;
	bool _mouseEnabled = true;
	/** dword_4E92B8: time of the last arrow key; dword_4E92BC: the hint timer, restarted by keys */
	uint32 _lastKeyTime = 0;
	TimedCommand *_idleTimer = nullptr;
	/** A stage and its code: the stage handlers are entered through this */
	void registerStage(int stage, StageCode enter, StageCode unload);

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

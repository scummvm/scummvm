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

#ifndef NGI_MDREAM_RUNTIME_H
#define NGI_MDREAM_RUNTIME_H

#include "common/array.h"
#include "common/events.h"
#include "common/hashmap.h"
#include "common/list.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/formats/winexe.h"

#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/mdream/dispatcher.h"

namespace Graphics {
struct WinCursorGroup;
}

namespace NGI {

namespace Mdream {

/** TimedCommand (402240): the message goes to the dispatcher after count of the key message */
class TimedCommand {
public:
	/** TimedCommand_ctor (402240) */
	TimedCommand(Message *message, int count, int key, int oneShot, int aux);
	~TimedCommand();

	/** TimedCommand_setf3c (402350): the counter is set unless it is -1, the timer runs */
	void setf3c(int counter);
	/** TimedCommand_rearm (402370): the timer runs from the start */
	void rearm();
	/** TimedCommand_firef34 (402380): one more occurrence, the message goes at the count */
	void fire();
	/** TimedCommand_disarm (4023D0) */
	void disarm();

	int _key;
	int _count;
	int _aux;
	int _oneShot;
	int _armed;
	int _counter;
	Message *_message;
};

/** RandomBag (409C00): the numbers 0 to n - 1 in random order, none twice before all are drawn */
class RandomBag {
public:
	explicit RandomBag(int size);

	/** RandomBag_next (409C60) */
	int next();
	/** The entry is used up for good: the refill keeps it used (4390A0 of the exe of 1999) */
	void markUsed(int index);
	/** RandomBag_reset (439100) of the exe of 1999: every number is free again */
	void reset();

private:
	Common::Array<int> _used;
	Common::Array<int> _kept;
	int _remaining;
};

class RuntimeEnv;

/** A message of the game (Message_ctor 40A050): the parent, the kind and the position */
inline Message *newMessage(int parentId, int kind, int x = 0, int y = 0, int z = 0) {
	return new Message(parentId, kind, x, y, z, 1, 0, 0, 0);
}

/** The state that the main loop, the timers and the sounds need (the globals of the exe) */
class Runtime {
public:
	explicit Runtime(NGIEngine *vm);
	~Runtime();

	/** msg_dispatch (41D4E0): the message dispatcher and its state words */
	Dispatcher &dispatcher() { return _dispatcher; }

	// ---- game_start (42D600) and the timers ----

	/** game_start: the timers and the objects the dispatcher expects; the project is loaded */
	bool gameStart();
	/** The end of app_initWindow and App_InitInstance: the idle timer, the intro, the first message */
	void start();
	/** The timed commands in the order of the list (dword_4510B8) */
	const Common::Array<TimedCommand *> &timers() const { return _timers; }
	/** TimedCommandList AddTail (43C9AD) */
	void addTimer(TimedCommand *timer);

	// ---- the command line (App_InitInstance 4302F0) ----

	/** The switches -l -m -f -t -x -d -b -s -i of the command line */
	void parseSwitches(const Common::String &line);

	// ---- the sound of the scene (SoundEntry, SoundList) ----

	/** SoundList_releaseAll (401500): every wave of the scene is released */
	void releaseSounds(NGI::Scene *scene);
	/** SoundList_releaseIdle (401540): the waves that do not play are released */
	void releaseIdleSounds(NGI::Scene *scene);
	/** SoundList_findById (4015B0): the sound that plays on the message kind, null if none */
	Sound *findSound(NGI::Scene *scene, int kind);
	/** SoundEntry_updatePan (401E70): pan and volume of the sound from the position of its object */
	void updateSoundPan(Sound *sound);
	/** The volume of the waves of 1999 (dword_468D34, hundredths of a decibel, 0 is full), floor */
	int _sfxVolume;
	enum {
		kSfxRange = -3000
	};
	/** SoundEntry_updatePan (437E60) of the build of 1999 for a sound at x */
	void updateSoundPanSlider(Sound *sound, int x);
	/** sub_439A10: every sound of the scene gets its volume again */
	void refreshSounds();
	/** msg_tickTimersAndSounds (401FC0) */
	bool tickTimersAndSounds(Message *msg);

	// ---- the frame (app_updateFrame 42E920, App_OnIdle 4307F0) ----

	/** The picture of a frame and, on the frames that run the game, the scene step and MSG_LOOP */
	void updateFrame();
	/** The part of app_updateFrame that runs the game: the idle timer, the animations, MSG_LOOP */
	void runFrameLogic();
	/** The time of the next frame has come (the clocks of App_OnIdle) */
	bool frameDue(uint32 elapsedMs) const;
	/** The milliseconds of a frame of the current scene */
	uint32 frameMs() const;
	/** A headless check of the timers of game_start: the counts of the loops against the table */
	void setSelfTest(int loops);
	/** The idle timer counted again from the loops, for the check of the timers */
	void idleModelTick(bool heroBusy);
	/** A headless check of the movements of the hero: one movement, then the way to a statics */
	void setMoveTest(int loops);
	/** A headless check of the chain to a statics and of the search between two movements */
	void runChainTest();
	/** The step of the animations of the scene (Scene_updateAniObjects 40F340) */
	void updateAniObjects(NGI::Scene *scene);

	// ---- the input (app_windowProc 42EB60) ----

	/** Takes the pending events, which also moves the cursor position, to be handled later */
	void queueEvents();
	/** The events of the engine go to the game in the order they came */
	void handleEvents();
	/** The keys and the mouse of the original window; false when the game ended */
	void handleEvent(const Common::Event &event);
	/** The menu panel is opened or closed by Esc and F12 (F1: the help picture alone) */
	void toggleMenu(bool helpOnly = false);
	/** The menu and the album game are closed while the scenes still exist (the game ends) */
	void closeDialogs();
	/** The panel of the menu (MenuPanel_ctor 415D90); the help picture alone with helpOnly (F1) */
	MenuDialog *createMenuDialog(bool helpOnly = false);

	// ---- the modal loops: the movies, the fades (display.cpp) ----

	/** The events that came go to the list of the window; false when the game ends */
	bool pumpEvents();
	/** PeekMessage of the keys (0x100 to 0x108): the first one that waits, not removed */
	bool peekKey(Common::Event &event) const;
	/** PeekMessage with PM_REMOVE of the keys: the first one that waits goes */
	bool removeKey();
	/** The keys that wait go */
	void flushKeys();
	/** g_modalRunning (44EAF4): a movie or a fade runs, the frames of the game wait */
	bool _modalRunning;
	/** One pause of the loops (Sleep): the screen is shown, the events are collected */
	void sleepMs(uint32 ms);

	// ---- the palette and the screen (display.cpp) ----

	/** palette_set (4182C0): the palette of the game (256 x B, G, R, 0) */
	void paletteSet(const byte *bgr0);
	/** palette_fadeOut (4182F0): the screen goes dark in 256 steps; mode goes to cd_fadeStep */
	void paletteFadeOut(int mode);
	/** palette_fadeIn (4183E0): the palette comes in 256 steps */
	void paletteFadeIn(const byte *bgr0, int mode);
	/** ngiSetPalette (0, -256, palette): the colors of the screen change at once */
	void setScreenPalette(const byte *bgr0);
	/** vrtFlush: the screen is shown */
	void flush();
	/** Scene_setPalette (40F6D0): the palette of the scene, with the fades when fade is set */
	void sceneSetPalette(NGI::Scene *scene, int fade);
	void sceneShowPalette(NGI::Scene *scene);
	/** The colors that the screen shows */
	const Palette &screenPalette() const { return _screenPalette; }
	/** The palette of the game (the block of palette_set), empty after a fade out */
	const Palette &gamePalette() const { return _gamePalette; }

	// ---- the CD music (cd.cpp, MCI device cddream on the AudioCDManager) ----

	/** cd_queueTrack (410630) */
	void cdQueueTrack(int track);
	/** cd_playTrack (4106C0, 408490): the command is built, sent only when play is set (1999) */
	void cdPlayTrack(int track, bool play = true);
	/** The track that the exe plays now (dword_469778), the guards of the dispatcher read it */
	int cdCurrentTrack() const { return _cdCurrentTrack; }
	/** cd_queueRandomTrack (419EA0) */
	void cdQueueRandomTrack();
	/** cd_fadeStep (4015F0): mode 0 stops, 1 starts the queued track, -1 only fades */
	void cdFadeStep(int mode);
	/** mciSendString "stop cddream" */
	void cdStop();
	/** cd_applyVolume (401740) */
	void cdApplyVolume();
	/** A track that ended or was stopped goes on with the next command (MM_MCINOTIFY), once a frame */
	void cdPoll();
	/** app_updateFrame (439B90): every 12th frame the mode of the CD is asked (1999 build) */
	void cdStatusPoll();
	/** The volume of the CD (word_451538), the one of the menu slider (word_44EB28) */
	int _cdVolume;
	int _cdVolumeNominal;
	/** The track waits for the fade step (dword_44E880) */
	bool cdPending() const { return _cdQueued; }
	/** The volume of the wave line, word_451654, and its nominal word_44EB34: only the slider */
	int _auxVolume;
	int _auxVolumeNominal;

	// ---- the mouse cursor of the build of 1999 (cursor.cpp): resources of its exe ----

	enum {
		kCursorPointer,	// IDC_POINTER, the cursor of the game
		kCursorHand,	// IDC_HAND over what can be clicked
		kCursorHit,	// IDC_HIT over the boy
		kCursorLeft,	// IDC_LEFT
		kCursorRight,	// IDC_RIGHT
		kCursorCount
	};

	/** The cursors are read from the resources of the exe (the build of 1999 only) */
	void loadCursors();
	/** SetCursor (LoadCursor (module, name)): the cursor of the game, nothing in the build of 1997 */
	void setCursorKind(int kind);
	/** ShowCursor: the counter of the display is the visible flag, nothing in the build of 1997 */
	void showCursor(bool show);

	// ---- the movies (movie.cpp) ----

	/** movie_play (419C60, 4370E0): the movie runs; callback 0 none, 1 cues, 2 scene and cues;
	 * a movie that is not interruptible (1999) drops the keys and clicks that came, at its end */
	void moviePlay(const char *name, int callback, int dx, int dy, bool fadeIn, bool interruptible = true);
	/** movie_playIntro (41B630): the movies of the start, true when a key was waiting */
	int moviePlayIntro();
	/** movie_playFinale (41B960) */
	void moviePlayFinale();
	/** movie_playLoss (41BAB0) */
	void moviePlayLoss();
	/** movie_playBearCatch (41BD80) */
	void moviePlayBearCatch();
	/** A test: the screen of the movie name is saved after the frames of the list */
	void setMovieShots(const Common::String &name, const Common::String &frames);
	/** A test: the Esc key comes in the list of the window at the n-th look at it */
	void setEscAt(int count) { _escAt = count; }
	/** The stage of the game_restoreStage that runs after the start (a test aid) */
	void setStartStage(int stage) { _startStage = stage; }
	/** The number of the solved games after the start and the stage (a test aid), -1 keeps it */
	void setStartSolved(int count) { _startSolved = count; }
	/** A test: one player (intro, finale, loss, bear) runs after the start, then the game ends */
	void setMovieTest(const Common::String &player) { _moviePlayer = player; }

	// ---- the stages and the saved word (stage.cpp) ----

	/** game_resetState (41A620) */
	void resetState(bool resetScene);
	/** game_saveStage (41A990) */
	void saveStage(int stage);
	/** game_restoreStage (41AA80) */
	bool restoreStage(int stage);
	/** The music of a stage: queued, or at once in the forest in the build of 1999 */
	void stageMusic(int track, bool leaveScene);
	/** The stage word that game.yyy kept; 2 when there is none */
	int loadStageWord();
	/** The marker file g17o34.zz7 is made */
	void createFinishedMarker();
	/** The marker file g17o34.zz7 exists */
	bool finishedMarker() const;
	/** The stage word that the menu continues with, or 2 */
	bool hasSavedStage() const;

	// ---- the helpers of the forest (hero.cpp) ----

	/** hero_makeWalkQueue (41CAB0) */
	MessageQueue *makeWalkQueue(int x, int y);
	/** hero_isFacingRight (41C150) */
	bool heroFacesRight();
	/** camera_computeScroll (41C2C0) */
	int computeScroll(int scroll);
	/** forest_clickStick (41CF70) */
	bool clickStick();
	/** game_onClick (41D160) */
	bool onClick(const Common::Point &pos);
	/** The debug channel shows where the goats can be clicked */
	void goatPlanTick();
	/** mushroom_findNeighbour (41B470) */
	AniObject *findNeighbourMushroom(int dir);
	/** stone_startFall (41C010) */
	void startStoneFall(int dir);
	/** goat_makeSpeechQueue (41C710) */
	MessageQueue *makeGoatSpeechQueue(int goatId);

	// ---- the lists of the objects ----

	/** PtrList_findByObjectId (40A010) in dword_451270: the animation of the id */
	AniObject *findAniObject(int id) const;
	/** Project_findScene (4104E0) */
	NGI::Scene *findScene(int sceneId) const;
	/** Scene_makeCurrent (40F590) */
	void makeSceneCurrent(NGI::Scene *scene);
	/** Scene_clearAniMovements (40F560) */
	void clearAniMovements(NGI::Scene *scene);
	/** Scene_reset (40F480) */
	void resetScene(NGI::Scene *scene);

	// ---- the globals (names of the exe) ----

	NGIEngine *_vm;
	/** g_startQueue (44E878): the copy of the queue 23 of the forest that game_start runs */
	MessageQueue *_startQueue;
	/** g_frameCounter (44EB60) */
	int _frameCounter;
	/** g_mouseInputEnabled (44EAF0) */
	bool _mouseInputEnabled;
	/** g_soundOn (44EB0C) */
	bool _soundOn;

	// the timers of game_start that the dispatcher does not name (the names of the exe)
	TimedCommand *_timerVoronEnd;   // 4513F8
	TimedCommand *_timerStumpLoose;

	/** How often a message was sent to the dispatcher by the timers (the self tests count) */
	Common::HashMap<int, int> _timerFired;
	/** How often a message kind went to the dispatcher (the self tests count) */
	Common::HashMap<int, int> _messagesSeen;

private:
	struct SoundState {
		bool prepared = false;
		int volume = 0;
		int pan = 0;
	};

	void reportSelfTest();
	void startMoveTest();
	bool findMovePair(Statics *&home, Movement *&first, Movement *&second) const;
	void reportMoveTest();
	TimedCommand *newTimer(int parentId, int kind, int z, int count, int key, int oneShot, bool armed);
	/** SoundEntry_prepare (401120): the wave is made ready */
	void prepareSound(Sound *sound);
	SoundState &soundState(const Sound *sound);
	void setSoundVolume(Sound *sound, int volume, int pan);
	void setGamePalette(const byte *bgr0);
	void showPalette(const byte *bgr0);
	void cdSend(const Common::String &command);
	void cdNotify();
	/** FlsList_load (402A20) of the file of the movie; the cues run before the frames */
	void loadCues(const char *name);
	/** movie_onFrame (41B520) */
	void movieOnFrame();
	/** A key waits in the list of the window (PeekMessage without removing) */
	bool keyWaiting();
	/** A key or a click of the left button waits (the intro of the build of 1999) */
	bool keyOrClickWaiting();
	/** The left button was pressed or released: a message waits (PeekMessage 0x201 to 0x203) */
	bool clickWaiting() const;
	/** The messages of the left button that wait go */
	void flushClicks();
	/** The test: the screen of the movie is saved after the frame */
	void movieShot(const Common::String &name, int frame);

	Dispatcher _dispatcher;
	RuntimeEnv *_env;
	Common::Array<TimedCommand *> _timers;
	Common::Array<AniObject *> _allAnis;
	Common::Array<NGI::Scene *> _knownScenes;
	Common::HashMap<const Sound *, SoundState> _soundStates;
	uint32 _lastDirectionKey;
	int _logicFrames;
	int _selfTestLoops;
	int _moveTestLoops;
	int _moveTestStatics;
	Common::Point _moveTestStart;

	// display
	byte _gameBlock[0x400];
	bool _gameBlockSet;
	Palette _gamePalette;
	Palette _screenPalette;
	Common::List<Common::Event> _events;

	// the command line
	bool _introOn;
	bool _throttleOn;
	bool _showFps;

	// the CD music
	Common::String _cdCommand;
	bool _cdQueued;
	bool _cdFadeFlag;
	bool _cdAlternate;
	bool _cdWasPlaying;
	/** dword_469778: the track that plays, dword_469328: the one that was asked last (1999 build) */
	int _cdCurrentTrack;
	int _cdLastTrack;
	/** word_468958: the step of the volume while a queued track waits (1999 build) */
	int _cdFadeStepSize;
	/** dword_4697F8: the calls of app_updateFrame, the poll of the CD runs on every 12th (1999) */
	int _cdPollCounter;

	// the cursors of the build of 1999
	Common::ScopedPtr<Common::WinResources> _exeResources;
	Graphics::WinCursorGroup *_cursors[kCursorCount];

	// the movies
	struct Cue {
		uint32 frame;
		uint32 track;
		uint16 message;
	};
	Common::Array<Cue> _cues;
	uint _cueCurrent;
	int _movieFrame;
	Common::String _moviePlayer;
	int _escAt;
	int _startStage;
	int _startSolved;
	int _idleModelCounter;
	int _idleModelFired;
	int _pumpCount;
	struct MovieShots {
		Common::String name;
		Common::Array<int> frames;
	};
	Common::Array<MovieShots> _movieShots;
};

/** The runtime of the game that runs */
Runtime *rt();

/** gfx_blitKeyed (418A50): src is copied into dst, bottom row at yFromBottom; white is skipped */
void blitKeyed(Graphics::ManagedSurface &dst, const Graphics::ManagedSurface &src, int x, int yFromBottom);
/** gfx_composeOverlay (418B80): a picture of the size of a, filled, a on it and b at the corner */
void composeOverlay(Graphics::ManagedSurface &out, int fill, const Graphics::ManagedSurface &a, const Graphics::ManagedSurface *b);
/** A check of the two (--start-movie=composetest): true when they do what the exe does */
bool composeSelfTest();

/** Texture_hit (40C6F0): the point is in the picture and its pixel is not the white */
bool pictureHit(Texture *texture, int x, int y);

// ---- the queues (Message, Command, MessageQueue of the exe) ----

/** Command_ctor (40A240): a command of the code, which the queue that runs it frees */
Command *newCommand(int parentId, int kind, int messageNum, int x, int y, int z, int wait, int clickX, int clickY, int invId);
/** Command_copyCtor (40A2B0): a command that the queue that runs it frees */
Command *copyCommand(const Command *src);
/** MessageQueue_ctor (40A640): an empty queue with the data id */
MessageQueue *newQueue(int dataId);
/** MessageQueue_copyCtor (40A700): the commands are shared, not copied (parId 0: the one of src) */
MessageQueue *copyQueue(MessageQueue *src, int parId);
/** MessageQueue_ctorFromMessage (40A310): the queue holds the message that was not handled */
MessageQueue *queueFromMessage(Message *held, int parId);
/** MessageQueue_addCommand (40AA60): before the command at pos, a neighbour gives the parent */
void queueAddCommand(MessageQueue *queue, int pos, Command *cmd);
/** MessageQueue_setParentIdAll (40AAF0) */
void queueSetParentIdAll(MessageQueue *queue, int parentId);
/** MessageQueue_getCommandByIndex (40AA30) */
Command *queueCommand(MessageQueue *queue, int index);
/** Scene_getQueueById (4104A0) */
MessageQueue *sceneQueue(NGI::Scene *scene, int id);
/** Scene_getAniObjectById (410460) */
AniObject *sceneAniObject(NGI::Scene *scene, int id);
/** Queue_execCommand (401A20): the command runs; false for a kind that is not known */
bool execQueueCommand(MessageQueue *queue, Command *cmd);

// ---- the animations (AniObject of the exe) ----

/** AniObject_startMovement (413280): the movement starts, the queue goes on when it stops */
bool aniStartMovement(AniObject *ani, int movementId, int queueId);
/** AniObject_startAnimEx (413640) */
bool aniStartAnimEx(AniObject *ani, int movementId, int queueId);
/** AniObject_setStepMotion (413670): the limit and the step of the walk of the object */
void aniSetStepMotion(AniObject *ani, int limitX, int limitY, int stepX, int stepY);
/** AniObject_stopMovement (4136B0) */
void aniStopMovement(AniObject *ani);
/** AniObject_stopMovementClearAnimEx (413810) */
void aniStopMovementClearAnimEx(AniObject *ani);
/** AniObject_moveToStatic (413820): the queue that brings the object to the statics */
MessageQueue *aniMoveToStatic(AniObject *ani, int staticsId);
/** AniObject_moveToStaticChain (413910) */
void aniMoveToStaticChain(AniObject *ani, int staticsId);
/** AniObject_setMessageQueue (413A40): the queue (or none) of the object */
void aniSetQueue(AniObject *ani, MessageQueue *queue);
/** AniObject_trySetMessageQueue (414140): the queue runs after the frames, else now */
bool aniTrySetQueue(AniObject *ani, int frames, int queueId);
/** AniObject_update (413AA0) */
void aniUpdate(AniObject *ani);
/** AniObject_gotoMovementEnd (4140C0): the last frame of the movement, the position stays */
void aniGotoMovementEnd(AniObject *ani);
/** AniObject_reset (4159B0) */
void aniReset(AniObject *ani);
/** AniObject_setFlags10 (413260) */
void aniSetFlags10(AniObject *ani, bool state);
/** AniObject_getMirrorMovementId (4149F0) */
int aniGetMirrorMovementId(AniObject *ani, int movementId);
/** AniObject_getQueueMoveOffset (415780): the distance that the movements of the queue cover */
Common::Point aniGetQueueMoveOffset(AniObject *ani, MessageQueue *queue);
/** AniObject_getStepBetween (4158C0): the step from the first queue to the second */
Common::Point aniGetStepBetween(AniObject *ani, MessageQueue *first, MessageQueue *second);
/** AniObject_getLinkedMovements (414A50): the queue of the movements that lead to the statics */
MessageQueue *aniGetLinkedMovements(AniObject *ani, int x, int y, int movementId1, int movementId2, int staticsId);
/** AniObject_pixelOverlap (4143B0): the pictures of the two objects overlap */
bool aniPixelOverlap(AniObject *ani, AniObject *other);
/** AniObject_pixelOverlapGrid (414540): a cell of the grid of the first that the other covers */
bool aniPixelOverlapGrid(AniObject *ani, AniObject *other, int16 *cell);
/** g_hoverObject (44E258): the picture the scene draws after its pictures */
Texture *&hoverObjectSlot();
/** g_doorObject (44E25C): door.dib of the cottage, null before the project is loaded */
Texture *doorObject();
/** sub_40E020 of the build of 1999: the id of the object that the point hits, 0 for none */
int sceneObjectAt(NGI::Scene *scene, int x, int y);
/** motion_reachedX (4020F0) */
bool motionReachedX(int x, int unusedY, int targetX, int unusedTargetY, int step);

} // End of namespace Mdream

} // End of namespace NGI

#endif

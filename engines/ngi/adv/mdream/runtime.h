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
#include "common/rect.h"

#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"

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

private:
	Common::Array<int> _used;
	int _remaining;
};

/** The object that draws over the scene (g_overlayObject 44E9E8): drawn every frame */
class OverlayObject {
public:
	virtual ~OverlayObject() {}

	virtual void render() = 0;
};

class MenuDialog;

/** The state that the main loop, the timers and the sounds need (the globals of the exe) */
class Runtime {
public:
	explicit Runtime(NGIEngine *vm);
	~Runtime();

	// ---- game_start (42D600) and the timers ----

	/** game_start: the timers and the objects the dispatcher expects; the project is loaded */
	bool gameStart();
	/** The end of app_initWindow: the idle timer, then MSG_GAME_START goes to the dispatcher */
	void start();
	/** The timed commands in the order of the list (dword_4510B8) */
	const Common::Array<TimedCommand *> &timers() const { return _timers; }
	/** TimedCommandList AddTail (43C9AD) */
	void addTimer(TimedCommand *timer);

	// ---- the sound of the scene (SoundEntry, SoundList) ----

	/** SoundList_releaseAll (401500): every wave of the scene is released */
	void releaseSounds(NGI::Scene *scene);
	/** SoundList_releaseIdle (401540): the waves that do not play are released */
	void releaseIdleSounds(NGI::Scene *scene);
	/** SoundList_findById (4015B0): the sound that plays on the message kind, null if none */
	Sound *findSound(NGI::Scene *scene, int kind);
	/** SoundEntry_updatePan (401E70): pan and volume of the sound from the position of its object */
	void updateSoundPan(Sound *sound);
	/** msg_tickTimersAndSounds (401FC0) */
	bool tickTimersAndSounds(Message *msg);

	// ---- the frame (app_updateFrame 42E920, App_OnIdle 4307F0) ----

	/** The picture of a frame and, on the frames that run the game, the scene step and MSG_LOOP */
	void updateFrame();
	/** The time of the next frame has come (the clocks of App_OnIdle) */
	bool frameDue(uint32 elapsedMs) const;
	/** The milliseconds of a frame of the current scene */
	uint32 frameMs() const;
	/** A headless check of the timers of game_start: the counts of the loops against the table */
	void setSelfTest(int loops);
	/** A headless check of the movements of the hero: one movement, then the way to a statics */
	void setMoveTest(int loops);
	/** The step of the animations of the scene (Scene_updateAniObjects 40F340) */
	void updateAniObjects(NGI::Scene *scene);

	// ---- the input (app_windowProc 42EB60) ----

	/** The keys and the mouse of the original window; false when the game ended */
	void handleEvent(const Common::Event &event);
	/** The menu panel is opened or closed by Esc and F12 */
	void toggleMenu();
	/** The panel of the menu: the game with the menu code gives it (null until it is ported) */
	MenuDialog *createMenuDialog();

	// ---- the lists of the objects ----

	/** PtrList_findByObjectId (40A010) in dword_451270: the animation of the id */
	AniObject *findAniObject(int id) const;
	/** Scene_makeCurrent (40F590) */
	void makeSceneCurrent(NGI::Scene *scene);
	/** Scene_clearAniMovements (40F560) */
	void clearAniMovements(NGI::Scene *scene);

	// ---- the globals (names of the exe) ----

	NGIEngine *_vm;
	/** g_hero (451424): the controlled animation, the boy (2) or the bear (163) */
	AniObject *_hero;
	/** g_startQueue (44E878): the copy of the queue 23 of the forest that game_start runs */
	MessageQueue *_startQueue;
	/** g_followList (451438): the animations the camera follows */
	Common::List<AniObject *> _followList;
	/** dword_451484 */
	RandomBag *_randomBag7;
	/** g_heroGoId, g_heroStopId, g_heroStateId (44E27C, 44E278, 44E280) */
	int _heroGoId;
	int _heroStopId;
	int _heroStateId;
	/** g_chapter (44E8E8): the id of the chapter object, 188 is the basket */
	int _chapter;
	/** g_frameCounter (44EB60) */
	int _frameCounter;
	/** g_appActive (451660) */
	bool _appActive;
	/** g_modalRunning (44EAF4) */
	bool _modalRunning;
	/** g_mouseInputEnabled (44EAF0) */
	bool _mouseInputEnabled;
	/** g_soundOn (44EB0C) */
	bool _soundOn;
	/** g_menuDialog (44EB40) */
	MenuDialog *_menuDialog;
	/** g_overlayObject (44E9E8) */
	OverlayObject *_overlayObject;

	// the timers of game_start (the names of the exe)
	TimedCommand *_idleTimer;       // g_idleTimer (451528)
	TimedCommand *_timerVoronEnd;   // 4513F8
	TimedCommand *_timerStumpLoose;
	TimedCommand *_timerVoronFall;
	TimedCommand *_timerBasketEnd;
	TimedCommand *_timerRaven3x1050; // 451480
	TimedCommand *_timerMushroomBeat;
	TimedCommand *_timerCarefull;   // 45134C
	TimedCommand *_timerStick;      // 451360
	TimedCommand *_timerBearDefault; // 451364
	TimedCommand *_timerBearRelie;  // 451420
	TimedCommand *_timerBearRelie2; // 4513CC
	TimedCommand *_timerStump72;    // 4514B0
	TimedCommand *_timerStump24;    // 4513A0
	TimedCommand *_timerWolfBeat;   // 451460

	/** How often a message was sent to the dispatcher by the timers (the self test counts) */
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
	void reportMoveTest();
	TimedCommand *newTimer(int parentId, int kind, int z, int count, int key, int oneShot, bool armed);
	/** SoundEntry_prepare (401120): the wave is made ready */
	void prepareSound(Sound *sound);
	SoundState &soundState(const Sound *sound);
	void setSoundVolume(Sound *sound, int volume, int pan);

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
};

/** The runtime of the game that runs */
Runtime *rt();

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
/** motion_reachedX (4020F0) */
bool motionReachedX(int x, int unusedY, int targetX, int unusedTargetY, int step);

} // End of namespace Mdream

} // End of namespace NGI

#endif

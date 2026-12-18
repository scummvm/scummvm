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

#ifndef NGI_MDREAM_DISPATCHER_H
#define NGI_MDREAM_DISPATCHER_H

#include "common/list.h"
#include "common/rect.h"

#include "ngi/messages.h"

namespace NGI {

class AniObject;
class Movement;
class Scene;
class Texture;

namespace Mdream {

class TimedCommand;
class RandomBag;

/** The album game that takes the mouse (AlbumOrderGame, AlbumPuzzle15, AlbumPaint, AlbumJigsaw) */
class AlbumOverlay {
public:
	virtual ~AlbumOverlay() {}

	/** Vtable slot 1 (+4): drawn every frame over the scene (app_updateFrame 42E920) */
	virtual void render() = 0;

	/** Vtable slot 2 (+8): the button went up; false ends the game by MSG_INGAME_STOP */
	virtual bool mouseUp(const Common::Point &pos) = 0;
	/** Vtable slot 3 (+12): the button went down; false ends the game by MSG_INGAME_STOP */
	virtual bool mouseDown(const Common::Point &pos) = 0;
	/** Vtable slot 4 (+16): the cursor moved; false ends the game by MSG_INGAME_STOP */
	virtual bool mouseMove(const Common::Point &pos) = 0;
	/** Vtable slot 5 (+20): MSG_SHOW_INGAME_END */
	virtual void autoCheck() = 0;
	/** Vtable slot 7 (+28): the game is solved (MSG_CHECK_NOW of the build of 1999 calls it) */
	virtual bool isSolved() { return false; }
};

/** The menu panel of Esc and F12 (MenuPanel) */
class MenuDialog {
public:
	virtual ~MenuDialog() {}	// MenuPanel_close (416190) is the body of the destructor

	/** MenuPanel_draw (416240): the panel, drawn every frame while it is open (g_menuDialog 44EB40) */
	virtual void draw() = 0;
	/** MenuPanel_handleMessage (416450): 0 nothing, 1 quit, 2 close, 3 enter the stage */
	virtual int handleMessage(Message *msg) = 0;

	/** +0: the stage word of the chosen item */
	uint16 _stage = 0;
};

/** The calls of the dispatcher into the game (runtime, music, stages, movies) */
class DispatcherEnv {
public:
	virtual ~DispatcherEnv() {}

	// base: timers, sounds, random (runtime)
	/** msg_tickTimersAndSounds (401FC0): the timers count the kind, the sounds ring by kind */
	virtual void tickTimersAndSounds(Message *msg) = 0;
	/** TimedCommand_rearm (402370) */
	virtual void timerRearm(TimedCommand *timer) = 0;
	/** TimedCommand_disarm (4023D0) */
	virtual void timerDisarm(TimedCommand *timer) = 0;
	/** TimedCommand_setf3c (402350): the counter, -1 keeps it; the timer is armed */
	virtual void timerSetCounter(TimedCommand *timer, int value) = 0;
	/** TimedCommand_firef34 (402380) */
	virtual void timerFire(TimedCommand *timer) = 0;
	/** The counter (+52) of the timer */
	virtual int timerCounter(TimedCommand *timer) = 0;
	/** The count (+32) after which the timer fires */
	virtual void timerSetCount(TimedCommand *timer, int count) = 0;
	/** rand() of the CRT (the macro is forbidden in the engine code) */
	virtual int crtRand();
	/** RandomBag_next (409C60) */
	virtual int randomBagNext(RandomBag *bag) = 0;
	/** SoundList_releaseIdle (401540) */
	virtual void releaseIdleSounds(Scene *scene) = 0;

	// music
	/** cd_queueTrack (410630) */
	virtual void cdQueueTrack(int track) = 0;
	/** cd_queueRandomTrack (419EA0) */
	virtual void cdQueueRandomTrack() = 0;
	/** cd_playTrack (4106C0) */
	virtual void cdPlayTrack(int track) = 0;
	/** cd_fadeStep (4015F0) */
	virtual void cdFadeStep(int mode) = 0;
	/** cd_playTrack (408490) with play 0 of the build of 1999: the command is only made ready */
	virtual void cdPrepareTrack(int track);
	/** dword_469778 of the build of 1999: the track that plays, -1 when it is not kept */
	virtual int cdCurrentTrack();
	/** mciSendString "stop cddream" */
	virtual void cdStop() = 0;
	/** PostMessage WM_CLOSE to the main window */
	virtual void postClose();
	/** ShowCursor of the build of 1999 (nothing in the other) */
	virtual void showCursor(bool show);
	/** The scroll of the scene is set to the start (the menu of the build of 1999 after a load) */
	virtual void clearSceneScroll();
	/** SetCursor of the build of 1999: Dispatcher::kOverArrow, kOverHand or kOverHit */
	virtual void setCursorOver(int kind);
	/** GetCursor != 0 of the build of 1999: the mouse cursor is not hidden */
	virtual bool cursorVisible();

	// stages and clicks
	/** game_saveStage (41A990) */
	virtual void saveStage(int stage) = 0;
	/** game_restoreStage (41AA80) */
	virtual bool restoreStage(int stage) = 0;
	/** game_resetState (41A620) */
	virtual void resetState(int stage) = 0;
	/** game_onClick (41D160) */
	virtual bool onClick(const Common::Point &pos) = 0;

	// movies and display
	/** movie_playLoss (41BAB0) */
	virtual void playLoss() = 0;
	/** movie_playFinale (41B960) */
	virtual void playFinale() = 0;
	/** movie_playBearCatch (41BD80) */
	virtual void playBearCatch() = 0;
	/** palette_fadeOut (4182F0) */
	virtual void fadeOut(int step) = 0;
	/** Scene_setPalette (40F6D0) of the current scene: 1 fade in, 0 black */
	virtual void setPalette(int fade) = 0;
	/** Project_findScene (4104E0) with Scene_reset (40F480) and Scene_makeCurrent (40F590) */
	virtual void enterScene(int sceneId) = 0;

	// forest helpers of the hero
	/** hero_makeWalkQueue (41CAB0), this = the hero; 0 refuses the walk */
	virtual MessageQueue *makeWalkQueue(int x, int y) = 0;
	/** hero_isFacingRight (41C150) */
	virtual bool heroFacesRight() = 0;
	/** forest_clickStick (41CF70) */
	virtual bool clickStick() = 0;
	/** mushroom_findNeighbour (41B470): dir -1 or 1 */
	virtual AniObject *findNeighbourMushroom(int dir) = 0;
	/** camera_computeScroll (41C2C0) */
	virtual int computeScroll(int scroll) = 0;
	/** stone_startFall (41C010): dir -1 or 1 */
	virtual void startStoneFall(int dir) = 0;
	/** goat_makeSpeechQueue (41C710) */
	virtual MessageQueue *makeGoatSpeechQueue(int goatId) = 0;

	// album games
	/** AlbumOrderGame_ctor (4050B0) */
	virtual AlbumOverlay *createAlbumOrder(int index, int picture) = 0;
	/** AlbumPuzzle15_ctor (406220) */
	virtual AlbumOverlay *createAlbumPuzzle15(int piece, int size) = 0;
	/** AlbumPaint_ctor (4074A0) */
	virtual AlbumOverlay *createAlbumPaint(int piece) = 0;
	/** AlbumJigsaw_ctor (408710) */
	virtual AlbumOverlay *createAlbumJigsaw(int piece) = 0;
	/** The kind bits of the album screen (+4 as a word): 8, 16, 32 and 64 by the game */
	virtual void albumSetKind(AlbumOverlay *overlay, int bits) = 0;

	// animation objects
	/** AniObject_gotoMovementEnd (4140C0) */
	virtual void aniGotoMovementEnd(AniObject *ani) = 0;
	/** AniObject_moveToStaticChain (413910) */
	virtual void aniMoveToStaticChain(AniObject *ani, int staticId) = 0;
	/** AniObject_moveToStatic (413820) */
	virtual void aniMoveToStatic(AniObject *ani, int staticId) = 0;
	/** AniObject_setMessageQueue (413A40): a null queue clears */
	virtual void aniSetMessageQueue(AniObject *ani, MessageQueue *queue) = 0;
	/** AniObject_startMovement (413280) */
	virtual void aniStartMovement(AniObject *ani, int movementId, int queueId, int x, int y) = 0;
	/** AniObject_startAnimEx (413640) */
	virtual void aniStartAnimEx(AniObject *ani, int movementId, int queueId, int x, int y) = 0;
	/** AniObject_setStepMotion (413670): the target and the step of the shift of the object */
	virtual void aniSetStepMotion(AniObject *ani, int x, int y, int stepX, int stepY, int flag) = 0;
	/** AniObject_stopMovement (4136B0) */
	virtual void aniStopMovement(AniObject *ani) = 0;
	/** AniObject_stopMovementClearAnimEx (413810) */
	virtual void aniStopMovementClearAnimEx(AniObject *ani) = 0;
	/** AniObject_show2 (413100) */
	virtual void aniShow2(AniObject *ani, int x, int y, int movementId) = 0;
	/** AniObject_hide (413240) */
	virtual void aniHide(AniObject *ani) = 0;
	/** AniObject_update (413AA0) */
	virtual void aniUpdate(AniObject *ani) = 0;
	/** AniObject_setFlags10 (413260) */
	virtual void aniSetFlags10(AniObject *ani, bool on) = 0;
	/** AniObject_unloadMovements (414980) */
	virtual void aniUnloadMovements(AniObject *ani) = 0;
	/** AniObject_getLinkedMovements (414A50): the queue that walks to the static, or none */
	virtual MessageQueue *aniGetLinkedMovements(AniObject *ani, int x, int y, int movement1, int movement2, int staticId) = 0;
	/** Movement_calcTotalOffset (412520): the x that the movement of the object moves in all */
	virtual int aniMovementTotalOffsetX(AniObject *ani, int movementId) = 0;
	/** AniObject_pixelOverlap (4143B0): the pixels of the animation and of the other one touch */
	virtual bool aniPixelOverlap(AniObject *ani, AniObject *other) = 0;
	/** AniObject_pixelOverlapGrid (414540): a cell of the .GRD of ani touches other, cell is it */
	virtual bool aniPixelOverlapGrid(AniObject *ani, AniObject *other, int &cell) = 0;
	/** AniObject_getPivotXY (4141F0): the corner of the current phase */
	virtual Common::Point aniPivotXY(AniObject *ani);
	/** The object has a movement (+28 is set) */
	virtual bool aniHasMovement(AniObject *ani);
	/** Movement_gotoNextFrame (411F60) of the movement of the object: true when it went on */
	virtual bool aniGotoNextFrame(AniObject *ani) = 0;
	/** The message kind (+60) of the current phase of the movement (Movement_getCurrPhase, 4122F0) */
	virtual int aniMovementPhaseKind(AniObject *ani);
	/** The message kind (+60) of the current statics of the object */
	virtual int aniStaticsKind(AniObject *ani);
	/** The frame (+120) of the current movement of the object */
	virtual int aniMovementFrame(AniObject *ani);

	// queues and scenes
	/** MessageQueue_next (40A990) */
	virtual void queueNext(MessageQueue *queue) = 0;
	/** Project_findScene (4104E0) as the current scene, with Scene_setCurrentLib (40F6C0) */
	virtual void selectScene(int sceneId) = 0;
	/** Scene_clearAniMovements (40F560) of the current scene */
	virtual void clearAniMovements() = 0;
	/** Scene_reset (40F480) of the current scene */
	virtual void resetScene() = 0;

	// the files of the game (keys of the configuration)
	/** The stage word that game.yyy kept, 2 when there is none (the key of the configuration) */
	virtual int loadStageWord();
	/** The marker file g17o34.zz7 (a key of the configuration) */
	virtual void createFinishedMarker();

	// czech_a.cpp: the calls into the game for MSG_TEST_DIST, the cursor and the hits
	/** GetCursorPos of the build of 1999: the mouse in the window */
	virtual Common::Point mousePos();
	/** sub_40E020 (40E020): the id of the object under the point of the scene, 0 for none */
	virtual int hitObjectAt(const Common::Point &pos);

	// czech_b.cpp: the calls into the game for the start, the end and the moves
	/** AniObject_moveToStatic (4322F0): the id of the queue it made, 0 without one */
	virtual int aniMoveToStaticQueueId(AniObject *ani, int staticId);
	/** SoundList_releaseAll (439750) of the scene */
	virtual void releaseSounds(Scene *scene) = 0;
	/** Scene_reset (42F490) of the scene with the id, the view of the screen stays as it is */
	virtual void resetSceneKeepView(int sceneId) = 0;
	/** RandomBag_reset (439100): every number is free again */
	virtual void randomBagReset(RandomBag *bag) = 0;

	// czech_c.cpp: the calls into the game for the falls, the clicks and the games
	/** SetCurrentPosition 0 of the buffer of the sound of the kind in the sound list of the scene */
	virtual void soundRewind(Scene *scene, int kind) = 0;
	/** The bit of the game of the album screen (+4 as a word) */
	virtual int albumKind(AlbumOverlay *overlay) = 0;
};

/** The timers of game_start that the dispatcher arms, disarms and reads */
struct Timers {
	TimedCommand *carefull = nullptr;	// 45134C CAREFULL 1013 after 24 loops
	TimedCommand *voronFall = nullptr;	// 451350 VORON 1052 after 4 x 1051
	TimedCommand *stick = nullptr;	// 451360 STICK 1014 after 24 loops
	TimedCommand *bearDefault = nullptr;	// 451364 BEAR DEFAULT 1017 every 54 loops
	TimedCommand *mushroomBeat = nullptr;	// 451368 MUSHROOM BEAT every 12 loops
	TimedCommand *stump24 = nullptr;	// 4513A0 STUMP 1017 every 24 loops
	TimedCommand *basketEnd = nullptr;	// 4513C8 BASKET END_GAME after 7 x 1061
	TimedCommand *bearRelie2 = nullptr;	// 4513CC BEAR 2111 every 48 loops
	TimedCommand *bearRelie = nullptr;	// 451420 BEAR RELIE 2110 after 4 fires
	TimedCommand *wolfBeat = nullptr;	// 451460 WOLF BEAT every 48 loops
	TimedCommand *raven3x1050 = nullptr;	// 451480 3 x 1050 counter
	TimedCommand *stump72 = nullptr;	// 4514B0 STUMP 1017 every 72 loops
	TimedCommand *idle = nullptr;	// 451528 MSG_NOTHING after 340 loops
	TimedCommand *voronEnd = nullptr;	// 4513F8 VORON END_GAME 1008 after 3 x 1050 (the counter is read)
	// the timers that 1999 adds (game_start 42A680): the message 3333 of the hero and 3555
	TimedCommand *msg3333 = nullptr;	// 468B10 3333 after 2 x 1051
	TimedCommand *msg3555 = nullptr;	// 468A98 3555 after 12 loops
};

/** msg_dispatch (41D4E0): the message dispatcher, one method for every handler of the original */
class Dispatcher {
public:
	explicit Dispatcher(DispatcherEnv *env = nullptr);
	~Dispatcher();

	/** The environment gets the calls into the rest of the game; null disconnects it */
	void setEnv(DispatcherEnv *env);
	DispatcherEnv *env() const { return _env; }

	/** Handles a message: true when the kind is known (the original returns 1); ownsMsg deletes it */
	bool handle(Message *msg, bool ownsMsg);

	/** The part and the handler that handle() would run for a kind, without running it */
	bool probeKind(int kind, char &part, const char *&handler);

	Timers &timers() { return _timers; }

	// the rules of the exe of 1999 (czechRules): the dispatcher asks these where the two builds differ
	/** The cursor over an object: the arrow, the hand over a click target, the hit over an enemy */
	enum CursorOver {
		kOverArrow,
		kOverHand,
		kOverHit
	};

	/** dword_4643F8: the solved album games that give the pot (3, the exe of 1999 has 6) */
	int albumGamesNeeded() const;
	/** The basket chapter starts at the stop of the boy beside the basket, not by MSG_HIT */
	bool startsBasketOnStop() const;
	/** The raven makes the boy fall softly after two falls (MSG_BOY_LOOSE_VORON, the timer 468B10) */
	bool softDeathOnRaven() const;
	/** The squirrel call after the pot jump comes from its MSG_STOP_MOVE, not MSG_START_MOVE */
	bool squirrelCallOnStop() const;
	/** The cursor of the object with the id under the mouse (sub_40E020, MSG_TEST_DIST) */
	int handCursorOver(int id) const;
	/** The track that the menu quit queues (cd_queueTrack), -1 for none */
	int quitTrack() const;
	/** The 2004 build ends the walks of the boy at 2550 until the bear is hit and sets the camera */
	void limitWalks();
	/** The counter (+52) of the timer VORON END_GAME (4689E0) */
	int voronEndCounter();

	/** Command_ctor (40A240): a command of the code, the queue that takes it owns it */
	static Command *newCommand(int parent, int kind, int messageNum, int x = 0, int y = 0, int z = 0, int wait = 0);
	/** MessageQueue_setParentIdAll (40AAF0) */
	static void setParentIdAll(MessageQueue *queue, int parentId);
	/** CPtrList_AddTail (43C9AD): the queue runs from the global list of the queues */
	static void registerQueue(MessageQueue *queue);
	/** The id of the movement of the object (+28 then +4), 0 without one */
	static int movementIdOf(const AniObject *ani);
	/** The id of the statics of the object (+32 then +4), 0 without one */
	static int staticsIdOf(const AniObject *ani);
	/** Movement_getCurrPhase (4122F0): the width of its current phase, 0 without one */
	static int phaseWidth(const Movement *movement);
	/** AniObject_getCurrSize (414190): the size of the current phase of the object */
	static Common::Point currSize(const AniObject *ani);

	// state words of the original, the rest of the game reads and writes them too
	Texture *&_hoverObject;	// 44E258 cursor hover object (the door while the cursor is in its rect), drawn by the scene
	Texture *_doorObject;	// 44E25C door.dib object of the cottage scene
	uint16 _heroStopId = 0;	// 44E278 hero stop movement id (24 after the reset)
	uint16 _heroGoId = 0;	// 44E27C hero go movement id (27 after the reset)
	uint16 _heroStateId = 0;	// 44E280 hero state static id: 11 NStop, 31 OStop, 71 Stick, 276 PotGoPlace
	int _albumSolvedMask = 0;	// 44E450 solved bits of the album games (127 = all)
	int _albumResetsPalette = 1;	// dword_44E454 (44E454, CZ 464180) the album screen sets the palette again when it closes
	int _albumSolvedCount = 0;	// 44E870 solved album games, three give the pot
	AniObject *_opponentObject = nullptr;	// 44E87C the opponent of the stage (VORON, STUMP, WOLF)
	int _mushmanLimitX = 1500;	// dword_44E884 (44E884, CZ 4643FC) x border of the mushman walks to the left (1500)
	int _inputEnabled = 1;	// 44E890 the player may act (walk, hit)
	int _walkLeftAllowed = 1;	// 44E894 walking left is allowed
	int _walkRightAllowed = 1;	// 44E898 walking right is allowed
	int _stickLatch = 1;	// 44E89C stick toggle latch, set by a key up
	int _keyReleased = 1;	// dword_44E8A0 (44E8A0) a key was released since the last step, the boy with the pot may turn
	int _cameraFollowOn = 1;	// 44E8A4 camera follows the hero in MSG_TEST_DIST
	int _scrollLeftAllowed = 1;	// dword_44E8A8 (44E8A8, CZ 464418) the -320 scroll at the left edge is allowed
	int _attackDone = 0;	// 44E8AC the raven or wolf attack hurt the boy already
	int _basketSwingReady = 1;	// dword_44E8B4 (44E8B4, CZ 46441C) the basket may start its swing again when a mushroom lands
	int _mushmanAppearStarted = 0;	// dword_44E8B8 (44E8B8, CZ 468B5C) the appear queue of the mushman was started
	int _showFinalSent = 0;	// 44E8BC MSG_SHOW_FINAL posted in the final run
	int _finishedOnce = 0;	// 44E8C0 game finished once
	int _stumpCarefullEnabled = 1;	// dword_44E8C4 (44E8C4, CZ 464420) the boy in state 11 gets MSG_CAREFULL at the start of the stump
	int _ravenGlidePending = 0;	// dword_44E8C8 (44E8C8) the raven dive came from y -100, the shift glides down to the hero
	int _ravenDiveRandom = 0;	// dword_44E8CC (44E8CC, CZ 468B70) the dive height of the raven is chosen at random
	int _stoneMayHitWolf = 1;	// 44E8D0 the stone may still hit the wolf
	int _bearClimbArmed = 0;	// dword_44E8D4 (44E8D4, CZ 468B74) the boy may climb the bear (after the pot was given)
	int _bearClimbWalkStarted = 0;	// dword_44E8D8 (44E8D8, CZ 468B78) the boy was sent to climb the bear: the walk ends with MSG_HIT
	int _potGiven = 0;	// 44E8DC the pot was given to the goats
	int _wolfHitEnabled = 1;	// dword_44E8E0 (44E8E0, CZ 46442C) the wolf takes part in the hit tests (stone, boy, bear)
	int _basketEnding = 0;	// 44E8E4 basket ending selected
	uint16 _chapter = 0;	// 44E8E8 chapter object: 0, 54 STUMP, 115 VORON, 163 BEAR, 188 BASKET, 255 WOLF
	int _finalRun = 0;	// 44E8EC final run after the bear catch
	int _stumpPassed = 0;	// 44E8F0 stage progress: stump and raven passed
	int _bearPassed = 0;	// 44E8F4 stage progress: bear passed
	int _stageBasketDone = 0;	// 44E8F8 stage progress: basket passed
	int _basketStartBlocked = 1;	// dword_44E8FC (44E8FC) the pot put beside the basket does not start the basket (RU build)
	int _stageWolfStarted = 0;	// 44E900 stage progress: wolf stage reached
	int _bearWolfStarted = 0;	// dword_44E904 (44E904, CZ 468BA0) the wolf meeting of the bear started, it is not posted again
	int _ravenSitEnabled = 0;	// dword_44E908 (44E908) never set by the exe: the raven sits when the view crosses x 3110
	int _basketEndArmed = 0;	// dword_44E90C (44E90C) the stop of the basket ends the basket chapter, armed by the pot or the end
	int _bearEncounterStarted = 0;	// dword_44E910 (44E910, CZ 468BAC) the boy reached the bear and the bear chapter started
	int _bearApproachWatch = 0;	// dword_44E914 (44E914, CZ 468BB0) the hero is watched while it comes to the sleeping bear
	int _bearPassAllowed = 0;	// 45D540 (2004) the bear was hit, no walk limit
	int _walkLimited = 0;	// 45D53E (2004) the walks of this message end at 2550
	int _basketApproachWatch = 0;	// dword_44E918 (44E918, CZ 468BB8) the boy walks to the basket, the basket fall starts at x 1875
	int _wolfLeaveWatch = 0;	// dword_44E91C (44E91C, CZ 468BBC) the fallen wolf is watched until it leaves the stage
	int _wolfAttackWatch = 0;	// dword_44E920 (44E920, CZ 468BC0) the hero x decides when the wolf attacks: watched while set
	int _stumpScareCamera = 0;	// dword_44E924 (44E924, CZ 468BC4) the camera scrolls to the stump when the hero comes near it
	int _potPickWatch = 0;	// dword_44E928 (44E928, CZ 468BC8) the boy walks to the pot, it is picked up when it is near
	int _bearGivePotWatch = 0;	// dword_44E92C (44E92C) the boy with the pot walks to the bear, the give pot queue starts at it
	int _cottageEnterWatch = 0;	// dword_44E930 (44E930, CZ 468BD0) the boy walks to the cottage, it is entered at hero x < 150
	int _stickWalkStarted = 0;	// dword_44E934 (44E934) the walk to the stick was ordered, a second click on it is refused
	int _potJumpDone = 0;	// 44E938 the pot jumped into the basket
	int _squirrelCallPending = 0;	// 44E93C a squirrel call is pending
	int _heroLeftOfLookZone = 0;	// dword_44E940 (44E940, CZ 468BE0) the hero was left of the squirrel look zone (x 1600 - 30)
	int _heroRightOfLookZone = 0;	// dword_44E944 (44E944, CZ 468BE4) the hero was right of the squirrel look zone (x 1600 + 30)
	int _goatsClickable = 0;	// 44E948 the goats can be clicked
	int _stoneDirection = 0;	// 44E94C stone fall direction, -1 left, 1 right
	int _stumpRound = 0;	// 44E950 stump round, -1 .. 2
	int _stumpPauseMin = 12;	// 44E954 lower bound of the stump beat pause
	int _stumpPauseMax = 36;	// 44E958 upper bound of the stump beat pause
	int _bearPokes = 0;	// 44E95C pokes of the sleeping bear
	uint16 _bearSleepState = 181;	// 44E960 bear sleep stage queue: 181, 179, 182, 184
	int _carriedMushroom = -1;	// 44E964 index of the mushroom the boy carries
	int _mushroomUsed[4] = { 0, 0, 0, 0 };	// 44E968 mushroom i was thrown by the basket game
	int _mushroomsDropped = 0;	// 44E978 mushrooms dropped or taken
	int _mushroomLeftOfHero = 0;	// dword_44E97C (44E97C, CZ 468C14) a mushroom lies left of the hero until its side is free again
	int _mushroomRightOfHero = 0;	// dword_44E980 (44E980, CZ 468C18) a mushroom lies right of the hero until its side is free again
	uint16 _badMushId = 0;	// 44E984 id of the mushroom of MSG_TEST_BAD_MUSH
	uint16 _stanceGoDefault = 7;	// 44E990 default go movement of the stance
	uint16 _stanceStopDefault = 3;	// 44E994 default stop movement of the stance
	uint16 _stanceStateDefault = 11;	// 44E998 default state of the stance
	AlbumOverlay *_overlayObject = nullptr;	// 44E9E8 the running album game, or none
	int _debugClickBox = 0;	// 44E9EC debug click box switch
	MenuDialog *_menuDialog = nullptr;	// 44EB40 the menu panel, or none
	Common::Point _lastWalkTarget;	// 4510B0 last walk target of the hero
	AlbumOverlay *_overlayDying = nullptr;	// 451348 overlay pointer kept by MSG_INGAME_STOP
	AniObject *_hero = nullptr;	// 451424 the controlled object: BOY 2, BEAR 163 or none
	int _mushroomSide[4] = { -1, -1, -1, -1 };	// dword_451428 (451428, CZ 468A50) side of the mushroom i: 1 left of the hero, 0 right, -1 none
	int _appActive = 0;	// 451660 application is active

	// the state words that only the exe of 1999 has (reset by game_resetState 408F60 unless said)
	int _wolfBeatAllowed = 1;	// 464428 the wolf beats again after the boy stood up, 0 while the boy is hit
	int _basketStartDone = 0;	// 468B98 the basket chapter started at the stop of the second visit
	int _wolfAttackCount = 0;	// 468BFC the attack stops of the wolf that the bear has seen
	int _wolfChasesBear = 0;	// 468BEC four attack stops are done, the wolf chases the bear
	int _afterRealLoss = 0;	// 468B68 a real loss happened in this run of the program, not reset
	int _potCarrierRight = 0;	// 468BB4 the pot carrier clicked the bear from its left side
	uint16 _clickedGoat = 0;	// 468C24 the goat that was clicked, the others hide after the game

	// the points of the forest (static_initPt*)
	Common::Point _pt2730_380 = Common::Point(2730, 380);	// 451358 wolf and bear stage landmark
	Common::Point _pt1875_380 = Common::Point(1875, 380);	// 451370 basket landmark
	Common::Point _pt2320_380 = Common::Point(2320, 380);	// 451398 bear ride landmark
	Common::Point _pt0_400 = Common::Point(0, 400);	// 4513A8 forest wrap right
	Common::Point _pt30_0 = Common::Point(30, 0);	// 4513D0 step after the stone drop and the stick hit
	Common::Point _ptm130_20 = Common::Point(-130, 20);	// 451400 hero ahead left
	Common::Point _pt1890_290 = Common::Point(1890, 290);	// 451410 mushroom fall bad position
	Common::Point _pt130_20 = Common::Point(130, 20);	// 451418 hero ahead right
	Common::Point _pt600_380 = Common::Point(600, 380);	// 451458 wolf start
	Common::Point _pt3315_374 = Common::Point(3315, 374);	// 451468 ride walk y
	Common::Point _pt0_388 = Common::Point(0, 388);	// 451470 forest wrap left
	Common::Point _ptm50_20 = Common::Point(-50, 20);	// 451478 stick ahead left
	Common::Point _ptm113_33 = Common::Point(-113, 33);	// 451488 stone fly offset
	Common::Point _pt133_244 = Common::Point(133, 244);	// 451490 mushroom 1 offset in the basket
	Common::Point _pt157_244 = Common::Point(157, 244);	// 451498 mushroom 2 offset in the basket
	Common::Point _ptm80_m2 = Common::Point(-80, -2);	// 4514A0 mushroom fly offset
	Common::Point _pt3315_402 = Common::Point(3315, 402);	// 4514A8 ride walk y end
	Common::Point _pt3650_380 = Common::Point(3650, 380);	// 4514B8 raven spot
	Common::Point _pt260_20 = Common::Point(260, 20);	// 4514D0 bear ahead right
	Common::Point _pt50_20 = Common::Point(50, 20);	// 4514D8 stick ahead right
	Common::Point _pt1615_42 = Common::Point(1615, 42);	// 4514F0 mushroom base in the basket
	Common::Point _pt0_1 = Common::Point(0, 1);	// 4514F8 ride walk step

	// the rectangles and lists
	Common::List<Common::Rect> _rectListA;	// 4513D8 no idle rects, PtInRect
	Common::List<Common::Rect> _rectListB;	// 451378 rects of the bear stage
	Common::Rect _rectCottageDoor = Common::Rect(211, 67, 245, 200);	// 4514E0 door of the cottage
	Common::List<AniObject *> _followList;	// 451438 objects the camera follows
	RandomBag *_randomBag7 = nullptr;	// 451484 RandomBag of 7

	/** The tables of the data segment */
	static const uint16 kStoneTargets[4];	// 44E988 objects the stone can hit
	static const uint16 kMushroomIds[4];	// 44E9A0 MUSH1 .. MUSH4
	static const uint16 kTakeMushIds[4];	// 44E9A8 TakeMush1 .. 4
	static const uint16 kTakeMushIdsRight[4];	// 44E9B0 rTakeMush1 .. 4
	static const uint16 kThrowMushIds[4];	// 44E9B8 ThrowMush1 .. 4
	static const uint16 kThrowMushIdsRight[4];	// 44E9C0 rThrowMush1 .. 4
	static const uint16 kBoyWithMushIds[4];	// 44E9C8 BoyWithMush1 .. 4
	static const uint16 kMushShowQueues[4];	// 44E9D0 MUSH_1 .. 4_SHOW queues
	static const uint16 kGoatIds[7];	// 44E9D8 GOAT1 .. GOAT7
	static const int kMushroomXOffsets[4];	// 447550 take position beside the mushroom

private:
	typedef void (Dispatcher::*Handler)(Message *msg);

	DispatcherEnv *_env;
	Timers _timers;
	/** The click in scene coordinates (v879): the message position plus the top left of the view */
	Common::Point _click;
	/** The probe of the self test: handle() names the handler and does not run it */
	bool _probing = false;
	char _probedPart = 0;
	const char *_probedHandler = nullptr;

	// routing (the kind chain of the original)
	bool partA(Message *msg);	// dispatch_a.cpp: kinds up to 998
	bool partB(Message *msg);	// dispatch_b.cpp: kinds 999 to 1026
	bool partC(Message *msg);	// dispatch_c.cpp: kinds from 1027
	bool partCzech(Message *msg);	// dispatcher.cpp: the kinds that only the exe of 1999 handles
	bool run(Handler handler, const char *name, Message *msg);
	void epilogueMenu(Message *msg);	// dispatch_c.cpp: the menu is open

	// helpers of the patterns of the original
	Scene *scene() const;
	Common::Rect viewport() const;
	/** A message to the dispatcher itself, handled at once and deleted */
	void post(int parent, int kind, int x = 0, int y = 0, int z = 0);
	/** The same with a message the caller keeps (the original does not delete it) */
	void postKept(int parent, int kind, int x = 0, int y = 0, int z = 0);
	/** The tail LABEL_1038, LABEL_1635 and LABEL_2358: a prepared message is dispatched and deleted */
	void sendOwned(Message *msg);
	/** A copy of the scene queue with the same Command objects (MessageQueue_copyCtor, 40A700) */
	MessageQueue *copyQueue(int id);
	/** The queue of the scene itself (Scene_getQueueById, 4104A0) */
	MessageQueue *queueById(int id) const;
	/** A Command that sends the message kind to the parent, at the end of the queue */
	void cmdMsg(MessageQueue *queue, int parent, int kind);
	/** The same command before the position pos (MessageQueue_addCommand, 40AA60) */
	void addCmdMsg(MessageQueue *queue, int pos, int parent, int kind);
	/** MessageQueue_addCommand (40AA60): a command without a parent takes the one of its neighbour */
	void addCommand(MessageQueue *queue, int pos, Command *command);
	/** The three words of the stance of the hero */
	void heroPose(int state, int stop, int go);
	/** The tail LABEL_2342: the object takes the queue */
	void setQueueTail(AniObject *ani, MessageQueue *queue);
	/** Scene_getAniObjectById (410460) */
	AniObject *objectById(int id) const;
	/** mushroom_indexOfId (41B410): 0 to 3 for the ids of the mushrooms, -1 otherwise */
	static int mushroomIndexOfId(int id);
	/** motion_reachedX (4020F0): the x of a walking object is within half a step of the target */
	static bool reachedX(int x, int target, int step);
	/** RectList_containsPoint (42D4A0): PtInRect over the rects */
	static bool containsPoint(const Common::List<Common::Rect> &list, const Common::Point &pos);
	/** MenuPanel_scalarDeletingDtor (42D5E0): the menu goes */
	void closeMenu();

	// dispatch_a.cpp: kinds up to 998 and MSG_TEST_DIST
	void onVoronBoyDist(Message *msg);	// 138 MSG_VORON_BOY_DIST
	void onTestHitBoy(Message *msg);	// 79 MSG_TEST_HIT_BOY
	void onStopShift(Message *msg);	// 183 MSG_STOP_SHIFT
	void onVoronShift(Message *msg);	// 171 MSG_VORON_SHIFT
	void onBasketFalling(Message *msg);	// 204 MSG_BASKET_FALLING
	void onBasketHits(Message *msg);	// 205 MSG_BASKET_HITS
	void onTestDist(Message *msg);	// 214 MSG_TEST_DIST
	void testDistCameraScroll();	// block A of MSG_TEST_DIST
	void testDistCarefulZone();	// block B of MSG_TEST_DIST
	void testDistForestDrift();	// block C of MSG_TEST_DIST
	void testDistBackLayerFlag();	// block D of MSG_TEST_DIST
	bool testDistStump();	// block E of MSG_TEST_DIST
	bool testDistVoron();	// block F of MSG_TEST_DIST
	bool testDistStartTriggers();	// block G of MSG_TEST_DIST
	bool testDistBearApproach();	// block H of MSG_TEST_DIST
	bool testDistBearHero();	// block I of MSG_TEST_DIST
	bool testDistWolfApproachBoy();	// block J of MSG_TEST_DIST
	void testDistSquirrelLookAndBasketWall();	// block K of MSG_TEST_DIST
	void testDistFinalRun();	// block L of MSG_TEST_DIST
	void testDistMushman();	// block M of MSG_TEST_DIST
	void testDistCottageEnter();	// block N of MSG_TEST_DIST
	void testDistBearWatch();	// block O of MSG_TEST_DIST
	void testDistBasketWatch();	// block P of MSG_TEST_DIST
	void testDistWolfChase();	// block Q of MSG_TEST_DIST
	void testDistWolfAttackWatch();	// block R of MSG_TEST_DIST
	void testDistPotPickWatch();	// block S of MSG_TEST_DIST
	void testDistBearGivePot();	// block T of MSG_TEST_DIST
	void testDistStumpScareCamera();	// block U of MSG_TEST_DIST
	void onShowPot(Message *msg);	// 311 MSG_SHOW_POT
	void onBoyScared(Message *msg);	// 282 MSG_BOY_SCARED
	void onBoyHide(Message *msg);	// 330 MSG_BOY_HIDE
	void onHidePot(Message *msg);	// 312 MSG_HIDE_POT
	void onShowSquirrel(Message *msg);	// 332 MSG_SHOW_SQUIRREL
	void onDropStone(Message *msg);	// 429 MSG_DROP_STONE
	void onNegativeShift(Message *msg);	// 463 MSG_NEGATIVE_SHIFT
	void onStumpScares(Message *msg);	// 456 MSG_STUMP_SCARES
	void onHideMush(Message *msg);	// 499 MSG_HIDE_MUSH
	void onMushroomShow(Message *msg);	// 489 MSG_MUSHROOM_SHOW
	void onTestMushHere(Message *msg);	// 523 MSG_TEST_MUSH_HERE
	void onTestBadMush(Message *msg);	// 561 MSG_TEST_BAD_MUSH
	void onHideSwingMush(Message *msg);	// 608 MSG_HIDE_SWING_MUSH
	void onStoneFalling(Message *msg);	// 616 MSG_STONE_FALLING
	void onWolfScaresBoy(Message *msg);	// 764 MSG_WOLF_SCARES_BOY
	void onMushmanShow(Message *msg);	// 695 MSG_MUSHMAN_SHOW
	void onStopNow(Message *msg);	// 998 MSG_STOP_NOW
	void onBoyChooseCryBear(Message *msg);	// 827 MSGWAV_BOY_CHOOSE_CRY_BEAR

	// czech_a.cpp: the helpers of the exe of 1999 for MSG_TEST_DIST, the cursor, the hits and the wolf
	void testDistCursor();	// MSG_TEST_DIST: the cursor over the objects and the door (40F02A)
	void testDistVoronGone();	// MSG_TEST_DIST: the raven left the screen at the left (41050A)
	void testDistSquirrelLook();	// MSG_TEST_DIST: the squirrels look at the boy (41D4FE)
	void testDistBasketWallCzech();	// MSG_TEST_DIST: the wall of the basket after the chain (4112B7)
	void testDistPotCarrierRight();	// MSG_TEST_DIST: the pot carrier is far left of the bear (41442D)
	Common::Rect _rectStick = Common::Rect(211, 230, 269, 352);	// 468A20 the stick spot of the forest

	// dispatch_b.cpp: kinds 999 to 1026, the chapter machine
	void onChangePouse(Message *msg);	// 1026 MSG_CHANGE_POUSE
	void onNothing(Message *msg);	// 1001 MSG_NOTHING
	void onCarefull(Message *msg);	// 1002 MSG_CAREFULL
	void onMouse(Message *msg);	// 1003 MSG_MOUSE
	void onStartGame(Message *msg);	// 1004 MSG_START_GAME
	void onEndStart(Message *msg);	// 1006 MSG_END_START
	void onHit(Message *msg);	// 1007 MSG_HIT
	void onEndGame(Message *msg);	// 1008 MSG_END_GAME
	void onBeat(Message *msg);	// 1009 MSG_BEAT
	void onEndEndGame(Message *msg);	// 1010 MSG_END_END_GAME
	void onStartMove(Message *msg);	// 1011 MSG_START_MOVE
	void onStopMove(Message *msg);	// 1012 MSG_STOP_MOVE
	void onLongTimeCarefull(Message *msg);	// 1013 MSG_LONG_TIME_CAREFULL
	void onLongTimeStick(Message *msg);	// 1014 MSG_LONG_TIME_STICK
	void onDefault(Message *msg);	// 1017 MSG_DEFAULT
	void onLeft(Message *msg);	// 1018 MSG_LEFT
	void onRight(Message *msg);	// 1019 MSG_RIGHT
	void onLeftEnd(Message *msg);	// 1020 1021 MSG_LEFT_END

	// helpers of dispatch_b.cpp
	void startGameWolf();
	void endGameVoron();
	void endGameStump(Message *msg);
	void endGameWolf(Message *msg);
	void beatVoron();
	void beatStump(Message *msg);
	void beatMushroom();
	void beatGoats();
	void beatWolf(Message *msg);
	void stopMoveHero(int z);
	void stopMoveBasket();
	void hitHero(Message *msg);
	void hitTakePot(AniObject *hero, MessageQueue *&queue);
	void hitPutPot(AniObject *hero, MessageQueue *&queue);
	void hitMushroom();
	void takeMushroom(AniObject *hero, int dir);
	void hitMushroomObject(int mushId);
	void hitBasket();
	void hitBear(Message *msg);
	/** The animation object of the id takes the queue (a missing object drops it) */
	void queueToObject(int id, MessageQueue *queue);

	// czech_b.cpp: the helpers of the exe of 1999 for the start, the end, the moves and the basket
	/** AniObject_moveToStatic (4322F0): the exe of 1999 drops the empty queue 3333 */
	void moveToStaticChecked(AniObject *ani, int staticId);
	/** MSG_MOUSE: the boy with the pot walks by key steps; true when the click is done */
	bool mouseKeyStep(Message *msg);
	/** MSG_MOUSE: a click left of the hero is refused while the basket moves */
	bool mouseBasketGate(Message *msg);
	/** MSG_START_GAME of the basket at the second visit of the exe of 1999 */
	void startGameBasketAgain();
	/** MSG_START_GAME of the wolf of the exe of 1999 */
	void startGameWolfCzech();
	/** MSG_START_GAME of the goats of the exe of 1999 */
	void startGameGoatCzech();
	/** MSG_STOP_MOVE of the hero: the basket starts when the boy stops beside it */
	void stopMoveStartBasket(AniObject *hero);
	/** MSG_END_GAME of the wolf with the bear of the exe of 1999 */
	MessageQueue *endGameWolfBear(Message *msg);
	/** MSG_END_GAME of the goats of the exe of 1999 */
	void endGameGoatCzech();
	/** MSG_STOP_MOVE of the basket, the exe of 1999 */
	void stopMoveBasketCzech();
	/** MSG_STOP_MOVE of the squirrel, the exe of 1999 */
	void stopMoveSquirrelCzech();

	// dispatch_c.cpp: kinds from 1027, the mouse and the menu
	/** The pose change of the hero: moveToStaticChain(chain), then moveToStatic(target) */
	void heroToStatic(int chain, int target);
	void testHitStoneTargets();	// block A of MSG_TEST_HIT
	void testHitRaven(int parent);	// block B of MSG_TEST_HIT
	void testHitWolf(int parent);	// block C of MSG_TEST_HIT
	void wolfTouchesHero();	// block C of MSG_TEST_HIT: the wolf itself moves
	bool testHitBearStump();	// block D of MSG_TEST_HIT
	void testHitMushroom(int parent);	// block E of MSG_TEST_HIT
	void testHitMushroomCaught(int parent, AniObject *basket, AniObject *mushroom);	// block E: the opening
	void clickBear();	// MSG_CLICK_OBJECT: BEAR
	void clickMushroom(int parent);	// MSG_CLICK_OBJECT: MUSH1 to MUSH4, MUSHROOM
	void clickPot();	// MSG_CLICK_OBJECT: POT
	void clickGoat(int parent);	// MSG_CLICK_OBJECT: the goats
	void clickHole();	// MSG_CLICK_OBJECT: G_HOLE
	void clickMushman();	// MSG_CLICK_OBJECT: MUSHMAN
	void clickHoney();	// MSG_CLICK_OBJECT: HONEY

	// czech_c.cpp: the helpers of the exe of 1999 for the falls, the clicks, the restart and the games
	void markSolvedGame(int kind);	// MSG_INGAME_STOP: the game of the kind is not drawn again
	void startRandomGoat();	// MSG_GETOUT_COTTAGE: a goat that is not solved yet starts its game
	void hideOtherGoats();	// MSG_HIDE_GOATS: every goat but the clicked one
	void clickBearWithPot();	// MSG_CLICK_OBJECT: the bear is clicked by the boy with the pot
	void restartAfterLoss(Message *msg);	// MSG_RESTART_GAME_TOTAL
	void onBoyFallStump(Message *msg);	// 1034 MSG_BOY_FALL_STUMP
	void onAddShadow(Message *msg);	// 1035 MSG_ADD_SHADOW
	void onTestHit(Message *msg);	// 1040 MSG_TEST_HIT
	void onReact(Message *msg);	// 1090 MSG_REACT
	void onVoronAttack(Message *msg);	// 1049 MSG_VORON_ATTACK
	void onVoronFall(Message *msg);	// 1050 MSG_VORON_FALL
	void onBoyFall(Message *msg);	// 1051 MSG_BOY_FALL
	void onBoyLoose(Message *msg);	// 1052 MSG_BOY_LOOSE
	void onBasketStartFall(Message *msg);	// 1060 MSG_BASKET_START_FALL
	void onBoyZ(Message *msg);	// 1063 MSG_BOY_Z
	void onWolfFall(Message *msg);	// 1065 MSG_WOLF_FALL
	void onEndPot(Message *msg);	// 1068 MSG_END_POT
	void onEndClimb(Message *msg);	// 1069 MSG_END_CLIMB
	void onIngameStartConstruct(Message *msg);	// 1070 MSG_INGAME_START_CONSTRUCT
	void onIngameStart15(Message *msg);	// 1071 MSG_INGAME_START_15
	void onIngameStartPaint(Message *msg);	// 1072 MSG_INGAME_START_PAINT
	void onIngameStartPuzzle(Message *msg);	// 1073 MSG_INGAME_START_PUZZLE
	void onIngameStop(Message *msg);	// 1079 MSG_INGAME_STOP
	void onIngameFinish(Message *msg);	// 1080 MSG_INGAME_FINISH
	void onCdTrack3(Message *msg);	// 1112 -
	void onBearChooseHrr(Message *msg);	// 1107 MSG_BEAR_CHOOSE_HRR
	void onGotoPot(Message *msg);	// 2020 MSG_GOTO_POT
	void onGotoWolf(Message *msg);	// 2021 MSG_GOTO_WOLF
	void onGotoBear(Message *msg);	// 2022 MSG_GOTO_BEAR
	void onGotoBasket(Message *msg);	// 2023 MSG_GOTO_BASKET
	void onGotoGivePot(Message *msg);	// 2024 MSG_GOTO_GIVE_POT
	void onGotoBearWolf(Message *msg);	// 2025 MSG_GOTO_BEAR_WOLF
	void onGotoBearStump(Message *msg);	// 2026 MSG_GOTO_BEAR_STUMP
	void onGotoMushman(Message *msg);	// 2027 MSG_GOTO_MUSHMAN
	void onGotoEndBasket(Message *msg);	// 2028 MSG_GOTO_END_BASKET
	void onGotoEndWolf(Message *msg);	// 2029 MSG_GOTO_END_WOLF
	void onMushBadGood(Message *msg);	// 2101 2102 MSG_MUSH_BAD
	void onRelie(Message *msg);	// 2110 MSG_RELIE
	void onMushUnused(Message *msg);	// 2104 MSG_UNUSED
	void onMushUnusedSide(Message *msg);	// 2105 MSG_UNUSED_SIDE
	void onGetoutCottage(Message *msg);	// 2900 MSG_GETOUT_COTTAGE
	void onSqCall(Message *msg);	// 2910 MSG_SQ_CALL
	void onShowFinal(Message *msg);	// 2987 MSG_SHOW_FINAL
	void onHideGoats(Message *msg);	// 2999 MSG_HIDE_GOATS
	void onShowIngameEnd(Message *msg);	// 3100 MSG_SHOW_INGAME_END
	void onRestartRelie(Message *msg);	// 2111 MSG_RESTART_RELIE
	void onChangeState(Message *msg);	// 2880 MSG_CHANGE_STATE
	void onRestartGameTotal(Message *msg);	// 2010 MSG_RESTART_GAME_TOTAL
	void onMouseMove(Message *msg);	// 2000 MSG_MOUSE_MOVE
	void onMouseUp(Message *msg);	// 2001 MSG_MOUSE_UP
	void onClickObject(Message *msg);	// 2002 MSG_CLICK_OBJECT
	void onChangeStick(Message *msg);	// 2003 MSG_CHANGE_STICK

	// the kinds that only the exe of 1999 handles (partCzech)
	void onSetZ300(Message *msg);	// 1121 MSG_SET_Z_300
	void onTryRight(Message *msg);	// 3335 MSG_TRY_RIGHT
	void onEnterCottage(Message *msg);	// 3444 MSG_ENTER_COTTAGE
	void onCheckNow(Message *msg);	// 3555 MSG_CHECK_NOW
	void onStopBasket(Message *msg);	// 3334 MSG_STOP_BASKET
	void onBoyLooseVoron(Message *msg);	// 3333 MSG_BOY_LOOSE_VORON
};

/** The self test of the routing: every kind of the original reaches its handler, others do not */
bool selfTestDispatch();

/** The self test of the handlers of dispatch_a.cpp (kinds up to 998 and MSG_TEST_DIST) */
bool selfTestDispatchA();

/** The self test of the handlers of the kinds 999 to 1026 */
bool selfTestDispatchB();

/** The self test of the handlers of the kinds from 1027: the calls into the game are recorded */
bool selfTestDispatchC();

/** The self tests of the exe of 1999 (the game data of that build): the handlers of three parts */
bool selfTestCzechA();
bool selfTestCzechB();
bool selfTestCzechC();

} // End of namespace Mdream

} // End of namespace NGI

#endif

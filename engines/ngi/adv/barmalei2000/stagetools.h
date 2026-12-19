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

#ifndef NGI_BARMALEI2000_STAGETOOLS_H
#define NGI_BARMALEI2000_STAGETOOLS_H

#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/* One call for what the original writes as Message_ctor + handler, queue and Parrot_* calls */

/** The saved variables of the helpers (Game_saveVariables 456FF0, Game_loadVariables 457530) */
struct StageVars {
	/** word_4E2EF4: the line the next gift speaks, 8014 to 8017 */
	uint16 _giftLine = 8014;
	/** flowerState (4E2EEC) and boyBusyFlag (4F0DEC) */
	int _flowerState = 1;
	bool _boyBusy = false;
	/** dword_4F0DB8: the house stages play the music of the scene 135 and not that of 568 */
	int _houseVariant = 0;
	/** dword_4F0D78, dword_4F0D7C: where the parrot stands when the stage is left, -1 with the hero */
	int _parrotX = -1;
	int _parrotY = -1;
	/** dword_4F0DF8: the hero and the parrot have crossed the right edge of the jungle */
	bool _jungleLeft = false;
	/** dword_4F0D80, dword_4F0D84: where the key of the stage 1 fell, -1 before it fell */
	int _keyX = -1;
	int _keyY = -1;
	/** dword_4F0DFC: the cutscene of the scene 2917 played inside the stage 1 */
	bool _cutsceneSeen = false;
	/** dword_4F0DE4, dword_4F0DE8: the state of the axe and of the knife of the scene 2917 */
	int _axeState = 0;
	int _knifeState = 0;
	/** dword_4EF720, dword_4EF71C, dword_4E1924: the idle parrot's messages, count, chance 1 in n */
	const uint16 *_ambientIds = nullptr;
	int _ambientCount = 0;
	int _ambientChance = 90;
	/** firstWalkDone (4F0E40): the first click of a walk in the stage 12 has been made */
	bool _firstWalkDone = false;
	/** dword_4F0E68: the music of the right stages is the one of the scene 3106 */
	bool _rightMusicFlag = false;
	/** helperHintEnabled (4E2EF0) */
	bool _helperHint = true;
	/** bucketSeen (4F0DBC): the bucket of the stage 11 has been looked at */
	bool _bucketSeen = false;
	/** wellRopeUsed (4F0DC4): the boy has used the rope in the well */
	bool _wellRopeUsed = false;
	/** leftToWays1 (4F0DC0): the hero came out of the well to the ways */
	bool _leftToWays1 = false;
	/** dogChained (4F0DF0): the dog of the ways is on its chain */
	bool _dogChained = false;
	/** elefReleased (4F0DC8): the elephant has been let go, robberOut (4F0DD4): the robber is out */
	bool _elefReleased = false;
	bool _robberOut = false;
	/** bridgeEntered (4F0E18): the bridge scene has been played inside the stage 12 */
	bool _bridgeEntered = false;
	/** helperHintShown (4F0E50): the stage 12 has taken the hero to the scene 3331 once */
	bool _helperHintShown = false;
	/** dword_4F0DDC: the parrot says the lines of the middle set */
	bool _parrotMiddleSet = false;
	/** wayVisited (4F0E38): the stage 15 has been entered once from the right */
	bool _wayVisited = false;
	/** flowerTriggered (4F0E4C): the flower of the stage 15 has been shown */
	bool _flowerTriggered = false;
	/** flowerPictureDropped (4F0DD0): the picture of the flower lies on the ground */
	bool _flowerPictureDropped = false;
	/** itemPictureDropped (4F0DCC): the picture of the item of the stage 14 lies on the ground */
	bool _itemPictureDropped = false;
	/** dogReleased (4E2EE8): the dog has been let go */
	bool _dogReleased = true;
	/** dword_4F0D48: the timer of the animation 1163 that startHelperTimer makes */
	TimedCommand *_helperTimer = nullptr;
};

/** The variables above, one set for the running game */
StageVars &stageVars();

/** Scene_getAniById (4771F0) of the scene that runs; none for an id it does not have */
AniObject *aniOf(Game &game, int id, int copy = 0);
/** The animation of the scene that runs; without one, that of the library scene 429 joins first */
AniObject *aniOrLibrary(Game &game, int id);
/** A copy of a queue of the library scene 429 (MessageQueue_ctorCopy); deep copies the commands */
MessageQueue *libraryQueue(Game &game, int queueId, bool deep = false);
/** The command at the index of the queue goes to the place; nothing for a queue without it */
void setCommandPos(MessageQueue *queue, int index, int x, int y);
/** The z of the command (the number that the command carries) */
void setCommandZ(MessageQueue *queue, int index, int z);
/** The x of the command, the y of the command, and a step of its y */
void setCommandX(MessageQueue *queue, int index, int x);
void setCommandY(MessageQueue *queue, int index, int y);
void addCommandY(MessageQueue *queue, int index, int dy);
/** The param of the command (+36 of the command) */
void setCommandParam(MessageQueue *queue, int index, int param);
/** MessageQueue_setObjectCopyForId (46E0B0): every command is for the object */
void setQueueObject(MessageQueue *queue, int id, int copy);
/** The message number of the command (+52 of the command) */
void setCommandNumber(MessageQueue *queue, int index, int number);
/** The hero takes the statics and the movements of the animation 731 of the scene 702 */
void borrowTripMovements(Game &game);
/** ExCommand_ctor and the append at the end of the queue (sub_4A331B on the commands of a queue) */
void appendCommand(MessageQueue *queue, int parentId, int kind, int number, int x, int y, int z, int wait);
/** The message goes to globalMessageHandler (47D240) and is deleted after it */
void sendGlobal(Game &game, int parentId, int kind, int x = 0, int y = 0, int z = 0);

/** Hero_isFacingRight (455590) */
bool heroFacesRight(Game &game);
/** The id of the picture of the held item (Inventory_getHeld), 0 without one */
int heldItemId(Game &game);

/** Scene_exitDirection (455450): 1 past the left edge, 2 past the right edge, else 0 */
int exitDirection(Game &game);
/** Cursor_forHeldItem (456ED0): the hand with an item held, else the pointer (a CursorKind) */
int heldItemCursor(Game &game);
/** Scene_chooseEdgeCursor (428B80): the CursorKind at (x, y): inventory, edge arrow or pointer */
int edgeCursor(Game &game, int x, int y);

/** Hero_useHeldItem (455600): the held item (picture id) plays its library queue on the hero */
void useHeldItem(Game &game, int heldId);
/** Inventory_clickItemSlot7 (456120): a click on the picture 2914 of the status scene, then drop */
void clickItemSlot7(Game &game);
/** Stage_parrotPickup (456210): the animation 4310 takes the item 5 from the animation 2018 */
void parrotPickup(Game &game);
/** Stage_parrotItemQueue (456950): the queue 4312 (4313: second) plays when 2018 stands at 77 */
void parrotItemQueue(Game &game, bool second);
/** Stage_boyMovementEnd (4563C0): the end of a movement of the hero starts what follows it */
void boyMovementEnd(Game &game);
/** Stage_spawnHelperAni (4567F0): the library queue runs for the ani at the hero + dx, dy */
void spawnHelperAni(Game &game, int aniId, int queueId, int dx, int dy);

/** Music_recreateNotifyEvent (42C7A0): the music gets the notification positions of the intro */
void recreateNotifyEvent(Game &game);
/** ParIntro_tick (42C880): the animation of the intro moves on when the music has passed a beat */
void parIntroTick(Game &game, int aniId);
/** ParIntro_clearEvent (42C960): the notification is forgotten */
void clearNotifyEvent();
/** movieOrSoundObj: the unload of a stage releases the notify object of the music (not hEvent) */
void releaseNotifyObject();
/** movieOrSoundObj and hEvent are set */
bool hasNotifyObject();
bool hasNotifyEvent();

/** Parrot_randomIdleMessage (42F580): now and then one of the ambient messages goes out */
void playAmbientMessage(Game &game);
/** dword_4EF720, dword_4EF71C: the ambient messages of the stage (none: count 0) */
void setAmbientMessages(const uint16 *ids, int count);
/** Stage_loadScenes (43A4B0) before the code of a stage: dword_4E1924 = 90, dword_4EF71C = 0 */
void resetAmbientMessages();

/** Scene_initStaticANIObjects (46A1F0): the pixels of all movements are read (switch -m) */
void initStaticAnis(Scene *scene);
/** Fa_addAnisToScene (47C460): the animations that the .FA file names join the scene */
void addFaAnis(Game &game, const Fa *fa);
/** Fa_removeAnisFromScene (47C4D0): the animations that the .FA file added leave the scene again */
void removeFaAnis(Game &game, const Fa *fa);
/** The first .FA file of the scene that runs (the faList of the original), none without one */
const Fa *sceneFa(Game &game);

/** Scene2917_setupScene (406E40): the queues and pictures of the scene 2917 by the inventory */
void setupScene2917(Game &game);
/** StatusBar_placeSceneItem (401C60): the picture of an item shows at x, y until the hero has it */
void placeSceneItem(Game &game, int item, int z, int x, int y, int copy);
/** Parrot_chooseSpeechSet (42F500): the lines of the part of the game the parrot says */
void chooseSpeechSet(Game &game);
/** Stage_placeAni2258 (456D40): the flower joins the scene by the animation 1164 */
void placeFlower(Game &game);
/** Stage_boyAtAni2258 (456BE0): the hero at the flower plays the queue for its side */
void boyAtFlower(Game &game);
/** Stage_walkToAni2258 (456A30): the hero walks to the flower, then the message 2004 of it */
void walkToFlower(Game &game, int commandY);
/** Music_startHouse (402D20): the music of the house stages (568, 135, 183) */
void startHouseMusic(Game &game);
/** Stage_startHelperTimer (455140): with the flag 4 the animation 1163 and its timer start */
void startHelperTimer(Game &game);
/** Stage_randomBird (4552C0): now and then a bird flies in from the left or the right */
void randomBird(Game &game);
/** Scene3331_enter (427580): the scene 3331 runs, the queue 4428 ends with the message 130 */
void enterWays(Game &game, int number);
/** Music_idLeftStages (402970): the id of the music of the stages on the left of the jungle */
int leftStagesMusicId(Game &game);
/** Music_idRightStages (4029F0): the id of the music of the stages on the right */
int rightStagesMusicId(Game &game);
/** Music_startLeftStages (402AD0), Music_startRightStages (402BB0): the music of the stage */
void startLeftStagesMusic(Game &game);
void startRightStagesMusic(Game &game);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif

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

/*
 * What the original writes as
 *   Message_ctor + stageHandler(message)       -> postMessage(game, parent, kind, x, y, z)
 *                                                 (scenetools.h)
 *   Message_ctor + globalMessageHandler(m, 1)  -> sendGlobal(game, parent, kind, x, y, z)
 *   ExCommand_ctor + MessageQueue_addCommand   -> queue->addCommandToEnd(new Command(...))
 *   MessageQueue_getCommandByIndex(n)->x, y    -> setCommandPos(queue, n, x, y)
 *   Project_getSceneById(429) + Scene_findMessageQueue + MessageQueue_ctorCopy
 *                                              -> libraryQueue(game, queueId, deep)
 *   Scene_getAniById(currentScene, id, copy)   -> aniOf(game, id, copy)
 *   Scene_hitTest, Scene_clickHit              -> game._scene->hitTest, clickHit (the click posts
 *                                                 its message 2103 to the handler itself)
 *   ScrollList_shift (428F00, as in New Barmalei) -> shiftObjects(list, dx, dy) (barmalei/scene.h)
 *   Hero_isFacingRight (455590)                -> heroFacesRight(game)
 *   Cursor_setWait (456F20), Scene_end (43E3B0) -> game.setWaitCursor(), game.sceneEnd()
 *   InterfaceMenu_dtor + delete                -> game.dropMenu()
 *   Hero_borrowMovements (43BF10, no source)   -> game._borrow.borrowMovements
 *   sub_401370, sub_40146F, sub_4011BD, sub_401041 (thunks of the parrot setters 42EF50, 42EF70,
 *   42EF90, 42F330)                            -> game._parrot.setRightEdgeFree, setLeftEdgeFree,
 *                                                 setFollowDistance, setAltPose
 *   Parrot_setSpeechFlags (42F290)             -> game._parrot.setFallStep
 *   Parrot_setFlightHeight (42F2D0)            -> game._parrot.setTopLimit
 */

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

/** Parrot_randomIdleMessage (42F580): now and then one of the ambient messages goes out */
void playAmbientMessage(Game &game);
/** dword_4EF720, dword_4EF71C: the ambient messages of the stage (none: count 0) */
void setAmbientMessages(const uint16 *ids, int count);
/** Stage_loadScenes (43A4B0) before the code of a stage: dword_4E1924 = 90, dword_4EF71C = 0 */
void resetAmbientMessages();

/** Fa_addAnisToScene (47C460): the animations that the .FA file names join the scene */
void addFaAnis(Game &game, const Fa *fa);
/** Fa_removeAnisFromScene (47C4D0): the animations that the .FA file added leave the scene again */
void removeFaAnis(Game &game, const Fa *fa);
/** The first .FA file of the scene that runs (the faList of the original), none without one */
const Fa *sceneFa(Game &game);

/** Scene2917_setupScene (406E40): the queues and pictures of the scene 2917 by the inventory */
void setupScene2917(Game &game);
/** Music_startHouse (402D20): the music of the house stages (568, 135, 183) */
void startHouseMusic(Game &game);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif

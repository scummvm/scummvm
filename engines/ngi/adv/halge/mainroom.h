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

#ifndef NGI_HALGE_MAINROOM_H
#define NGI_HALGE_MAINROOM_H

#include "ngi/adv/halge/game.h"

namespace NGI {

namespace Halge {

/** An animal that walks in the rooms: its runs and its target (room object +20, +60, +100) */
struct Walker {
	/** The animation (703 the boy, 760 the dog, 778) */
	uint16 _aniId = 0;
	/** The run movement and its end statics for the four directions of the target */
	uint16 _run[4] = {0, 0, 0, 0};
	uint16 _runStatics[4] = {0, 0, 0, 0};
	/** The run turned a corner: the walk goes on with the message 111114 */
	bool _turned = false;
	int _targetX = 0;
	int _targetY = 0;
	/** The wall segment that the walk follows */
	int _segment = 0;
	/** The run movement that plays now */
	uint16 _movement = 0;
};

/** The room object of the four main rooms (MainRoom_ctor 4183A0, gameGlobals+164) */
class MainRoom {
public:
	enum {
		kRooms = 4,
		kSlots = 20,
		kTowerHints = 7,
		kDoors = 3,
		kSegments = 16
	};

	explicit MainRoom(Game &game);

	/** MainRoom_ctor (4183A0): the room starts anew, the walkers know their movements */
	void reset();
	/** MainRoom_stageInit (418490) */
	void stageInit();
	/** MainRoom_handleMessage (414B20) */
	void handleMessage(Message *message);

	/** MainRoom_snapToWall (416990): the point goes to the nearest wall segment, its number from 1 */
	static int snapToWall(int &x, int &y);
	/** MainRoom_getSharedCorner (416B50): the corner that two segments share, 0, 0 for none */
	static Common::Point sharedCorner(int segment, int other);
	/** MainRoom_getNextSegment (416C20) */
	static void nextSegment(int &segment, int target, const Common::Point &from, Common::Point &out);

	/** The number of the room (0 to 3) */
	int _room = 0;
	/** The room starts anew with the next entry (+4) */
	bool _fresh = true;
	/** The mouse in the view (+8, +12) */
	int _mouseX = 0;
	int _mouseY = 0;
	/** The ticks since the animation 778 ended; at 50 the game goes to the face (+16) */
	int _idleClock = 0;
	Walker _boyWalker;
	Walker _dogWalker;
	Walker _thirdWalker;
	/** The exit of the room that the hero walks to (+140, +144) and that he walks out (+148) */
	int _exitSegment = 0;
	int _exitRoom = 0;
	bool _leaving = false;
	/** The door animation of the entry runs (+152) */
	bool _entering = false;
	/** The sound of the hint plays (+156) */
	bool _soundHint = false;
	/** The 20 slots of the things that lie in the rooms (+160 to +680) */
	uint16 _itemId[kSlots] = {0};
	PictureObject *_itemPicture[kSlots] = {nullptr};
	int _itemInventory[kSlots] = {0};
	int _itemShown[kSlots] = {0};
	int _itemX[kSlots] = {0};
	int _itemY[kSlots] = {0};
	int _itemRoom[kSlots] = {0};
	/** The hero (+680) */
	AniObject *_boy = nullptr;
	/** The state of the hero (+688): 1 free, 6 stung or caught, 7 takes a thing, 8 enters, 9 walks */
	int _state = 0;
	/** The wall segment under the hero (+696) */
	int _zone = 0;
	/** The idle show of the hero (+700 to +720) */
	int _takeClock = 0;
	int _stingClock = 0;
	int _idleVariant = 0;
	int _idleWait = 0;
	int _idleCount = 0;
	int _idleState = 0;
	/** The place of the hero in the last tick (+732, +736) */
	int _boyX = 0;
	int _boyY = 0;
	/** The other animal (+744, +748, +752): 1 waits, 2 walks, 3 the dog caught the boy */
	int _catchOld = 0;
	int _catch = 0;
	uint16 _catchMovement = 0;
	/** The hunter dog (animation 1043): its state 0 to 3, its room and its spot (+756 to +768) */
	int _hunterState = 0;
	int _hunterRoom = 0;
	int _hunterSpot = 0;
	int _hunterAux = 0;
	/** The animal of the hole (animation 1049): state 1 to 8, spot, room, clock (+772 to +784) */
	int _critterState = 0;
	int _critterSpot = 0;
	int _critterRoom = 0;
	int _critterClock = 0;
	/** The dog that chases the hero (animation 760): its state 0 to 10 (+788) */
	int _dogState = 0;
	int _dogTicks = 0;
	int _dogClock = 0;
	int _dogTargetX = 0;
	int _dogTargetY = 0;
	int _dogEdgeX = 0;
	int _dogEdgeY = 0;
	/** The bee (animation 873): state, clock (+820, +824) and the sting of the hero (+828) */
	int _beeState = 0;
	int _beeClock = 0;
	int _beeSting = 0;
	/** The animal that the bee flies at and the dog that follows the hero in every second tick */
	AniObject *_beeTarget = nullptr;
	bool _dogFollow = false;
	/** The state of the three doors (+832): 0, 1 shut, 2 open, 3 opening, 4 closing */
	int _door[kDoors] = {0, 0, 0};
	/** The hint of every tower (+844): 1 far, 2 the next one, 3 done */
	int _hint[kTowerHints] = {0, 0, 0, 0, 0, 0, 0};
	/** The tower that the game is at (+980) and the tower that the hero entered, plus one (+984) */
	int _tower = 0;
	int _towerEntered = 0;
	/** The hero walked into the hint of a tower: only the end messages pass (+992) */
	bool _hintLock = false;

private:
	/** MainRoom_buildWalkQueue (412570): the queue of the walk to a point, none when it is blocked */
	MessageQueue *buildWalkQueue(Walker &walker, int x, int y);
	/** MainRoom_isSegmentBlocked (412B10) */
	bool isSegmentBlocked(const Walker &walker, int x, int y);
	/** MainRoom_isBlockedPoint (415B30) */
	bool isBlockedPoint(int x, int y);
	/** MainRoom_startRoomExit (415BE0) */
	void startRoomExit();
	/** MainRoom_sortDepth (4129D0) */
	void sortDepth();
	/** MainRoom_setCursor (412390) */
	void setCursor();
	/** MainRoom_updatePlayerIdle (412FA0) */
	void updateBoyIdle();
	/** MainRoom_enter (416300) */
	void enter();
	/** MainRoom_enterRoom (412C90) */
	void enterRoom();
	/** MainRoom_placeDoors (416D00) */
	void placeDoors();
	/** MainRoom_setupTowerState (4181D0), MainRoom_placeHintPictures (418020) */
	void setupTowerState();
	void placeHintPictures();
	/** MainRoom_resetItems (417BA0), _createItemPictures (417C80), _removeRoomPictures (417E10) */
	void resetItems();
	void createItemPictures();
	void removeRoomPictures();
	/** MainRoom_pickUpItem (417E60), _handleItemClick (4157E0), _checkItemPickup (415F10) */
	void pickUpItem(int itemId);
	bool handleItemClick(int id);
	void checkItemPickup();
	/** MainRoom_useDoorOrExit (416E60) */
	bool useDoorOrExit(int id);
	/** MainRoom_checkTowerProximity (418270), MainRoom_enterTower (418310) */
	void checkTowerProximity();
	void enterTower(int tower);
	/** MainRoom_updateSoundHints (417460) */
	void updateSoundHints();
	/** MainRoom_updateDogChase (413E20), MainRoom_updateDogCatchUp (413B10) */
	void updateDogChase();
	void updateDogCatchUp();
	/** MainRoom_startDogEvent (413820), MainRoom_updateDogEvent (4138F0) */
	void startDogEvent();
	void updateDogEvent();
	/** MainRoom_updateChase (416550) */
	void updateChase();
	/** MainRoom_updateMouseHole (413350), MainRoom_updateAni1049 (413440) */
	void updateMouseHole();
	void updateCritter();
	/** MainRoom_updateBee (4175A0) */
	void updateBee();
	/** MainRoom_cancelAniQueue (413D60) */
	static void cancelAniQueue(int aniId);

	Game &_game;
};

} // End of namespace Halge

} // End of namespace NGI

#endif

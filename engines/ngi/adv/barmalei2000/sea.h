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

#ifndef NGI_BARMALEI2000_SEA_H
#define NGI_BARMALEI2000_SEA_H

#include "common/rect.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The swim stages (scene 842 sea, 2835 tunnel): the boy, creatures, mines and shared layers */
namespace Sea {

enum {
	/** The kinds of creature and the copies of each */
	kTypes = 7,
	kCopies = 5,
	/** The places of the mines: the animations 938 to 941 with 4 copies each */
	kMines = 16,
	/** The most objects a layer holds */
	kLayerMax = 32
};

/** A layer of scenery: the objects that move with the view (a CObList of the original) */
struct Layer {
	VisibleObject *_objects[kLayerMax] = {};
	int _count = 0;
};

/** The variables of the swim stages */
struct State {
	/** dword_4E193C: the boy answers the cursor and the end of his movements */
	int _boyFree = 1;
	/** dword_4E1944: the slope at the left limit counts */
	int _slope = 1;
	/** dword_4E1948: the boy is at an exit (the cursor may not steer him up) */
	int _atExit = 1;
	/** dword_4E194C, dword_4E1950: how far from the limits of the view the boy goes on */
	int _rightMargin = 100;
	int _leftMargin = 100;
	/** dword_4E1954, dword_4E1958: the left and right limit of the view */
	int _viewMin = -16000;
	int _viewMax = 16000;
	/** dword_4E195C: the layers wrap up to here */
	int _wrapLimit = 16000;
	/** dword_4E1960: the boy is hit or sent, the cursor does not steer him */
	int _hit = 1;
	/** dword_4E1964: how many mines a wrap of the layer sets at most, -1 for any number */
	int _mineLimit = -1;
	/** dword_4EF830: the boy still has to be moved by this to follow the view */
	int _drift = 0;
	/** dword_4EF834: the cursor is held down in the middle of the picture (set from outside) */
	int _noRise = 0;
	/** word_4EF838: the statics that ends the hit or the turn of the boy */
	uint16 _waitStatics = 0;
	/** dword_4EF83C: the boy is in the zone of the entry */
	int _inZone = 0;
	/** dword_4EF840: the shark has the boy */
	int _eaten = 0;
	/** dword_4EF908: the push of a hit (the steps still to go, the sign is the side) */
	int _knock = 0;
	/** dword_4E192C: ticks until the crab goes on */
	int _crabDelay = 10;
	/** word_4EF738: the picture of the held item at the click */
	uint16 _heldItem = 0;
	/** dword_4EF7C8, dword_4EF7CC: the place the cursor is taken from, -1 for the mouse */
	int _cursorX = -1;
	int _cursorY = -1;
	/** seaPaused: the map shows over the sea */
	bool _paused = false;
	/** dword_4E9500 to dword_4E9510: the view, the boy and his movement when the map shows */
	Common::Rect _savedView;
	Common::Point _savedBoy;
	uint16 _savedMovement = 0;

	/** dword_4EA2E8, dword_4EA2EC, dword_4EA2F0: the creature limits (left, right, spread) */
	int _limitLeft = 0;
	int _limitRight = 0;
	int _spread = 0;
	/** dword_4E0880: the creature level; a kind comes when this is not below its minimum */
	int _creatureLevel = 1;
	/** dword_4E087C: the pair of the types 2083 and 2084 is gone */
	int _pairGone = 0;
	/** dword_4EA2F8, dword_4EA388: the speed and the state of a creature, 5 * type + copy */
	int _speed[kTypes * kCopies] = {};
	int _state[kTypes * kCopies] = {};

	/** dword_4EF848, dword_4EF888, dword_4EF8C8: the mines, 4 * (id - 938) + copy */
	int _mineActive[kMines] = {};
	int _minePush[kMines] = {};
	int _mineParam[kMines] = {};

	/** dword_4EF82C, dword_4EF820, dword_4EF824, dword_4EF828: the number of objects of a layer */
	int _farCount = 0;
	int _midCount = 0;
	int _nearCount = 0;
	int _floatCount = 0;
	/** unk_4EF788 the animations in the distance, unk_4EF7A8, unk_4EF7D0, unk_4EF7F0 the pictures */
	Layer _far;
	Layer _mid;
	Layer _near;
	Layer _float;
};

/** The only instance of the variables */
State &state();

/** The creatures: ids (word_4E0850), the level each needs (dword_4E0860) */
extern const uint16 kCreatureIds[kTypes];
extern const int kCreatureLevel[kTypes];

/** GetCursorPos: the position of the mouse as the window has it (the play area starts at y 40) */
Common::Point cursorPosition(Game &game);
/** vrtFlush of the status area and the black panel (the map shows without the status bar) */
void clearPanel(Game &game);
/** StatusBar_tick of the sea: the bar runs while it has time left */
void tickBar(Game &game);
/** sub_401352 (434ED0): dword_4EF834 */
void setNoRise(int value);

/** sub_4011C2 (401DE0): the map shows over the sea; the message goes to the stage when not 0 */
void leaveToMap(Game &game, int messageId);
/** sub_401505 (4021F0): back from the map into the scene, the icons put again */
void returnFromMap(Game &game, int icons, int sceneId);
/** Sound2709_resume (4023B0): the sea sound plays again */
void resumeSound(Game &game);

/** Scene0702_updateMapPictures (418F70): the pictures of the map, a set of them by chance */
void updateMapPictures(Game &game, bool shown);

/** AniObject_resetMovement (431F90): the movement of the object is at its end */
void resetMovement(AniObject *ani);
/** Scene0842_resetFlags (434E50) */
void resetFlags(Game &game);
/** Scene0842_setCreatureLimits (410F60): the creatures get their copies, the limits are set */
void setCreatureLimits(Game &game, int spread, int left, int right, int level);
/** Scene0842_buildScenery (434060) */
void buildScenery(Game &game, bool first, bool full);
/** Scene0842_teleportBoy (434EF0): the boy goes through the door at the right (1) or left (0) */
void teleportBoy(Game &game, bool right);
/** Scene0842_onClick (4350B0) */
void onClick(Game &game);
/** Scene0842_hitBoy (432FA0): the object touches the boy, from the side 1 or 2 */
bool hitBoy(Game &game, AniObject *ani, int flipped, int side);
/** Scene0842_followCursor (432080) */
void followCursor(Game &game);
/** Scene0842_updateScroll (432D70): the view follows the boy; flipped when he looks to the left */
void updateScroll(Game &game, bool flipped);
/** Scene0842_updateScrollStep (433130) */
void updateScrollStep(Game &game);
/** Scene0842_scrollByBoyState (433240) */
void scrollByBoyState(Game &game);
/** Scene_testBoyZone (42FF60) */
void testBoyZone(Game &game);
/** Scene0842_onBoyMovementEnd (4332E0) */
void onBoyMovementEnd(Game &game, Message *message);
/** Scene0842_checkArmReach (4339C0): the hand of the boy reaches for the floaters */
void checkArmReach(Game &game, int movementId);
/** Scene0842_onSharkMovementEnd (433D10) */
void onSharkMovementEnd(Game &game, Message *message, bool inReach);
/** Scene0842_crabStep (430EF0): the crab touches the boy; true when it is in a bite movement */
bool crabStep(Game &game, AniObject *crab);

/** Scene0842_updateCreatures (40FD30) */
void updateCreatures(Game &game);
/** Scene0842_onCreatureMove (410270) */
void onCreatureMove(Game &game, Message *message);
/** Scene0842_spawnCreature (4106F0) */
void spawnCreature(Game &game, Message *message);
/** Scene0842_startFloater (4110F0): a floater (the id or the one after it) comes up */
void startFloater(Game &game, int id);
/** Scene0842_checkFloaterPickup (411260) */
void checkFloaterPickup(Game &game, int id);
/** Scene0842_updateMines (431830) */
void updateMines(Game &game);
/** Scene0842_scrollLayers (431B20) */
void scrollLayers(Game &game, bool spawn);

} // End of namespace Sea

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif

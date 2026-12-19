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
#ifndef NGI_NEWBARMALEI_SCENE0842_H
#define NGI_NEWBARMALEI_SCENE0842_H

#include "common/array.h"
#include "common/rect.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

/** The swim scenes: the sea of the scene 842 and the ship of the scene 470 */
namespace Sea {

enum {
	/** The fish types of the sea with their copies, g_fishTypes */
	kFishTypes = 7,
	kFishCopies = 5,
	/** The places of the mines (4 ids of 4 copies) and of the obstacles of the ship */
	kMines = 16,
	kObstacles = 16
};

/** The variables of the swim scenes */
struct State {
	/** g_levelOver (4E70A4): the level is over, the map shows */
	int _levelOver = 0;
	/** The hero and the view while the map shows (4E7088 .. 4E70A0) */
	Common::Point _savedHero;
	Common::Rect _savedView;
	int _savedMovement = 0;

	/** g_largeFish (4E135C), g_crabFlag (4E1360), g_crabReady (4E1364) */
	int _largeFish = 1;
	int _crabFlag = 1;
	int _crabReady = 1;
	/** g_crabMode (4E83F8), g_crabDelay (4E83FC), g_crabSide (4E8524) */
	int _crabMode = 0;
	int _crabDelay = 0;
	int _crabSide = 0;
	/** g_fishSpeed (4E8400) and g_fishState (4E8498): 5 * type + copy */
	int _fishSpeed[kFishTypes * kFishCopies] = {};
	int _fishState[kFishTypes * kFishCopies] = {};

	/** g_sharkLevels (4E1368), g_sharkSpeed (4E1380), g_sharkChance (4E1384) */
	int _sharkLevels[6] = {0, 1, 1, 1, 1, 1};
	int _sharkSpeed = 20;
	int _sharkChance[4] = {0, 150, 100, 37};
	/** g_sharkTurned (4E852C), g_sharkActive (4E8530), g_sharkFirst (4E13CC) */
	int _sharkTurned = 0;
	int _sharkActive = 0;
	int _sharkFirst = 1;

	/** g_moveLock (4E13A8), g_steerMode (4E13AC), g_steering (4E861C) */
	int _moveLock = 1;
	int _steerMode = 1;
	int _steering = 0;
	/** g_scrollMin (4E13B0), g_scrollMax (4E13B4), g_layerLimit (4E13B8) */
	int _scrollMin = -16000;
	int _scrollMax = 16000;
	int _layerLimit = 16000;
	/** g_hit (4E13BC), g_riding (4E8624), g_knockback (4E86E8), g_drift (4E8618) */
	int _hit = 1;
	int _riding = 0;
	int _knockback = 0;
	int _drift = 0;
	/** g_waitStatics (4E8620): the statics that ends the hit or the turn of the boy */
	uint16 _waitStatics = 0;
	/** g_mineBudget (4E13C0), g_mineActive (4E8628), g_minePush (4E8668), g_mineParam (4E86A8) */
	int _mineBudget = -1;
	int _mineActive[kMines] = {};
	int _minePush[kMines] = {};
	int _mineParam[kMines] = {};

	/** The places of the layers (4E85F8 .. 4E8604) */
	int _layerOffsetX = 0;
	int _layerOffsetY = 1000;
	int _layerStartX = 0;
	int _layerStartY = -1000;
	/** g_layerCountA .. D (4E8608 .. 4E8614) */
	int _layerCountA = 0;
	int _layerCountB = 0;
	int _layerCountC = 0;
	int _layerCountD = 0;
	/** g_layerA the far animations, g_layerB, g_layerC, g_layerD the pictures */
	Common::Array<AniObject *> _layerA;
	Common::Array<PictureObject *> _layerB;
	Common::Array<PictureObject *> _layerC;
	Common::Array<PictureObject *> _layerD;

	/** g_firstRunLimit (4E8738), g_turnPending, g_stage4Flag, g_stage4Active, g_stage4Queue */
	int _firstRunLimit = 0;
	int _turnPending = 0;
	int _stage4Flag = 0;
	int _stage4Active = 0;
	uint16 _stage4Queue = 0;
	int _clickDebugStage4 = 0;
	int _clickDebugStage15 = 0;
	/** dword_4E8758: read in the scene 470, never written */
	int _shipGate = 0;
	/** dword_4E848C (timer of the fish 900), g_timer2212 (timer of the crab fish of the ship) */
	TimedCommand *_fishTimer = nullptr;
	TimedCommand *_shipTimer = nullptr;

	/** The ship: g_shipEdge (4E8750), g_shipKnock, g_obstacleDx, g_obstacleDy, g_shipEntered */
	int _shipEdge = 0;
	int _shipKnock = 0;
	int _obstacleDx[kObstacles] = {};
	int _obstacleDy[kObstacles] = {};
	int _shipEntered = 0;
};

/** The only instance of the variables */
State &state();

/** The tables of the data segment (by difficulty, by level, by distance) */
// dword_4CEAA4: the icons of the status bar and the stage code of the map of the stage 15
extern const int kReturnIcons[5];
// dword_4CEAB8, dword_4CEACC: the mode of the crab and its delay
extern const int kCrabMode[5];
extern const int kCrabDelay[5];
// dword_4CEAE4: the mines that a layer brings back
extern const int kMineBudget[5];
// dword_4CEAF8: the speed of a pushed mine
extern const int kMinePush[12];
// dword_4CEB28: the knock back of the boy
extern const int kKnockback[12];
// dword_4CEB5C: how near the hand of the boy must be to the bottle
extern const int kBottleReach[4];
// dword_4CEB70: the levels with mines
extern const int kMinesAtLevel[12];
// dword_4CEBA4, dword_4CEBB4: the distances of the creature of the stage 4
extern const int kRespawnDistance[4];
extern const int kMessageDistance[4];
// dword_4CEBC4, dword_4CEBD4: the icons of the status bar and the mines of the stage 4
extern const int kReturnIconsStage4[4];
extern const int kMineBudgetStage4[4];
// dword_4CEBEC: the icons for the ship; dword_4CEC00, dword_4CEC38, dword_4CEC68: its pushes
extern const int kReturnIconsShip[4];
extern const int kShipBoyPush[12];
extern const int kShipObstaclePushX[12];
extern const int kShipObstaclePushY[12];
// g_fishTypes (4E1330), g_fishMinLevel (4E1340), g_fishLevelLimit (4E1460)
extern const uint16 kFishIds[8];
extern const int kFishMinLevel[8];
extern const int kFishLevelLimit[8];
// g_obstacleCount (4E13D4), g_obstacleSpread (4E13E4)
extern const int kObstacleCount[4];
extern const int kObstacleSpread[4];

/** The level of the run that is played (levelMapIndex) */
int levelIndex(Game &game);

/** Scene0842_leaveToMap (401C50): the sea is left for the map; 0 for no creature animation */
void leaveToMap(Game &game, int animationId);
/** Scene0842_returnFromMap (402030): back from the map to the scene, the icons put again */
void returnFromMap(Game &game, int icons, int sceneId);
/** Scene0842_setSteeringEnabled (456C20): g_steering */
void setSteering(bool enabled);
/** Scene0842_onClick (456C40) */
void onClick(Game &game);
/** Scene0842_updateScroll (454B00): the boy is left of the middle when flipped */
void updateScroll(Game &game, bool flipped);
/** Scene0842_applyScrollToHero (455110) */
void applyScrollToHero(Game &game);
/** Scene0842_checkSeaBounds (451900): the level is over, true */
bool checkSeaBounds(Game &game);

// The fish, the crab and the creature (scene0842fish.cpp)
/** Scene0842_fishTypeIndex (450290): 7 when the id is none of them */
int fishTypeIndex(int id);
/** Scene0842_pickFishType (4502F0): the id of the next fish, 0 for none */
int pickFishType(Game &game);
/** Scene0842_crabStartAttack (450570) */
void crabStartAttack(Game &game, AniObject *crab);
/** Scene0842_updateCrab (450630) */
void updateCrab(Game &game);
/** Scene0842_crabCatchesBoy (450E60): the boy is hit */
bool crabCatchesBoy(Game &game, AniObject *crab);
/** Scene0842_updateFish (450FA0) */
void updateFish(Game &game);
/** Scene0842_updateShark (451B40) */
void updateShark(Game &game);
/** Scene0842_updateSharkStage4 (4575B0) */
void updateSharkStage4(Game &game);
/** Scene0842_onSharkMovementEnd (455AB0) */
void onSharkMovementEnd(Game &game, Message *message);

// The layers, the mines and the hits (scene0842layers.cpp)
/** Scene0842_updateMines (4536B0) */
void updateMines(Game &game);
/** Scene0842_scrollLayers (4539B0): mines is the original's argument (the mines are put again) */
void scrollLayers(Game &game, int mines);
/** Scene0842_wrapLayer (453BB0) */
void wrapLayer(Game &game, Common::Array<PictureObject *> &layer, int span, int mines);
/** Scene0842_setupLayers (455E60) */
void setupLayers(Game &game, int first, int second);
/** scene_pickIdleAni (453630): a mine that is not shown, its animation */
AniObject *pickIdleAni(Game &game);
/** AniObject_resetMovement (453E30): the movement of the object is at its end */
void resetMovement(AniObject *ani);
/** scene_checkExitPos (453E60): the statics the boy is sent to, 0 for none */
int checkExitPos(Game &game, int x, int y);
/** Scene0842_hitBoy (454D30): the object touches the boy; side is where the hit comes from */
bool hitBoy(Game &game, AniObject *obj, int flipped, int side);
/** Scene0842_checkMineHits (454EC0): the mines from the animation id first on */
void checkMineHits(Game &game, int first);

// The boy (scene0842boy.cpp)
/** Scene0842_followCursor (453F20) */
void followCursor(Game &game);
/** Scene0842_onBoyMovementEnd (455180) */
void onBoyMovementEnd(Game &game, Message *message);
/** Scene0842_catchBottle (455810): the hand of the boy has reached out with the movement */
void catchBottle(Game &game, int movementId);

/** GetCursorPos: the mouse pointer in the window (the play area starts at y 40) */
Common::Point cursorPosition(Game &game);
/** AniObject_pixelOverlap (474BE0): the pictures of the two objects touch */
bool pixelOverlap(AniObject *first, AniObject *second);

/** Scene0842_handleMessageStage15 (44DDE0), Scene0842_handleMessageStage4 (456D10) */
void handleMessageStage15(Game &game, Message *message);
void handleMessageStage4(Game &game, Message *message);
/** The inits of the stages (Scene0842_initStage15, Scene0842_initStage4) */
void initStage15(Game &game);
void initStage4(Game &game);

} // End of namespace Sea

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif

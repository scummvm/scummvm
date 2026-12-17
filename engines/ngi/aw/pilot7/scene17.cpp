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

#include <math.h>

#include "ngi/ngi.h"
#include "ngi/anihandler.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	ANI_S17_2028 = 2028,
	ANI_S17_2037 = 2037,
	ANI_S17_2057 = 2057,
	ANI_S17_2059 = 2059,
	ANI_S17_2062 = 2062,
	ANI_S17_2071 = 2071,
	ANI_S17_2078 = 2078,
	ANI_S17_2082 = 2082,
	ANI_S17_2086 = 2086,
	ANI_S17_2090 = 2090,
	ANI_S17_2094 = 2094,
	ANI_S17_2098 = 2098,
	ANI_S17_2102 = 2102,
	ANI_S17_2567 = 2567,
	ANI_S17_2745 = 2745,
	ST_S17_2041 = 2041,
	ST_S17_2064 = 2064,
	ST_S17_2067 = 2067,
	ST_S17_2068 = 2068,
	ST_S17_2073 = 2073,
	ST_S17_3302 = 3302,
	MV_S17_2056 = 2056,
	MV_S17_2060 = 2060,
	MV_S17_2061 = 2061,
	MV_S17_2069 = 2069,
	MV_S17_2074 = 2074,
	QU_S17_2135 = 2135,
	QU_S17_2140 = 2140,
	QU_S17_2571 = 2571,
	QU_S17_3446 = 3446,
	OBJ_S17_2028 = 2028,
	MSG_S17_2136 = 2136,
	MSG_S17_2137 = 2137,
	MSG_S17_2139 = 2139,
	MSG_S17_2141 = 2141,
	MSG_S17_2573 = 2573,
	MSG_S17_3316 = 3316,
	MSG_S17_3385 = 3385,
	SND_S17_3124 = 3124,
	SND_S17_3125 = 3125,
	SND_S17_3129 = 3129,
	SND_S17_3130 = 3130,
};

} // End of anonymous namespace


// a pane of glass: the pane, the shards that fall (a copy of the ani), whether it is broken
struct PaneSlot {
	AniObject *_pane;
	AniObject *_shards;
	int _unused[2];
	int _broken;
};

// one of the six aim angles (32 bytes at 483B48)
struct AngleRecord {
	double _angle;
	int _startDx;
	int _startDy;
	int _idStatics;
	int _idMovement;
	int _catashadowX;
	int _catashadowY;
};

static PaneSlot g_panes[8];             // 483A10
static int g_sightPrevX;                // 483AB0
static int g_sightPrevY;                // 483AB4
static double g_swayBaseX;              // 483AB8
static int g_swayBaseY;                 // 483AC0
static int g_shadowBaseX;               // 483AC4
static int g_shadowBaseY;               // 483AC8
static double g_swayAngle;              // 483AD0
static int g_aimX;                      // 483AD8
static int g_aimY;                      // 483ADC
static int g_aimIndex;                  // 483AE0
static double g_stoneDistance;          // 483AE8
static int g_swayActive;                // 483AF0
static int g_panesLeft;                 // 483AF4
static double g_fFrameAmp;              // 483AF8
static double g_fFrameAmpY;             // 483B00
static double g_fShadowAmp;             // 483B08
static double g_fShadowAmpY;            // 483B10
static int g_nCatashadowVis[4];         // 483B18
static int g_nDestX1;                   // 483B28
static int g_nDestY1;                   // 483B2C
static int g_nDestX2;                   // 483B30
static int g_nDestY2;                   // 483B34
static int g_nGritZ;                    // 483B38
static double g_fStoneSpeed;            // 483B40
static AngleRecord g_angles[6];         // 483B48
static int g_nMouseSensivityX;          // 483C08
static int g_nMouseSensivityY;          // 483C0C
static int g_nStoneMaxX;                // 483C10
static int g_nStoneFallY;               // 483C14
static int g_nStoneFallDy;              // 483C18
static int g_nStoneZ;                   // 483C1C
static int g_nKarbScore;                // 483C20
static AniObject *g_ani2028;            // 483C24
static AniObject *g_ani2057;            // 483C28
static AniObject *g_ani2567;            // 483C2C
static AniObject *g_ani2062;            // 483C30
static AniObject *g_ani2745;            // 483C34
static AniObject *g_ani2037;            // 483C38
static AniObject *g_stone;              // 483C3C

// the double of the sway start is not the exact pi
static const double kSwayStart = 3.14159265359;

// the ani rests on the statics (the original reads the statics without a test)
static bool scene17_isStatics(AniObject *ani, int staticsId) {
	return ani->currStatics() && ani->currStatics()->_id == staticsId;
}

// scene17_followSight (420210)
static void scene17_followSight() {
	const int x = g_ani2062->pivotX();
	const int y = static_cast<int>(g_ani2062->getFullSize().y) / 2 + g_ani2062->pivotY();

	for (int i = 0; i < 8; i++) {
		PaneSlot &slot = g_panes[i];

		slot._pane->setPos(x - g_sightPrevX + slot._pane->pivotX(), y - g_sightPrevY + slot._pane->pivotY());

		if (slot._broken == 0)
			slot._shards->setPos(x - g_sightPrevX + slot._shards->pivotX(), y - g_sightPrevY + slot._shards->pivotY());
	}

	g_sightPrevY = y;
	g_sightPrevX = x;
}

// scene17_hideSight (4202D0)
static void scene17_hideSight() {
	g_ani2062->setFlags(g_ani2062->_flags & 0xFFFB);
}

// scene17_showSight (4202F0)
static void scene17_showSight() {
	g_ani2062->setFlags(g_ani2062->_flags | 4);
}

// scene17_startSway (420310)
static void scene17_startSway() {
	g_swayBaseX = g_ani2062->pivotX();
	g_swayBaseY = g_ani2062->pivotY();
	g_shadowBaseX = g_ani2745->pivotX();
	g_shadowBaseY = g_ani2745->pivotY();
	g_swayAngle = kSwayStart;
	g_swayActive = 1;
}

// scene17_swayTick (420390)
static void scene17_swayTick() {
	const int x = static_cast<int>(sin(g_swayAngle) * g_fFrameAmp + g_swayBaseX);

	g_ani2062->setPos(x, g_swayBaseY - static_cast<int>((g_swayBaseX - x) * g_fFrameAmpY / g_fFrameAmp));

	const int shadowX = static_cast<int>(sin(g_swayAngle) * g_fShadowAmp + g_shadowBaseX);

	g_ani2745->setPos(shadowX, g_shadowBaseY - static_cast<int>((g_shadowBaseX - shadowX) * g_fShadowAmpY / g_fShadowAmp));

	const double previous = g_swayAngle;

	g_swayAngle = g_swayAngle + 0.09;

	if (g_swayAngle > 6.283185307179586)
		g_swayAngle = g_swayAngle - 6.283185307179586;

	if (g_swayAngle <= 3.141592653589793 || previous > 3.141592653589793) {
		if (g_swayAngle > 0.0 && previous >= 6.193185307179586)
			g_ngi->playSound(SND_S17_3125, 0);
	} else {
		g_ngi->playSound(SND_S17_3124, 0);
	}

	const int offset = static_cast<int>(shadowX - g_swayBaseX);
	int broken;

	switch (g_aimIndex) {
	case 1:
		if (offset > g_nCatashadowVis[2] && offset < g_nCatashadowVis[3] && g_panes[6]._broken == 0) {
			g_ani2037->show1(g_angles[g_aimIndex]._catashadowX, g_angles[g_aimIndex]._catashadowY, -1, 0);
			return;
		}

		if (offset >= g_nCatashadowVis[0] || offset <= g_nCatashadowVis[1]) {
			g_ani2037->hide();
			return;
		}

		broken = g_panes[7]._broken;
		break;

	case 2:
		if (offset > g_nCatashadowVis[2] && offset < g_nCatashadowVis[3] && g_panes[4]._broken == 0) {
			g_ani2037->show1(g_angles[g_aimIndex]._catashadowX, g_angles[g_aimIndex]._catashadowY, -1, 0);
			return;
		}

		if (offset >= g_nCatashadowVis[0] || offset <= g_nCatashadowVis[1]) {
			g_ani2037->hide();
			return;
		}

		broken = g_panes[5]._broken;
		break;

	case 3:
		if (offset > g_nCatashadowVis[2] && offset < g_nCatashadowVis[3] && g_panes[2]._broken == 0) {
			g_ani2037->show1(g_angles[g_aimIndex]._catashadowX, g_angles[g_aimIndex]._catashadowY, -1, 0);
			return;
		}

		if (offset >= g_nCatashadowVis[0] || offset <= g_nCatashadowVis[1]) {
			g_ani2037->hide();
			return;
		}

		broken = g_panes[3]._broken;
		break;

	case 4:
		if (offset > g_nCatashadowVis[2] && offset < g_nCatashadowVis[3] && g_panes[0]._broken == 0) {
			g_ani2037->show1(g_angles[g_aimIndex]._catashadowX, g_angles[g_aimIndex]._catashadowY, -1, 0);
			return;
		}

		if (offset >= g_nCatashadowVis[0] || offset <= g_nCatashadowVis[1]) {
			g_ani2037->hide();
			return;
		}

		broken = g_panes[1]._broken;
		break;

	default:
		g_ani2037->hide();
		return;
	}

	if (broken != 0)
		g_ani2037->hide();
	else
		g_ani2037->show1(g_angles[g_aimIndex]._catashadowX, g_angles[g_aimIndex]._catashadowY, -1, 0);
}

// scene17_beginAim (420630)
static void scene17_beginAim() {
	g_aimX = g_ani2028->pivotX();
	g_aimY = g_ani2028->pivotY();
	g_aimIndex = 0;

	game_setState(4, 0);
}

// scene17_updateAim (420680)
static void scene17_updateAim() {
	int index = abs(g_aimY - g_ngi->_mouseVirtY) / g_nMouseSensivityY;

	if (index < 0)
		index = 0;
	else if (index > 5)
		index = 5;

	g_aimIndex = index;

	g_ani2028->setStatic(static_cast<int16>(g_angles[index]._idStatics));
}

// scene17_updateAimHelper (4206D0)
static void scene17_updateAimHelper() {
	Movement *movement = g_ani2057->currMovement();

	if (g_aimIndex == 0) {
		if (movement) {
			if (movement->_id == MV_S17_2061)
				return;
		} else if (scene17_isStatics(g_ani2057, ST_S17_2068)) {
			return;
		}

		g_ani2057->setStatic(ST_S17_2067);
		g_ani2057->startMovement(MV_S17_2061, 0, -1);
		return;
	}

	if (!movement && scene17_isStatics(g_ani2057, ST_S17_2068))
		g_ani2057->startMovement(MV_S17_2069, 0, -1);
}

// scene17_afterShot (420740)
static void scene17_afterShot() {
	MessageQueue *queue = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
	Command *cmd;

	if (profile_getAmmo(g_profile, 0) >= 1 && g_panesLeft != 0)
		cmd = new Command(0, kCmdMessage, MSG_S17_2141, 0, 0, 0, 1, 0, 0, 0);
	else
		cmd = new Command(0, kCmdQueue, QU_S17_3446, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 3;
	queue->addCommandToEnd(cmd);

	queue->setFlags(queue->getFlags() | 1);

	g_ngi->_globalMessageQueueList->addMessageQueue(queue);

	g_ani2028->setStatic(ST_S17_3302);
	g_ani2028->startMovement(MV_S17_2056, queue->_listId, -1);

	// guard: the original reads the movement without a test
	if (g_aimIndex < 5 && g_ani2028->currMovement())
		g_ani2028->currMovement()->setCurFrame(4 - g_aimIndex);

	if (!g_ani2057->currMovement() && scene17_isStatics(g_ani2057, ST_S17_2068))
		g_ani2057->startMovement(MV_S17_2069, 0, -1);

	g_aimIndex = 0;
}

// scene17_placeStone (4208E0)
static void scene17_placeStone() {
	g_stone->setCurStatics(g_stone->getStatic(ST_S17_2073));
	g_stone->setCurMovement(nullptr);
	g_stone->setPos(g_aimX + g_angles[g_aimIndex]._startDx, g_aimY + g_angles[g_aimIndex]._startDy);
	g_stone->_z = g_nStoneZ;
	g_stone->setFlags(g_stone->_flags | 4);
}

// scene17_stoneBreaksGlass (420960)
static void scene17_stoneBreaksGlass() {
	game_setState(1, 0);

	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	aniHandler.attachObject(ANI_S17_2071);

	mkQueue.ani = g_stone;
	mkQueue.staticsId2 = ST_S17_2073;

	const int x = g_stone->pivotX();
	const int size = g_stone->_movements.front()->getMovementSize(0, -1).x;

	mkQueue.x1 = x + g_nStoneFallDy + size - g_nStoneFallDy * static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) / 0x7FFF;
	mkQueue.y1 = g_nStoneFallDy + g_nStoneFallY - g_nStoneFallDy * static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) / 0x7FFF;
	mkQueue.destZ = static_cast<int>(g_stone->_z);
	mkQueue.cycleCount = 1;
	mkQueue.flags = 68;
	mkQueue.movementId = MV_S17_2074;

	MessageQueue *queue = aniHandler.makeRunQueue(&mkQueue);

	if (!queue || !queue->run(g_stone))
		delete queue;

	g_ngi->playSound(SND_S17_3130, 0);

	scene17_afterShot();
}

// scene17_breakPane (420AD0)
static void scene17_breakPane(int index) {
	PaneSlot &slot = g_panes[index];

	slot._broken = 1;

	AniObject *pane = slot._pane;

	for (uint i = 0; i < pane->_movements.size(); i++) {
		Movement *movement = pane->_movements[i];

		if (movement->_prevStatic == pane->currStatics()) {
			pane->startMovement(movement->_id, 0, -1);
			break;
		}
	}

	AniObject *shards = slot._shards;

	shards->setFlags(4);

	for (uint i = 0; i < shards->_movements.size(); i++) {
		Movement *movement = shards->_movements[i];

		if (movement->_prevStatic == shards->currStatics()) {
			shards->_z = g_nGritZ;
			shards->startMovement(movement->_id, 0, -1);
			break;
		}
	}

	g_panesLeft--;

	if (profile_getPlayerFlag(g_profile, 0) != 0)
		profile_addScore(g_profile, 0, 1);

	g_ngi->playSound(SND_S17_3129, 0);
}

// scene17_hitPane (420BA0)
static void scene17_hitPane(int index) {
	scene17_breakPane(index);

	g_ani2057->setStatic(ST_S17_2067);
	g_ani2057->startMovement(MV_S17_2060, 0, -1);
}

// scene17_stoneMissed (420BD0)
static void scene17_stoneMissed() {
	game_setState(1, 0);

	g_stone->setFlags(0);

	scene17_afterShot();
}

// scene17_stoneTick (420BF0)
static void scene17_stoneTick() {
	const int oldX = g_stone->pivotX();

	g_stoneDistance = g_stoneDistance + g_fStoneSpeed;

	const AngleRecord &angle = g_angles[g_aimIndex];
	const int x = g_aimX + angle._startDx + static_cast<int>(cos(angle._angle) * g_stoneDistance);
	const int y = g_aimY + angle._startDy - static_cast<int>(sin(angle._angle) * g_stoneDistance);

	g_stone->setPos(x, y);

	const int destX = g_nDestX1 + (g_nDestX2 - g_nDestX1) * (y - g_nDestY1) / (g_nDestY2 - g_nDestY1);

	if (oldX >= destX || x < destX) {
		if (x > g_nStoneMaxX)
			scene17_stoneMissed();

		return;
	}

	if (y >= g_nDestY1 && y <= g_nDestY2) {
		uint32 pixel;

		if (g_ani2062->getPixelAtPos(destX, y, &pixel)) {
			g_stone->setPos(destX, y);

			scene17_stoneBreaksGlass();
			return;
		}

		for (int i = 0; i < 8; i++) {
			if (g_panes[i]._broken == 0) {
				if (g_panes[i]._pane->getPixelAtPos(destX, y, &pixel))
					scene17_hitPane(i);
			}
		}
	}

	g_stone->_z = static_cast<int>(g_ani2062->_z) + 100;
}

// scene17_fire (420D60)
static void scene17_fire() {
	game_setState(1, 1);

	g_ani2028->startMovement(g_angles[g_aimIndex]._idMovement, 0, -1);

	scene17_placeStone();

	profile_useAmmo(g_profile, 0, 1);
}

// scene17_prepareStone (420DA0)
static void scene17_prepareStone() {
	game_setState(1, 0);

	for (int i = 0; i < 10; i++) {
		g_stone = g_ngi->_currentScene->findAniObjectById(ANI_S17_2071, i);

		// guard: the original reads the flags without a test
		if (!g_stone || !(g_stone->_flags & 4))
			break;
	}

	g_stoneDistance = 0.0;

	runQueue(QU_S17_2140, 1);
}

// scene17_karbShoots (420E00)
static void scene17_karbShoots() {
	for (int i = 0; i < g_nKarbScore; i++) {
		int index = 8 * static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) / 0x8000;

		while (g_panes[index]._broken != 0) {
			index++;

			if (index > 7)
				index = 0;
		}

		scene17_breakPane(index);
	}
}

// scene17_updateCursor (420E60)
int scene17_updateCursor() {
	NGI::defaultUpdateCursor();

	if (g_gameState & 2) {
		if (g_ngi->_objectIdAtCursor == OBJ_S17_2028) {
			g_ngi->_cursorId = 381;
			return 381;
		}
	} else if (g_gameState & 4) {
		g_ngi->_cursorId = 381;
		return 381;
	}

	return g_ngi->_cursorId;
}

// sceneHandler17 (420EB0)
int sceneHandler17(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_S17_2141:
		scene17_prepareStone();
		break;

	case MSG_S17_2573:
		scene17_karbShoots();
		break;

	case MSG_S17_3316:
		if (profile_getScore(g_profile, 1) <= 0) {
			runQueue(QU_S17_2571, 0);
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
		} else {
			runQueue(QU_S17_2135, 0);
			profile_setPlayerFlag(g_profile, 0, 1);
			profile_setPlayerFlag(g_profile, 1, 0);
		}
		break;

	case MSG_S17_3385:
		for (int i = 0; i < g_nKarbScore; i++)
			profile_addScore(g_profile, 1, 1);
		break;

	case MSG_S17_2139:
		scene17_startSway();
		break;

	case MSG_S17_2136:
		scene17_showSight();
		break;

	case MSG_S17_2137:
		scene17_hideSight();
		break;

	case kMsgLButtonDown:
		if (g_gameState & 2) {
			if (g_ngi->_objectIdAtCursor == OBJ_S17_2028)
				scene17_beginAim();
		}
		break;

	case kMsgLButtonUp:
		if (g_gameState & 4)
			scene17_fire();
		break;

	case kMsgUpdate:
		if (g_swayActive & 1)
			scene17_swayTick();

		if (g_gameState & 4) {
			scene17_updateAim();
			scene17_updateAimHelper();
		} else if ((g_gameState & 1) && (g_gameSubState & 1)) {
			scene17_stoneTick();
		}

		g_ngi->_behaviorManager->update();

		scene17_followSight();
		break;

	default:
		break;
	}

	return 0;
}

// scene17_loadAngleTable (421090)
static void scene17_loadAngleTable(GameVar *var) {
	for (int i = 1; i <= 6; i++) {
		AngleRecord &record = g_angles[i - 1];

		record._angle = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", Common::String::format("fAngle%i", i).c_str()), "value");
		record._startDx = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", Common::String::format("nStartDx%i", i).c_str()), "value");
		record._startDy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", Common::String::format("nStartDy%i", i).c_str()), "value");
		record._idStatics = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", Common::String::format("nIdStatics%i", i).c_str()), "value");
		record._idMovement = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", Common::String::format("nIdMovement%i", i).c_str()), "value");
		record._catashadowX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", Common::String::format("nCatashadowX%i", i).c_str()), "value");
		record._catashadowY = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", Common::String::format("nCatashadowY%i", i).c_str()), "value");
	}
}

// scene17_loadSettings (421280)
void scene17_loadSettings(Scene *sc, GameVar *var) {
	g_fFrameAmp = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", "fFrameAmp"), "value");
	g_fFrameAmpY = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", "fFrameAmpY"), "value");
	g_fShadowAmp = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", "fShadowAmp"), "value");
	g_fShadowAmpY = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", "fShadowAmpY"), "value");
	g_nCatashadowVis[0] = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nCatashadowVis1"), "value");
	g_nCatashadowVis[1] = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nCatashadowVis2"), "value");
	g_nCatashadowVis[2] = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nCatashadowVis3"), "value");
	g_nCatashadowVis[3] = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nCatashadowVis4"), "value");
	g_nDestX1 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nDestX1"), "value");
	g_nDestY1 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nDestY1"), "value");
	g_nDestX2 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nDestX2"), "value");
	g_nDestY2 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nDestY2"), "value");
	g_nMouseSensivityX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nMouseSensivityX"), "value");
	g_nMouseSensivityY = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nMouseSensivityY"), "value");
	g_nStoneMaxX = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nStoneMaxX"), "value");
	g_fStoneSpeed = GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", "fStoneSpeed"), "value");
	g_nStoneFallY = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nStoneFallY"), "value");
	g_nStoneFallDy = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nStoneFallDy"), "value");
	g_nStoneZ = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nStoneZ"), "value");
	g_nGritZ = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nGritZ"), "value");
	g_nKarbScore = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nKarbScore"), "value");

	scene17_loadAngleTable(var);
}

// scene17_addTargetCopy (4215D0)
static void scene17_addTargetCopy(Scene *scene, int index, int aniId) {
	PaneSlot &slot = g_panes[index];

	slot._pane = scene->findAniObjectById(aniId, -1);
	slot._shards = new AniObject(slot._pane);

	scene->addStaticAni(slot._shards, true);

	// guard: the original reads the last movement without a test
	if (slot._shards->_movements.empty())
		return;

	Movement *last = slot._shards->_movements.back();

	slot._shards->setCurMovement(nullptr);
	slot._shards->setCurStatics(last->_prevStatic);
	slot._shards->startMovement(last->_id, 0, -1);
	slot._shards->setPos(slot._pane->pivotX(), slot._pane->pivotY());
	slot._shards->setStatic(last->_prevStatic->_id);
}

// scene17_initScene (4216E0)
void scene17_initScene(Scene *sc, int entrance) {
	g_ani2057 = sc->findAniObjectById(ANI_S17_2057, -1);
	g_ani2028 = sc->findAniObjectById(ANI_S17_2028, -1);
	g_ani2567 = sc->findAniObjectById(ANI_S17_2567, -1);
	g_ani2062 = sc->findAniObjectById(ANI_S17_2062, -1);
	g_ani2745 = sc->findAniObjectById(ANI_S17_2745, -1);
	g_ani2037 = sc->findAniObjectById(ANI_S17_2037, -1);
	g_stone = nullptr;
	g_swayBaseX = 0.0;
	g_swayBaseY = 0;
	g_shadowBaseX = 0;
	g_shadowBaseY = 0;
	g_swayAngle = 0.0;
	g_aimX = 0;
	g_aimY = 0;
	g_aimIndex = 0;
	g_stoneDistance = 0.0;
	g_swayActive = 0;
	g_panesLeft = 8;

	memset(g_angles, 0, sizeof(g_angles));

	Scene *current = g_ngi->_currentScene;

	memset(g_panes, 0, sizeof(g_panes));

	g_ngi->_currentScene = sc;

	scene17_addTargetCopy(sc, 0, ANI_S17_2059);
	scene17_addTargetCopy(sc, 1, ANI_S17_2078);
	scene17_addTargetCopy(sc, 2, ANI_S17_2082);
	scene17_addTargetCopy(sc, 3, ANI_S17_2086);
	scene17_addTargetCopy(sc, 4, ANI_S17_2090);
	scene17_addTargetCopy(sc, 5, ANI_S17_2094);
	scene17_addTargetCopy(sc, 6, ANI_S17_2098);
	scene17_addTargetCopy(sc, 7, ANI_S17_2102);

	g_sightPrevX = g_ani2062->pivotX();
	g_sightPrevY = g_ani2062->pivotY();
	g_sightPrevY += static_cast<int>(g_ani2062->getFullSize().y) / 2;

	g_ani2062->setStatic(ST_S17_2064);

	scene17_followSight();

	AniObject *stone = sc->findAniObjectById(ANI_S17_2071, 0);

	for (int i = 9; i > 0; i--) {
		AniObject *copy = new AniObject(stone);

		copy->setCurStatics(copy->getStatic(ST_S17_2073));
		copy->setCurMovement(nullptr);

		sc->addStaticAni(copy, true);
	}

	if (profile_getScore(g_profile, 1) == 0) {
		g_ani2057->hide();
		g_ani2028->hide();
	}

	g_ani2037->setCurStatics(g_ani2037->getStatic(ST_S17_2041));
	g_ani2037->setCurMovement(nullptr);

	g_ngi->_currentScene = current;
}

} // End of namespace Pilot7

} // End of namespace NGI

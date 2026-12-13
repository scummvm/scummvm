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
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/scenehelp5.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	// consts begin
	MV_AL_PUT_POWDER = 1447,
	MV_AL_FIRE_CANNON = 1453,
	SC_61 = 1456,
	PIC_SC61_BARREL = 1458,
	ANI_SC61_BARREL = 1460,
	ANI_SC61_BRIDGE = 1465,
	ST_SC61_BRIDGE_DOWN = 1468,
	ANI_SC61_CANNON = 1469,
	MV_SC61_CANNON = 1470,
	ANI_SC61_FIRE = 1476,
	QU_SC61_FIRE = 1479,
	ANI_SC61_FITIL = 1483,
	QU_SC61_ENTER_FR_SC63 = 1633,
	TK_SC61_HRS_001 = 2067,
	MSG_FIRE_CANNON = 2524,
	MSG_SHOW_HORSE = 5959,
	PIC_SC61_HRS_BGR = 7530,
	QU_SC61_LOAD = 7568,
	QU_SC61_HORSE = 7569
	// consts end
};

// A message without a name in gameobj.h
enum {
	MSG_START_CANNON = 109
};

// The line of the hero scale (41E6F0 to 41E7C0, static initializers 47F908..47F928)
const double kLineSlope = (-232.0 - -370.0) / (525.0 - 250.0); // 47F928
const double kLineIntercept = -370.0 - 250.0 * kLineSlope; // 47F920
// 47F918: the length of the line
double lineLength() {
	return sqrt((-232.0 - -370.0) * (-232.0 - -370.0) + (525.0 - 250.0) * (525.0 - 250.0));
}

const double kPerpSlope = -kLineSlope; // 47F910
const double kScaleRange = 1.0 - 0.6; // 47F908

MctlGrid *s_grid; // 47F930
AniObject *s_cannon; // 47F938
AniObject *s_fitil; // 47F93C
AniObject *s_fire; // 47F940
AniObject *s_barrel; // 47F944
AniObject *s_bridge; // 47F948
PictureObject *s_barrelPicture; // 47F94C
int s_cannonY; // 47F950: the y of the centre of the cannon
int s_fitilY; // 47F954
int s_barrelY; // 47F958
int s_barrelPictureY; // 47F95C
int s_fireCannon; // 47F960: the cannon was asked to fire
int s_bridgeDown; // 47F964: the grid cells of the bridge are open

// scene61_calcScale (41E7E0): x, y are the two halves of the double that the decompile shows
double scene61_calcScale(int x, int y) {
	double result = 1.0;

	if (x > 205 && y < 385) {
		const double v2 = static_cast<double>(-y) - static_cast<double>(x) * kPerpSlope;
		const int v3 = static_cast<int>(static_cast<int64>((v2 - kLineIntercept) / (kLineSlope - kPerpSlope)));

		if (v3 > 250) {
			const int v4 = static_cast<int>(static_cast<int64>(static_cast<double>(v3) * kPerpSlope + v2));

			result = 1.0 - sqrt((static_cast<double>(v3) - 250.0) * (static_cast<double>(v3) - 250.0)
					+ (static_cast<double>(v4) - -370.0) * (static_cast<double>(v4) - -370.0))
				/ lineLength() * kScaleRange;

			if (result < 0.6)
				return 0.6;
		} else {
			return 1.0;
		}
	}

	return result;
}

// scene61_updateHeroScale (41E8C0)
void scene61_updateHeroScale() {
	const Common::Point pos = g_alesha->getPos();
	const double scale = scene61_calcScale(pos.x, heroYOffset + pos.y);

	g_alesha->_scale = scale;
	g_ngi->_behaviorManager->enableAllQueuesForAni(g_alesha, scale >= 1.0);
}

// scene61_updatePriorities (41E920): x, the y of the feet plus 100, z and movement of Alesha
void scene61_updatePriorities(int x, int y, int z, int movementId) {
	if (movementId == MV_AL_FIRE_CANNON)
		s_cannon->_z = 150;
	else if (movementId == MV_AL_PUT_POWDER)
		s_cannon->_z = 0;
	else if (s_cannonY < y || x >= 462)
		s_cannon->_z = z + 10;
	else
		s_cannon->_z = z - 1;

	if (s_fitil->_flags & 4) {
		int v = z + 10;

		if (s_fitilY >= y)
			v = z - 1;

		s_fitil->_z = v;
		s_fire->_z = v;
	}

	int v;

	if (s_barrelPictureY < y || s_barrelY < y) {
		s_barrelPicture->_z = z + 10;
		v = z + 20;
	} else {
		s_barrelPicture->_z = z - 2;
		v = z - 1;
	}

	s_barrel->_z = v;

	if (!(s_barrel->_flags & 4))
		s_barrelPicture->_z = z - 1;
}

// scene61_fillBridgeGrid (41EA00): the cells under the bridge are free
void scene61_fillBridgeGrid() {
	const Common::Point pos = s_bridge->getPos();
	const Vector2 size = s_bridge->getFullSize();
	const int width = static_cast<int>(size.x);
	const int height = static_cast<int>(size.y);
	const int right = pos.x + width / 2;

	for (int x = pos.x - width / 2; x < right; x += 33) {
		for (int y = pos.y - height / 2; y < pos.y + height / 2; y += 10) {
			if (AniObject_hitTestAlpha(s_bridge, x, y)) {
				const Common::Point cell = s_grid->pointToCell(x, y);

				s_grid->setCell(cell.x, cell.y, 0);
			}
		}
	}
}

} // End of anonymous namespace

// scene61_handler (41EAB0)
int scene61_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	const int message = cmd->_messageNum;

	if (message > MSG_FIRE_CANNON) {
		if (message == MSG_SHOW_HORSE) {
			g_horse = new Horse();
			g_horse->startTalk(-1, TK_SC61_HRS_001, 0);
		}

		return 0;
	}

	if (message == MSG_FIRE_CANNON) {
		s_fireCannon = 1;

		return 0;
	}

	if (message != kMsgUpdate) {
		if (message == MSG_START_CANNON) {
			s_fireCannon = 1;
			s_cannon->startMovement(MV_SC61_CANNON, 100, -1);
		}

		return 0;
	}

	Movement *movement = g_alesha->currMovement();
	const int movementId = movement ? movement->_id : 0;

	scene61_updatePriorities(g_alesha->getPos().x, g_alesha->getPos().y + 100, static_cast<int>(g_alesha->_z), movementId);

	if (s_fireCannon) {
		Movement *cannonMovement = s_cannon->currMovement();

		if (cannonMovement && cannonMovement->_curFrame == 7) {
			runQueue(QU_SC61_FIRE, 0);
			s_fireCannon = 0;
		}
	}

	if (!s_bridgeDown && !s_bridge->currMovement() && s_bridge->_staticsId == ST_SC61_BRIDGE_DOWN) {
		scene61_fillBridgeGrid();
		s_bridgeDown = 1;
	}

	tihon_update(g_tihon);

	if (logicVar_get(kVar_Kovsh) != 1)
		scene62_combineForms();

	glasses_combineInventory();
	scene61_updateHeroScale();

	return 0;
}

// scene61_initScene (41EC80): the entrance is the one of the scene tag, its queue is read
void scene61_initScene(Scene *sc, const Entrance &entrance) {
	const int16 queueId = static_cast<int16>(entrance._queueId);

	if (queueId == QU_SC61_HORSE)
		savegame_setEntrance(QU_SC61_LOAD);

	s_cannon = sc->findAniObjectById(ANI_SC61_CANNON, -1);
	s_fitil = sc->findAniObjectById(ANI_SC61_FITIL, -1);
	s_fire = sc->findAniObjectById(ANI_SC61_FIRE, -1);
	s_barrel = sc->findAniObjectById(ANI_SC61_BARREL, -1);
	s_bridge = sc->findAniObjectById(ANI_SC61_BRIDGE, -1);
	s_barrelPicture = sc->findPictureObjectById(PIC_SC61_BARREL, 0);

	s_cannonY = static_cast<int>(s_cannon->getFullSize().y) / 2 + s_cannon->getPos().y;
	s_fitilY = static_cast<int>(s_fitil->getFullSize().y) / 2 + s_fitil->getPos().y;

	const Common::Point barrelPos = s_barrel->getPos();

	s_barrelY = static_cast<int>(s_barrel->getFullSize().y) / 2 + barrelPos.y;
	s_barrelPictureY = static_cast<int>(s_barrelPicture->_y) + s_barrelPicture->getFullSize().y;
	s_fireCannon = 0;
	s_bridgeDown = s_bridge->_staticsId == ST_SC61_BRIDGE_DOWN;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);

	s_grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));

	if (s_bridgeDown)
		scene61_fillBridgeGrid();

	Scene *previous = g_ngi->_currentScene;

	g_lastForm = 0;
	g_glassesLastLens = 0;
	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = previous;

	tihon_setMotion(g_tihon, MctlCompound_getMotionController(compound, 1));
	tihon_setCellGrid(g_tihon, s_grid);
	tihon_loadScenePositions(g_tihon, SC_61);

	int enable;

	if (queueId == QU_SC61_ENTER_FR_SC63) {
		g_alesha->_scale = 0.6;
		g_alesha->setPos(500, 155);
		enable = 0;
		g_tihonAni->_scale = 0.6;
	} else {
		enable = 1;
		g_alesha->_scale = 1.0;
		g_tihonAni->_scale = 1.0;
	}

	g_ngi->_behaviorManager->enableAllQueuesForAni(g_tihonAni, enable);
	sc->findPictureObjectById(PIC_SC61_HRS_BGR, 0)->_flags &= ~4;
}

} // End of namespace Popovich

} // End of namespace NGI

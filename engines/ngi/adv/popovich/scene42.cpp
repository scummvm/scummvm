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

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"

namespace NGI {

namespace Popovich {

namespace {

// ids of gameobj.h
enum {
	MV_SC42_WASP_FLY_2 = 7718,
	MV_SC42_WASP_FLY_1 = 7715,
	MV_SC42_SUNFL_N = 5420,
	ST_SC42_SUNFL_N = 5421,
	MV_SC42_SUNFL_Y = 5419,
	MV_AL_TAKE_SUNFL = 5387,
	ANI_INV_SUNFL = 5435,
	MV_AL_TURN_PRESS = 5382,
	QU_SC42_OIL_OUT = 5445,
	QU_SC42_OIL_IN = 5394,
	MSG_AL_PRESS = 5441,
	ANI_SC42_PRESS = 5410,
	QU_SC42_PRESS_EMPTY = 5440,
	QU_SC42_PRESS_OUT = 6300,
	QU_SC42_PRESS_IN = 5439,
	MSG_OIL_IN = 7270,
	ANI_INV_KUVSH = 5431,
	PIC_INV_KUVSH_OIL_DESC = 7556,
	ANI_SC42_KUVSH = 5424,
	ANI_SC42_SUNFL = 5416,
	ANI_SC42_SUNFL_IN = 5422,
	ANI_SC42_OIL = 5390,
	PIC_SC42_SC41 = 5415,
	ANI_SC42_WASP = 7714,
	SND_42_015 = 7721
};
// end ids

AniObject *g_kuvsh; // 47F450
AniObject *g_sunflower0; // 47F454
AniObject *g_sunflower1; // 47F458
AniObject *g_sunflower2; // 47F45C
AniObject *g_sunflIn; // 47F460
AniObject *g_oil; // 47F464
AniObject *g_press; // 47F468
AniObject *g_wasps[2]; // 47F46C, 47F470

// rand ()
int randomNumber() {
	return static_cast<int>(g_ngi->_rnd.getRandomNumber(32767));
}

// scene42_updatePriorities (417930)
void scene42_updatePriorities() {
	if (g_alesha->getPos().y >= 380) {
		g_press->_z = 10;
		g_sunflIn->_z = 9;
	} else {
		g_press->_z = -2;
		g_sunflIn->_z = -3;
	}

	if (g_alesha->getPos().y >= 402)
		g_kuvsh->_z = 5;
	else
		g_kuvsh->_z = -2;
}

// scene42_updateWasps (4179B0)
void scene42_updateWasps() {
	int index = g_ngi->_updateTicks & 1;

	if (randomNumber() % 10 == 0) {
		AniObject *wasp = g_wasps[index];

		if (!(wasp->_flags & 4) || g_ngi->_sceneRect.left > wasp->getPosX() || g_ngi->_sceneRect.right < g_wasps[index]->getPosX()) {
			g_wasps[index]->stopMovementClearAnimEx();

			if (index & 1) {
				int x = g_ngi->_sceneRect.left;

				g_wasps[index]->show1(x, randomNumber() % 400, MV_SC42_WASP_FLY_2, 0);
				g_wasps[index]->startAnimEx(MV_SC42_WASP_FLY_2, index + 100, -1, -1);
			} else {
				int x = g_ngi->_sceneRect.right;

				g_wasps[index]->show1(x, randomNumber() % 400, MV_SC42_WASP_FLY_1, 0);
				g_wasps[index]->startAnimEx(MV_SC42_WASP_FLY_1, index + 100, -1, -1);
			}
		}
	}

	for (int i = 0; i < 2; i++) {
		if (!g_wasps[i]->currMovement())
			g_wasps[i]->hide();
	}
}

// scene42_pickSunflowerStep (417AC0)
void scene42_pickSunflowerStep(AniObject *sunflower) {
	const Common::Point pos = sunflower->getPos();
	const int x = pos.x + 2;
	const int y = pos.y + 3;
	const int frame = g_alesha->getCurFrame();

	if (frame == 1)
		sunflower->hide();
	else if (frame == 15)
		sunflower->show1(x, y, MV_SC42_SUNFL_N, 0);
}

// scene42_sunflowerOffscreen (417B10)
void scene42_sunflowerOffscreen(AniObject *sunflower) {
	// guard: the original reads the statics without a test
	if (!sunflower->currStatics() || sunflower->currStatics()->_id != ST_SC42_SUNFL_N)
		return;

	if (g_ngi->_sceneRect.right < sunflower->getPos().x - 15) {
		const Common::Point pos = sunflower->getPos();

		sunflower->show1(pos.x - 4, pos.y - 6, MV_SC42_SUNFL_Y, 0);
	}
}

// scene42_updateSunflowers (417B60)
void scene42_updateSunflowers() {
	Movement *movement = g_alesha->currMovement();

	// guard: the original reads the statics without a test
	if (movement && movement->_id == MV_AL_TAKE_SUNFL && g_alesha->currStatics()) {
		switch (g_alesha->currStatics()->_x) {
		case 751:
			scene42_pickSunflowerStep(g_sunflower0);
			break;
		case 824:
			scene42_pickSunflowerStep(g_sunflower1);
			break;
		case 968:
			scene42_pickSunflowerStep(g_sunflower2);
			break;
		default:
			break;
		}
	}

	scene42_sunflowerOffscreen(g_sunflower0);
	scene42_sunflowerOffscreen(g_sunflower1);
	scene42_sunflowerOffscreen(g_sunflower2);

	if (static_cast<uint16>(getGameLoaderInventory()->getCountItemsWithId(ANI_INV_SUNFL)) == 1)
		logicVar_set(kVar_Podsolnuh, 2);

	if (static_cast<uint16>(getGameLoaderInventory()->getCountItemsWithId(ANI_INV_SUNFL)) == 0)
		logicVar_set(kVar_Podsolnuh, 1);

	movement = g_alesha->currMovement();

	if (movement && movement->_id == MV_AL_TURN_PRESS && movement->_curFrame == 33) {
		if (!(g_kuvsh->_flags & 4))
			Horse::runQueueCopy(QU_SC42_OIL_OUT, 2);

		if (g_kuvsh->_flags & 4)
			Horse::runQueueCopy(QU_SC42_OIL_IN, 2);
	}
}

} // End of anonymous namespace

// scene42_handler (417C80)
int scene42_handler(Command *cmd) {
	int result = 0;

	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum == kMsgUpdate) {
		tihon_update(g_tihon);
		scene42_updatePriorities();
		scene42_updateWasps();

		if (g_heroAni) {
			if (g_heroAni->getPos().x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = -300 - g_ngi->_sceneRect.left + g_heroAni->getPos().x;

			if (g_heroAni->getPos().x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = 300 - g_ngi->_sceneRect.right + g_heroAni->getPos().x;
		}

		result = 1;
		scene42_updateSunflowers();
	} else if (cmd->_messageNum == MSG_AL_PRESS) {
		g_ngi->_currentScene->findAniObjectById(ANI_SC42_PRESS, -1)->_z = -2;

		if (!(g_sunflIn->_flags & 4)) {
			Horse::runQueueCopy(QU_SC42_PRESS_EMPTY, 1);

			return 0;
		}

		if (!(g_kuvsh->_flags & 4))
			Horse::runQueueCopy(QU_SC42_PRESS_OUT, 2);

		if (g_kuvsh->_flags & 4) {
			Horse::runQueueCopy(QU_SC42_PRESS_IN, 2);

			return 0;
		}
	} else if (cmd->_messageNum == MSG_OIL_IN && logicVar_get(kVar_Zamok) == 1) {
		logicVar_set(kVar_Zamok, 2);
		getGameLoaderInventory()->setItemCursorPicture(ANI_INV_KUVSH, PIC_INV_KUVSH_OIL_DESC);

		return 0;
	}

	return result;
}

// scene42_initScene (417E20)
void scene42_initScene(Scene *sc) {
	g_press = sc->findAniObjectById(ANI_SC42_PRESS, -1);
	g_kuvsh = sc->findAniObjectById(ANI_SC42_KUVSH, -1);
	g_sunflower0 = sc->findAniObjectById(ANI_SC42_SUNFL, -1);
	g_sunflIn = sc->findAniObjectById(ANI_SC42_SUNFL_IN, -1);
	g_oil = sc->findAniObjectById(ANI_SC42_OIL, -1);

	g_press->_z = 10;
	g_sunflIn->_z = -3;
	g_kuvsh->_z = -3;
	g_oil->_z = -4;
	sc->findPictureObjectById(PIC_SC42_SC41, 0)->_z = 100;

	g_sunflower1 = new AniObject(g_sunflower0);
	sc->addStaticAni(g_sunflower1, true);
	g_sunflower1->show1(976, 372, MV_SC42_SUNFL_Y, 0);

	g_sunflower2 = new AniObject(g_sunflower0);
	sc->addStaticAni(g_sunflower2, true);
	g_sunflower2->show1(1120, 399, MV_SC42_SUNFL_Y, 0);

	g_sunflower0->_z = 20;
	g_sunflower1->_z = 20;
	g_sunflower2->_z = 20;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	MotionController *motion = MctlCompound_getMotionController(compound, 1);

	tihon_setMotion(g_tihon, motion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, sc->_sceneId);

	Scene *prev = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	motion->attachObject(g_tihonAni);
	g_ngi->_currentScene = prev;

	g_wasps[0] = sc->findAniObjectById(ANI_SC42_WASP, -1);
	g_wasps[0]->_z = -10;

	g_wasps[1] = new AniObject(sc->findAniObjectById(ANI_SC42_WASP, -1));
	sc->addStaticAni(g_wasps[1], true);
	g_wasps[1]->_z = -10;

	const int x = g_ngi->_sceneRect.left + randomNumber() % 800;
	const int y = randomNumber() % 600;

	g_wasps[1]->show1(x, y, MV_SC42_WASP_FLY_2, 0);
	g_wasps[1]->startAnimEx(MV_SC42_WASP_FLY_2, 101, -1, -1);
	sound_playById(SND_42_015, 1, 0, -1);
}

} // End of namespace Popovich

} // End of namespace NGI

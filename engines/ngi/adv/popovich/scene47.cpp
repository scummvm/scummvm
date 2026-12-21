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
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/sound.h"

namespace NGI {

namespace Popovich {

namespace {

// ids of gameobj.h
enum {
	MV_SC47_WASP_FLY_2 = 7287,
	MV_SC47_WASP_FLY_1 = 7285,
	MV_SC47_WASP_OUT_1 = 7295,
	MV_SC47_WASP_OUT_4 = 7298,
	MV_SC47_WASP_IN_1 = 7289,
	MV_SC47_WASP_IN_4 = 7292,
	QU_SC47_TIH_1 = 7067,
	QU_SC47_TIH_2 = 7068,
	QU_SC47_TIH_3 = 7069,
	QU_SC47_TIH_4 = 7070,
	QU_SC47_TIH_5 = 7475,
	QU_SC47_TIH_6 = 7476,
	QU_SC47_GOTO_LIFT = 5798,
	QU_SC47_GOUT_LIFT = 5799,
	MV_AL_TURN_KRAN = 5740,
	MV_TIH_TURN_KRAN = 5743,
	QU_SC47_LIFT_TO_DOWN = 5796,
	MSG_KOST_DOWN = 5725,
	TK_SC47_AL_012 = 7678,
	MSG_LIFT = 5635,
	MSG_HIDE_KOST = 5659,
	QU_SC47_HIDE = 5757,
	QU_SC47_SHOW = 5809,
	MSG_SHOW_TIHON = 7235,
	MSG_TIH_GOTO = 7489,
	MSG_TIH_OUT = 7727,
	QU_SC47_JUMP_TOLUK = 7726,
	QU_SC47_GOUT_LUK = 5806,
	QU_SC47_TALK_1 = 7234,
	QU_SC47_TALK_2 = 7236,
	ANI_SC47_HOLE = 5800,
	SND_47_044 = 7305,
	SND_47_007 = 6091,
	MV_SC47_HOLE_1 = 5801,
	ANI_SC47_FORWARD = 5777,
	MV_SC47_FORWARD_1 = 5778,
	ANI_SC47_PIPE = 5772,
	MV_SC47_PIPE_1 = 5773,
	ANI_SC47_LUK = 5764,
	MV_SC47_LUK_1 = 5765,
	ANI_SC47_WATER = 5748,
	SC_47_FLOWER = 5747,
	MV_SC47_HOLE_2 = 5803,
	MV_SC47_FORWARD_2 = 5780,
	MV_SC47_PIPE_2 = 5775,
	MV_SC47_LUK_2 = 5767,
	MV_SC47_WATER = 5749,
	PIC_SC47_ULEY_2 = 5783,
	PIC_SC47_ULEY_4 = 5785,
	PIC_SC47_ULEY_5 = 5786,
	PIC_SC47_ARR_DN_ACTV = 7273,
	PIC_SC47_ARR_DN_NORM = 7274,
	ANI_SC47_WASP = 7284
};
// end ids

enum {
	kWasps = 28
};

AniObject *g_pipe; // 47F5D0
AniObject *g_water; // 47F5D4
AniObject *g_hole; // 47F5D8
PictureObject *g_hive2; // 47F5DC
PictureObject *g_hive4; // 47F5E0
PictureObject *g_hive5; // 47F5E4
PictureObject *g_arrowActive; // 47F5E8
PictureObject *g_arrowNormal; // 47F5EC
AniObject *g_wasps[kWasps]; // 47F5F0 to 47F65C: 8 for the moves in and out, 20 for the swarm
PSound *g_sound44; // 47F660
PSound *g_sound07; // 47F664

// rand ()
int randomNumber() {
	return static_cast<int>(g_ngi->_rnd.getRandomNumber(32767));
}

// scene47_updateWasps (41AE90)
void scene47_updateWasps() {
	const int swarm = static_cast<uint>(g_ngi->_updateTicks) % 20 + 8;

	if (randomNumber() % 3 == 0) {
		AniObject *wasp = g_wasps[swarm];

		if (!(wasp->_flags & 4) || g_ngi->_sceneRect.left > wasp->getPosX() || g_ngi->_sceneRect.right < g_wasps[swarm]->getPosX()) {
			g_wasps[swarm]->stopMovementClearAnimEx();

			if (swarm % 2 != 0) {
				int x = g_ngi->_sceneRect.left;

				g_wasps[swarm]->show1(x, randomNumber() % 600, MV_SC47_WASP_FLY_2, 0);
				g_wasps[swarm]->startAnimEx(MV_SC47_WASP_FLY_2, swarm + 100, -1, -1);
			} else {
				int x = g_ngi->_sceneRect.right;

				g_wasps[swarm]->show1(x, randomNumber() % 600, MV_SC47_WASP_FLY_1, 0);
				g_wasps[swarm]->startAnimEx(MV_SC47_WASP_FLY_1, swarm + 100, -1, -1);
			}
		}
	}

	const int spot = g_ngi->_updateTicks & 7;

	if (randomNumber() % 5 == 0) {
		AniObject *wasp = g_wasps[spot];

		if (!(wasp->_flags & 4)) {
			switch (spot & 3) {
			case 0:
				wasp->_z = 100;
				g_wasps[spot]->show1(143, 303, MV_SC47_WASP_OUT_1, 0);
				g_wasps[spot]->startMovement(MV_SC47_WASP_OUT_1, spot + 200, -1);
				break;
			case 1:
				wasp->_z = -20;
				g_wasps[spot]->show1(191, 578, MV_SC47_WASP_OUT_4, 0);
				g_wasps[spot]->startMovement(MV_SC47_WASP_OUT_4, spot + 200, -1);
				break;
			case 2:
				wasp->_z = 100;
				g_wasps[spot]->show1(-13, 243, MV_SC47_WASP_IN_1, 0);
				g_wasps[spot]->startMovement(MV_SC47_WASP_IN_1, spot + 200, -1);
				break;
			case 3:
				wasp->_z = -20;
				g_wasps[spot]->show1(-18, 437, MV_SC47_WASP_IN_4, 0);
				g_wasps[spot]->startMovement(MV_SC47_WASP_IN_4, spot + 200, -1);
				break;
			}
		}
	}

	for (int i = 0; i < 8; i++) {
		if (!g_wasps[i]->currMovement() && i != spot)
			g_wasps[i]->hide();
	}
}

// scene47_canShowArrow (41B0F0)
bool scene47_canShowArrow() {
	if (!(g_alesha->_flags & 4) || (g_alesha->_flags & 0x100) || !g_alesha->isIdle())
		return false;

	Statics *statics = g_alesha->currStatics();

	if (!statics || statics->_x != 663 || statics->_y != 87)
		return false;

	if (g_alesha->getPosX() <= 696 || g_alesha->getPosX() >= 746)
		return false;

	if (g_tihonAni->getPosX() <= 582 || g_tihonAni->getPosX() >= 622)
		return false;

	MessageQueue *queue = g_tihonAni->getMessageQueue();

	if (!queue)
		return true;

	const int id = queue->_listId;

	return id != QU_SC47_TIH_1 && id != QU_SC47_TIH_2 && id != QU_SC47_TIH_3 && id != QU_SC47_TIH_4 && id != QU_SC47_TIH_5
		&& id != QU_SC47_TIH_6;
}

// scene47_isArrowHovered (41B1D0)
bool scene47_isArrowHovered(PictureObject *arrow) {
	return (g_arrowNormal->_flags & 4) && arrow->hit(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);
}

// scene47_updateArrows (41B210)
void scene47_updateArrows() {
	if (scene47_canShowArrow())
		g_arrowNormal->setFlags(g_arrowNormal->_flags | 4);
	else
		g_arrowNormal->_flags &= ~4;

	if (scene47_isArrowHovered(g_arrowNormal))
		g_arrowActive->setFlags(g_arrowActive->_flags | 4);
	else
		g_arrowActive->_flags &= ~4;
}

// the priority of b goes below or above a by the middle of the two (41B270, 41B300 from the checks)
void scene47_orderPriority(AniObject *a, VisibleObject *b, int middleA, int middleB) {
	const int zA = static_cast<int>(a->_z);
	const int zB = static_cast<int>(b->_z);

	if (middleA <= middleB) {
		if (zA <= zB)
			b->_z = zA - 1;

		if (static_cast<int>(b->_z) == -1)
			b->_z = -2;
	} else if (zA >= zB) {
		b->_z = zA + 1;

		if (zA == -2)
			b->_z = 0;
	}
}

// scene47_adjustPriority (41B270)
void scene47_adjustPriority(AniObject *a, AniObject *b) {
	if ((a->_flags & 4) && (b->_flags & 4)) {
		const int middleA = a->getPos().y + static_cast<int>(a->getFullSize().y) / 2;
		const int middleB = b->getPos().y + static_cast<int>(b->getFullSize().y) / 2;

		scene47_orderPriority(a, b, middleA, middleB);
	}
}

// scene47_adjustPriorityByPicture (41B300)
void scene47_adjustPriorityByPicture(AniObject *a, PictureObject *picture) {
	if (a->_flags & 4) {
		const int middleA = a->getPos().y + static_cast<int>(a->getFullSize().y) / 2;
		const int bottom = static_cast<int>(picture->_y) + picture->getFullSize().y;

		scene47_orderPriority(a, picture, middleA, bottom);
	}
}

// scene47_updatePriorities (41B390)
void scene47_updatePriorities() {
	if (g_alesha->getPos().y >= 213 || g_alesha->getPos().x <= 630)
		g_alesha->_z = 0;
	else
		g_alesha->_z = 130;

	MessageQueue *queue = g_tihonAni->getMessageQueue();

	if (queue) {
		if (queue->_id == QU_SC47_GOTO_LIFT) {
			if (g_tihonAni->getPos().y < 237 && g_tihonAni->getPos().x > 662) {
				g_tihonAni->_z = 131;

				return;
			}

			g_tihonAni->_z = 0;
		} else if (queue->_id != QU_SC47_GOUT_LIFT) {
			g_tihonAni->_z = 0;
		} else {
			if (g_tihonAni->getPos().y < 210 && g_tihonAni->getPos().x > 630) {
				g_tihonAni->_z = 131;

				return;
			}

			g_tihonAni->_z = 0;
		}
	}

	scene47_adjustPriority(g_alesha, g_tihonAni);
	scene47_adjustPriority(g_alesha, g_pipe);
	scene47_adjustPriority(g_alesha, g_water);
	scene47_adjustPriorityByPicture(g_alesha, g_hive2);
	scene47_adjustPriorityByPicture(g_alesha, g_hive4);
	scene47_adjustPriorityByPicture(g_alesha, g_hive5);
	scene47_adjustPriorityByPicture(g_tihonAni, g_hive4);

	Movement *movement = g_alesha->currMovement();

	if (movement && movement->_id == MV_AL_TURN_KRAN)
		g_pipe->_z = g_alesha->_z + 2;

	movement = g_tihonAni->currMovement();

	if (movement && movement->_id == MV_TIH_TURN_KRAN)
		g_pipe->_z = g_tihonAni->_z + 2;
}

// scene47_markAleshaInLift (41B550)
void scene47_markAleshaInLift() {
	if (g_alesha->_messageQueueId > 0) {
		MessageQueue *queue = g_alesha->getMessageQueue();

		if (queue && queue->_id == QU_SC47_LIFT_TO_DOWN)
			g_alesha->setFlags(g_alesha->_flags | 0x100);
	}
}

} // End of anonymous namespace

// scene47_update (41B590): the frame callback
void scene47_update() {
	scene47_updateArrows();

	if (logicVar_get(kVar_Voda) == 2)
		scene47_updateWasps();
}

// sceneHandler47 (41B5B0)
int sceneHandler47(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	const int msg = cmd->_messageNum;

	if (msg <= MSG_KOST_DOWN) {
		switch (msg) {
		case kMsgLButtonDown:
			keg_aleshaComment(TK_SC47_AL_012);

			return 0;
		case kMsgUpdate:
			scene47_updatePriorities();
			keg_updateInventory();
			scene47_markAleshaInLift();

			return 0;
		case MSG_LIFT:
			Horse::runQueueCopy(QU_SC47_LIFT_TO_DOWN, 0);

			return 0;
		case MSG_HIDE_KOST:
			Horse::runQueueCopy(QU_SC47_HIDE, 1);

			return 0;
		case MSG_KOST_DOWN:
			Horse::runQueueCopy(QU_SC47_SHOW, 1);

			return 0;
		default:
			return 0;
		}
	}

	if (msg != MSG_SHOW_TIHON) {
		if (msg == MSG_TIH_GOTO) {
			g_tihonAni->stopQueue();

			return 0;
		}

		if (msg == MSG_TIH_OUT && g_tihonAni->_messageQueueId <= 0 && (g_tihonAni->_flags & 4)) {
			Horse::runQueueCopy(QU_SC47_JUMP_TOLUK, 1);

			return 0;
		}

		return 0;
	}

	if (logicVar_get(kVar_Voda) != 1) {
		Horse::runQueueCopy(QU_SC47_GOUT_LUK, 0);

		return 0;
	}

	if (randomNumber() % 2 == 0)
		Horse::runQueueCopy(QU_SC47_TALK_1, 0);
	else
		Horse::runQueueCopy(QU_SC47_TALK_2, 0);

	return 0;
}

// scene47_initScene (41B6F0)
void scene47_initScene(Scene *sc) {
	g_hole = sc->findAniObjectById(ANI_SC47_HOLE, -1);
	g_hole->_z = 40;
	g_sound44 = sound_findById(SND_47_044);
	g_sound07 = sound_findById(SND_47_007);

	if (logicVar_get(kVar_Voda) == 1) {
		logicVar_set(kVar_Ulej, 1);
		logicVar_set(kVar_Kryshka_ulya, 1);
		logicVar_set(kVar_Truba, 2);

		if (logicVar_get(kVar_Lyuk) == 0)
			logicVar_set(kVar_Lyuk, 1);

		if (logicVar_get(kVar_Kryshka_lyuka) == 1 || logicVar_get(kVar_Kryshka_lyuka) == 0)
			logicVar_set(kVar_Kryshka_lyuka, 2);

		logicVar_set(kVar_Lom, 2);
	}

	if (logicVar_get(kVar_Voda) == 1 || logicVar_get(kVar_Voda) == 0) {
		if (logicVar_get(kVar_Voda) == 0) {
			logicVar_set(kVar_Ulej, 1);
			logicVar_set(kVar_Kryshka_ulya, 1);
			logicVar_set(kVar_Truba, 2);
			logicVar_set(kVar_Lyuk, 1);
			logicVar_set(kVar_Kryshka_lyuka, 1);
			logicVar_set(kVar_Lom, 1);
		}

		sc->findAniObjectById(ANI_SC47_HOLE, -1)->show1(644, 168, MV_SC47_HOLE_1, 0);
		sc->findAniObjectById(ANI_SC47_FORWARD, -1)->show1(400, 490, MV_SC47_FORWARD_1, 0);
		sc->findAniObjectById(ANI_SC47_PIPE, -1)->show1(213, 350, MV_SC47_PIPE_1, 0);
		sc->findAniObjectById(ANI_SC47_LUK, -1)->show1(500, 338, MV_SC47_LUK_1, 0);
		sc->findAniObjectById(ANI_SC47_WATER, -1)->hide();
	} else {
		scene_loadBackgroundTiles(sc->_sceneId, SC_47_FLOWER);

		// guard: the sounds are played without a test
		if (g_sound07)
			g_sound07->play(1, 0, -1);

		if (g_sound44)
			g_sound44->play(1, 0, -1);

		if (logicVar_get(kVar_Ulej) != 3)
			logicVar_set(kVar_Ulej, 2);

		if (logicVar_get(kVar_Kryshka_ulya) != 3)
			logicVar_set(kVar_Kryshka_ulya, 2);

		logicVar_set(kVar_Truba, 1);
		logicVar_set(kVar_Lyuk, 0);
		logicVar_set(kVar_Kryshka_lyuka, 3);
		logicVar_set(kVar_Alesha, 17);

		sc->findAniObjectById(ANI_SC47_HOLE, -1)->show1(647, 171, MV_SC47_HOLE_2, 0);
		sc->findAniObjectById(ANI_SC47_FORWARD, -1)->show1(400, 476, MV_SC47_FORWARD_2, 0);
		sc->findAniObjectById(ANI_SC47_PIPE, -1)->show1(214, 354, MV_SC47_PIPE_2, 0);
		sc->findAniObjectById(ANI_SC47_LUK, -1)->show1(500, 342, MV_SC47_LUK_2, 0);
		sc->findAniObjectById(ANI_SC47_WATER, -1)->show1(277, 357, MV_SC47_WATER, 0);
	}

	const int flowing = logicVar_getState(kVar_Voda, kS4_StateTechet);

	if (logicVar_get(kVar_Voda) == flowing) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);
	}

	g_pipe = sc->findAniObjectById(ANI_SC47_PIPE, -1);
	g_water = sc->findAniObjectById(ANI_SC47_WATER, -1);
	g_hive2 = sc->findPictureObjectById(PIC_SC47_ULEY_2, 0);
	g_hive4 = sc->findPictureObjectById(PIC_SC47_ULEY_4, 0);
	g_hive5 = sc->findPictureObjectById(PIC_SC47_ULEY_5, 0);
	g_arrowActive = sc->findPictureObjectById(PIC_SC47_ARR_DN_ACTV, 0);
	g_arrowNormal = sc->findPictureObjectById(PIC_SC47_ARR_DN_NORM, 0);
	g_arrowActive->_z = -60;
	g_arrowNormal->_z = -50;
	g_arrowActive->setPos(530, 218);
	g_arrowNormal->setPos(530, 218);
	g_arrowActive->_flags &= ~4;
	g_arrowNormal->_flags &= ~4;

	g_wasps[0] = sc->findAniObjectById(ANI_SC47_WASP, -1);

	for (int i = 1; i < kWasps; i++) {
		g_wasps[i] = new AniObject(sc->findAniObjectById(ANI_SC47_WASP, -1));
		sc->addStaticAni(g_wasps[i], true);

		if (i >= 8 && logicVar_get(kVar_Voda) == 2) {
			const int x = randomNumber() % 800;
			const int y = randomNumber();

			if (i % 2 != 0) {
				g_wasps[i]->show1(x, y % 600, MV_SC47_WASP_FLY_2, 0);
				g_wasps[i]->startAnimEx(MV_SC47_WASP_FLY_2, i + 100, -1, -1);
			} else {
				g_wasps[i]->show1(x, y % 600, MV_SC47_WASP_FLY_1, 0);
				g_wasps[i]->startAnimEx(MV_SC47_WASP_FLY_1, i + 100, -1, -1);
			}
		}
	}

	keg_loadState();
}

} // End of namespace Popovich

} // End of namespace NGI

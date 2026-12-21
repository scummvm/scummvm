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
#include "ngi/interaction.h"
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
	QU_SC45_TIH_1 = 7059,
	QU_SC45_TIH_2 = 7060,
	QU_SC45_TIH_3 = 7061,
	QU_SC45_TIH_4 = 7062,
	QU_SC45_TIH_5 = 7471,
	QU_SC45_TIH_6 = 7472,
	QU_SC45_LIFT_TO_UP = 5601,
	QU_SC45_LIFT_TO_DOWN = 5629,
	MV_AL_KOST_DOWN = 5596,
	MV_AL_KOST_UP = 5595,
	MV_AL_BREAK_LEVER = 5597,
	PIC_SC45_ARR_UP_ACTV = 7257,
	PIC_SC45_ARR_DN_ACTV = 7259,
	QU_SC45_GOUT_LIFT = 5638,
	MSG_HIDE_KOST = 5659,
	TK_SC45_AL_003 = 7674,
	MSG_LIFT = 5635,
	MSG_KOST_UP = 5724,
	MV_SC45_KOST_UP = 5611,
	MSG_KOST_DOWN = 5725,
	MV_SC45_KOST_DOWN = 5613,
	MSG_TIH_GOTO = 7489,
	QU_SC45_GOTO_LIFT = 5634,
	ANI_SC45_LIFT = 5581,
	ANI_SC45_KOST = 5608,
	PIC_SC45_ARR_DN_NORM = 7258,
	PIC_SC45_ARR_UP_NORM = 7256,
	ANI_TIHON = 400,
	ANI_ALESHA = 317
};
// end ids

AniObject *g_lift; // 47F538
AniObject *g_kost; // 47F53C
PictureObject *g_arrowUpActive; // 47F540
PictureObject *g_arrowUpNormal; // 47F544
PictureObject *g_arrowDownActive; // 47F548
PictureObject *g_arrowDownNormal; // 47F54C

// scene45_canShowLiftArrows (419020)
bool scene45_canShowLiftArrows() {
	if (!(g_alesha->_flags & 4) || (g_alesha->_flags & 0x100) || !g_alesha->isIdle())
		return false;

	Statics *statics = g_alesha->currStatics();

	if (!statics || statics->_x != 575 || statics->_y != 219)
		return false;

	if (g_alesha->getPosX() <= 618 || g_alesha->getPosX() >= 658)
		return false;

	if (logicVar_get(kVar_Lift) != 1 && logicVar_get(kVar_Lift) != 5)
		return false;

	MessageQueue *queue = g_tihonAni->getMessageQueue();

	if (!queue)
		return true;

	const int id = queue->_listId;

	return id != QU_SC45_TIH_1 && id != QU_SC45_TIH_2 && id != QU_SC45_TIH_3 && id != QU_SC45_TIH_4 && id != QU_SC45_TIH_5
		&& id != QU_SC45_TIH_6;
}

// scene45_isArrowHovered (419100)
bool scene45_isArrowHovered(PictureObject *arrow) {
	return (g_arrowDownNormal->_flags & 4) && arrow->hit(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);
}

// scene45_updateArrows (419140)
void scene45_updateArrows() {
	if (scene45_canShowLiftArrows()) {
		g_arrowDownNormal->setFlags(g_arrowDownNormal->_flags | 4);
		g_arrowUpNormal->setFlags(g_arrowUpNormal->_flags | 4);
	} else {
		g_arrowDownNormal->_flags &= ~4;
		g_arrowUpNormal->_flags &= ~4;
	}

	if (scene45_isArrowHovered(g_arrowDownNormal))
		g_arrowDownActive->setFlags(g_arrowDownNormal->_flags | 4);
	else
		g_arrowDownActive->_flags &= ~4;

	if (scene45_isArrowHovered(g_arrowUpNormal))
		g_arrowUpActive->setFlags(g_arrowUpNormal->_flags | 4);
	else
		g_arrowUpActive->_flags &= ~4;
}

// scene45_markAleshaInLift (419200)
void scene45_markAleshaInLift() {
	if (g_alesha->_messageQueueId > 0) {
		MessageQueue *queue = g_alesha->getMessageQueue();

		if (queue && (queue->_id == QU_SC45_LIFT_TO_UP || queue->_id == QU_SC45_LIFT_TO_DOWN))
			g_alesha->setFlags(g_alesha->_flags | 0x100);
	}
}

// scene45_updateTihonPriority (419260)
void scene45_updateTihonPriority() {
	if (g_alesha->getPos().y > 375)
		g_tihonAni->_z = 1;

	if (g_alesha->getPos().y < 375)
		g_tihonAni->_z = -5;

	if (g_alesha->getPos().x > 610 && g_alesha->getPos().x < 660 && g_alesha->getPos().y > 291 && g_alesha->getPos().y < 351)
		g_tihonAni->_z = 1;

	if (g_tihonAni->getPosX() > 584 && g_tihonAni->getPosX() < 644)
		g_tihonAni->_z = 1;

	Movement *movement = g_alesha->currMovement();

	if (movement) {
		const int id = movement->_id;

		if (id == MV_AL_KOST_DOWN || id == MV_AL_KOST_UP || id == MV_AL_BREAK_LEVER)
			g_tihonAni->_z = 1;
	}
}

// scene45_abortTihonWalk (419360)
void scene45_abortTihonWalk() {
	if (g_alesha->getPosX() <= 618 || g_alesha->getPosX() >= 658)
		return;

	if (g_tihonAni->getPosX() <= 584 || g_tihonAni->getPosX() >= 644)
		return;

	MessageQueue *queue = g_alesha->getMessageQueue();

	if (!queue)
		return;

	bool found = false;
	const int count = queue->getCount();

	for (int i = 0; i < count; i++) {
		Command *cmd = queue->getCommandByIndex(i);

		if (cmd->_cmd == kCmdStartSliding)
			found = true;

		if (cmd->_cmd == kCmdObjectInteraction) {
			if (cmd->_x == PIC_SC45_ARR_UP_ACTV || cmd->_x == PIC_SC45_ARR_DN_ACTV)
				found = false;
		}
	}

	if (count > 0 && found) {
		g_tihonAni->stopQueue();
		Horse::runQueueCopy(QU_SC45_GOUT_LIFT, 300);
	}
}

} // End of anonymous namespace

// scene45_handler (419440)
int scene45_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	const int msg = cmd->_messageNum;

	if (msg <= MSG_HIDE_KOST) {
		switch (msg) {
		case MSG_HIDE_KOST:
			g_kost->hide();

			return 0;
		case kMsgLButtonDown:
			keg_aleshaComment(TK_SC45_AL_003);

			return 0;
		case kMsgUpdate:
			scene45_updateTihonPriority();
			scene45_markAleshaInLift();
			keg_updateInventory();
			scene45_updateArrows();
			scene45_abortTihonWalk();

			return 0;
		default:
			break;
		}

		if (msg == MSG_LIFT && logicVar_get(kVar_Alesha) == 13) {
			logicVar_set(kVar_Krasnaya_peschera, 1);

			return 0;
		}

		return 0;
	}

	if (msg == MSG_KOST_UP) {
		g_kost->show1(541, 281, MV_SC45_KOST_UP, 0);

		return 0;
	}

	if (msg == MSG_KOST_DOWN) {
		g_kost->show1(538, 319, MV_SC45_KOST_DOWN, 0);

		return 0;
	}

	if (msg != MSG_TIH_GOTO || g_tihonAni->getPosX() <= 484 || g_tihonAni->getPosX() >= 544)
		return 0;

	Scene *scene = g_ngi->_currentScene;
	MessageQueue *liftUp = scene->findMessageQueue(QU_SC45_LIFT_TO_UP);
	Command *queueCmd = new Command();

	queueCmd->_cmd = kCmdQueue;
	queueCmd->_messageNum = QU_SC45_GOTO_LIFT;
	queueCmd->_wait = 1;

	// guard: the queues of the scene are used without a test
	if (liftUp)
		liftUp->addCommandToFront(queueCmd);

	MessageQueue *liftDown = scene->findMessageQueue(QU_SC45_LIFT_TO_DOWN);

	if (liftDown)
		liftDown->addCommandToFront(queueCmd);

	g_tihonAni->stopQueue();

	return 0;
}

// scene45_initScene (419650)
void scene45_initScene(Scene *sc) {
	g_lift = sc->findAniObjectById(ANI_SC45_LIFT, -1);
	g_kost = sc->findAniObjectById(ANI_SC45_KOST, -1);

	if (logicVar_get(kVar_Lift) == 0)
		logicVar_set(kVar_Lift, 4);

	if (logicVar_get(kS4_VarSteluLifta) == 0)
		logicVar_set(kS4_VarSteluLifta, 2);

	g_arrowDownActive = sc->findPictureObjectById(PIC_SC45_ARR_DN_ACTV, 0);
	g_arrowDownNormal = sc->findPictureObjectById(PIC_SC45_ARR_DN_NORM, 0);
	g_arrowUpActive = sc->findPictureObjectById(PIC_SC45_ARR_UP_ACTV, 0);
	g_arrowUpNormal = sc->findPictureObjectById(PIC_SC45_ARR_UP_NORM, 0);
	g_arrowDownActive->_flags &= ~4;
	g_arrowDownNormal->_flags &= ~4;
	g_arrowUpActive->_flags &= ~4;
	g_arrowUpNormal->_flags &= ~4;
	g_arrowDownActive->_z = -50;
	g_arrowDownNormal->_z = -50;
	g_arrowUpActive->_z = -50;
	g_arrowUpNormal->_z = -50;

	keg_loadState();

	const int flowing = logicVar_getState(kVar_Voda, kS4_StateTechet);

	if (logicVar_get(kVar_Voda) == flowing) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, false);
		music_setTrackEnabled(2, true);
	}

	if (logicVar_get(kVar_Krasnaya_peschera) == 1) {
		Interact *interaction = getGameLoaderInteractionController()->findInteraction(ANI_TIHON, ANI_ALESHA, 0);

		if (interaction)
			interaction->_objectId = 0;
	} else {
		Interact *interaction = getGameLoaderInteractionController()->findInteraction(0, ANI_ALESHA, 0);

		if (interaction)
			interaction->_objectId = ANI_TIHON;
	}
}

} // End of namespace Popovich

} // End of namespace NGI

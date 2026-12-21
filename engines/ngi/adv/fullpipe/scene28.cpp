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

#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/constants.h"

#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/statics.h"

#include "ngi/interaction.h"
#include "ngi/behavior.h"
#include "ngi/adv/fullpipe/floaters.h"

namespace NGI {

namespace Fullpipe {

void scene28_initScene(Scene *sc) {
	g_vars->scene28_fliesArePresent = true;
	g_vars->scene28_beardedDirection = true;
	g_vars->scene28_darkeningObject = nullptr;
	g_vars->scene28_lighteningObject = nullptr;
	g_vars->scene28_headDirection = false;
	g_vars->scene28_headBeardedFlipper = false;
	g_vars->scene28_lift6inside = false;

	g_ngi->_floaters->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_28"));

	g_ngi->initArcadeKeys("SC_28");
}

int scene28_updateCursor() {
	g_ngi->updateCursorCommon();
	if (g_ngi->_objectIdAtCursor == ANI_LIFT || g_ngi->_objectIdAtCursor == ANI_LIFT_28)
		if (g_ngi->_cursorId == PIC_CSR_DEFAULT)
			g_ngi->_cursorId = PIC_CSR_ITN;

	return g_ngi->_cursorId;
}

void sceneHandler28_lift1ShowAfter() {
	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_MAN_28);

	g_ngi->_aniMan->setCurStatics(g_ngi->_aniMan->getStatic(ST_MAN_SIT|0x4000));
	g_ngi->_aniMan->setPos(ani->pivotX() + 7, ani->pivotY());
	g_ngi->_aniMan->_z = ani->_z;
	g_ngi->_aniMan->show1(-1, -1, -1, 0);
}

void sceneHandler28_makeFaces(Command *cmd) {
	g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK4, 0)->_flags &= 0xFFFB;

	g_vars->scene28_lighteningObject = nullptr;

	MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(cmd->_parId);
	if (mq) {
		int frames[5];

		frames[0] = MV_WMN28_IN_1;
		frames[1] = MV_WMN28_IN_2;
		frames[2] = MV_WMN28_IN_3;
		frames[3] = MV_WMN28_IN_4;
		frames[4] = MV_WMN28_IN_5;

		for (int i = 0; i < 5; i++) {
			int pos;

			while (frames[pos = g_ngi->_rnd.getRandomNumber(4)] == 0)
				;

			mq->getCommandByIndex(i)->_messageNum = frames[pos];

			frames[pos] = 0;
		}
	}
}

void sceneHandler28_trySecondaryPers() {
	MessageQueue *mq;
	int x;

	if (g_vars->scene28_headBeardedFlipper) {
		if (g_vars->scene28_beardedDirection) {
			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_BRD28_GOR), 0, 1);

			mq->getCommandByIndex(0)->_x = g_ngi->_sceneRect.left - 20;
			mq->getCommandByIndex(0)->_param = 1;
			mq->setObjectCopy(-1, 1);
			mq->run(nullptr);

			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_BRD28_GOR), 0, 1);

			mq->getCommandByIndex(0)->_x = g_ngi->_sceneRect.left - 40;
			mq->getCommandByIndex(0)->_y += 20;
			mq->getCommandByIndex(0)->_param = 2;
			mq->setObjectCopy(-1, 2);
			mq->run(nullptr);

			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_BRD28_GOR), 0, 1);

			x = g_ngi->_sceneRect.left - 60;
		} else {
			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_BRD28_GOL), 0, 1);

			mq->getCommandByIndex(0)->_x = g_ngi->_sceneRect.right + 20;
			mq->getCommandByIndex(0)->_param = 1;
			mq->setObjectCopy(-1, 1);
			mq->run(nullptr);

			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_BRD28_GOL), 0, 1);

			mq->getCommandByIndex(0)->_x = g_ngi->_sceneRect.right + 40;
			mq->getCommandByIndex(0)->_y += 20;
			mq->getCommandByIndex(0)->_param = 2;
			mq->setObjectCopy(-1, 2);
			mq->run(nullptr);

			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_BRD28_GOL), 0, 1);

			x = g_ngi->_sceneRect.right + 60;
		}

		mq->getCommandByIndex(0)->_x = x;
		mq->getCommandByIndex(0)->_y += 40;
		mq->getCommandByIndex(0)->_param = 3;
		mq->setObjectCopy(-1, 3);
		mq->run( nullptr);

		g_vars->scene28_beardedDirection = !g_vars->scene28_beardedDirection;
	} else {
		if (g_vars->scene28_headDirection) {
			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_GLV28_GOR), 0, 1);

			x = g_ngi->_sceneRect.left - 40;
		} else {
			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_GLV28_GOL), 0, 1);

			x = g_ngi->_sceneRect.right + 40;
		}

		mq->getCommandByIndex(0)->_x = x;
		mq->run(nullptr);

		g_vars->scene28_headDirection = !g_vars->scene28_headDirection;
	}

	g_vars->scene28_headBeardedFlipper = !g_vars->scene28_headBeardedFlipper;
}

void sceneHandler28_turnOn2() {
	if (g_vars->scene28_fliesArePresent) {
		g_ngi->_floaters->addFly(g_ngi->_currentScene, 1013, 329, 60, 4);

		g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].idleTicks = 30;
		g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].countdown = g_ngi->_rnd.getRandomNumber(12) + 12;

		g_ngi->_floaters->addFly(g_ngi->_currentScene, 1074, 311, 60, 4);

		g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].idleTicks = 30;
		g_ngi->_floaters->_flies[g_ngi->_floaters->_flies.size() - 1].countdown = g_ngi->_rnd.getRandomNumber(12) + 12;
	}

	g_vars->scene28_fliesArePresent = false;
}

void sceneHandler28_startWork1() {
	debugC(2, kDebugSceneLogic, "scene28: startWork");

	g_ngi->_aniMan->hide();

	AniObject *man = g_ngi->_currentScene->findAniObjectByCopy(ANI_MAN_28);

	man->setCurStatics(man->getStatic(ST_MAN28_RIGHT));
	man->setPos(g_ngi->_aniMan->pivotX(), g_ngi->_aniMan->pivotY());
	man->_z = g_ngi->_aniMan->_z;
	man->show1(-1, -1, -1, 0);

	runQueue(QU_SC28_LIFT1_WORK, 1);
}

void sceneHandler28_lift0Start() {
	runQueue(QU_SC28_LIFT0_START, 1);
}

void sceneHandler28_lift1Start() {
	g_ngi->_aniMan->_flags |= 0x100;

	g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 0);

	runQueue(QU_SC28_LIFT1_START, 1);
}

void sceneHandler28_lift2Start() {
	runQueue(QU_SC28_LIFT2_START, 1);
}

void sceneHandler28_lift3Start() {
	runQueue(QU_SC28_LIFT3_START, 1);
}

void sceneHandler28_lift4Start() {
	g_ngi->_aniMan->_flags |= 0x100;

	g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 0);

	runQueue(QU_SC28_WMN_START, 1);
}

void sceneHandler28_lift5Start() {
	runQueue(QU_SC28_LIFT5_START, 1);
}

void sceneHandler28_lift6Start() {
	g_ngi->_aniMan->_flags |= 0x100;

	g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 0);

	AniObject *woman = g_ngi->_currentScene->findAniObjectByCopy(ANI_TIOTIA);

	if (woman && (woman->_flags & 4))
		runQueue(QU_SC28_LIFT6_START2, 1);
	else
		runQueue(QU_SC28_LIFT6_START, 1);
}

void sceneHandler28_clickLift(int numLift) {
	int x = 0;

	debugC(2, kDebugSceneLogic, "scene28: clickLift(%d)", numLift);

	switch (numLift) {
	case 0: x = 600; break;
	case 1: x = 824; break;
	case 2: x = 1055; break;
	case 3: x = 1286; break;
	case 4: x = 1517; break;
	case 5: x = 1748; break;
	case 6: x = 1979; break;
	default: break;
	}

	if (abs(x - g_ngi->_aniMan->pivotX()) > 1 || abs(472 - g_ngi->_aniMan->pivotY()) > 1
		|| g_ngi->_aniMan->currMovement()
		|| g_ngi->_aniMan->currStatics()->_id != ST_MAN_UP) {
		debugC(2, kDebugSceneLogic, "scene28: clickLift: overwrite");

		MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, x, 472, 1, ST_MAN_UP);
		if (mq) {
			Command *ex = new Command(0, kCmdMessage, MSG_SC28_CLICKLIFT, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 3;
			ex->_param = numLift;

			mq->addCommandToEnd(ex);

			postExCommand(g_ngi->_aniMan->_id, 2, x, 472, 0, -1);
		}
	} else {
		switch (numLift) {
		case 0:
			sceneHandler28_lift0Start();
			break;
		case 1:
			sceneHandler28_lift1Start();
			break;
		case 2:
			sceneHandler28_lift2Start();
			break;
		case 3:
			sceneHandler28_lift3Start();
			break;
		case 4:
			sceneHandler28_lift4Start();
			break;
		case 5:
			sceneHandler28_lift5Start();
			break;
		case 6:
			sceneHandler28_lift6Start();
			break;
		default:
			break;
		}
	}
}

int sceneHandler28(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC28_LIFT6MUSIC:
		g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_28"), "MUSIC_TIOTIA", 1);
		break;

	case MSG_SC28_LIFT6INSIDE:
		g_vars->scene28_lift6inside = true;
		break;

	case MSG_SC28_LIFT1_SHOWAFTER:
		sceneHandler28_lift1ShowAfter();
		break;

	case MSG_SC28_MAKEFACES:
		sceneHandler28_makeFaces(cmd);
		break;

	case MSG_SC28_TRYVTORPERS:
		sceneHandler28_trySecondaryPers();
		break;

	case MSG_SC28_TURNOFF_0:
		g_vars->scene28_lighteningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK0, 0);
		g_vars->scene28_lighteningObject->_flags |= 4;
		break;

	case MSG_SC28_TURNON_0:
		g_vars->scene28_darkeningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK0, 0);
		break;

	case MSG_SC28_TURNON_1:
		g_vars->scene28_darkeningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK1, 0);
		break;

	case MSG_SC28_TURNOFF_1:
		g_vars->scene28_lighteningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK1, 0);
		g_vars->scene28_lighteningObject->_flags |= 4;
		break;

	case MSG_SC28_TURNON_2:
		g_vars->scene28_darkeningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK2, 0);
		sceneHandler28_turnOn2();
		break;

	case MSG_SC28_TURNOFF_2:
		g_vars->scene28_lighteningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK2, 0);
		g_vars->scene28_lighteningObject->_flags |= 4;
		break;

	case MSG_SC28_TURNON_3:
		g_vars->scene28_darkeningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK3, 0);
		break;

	case MSG_SC28_TURNOFF_3:
		g_vars->scene28_lighteningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK3, 0);
		g_vars->scene28_lighteningObject->_flags |= 4;
		break;

	case MSG_SC28_TURNON_4:
		g_vars->scene28_darkeningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK4, 0);
		break;

	case MSG_SC28_TURNOFF_4:
		g_vars->scene28_lighteningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK4, 0);
		g_vars->scene28_lighteningObject->_flags |= 4;
		break;

	case MSG_SC28_TURNON_6:
		g_vars->scene28_darkeningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK6, 0);
		break;

	case MSG_SC28_TURNOFF_6:
		g_vars->scene28_lighteningObject = g_ngi->_currentScene->findPictureObjectById(PIC_SC28_DARK6, 0);
		g_vars->scene28_lighteningObject->_flags |= 4;
		break;

	case MSG_SC28_STARTWORK1:
		sceneHandler28_startWork1();
		break;

	case MSG_SC28_CLICKLIFT:
		sceneHandler28_clickLift(cmd->_param);
		break;

	case MSG_SC28_ENDLIFT1:
	case MSG_SC28_ENDLIFT6:
	case MSG_SC28_ENDCABIN:
		g_ngi->_behaviorManager->enableAllQueuesForAni(g_ngi->_aniMan, 1);
		g_ngi->_aniMan->_flags &= 0xFEFF;
		break;

	case kMsgLButtonDown:
		{
			if (g_vars->scene28_lift6inside) {
				runQueueByIdWithAni(g_ngi->_aniMan, QU_SC28_LIFT6_END, 1);

				g_ngi->playTrack(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_28"), "MUSIC", 1);

				g_vars->scene28_lift6inside = false;
			}

			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (ani)
				if (ani->_id == ANI_LIFT || ani->_id == ANI_LIFT_28 ) {
					sceneHandler28_clickLift(ani->_copyId);

					cmd->_cmd = kCmdNone;
					break;
				}

			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
						|| (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0))
						g_ngi->processArcade(cmd);
				}
			}
		}
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			if (x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;

			g_ngi->sceneAutoScrolling();
		}

		if (g_vars->scene28_darkeningObject) {
			if (g_vars->scene28_darkeningObject->_picture->getAlpha() > 10) {
				g_vars->scene28_darkeningObject->_picture->setAlpha(g_vars->scene28_darkeningObject->_picture->getAlpha() - 10);
			} else {
				g_vars->scene28_darkeningObject->_flags &= 0xFFFB;

				g_vars->scene28_darkeningObject = nullptr;
			}
		}

		if (g_vars->scene28_lighteningObject) {
			if (g_vars->scene28_lighteningObject->_picture->getAlpha() < 0xF9u) {
				g_vars->scene28_lighteningObject->_picture->setAlpha(g_vars->scene28_lighteningObject->_picture->getAlpha() + 6);
			} else {
				g_vars->scene28_lighteningObject->_picture->setAlpha(0xff);

				g_vars->scene28_lighteningObject = nullptr;
			}
		}

		g_ngi->_floaters->onUpdate();

		for (uint i = 0; i < g_ngi->_floaters->_flies.size(); i++)
			if (g_ngi->_floaters->_flies[i].idleTicks == 1)
				g_ngi->_floaters->_flies[i].ani->_z = 15;

		g_ngi->_behaviorManager->update();

		g_ngi->startSceneTrack();

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI

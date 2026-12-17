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


namespace NGI {

namespace Fullpipe {

void scene16_initScene(Scene *sc) {
	g_vars->scene16_figures.clear();
	g_vars->scene16_walkingBoy = nullptr;
	g_vars->scene16_walkingGirl = nullptr;
	g_vars->scene16_walkingCount = 200;
	g_vars->scene16_wire = sc->findAniObjectByCopy(ANI_WIRE16);
	g_vars->scene16_mug = sc->findAniObjectByCopy(ANI_MUG);
	g_vars->scene16_jettie = sc->findAniObjectByCopy(ANI_JETTIE);
	g_vars->scene16_boot = sc->findAniObjectByCopy(ANI_BOOT_16);
	g_vars->scene16_girlIsLaughing = false;
	g_vars->scene16_sound = SND_16_034;

	if (g_ngi->getStateId(sO_Bridge) == g_ngi->getStateValue(sO_Bridge, sO_Convoluted)) {
		g_vars->scene16_placeIsOccupied = true;

		AniObject *boy[2];
		boy[0] = sc->findAniObjectByCopy(ANI_BOY);
		boy[0]->loadMovements();

		boy[1] = new AniObject(boy[0]);
		sc->addStaticAni(boy[1], 1);

		int idx = 0;

		for (int i = 0; i < 3; i++) {
			g_vars->scene16_figures.push_back(boy[idx]);

			idx++;

			if (idx > 1)
				idx = 0;
		}

		g_vars->scene16_figures.push_back(sc->findAniObjectByCopy(ANI_GIRL));

		for (int i = 0; i < 4; i++) {
			g_vars->scene16_figures.push_back(boy[idx]);

			idx++;

			if (idx > 1)
				idx = 0;
		}
	} else {
		g_ngi->setState(sO_Girl, g_ngi->getStateValue(sO_Girl, sO_IsSwinging));

		g_vars->scene16_placeIsOccupied = false;

		AniObject *ani = new AniObject(g_ngi->findScene(SC_COMMON)->findAniObjectByCopy(ANI_BEARDED_CMN));
		ani->setCurMovement(nullptr);
		ani->setCurStatics(ani->_staticsList[0]);
		sc->addStaticAni(ani, 1);
	}

	if (g_ngi->getStateId(sO_Girl) == g_ngi->getStateValue(sO_Girl, sO_IsLaughing)) {
		AniObject *girl = sc->findAniObjectByCopy(ANI_GIRL);

		girl->show1(554, 432, MV_GRL_LAUGH_POPA, 0);
		girl->_z = 20;
	}

	if (g_ngi->getStateId(sO_Cup) == g_ngi->getStateValue(sO_Cup, sO_In_16)) {
		g_vars->scene16_mug->setCurStatics(g_vars->scene16_mug->getStatic(ST_MUG_EMPTY));
		g_vars->scene16_mug->setCurMovement(nullptr);
		g_vars->scene16_mug->setPos(409, 459);
		g_vars->scene16_mug->_z = 5;
		g_vars->scene16_mug->_flags |= 4;
	}
}

int scene16_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_objectIdAtCursor == PIC_SC16_TUMBA) {
		if (g_ngi->_cursorId == PIC_CSR_DEFAULT)
			g_ngi->_cursorId = PIC_CSR_ITN;
	} else {
		if (g_ngi->_objectIdAtCursor == ANI_MUG && g_ngi->_cursorId == PIC_CSR_ITN && g_vars->scene16_mug->currStatics()->_id == ST_MUG_FULL)
			g_ngi->_cursorId = PIC_CSR_ITN_GREEN;
	}

	return g_ngi->_cursorId;
}

void sceneHandler16_makeLaughSound() {
	int snd = SND_16_035;

	switch (g_vars->scene16_sound) {
	case SND_16_034:
	default:
		snd = SND_16_035;
		break;

	case SND_16_035:
		snd = SND_16_037;
		break;

	case SND_16_037:
		snd = SND_16_034;
		break;
	}

	g_vars->scene16_sound = snd;

	g_ngi->playSound(snd, 0);
}

void sceneHandler16_showBearded() {
	if (g_ngi->getStateId(sO_Bridge) == g_ngi->getStateValue(sO_Bridge, sO_Unconvoluted)) {
		AniObject *brd = g_ngi->_currentScene->findAniObjectByCopy(ANI_BEARDED_CMN);

		if (!brd || !(brd->_flags & 4))
			runQueue(QU_BRD16_STARTBEARDED, 0);
	}
}

void sceneHandler16_showMugFull() {
	g_vars->scene16_mug->setStatic(ST_MUG_FULL);
}

void sceneHandler16_fillMug() {
	if (g_vars->scene16_mug->_flags & 4) {
		g_vars->scene16_jettie->_z = 2;
		g_vars->scene16_jettie->startMovement(MV_JTI_FLOWIN, 0, -1);

		if (g_ngi->_aniMan->currMovement()) {
			if (g_ngi->_aniMan->currMovement()->_id == MV_MAN16_TAKEMUG) {
				g_ngi->_aniMan->setStatic(ST_MAN_RIGHT);

				g_vars->scene16_mug->show1(-1, -1, -1, 0);

				g_ngi->setState(sO_Cup, g_ngi->getStateValue(sO_Cup, sO_DudeHas));
			}
		}
		return;
	}

	MessageQueue *mq;

	if (!(g_vars->scene16_boot->_flags & 4)) {
		g_vars->scene16_jettie->_z = 15;
		g_vars->scene16_jettie->startMovement(MV_JTI_FLOWBY, 0, -1);

		if (g_vars->scene16_walkingBoy) {
			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC16_BOYOUT), 0, 1);

			mq->setObjectCopy(-1, g_vars->scene16_walkingBoy->_copyId);
			if (mq->run(g_vars->scene16_walkingBoy))
				return;
		} else {
			if (!g_vars->scene16_walkingGirl)
				return;

			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC16_GIRLOUT), 0, 1);

			mq->setObjectCopy(-1, g_vars->scene16_walkingGirl->_copyId);
			if (mq->run(g_vars->scene16_walkingGirl))
				return;
		}
		delete mq;

		return;
	}

	g_vars->scene16_jettie->_z = 15;

	g_vars->scene16_boot->startMovement(MV_BT16_FILL, 0, -1);

	AniObject *ani;

	if (g_vars->scene16_walkingBoy) {
		mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC16_BOYOUT), 0, 1);

		mq->setObjectCopy(-1, g_vars->scene16_walkingBoy->_copyId);

		ani = g_vars->scene16_walkingBoy;
	} else {
		if (!g_vars->scene16_walkingGirl)
			return;

		mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC16_GIRLOUT), 0, 1);

		mq->setObjectCopy(-1, g_vars->scene16_walkingGirl->_copyId);
		ani = g_vars->scene16_walkingGirl;
	}

	if (!mq->run(ani))
		delete mq;
}

void sceneHandler16_startLaugh() {
	AniObject *girl = g_ngi->_currentScene->findAniObjectByCopy(ANI_GIRL);

	girl->setStatic(ST_GRL_STAND);

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC16_GIRLLAUGH), 0, 1);

	mq->setObjectCopy(-1, girl->_copyId);
	mq->setFlags(mq->getFlags() | 1);
	mq->run(nullptr);

	g_ngi->setState(sO_DudeSwinged, 0);

	g_vars->scene16_girlIsLaughing = true;
}

void sceneHandler16_drink() {
	if (g_vars->scene16_mug->_flags & 4) {
		if (!g_vars->scene16_jettie->currMovement()) {
			if (!g_vars->scene16_walkingBoy || !g_vars->scene16_walkingBoy->currMovement() || g_vars->scene16_walkingBoy->currMovement()->_id != MV_BOY_DRINK) {
				if (!g_vars->scene16_walkingGirl || !g_vars->scene16_walkingGirl->currMovement() || g_vars->scene16_walkingGirl->currMovement()->_id != MV_GRL_DRINK) {
					if (g_vars->scene16_mug->currStatics()->_id == ST_MUG_FULL) {
						MessageQueue *mq;
						Command *ex;

						if (g_vars->scene16_walkingBoy) {
							g_ngi->_aniMan->_flags |= 0x180;

							g_vars->scene16_walkingBoy->setStatic(ST_BOY_STAND);
							g_vars->scene16_walkingBoy->setQueue(nullptr);

							mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC16_BOYKICK), 0, 1);

							mq->setObjectCopy(-1, g_vars->scene16_walkingBoy->_copyId);

							ex = new Command(ANI_MAN, kCmdSetFlags, 384, 0, 0, 0, 1, 0, 0, 0);
							ex->_excFlags |= 3u;
							ex->_z = 384;
							ex->_messageNum = 0;

							mq->addCommand(2, ex);
							mq->setFlags(mq->getFlags() | 1);
							mq->run(nullptr);
						} else {
							g_ngi->_aniMan->_flags |= 0x100;

							mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC16_MANDRINK), 0, 1);

							ex = new Command(ANI_MAN, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);
							ex->_excFlags |= 3u;
							ex->_z = 256;
							ex->_messageNum = 0;

							mq->addCommandToEnd(ex);
							mq->setFlags(mq->getFlags() | 1);
							mq->run(nullptr);

							g_ngi->_currentScene->findAniObjectByCopy(ANI_GIRL)->setStatic(ST_GRL_STAND);
						}

						g_ngi->_currentScene->findAniObjectByCopy(ANI_WIRE16)->show1(-1, -1, -1, 0);
					} else {
						runQueueByIdWithAni(g_ngi->_aniMan, QU_SC16_TAKEMUG, 1);
					}
				}
			}
		}
	}
}

void sceneHandler16_onMugClick() {
	if (abs(310 - g_ngi->_aniMan->pivotX()) >= 1 || abs(449 - g_ngi->_aniMan->pivotY()) >= 1
		|| g_ngi->_aniMan->currMovement() || g_ngi->_aniMan->currStatics()->_id != ST_MAN_RIGHT) {
		MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, 310, 449, 1, ST_MAN_RIGHT);

		if (mq) {
			Command *ex = new Command(0, kCmdMessage, MSG_SC16_MUGCLICK, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags = 2;
			mq->addCommandToEnd(ex);

			postExCommand(g_ngi->_aniMan->_id, 2, 310, 449, 0, -1);
		}
	} else {
		sceneHandler16_drink();
	}
}

void sceneHandler16_showMan() {
	g_ngi->_aniMan->setStatic(ST_MAN_RIGHT);
	g_ngi->_aniMan->show1(-1, -1, -1, 0);

	g_vars->scene16_mug->show1(-1, -1, -1, 0);
}

void sceneHandler16_showMug() {
	runQueue(QU_SC16_SHOWMUG, 0);
}

void sceneHandler16_hideMan() {
	g_ngi->_aniMan->setStatic(ST_MAN_RIGHT);
	g_ngi->_aniMan->hide();

	g_vars->scene16_mug->hide();
}

void sceneHandler16_hideMug() {
	g_vars->scene16_mug->hide();
}

void sceneHandler16_hideWire() {
	g_vars->scene16_wire->hide();
}

void sceneHandler16_showWire() {
	g_vars->scene16_wire->show1(-1, -1, -1, 0);
}

void sceneHandler16_putOnWheel() {
	AniObject *ani = g_vars->scene16_walkingBoy;

	if (!ani)
		ani = g_vars->scene16_walkingGirl;

	if (ani)
		g_vars->scene16_figures.push_back(ani);

	ani = g_vars->scene16_figures.front();

	g_vars->scene16_figures.pop_front();

	if (ani) {
		MessageQueue *mq;

		if (ani->_id == ANI_BOY) {
			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC16_GOBOY), 0, 1);

			mq->setObjectCopy(-1, ani->_copyId);
			mq->run(nullptr);

			g_vars->scene16_walkingBoy = ani;
			g_vars->scene16_walkingGirl = nullptr;
		} else if (ani->_id == ANI_GIRL) {
			if (g_ngi->getStateId(sO_Girl) == g_ngi->getStateValue(sO_Girl, sO_IsSwinging)) {
				mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(QU_SC16_GOGIRL), 0, 1);

				mq->setObjectCopy(-1, ani->_copyId);
				mq->run(nullptr);

				g_vars->scene16_walkingBoy = nullptr;
				g_vars->scene16_walkingGirl = ani;
			}
		}
	}
}

void sceneHandler16_girlROTFL() {
	AniObject *girl = g_ngi->_currentScene->findAniObjectByCopy(ANI_GIRL);

	girl->setStatic(ST_GRL_LAUGH);
	girl->startMovement(MV_GRL_FALL, 0, -1);

	g_vars->scene16_girlIsLaughing = false;
}

int sceneHandler16(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch(cmd->_messageNum) {
	case MSG_SC16_LAUGHSOUND:
		sceneHandler16_makeLaughSound();
		break;

	case MSG_SC16_SHOWBEARDED:
		sceneHandler16_showBearded();
		break;

	case MSG_SC16_SHOWMUGFULL:
		sceneHandler16_showMugFull();
		break;

	case MSG_SC16_FILLMUG:
		sceneHandler16_fillMug();
		break;

	case MSG_SC16_STARTLAUGH:
		sceneHandler16_startLaugh();
		break;

	case MSG_SC16_MUGCLICK:
		if (!g_ngi->_aniMan->isIdle() || g_ngi->_aniMan->_flags & 0x100) {
			cmd->_cmd = kCmdNone;
		} else {
			sceneHandler16_onMugClick();
		}
		break;

	case MSG_SC16_SHOWMAN:
		sceneHandler16_showMan();
		break;

	case MSG_SC16_SHOWMUG:
		sceneHandler16_showMug();
		break;

	case MSG_SC16_HIDEMAN:
		sceneHandler16_hideMan();
		break;

	case MSG_SC16_HIDEMUG:
		sceneHandler16_hideMug();
		break;

	case MSG_SC16_HIDEWIRE:
		sceneHandler16_hideWire();
		break;

	case MSG_SC16_SHOWWIRE:
		sceneHandler16_showWire();
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			if (x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;
		}

		if (g_vars->scene16_placeIsOccupied) {
			g_vars->scene16_walkingCount++;

			if (g_vars->scene16_walkingCount >= 280) {
				sceneHandler16_putOnWheel();

				g_vars->scene16_walkingCount = 0;
			}
		}

		if (g_vars->scene16_girlIsLaughing) {
			if (g_ngi->_aniMan->currMovement())
				if (g_ngi->_aniMan->currMovement()->_id == MV_MAN_TURN_RL)
					sceneHandler16_girlROTFL();
		}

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

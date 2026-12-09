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

#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"

#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/statics.h"

#include "ngi/interaction.h"
#include "ngi/behavior.h"


namespace NGI {

void scene38_setBottleState(Scene *sc) {
	Command *ex = sc->findMessageQueue(QU_SC38_SHOWBOTTLE_ONTABLE)->getCommandByIndex(0);

	if (g_vars->scene38_bottle->pivotX() == ex->_x && g_vars->scene38_bottle->pivotY() == ex->_y) {
		if (g_ngi->lift_checkButton(sO_Level5) ) {
			ex = sc->findMessageQueue(QU_SC38_SHOWBOTTLE)->getCommandByIndex(0);

			g_vars->scene38_bottle->setPos(ex->_x, ex->_y);
			g_vars->scene38_bottle->_z = ex->_z;

			g_ngi->setState(sO_Bottle_38, g_ngi->getStateValue(sO_Bottle_38, sO_Blocked));
		}
	}
}

void scene38_initScene(Scene *sc) {
	g_vars->scene38_boss = sc->findAniObjectById(ANI_GLAVAR, -1);
	g_vars->scene38_tally = sc->findAniObjectById(ANI_DYLDA, -1);
	g_vars->scene38_shorty = sc->findAniObjectById(ANI_MALYSH, -1);
	g_vars->scene38_domino0 = sc->findAniObjectById(ANI_DOMINO38, 0);
	g_vars->scene38_dominos = sc->findAniObjectById(ANI_DOMINOS, 0);
	g_vars->scene38_domino1 = sc->findAniObjectById(ANI_DOMINO38, 1);
	g_vars->scene38_bottle = sc->findAniObjectById(ANI_BOTTLE38, 0);
	g_vars->scene38_bossCounter = 0;
	g_vars->scene38_lastBossAnim = 0;
	g_vars->scene38_bossAnimCounter = 0;
	g_vars->scene38_tallyCounter = 15;
	g_vars->scene38_lastTallyAnim = 0;
	g_vars->scene38_tallyAnimCounter = 0;
	g_vars->scene38_shortyCounter = 30;
	g_vars->scene38_lastShortyAnim = 0;
	g_vars->scene38_shortyAnimCounter = 0;

	scene38_setBottleState(sc);

	if (g_ngi->getStateId(sO_Boss) == g_ngi->getStateValue(sO_Boss, sO_IsSleeping)) {
		g_vars->scene38_shorty->_flags &= 0xFFFB;

		g_vars->scene38_tally->stopMovement();
		g_vars->scene38_tally->_flags &= 0xFFFB;

		g_vars->scene38_domino0->_flags &= 0xFFFB;
		g_vars->scene38_dominos->_flags &= 0xFFFB;
		g_vars->scene38_domino1->_flags &= 0xFFFB;
	}

	g_ngi->lift_init(sc, QU_SC38_ENTERLIFT, QU_SC38_EXITLIFT);
	g_ngi->lift_setButtonStatics(sc, ST_LBN_0N);
}

void sceneHandler38_tryTakeBottle() {
	g_vars->scene38_boss->setStatic(ST_GLV_NOHAMMER);
	g_vars->scene38_boss->startMovement(MV_GLV_LOOKMAN, 0, -1);

	g_vars->scene38_bossCounter = 0;
}

void sceneHandler38_onPostHmrKick() {
	g_vars->scene38_domino1->setPos(g_vars->scene38_domino1->pivotX(), g_vars->scene38_domino1->pivotY() + 2);
}

void sceneHandler38_onPropose() {
	if (!g_vars->scene38_tally->currMovement()) {
		if (g_vars->scene38_tally->_flags & 4) {
			if (!(g_vars->scene38_tally->_flags & 2) && g_vars->scene38_tallyCounter > 0
				&& g_ngi->_rnd.getRandomNumber(32767) < 32767) {
				runQueue(QU_DLD_DENY, 0);
				g_vars->scene38_tallyCounter = 0;
			}
		}
	}
}

void sceneHandler38_point() {
	if ((!g_vars->scene38_boss->currMovement() && ((g_vars->scene38_boss->_flags & 4) || !(g_vars->scene38_boss->_flags & 2)))
		&& g_vars->scene38_bossCounter > 0
		&& g_ngi->_rnd.getRandomNumber(32767) < 32767) {
		if (g_vars->scene38_boss->currStatics()->_staticsId == ST_GLV_HAMMER) {
			runQueue(QU_GLV_TOSMALL, 0);
			g_vars->scene38_bossCounter = 0;
		} else {
			if (g_vars->scene38_boss->currStatics()->_staticsId == ST_GLV_NOHAMMER)
				runQueue(QU_GLV_TOSMALL_NOHMR, 0);

			g_vars->scene38_bossCounter = 0;
		}
	}
}

void sceneHandler38_hammerKick() {
	if (!g_vars->scene38_shorty->currMovement()) {
		if (g_vars->scene38_shorty->_flags & 4) {
			if (!(g_vars->scene38_shorty->_flags & 2) && g_vars->scene38_shortyCounter > 1
				&& g_vars->scene38_shorty->currStatics()->_staticsId == ST_MLS_LEFT2
				&& g_ngi->_rnd.getRandomNumber(32767) < 3276) {
				runQueue(QU_MLS_TURNR, 0);
				g_vars->scene38_shortyCounter = 0;
			}
		}
	}

	g_vars->scene38_domino1->setPos(g_vars->scene38_domino1->pivotX(), g_vars->scene38_domino1->pivotY() - 2);

	if (g_vars->scene38_dominos->currStatics()->_staticsId == ST_DMS_3)
		g_vars->scene38_dominos->startMovement(MV_DMS_THREE, 0, -1);
	else if (g_vars->scene38_dominos->currStatics()->_staticsId == ST_DMS_4)
		g_vars->scene38_dominos->startMovement(MV_DMS_FOUR, 0, -1);
}

void sceneHandler38_drink() {
	if (!g_vars->scene38_shorty->currMovement()) {
		if (g_vars->scene38_shorty->_flags & 4) {
			if (!(g_vars->scene38_shorty->_flags & 2) && g_vars->scene38_shortyCounter > 0
				&& g_vars->scene38_shorty->currStatics()->_staticsId == ST_MLS_LEFT2
				&& g_ngi->_rnd.getRandomNumber(32767) < 3276) {
				runQueue(QU_MLS_TURNR, 0);
				g_vars->scene38_shortyCounter = 0;
			}
		}
	}
}

void sceneHandler38_animateAlcoholics() {
	MessageQueue *mq;

	if (g_vars->scene38_boss->currMovement() || !(g_vars->scene38_boss->_flags & 4) || (g_vars->scene38_boss->_flags & 2)) {
		g_vars->scene38_bossCounter = 0;
	} else {
		g_vars->scene38_bossCounter++;
	}

	if (g_vars->scene38_bossCounter >= 50) {
		int bossSt = g_vars->scene38_boss->currStatics()->_staticsId;

		if (bossSt == ST_GLV_SLEEP2) {
			g_vars->scene38_bossCounter = 0;
		} else if ((g_vars->scene38_domino0->_flags & 4) && g_vars->scene38_domino0->currStatics()->_staticsId == ST_DMN38_6) {
			if (bossSt == ST_GLV_HAMMER) {
				runQueue(QU_GLV_TAKEDOMINO, 1);
				g_vars->scene38_bossCounter = 0;
			}

			if (bossSt == ST_GLV_NOHAMMER) {
				runQueue(QU_GLV_TAKEDOMINO_NOHMR, 1);
				g_vars->scene38_bossCounter = 0;
			}
		} else {
			if ((g_vars->scene38_bottle->_flags & 4) && g_vars->scene38_bottle->currStatics()->_staticsId == ST_BTL38_FULL && bossSt == ST_GLV_NOHAMMER) {
				runQueue(QU_GLV_DRINKBOTTLE, 1);
				g_vars->scene38_bossCounter = 0;
			} else {
				int bossAnim = 0;

				if (g_ngi->_rnd.getRandomNumber(32767) >= 1310 || g_vars->scene38_boss->currStatics()->_staticsId != ST_GLV_HAMMER) {
					if (g_ngi->_rnd.getRandomNumber(32767) >= 1310) {
						if (g_ngi->_rnd.getRandomNumber(32767) < 1310) {
							if (bossSt == ST_GLV_HAMMER)
								bossAnim = QU_GLV_DRINK;
							else if (bossSt == ST_GLV_NOHAMMER)
								bossAnim = QU_GLV_DRINK_NOHMR;
						}
					} else {
						if (bossSt == ST_GLV_HAMMER)
							bossAnim = QU_GLV_PROPOSE;
						else if (bossSt == ST_GLV_NOHAMMER)
							bossAnim = QU_GLV_PROPOSE_NOHMR;
					}
				} else {
					bossAnim = QU_GLV_HMRKICK;
				}

				if (g_vars->scene38_lastBossAnim == bossAnim) {
					g_vars->scene38_bossAnimCounter++;

					if (g_vars->scene38_bossAnimCounter > 2)
						bossAnim = 0;
				} else {
					g_vars->scene38_lastBossAnim = bossAnim;
					g_vars->scene38_bossAnimCounter = 1;
				}

				if (bossAnim > 0) {
					mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(bossAnim), 0, 0);

					mq->run(nullptr);

					g_vars->scene38_bossCounter = 0;
				}
			}
		}
	}

	if (g_vars->scene38_tally->currMovement() || !(g_vars->scene38_tally->_flags & 4) || (g_vars->scene38_tally->_flags & 2)) {
		g_vars->scene38_tallyCounter = 0;
	} else {
		g_vars->scene38_tallyCounter++;
	}

	if (g_vars->scene38_tallyCounter >= 50) {
		int tallyAnim = 0;

		if (g_ngi->_rnd.getRandomNumber(32767) >= 1310) {
			if (g_ngi->_rnd.getRandomNumber(32767) >= 1310) {
				if (g_ngi->_rnd.getRandomNumber(32767) >= 1310) {
					if (g_ngi->_rnd.getRandomNumber(32767) < 1310)
						tallyAnim = QU_DLD_ICK;
				} else {
					tallyAnim = QU_DLD_GLOT;
				}
			} else {
				tallyAnim = QU_DLD_BLINK;
			}
		} else {
			if (g_vars->scene38_domino1->currStatics()->_staticsId == ST_DMN38_NORM3) {
				tallyAnim = QU_DLD_TAKE1;
			} else if (g_vars->scene38_domino1->currStatics()->_staticsId == ST_DMN38_NORM4) {
				tallyAnim = QU_DLD_TAKE2;
			}
		}

		if (g_vars->scene38_lastTallyAnim == tallyAnim) {
			g_vars->scene38_tallyAnimCounter++;

			if (g_vars->scene38_tallyAnimCounter++ > 2)
				tallyAnim = 0;
		} else {
			g_vars->scene38_lastTallyAnim = tallyAnim;
			g_vars->scene38_tallyAnimCounter = 1;
		}
		if (tallyAnim > 0) {
			mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(tallyAnim), 0, 0);

			mq->run(nullptr);
			g_vars->scene38_tallyCounter = 0;
		}
	}

	if (g_vars->scene38_shorty->currMovement() || !(g_vars->scene38_shorty->_flags & 4) || (g_vars->scene38_shorty->_flags & 2)) {
		g_vars->scene38_shortyCounter = 0;
		return;
	}

	g_vars->scene38_shortyCounter++;

	if (g_vars->scene38_shortyCounter < 50)
		return;

	int shortyAnim = 0;

	if (g_ngi->_rnd.getRandomNumber(32767) >= 1310) {
		if (g_ngi->_rnd.getRandomNumber(32767) >= 1310 || g_vars->scene38_shorty->currStatics()->_staticsId != ST_MLS_LEFT2) {
			if (g_vars->scene38_boss->currStatics()->_staticsId != ST_GLV_SLEEP2 && g_vars->scene38_bossCounter > 30 && g_ngi->_rnd.getRandomNumber(32767) < 0x3FFF && g_vars->scene38_shorty->currStatics()->_staticsId == ST_MLS_LEFT2)
				shortyAnim = QU_MLS_HAND;
		} else {
			shortyAnim = QU_MLS_BLINK;
		}
	} else {
		if (g_vars->scene38_shorty->currStatics()->_staticsId == ST_MLS_RIGHT2) {
			shortyAnim = QU_MLS_TURNL;
		} else if (g_vars->scene38_shorty->currStatics()->_staticsId == ST_MLS_LEFT2) {
			shortyAnim = QU_MLS_TURNR;
		}
	}

	if (g_vars->scene38_lastShortyAnim == shortyAnim) {
		g_vars->scene38_shortyAnimCounter++;
		if (g_vars->scene38_shortyAnimCounter > 2)
			return;
	} else {
		g_vars->scene38_lastShortyAnim = shortyAnim;
		g_vars->scene38_shortyAnimCounter = 1;
	}

	if (shortyAnim > 0) {
		mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(shortyAnim), 0, 0);

		mq->run(nullptr);

		g_vars->scene38_shortyCounter = 0;
	}
}

int sceneHandler38(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_LIFT_EXITLIFT:
		g_ngi->lift_exitSeq(cmd);
		break;

	case MSG_LIFT_CLOSEDOOR:
		g_ngi->lift_closedoorSeq();
		break;

	case MSG_LIFT_STARTEXITQUEUE:
		g_ngi->lift_startExitQueue();
		break;

	case MSG_SC38_TRYTAKEBOTTLE:
		sceneHandler38_tryTakeBottle();
		break;

	case MSG_SC38_POSTHMRKICK:
		sceneHandler38_onPostHmrKick();
		break;

	case MSG_SC38_PROPOSE:
		sceneHandler38_onPropose();
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SC38_POINT:
		sceneHandler38_point();
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case MSG_SC38_HMRKICK:
		sceneHandler38_hammerKick();
		break;

	case MSG_SC38_DRINK:
		sceneHandler38_drink();
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(cmd);
		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_sceneRect.left + cmd->_x, g_ngi->_sceneRect.top + cmd->_y);

			if (ani && ani->_id == ANI_LIFTBUTTON) {
				g_ngi->lift_animateButton(ani);

				cmd->_cmd = kCmdNone;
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
		}

		sceneHandler38_animateAlcoholics();

		g_ngi->_behaviorManager->update();

		g_ngi->startSceneTrack();

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace NGI

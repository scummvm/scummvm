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
#include "ngi/debugchannels.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"

#include "common/debug.h"

namespace NGI {

namespace Popovich {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_13 = 5299,
	SC_67 = 5913,
	ANI_SC68_FIRE = 5885,
	ANI_SC68_TUGAR = 5888,
	PIC_SC13_IND = 5344,
	PIC_SC13_BLOCK_AL = 5350,
	PIC_SC13_BLOCK_M = 5351,
	PIC_SC68_LIGHT1_2 = 5898,
	PIC_SC68_LIGHT5 = 5901,
	PIC_SC68_LIGHT6 = 5902,
	PIC_SC68_HRS_BGR = 7537,
	TK_SC68_HRS_001 = 7533,
	MV_SC68_FIRE = 5886,
	MV_SC68_TUGAR_F = 5889,
	ST_SC68_TUGAR = 5890,
	MV_SC68_TUGAR_BL = 5891,
	MV_SC68_TUGAR_BACK = 5892,
	MV_SC68_TUGAR_FORW = 5893,
	MV_SC68_TUGAR_LOOSE = 5894,
	ST_SC68_TUGAR_LOOSE = 5895,
	MV_SC68_TUGAR_BOOM = 5904,
	MV_AL_TGR_F = 5905,
	ST_AL_TGR = 5906,
	MV_AL_TGR_BL = 5907,
	MV_AL_TGR_BACK = 5908,
	MV_AL_TGR_FORW = 5909,
	MV_AL_TGR_LOOSE = 5910,
	ST_AL_TGR_LOOSE = 5911,
	MV_AL_TGR_BOOM = 5912,
	QU_SC68_AL_BOOM = 7276,
	QU_SC68_TUG_BOOM = 7277,
	QU_SC68_AL_FORW = 7278,
	QU_SC68_AL_BACK = 7279,
	QU_SC67_SC68 = 5932,
	ST_AL_W = 339,
	MSG_RBUTTONUP = 108,
	MSG_HELP = 109,
	MSG_M_FIGHT = 5338,
	MSG_A_FIGHT = 5340,
	CURSOR_ARROW = 311,
	CURSOR_ARROW_DOWN = 1128
};

AniObject *g_fire; // 47FAA0: ANI_SC68_FIRE
AniObject *g_fire2; // 47FAA4: the copy at (122, 380)
AniObject *g_fire3; // 47FAA8: the copy at (91, 129)
PictureObject *g_light12; // 47FAAC: PIC_SC68_LIGHT1_2
PictureObject *g_light5; // 47FABC: PIC_SC68_LIGHT5
PictureObject *g_light6; // 47FAC0: PIC_SC68_LIGHT6
double g_flickerBase; // 47FAC8
double g_flickerAmp; // 47FAD0
double g_flickerStep; // 47FAD8
double g_flickerPhase; // 47FAE0
double g_flickerJitter; // 47FAE8
int g_flickerInterval; // 47FAF0
AniObject *g_tugarin; // 47FAF4: ANI_SC68_TUGAR
PictureObject *g_frameRight; // 47FAF8: the frame at x 463, marks for the hits of Alesha (copy of PIC_SC13_IND)
PictureObject *g_frameLeft; // 47FAFC: the frame at x 10, marks for the hits of Tugarin (copy of PIC_SC13_IND)
PictureObject *g_markRight; // 47FB00: copy of PIC_SC13_BLOCK_AL
PictureObject *g_markLeft; // 47FB04: copy of PIC_SC13_BLOCK_M
int g_damageAlesha; // 47FB08: the hits that Alesha took, 9 is down
int g_damageTugarin; // 47FB0C: the hits that Tugarin took, 9 is down
int g_aleshaAction; // 47FB10: 1 step, 2 pull, 5 blow, 0 none
int g_tugarinAction; // 47FB14: 1, 2, 5 as above, -1 and 0
int g_power; // 47FB18: 0 to 1500
int g_tugarinFlag; // 47FB1C
int g_looseSet; // 47FB20: Alesha is set to ST_AL_W once
int g_zoneAlesha; // 47FB24: 1 to 3
int g_zoneTugarin; // 47FB28: 1 to 3
int g_movieCounter; // 47FB2C
int g_cooldown; // 47FB30
PictureObject *g_hrsBgr; // 47FB34: PIC_SC68_HRS_BGR

// Scene_runQueueByIdWithAni (404000)
bool runQueueById(int queueId, int flags) {
	return Horse::runQueueCopy(queueId, flags);
}

// the statics id of an animation, 0 without one
int staticsIdOf(const AniObject *ani) {
	const Statics *statics = ani->currStatics();

	return statics ? static_cast<uint16>(statics->_id) : 0;
}

// the movement id of an animation, 0 without one
int movementIdOf(const AniObject *ani) {
	const Movement *movement = ani->currMovement();

	return movement ? static_cast<uint16>(movement->_id) : 0;
}

// scene68_flickerLights (4215B0)
void scene68_flickerLights() {
	const int8 alpha = static_cast<int8>(static_cast<int>(sin(g_flickerPhase) * g_flickerAmp + g_flickerBase));

	g_flickerPhase = g_flickerStep + g_flickerPhase;

	if (!(static_cast<uint32>(g_ngi->_updateTicks) % static_cast<uint32>(g_flickerInterval)))
		g_flickerPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * g_flickerJitter * 0.00003051850947599719 + g_flickerPhase;

	if (g_flickerPhase > 6.28)
		g_flickerPhase = g_flickerPhase - 6.28;

	g_light12->_picture->setAlpha(alpha);
	g_light5->_picture->setAlpha(alpha);
	g_light6->_picture->setAlpha(alpha);
}

// scene68_calcScrollTarget (421670)
Common::Point scene68_calcScrollTarget() {
	if (logicVar_get(kVar_Tugarin) == 2)
		return g_alesha->getPos();

	int x = (g_tugarin->getPosX() + g_alesha->getPosX()) / 2;

	for (int i = x + 400; i < g_alesha->getPosX() + 50; i += 10)
		x += 10;

	return Common::Point(x, 0);
}

// scene68_setStaticAdjusted (421700): the hero gets the statics and keeps the place of its feet
void scene68_setStaticAdjusted(AniObject *ani, int staticsId) {
	Movement *movement = ani->currMovement();

	if (!movement) {
		ani->setStatic(staticsId);
		return;
	}

	const int movementId = static_cast<uint16>(movement->_id);

	if (movementId == MV_AL_TGR_LOOSE || movementId == MV_SC68_TUGAR_LOOSE)
		return;

	if (movementId == MV_AL_TGR_FORW || movementId == MV_AL_TGR_BACK) {
		// guard: the original reads the statics without a test
		if (!ani->currStatics()) {
			ani->setStatic(staticsId);
			return;
		}

		const int anchorX = ani->currStatics()->getDefXY().x;
		const int dx = movement->getMovementSize(1, static_cast<uint16>(staticsId)).x + anchorX;

		ani->setStatic(staticsId);

		const int y = ani->getPos().y;

		ani->setPos(ani->getPos().x - dx, y);
	}

	if (movementId == MV_SC68_TUGAR_FORW || movementId == MV_SC68_TUGAR_BACK) {
		const Common::Point size = movement->getMovementSize(1, static_cast<uint16>(staticsId));

		ani->setStatic(staticsId);

		const int y = ani->getPos().y;

		ani->setPos(ani->getPos().x - size.x, y);
	} else {
		ani->setStatic(staticsId);
	}
}

// scene68_isAleshaBlocking (421820)
bool scene68_isAleshaBlocking() {
	return movementIdOf(g_alesha) == MV_AL_TGR_BL;
}

// scene68_updateZones (421840)
void scene68_updateZones() {
	if (!g_alesha->currMovement() && g_alesha->_messageQueueId <= 0) {
		const int x = g_alesha->getPos().x;

		if (x <= 966) {
			if (x <= 600) {
				if (x > 234)
					g_zoneAlesha = 1;
			} else {
				g_zoneAlesha = 2;
			}
		} else {
			g_zoneAlesha = 3;
		}
	}

	if (!g_tugarin->currMovement() && g_tugarin->_messageQueueId <= 0) {
		const int x = g_tugarin->getPos().x;

		if (x >= 234) {
			if (x >= 600) {
				if (x < 966)
					g_zoneTugarin = 3;
			} else {
				g_zoneTugarin = 2;
			}
		} else {
			g_zoneTugarin = 1;
		}
	}
}

// scene68_addPower (421AA0)
void scene68_addPower(int amount) {
	if (amount > 0) {
		g_power += amount;

		if (g_power > 1500)
			g_power = 1500;
	}

	if (amount < 0)
		g_power = g_power + amount < 0 ? 0 : g_power + amount;
}

// scene68_renderBars (421AF0)
void scene68_renderBars() {
	if (!logicVar_get(kVar_Tugarin) || logicVar_get(kVar_Tugarin) == 2 || logicVar_get(kVar_Tugarin) == 5)
		return;

	const int left = g_ngi->_sceneRect.left;

	hintButton_render(g_hintButton);
	g_frameRight->renderAtPos(left + 463, 34);
	g_frameLeft->renderAtPos(left + 10, 34);

	if (g_damageAlesha < 9) {
		int x = 252;

		for (int i = 9; i > g_damageAlesha; i--, x -= 28)
			g_markRight->renderAtPos(left - x + 748, 48);
	}

	if (g_damageTugarin < 9) {
		int x = 252;

		for (int i = 9; i > g_damageTugarin; i--, x -= 28)
			g_markLeft->renderAtPos(left - x + 296, 48);
	}
}

// scene68_checkEnd (421BF0)
void scene68_checkEnd() {
	if (!(g_alesha->_flags & 4))
		return;

	if ((g_tugarin->_flags & 4) && !g_alesha->currMovement() && !g_tugarin->currMovement()) {
		if (staticsIdOf(g_alesha) == ST_AL_TGR_LOOSE) {
			g_damageAlesha = 0;
			GameLoader_preloadScene(g_ngi->_gameLoader.get(), SC_67, QU_SC67_SC68);
		}

		if (staticsIdOf(g_tugarin) == ST_SC68_TUGAR_LOOSE) {
			if (!g_looseSet)
				g_alesha->setStatic(ST_AL_W);

			g_looseSet = 1;
		}
	}
}

// scene68_updateTugarinIntent (422240)
void scene68_updateTugarinIntent() {
	if (!logicVar_get(kVar_Tugarin) || logicVar_get(kVar_Tugarin) == 2 || logicVar_get(kVar_Tugarin) == 5)
		return;

	g_tugarinAction = 2;

	if (movementIdOf(g_alesha) == MV_AL_TGR_LOOSE)
		g_tugarinAction = 0;
}

// scene68_updateTugarin (421C80): action 1, 2 or 5
void scene68_updateTugarin(int action) {
	if (!logicVar_get(kVar_Tugarin) || logicVar_get(kVar_Tugarin) == 2 || logicVar_get(kVar_Tugarin) == 5)
		return;

	if (g_damageTugarin == 9) {
		g_frameRight->_flags &= ~4;
		g_frameLeft->_flags &= ~4;
		scene68_setStaticAdjusted(g_tugarin, ST_SC68_TUGAR);
		g_tugarin->stopQueue();
		g_tugarin->startMovement(MV_SC68_TUGAR_LOOSE, 0x64, -1);
		scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);
		logicVar_set(kVar_Tugarin, 2);
		hintButton_setState(g_hintButton, 0);
		stopAllSoundStreams();
		music_setTrackEnabled(0, false);
		return;
	}

	scene68_updateZones();

	const Movement *aleshaMovement = g_alesha->currMovement();

	if (aleshaMovement) {
		const Movement *tugarinMovement = g_tugarin->currMovement();

		if (tugarinMovement && static_cast<uint16>(tugarinMovement->_id) == MV_SC68_TUGAR_FORW &&
				static_cast<uint16>(aleshaMovement->_id) == MV_AL_TGR_FORW)
			scene68_setStaticAdjusted(g_tugarin, ST_SC68_TUGAR);
	}

	if (action == 1) {
		if (g_tugarin->_messageQueueId <= 0) {
			scene68_setStaticAdjusted(g_tugarin, ST_SC68_TUGAR);
			g_tugarin->startMovement(MV_SC68_TUGAR_BL, 0x66, -1);
		}
	} else if (action == 5) {
		scene68_setStaticAdjusted(g_tugarin, ST_SC68_TUGAR);
		scene68_addPower(1000);
		g_damageTugarin++;

		if (g_zoneTugarin == 1)
			g_tugarin->startMovement(MV_SC68_TUGAR_BOOM, 3, -1);
		else
			runQueueById(QU_SC68_TUG_BOOM, 0);
	} else if (action == 2 && g_tugarin->_messageQueueId <= 0) {
		if (g_tugarinFlag) {
			g_tugarinFlag--;
			return;
		}

		g_tugarinFlag = 1;

		if (g_zoneAlesha <= g_zoneTugarin || g_alesha->currMovement()) {
			g_tugarin->startMovement(MV_SC68_TUGAR_F, g_zoneTugarin == 3 ? 5 : 7, -1);
		} else {
			g_tugarin->startMovement(MV_SC68_TUGAR_FORW, 4, -1);
			g_aleshaAction = -1;
		}
	}

	g_tugarinAction = 0;
	scene68_addPower(-10);

	if (movementIdOf(g_alesha) == MV_AL_TGR_LOOSE)
		scene68_setStaticAdjusted(g_tugarin, ST_SC68_TUGAR);
}

// scene68_aleshaAction (421EE0): the pending action of Alesha, 1 step, 2 pull, 5 blow
void scene68_aleshaAction(int action) {
	if (!logicVar_get(kVar_Tugarin) || logicVar_get(kVar_Tugarin) == 2 || logicVar_get(kVar_Tugarin) == 5) {
		g_aleshaAction = 0;
		return;
	}

	if (g_damageAlesha == 9) {
		scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);
		g_alesha->stopQueue();
		logicVar_set(kVar_Tugarin, 2);
		g_alesha->startMovement(MV_AL_TGR_LOOSE, 8, -1);
		scene68_setStaticAdjusted(g_tugarin, ST_SC68_TUGAR);
		stopAllSoundStreams();
		music_setTrackEnabled(0, false);
		return;
	}

	scene68_updateZones();

	if (action == 1) {
		if (!g_alesha->currMovement()) {
			scene68_addPower(-10);

			if (g_zoneAlesha == 3) {
				g_alesha->startMovement(MV_AL_TGR_BL, 9, -1);
				g_aleshaAction = 0;
				return;
			}

			bool runQueue = g_zoneAlesha != g_zoneTugarin;

			if (!runQueue) {
				const Movement *tugarinMovement = g_tugarin->currMovement();

				if (!tugarinMovement) {
					g_alesha->startMovement(MV_AL_TGR_BL, 10, -1);
					g_aleshaAction = 0;
					return;
				}

				if (static_cast<uint16>(tugarinMovement->_id) != MV_SC68_TUGAR_FORW) {
					g_alesha->startMovement(MV_AL_TGR_BL, 11, -1);
					g_aleshaAction = 0;
					return;
				}

				runQueue = g_alesha->_messageQueueId <= 0;
			}

			if (runQueue) {
				runQueueById(QU_SC68_AL_BACK, 0);
				g_aleshaAction = 0;
				return;
			}
		}

		g_aleshaAction = 0;
		return;
	}

	if (action == 5) {
		if (g_alesha->_messageQueueId <= 0) {
			scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);
			g_damageAlesha++;
			scene68_addPower(-50);

			if (g_zoneAlesha == 3) {
				g_alesha->startMovement(MV_AL_TGR_BOOM, 13, -1);
				g_aleshaAction = 0;
				return;
			}

			if (g_alesha->_messageQueueId <= 0) {
				runQueueById(QU_SC68_AL_BOOM, 0);
				g_aleshaAction = 0;
				return;
			}
		}

		g_aleshaAction = 0;
		return;
	}

	if (action != 2 || g_alesha->_messageQueueId > 0) {
		g_aleshaAction = 0;
		return;
	}

	// the queue that moves Alesha forward, after the statics if he is moving
	bool queueForward = false;
	const Movement *tugarinMovement = g_tugarin->currMovement();

	if (g_zoneAlesha > g_zoneTugarin && !tugarinMovement) {
		queueForward = true;
	} else if (g_zoneAlesha == g_zoneTugarin && tugarinMovement) {
		if (static_cast<uint16>(tugarinMovement->_id) == MV_SC68_TUGAR_BACK) {
			queueForward = true;
		} else {
			if (g_alesha->currMovement())
				scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);

			g_alesha->startMovement(MV_AL_TGR_F, 14, -1);
		}
	} else if (g_zoneAlesha <= g_zoneTugarin || !tugarinMovement) {
		if (g_alesha->currMovement())
			scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);

		g_alesha->startMovement(MV_AL_TGR_F, 16, -1);
	} else if (static_cast<uint16>(tugarinMovement->_id) != MV_SC68_TUGAR_FORW) {
		queueForward = true;
	} else {
		if (g_alesha->currMovement())
			scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);

		g_alesha->startMovement(MV_AL_TGR_F, 15, -1);
	}

	if (queueForward) {
		if (g_alesha->currMovement())
			scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);

		runQueueById(QU_SC68_AL_FORW, 0);
		g_tugarinAction = -1;
	}

	g_aleshaAction = 0;
}

// scene68_aleshaPull (421920): the click
void scene68_aleshaPull() {
	if (logicVar_get(kVar_Tugarin) == 5)
		logicVar_set(kVar_Tugarin, 1);

	if (logicVar_get(kVar_Tugarin) == 1 && g_alesha->isIdle()) {
		const int movementId = movementIdOf(g_alesha);

		if (!g_alesha->currMovement() || (movementId != MV_AL_TGR_FORW && movementId != MV_AL_TGR_BACK && movementId != MV_AL_TGR_LOOSE)) {
			if (scene68_isAleshaBlocking())
				scene68_addPower(-100);

			g_aleshaAction = 2;

			if (g_alesha->currMovement()) {
				const int id = movementIdOf(g_alesha);

				if (id != MV_AL_TGR_FORW && id != MV_AL_TGR_F)
					scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);
			}

			scene68_aleshaAction(g_aleshaAction);
			scene68_addPower(10);
		}
	}
}

// scene68_aleshaRelax (4219F0): the right button
void scene68_aleshaRelax() {
	if (logicVar_get(kVar_Tugarin) == 5)
		logicVar_set(kVar_Tugarin, 1);

	if (logicVar_get(kVar_Tugarin) == 1 && g_alesha->isIdle()) {
		g_aleshaAction = 1;

		if (g_alesha->currMovement() && g_tugarin->currMovement()) {
			const int id = movementIdOf(g_alesha);

			if (id != MV_AL_TGR_FORW && id != MV_AL_TGR_BACK && id != MV_AL_TGR_LOOSE)
				scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);
		}

		scene68_addPower(-1);
		scene68_aleshaAction(g_aleshaAction);
	}
}

// the video modal of movie12.avi (scene68Movie_ctor 422B30, scene68Movie_init 422BC0)
class Scene68Movie : public ModalVideoPlayer {
public:
	Scene68Movie() {
		g_hrsBgr->_z = -50;
		g_hrsBgr->setPos(g_ngi->_sceneRect.left, g_ngi->_sceneRect.top);
		g_hrsBgr->setFlags(g_hrsBgr->_flags | 4);
		g_ngi->_cursorId = 0;
	}

	// the movie is over: the horse talks about it
	bool init(int counterdiff) override {
		if (!ModalVideoPlayer::init(counterdiff)) {
			delete this;

			g_horse = new Horse();
			g_horse->startTalk(-1, TK_SC68_HRS_001, PIC_SC68_HRS_BGR);
		}

		return true;
	}
};

} // End of anonymous namespace

// scene68_updateCursor (4222A0)
int scene68_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (logicVar_get(kVar_Tugarin) == 2)
		*cursor = 0;

	if (*cursor == CURSOR_ARROW_DOWN)
		*cursor = CURSOR_ARROW;

	return 0;
}

// scene68_tick (4222D0)
void scene68_tick() {
	if (logicVar_get(kVar_Tugarin) == 2) {
		if (!g_tugarin->currMovement() && staticsIdOf(g_tugarin) == ST_SC68_TUGAR_LOOSE && ++g_movieCounter == 36) {
			video_clearScreen();

			Scene68Movie *player = new Scene68Movie();

			player->_parentObj = nullptr;
			g_ngi->_modalObject = player;

			// the headless recorder cannot time a video: the flag skipIntro ends it at once
			if (!DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
				player->play("movie12.avi");
		}
	} else {
		scene68_renderBars();
	}

	scene68_checkEnd();
	scene68_updateTugarinIntent();
	scene68_aleshaAction(g_aleshaAction);
	scene68_updateTugarin(g_tugarinAction);

	if (g_cooldown > 0)
		g_cooldown--;
}

// scene68_handleMessage (422400)
int scene68_handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_RBUTTONUP:
		g_aleshaAction = 0;
		return 0;
	case kMsgLButtonDown:
		scene68_aleshaPull();
		return 0;
	case kMsgUpdate:
		scene68_updateZones();

		if (settings_getDetailLevel() != 1)
			scene68_flickerLights();

		if (g_heroAni) {
			Scene *scene = g_ngi->_currentScene;

			if (scene68_calcScrollTarget().x < g_ngi->_sceneRect.left + 300)
				scene->_x = -400 - g_ngi->_sceneRect.left + scene68_calcScrollTarget().x;

			if (scene68_calcScrollTarget().x > g_ngi->_sceneRect.right - 300)
				scene->_x = 400 - g_ngi->_sceneRect.right + scene68_calcScrollTarget().x;
		}

		return 0;
	case kMsgRButtonDown2004:
		scene68_aleshaRelax();
		return 0;
	case MSG_HELP:
		g_damageTugarin = 9;
		return 0;
	case MSG_M_FIGHT: {
		const int id = movementIdOf(g_alesha);

		if (!g_alesha->currMovement() || (id != MV_AL_TGR_FORW && id != MV_AL_TGR_BACK && id != MV_AL_TGR_BOOM && id != MV_AL_TGR_LOOSE)) {
			if (!scene68_isAleshaBlocking() && g_zoneAlesha == g_zoneTugarin) {
				// guard: the original reads the movement of Tugarin without a test
				if (g_tugarin->currMovement() && movementIdOf(g_tugarin) == MV_SC68_TUGAR_F) {
					g_aleshaAction = 5;
					scene68_setStaticAdjusted(g_alesha, ST_AL_TGR);
					scene68_aleshaAction(g_aleshaAction);
				} else {
					g_aleshaAction = 0;
					g_damageAlesha = 9;
					scene68_aleshaAction(0);
				}
			}
		}

		return 0;
	}
	case MSG_A_FIGHT: {
		const Movement *movement = g_tugarin->currMovement();

		if (movement) {
			const int id = static_cast<uint16>(movement->_id);

			if (id == MV_SC68_TUGAR_FORW || id == MV_SC68_TUGAR_BACK || id == MV_SC68_TUGAR_BOOM)
				return 0;
		}

		scene68_setStaticAdjusted(g_tugarin, ST_SC68_TUGAR);

		if (g_zoneAlesha == g_zoneTugarin) {
			int action;

			if (g_cooldown > 0) {
				action = 1;
			} else if (static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) >= 32767 * g_power / 1000) {
				action = static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) <= 32767 * g_tugarinFlag ? 5 : 1;
			} else {
				action = 1;
			}

			g_tugarinAction = action;
			scene68_updateTugarin(action);
		}

		g_cooldown = 35;
		return 0;
	}
	default:
		return 0;
	}
}

// scene68_initScene (4226D0)
void scene68_initScene(Scene *sc) {
	g_tugarin = sc->findAniObjectById(ANI_SC68_TUGAR, -1);

	Scene *hud = findScene(SC_13);

	// guard: the scene of the original is always there
	if (!hud)
		return;

	g_frameRight = new PictureObject(hud->findPictureObjectById(PIC_SC13_IND, 0));
	g_frameLeft = new PictureObject(hud->findPictureObjectById(PIC_SC13_IND, 0));
	g_markRight = new PictureObject(hud->findPictureObjectById(PIC_SC13_BLOCK_AL, 0));
	g_markLeft = new PictureObject(hud->findPictureObjectById(PIC_SC13_BLOCK_M, 0));

	sc->_pictureObjects.push_back(g_frameRight);
	sc->_pictureObjects.push_back(g_frameLeft);
	sc->_pictureObjects.push_back(g_markRight);
	sc->_pictureObjects.push_back(g_markLeft);

	g_damageAlesha = 0;
	g_damageTugarin = 0;
	g_aleshaAction = 0;
	g_tugarinAction = 0;
	g_power = 0;
	g_tugarinFlag = 0;
	g_zoneAlesha = 2;
	g_zoneTugarin = 2;

	g_fire = sc->findAniObjectById(ANI_SC68_FIRE, -1);
	g_fire->_z = 30;
	g_fire->startAnimEx(MV_SC68_FIRE, 0x64, -1, -1);

	g_fire2 = new AniObject(sc->findAniObjectById(ANI_SC68_FIRE, -1));
	sc->addStaticAni(g_fire2, true);
	g_fire2->_z = -10;
	g_fire2->show1(122, 380, MV_SC68_FIRE, 0);
	g_fire2->startAnimEx(MV_SC68_FIRE, 0x65, -1, -1);

	g_fire3 = new AniObject(sc->findAniObjectById(ANI_SC68_FIRE, -1));
	sc->addStaticAni(g_fire3, true);
	g_fire3->_z = 30;
	g_fire3->show1(91, 129, MV_SC68_FIRE, 0);
	g_fire3->startAnimEx(MV_SC68_FIRE, 0x66, -1, -1);

	g_light12 = sc->findPictureObjectById(PIC_SC68_LIGHT1_2, 0);
	g_light5 = sc->findPictureObjectById(PIC_SC68_LIGHT5, 0);
	g_light6 = sc->findPictureObjectById(PIC_SC68_LIGHT6, 0);

	g_flickerBase = 180.0;
	g_flickerAmp = 50.0;
	g_flickerStep = 0.8;
	g_flickerPhase = 0.0;
	g_flickerJitter = 3.0;
	g_flickerInterval = 4;

	logicVar_set(kVar_Tugarin, 5);
	g_looseSet = 0;
	hintButton_resetPos(g_hintButton);
	hintButton_setState(g_hintButton, 2);

	g_hrsBgr = sc->findPictureObjectById(PIC_SC68_HRS_BGR, 0);
	g_hrsBgr->_flags &= ~4;
	g_movieCounter = 0;
	g_cooldown = 0;
}

} // End of namespace Popovich

} // End of namespace NGI

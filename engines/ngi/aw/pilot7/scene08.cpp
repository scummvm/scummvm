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
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/behavior.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	ANI_S08_1259 = 1259,	// the diver
	ANI_S08_1309 = 1309,
	ANI_S08_1293 = 1293,	// the springboard

	ST_S08_1266 = 1266,
	ST_S08_1267 = 1267,
	ST_S08_2616 = 2616,

	MV_S08_1265 = 1265,
	MV_S08_1268 = 1268,
	MV_S08_1269 = 1269,
	MV_S08_2566 = 2566,
	MV_S08_2615 = 2615,

	QU_S08_1300 = 1300,
	QU_S08_1301 = 1301,
	QU_S08_1305 = 1305,
	QU_S08_1307 = 1307,
	QU_S08_1308 = 1308,
	QU_S08_3409 = 3409,

	MSG_SC08_1302 = 1302,
	MSG_SC08_1304 = 1304,
	MSG_SC08_1306 = 1306,
	MSG_SC08_1316 = 1316,
	MSG_SC08_3316 = 3316,
	MSG_SC08_3385 = 3385,

	SND_S08_2951 = 2951
};

double scene08_fG;				// 478380
int scene08_nLineX1;			// 478388
int scene08_nLineY1;			// 47838C
int scene08_nLineX2;			// 478390
int scene08_nLineY2;			// 478394
int s_nLineDy;					// 478398
int s_boardFrame;				// 47839C
int s_nPlankMaxPositive;		// 4783A0
int s_nPlankMaxNegative;		// 4783A4
int s_nKolDiveY;				// 4783A8
int s_nKolTumbleY[8];			// 4783AC
int s_nSplashDx[3];				// 4783CC
int s_nKolMoveDelay;			// 4783D8
int s_nKolPushTimeout;			// 4783DC
int s_physicsOn;				// 4783E0
int s_airborne;					// 4783E4
int s_adjusted;					// 4783E8
int scene08_splashQueue;		// 4783EC
int scene08_diveRating;			// 4783F0
int s_counter;					// 4783F4
double s_boardDisp;				// 4783F8
double s_boardVel;				// 478400
int s_boardSpare0;				// 478408, the halves of a double that is only cleared
int s_boardSpare1;				// 47840C
double scene08_diverVy;			// 478410
double s_diverVx;				// 478418
double s_fPlank2K;				// 478420
double s_fPlank2Frict;			// 478428
int scene08_nKolJumpLength;		// 478430
double s_fPlank2EpsVel;			// 478438
double s_fPlank2EpsDx;			// 478440
int s_nKarbScore;				// 478448
int s_nKarbQueue;				// 47844C
double scene08_diverY;			// 478450
double scene08_diverX;			// 478458
double scene08_pushVel;			// 478460
double s_fKolMaxMaxVel;			// 478468
double s_fKolMinVel;			// 478470
double s_fKolVelInc;			// 478478
double s_fKolVelDec;			// 478480
double s_fZone1;				// 478488
double s_fZone2;				// 478490
double s_fZone3;				// 478498
double s_fVelZone1;				// 4784A0
int s_onBoard;					// 4784A8
int s_jumpFlag;					// 4784AC
AniObject *scene08_diverAni;	// 4784B0
AniObject *s_ani1309;			// 4784B4
AniObject *s_boardAni;			// 4784B8

int readSetting(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

double readSettingFloat(GameVar *var, const char *name) {
	return GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", name), "value");
}

// nullsub_1 (the callback of the springboard)
void nullsub(int *) {
}

// the movement of the diver is the jump push, the jump or the take off
bool diverIsJumping() {
	Movement *mov = scene08_diverAni->currMovement();

	return mov && (mov->_id == MV_S08_1265 || mov->_id == MV_S08_1268 || mov->_id == MV_S08_2566);
}

// the y of the board line at the x of the diver
double boardLineY() {
	return (scene08_diverX - (double)scene08_nLineX1) * (double)(scene08_nLineY2 - scene08_nLineY1) / (double)(scene08_nLineX2 - scene08_nLineX1) + (double)scene08_nLineY1;
}

} // End of anonymous namespace

// scene08_nextDive (413080)
static void scene08_nextDive() {
	if (profile_getAmmo(g_profile, 0) <= 0) {
		runQueue(0xD51, 1);
		return;
	}

	scene08_diverAni->_callback2 = nullptr;
	s_boardAni->setStatic(ST_S08_2616);
	s_physicsOn = 0;
	s_airborne = 0;
	s_adjusted = 0;
	s_boardFrame = 0;
	game_setState(1, 0);
	runQueue(QU_S08_1300, 1);
}

// scene08_splash (4130F0)
static void scene08_splash() {
	s_physicsOn = 0;

	int dx;

	if (scene08_splashQueue == QU_S08_1305)
		dx = s_nSplashDx[0];
	else if (scene08_splashQueue == QU_S08_1307)
		dx = s_nSplashDx[1];
	else
		dx = s_nSplashDx[2];

	MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(scene08_splashQueue), 0, 0);

	mq->getCommandByIndex(0)->_x = dx + scene08_diverAni->pivotX();
	mq->setFlags(mq->getFlags() | 1);
	mq->next();
	scene08_splashQueue = 0;
	scene08_diverAni->hide();
}

// scene08_rateDive (4131E0)
static void scene08_rateDive() {
	const int y = scene08_diverAni->pivotY();

	s_airborne = 0;
	scene08_diverAni->setStatic(ST_S08_1267);

	int movementId;

	if (y < s_nKolTumbleY[7]) {
		movementId = 1285;
		scene08_diveRating = 8;
		scene08_splashQueue = QU_S08_1305;
	} else if (y < s_nKolTumbleY[6]) {
		movementId = 1284;
		scene08_diveRating = 7;
		scene08_splashQueue = QU_S08_1305;
	} else if (y < s_nKolTumbleY[5]) {
		movementId = 1282;
		scene08_diveRating = 6;
		scene08_splashQueue = QU_S08_1307;
	} else if (y < s_nKolTumbleY[4]) {
		movementId = 1280;
		scene08_diveRating = 5;
		scene08_splashQueue = QU_S08_1307;
	} else if (y < s_nKolTumbleY[3]) {
		movementId = 1279;
		scene08_diveRating = 4;
		scene08_splashQueue = QU_S08_1307;
	} else {
		scene08_splashQueue = QU_S08_1308;

		if (y < s_nKolTumbleY[2]) {
			movementId = 1277;
			scene08_diveRating = 3;
		} else if (y < s_nKolTumbleY[1]) {
			movementId = 1275;
			scene08_diveRating = 2;
		} else if (y < s_nKolTumbleY[0]) {
			movementId = 1287;
			scene08_diveRating = 1;
		} else {
			movementId = 1273;
			scene08_diveRating = 0;
		}
	}

	scene08_diverAni->startMovement(movementId, 0, -1);
	game_setState(1, 0);
}

// scene08_isBeyondBoard (413350)
static bool scene08_isBeyondBoard() {
	return (double)scene08_nLineX2 < (double)(scene08_nKolJumpLength / 2) + scene08_diverX;
}

// scene08_updateBoardFrame (413390)
static void scene08_updateBoardFrame() {
	int frame = (int)(s_boardDisp / (double)s_nLineDy);

	s_boardFrame = frame;

	if (frame > s_nPlankMaxPositive) {
		frame = s_nPlankMaxPositive;
		s_boardFrame = frame;

		if (frame == 0) {
			s_boardAni->setStatic(ST_S08_2616);
			return;
		}
	} else if (frame < -1) {
		frame = -1;
		s_boardFrame = frame;
	} else if (frame == 0) {
		s_boardAni->setStatic(ST_S08_2616);
		return;
	}

	if (!s_boardAni->currMovement()) {
		s_boardAni->setStatic(ST_S08_2616);
		s_boardAni->startMovement(MV_S08_2615, 0, -1);
		frame = s_boardFrame;
	}

	// guard: the original calls the movement without a test
	if (!s_boardAni->currMovement())
		return;

	if (frame > 0)
		s_boardAni->currMovement()->setCurFrame(frame);
	else
		s_boardAni->currMovement()->setCurFrame(s_nPlankMaxPositive - frame);
}

// scene08_updateBoard (413440)
static void scene08_updateBoard() {
	if (s_onBoard && s_airborne) {
		s_boardDisp = scene08_diverY - boardLineY();

		if (s_boardDisp < (double)s_nLineDy)
			s_boardDisp = (double)s_nLineDy;
	} else {
		s_boardDisp = s_boardVel + s_boardDisp;
		s_boardVel = s_boardVel - s_fPlank2Frict * s_boardVel - s_fPlank2K * s_boardDisp;
	}

	if (fabs(s_boardVel) < s_fPlank2EpsVel && fabs(s_boardDisp) < s_fPlank2EpsDx) {
		s_boardVel = 0.0;
		s_boardDisp = 0.0;
	}

	scene08_updateBoardFrame();
}

// the position of the diver ani from the doubles
static void putDiver() {
	const int height = (int)scene08_diverAni->getFullSize().y;
	const int y = (int)(scene08_diverY - (double)(height / 2));

	scene08_diverAni->setPos((int)scene08_diverX, y);
}

// scene08_updateDiver (413550)
static void scene08_updateDiver() {
	const int lineBottom = scene08_nLineX2;
	const int wasOnBoard = s_onBoard;
	const double oldVy = scene08_diverVy;
	const double lineY = boardLineY();

	scene08_diverY = scene08_diverY + scene08_diverVy;
	scene08_diverVy = scene08_fG + scene08_diverVy;

	const int lineYInt = (int)lineY;

	s_onBoard = (int)scene08_diverY > lineYInt ? 1 : 0;

	if (!s_airborne) {
		if ((double)s_nKolDiveY >= scene08_diverY) {
			scene08_diverX = s_diverVx + scene08_diverX;
			putDiver();
		} else {
			scene08_splash();
		}

		return;
	}

	if (s_onBoard) {
		if (!wasOnBoard) {
			if (!diverIsJumping()) {
				scene08_diverAni->setStatic(1266);
				scene08_diverAni->startMovement(MV_S08_1265, 0, -1);
				s_jumpFlag = 0;
			}
		}

		scene08_diverVy = scene08_diverVy - (60.0 - (scene08_diverX - (double)scene08_nLineX1) * 40.0 / (double)(lineBottom - scene08_nLineX1));

		const double limit = -scene08_pushVel;

		if (scene08_diverVy < limit)
			scene08_diverVy = limit;

		if ((int)(scene08_diverY + scene08_diverVy) <= lineYInt && !wasOnBoard) {
			scene08_diverVy = limit;
			scene08_diverY = lineY - 0.5;
		}
	} else {
		if (wasOnBoard) {
			scene08_diverVy = -scene08_pushVel;
			s_diverVx = fabs((double)scene08_nKolJumpLength * scene08_fG * 0.5 / scene08_diverVy);
		}

		scene08_diverX = s_diverVx + scene08_diverX;
	}

	putDiver();

	if (oldVy <= 0.0 && scene08_diverVy > 0.0) {
		if (scene08_isBeyondBoard()) {
			scene08_rateDive();
		} else if (!diverIsJumping() && (g_gameState & 4)) {
			scene08_diverAni->setStatic(ST_S08_1267);
			scene08_diverAni->startMovement(MV_S08_1269, 0, -1);
		}
	}
}

// scene08_adjustPush (4138B0)
static void scene08_adjustPush() {
	const double distance = fabs(scene08_diverY - boardLineY());

	if (distance < s_fZone1) {
		if (scene08_diverVy >= 0.0 || scene08_diverVy < s_fVelZone1) {
			scene08_pushVel = scene08_pushVel + s_fKolVelInc;
			scene08_diverY = s_fKolVelInc + scene08_diverY;
		}
	} else if (distance < s_fZone2) {
		if (scene08_diverVy >= 0.0)
			scene08_pushVel = scene08_pushVel - s_fKolVelDec;
	}

	if (scene08_pushVel < s_fKolMinVel)
		scene08_pushVel = s_fKolMinVel;

	if (scene08_pushVel > s_fKolMaxMaxVel)
		scene08_pushVel = s_fKolMaxMaxVel;
}

// scene08_jumpPress (413A00)
static void scene08_jumpPress() {
	scene08_diverAni->setStatic(ST_S08_1266);
	scene08_diverAni->startMovement(MV_S08_2566, 0, -1);
	s_jumpFlag = 0;
	g_ngi->playSound(SND_S08_2951, 0);
}

// scene08_startBounce (413A40)
static void scene08_startBounce() {
	s_diverVx = 6.0;
	s_physicsOn = 1;
	s_airborne = 1;
	scene08_diverVy = 0.0;
	scene08_diverX = (double)scene08_diverAni->pivotX();
	scene08_pushVel = s_fKolMinVel;
	scene08_diverY = (double)scene08_diverAni->pivotY();
	s_onBoard = 0;
	game_setState(4, 0);
}

// sceneHandler08 (413AE0)
int sceneHandler08(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (g_gameState & 2) {
			game_setState(1, 0);
			runQueueByIdWithAni(scene08_diverAni, QU_S08_1301, 1);
		} else if (g_gameState & 4) {
			scene08_jumpPress();
		}
		break;
	case kMsgUpdate:
		if (s_physicsOn) {
			scene08_updateBoard();
			scene08_updateDiver();

			if (s_counter > 0) {
				s_counter--;

				if (s_counter == 0) {
					scene08_adjustPush();
					s_adjusted = 1;
				}
			}
		}

		g_ngi->_behaviorManager->update();
		break;
	case MSG_SC08_1302:
		scene08_startBounce();
		break;
	case MSG_SC08_1304:
		scene08_adjustPush();
		s_adjusted = 1;
		break;
	case MSG_SC08_1306:
		profile_useAmmo(g_profile, 0, 1);
		profile_addScore(g_profile, 0, scene08_diveRating);
		scene08_nextDive();
		break;
	case MSG_SC08_1316:
		runQueue(QU_S08_1300, 1);
		break;
	case MSG_SC08_3316:
		if (!profile_getScore(g_profile, 1)) {
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
			runQueue(s_nKarbQueue, 1);
			break;
		}

		profile_setPlayerFlag(g_profile, 0, 1);
		profile_setPlayerFlag(g_profile, 1, 0);
		runQueue(QU_S08_1300, 1);
		break;
	case MSG_SC08_3385:
		if (profile_getAmmo(g_profile, 1) > 0) {
			int i = 0;

			do {
				profile_addScore(g_profile, 1, s_nKarbScore);
				i++;
			} while (i < profile_getAmmo(g_profile, 1));
		}
		break;
	default:
		break;
	}

	return 0;
}

// scene08_loadSettings (413CC0)
void scene08_loadSettings(Scene *sc, GameVar *var) {
	scene08_fG = readSettingFloat(var, "fG");
	scene08_nLineX1 = readSetting(var, "nLineX1");
	scene08_nLineY1 = readSetting(var, "nLineY1");
	scene08_nLineX2 = readSetting(var, "nLineX2");
	scene08_nLineY2 = readSetting(var, "nLineY2");
	s_nLineDy = readSetting(var, "nLineDy");
	s_nPlankMaxPositive = readSetting(var, "nPlankMaxPositivePhase");
	s_nPlankMaxNegative = readSetting(var, "nPlankMaxNegativePhase");
	s_nKolDiveY = readSetting(var, "nKolDiveY");

	for (int i = 0; i < 8; i++)
		s_nKolTumbleY[i] = readSetting(var, Common::String::format("nKolTumbleY%i", i + 1).c_str());

	for (int i = 0; i < 3; i++)
		s_nSplashDx[i] = readSetting(var, Common::String::format("nSplashDx%i", i + 1).c_str());

	s_nKolMoveDelay = readSetting(var, "nKolMoveDelay");
	s_nKolPushTimeout = readSetting(var, "nKolPushTimeout");
	s_fPlank2K = readSettingFloat(var, "fPlank2K");
	s_fPlank2Frict = readSettingFloat(var, "fPlank2Frict");
	scene08_nKolJumpLength = readSetting(var, "nKolJumpLength");
	s_fPlank2EpsVel = readSettingFloat(var, "fPlank2EpsVel");
	s_fPlank2EpsDx = readSettingFloat(var, "fPlank2EpsDx");
	s_fZone1 = readSettingFloat(var, "fZone1");
	s_fZone2 = readSettingFloat(var, "fZone2");
	s_fZone3 = readSettingFloat(var, "fZone3");
	s_fVelZone1 = readSettingFloat(var, "fVelZone1");
	s_fKolMaxMaxVel = readSettingFloat(var, "fKolMaxMaxVel");
	s_fKolMinVel = readSettingFloat(var, "fKolMinVel");
	s_fKolVelInc = readSettingFloat(var, "fKolVelInc");
	s_fKolVelDec = readSettingFloat(var, "fKolVelDec");
	s_nKarbScore = readSetting(var, "nKarbScore");
	s_nKarbQueue = readSetting(var, "nKarbQueue");
}

// scene08_initScene (414280)
void scene08_initScene(Scene *sc, int entrance) {
	scene08_diverAni = sc->findAniObjectById(ANI_S08_1259, -1);
	s_ani1309 = sc->findAniObjectById(ANI_S08_1309, -1);
	s_boardAni = sc->findAniObjectById(ANI_S08_1293, -1);
	s_boardAni->_callback2 = nullsub;

	s_physicsOn = 0;
	s_airborne = 0;
	s_adjusted = 0;
	s_boardFrame = 0;
	scene08_diverVy = 0.0;
	s_diverVx = 0.0;
	s_onBoard = 0;
	scene08_splashQueue = 0;
	s_boardDisp = 0.0;
	s_boardVel = 0.0;
	s_boardSpare0 = 0;
	s_boardSpare1 = 0;
	s_jumpFlag = 0;
	s_counter = 0;
}

int scene08_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI

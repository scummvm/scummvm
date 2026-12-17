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
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	ANI_S02_486 = 486,    // Kol
	ANI_S02_495 = 495,    // Shef
	ANI_S02_504 = 504,
	ANI_S02_514 = 514,    // Karb
	ANI_S02_524 = 524,    // hurdle
	ANI_S02_528 = 528,    // shadow of the hurdle
	ANI_S02_617 = 617,    // the ringer
	ANI_S02_624 = 624
};

enum {
	ST_S02_488 = 488,
	ST_S02_490 = 490,
	ST_S02_497 = 497,
	ST_S02_501 = 501,
	ST_S02_516 = 516,
	ST_S02_517 = 517,
	ST_S02_526 = 526,
	ST_S02_530 = 530,
	ST_S02_626 = 626,
	ST_S02_692 = 692
};

enum {
	MV_S02_487 = 487,
	MV_S02_489 = 489,
	MV_S02_491 = 491,
	MV_S02_492 = 492,
	MV_S02_493 = 493,
	MV_S02_496 = 496,
	MV_S02_502 = 502,
	MV_S02_503 = 503,
	MV_S02_511 = 511,
	MV_S02_518 = 518,
	MV_S02_519 = 519,
	MV_S02_520 = 520,
	MV_S02_525 = 525,
	MV_S02_529 = 529,
	MV_S02_691 = 691
};

enum {
	QU_S02_508 = 508,
	QU_S02_509 = 509,
	QU_S02_523 = 523,
	QU_S02_697 = 697
};

enum {
	PIC_S02_687 = 687,
	PIC_S02_688 = 688,
	PIC_S02_689 = 689,
	PIC_S02_690 = 690,
	PIC_S02_693 = 693,
	PIC_S02_694 = 694,
	PIC_S02_3685 = 3685,    // progress panel
	PIC_S02_3686 = 3686,    // marker of Kol
	PIC_S02_3687 = 3687     // marker of Karb
};

enum {
	MSG_SC02_510 = 510,
	MSG_SC02_512 = 512,
	MSG_SC02_532 = 532,
	MSG_SC02_533 = 533,
	MSG_SC02_698 = 698,
	MSG_SC02_700 = 700,
	MSG_SC02_2706 = 2706,
	MSG_SC02_2707 = 2707,
	MSG_SC02_2708 = 2708,
	MSG_SC02_3597 = 3597
};

enum {
	SND_S02_1428 = 1428,
	SND_S02_2823 = 2823,
	SND_S02_2824 = 2824
};

const int kMaxHurdles = 100;

// a record of 24 bytes at 476E60
struct Hurdle {
	AniObject *_bar;    // +0
	AniObject *_shadow; // +4
	int _x;             // +8
	int _oldX;          // +12
	int _fallen;        // +16
	int _counted;       // +20
};

AniObject *scene02_kolAni;                // 476DD0
AniObject *scene02_shefAni;               // 476DD4
AniObject *scene02_karbAni;               // 476DD8
PictureObject *scene02_progressPic;       // 476DDC
PictureObject *scene02_kolMarkerPic;      // 476DE0
PictureObject *scene02_karbMarkerPic;     // 476DE4
int scene02_nKolStartX;                   // 476DE8
int scene02_nKolStartY;                   // 476DEC
int scene02_nKolStartZ;                   // 476DF0
int scene02_nShefStartX;                  // 476DF4
int scene02_nShefStartY;                  // 476DF8
int scene02_nShefStartZ;                  // 476DFC
int scene02_nShefShootDelay;              // 476E00
int scene02_nKarbStartX;                  // 476E04
int scene02_nKarbStartY;                  // 476E08
int scene02_nKarbStartZ;                  // 476E0C
int scene02_kolActive;                    // 476E10
int scene02_shefActive;                   // 476E14
int scene02_karbActive;                   // 476E18
int scene02_scrollStep;                   // 476E1C
int scene02_nKarbBoostSpeed;              // 476E20
int scene02_nKarbBoostDuration;           // 476E24
int scene02_nKarbFalls;                   // 476E28
int scene02_nKarbStartDelay;              // 476E2C
int scene02_nRingerDuration;              // 476E30
int scene02_karbFinishedFlag;             // 476E34
int scene02_kolFinishedFlag;              // 476E38
int scene02_raceRunning;                  // 476E3C
int scene02_karbBoostCounter;             // 476E40
int scene02_karbFallsLeft;                // 476E44
int scene02_karbTrialsLeft;               // 476E48
int scene02_karbStartCountdown;           // 476E4C
int scene02_kolCountdown;                 // 476E50
int scene02_ringerCountdown;              // 476E54
int scene02_hurdleCount;                  // 476E58
int scene02_nHardleY;                     // 476E5C
Hurdle scene02_hurdles[kMaxHurdles];      // 476E60
int scene02_nHardleFallDx1;               // 4777C0
int scene02_nHardleFallDx2;               // 4777C4
int scene02_nHardleGoodjumpKarbDx1;       // 4777C8
int scene02_nHardleGoodjumpKarbDx2;       // 4777CC
int scene02_nHardleGoodjumpKolDx1;        // 4777D0
int scene02_nHardleGoodjumpKolDx2;        // 4777D4
int scene02_kolJumpEnd;                   // 4777D8
int scene02_nHardleGoodjumpShefDx1;       // 4777DC
int scene02_nHardleGoodjumpShefDx2;       // 4777E0
int scene02_shefJumpEnd;                  // 4777E4
int scene02_nHardleBackDx;                // 4777E8
int scene02_nHardleBackDy;                // 4777EC
int scene02_nFinishBannerDx;              // 4777F0
int scene02_nKarbFinishDx;                // 4777F4
int scene02_nKolFinishDx;                 // 4777F8
int scene02_progressLength;               // 4777FC
int scene02_raceClock;                    // 477800

ScrollScene *scrollScene() {
	return static_cast<ScrollScene *>(g_ngi->_currentScene);
}

// x of the last hurdle (kolCountdown[6 * count] in the original, which reads 476E50 for 0)
int lastHurdleX() {
	if (scene02_hurdleCount > 0)
		return scene02_hurdles[scene02_hurdleCount - 1]._x;

	return scene02_kolCountdown;
}

int settingInt(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

void setAniState(AniObject *ani, int staticsId, int x, int y, int z) {
	ani->setCurStatics(ani->getStatic(staticsId));
	ani->setPos(x, y);
	ani->_z = z;
	ani->_flags |= 4;
}

// the phase count of a movement (+104 of its phase list or of its current movement)
int phaseCount(Movement *mov) {
	// guard: the original takes the movement without a test
	if (!mov)
		return 0;

	if (mov->_currMovement)
		return mov->_currMovement->_phases.size();

	return mov->_phases.size();
}

} // End of anonymous namespace

// scene02_startKarbBoost (40BBB0)
static void scene02_startKarbBoost() {
	scene02_karbBoostCounter = scene02_nKarbBoostDuration;
}

// scene02_shefAction (40BBC0)
static void scene02_shefAction() {
	if (game_getState() == 2) {
		scene02_shefAni->setStatic(ST_S02_501);
		runQueueByIdWithAni(scene02_shefAni, QU_S02_697, 1);
		game_setState(1, 0);
		return;
	}

	if (game_getState() != 4)
		return;

	Movement *mov = scene02_shefAni->currMovement();

	if (!mov) {
		if (scene02_shefAni->getStaticsId() != ST_S02_497)
			return;
	} else if (mov->_id != MV_S02_496) {
		if (mov->_id == MV_S02_511)
			scene02_kolCountdown = scene02_nShefShootDelay;

		return;
	}

	if (mov)
		scene02_shefAni->setStatic(ST_S02_497);

	scene02_shefAni->startMovement(MV_S02_502, 0, -1);
}

// scene02_shefHurdleContact (40BC70)
static void scene02_shefHurdleContact() {
	Movement *mov = scene02_shefAni->currMovement();

	if (mov) {
		if (mov->_id == MV_S02_511 || mov->_id == MV_S02_503)
			return;

		scene02_shefAni->setStatic(ST_S02_497);
	}

	const int x = scene02_shefAni->pivotX();
	bool hit = false;

	for (int i = 0; i < scene02_hurdleCount; i++) {
		const int hx = scene02_hurdles[i]._x;

		if (x > hx + scene02_nHardleFallDx1 && x < hx + scene02_shefJumpEnd && (x < hx + scene02_nHardleGoodjumpShefDx1 || x > scene02_nHardleGoodjumpShefDx2 + hx))
			hit = true;
	}

	if (hit)
		scene02_shefAni->startMovement(MV_S02_503, 0, -1);
	else
		scene02_shefAni->startMovement(MV_S02_511, 0, -1);

	g_ngi->playSound(SND_S02_2823, 0);
}

// scene02_resetKolStart (40BD50)
static void scene02_resetKolStart() {
	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_S02_624, -1);

	// guard: the original takes the animation without a test
	if (ani)
		ani->setStatic(ST_S02_626);

	scene02_kolAni->setStatic(ST_S02_488);
	runQueue(QU_S02_509, 1);
}

// scene02_kolAction (40BD90)
static void scene02_kolAction() {
	if (game_getState() == 1) {
		if (scene02_raceRunning) {
			scene02_kolAni->setStatic(ST_S02_488);
			scene02_kolAni->startMovement(MV_S02_487, 0, -1);
			scene02_kolActive = 1;
			scrollScene()->setFrozen(false);
		} else {
			scene02_resetKolStart();
		}

		g_ngi->playSound(SND_S02_2824, 0);
		return;
	}

	if (game_getState() == 4) {
		Movement *mov = scene02_kolAni->currMovement();
		bool ready;

		if (!mov)
			ready = scene02_kolAni->getStaticsId() == ST_S02_490;
		else
			ready = mov->_id == MV_S02_489;

		if (ready) {
			if (mov)
				scene02_kolAni->setStatic(ST_S02_490);

			const int x = scene02_kolAni->pivotX();
			bool hit = false;

			for (int i = 0; i < scene02_hurdleCount; i++) {
				const Hurdle &hurdle = scene02_hurdles[i];

				if (hurdle._fallen)
					continue;

				if (x > hurdle._x + scene02_nHardleFallDx1 && x < hurdle._x + scene02_kolJumpEnd
						&& (x < hurdle._x + scene02_nHardleGoodjumpKolDx1 || x > scene02_nHardleGoodjumpKolDx2 + hurdle._x))
					hit = true;
			}

			if (hit) {
				scene02_kolAni->startMovement(MV_S02_493, 0, -1);
				scene02_startKarbBoost();
				g_ngi->playSound(SND_S02_2824, 0);
				return;
			}

			scene02_kolAni->startMovement(MV_S02_491, 0, -1);
		}
	}

	g_ngi->playSound(SND_S02_2824, 0);
}

// scene02_kolFinished (40BF20)
static void scene02_kolFinished() {
	game_setState(16, 0);
	scrollScene()->setFrozen(true);

	if (!scene02_karbFinishedFlag)
		profile_addScore(g_profile, 0, 1);

	scene02_kolFinishedFlag = 1;
}

// scene02_karbFinished (40BF60)
static void scene02_karbFinished() {
	scene02_karbFinishedFlag = 1;

	if (game_getState() != 16)
		profile_addScore(g_profile, 1, 1);
}

// scene02_updateRunners (40BF90)
static void scene02_updateRunners() {
	if (scene02_kolActive && !scene02_kolAni->currMovement())
		scene02_kolAni->startMovement(MV_S02_489, 0, -1);

	if (scene02_shefActive && !scene02_shefAni->currMovement())
		scene02_shefAni->startMovement(MV_S02_496, 0, -1);

	if (scene02_karbActive && !scene02_karbAni->currMovement())
		scene02_karbAni->startMovement(MV_S02_518, 0, -1);

	if (scene02_kolActive && scene02_kolAni->currMovement()) {
		const int x = scene02_kolAni->pivotX() - scene02_scrollStep;

		scene02_kolAni->setPos(x, scene02_kolAni->pivotY());

		if ((g_gameState & 4) && x < scene02_nFinishBannerDx + scene02_nKolFinishDx + lastHurdleX())
			scene02_kolFinished();
	}

	if (scene02_shefActive && scene02_shefAni->currMovement())
		scene02_shefAni->setPos(scene02_shefAni->pivotX() - scene02_scrollStep, scene02_shefAni->pivotY());

	if (scene02_karbActive && scene02_karbAni->currMovement()) {
		const int y = scene02_karbAni->pivotY();
		int x = scene02_karbAni->pivotX() - scene02_scrollStep;

		if (scene02_karbBoostCounter > 0) {
			x -= scene02_nKarbBoostSpeed;
			scene02_karbBoostCounter--;
		}

		scene02_karbAni->setPos(x, y);

		if (!scene02_karbFinishedFlag && x < scene02_nFinishBannerDx + scene02_nKarbFinishDx + lastHurdleX())
			scene02_karbFinished();
	}

	if (g_gameState & 0x10) {
		if (scene02_karbAni->pivotX() < -100 && scene02_kolAni->pivotX() < -100 && scene02_shefAni->pivotX() < -100)
			g_ngi->_gameLoader->preloadScene(302, 321);
	}
}

// scene02_dropHurdle (40C190)
static void scene02_dropHurdle(int index) {
	scene02_hurdles[index]._fallen = 1;
	scene02_hurdles[index]._bar->startMovement(MV_S02_525, 0, -1);
	scene02_hurdles[index]._shadow->startMovement(MV_S02_529, 0, -1);
}

// scene02_checkHurdles (40C1D0)
static void scene02_checkHurdles() {
	const int kolX = scene02_kolAni->pivotX();
	const int shefX = scene02_shefAni->pivotX();
	const int karbX = scene02_karbAni->pivotX();

	for (int i = 0; i < scene02_hurdleCount; i++) {
		Hurdle &hurdle = scene02_hurdles[i];

		hurdle._x = hurdle._bar->pivotX();

		if (hurdle._fallen) {
			hurdle._bar->_z = 3000;
			hurdle._shadow->_z = 3000;
		} else {
			hurdle._bar->_z = hurdle._x + 100;
			hurdle._shadow->_z = hurdle._x + scene02_nHardleBackDx + 1000;

			if (kolX > hurdle._x + scene02_nHardleFallDx1 && kolX < scene02_nHardleFallDx2 + hurdle._x) {
				Movement *mov = scene02_kolAni->currMovement();

				if (!mov || mov->_id == MV_S02_489) {
					scene02_dropHurdle(i);
					scene02_kolAni->setStatic(ST_S02_490);
					scene02_kolAni->startMovement(MV_S02_492, 0, -1);
					scene02_startKarbBoost();
				} else if (mov->_id == MV_S02_493) {
					scene02_dropHurdle(i);
				} else if (mov->_id == MV_S02_491 && !hurdle._counted) {
					hurdle._counted = 1;
					profile_addBonus(g_profile, 0);
				}
			}

			if (shefX > hurdle._x + scene02_nHardleGoodjumpShefDx1 && shefX < scene02_nHardleGoodjumpShefDx2 + hurdle._x)
				scene02_shefHurdleContact();
		}

		if (!hurdle._fallen && karbX > hurdle._x + scene02_nHardleGoodjumpKarbDx1 && karbX < scene02_nHardleGoodjumpKarbDx2 + hurdle._x) {
			Movement *mov = scene02_karbAni->currMovement();
			bool ready;

			if (!mov)
				ready = scene02_karbAni->getStaticsId() == ST_S02_517;
			else
				ready = mov->_id == MV_S02_518;

			if (ready) {
				// guard: the original divides by the trials left without a test
				int limit = 0;

				if (scene02_karbTrialsLeft)
					limit = (scene02_karbFallsLeft * 0x8000 - scene02_karbFallsLeft) / scene02_karbTrialsLeft;

				if (static_cast<int>(g_ngi->_rnd.getRandomNumber(32767)) < limit) {
					scene02_karbAni->setStatic(ST_S02_517);
					scene02_karbAni->startMovement(MV_S02_520, 0, -1);
				} else {
					scene02_karbAni->setStatic(ST_S02_517);
					scene02_karbAni->startMovement(MV_S02_519, 0, -1);
					profile_addBonus(g_profile, 1);
				}

				scene02_karbTrialsLeft--;
			}
		}

		hurdle._oldX = hurdle._x;
	}

	scene02_kolAni->_z = kolX + 100;
	scene02_shefAni->_z = shefX + 100;
	scene02_karbAni->_z = karbX + 1000;
}

// scene02_karbKnocksHurdle (40C440)
static void scene02_karbKnocksHurdle() {
	const int x = scene02_karbAni->pivotX();
	int best = 0;
	int distance = ABS(scene02_hurdles[0]._x - x);

	for (int i = 1; i < scene02_hurdleCount; i++) {
		const int d = ABS(scene02_hurdles[i]._x - x);

		if (d < distance) {
			best = i;
			distance = d;
		}
	}

	if (!scene02_hurdles[best]._fallen) {
		scene02_dropHurdle(best);
		scene02_karbFallsLeft--;
	}
}

// scene02_startKarb (40C4C0)
static void scene02_startKarb() {
	runQueue(QU_S02_523, 0);
	scene02_karbActive = 1;
	scene02_karbTrialsLeft = scene02_hurdleCount;
	scene02_karbFallsLeft = scene02_nKarbFalls;
}

// scene02_drawProgress (40C4F0)
void scene02_drawProgress() {
	scene02_progressPic->renderAtPos(178, 26);

	// guard: the original divides by the length of the track without a test
	if (!scene02_progressLength)
		return;

	int x = 324 * (scene02_kolAni->pivotX() - lastHurdleX() - scene02_nKolFinishDx - scene02_nFinishBannerDx) / scene02_progressLength + 237;

	if (x < 237)
		x = 237;
	else if (x > 561)
		x = 561;

	scene02_kolMarkerPic->renderAtPos(x, 35);

	x = 324 * (scene02_karbAni->pivotX() - lastHurdleX() - scene02_nKarbFinishDx - scene02_nFinishBannerDx) / scene02_progressLength + 237;

	if (x < 237)
		x = 237;
	else if (x > 561)
		x = 561;

	scene02_karbMarkerPic->renderAtPos(x, 25);
}

int sceneHandler02(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgRButtonDown2004:
		return 1;

	case kMsgLButtonDown:
		scene02_shefAction();
		return 1;

	case kMsgUpdate:
		scene02_updateRunners();
		scene02_checkHurdles();
		game_getState();

		if (scene02_raceRunning) {
			scene02_raceClock += 7;

			if (scene02_raceClock > 9999)
				scene02_raceClock = 0;

			if (!scene02_kolFinishedFlag)
				InfoPanel_setTimerText(g_infoPanel, 0, scene02_raceClock);

			if (!scene02_karbFinishedFlag)
				InfoPanel_setTimerText(g_infoPanel, 1, scene02_raceClock);
		}

		if (scene02_kolCountdown > 0) {
			scene02_kolCountdown--;

			if (!scene02_kolCountdown)
				scene02_kolAction();
		}

		if (scene02_karbStartCountdown > 0) {
			scene02_karbStartCountdown--;

			if (!scene02_karbStartCountdown)
				scene02_startKarb();
		}

		if (scene02_ringerCountdown > 0) {
			scene02_ringerCountdown--;

			if (!scene02_ringerCountdown) {
				g_ngi->stopAllSoundInstances(SND_S02_1428);

				// guard: the original takes the animation without a test
				AniObject *ringer = g_ngi->_currentScene->findAniObjectByCopy(ANI_S02_617, -1);

				if (ringer)
					ringer->setStatic(ST_S02_692);
			}
		}

		g_ngi->_behaviorManager->update();
		return 0;

	case MSG_SC02_510:
		scene02_kolAction();
		return 1;

	case MSG_SC02_512:
		scene02_shefActive = 1;
		break;

	case MSG_SC02_532:
		scene02_kolActive = 0;
		break;

	case MSG_SC02_533:
		scene02_kolActive = 1;
		break;

	case MSG_SC02_698:
		if (scene02_raceRunning)
			runQueue(QU_S02_508, 1);

		break;

	case MSG_SC02_700:
		scene02_shefActive = 0;
		break;

	case MSG_SC02_2706:
		scene02_karbKnocksHurdle();
		break;

	case MSG_SC02_2707:
		scene02_karbActive = 1;
		break;

	case MSG_SC02_2708:
		scene02_karbActive = 0;
		break;

	case MSG_SC02_3597: {
		AniObject *ringer = g_ngi->_currentScene->findAniObjectByCopy(ANI_S02_617, -1);

		// guard: the original takes the animation without a test
		if (ringer)
			ringer->startMovement(MV_S02_691, 0, -1);

		scene02_raceRunning = 1;
		scene02_ringerCountdown = scene02_nRingerDuration;
		g_ngi->playSound(SND_S02_1428, 1);
		scene02_karbStartCountdown = scene02_nKarbStartDelay;
		break;
	}

	default:
		break;
	}

	return 0;
}

// scene02_loadSettings (40C850)
void scene02_loadSettings(Scene *sc, GameVar *var) {
	ScrollScene *scene = static_cast<ScrollScene *>(sc);
	bool existing = !scene->_layers.empty();
	int index = 0;

	for (GameVar *node = var ? var->_subVars : nullptr; node; node = node->_nextVarObj) {
		if (!node->_varName.equalsIgnoreCase("LAYER"))
			continue;

		ScrollLayerSpec spec;

		memset(&spec, 0, sizeof(spec));

		spec._id = GameVar_getAttrAsInt(node, "id");
		spec._interval = GameVar_getAttrAsInt(node, "dwScrollDelay");
		spec._cycleTicks = GameVar_getAttrAsInt(node, "dwFrameDelay");
		spec._step = GameVar_getAttrAsInt(node, "nTickDx");
		spec._cycleDistance = GameVar_getAttrAsInt(node, "nFrameDx");
		spec._x = GameVar_getAttrAsInt(node, "nStartX");
		spec._y = GameVar_getAttrAsInt(node, "nStartY");
		spec._flags = 0;

		if (GameVar_getAttr(node, "flags")) {
			// guard: the original calls strstr on the string without a test
			const char *flags = GameVar_getAttrAsString(node, "flags");

			if (!flags)
				flags = "";

			if (strstr(flags, "LAYERFLAGS_SCROLLOBJECTS"))
				spec._flags |= 1;

			if (strstr(flags, "LAYERFLAGS_ONTOP"))
				spec._flags |= 2;
		}

		if (spec._flags & 1)
			scene02_scrollStep = spec._step;

		if (!existing) {
			scene->addLayer(spec);
			continue;
		}

		ScrollLayerSpec old;

		scene->getLayerSpec(index, old);

		if (old._id != spec._id) {
			existing = false;

			while (static_cast<int>(scene->_layers.size()) > index)
				scene->removeLayer(index);

			scene->addLayer(spec);
			continue;
		}

		scene->setLayerSpec(index, spec);
		index++;
	}

	scene->buildDrawList();

	scene02_kolAni = scene->findAniObjectByCopy(ANI_S02_486, -1);
	scene02_shefAni = scene->findAniObjectByCopy(ANI_S02_495, -1);
	scene02_karbAni = scene->findAniObjectByCopy(ANI_S02_514, -1);

	scene02_nKolStartX = settingInt(var, "nKolStartX");
	scene02_nKolStartY = settingInt(var, "nKolStartY");
	scene02_nKolStartZ = settingInt(var, "nKolStartZ");
	scene02_nShefStartX = settingInt(var, "nShefStartX");
	scene02_nShefStartY = settingInt(var, "nShefStartY");
	scene02_nShefStartZ = settingInt(var, "nShefStartZ");
	scene02_nShefShootDelay = settingInt(var, "nShefShootDelay");
	scene02_nKarbStartX = settingInt(var, "nKarbStartX");
	scene02_nKarbStartY = settingInt(var, "nKarbStartY");
	scene02_nKarbStartZ = settingInt(var, "nKarbStartZ");
	scene02_nKarbBoostSpeed = settingInt(var, "nKarbBoostSpeed");
	scene02_nKarbBoostDuration = settingInt(var, "nKarbBoostDuration");
	scene02_nKarbStartDelay = settingInt(var, "nKarbStartDelay");

	scene02_hurdleCount = 0;

	scene02_nHardleY = settingInt(var, "nHardleY");
	scene02_nHardleBackDx = settingInt(var, "nHardleBackDx");
	scene02_nHardleBackDy = settingInt(var, "nHardleBackDy");
	scene02_nHardleFallDx1 = settingInt(var, "nHardleFallDx1");
	scene02_nHardleFallDx2 = settingInt(var, "nHardleFallDx2");
	scene02_nHardleGoodjumpKarbDx1 = settingInt(var, "nHardleGoodjumpKarbDx1");
	scene02_nHardleGoodjumpKarbDx2 = settingInt(var, "nHardleGoodjumpKarbDx2");
	scene02_nHardleGoodjumpKolDx1 = settingInt(var, "nHardleGoodjumpKolDx1");
	scene02_nHardleGoodjumpKolDx2 = settingInt(var, "nHardleGoodjumpKolDx2");

	scene02_kolJumpEnd = scene02_nHardleFallDx2 + 4 * scene02_scrollStep * phaseCount(scene02_kolAni->getMovement(MV_S02_491));

	scene02_nHardleGoodjumpShefDx1 = settingInt(var, "nHardleGoodjumpShefDx1");
	scene02_nHardleGoodjumpShefDx2 = settingInt(var, "nHardleGoodjumpShefDx2");

	scene02_shefJumpEnd = scene02_nHardleFallDx2 + 4 * scene02_scrollStep * phaseCount(scene02_shefAni->getMovement(MV_S02_511));

	scene02_nFinishBannerDx = settingInt(var, "nFinishBannerDx");
	scene02_nKarbFinishDx = settingInt(var, "nKarbFinishDx");
	scene02_nKolFinishDx = settingInt(var, "nKolFinishDx");
	scene02_nKarbFalls = settingInt(var, "nKarbFalls");
	scene02_nRingerDuration = settingInt(var, "nRingerDuration");

	for (uint i = 0; i < scene->_aniObjects.size(); i++) {
		if (scene->_aniObjects[i]->_id == ANI_S02_504)
			scene->_aniObjects[i]->_flags &= 0xFFFB;
	}

	for (GameVar *node = var ? var->_subVars : nullptr; node; node = node->_nextVarObj) {
		if (!node->_varName.equalsIgnoreCase("BARRIER"))
			continue;

		// guard: the table of the original has room for 100 records
		if (scene02_hurdleCount >= kMaxHurdles)
			break;

		Hurdle &hurdle = scene02_hurdles[scene02_hurdleCount];

		hurdle._x = GameVar_getAttrAsInt(node, "nX");
		hurdle._oldX = hurdle._x;
		hurdle._fallen = 0;
		hurdle._counted = 0;

		hurdle._bar = scene->findAniObjectByCopy(ANI_S02_524, scene02_hurdleCount);

		if (!hurdle._bar) {
			AniObject *source = scene->findAniObjectByCopy(ANI_S02_524, -1);

			// guard: no animation to copy
			if (!source)
				continue;

			hurdle._bar = new AniObject(source);
			scene->addStaticAni(hurdle._bar, true);
		}

		hurdle._shadow = scene->findAniObjectByCopy(ANI_S02_528, scene02_hurdleCount);

		if (!hurdle._shadow) {
			AniObject *source = scene->findAniObjectByCopy(ANI_S02_528, -1);

			// guard: no animation to copy
			if (!source)
				continue;

			hurdle._shadow = new AniObject(source);
			scene->addStaticAni(hurdle._shadow, true);
		}

		hurdle._bar->setCurMovement(nullptr);
		hurdle._bar->setCurStatics(hurdle._bar->getStatic(ST_S02_526));
		hurdle._bar->setPos(hurdle._x, scene02_nHardleY);
		hurdle._bar->_flags |= 4;

		hurdle._shadow->setCurMovement(nullptr);
		hurdle._shadow->setCurStatics(hurdle._shadow->getStatic(ST_S02_530));
		hurdle._shadow->setPos(hurdle._x + scene02_nHardleBackDx, scene02_nHardleY + scene02_nHardleBackDy);
		hurdle._shadow->_flags |= 4;

		scene02_hurdleCount++;
	}

	PictureObject *banner = scene->findPictureObjectById(PIC_S02_690, 0);
	const int dx = scene02_nFinishBannerDx + lastHurdleX() - banner->pivotX();

	banner->setPos(scene02_nFinishBannerDx + lastHurdleX(), banner->pivotY());
	banner->_flags |= 4;

	PictureObject *banner2 = scene->findPictureObjectById(PIC_S02_694, 0);

	banner2->setPos(dx + banner2->pivotX(), banner2->pivotY());
	banner2->_flags |= 4;
}

// scene02_initScene (40D2F0)
void scene02_initScene(Scene *sc, int entrance) {
	for (uint i = 0; i < sc->_pictureObjects.size(); i++)
		sc->_pictureObjects[i]->_flags &= 0xFFFB;

	sc->findPictureObjectById(PIC_S02_687, 0)->_flags |= 4;
	sc->findPictureObjectById(PIC_S02_688, 0)->_flags |= 4;
	sc->findPictureObjectById(PIC_S02_689, 0)->_flags |= 4;
	sc->findPictureObjectById(PIC_S02_693, 0)->_flags |= 4;

	game_setState(2, 0);
	static_cast<ScrollScene *>(sc)->setFrozen(true);

	setAniState(scene02_kolAni, ST_S02_488, scene02_nKolStartX, scene02_nKolStartY, scene02_nKolStartZ);
	setAniState(scene02_shefAni, ST_S02_501, scene02_nShefStartX, scene02_nShefStartY, scene02_nShefStartZ);
	setAniState(scene02_karbAni, ST_S02_516, scene02_nKarbStartX, scene02_nKarbStartY, scene02_nKarbStartZ);

	scene02_kolActive = 0;
	scene02_shefActive = 0;
	scene02_karbActive = 0;
	scene02_karbFinishedFlag = 0;
	scene02_kolFinishedFlag = 0;
	scene02_raceRunning = 0;
	scene02_karbBoostCounter = 0;
	scene02_karbFallsLeft = 0;
	scene02_karbTrialsLeft = 0;
	scene02_karbStartCountdown = 0;
	scene02_raceClock = 0;
	scene02_kolCountdown = 0;
	scene02_ringerCountdown = 0;

	scene02_progressLength = scene02_nKolStartX - lastHurdleX() - scene02_nKolFinishDx - scene02_nFinishBannerDx;

	profile_setPlayerFlag(g_profile, 0, 1);
	profile_setPlayerFlag(g_profile, 1, 1);

	InfoPanel_setTimerText(g_infoPanel, 0, scene02_raceClock);
	InfoPanel_setTimerText(g_infoPanel, 1, scene02_raceClock);

	scene02_progressPic = sc->findPictureObjectById(PIC_S02_3685, 0);
	scene02_kolMarkerPic = sc->findPictureObjectById(PIC_S02_3686, 0);
	scene02_karbMarkerPic = sc->findPictureObjectById(PIC_S02_3687, 0);
}

int scene02_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI

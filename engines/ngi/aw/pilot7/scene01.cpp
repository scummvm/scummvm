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
#include "ngi/anihandler.h"
#include "ngi/behavior.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

#include "common/util.h"

namespace NGI {

namespace Pilot7 {

namespace {

enum {
	ANI_S01_548 = 548,  // archer
	ANI_S01_343 = 343,  // Kol
	ANI_S01_333 = 333,  // Kol on the rail
	ANI_S01_590 = 590,  // arrow
	ANI_S01_677 = 677,  // target board
	QU_S01_473 = 473,
	QU_S01_450 = 450,
	QU_S01_3312 = 3312,
	QU_S01_3313 = 3313,
	QU_S01_3314 = 3314,
	QU_S01_3315 = 3315,
	MSG_SC01_474 = 474,
	MSG_SC01_680 = 680,
	MSG_SC01_681 = 681,
	MSG_SC01_683 = 683,
	MSG_SC01_685 = 685,
	MSG_SC01_3311 = 3311,
	MSG_SC01_3316 = 3316,
	kArrows = 15,
	kHitEntries = 20
};

// the 64 byte record of an arrow at 4767A8
struct Arrow {
	AniObject *_ani;     // +0
	int _delay;          // +4 start delay, -1 none
	int _active;         // +8 flying
	int _launched;       // +12 past the switch x
	int _column;         // +16 column of the landing
	int _hit;            // +20 lands on the board
	int _landX;          // +24
	int _landY;          // +28
	int _row;            // +32 aim row
	int _power;          // +36
	double _angle;       // +40
	double _speed;       // +48
	int _value;          // +56 score of the zone
};

// a row of the aim table at 476B38 + 48 * row (rows 1 to 6)
struct AimRow {
	double _angle;       // fAngleN
	double _angleR;      // fAngleNr
	int _data[8];        // nArrowStartDxN, nArrowStartDyN, ShootResultsN value1 to value5
};

Arrow g_arrows[kArrows];
AimRow g_aimRows[7];

AniObject *scene01_archerAni;     // 476708
AniObject *scene01_kolAni;        // 47670C
AniObject *scene01_targetAni;     // 476714
int scene01_bKolAlt;              // 476718
int scene01_shooter;              // 47671C 0 the player, 1 the computer
int scene01_nMouseSensivityX;     // 476720
int scene01_nMouseSensivityY;     // 476724
int scene01_nDelayAfterShot;      // 476728
int scene01_aimStartX;            // 47672C
int scene01_aimStartY;            // 476730
int scene01_aimRow;               // 476734
int scene01_aimPower;             // 476738
double scene01_fSpeedMin;         // 476740
double scene01_fSpeedMax;         // 476748
int scene01_nArrowSwitchX;        // 476750
int scene01_nArrowDelay;          // 476754 (nArrowSwitchPause)
int scene01_nFallPosX1;           // 476758
int scene01_nFallPosY1;           // 47675C
int scene01_nFallPosDx;           // 476760
int scene01_nHitDispX;            // 476764
int scene01_nHitDispY;            // 476768
int scene01_nKarbHit[6];          // 47676C
int scene01_nKolWorkDx;           // 476784
int scene01_nKolWorkDy;           // 476788
int scene01_nKolHideDx;           // 47678C
int scene01_nKolHideDy;           // 476790
int scene01_nKolIdlePos;          // 476794
int scene01_nTargetPosDx;         // 476798
int scene01_nTargetPosDy;         // 47679C
int scene01_kolSlot;              // 4767A0
int scene01_hitCount;             // 476C88
int scene01_hitTable[kHitEntries][3]; // 476C8C {row, dx, zone}
int scene01_hitPos[9][2];         // 476D7C

void nullCallback(int *frame) {
}

int randomRange(int range) {
	return g_ngi->_rnd.getRandomNumber(32767) * range / 32767;
}

// the Command ctor, `_param` -1 unless paramNone is false, `_excFlags` ORed with flags
Command *newCommand(int parentId, int kind, int messageNum, int flags, bool paramNone, int x = 0, int y = 0) {
	Command *cmd = new Command(parentId, kind, messageNum, 0, 0, 0, 1, 0, 0, 0);

	cmd->_x = x;
	cmd->_y = y;

	if (paramNone)
		cmd->_param = -1;

	cmd->_excFlags |= flags;

	return cmd;
}

void addCommand(MessageQueue *mq, int parentId, int kind, int messageNum, int flags, int x = 0, int y = 0) {
	mq->addCommandToEnd(newCommand(parentId, kind, messageNum, flags, true, x, y));
}

} // End of anonymous namespace

// scene01_archerAfterShot (408A80)
static void scene01_archerAfterShot() {
	scene01_archerAni->setStatic(587);
	scene01_archerAni->startMovement(588, 0, -1);

	// guard: the original reads the movement without a test
	Movement *mov = scene01_archerAni->currMovement();

	if (mov)
		mov->setCurFrame(6 - scene01_aimRow);

	if (mov)
		scene01_archerAni->setPos(mov->pivotX(), mov->pivotY());
}

// scene01_endOfVolley (408AE0)
static void scene01_endOfVolley() {
	scene01_archerAni->setStatic(551);

	if (profile_getAmmo(g_profile, 0) > 0) {
		runQueueByIdWithAni(scene01_archerAni, QU_S01_473, 1);
		return;
	}

	game_setState(1, 0);

	if (profile_isLeading(g_profile, 0))
		runQueue(QU_S01_3312, 0);
	else
		runQueue(QU_S01_3313, 0);
}

// scene01_placeTarget (408B50)
static void scene01_placeTarget() {
	scene01_targetAni->setCurStatics(scene01_targetAni->getStatic(679));
	scene01_targetAni->setCurMovement(nullptr);
	scene01_targetAni->setPos(scene01_nFallPosX1 + scene01_nTargetPosDx + scene01_nFallPosDx * scene01_kolSlot,
			scene01_nFallPosY1 + scene01_nTargetPosDy);
	scene01_targetAni->_z = 100;
	scene01_targetAni->setFlags(scene01_targetAni->_flags | 4);
}

// scene01_queueKolSlide (408BD0)
static void scene01_queueKolSlide(int start, int steps, MessageQueue *mq) {
	const int x = scene01_nFallPosX1 + scene01_nKolWorkDx + start * scene01_nFallPosDx;
	const int endX = x + 2 * steps * scene01_nFallPosDx;
	const int y = scene01_nFallPosY1 + scene01_nKolWorkDy;

	if (!steps)
		return;

	addCommand(mq, ANI_S01_343, kCmdHide, 0, 3);

	int i;

	if (steps >= 0) {
		addCommand(mq, ANI_S01_333, kCmdShow, 334, 2, x, y);
		addCommand(mq, ANI_S01_333, kCmdStartMovement, 334, 2);

		for (i = 0; i < steps; i++)
			addCommand(mq, ANI_S01_333, kCmdStartMovement, (i % 2) ? 339 : 337, 2);

		addCommand(mq, ANI_S01_333, kCmdStartMovement, (i % 2) ? 341 : 340, 2);
	} else {
		addCommand(mq, ANI_S01_333, kCmdShow, 392, 2, x, y);
		addCommand(mq, ANI_S01_333, kCmdStartMovement, 392, 2);

		for (i = 0; i < -steps; i++)
			addCommand(mq, ANI_S01_333, kCmdStartMovement, (i % 2) ? 396 : 394, 2);

		addCommand(mq, ANI_S01_333, kCmdStartMovement, (i % 2) ? 398 : 397, 2);
	}

	addCommand(mq, ANI_S01_333, kCmdHide, 0, 3);
	addCommand(mq, ANI_S01_343, kCmdShow, 547, 2, endX, y);
}

// scene01_queueKolShift (409210)
static void scene01_queueKolShift(int count, MessageQueue *mq) {
	if (!count)
		return;

	if (count >= 0) {
		for (int i = count; i; i--)
			addCommand(mq, ANI_S01_343, kCmdStartMovement, 543, 2);
	} else {
		for (int i = -count; i > 0; i--)
			addCommand(mq, ANI_S01_343, kCmdStartMovement, 542, 2);
	}
}

// scene01_queueKolMove538 (409340)
static void scene01_queueKolMove538(MessageQueue *mq) {
	addCommand(mq, ANI_S01_343, kCmdStartMovement, 538, 2);
}

// scene01_queueKolPlace547 (4093D0), 546 (4094F0), 540 (409610)
static void scene01_queueKolPlace(int messageNum, int slot, MessageQueue *mq) {
	addCommand(mq, ANI_S01_343, kCmdShow, messageNum, 2,
			scene01_nFallPosX1 + scene01_nKolWorkDx + slot * scene01_nFallPosDx, scene01_nFallPosY1 + scene01_nKolWorkDy);
	addCommand(mq, ANI_S01_343, kCmdStartMovement, messageNum, 2);
}

static void scene01_queueKolPlace547(int slot, MessageQueue *mq) {
	scene01_queueKolPlace(547, slot, mq);
}

static void scene01_queueKolPlace546(int slot, MessageQueue *mq) {
	scene01_queueKolPlace(546, slot, mq);
}

static void scene01_queueKolPlace540(int slot, MessageQueue *mq) {
	scene01_queueKolPlace(540, slot, mq);
}

// scene01_queueKolMove545 (409730)
static void scene01_queueKolMove545(MessageQueue *mq) {
	addCommand(mq, ANI_S01_343, kCmdStartMovement, 545, 2);
}

// scene01_startKolRoundQueue (4097C0)
static void scene01_startKolRoundQueue() {
	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	// arrow 0: the column (4767B8) and the hit flag (4767BC)
	const int hitFlag = g_arrows[0]._hit;
	const int column = g_arrows[0]._column;
	const int d1 = (scene01_nKolIdlePos - scene01_kolSlot) / 2;
	const int d2 = (scene01_nKolIdlePos - column + 1) / 2;

	scene01_queueKolMove538(mq);

	if (profile_getAmmo(g_profile, 0) > 0) {
		if (hitFlag) {
			if (scene01_bKolAlt) {
				scene01_queueKolSlide(scene01_nKolIdlePos, -d1, mq);
				scene01_queueKolPlace546(scene01_nKolIdlePos - 2 * d1, mq);
				scene01_queueKolPlace540(scene01_nKolIdlePos - 2 * d1, mq);

				int slot;
				int shift;

				do {
					const int pos = randomRange(scene01_nKolIdlePos - 1);

					shift = (pos - scene01_kolSlot) / 2;
					slot = scene01_kolSlot + 2 * shift;
				} while (slot == scene01_kolSlot);

				scene01_queueKolShift(shift, mq);
				scene01_kolSlot = slot;
				scene01_queueKolMove545(mq);
				scene01_queueKolSlide(scene01_kolSlot, (scene01_nKolIdlePos - scene01_kolSlot) / 2, mq);
			} else {
				scene01_queueKolSlide(scene01_nKolIdlePos, -d1, mq);
				scene01_queueKolPlace546(scene01_nKolIdlePos - 2 * d1, mq);
				scene01_queueKolSlide(scene01_nKolIdlePos - 2 * d1, d1, mq);
			}
		} else if (column >= 1 && column <= scene01_nKolIdlePos) {
			if (scene01_bKolAlt) {
				scene01_queueKolSlide(scene01_nKolIdlePos, -d2, mq);
			} else {
				scene01_queueKolSlide(scene01_nKolIdlePos, -d1, mq);

				if (d1 != d2) {
					scene01_queueKolPlace540(scene01_nKolIdlePos - 2 * d1, mq);
					scene01_queueKolShift(d1 - d2, mq);
					scene01_kolSlot = scene01_nKolIdlePos - 2 * d2;
					scene01_queueKolMove545(mq);
				}
			}

			scene01_queueKolPlace547(scene01_nKolIdlePos - 2 * d2, mq);
			scene01_queueKolSlide(scene01_nKolIdlePos - 2 * d2, d2, mq);
		}
	}

	mq->addCommandToEnd(newCommand(0, kCmdMessage, MSG_SC01_474, 3, false));
	mq->setFlags(mq->getFlags() | 1);

	g_ngi->_globalMessageQueueList->addMessageQueue(mq);
	mq->next();
}

// scene01_kolDodge (409A70)
static void scene01_kolDodge() {
	scene01_kolAni->startMovement(2632, 0, -1);
}

// scene01_kolHit (409A90)
static void scene01_kolHit() {
	scene01_kolAni->startMovement(2633, 0, -1);
	scene01_endOfVolley();
}

// scene01_runQueue3314 (409AB0)
static void scene01_runQueue3314() {
	runQueue(QU_S01_3314, 1);
}

// scene01_arrowInit (409AC0)
static void scene01_arrowInit(int slot) {
	Arrow &arrow = g_arrows[slot];
	const AimRow &row = g_aimRows[scene01_aimRow];

	arrow._row = scene01_aimRow;
	arrow._power = scene01_aimPower;
	arrow._angle = row._angle;
	arrow._speed = (scene01_fSpeedMax - scene01_fSpeedMin) * (double)arrow._power * 0.2 + scene01_fSpeedMin;

	const int x = scene01_archerAni->pivotX() + row._data[0];
	const int y = scene01_archerAni->pivotY() + row._data[1];

	switch (scene01_aimRow) {
	case 1:
		arrow._ani->setStatic(602);
		break;
	case 2:
		arrow._ani->setStatic(604);
		break;
	case 3:
		arrow._ani->setStatic(606);
		break;
	case 4:
		arrow._ani->setStatic(608);
		break;
	case 5:
		arrow._ani->setStatic(610);
		break;
	default:
		arrow._ani->setStatic(612);
		break;
	}

	arrow._ani->setPos(x, y);
	arrow._ani->setFlags(arrow._ani->_flags | 4);

	arrow._active = 1;
	arrow._column = 0;
	arrow._landX = 0;
	arrow._landY = 0;
	arrow._launched = 0;
}

// scene01_arrowDrop (409C00)
static void scene01_arrowDrop(int slot) {
	AniObject *ani = g_arrows[slot]._ani;

	ani->setStatic(597);

	AniHandler aniHandler;
	MakeQueueStruct mkQueue;

	aniHandler.attachObject(ANI_S01_590);

	mkQueue.ani = ani;
	mkQueue.staticsId2 = 655;
	mkQueue.movementId = 654;
	mkQueue.cycleCount = 1;
	mkQueue.x1 = ani->pivotX();
	mkQueue.y1 = scene01_nFallPosY1;
	mkQueue.destZ = (int)ani->_z;
	mkQueue.flags = 78;

	MessageQueue *mq = aniHandler.makeRunQueue(&mkQueue);

	if (mq && !mq->run(ani))
		delete mq;
}

// scene01_findHitPos (409CF0)
static int scene01_findHitPos(int row, int x) {
	for (int i = 0; i < scene01_hitCount; i++) {
		if (row == scene01_hitTable[i][0] && x == scene01_kolSlot + scene01_hitTable[i][1])
			return i;
	}

	return -1;
}

// scene01_arrowStartFlight (409D30)
static void scene01_arrowStartFlight(int slot) {
	Arrow &arrow = g_arrows[slot];
	AniObject *ani = arrow._ani;

	ani->setStatic(614);
	ani->_callback2 = nullptr;
	ani->startMovement(613, 0, -1);

	Movement *mov = ani->currMovement();

	// guard: the original reads the movement without a test
	if (mov)
		mov->setCurFrame(4 - (arrow._row <= 1 ? 0 : arrow._row - 2));

	ani->_callback2 = nullCallback;

	const int hitPos = scene01_findHitPos(arrow._row, arrow._column);
	int landX;
	int landY;

	if (hitPos >= 0) {
		const int zone = scene01_hitTable[hitPos][2];
		// guard: the zone is the index of the HitPos table
		const int index = (zone + 4 >= 0 && zone + 4 < 9) ? zone + 4 : 0;
		const Common::Point someXY = scene01_targetAni->getSomeXY();

		landX = scene01_targetAni->pivotX() + scene01_hitPos[index][0] - someXY.x;
		landY = scene01_targetAni->pivotY() + scene01_hitPos[index][1] - someXY.y;
		arrow._landX = landX;
		arrow._landY = landY;
		arrow._hit = 1;
		arrow._value = zone;
	} else {
		landY = scene01_nFallPosY1;
		landX = scene01_nFallPosX1 + scene01_nFallPosDx * arrow._column;
		arrow._landX = landX;
		arrow._landY = landY;
		arrow._hit = 0;
		arrow._value = -100;
	}

	const double angle = g_aimRows[arrow._row]._angleR;

	arrow._angle = angle;

	const int dy = (int)(tan(angle) * (double)(landX - scene01_nArrowSwitchX - 50));
	int y = landY + dy;
	int x = scene01_nArrowSwitchX + 50;

	x += -((int)ani->getFullSize().x / 2);
	y += -((int)ani->getFullSize().y / 2);

	ani->setPos(x, y);

	arrow._launched = 1;
	arrow._delay = scene01_nArrowDelay;
	arrow._active = 0;
}

// scene01_updateArrows (409F30)
static void scene01_updateArrows() {
	for (int i = 0; i < kArrows; i++) {
		Arrow &arrow = g_arrows[i];

		if (!arrow._active) {
			if (arrow._delay >= 0) {
				if (!arrow._delay)
					arrow._active = 1;

				arrow._delay--;
			}

			continue;
		}

		AniObject *ani = arrow._ani;
		const int oldX = ani->pivotX();
		const int oldY = ani->pivotY();
		const int x = oldX + (int)(cos(arrow._angle) * arrow._speed);
		const int y = oldY - (int)(sin(arrow._angle) * arrow._speed);

		ani->setPos(x, y);

		if (!arrow._launched) {
			if (oldX >= scene01_nArrowSwitchX || x < scene01_nArrowSwitchX)
				continue;

			// guard: the aim row and the power index the table
			const int power = (arrow._power >= 0 && arrow._power <= 5) ? arrow._power : 0;

			arrow._column = g_aimRows[arrow._row]._data[1 + power];

			if (arrow._column < 1) {
				arrow._active = 0;
				scene01_runQueue3314();
				return;
			}

			scene01_arrowStartFlight(i);
			continue;
		}

		if (y + (int)ani->getFullSize().y / 2 <= arrow._landY && x + (int)ani->getFullSize().x / 2 <= arrow._landX) {
			if (arrow._hit)
				continue;

			const int d = arrow._column - scene01_nKolIdlePos;

			if (d != 1 && d != 2)
				continue;

			if (abs(x - scene01_kolAni->pivotX()) >= scene01_nKolHideDx)
				continue;

			if (abs(y - scene01_kolAni->pivotY()) >= scene01_nKolHideDy)
				continue;

			if (g_gameState != 8)
				scene01_kolDodge();

			continue;
		}

		arrow._active = 0;
		ani->setCurMovement(nullptr);

		if (!arrow._hit) {
			ani->setCurStatics(ani->getStatic(592));
			g_ngi->playSound(2795, 0);
		} else {
			ani->setCurStatics(ani->getStatic(596));
			g_ngi->playSound(2794, 0);
			profile_addScore(g_profile, scene01_shooter != 0, abs(arrow._value));
		}

		ani->setPos(arrow._landX - (int)ani->getFullSize().x / 2, arrow._landY - (int)ani->getFullSize().y / 2);
		ani->_callback2 = nullptr;

		const int d = arrow._column - scene01_nKolIdlePos;

		if (!arrow._hit && (d == 1 || d == 2)) {
			ani->setFlags(ani->_flags & 0xFFFB);
			scene01_kolHit();
			profile_addScore(g_profile, 0, 6);
		} else {
			int movementId;

			if (arrow._row >= 3) {
				if (scene01_aimRow >= 5)
					movementId = arrow._hit ? 595 : 541;
				else
					movementId = arrow._hit ? 598 : 594;
			} else {
				movementId = arrow._hit ? 599 : 591;
			}

			ani->startMovement(movementId, 0, -1);

			if (g_gameState != 8)
				scene01_startKolRoundQueue();
		}
	}
}

// scene01_spawnArrows (40A250): the arrows of a zone, `next` is the running slot index
static void scene01_spawnArrows(int zone, int count, int *next) {
	if (count < 1)
		return;

	if (zone < -4) {
		for (int i = 0; i < count; i++) {
			Arrow &arrow = g_arrows[*next];

			arrow._launched = 0;
			arrow._row = 4;
			arrow._power = 0;
			arrow._column = scene01_kolSlot - i + 3;
			arrow._speed = (double)arrow._power * (scene01_fSpeedMax - scene01_fSpeedMin) * 0.2 + scene01_fSpeedMin;
			arrow._value = zone;

			scene01_arrowStartFlight(*next);

			arrow._delay = scene01_nArrowDelay + randomRange(scene01_nArrowDelay);
			arrow._ani->setFlags(arrow._ani->_flags | 4);
			arrow._landX += scene01_nFallPosDx / 2 - randomRange(scene01_nFallPosDx);
			arrow._landY += scene01_nHitDispY / 2 - randomRange(scene01_nHitDispY);

			(*next)++;
			profile_useAmmo(g_profile, 1, 1);
		}

		return;
	}

	// guard: the original loops for ever when the table has no entry of the zone
	bool spawned = true;

	while (count > 0 && spawned) {
		spawned = false;

		for (int i = 0; i < scene01_hitCount; i++) {
			if (scene01_hitTable[i][0] > 5 || scene01_hitTable[i][2] != zone)
				continue;

			Arrow &arrow = g_arrows[*next];

			arrow._launched = 0;
			arrow._row = scene01_hitTable[i][0];
			arrow._power = 0;
			arrow._column = scene01_kolSlot + scene01_hitTable[i][1];
			arrow._speed = (double)arrow._power * (scene01_fSpeedMax - scene01_fSpeedMin) * 0.2 + scene01_fSpeedMin;
			arrow._value = zone;

			scene01_arrowStartFlight(*next);

			arrow._delay = scene01_nArrowDelay + randomRange(scene01_nArrowDelay);
			arrow._ani->setFlags(arrow._ani->_flags | 4);
			arrow._landX += scene01_nHitDispX / 2 - randomRange(scene01_nHitDispX);
			arrow._landY += scene01_nHitDispY / 2 - randomRange(scene01_nHitDispY);

			(*next)++;
			spawned = true;
			profile_useAmmo(g_profile, 1, 1);

			if (--count < 1)
				return;
		}
	}
}

// scene01_spawnAllArrows (40A5C0)
static void scene01_spawnAllArrows() {
	int next = 0;

	scene01_spawnArrows(0, scene01_nKarbHit[0], &next);
	scene01_spawnArrows(1, scene01_nKarbHit[1] / 2, &next);
	scene01_spawnArrows(-1, scene01_nKarbHit[1] - scene01_nKarbHit[1] / 2, &next);
	scene01_spawnArrows(2, scene01_nKarbHit[2] / 2, &next);
	scene01_spawnArrows(-2, scene01_nKarbHit[2] - scene01_nKarbHit[2] / 2, &next);
	scene01_spawnArrows(3, scene01_nKarbHit[3] / 2, &next);
	scene01_spawnArrows(-3, scene01_nKarbHit[3] - scene01_nKarbHit[3] / 2, &next);
	scene01_spawnArrows(4, scene01_nKarbHit[4] / 2, &next);
	scene01_spawnArrows(-4, scene01_nKarbHit[4] - scene01_nKarbHit[4] / 2, &next);
	scene01_spawnArrows(-5, scene01_nKarbHit[5], &next);
}

// scene01_archerShoot (40A6E0)
static void scene01_archerShoot() {
	int staticsId;
	int movementId;

	game_setState(1, 0);

	switch (scene01_aimRow) {
	case 1:
		staticsId = 555;
		movementId = 576;
		break;
	case 2:
		staticsId = 558;
		movementId = 578;
		break;
	case 3:
		staticsId = 561;
		movementId = 580;
		break;
	case 4:
		staticsId = 564;
		movementId = 582;
		break;
	case 5:
		staticsId = 567;
		movementId = 584;
		break;
	default:
		staticsId = 570;
		movementId = 586;
		break;
	}

	scene01_archerAni->_callback2 = nullptr;
	scene01_archerAni->setStatic(staticsId);

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	mq->addCommandToEnd(newCommand(ANI_S01_548, kCmdSetAniQueue, scene01_nDelayAfterShot, 2, false));
	mq->addCommandToEnd(newCommand(0, kCmdMessage, MSG_SC01_3311, 3, false));
	mq->setFlags(mq->getFlags() | 1);

	g_ngi->_globalMessageQueueList->addMessageQueue(mq);

	scene01_archerAni->startMovement(movementId, mq->_listId, -1);
	g_ngi->playSound(2791, 0);
	scene01_arrowInit(0);
	profile_useAmmo(g_profile, 0, 1);
}

// scene01_updateAim (40A900)
static void scene01_updateAim() {
	int power = abs(scene01_aimStartX - g_ngi->_mouseVirtX) / scene01_nMouseSensivityX;
	int staticsId;
	int movementId;

	switch (abs(scene01_aimStartY - g_ngi->_mouseVirtY) / scene01_nMouseSensivityY) {
	case 0:
		staticsId = 553;
		movementId = 554;
		scene01_aimRow = 1;
		break;
	case 1:
		staticsId = 557;
		movementId = 556;
		scene01_aimRow = 2;
		break;
	case 2:
		staticsId = 560;
		movementId = 559;
		scene01_aimRow = 3;
		break;
	case 3:
		staticsId = 563;
		movementId = 562;
		scene01_aimRow = 4;
		break;
	case 4:
		staticsId = 566;
		movementId = 565;
		scene01_aimRow = 5;
		break;
	default:
		staticsId = 569;
		movementId = 568;
		scene01_aimRow = 6;
		break;
	}

	if (power > 4)
		power = 4;

	scene01_archerAni->setStatic(staticsId);

	if (power) {
		scene01_archerAni->startMovement(movementId, 0, -1);

		// guard: the original reads the movement without a test
		if (scene01_archerAni->currMovement())
			scene01_archerAni->currMovement()->setCurFrame(power - 1);
	}

	const int oldPower = scene01_aimPower;

	scene01_aimPower = power + 1;

	if (oldPower < power + 1)
		g_ngi->playSound(2792, 0);
	else if (oldPower > power + 1)
		g_ngi->playSound(2793, 0);
}

// scene01_hideArrows (40AA60)
static void scene01_hideArrows() {
	for (int i = 0; i < kArrows; i++) {
		g_arrows[i]._ani->setFlags(g_arrows[i]._ani->_flags & 0xFFFB);
		g_arrows[i]._active = 0;
		g_arrows[i]._delay = -1;
	}
}

// scene01_updateCursor (40AAA0)
int scene01_updateCursor() {
	updateCursorCommon();

	if (g_gameState == 2 ? g_ngi->_objectIdAtCursor == ANI_S01_548 : g_gameState == 4)
		g_ngi->_cursorId = 381;

	return g_ngi->_cursorId;
}

// sceneHandler01 (40AAE0)
int sceneHandler01(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (g_gameState == 2 && g_ngi->_objectIdAtCursor == ANI_S01_548) {
			scene01_aimStartY = g_ngi->_mouseVirtY;
			scene01_aimStartX = g_ngi->_mouseVirtX;
			scene01_aimRow = 1;
			scene01_aimPower = 1;
			game_setState(4, 0);
			scene01_archerAni->_callback2 = nullCallback;
		}
		break;

	case kMsgLButtonUp:
		if (g_gameState == 4) {
			scene01_archerShoot();
			scene01_shooter = 0;
		}
		break;

	case kMsgUpdate:
		g_ngi->_behaviorManager->update();

		if (g_gameState == 4)
			scene01_updateAim();

		scene01_updateArrows();
		break;

	case MSG_SC01_474:
		scene01_endOfVolley();
		break;

	case MSG_SC01_680:
		scene01_placeTarget();
		break;

	case MSG_SC01_681:
		if (g_arrows[0]._hit == 1)
			scene01_arrowDrop(0);
		break;

	case MSG_SC01_683:
		scene01_spawnAllArrows();
		scene01_shooter = 1;
		break;

	case MSG_SC01_685:
		scene01_hideArrows();
		break;

	case MSG_SC01_3311:
		scene01_archerAfterShot();
		break;

	case MSG_SC01_3316:
		if (!profile_getScore(g_profile, 1)) {
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
			runQueue(QU_S01_3315, 0);
		} else {
			profile_setPlayerFlag(g_profile, 0, 1);
			profile_setPlayerFlag(g_profile, 1, 0);
			runQueue(QU_S01_450, 0);
		}
		break;

	default:
		break;
	}

	return 0;
}

// scene01_loadShootResult (40ACA0)
static void scene01_loadShootResult(int index, GameVar *var) {
	int *results = &g_aimRows[index + 1]._data[2];

	results[0] = GameVar_getAttrAsInt(var, "value1");
	results[1] = GameVar_getAttrAsInt(var, "value2");
	results[2] = GameVar_getAttrAsInt(var, "value3");
	results[3] = GameVar_getAttrAsInt(var, "value4");
	results[4] = GameVar_getAttrAsInt(var, "value5");
}

// scene01_loadHitParams (40AD10)
static void scene01_loadHitParams(GameVar *var) {
	scene01_hitCount = 0;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		const char *name = GameVar_getAttrAsString(child, "name");

		if (name && !scumm_stricmp(name, "HitParams")) {
			// guard: the table has room for 20 entries
			if (scene01_hitCount >= kHitEntries)
				break;

			scene01_hitTable[scene01_hitCount][0] = GameVar_getAttrAsInt(child, "angle");
			scene01_hitTable[scene01_hitCount][1] = GameVar_getAttrAsInt(child, "ofs");
			scene01_hitTable[scene01_hitCount][2] = GameVar_getAttrAsInt(child, "accur");
			scene01_hitCount++;
		}
	}
}

// scene01_loadHitPos (40ADC0)
static void scene01_loadHitPos(int index, GameVar *var) {
	scene01_hitPos[index][0] = GameVar_getAttrAsInt(var, "dx");
	scene01_hitPos[index][1] = GameVar_getAttrAsInt(var, "dy");
}

static GameVar *settingNode(GameVar *var, const char *name) {
	return GameVar_getChildByAttrString(var, "name", name);
}

static int settingInt(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(settingNode(var, name), "value");
}

static double settingFloat(GameVar *var, const char *name) {
	return GameVar_getAttrAsFloat(settingNode(var, name), "value");
}

// scene01_loadSettings (40ADF0)
void scene01_loadSettings(Scene *sc, GameVar *var) {
	GameVar *split = var ? var->getSubVarByName("SPLIT") : nullptr;

	if (!split)
		return;

	SplitViewports viewports;
	static const char *const kRects[4] = { "rcSrc1", "rcDest1", "rcSrc2", "rcDest2" };
	int *rects[4] = { viewports._src1, viewports._dest1, viewports._src2, viewports._dest2 };

	for (int i = 0; i < 4; i++) {
		rects[i][0] = GameVar_getAttrAsInt(settingNode(split, kRects[i]), "left");
		rects[i][1] = GameVar_getAttrAsInt(settingNode(split, kRects[i]), "top");
		rects[i][2] = GameVar_getAttrAsInt(settingNode(split, kRects[i]), "right");
		rects[i][3] = GameVar_getAttrAsInt(settingNode(split, kRects[i]), "bottom");
	}

	viewports._dividerId = GameVar_getAttrAsInt(split, "dwDelimiterId");
	static_cast<SplitScene *>(sc)->setViewports(viewports);

	scene01_nMouseSensivityX = settingInt(var, "nMouseSensivityX");
	scene01_nMouseSensivityY = settingInt(var, "nMouseSensivityY");
	scene01_nDelayAfterShot = settingInt(var, "nDelayAfterShoot");
	scene01_fSpeedMin = settingFloat(var, "fSpeedMin");
	scene01_fSpeedMax = settingFloat(var, "fSpeedMax");
	scene01_nArrowSwitchX = settingInt(var, "nArrowSwitchX");
	scene01_nArrowDelay = settingInt(var, "nArrowSwitchPause");
	scene01_nFallPosX1 = settingInt(var, "nFallPosX1");
	scene01_nFallPosY1 = settingInt(var, "nFallPosY1");
	scene01_nFallPosDx = settingInt(var, "nFallPosDX");

	for (int i = 1; i <= 6; i++) {
		AimRow &row = g_aimRows[i];

		row._angle = settingFloat(var, Common::String::format("fAngle%d", i).c_str());
		row._angleR = settingFloat(var, Common::String::format("fAngle%dr", i).c_str());
		row._data[0] = settingInt(var, Common::String::format("nArrowStartDx%d", i).c_str());
		row._data[1] = settingInt(var, Common::String::format("nArrowStartDy%d", i).c_str());
		scene01_loadShootResult(i - 1, settingNode(var, Common::String::format("ShootResults%d", i).c_str()));
	}

	scene01_nKolWorkDx = settingInt(var, "nKolWorkDx");
	scene01_nKolWorkDy = settingInt(var, "nKolWorkDy");
	scene01_nKolHideDx = settingInt(var, "nKolHideDx");
	scene01_nKolHideDy = settingInt(var, "nKolHideDy");
	scene01_nKolIdlePos = settingInt(var, "nKolIdlePos");
	scene01_nTargetPosDx = settingInt(var, "nTargetPosDx");
	scene01_nTargetPosDy = settingInt(var, "nTargetPosDy");

	scene01_loadHitParams(var);

	for (int i = 0; i < 9; i++)
		scene01_loadHitPos(i, settingNode(var, Common::String::format("HitPos%d", i + 1).c_str()));

	for (int i = 0; i < 6; i++)
		scene01_nKarbHit[i] = settingInt(var, Common::String::format("nKarbHit%d", i).c_str());

	scene01_nHitDispX = settingInt(var, "nHitDispX");
	scene01_nHitDispY = settingInt(var, "nHitDispY");
	scene01_bKolAlt = settingInt(var, "bKolAlt");
}

// scene01_initScene (40BA60)
void scene01_initScene(Scene *sc, int entrance) {
	scene01_archerAni = sc->findAniObjectById(ANI_S01_548, -1);
	scene01_kolAni = sc->findAniObjectById(ANI_S01_343, -1);
	scene01_targetAni = sc->findAniObjectById(ANI_S01_677, -1);

	scene01_fSpeedMin = 0.0;
	scene01_fSpeedMax = 0.0;
	scene01_aimStartX = 0;
	scene01_aimStartY = 0;
	scene01_aimRow = 0;
	scene01_aimPower = 0;
	scene01_nArrowSwitchX = 0;
	scene01_kolSlot = 5;
	scene01_shooter = 0;

	for (int i = 0; i < kArrows; i++) {
		if (i) {
			g_arrows[i]._ani = new AniObject(g_arrows[0]._ani);
			sc->addStaticAni(g_arrows[i]._ani, true);
		} else {
			g_arrows[0]._ani = sc->findAniObjectById(ANI_S01_590, -1);
		}

		g_arrows[i]._active = 0;
		g_arrows[i]._delay = -1;
		g_arrows[i]._launched = 0;
	}

	scene01_placeTarget();
}

} // End of namespace Pilot7

} // End of namespace NGI

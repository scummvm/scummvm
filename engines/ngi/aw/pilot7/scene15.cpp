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
	ANI_S15_1987 = 1987,
	ANI_S15_413 = 413,
	ANI_S15_1311 = 1311,
	ANI_S15_333 = 333,
	ANI_S15_1984 = 1984,

	// the swinging ring: statics 2757 (hanging), 2007 (marker); movement 1985 swings
	ST_S15_2757 = 2757,
	ST_S15_2007 = 2007,
	MV_S15_1985 = 1985,

	// the Kolleague
	ST_S15_1992 = 1992,
	ST_S15_1995 = 1995,
	ST_S15_1997 = 1997,
	ST_S15_2000 = 2000,
	ST_S15_2759 = 2759,
	MV_S15_1994 = 1994,
	ST_S15_335 = 335,
	ST_S15_420 = 420,

	QU_S15_1993 = 1993,
	QU_S15_2009 = 2009,
	QU_S15_2018 = 2018,
	QU_S15_2019 = 2019,
	QU_S15_2021 = 2021,
	QU_S15_2625 = 2625,
	QU_S15_2764 = 2764,
	QU_S15_2765 = 2765,

	SND_S15_3090 = 3090,
	SND_S15_3091 = 3091,

	MSG_SC15_2016 = 2016,
	MSG_SC15_2017 = 2017,
	MSG_SC15_2020 = 2020,
	MSG_SC15_2022 = 2022,
	MSG_SC15_2622 = 2622,
	MSG_SC15_2630 = 2630,
	MSG_SC15_3316 = 3316,
	MSG_SC15_3385 = 3385,
	MSG_SC15_3417 = 3417,
	MSG_SC15_3444 = 3444,
	MSG_SC15_3445 = 3445,

	kMaxRings = 20,
	kMaxAngles = 30
};

struct Ring {
	AniObject *_ani;
	int _x;
};

int nRingDx;
int nKolRings;
int nKolRingX1;
int nKolRingY1;
int nKolStartDelay;
int nKolShowDy;
int nKolJumpnextShowDx;
int nKolJumpnextShowDy;
int nMostrightPhase;
int nRingAnchorY;
int nRingAnchorDx;
int nRingLength;
int nRingPhaseOffset;
int nPhaseAlmostGoodUnder;
int nPhaseGood;
int nPhaseAlmostGoodOver;
int nPhaseBadRight;
int nKarbRings;
int nKarbRingX1;
int nKarbRingY1;
int nKarbRingDx;
int nKarbRingDy;
int nKarbRingPhase;
int nKolFinishX;
int nKolFinishY;
double fKolCheatRatio;
double fKolCharityRatio;

int ringCount; // 483778
int started; // 48377C
int ringIndex = -1; // 483780
int timerOn; // 483784
int ticks; // 483788
int bestScore; // 48378C
int karbMode; // 483790
Ring rings[kMaxRings + 1]; // 483794
double ringAngles[kMaxAngles]; // 483838

AniObject *ani413;
AniObject *ani1987;
AniObject *ani1311;

int getInt(GameVar *var, const char *name) {
	return GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", name), "value");
}

double getFloat(GameVar *var, const char *name) {
	return GameVar_getAttrAsFloat(GameVar_getChildByAttrString(var, "name", name), "value");
}

// the number of the frames of the movement
int frameCount(const Movement *movement) {
	if (movement->_currMovement)
		return movement->_currMovement->_phases.size();

	return movement->_phases.size();
}

// the position of the animation: the one of its movement while it runs
Common::Point aniPosition(AniObject *ani) {
	const Movement *movement = ani->currMovement();

	if (movement)
		return Common::Point(movement->pivotX(), movement->pivotY());

	return Common::Point(ani->pivotX(), ani->pivotY());
}

// the frame after a phase offset, wrapped into the movement
int wrapFrame(int frame, int count) {
	if (frame < -1)
		return frame + count + 1;

	if (frame > count - 1)
		return frame - count - 1;

	return frame;
}

// the copies of the ring are removed
void removeRingCopies(Scene *scene) {
	Common::Array<AniObject *> anis = scene->_aniObjects;

	for (uint i = 0; i < anis.size(); i++) {
		AniObject *ani = anis[i];

		if (ani->_id == ANI_S15_1984 && ani->_copyId != 0) {
			scene->removeAni(ani);
			delete ani;
		}
	}
}

// scene15_restart (41E0B0)
void scene15_restart() {
	g_ngi->_gameLoader->preloadScene(315, 2023);
}

// scene15_restartRingSwing (41E0D0)
void scene15_restartRingSwing() {
	for (int i = 0; i < ringCount; i++) {
		AniObject *ring = rings[i]._ani;

		if (!ring->currMovement() && ring->getStaticsId() == ST_S15_2757)
			ring->startMovement(MV_S15_1985, 0, -1);
	}
}

// scene15_buildRings (41E160)
void scene15_buildRings(Scene *scene) {
	if (karbMode)
		return;

	Scene *saved = g_ngi->_currentScene;

	ringCount = nKolRings;
	g_ngi->_currentScene = scene;

	removeRingCopies(scene);

	AniObject *first = scene->findAniObjectById(ANI_S15_1984, 0);

	first->setStatic(ST_S15_2007);
	first->setPos(nKolRingX1, nKolRingY1);

	rings[0]._ani = first;
	rings[0]._x = first->pivotX();

	int x = first->pivotX() - nRingDx;
	const int y = first->pivotY();
	int phase = -1;

	for (int i = 0; i < ringCount - 1 && i < kMaxRings - 1; i++) {
		AniObject *ring = new AniObject(first);

		ring->setStatic(ST_S15_2007);
		ring->setPos(x, y);
		ring->setFlags(ring->_flags | 4);
		scene->addStaticAni(ring, true);

		rings[i + 1]._ani = ring;
		rings[i + 1]._x = nRingAnchorDx + x;

		ring->setStatic(ST_S15_2757);

		if (phase >= 0) {
			ring->startMovement(MV_S15_1985, 0, -1);
			ring->currMovement()->setCurFrame(phase);
		}

		phase += nRingPhaseOffset;
		phase = wrapFrame(phase, frameCount(ring->getMovement(MV_S15_1985)));

		x -= nRingDx;
	}

	g_ngi->_currentScene = saved;
}

// scene15_buildKarbRings (41E3D0)
void scene15_buildKarbRings(Scene *scene) {
	Scene *saved = g_ngi->_currentScene;

	g_ngi->_currentScene = scene;
	ringCount = nKarbRings;

	removeRingCopies(scene);

	AniObject *first = scene->findAniObjectById(ANI_S15_1984, 0);

	first->setStatic(ST_S15_2007);
	first->setPos(nKarbRingX1, nKarbRingY1);

	rings[0]._ani = first;
	rings[0]._x = first->pivotX();

	int x = first->pivotX() - nKarbRingDx;
	const int y = nKarbRingDy + first->pivotY();

	for (int i = 0; i < ringCount - 1 && i < kMaxRings - 1; i++) {
		AniObject *ring = new AniObject(first);

		ring->setStatic(ST_S15_2007);
		ring->setPos(x, y);
		ring->setFlags(ring->_flags | 4);
		scene->addStaticAni(ring, true);

		rings[i + 1]._ani = ring;
		rings[i + 1]._x = nRingAnchorDx + x;

		ring->setStatic(ST_S15_2007);

		x -= nKarbRingDx;
	}

	g_ngi->_currentScene = saved;
}

// scene15_ringFrame (41E5A0)
int scene15_ringFrame(AniObject *ring) {
	const Movement *movement = ring->currMovement();

	// guard: the original reads the movement without a test
	if (!movement)
		return -1;

	const int count = frameCount(movement);
	int frame = movement->_curFrame + count / 2 + 2;

	if (frame > count - 1)
		frame += -1 - count;

	return frame;
}

// scene15_syncSwing (41E610)
void scene15_syncSwing() {
	for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
		MessageQueue *mq = (*g_ngi->_globalMessageQueueList)[i];

		if (mq->_id != QU_S15_2009)
			continue;

		Command *cmd = mq->getCommandByIndex(0);

		// guard: the original has no test
		if (!cmd)
			continue;

		cmd->_messageNum = nKolStartDelay;

		AniObject *ring = rings[1]._ani;

		// guard: the original reads the second ring without a test
		if (!ring)
			continue;

		const Movement *movement = ring->currMovement();
		int frame = -1;
		int counter = 0;

		if (movement) {
			frame = movement->_curFrame;
			counter = movement->_counter;
		}

		const int count = frameCount(ring->getMovement(MV_S15_1985));

		frame += count / 2 + nRingPhaseOffset;
		frame = wrapFrame(frame, count);

		if (frame > -1)
			cmd->_messageNum += (counter != 0 ? -1 : 0) + frame * 2;
	}
}

// scene15_nextRing (41E730)
void scene15_nextRing() {
	ringIndex++;

	AniObject *ring = rings[ringIndex]._ani;
	const int frame = scene15_ringFrame(ring);
	const int counter = ring->currMovement() ? ring->currMovement()->_counter : 0;

	ring->setStatic(ST_S15_2007);
	ring->hide();

	const Common::Point position = aniPosition(ring);

	ani1987->setStatic(ST_S15_1992);
	ani1987->setPos(position.x, nKolShowDy + position.y);
	ani1987->setStatic(ST_S15_1995);

	if (frame != -1) {
		ani1987->startMovement(MV_S15_1994, 0, -1);
		ani1987->currMovement()->setCurFrame(frame);
		ani1987->setPos(ani1987->currMovement()->pivotX(), ani1987->currMovement()->pivotY());
		ani1987->currMovement()->_counter = counter;
	}

	game_setState(4, 0);
	g_ngi->playSound(SND_S15_3091, 0);
}

// the Kolleague falls at the position
void fall(int x, int y, int staticsId, int queueId) {
	ani1987->setStatic(staticsId);
	ani1987->setPos(x, y);
	g_ngi->_currentScene->runQueueWithAni(queueId, ani1987, 1);
}

// the Kolleague lands on the next ring
void jumpNext(int x, int y, int queueId) {
	ani1987->setStatic(ST_S15_2759);
	ani1987->setPos(nKolJumpnextShowDx + x, nKolJumpnextShowDy + y);
	g_ngi->_currentScene->runQueueWithAni(queueId, ani1987, 1);
}

// scene15_release (41E870)
void scene15_release() {
	const Movement *movement = ani1987->currMovement();
	int index = 0;

	if (movement) {
		const int frame = movement->_curFrame;

		if (frame > nMostrightPhase)
			index = nMostrightPhase * 2 - frame + 1;
		else
			index = frame + 1;
	}

	// guard: the table has 30 angles
	const double angle = index >= 0 && index < kMaxAngles ? ringAngles[index] : 0.0;
	const int x = static_cast<int>(cos(angle) * nRingLength) + rings[ringIndex]._x;
	const int y = nRingAnchorY - static_cast<int>(sin(angle) * nRingLength);

	AniObject *ring = rings[ringIndex]._ani;

	ring->setStatic(ST_S15_2757);

	if (movement) {
		ring->startMovement(MV_S15_1985, 0, -1);
		ring->currMovement()->setCurFrame(frameCount(movement) - movement->_curFrame - 1);
		ring->setFlags(ring->_flags | 4);
	}

	ring->_callback2 = nullptr;

	Scene *scene = g_ngi->_currentScene;

	if (!rings[ringIndex + 1]._ani) {
		const int frame = movement ? movement->_curFrame : 0;

		if (!movement || frame < nPhaseAlmostGoodUnder) {
			fall(x, y, ST_S15_1997, QU_S15_2018);
		} else if (frame > nPhaseBadRight) {
			fall(x, y, ST_S15_2000, QU_S15_2019);
		} else {
			ani1987->setStatic(ST_S15_2759);
			ani1987->setPos(nKolJumpnextShowDx + x, nKolJumpnextShowDy + y);

			AniHandler handler;

			handler.attachObject(ANI_S15_1987);

			MakeQueueStruct make;

			make.ani = ani1987;
			make.staticsId2 = 1998;
			make.x1 = nKolFinishX;
			make.y1 = nKolFinishY;
			make.destZ = -1;
			make.cycleCount = 1;
			make.flags = 0x4E;
			make.movementId = 2005;

			MessageQueue *mq = handler.makeRunQueue(&make);
			Command *cmd = new Command(ANI_S15_1987, 2, 1, 0, 0, 0, 1, 0, 0, 0);

			cmd->_excFlags |= 2;
			mq->addCommandToFront(cmd);

			MessageQueue *rest = new MessageQueue(scene->findMessageQueue(QU_S15_2021), 0, 0);

			mq->mergeQueue(rest);
			delete rest;

			if (!mq->run(ani1987))
				delete mq;
		}
	} else {
		if (!movement || movement->_curFrame < nPhaseAlmostGoodUnder)
			fall(x, y, ST_S15_1997, QU_S15_2018);

		movement = ani1987->currMovement();

		if (!movement || movement->_curFrame < nPhaseGood) {
			jumpNext(x, y, QU_S15_2764);
		} else if (movement->_curFrame < nPhaseAlmostGoodOver) {
			ani1987->setStatic(ST_S15_2759);
			ani1987->setPos(nKolJumpnextShowDx + x, nKolJumpnextShowDy + y);
			scene->runQueue(QU_S15_1993, 1);
			scene->_x = -nRingDx;
		} else if (movement->_curFrame >= nPhaseBadRight) {
			fall(x, y, ST_S15_2000, QU_S15_2019);
		} else {
			ani1987->setStatic(ST_S15_2759);
			ani1987->setPos(nKolJumpnextShowDx + x, nKolJumpnextShowDx + y);
			scene->runQueueWithAni(QU_S15_2765, ani1987, 1);
		}
	}

	game_setState(1, 0);
	g_ngi->playSound(SND_S15_3090, 0);
}

// scene15_onClick (41ECF0)
void scene15_onClick() {
	if (g_gameState & 2) {
		if (g_ngi->_objectIdAtCursor == 1980) {
			AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_S15_333);

			ani->setStatic(ST_S15_335);
			g_ngi->_currentScene->runQueueWithAni(QU_S15_2009, ani, 1);
			game_setState(1, 0);
		}
	} else if (g_gameState & 4) {
		scene15_release();
		timerOn = 1;
	}
}

// scene15_loadAngles (41F110)
void scene15_loadAngles(GameVar *var) {
	int count = 0;

	for (GameVar *node = var ? var->_subVars : nullptr; node; node = node->_nextVarObj) {
		const char *name = GameVar_getAttrAsString(node, "name");

		if (name && strstr(name, "fRingAngle")) {
			// guard: the table has 30 angles
			if (count < kMaxAngles)
				ringAngles[count] = GameVar_getAttrAsFloat(node, "value");

			count++;
		}
	}
}

} // End of anonymous namespace

// sceneHandler15 (41ED80)
int sceneHandler15(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		scene15_onClick();
		break;
	case kMsgUpdate:
		if (started && !ani1987->currMovement() && ani1987->getStaticsId() == 1995)
			ani1987->startMovement(MV_S15_1994, 0, -1);

		scene15_restartRingSwing();
		g_ngi->_behaviorManager->update();

		if (timerOn) {
			ticks++;
			InfoPanel_setTimerText(g_infoPanel, 0, ticks * 7);
			InfoPanel_setTimerText(g_infoPanel, 1, ticks * 7);
		}

		break;
	case MSG_SC15_2016:
		ani413->setStatic(ST_S15_420);
		ani413->hide();
		break;
	case MSG_SC15_2017:
		started = 1;
		ringIndex = 0;
		scene15_syncSwing();
		break;
	case MSG_SC15_2020:
		scene15_nextRing();
		break;
	case MSG_SC15_2022:
		scene15_restart();
		break;
	case MSG_SC15_2622:
		ringIndex++;
		rings[ringIndex]._ani->setFlags(rings[ringIndex]._ani->_flags & 0xFFFB);
		break;
	case MSG_SC15_2630:
		if (karbMode) {
			rings[ringIndex]._ani->setStatic(ST_S15_2757);
			rings[ringIndex]._ani->startMovement(MV_S15_1985, 0, -1);
			rings[ringIndex]._ani->currMovement()->setCurFrame(nKarbRingPhase);
			rings[ringIndex]._ani->setFlags(rings[ringIndex]._ani->_flags | 4);
		}

		break;
	case MSG_SC15_3316:
		if (profile_getScore(g_profile, 1) > 0) {
			g_ngi->_currentScene->runQueue(QU_S15_2009, 0);
			profile_setPlayerFlag(g_profile, 0, 1);
			profile_setPlayerFlag(g_profile, 1, 0);
		} else {
			g_ngi->_currentScene->runQueue(QU_S15_2625, 0);
			profile_setPlayerFlag(g_profile, 0, 0);
			profile_setPlayerFlag(g_profile, 1, 1);
		}

		break;
	case MSG_SC15_3385:
		profile_addScore(g_profile, 1, ticks);
		timerOn = 0;
		break;
	case MSG_SC15_3417:
		profile_setScore(g_profile, 0, 0);
		profile_addScore(g_profile, 0, static_cast<int>(ticks * fKolCheatRatio));
		timerOn = 0;
		break;
	case MSG_SC15_3444:
		timerOn = 1;
		break;
	case MSG_SC15_3445: {
		timerOn = 0;

		const int old = profile_getScore(g_profile, 0);

		profile_setScore(g_profile, 0, 0);
		profile_addScore(g_profile, 0, static_cast<int>(static_cast<double>(ringCount) * ticks / (ringIndex + 1) * fKolCharityRatio));

		bestScore = profile_getScore(g_profile, 0);

		if (bestScore < old) {
			profile_setScore(g_profile, 0, old);
			bestScore = old;
		}

		break;
	}
	default:
		break;
	}

	return 0;
}

// scene15_updateCursor (41ED30)
int scene15_updateCursor() {
	updateCursorCommon();

	if (g_gameState & 2) {
		if (g_ngi->_objectIdAtCursor == 1980) {
			g_ngi->_cursorId = 381;
			return 381;
		}
	} else if (g_gameState & 4) {
		g_ngi->_cursorId = 381;
		return 381;
	}

	return g_ngi->_cursorId;
}

// scene15_loadSettings (41F160)
void scene15_loadSettings(Scene *sc, GameVar *var) {
	nRingDx = getInt(var, "nRingDx");
	nKolRings = getInt(var, "nKolRings");
	nKolRingX1 = getInt(var, "nKolRingX1");
	nKolRingY1 = getInt(var, "nKolRingY1");
	nKolStartDelay = getInt(var, "nKolStartDelay");
	nKolShowDy = getInt(var, "nKolShowDy");
	nKolJumpnextShowDx = getInt(var, "nKolJumpnextShowDx");
	nKolJumpnextShowDy = getInt(var, "nKolJumpnextShowDy");
	nMostrightPhase = getInt(var, "nMostrightPhase");
	nRingAnchorY = getInt(var, "nRingAnchorY");
	nRingAnchorDx = getInt(var, "nRingAnchorDx");
	nRingLength = getInt(var, "nRingLength");
	nRingPhaseOffset = getInt(var, "nRingPhaseOffset");
	nPhaseAlmostGoodUnder = getInt(var, "nPhaseAlmostGoodUnder");
	nPhaseGood = getInt(var, "nPhaseGood");
	nPhaseAlmostGoodOver = getInt(var, "nPhaseAlmostGoodOver");
	nPhaseBadRight = getInt(var, "nPhaseBadRight");
	nKarbRings = getInt(var, "nKarbRings");
	nKarbRingX1 = getInt(var, "nKarbRingX1");
	nKarbRingY1 = getInt(var, "nKarbRingY1");
	nKarbRingDx = getInt(var, "nKarbRingDx");
	nKarbRingDy = getInt(var, "nKarbRingDy");
	nKarbRingPhase = getInt(var, "nKarbRingPhase");
	nKolFinishX = getInt(var, "nKolFinishX");
	nKolFinishY = getInt(var, "nKolFinishY");
	fKolCheatRatio = getFloat(var, "fKolCheatRatio");
	fKolCharityRatio = getFloat(var, "fKolCharityRatio");
	g_ngi->_scrollSpeed = getInt(var, "nScrollDelta");

	scene15_loadAngles(var);
	scene15_buildRings(sc);
}

// scene15_initScene (41F5D0)
void scene15_initScene(Scene *sc, int entrance) {
	ani1987 = sc->findAniObjectByCopy(ANI_S15_1987);
	ani413 = sc->findAniObjectByCopy(ANI_S15_413);
	ani1311 = sc->findAniObjectByCopy(ANI_S15_1311);

	started = 0;
	ringIndex = -1;
	timerOn = 0;
	ticks = 0;

	for (int i = 0; i < kMaxRings + 1; i++) {
		rings[i]._ani = nullptr;
		rings[i]._x = 0;
	}

	for (int i = 0; i < kMaxAngles; i++)
		ringAngles[i] = 0.0;

	if (profile_getScore(g_profile, 1) > 0) {
		ani1311->hide();
		karbMode = 0;
		scene15_buildRings(sc);
	} else {
		ani1987->hide();
		ani413->hide();
		sc->findAniObjectByCopy(ANI_S15_333)->hide();
		sc->findAniObjectByCopy(1980)->hide();
		karbMode = 1;
		scene15_buildKarbRings(sc);
	}

	if (entrance == 2023) {
		if (bestScore != 0)
			profile_setScore(g_profile, 0, bestScore);
	} else {
		bestScore = 0;
	}
}

} // End of namespace Pilot7

} // End of namespace NGI

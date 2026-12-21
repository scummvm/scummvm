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
	ANI_S10_1755 = 1755,	// the referee
	ANI_S10_1773 = 1773,	// a fencer
	ANI_S10_1777 = 1777,	// the other fencer

	NODE_S10_1744 = 1744,	// the player
	NODE_S10_1758 = 1758,	// the computer

	ST_S10_1757 = 1757,

	MV_S10_1756 = 1756,
	MV_S10_1774 = 1774,
	MV_S10_1778 = 1778,

	QU_S10_3415 = 3415,

	MSG_SC10_1770 = 1770,
	MSG_SC10_1771 = 1771,
	MSG_SC10_1772 = 1772,
	MSG_SC10_1782 = 1782,
	MSG_SC10_2709 = 2709,
	MSG_SC10_2710 = 2710,
	MSG_SC10_2711 = 2711,
	MSG_SC10_2712 = 2712,

	SND_S10_2991 = 2991,
	SCENE_ID_310 = 310
};

Fencer scene10_fencer1744;	// 478638
Fencer scene10_fencer1758;	// 478598
int scene10_roundActive;	// 4786D8
int scene10_nWalkX1;		// 4786DC
int scene10_nWalkX2;		// 4786E0
AniObject *scene10_ani1773;	// 4786E4
AniObject *scene10_ani1777;	// 4786E8
AniObject *scene10_ani1755;	// 4786EC

// nullsub_1
void nullsub(int *) {
}

// the id of the movement that runs, 0 without one
int movementId(AniObject *ani) {
	return ani->currMovement() ? ani->currMovement()->_id & 0xFFFF : 0;
}

// the percentage of the 15 bit random numbers
int randomNumber() {
	return static_cast<int>(g_ngi->_rnd.getRandomNumber(32767));
}

int randomLimit(int percent) {
	return percent * 32767 / 100;
}

int absolute(int value) {
	return value < 0 ? -value : value;
}

// the fencer stands on its statics at the place of its centre
void placeFencer(Fencer *f) {
	AniObject *ani = f->_ani;

	ani->setStatic(f->_uIdStaticsNorm & 0xFFFF);
	ani->setPos(f->_centerX - f->_nCenterOfsDx, ani->pivotY());
}

} // End of anonymous namespace

// Fencer_ctor (415700)
void Fencer_ctor(Fencer *f) {
	memset(f, 0, sizeof(Fencer));
}

// Fencer_dtor (415820): resets the vtable pointer
void Fencer_dtor(Fencer *f) {
}

// Fencer_init (415830)
void Fencer_init(Fencer *f) {
	AniObject *ani = g_ngi->_currentScene->findAniObjectById(f->_aniId, -1);

	f->_ani = ani;
	f->_lives = f->_nMaxLives;
	f->_stateTimer = f->_nStateDelay;

	// guard: the original reads the position without a test
	f->_centerX = (ani ? ani->pivotX() : 0) + f->_nCenterOfsDx;
}

// Fencer_load (415880)
int Fencer_load(Fencer *f, GameVar *node) {
	scene_applyDifficultyOverrides(node);

	f->_aniId = GameVar_getAttrAsInt(node, "id");
	f->_uIdStepFw = GameVar_getAttrAsInt(node, "uIdStepFw");
	f->_uIdStepBk = GameVar_getAttrAsInt(node, "uIdStepBk");
	f->_uIdPrick = GameVar_getAttrAsInt(node, "uIdPrick");
	f->_uIdPrickFw = GameVar_getAttrAsInt(node, "uIdPrickFw");
	f->_uIdBlock = GameVar_getAttrAsInt(node, "uIdBlock");
	f->_uIdBlockBk = GameVar_getAttrAsInt(node, "uIdBlockBk");
	f->_uIdWound = GameVar_getAttrAsInt(node, "uIdWound");
	f->_uIdDie = GameVar_getAttrAsInt(node, "uIdDie");
	f->_uIdStaticsNorm = GameVar_getAttrAsInt(node, "uIdStaticsNorm");
	f->_nMaxLives = GameVar_getAttrAsInt(node, "nMaxLives");
	f->_nPrickDx = GameVar_getAttrAsInt(node, "nPrickDx");
	f->_nWoundDist = GameVar_getAttrAsInt(node, "nWoundDist");
	f->_nMinDist = GameVar_getAttrAsInt(node, "nMinDist");
	f->_nMouseSensivity = GameVar_getAttrAsInt(node, "nMouseSensivity");
	f->_nCenterOfsDx = GameVar_getAttrAsInt(node, "nCenterOfsDx");
	f->_nStateDelay = GameVar_getAttrAsInt(node, "nStateDelay");
	f->_nOffenseParam = GameVar_getAttrAsInt(node, "nOffenseParam");
	f->_nDefenseParam = GameVar_getAttrAsInt(node, "nDefenseParam");
	f->_nFlexibility = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nFlexibility"), "value");
	f->_nMaxAwareness = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nMaxAwareness"), "value");
	f->_nMinAwareness = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nMinAwareness"), "value");
	f->_nMaxAggression = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nMaxAggression"), "value");
	f->_nMinAggression = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nMinAggression"), "value");
	f->_nWoundAggressionInc = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nWoundAggressionInc"), "value");
	f->_nWoundAwarenessInc = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nWoundAwarenessInc"), "value");
	f->_nAttackAggressionInc = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nAttackAggressionInc"), "value");
	f->_nAttackAwarenessInc = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nAttackAwarenessInc"), "value");
	f->_nMaxPricksSkipped = GameVar_getAttrAsInt(GameVar_getChildByAttrString(node, "name", "nMaxPricksSkipped"), "value");

	return 1;
}

// Fencer_addAwareness (415B40)
void Fencer_addAwareness(Fencer *f, int value) {
	f->_awareness += value;

	if (f->_awareness > f->_nMaxAwareness)
		f->_awareness = f->_nMaxAwareness;

	if (f->_awareness < f->_nMinAwareness)
		f->_awareness = f->_nMinAwareness;
}

// Fencer_addAggression (415B70)
void Fencer_addAggression(Fencer *f, int value) {
	f->_aggression += value;

	if (f->_aggression > f->_nMaxAggression)
		f->_aggression = f->_nMaxAggression;

	if (f->_aggression < f->_nMinAggression)
		f->_aggression = f->_nMinAggression;
}

// scene10_fencerStepBack (4161E0)
static int scene10_fencerStepBack(Fencer *f) {
	AniObject *ani = f->_ani;

	if (ani->currMovement() && movementId(ani) != f->_uIdStepFw)
		return 0;

	if (f->_flags & 1) {
		if (f->_centerX >= scene10_nWalkX2)
			return 0;
	} else if (f->_centerX <= scene10_nWalkX1) {
		return 0;
	}

	placeFencer(f);
	ani->startMovement(f->_uIdStepBk, 0, -1);
	return 1;
}

// scene10_fencerStepForward (416280)
static int scene10_fencerStepForward(Fencer *f) {
	AniObject *ani = f->_ani;

	if (ani->currMovement() && movementId(ani) != f->_uIdStepBk)
		return 0;

	if (absolute(f->_opponent->_centerX - f->_centerX) <= f->_nMinDist)
		return 0;

	placeFencer(f);
	ani->startMovement(f->_uIdStepFw, 0, -1);
	return 1;
}

// scene10_fencerInReach (416310)
static int scene10_fencerInReach(Fencer *f) {
	const int prickDx = f->_nPrickDx;
	Fencer *opp = f->_opponent;

	if (prickDx > 0) {
		if (opp->_centerX - f->_centerX - prickDx <= opp->_nWoundDist)
			return 1;
	}

	if (prickDx < 0) {
		if (f->_centerX - opp->_centerX + prickDx <= opp->_nWoundDist)
			return 1;
	}

	return 0;
}

// Fencer_attack (415BA0)
void Fencer_attack(Fencer *f) {
	AniObject *ani = f->_ani;
	bool fromStepForward = false;

	if (ani->currMovement()) {
		const int id = movementId(ani);

		if (id != f->_uIdStepFw && id != f->_uIdStepBk)
			return;

		fromStepForward = id == f->_uIdStepFw;
	}

	placeFencer(f);

	if (fromStepForward && absolute(f->_opponent->_centerX - f->_centerX) > f->_nMinDist)
		ani->startMovement(f->_uIdPrickFw, 0, -1);
	else
		ani->startMovement(f->_uIdPrick, 0, -1);

	Fencer_reactToAttack(f->_opponent);
	Fencer_addAwareness(f, f->_nAttackAwarenessInc);
}

// Fencer_block (415C70)
void Fencer_block(Fencer *f) {
	AniObject *ani = f->_ani;

	if (!(f->_flags & 1) && ani->currMovement()) {
		const int id = movementId(ani);

		if (id != f->_uIdStepFw && id != f->_uIdStepBk && id != f->_uIdWound)
			return;
	}

	if (f->_flags & 2)
		return;

	const bool fromStepBack = ani->currMovement() && movementId(ani) == f->_uIdStepBk;

	placeFencer(f);

	if (fromStepBack) {
		ani->startMovement(f->_uIdBlockBk, 0, -1);
	} else if ((f->_flags & 1) && !(randomNumber() & 1) && f->_centerX < scene10_nWalkX2) {
		ani->startMovement(f->_uIdBlockBk, 0, -1);
	} else {
		ani->startMovement(f->_uIdBlock, 0, -1);
	}

	f->_flags |= 2;
}

// Fencer_getHit (415D70)
int Fencer_getHit(Fencer *f) {
	Fencer_addAwareness(f, f->_nWoundAwarenessInc);
	Fencer_addAggression(f, f->_nWoundAggressionInc);

	if (f->_flags & 2)
		return 0;

	f->_lives--;
	placeFencer(f);

	if (f->_lives > 0)
		f->_ani->startMovement(f->_uIdWound, 0, -1);
	else
		f->_ani->startMovement(f->_uIdDie, 0, -1);

	return 1;
}

// Fencer_reactToAttack (415E10)
void Fencer_reactToAttack(Fencer *f) {
	if (!(f->_flags & 1))
		return;

	if (randomNumber() >= randomLimit(f->_awareness))
		return;

	if (f->_flags & 2)
		return;

	if (scene10_fencerInReach(f->_opponent))
		Fencer_block(f);
}

// Fencer_update (415E70)
void Fencer_update(Fencer *f) {
	AniObject *ani = f->_ani;
	Fencer *opp = f->_opponent;

	if (!ani->currMovement() || movementId(ani) == f->_uIdStepFw || movementId(ani) == f->_uIdStepBk)
		f->_centerX = f->_nCenterOfsDx + ani->pivotX();

	if (f->_flags & 1) {
		if (f->_stateTimer > 0) {
			f->_stateTimer--;

			if (ani->currMovement() && movementId(ani) == f->_uIdStepFw && absolute(opp->_centerX - f->_centerX) < f->_nMinDist)
				placeFencer(f);

			return;
		}

		if (randomNumber() < randomLimit(f->_aggression)) {
			if (absolute(f->_centerX - opp->_centerX + f->_nPrickDx) > opp->_nWoundDist) {
				scene10_fencerStepForward(f);
				f->_stateTimer = f->_nStateDelay;
				return;
			}

			if ((randomNumber() & 1) && f->_pricksSkipped < f->_nMaxPricksSkipped) {
				scene10_fencerStepBack(f);
				f->_stateTimer = f->_nStateDelay;
				f->_pricksSkipped++;
				return;
			}

			Fencer_attack(f);
			f->_stateTimer = f->_nStateDelay;
			f->_pricksSkipped = 0;
			return;
		}

		if (randomNumber() < randomLimit(f->_awareness)) {
			if (absolute(f->_centerX - opp->_centerX + f->_nPrickDx) <= opp->_nWoundDist) {
				scene10_fencerStepBack(f);
				f->_stateTimer = f->_nStateDelay;
				return;
			}

			Fencer_addAggression(f, f->_nFlexibility);
			f->_stateTimer = f->_nStateDelay;
			return;
		}

		Fencer_addAggression(f, f->_nFlexibility);
		Fencer_addAwareness(f, -f->_nFlexibility);
		f->_stateTimer = f->_nStateDelay;
		return;
	}

	const int centerX = f->_centerX;
	const int dx = g_ngi->_mouseVirtX - centerX;

	if (dx > f->_nMouseSensivity && centerX < scene10_nWalkX2) {
		Movement *mov = ani->currMovement();

		if (!mov || movementId(ani) == f->_uIdStepBk) {
			if (absolute(opp->_centerX - centerX) > f->_nMinDist) {
				placeFencer(f);
				ani->startMovement(f->_uIdStepFw, 0, -1);
				return;
			}
		}

		if (!mov || movementId(ani) != f->_uIdStepFw)
			return;

		if (absolute(opp->_centerX - centerX) >= f->_nMinDist)
			return;

		placeFencer(f);
		return;
	}

	if (dx < -f->_nMouseSensivity && centerX > scene10_nWalkX1) {
		if (!ani->currMovement() || movementId(ani) == f->_uIdStepFw) {
			placeFencer(f);
			ani->startMovement(f->_uIdStepBk, 0, -1);
		}
	}
}

// scene10_endRound (4163D0)
static void scene10_endRound() {
	game_setState(1, 0);
	scene10_roundActive = 0;
	runQueue(QU_S10_3415, 1);
}

// scene10_updateLifeBars (416400)
static void scene10_updateLifeBars() {
	if (scene10_fencer1744._lives < 1 || scene10_fencer1758._lives < 1)
		scene10_endRound();

	// guard: the original divides by the maximum of the lives
	if (scene10_fencer1744._nMaxLives)
		InfoPanel_setProgress(g_infoPanel, 0, scene10_fencer1744._lives * 100 / scene10_fencer1744._nMaxLives);

	if (scene10_fencer1758._nMaxLives)
		InfoPanel_setProgress(g_infoPanel, 1, scene10_fencer1758._lives * 100 / scene10_fencer1758._nMaxLives);
}

// scene10_startRound (416360)
static void scene10_startRound() {
	Fencer_init(&scene10_fencer1744);
	Fencer_init(&scene10_fencer1758);

	scene10_ani1773->_callback2 = nullsub;
	scene10_ani1773->startMovement(MV_S10_1774, 0, -1);
	scene10_ani1777->_callback2 = nullsub;
	scene10_ani1777->startMovement(MV_S10_1778, 0, -1);

	scene10_updateLifeBars();
	scene10_roundActive = 1;
}

// scene10_refereeReact (416460)
static void scene10_refereeReact() {
	AniObject *ani = scene10_ani1755;

	if (!ani->currMovement() && ani->currStatics() && (ani->currStatics()->_id & 0xFFFF) == ST_S10_1757)
		ani->startMovement(MV_S10_1756, 0, -1);
}

// sceneHandler10 (4164A0)
int sceneHandler10(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case kMsgUpdate:
		if (scene10_roundActive) {
			Fencer_update(&scene10_fencer1744);
			Fencer_update(&scene10_fencer1758);
		}

		g_ngi->_behaviorManager->update();
		break;
	case kMsgLButtonDown:
		if (g_gameState & 4)
			Fencer_attack(&scene10_fencer1744);
		break;
	case kMsgRButtonDown2004:
		if (g_gameState & 4)
			Fencer_block(&scene10_fencer1744);
		break;
	case MSG_SC10_1770:
		profile_setPlayerFlag(g_profile, 0, 1);
		profile_setPlayerFlag(g_profile, 1, 1);
		scene10_startRound();
		break;
	case MSG_SC10_1771:
		if (scene10_roundActive) {
			g_ngi->playSound(SND_S10_2991, 0);

			if (scene10_fencerInReach(&scene10_fencer1744)) {
				if (Fencer_getHit(&scene10_fencer1758))
					profile_addScore(g_profile, 0, 1);

				scene10_refereeReact();
			}

			scene10_updateLifeBars();
		}
		break;
	case MSG_SC10_1772:
		if (scene10_roundActive) {
			// the original calls the reach test and does not look at the result
			scene10_fencerInReach(&scene10_fencer1758);

			if (Fencer_getHit(&scene10_fencer1744))
				profile_addScore(g_profile, 1, 1);

			scene10_updateLifeBars();
		}
		break;
	case MSG_SC10_1782:
		g_ngi->_gameLoader->preloadScene(SCENE_ID_310, SCENE_ID_310);
		break;
	case MSG_SC10_2709:
		scene10_fencer1744._flags |= 2;
		break;
	case MSG_SC10_2710:
		scene10_fencer1744._flags &= ~2;
		break;
	case MSG_SC10_2711:
		scene10_fencer1758._flags |= 2;
		break;
	case MSG_SC10_2712:
		scene10_fencer1758._flags &= ~2;
		break;
	default:
		break;
	}

	return 0;
}

// scene10_loadSettings (416670)
void scene10_loadSettings(Scene *sc, GameVar *var) {
	Fencer_load(&scene10_fencer1744, GameVar_getChildByAttrInt(var, "id", NODE_S10_1744));
	Fencer_load(&scene10_fencer1758, GameVar_getChildByAttrInt(var, "id", NODE_S10_1758));

	scene10_nWalkX1 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkX1"), "value");
	scene10_nWalkX2 = GameVar_getAttrAsInt(GameVar_getChildByAttrString(var, "name", "nWalkX2"), "value");
}

// scene10_initScene (416710)
void scene10_initScene(Scene *sc, int entrance) {
	scene10_ani1755 = sc->findAniObjectById(ANI_S10_1755, -1);
	scene10_ani1773 = sc->findAniObjectById(ANI_S10_1773, -1);
	scene10_ani1777 = sc->findAniObjectById(ANI_S10_1777, -1);

	scene10_roundActive = 0;
	scene10_fencer1744._flags = 0;
	scene10_fencer1744._opponent = &scene10_fencer1758;
	scene10_fencer1758._flags = 1;
	scene10_fencer1758._opponent = &scene10_fencer1744;
}

int scene10_updateCursor() {
	return NGI::defaultUpdateCursor();
}

} // End of namespace Pilot7

} // End of namespace NGI

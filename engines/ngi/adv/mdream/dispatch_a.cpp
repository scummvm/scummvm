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

#include "common/textconsole.h"
#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/mdream/dispatcher.h"
#include "ngi/adv/mdream/inert_env.h"
#include "ngi/adv/mdream/rules.h"

namespace NGI {

namespace Mdream {

namespace {

// the id of the end statics of the movement (CMovement +44), 0 without one
int endStaticsId(Movement *movement) {
	return movement && movement->_nextStatic ? movement->_nextStatic->_id : 0;
}

} // End of anonymous namespace

// The router of kinds up to 998 and MSG_TEST_DIST
bool Dispatcher::partA(Message *msg) {
	switch (msg->_cmd) {
	case 138:	// MSG_VORON_BOY_DIST
		return run(&Dispatcher::onVoronBoyDist, "onVoronBoyDist", msg);
	case 79:	// MSG_TEST_HIT_BOY
		return run(&Dispatcher::onTestHitBoy, "onTestHitBoy", msg);
	case 183:	// MSG_STOP_SHIFT
		return run(&Dispatcher::onStopShift, "onStopShift", msg);
	case 171:	// MSG_VORON_SHIFT
		return run(&Dispatcher::onVoronShift, "onVoronShift", msg);
	case 204:	// MSG_BASKET_FALLING
		return run(&Dispatcher::onBasketFalling, "onBasketFalling", msg);
	case 205:	// MSG_BASKET_HITS
		return run(&Dispatcher::onBasketHits, "onBasketHits", msg);
	case 214:	// MSG_TEST_DIST
		return run(&Dispatcher::onTestDist, "onTestDist", msg);
	case 311:	// MSG_SHOW_POT
		return run(&Dispatcher::onShowPot, "onShowPot", msg);
	case 282:	// MSG_BOY_SCARED
		return run(&Dispatcher::onBoyScared, "onBoyScared", msg);
	case 330:	// MSG_BOY_HIDE
		return run(&Dispatcher::onBoyHide, "onBoyHide", msg);
	case 312:	// MSG_HIDE_POT
		return run(&Dispatcher::onHidePot, "onHidePot", msg);
	case 332:	// MSG_SHOW_SQUIRREL
		return run(&Dispatcher::onShowSquirrel, "onShowSquirrel", msg);
	case 429:	// MSG_DROP_STONE
		return run(&Dispatcher::onDropStone, "onDropStone", msg);
	case 463:	// MSG_NEGATIVE_SHIFT
		return run(&Dispatcher::onNegativeShift, "onNegativeShift", msg);
	case 456:	// MSG_STUMP_SCARES
		return run(&Dispatcher::onStumpScares, "onStumpScares", msg);
	case 499:	// MSG_HIDE_MUSH
		return run(&Dispatcher::onHideMush, "onHideMush", msg);
	case 489:	// MSG_MUSHROOM_SHOW
		return run(&Dispatcher::onMushroomShow, "onMushroomShow", msg);
	case 523:	// MSG_TEST_MUSH_HERE
		return run(&Dispatcher::onTestMushHere, "onTestMushHere", msg);
	case 561:	// MSG_TEST_BAD_MUSH
		return run(&Dispatcher::onTestBadMush, "onTestBadMush", msg);
	case 608:	// MSG_HIDE_SWING_MUSH
		return run(&Dispatcher::onHideSwingMush, "onHideSwingMush", msg);
	case 616:	// MSG_STONE_FALLING
		return run(&Dispatcher::onStoneFalling, "onStoneFalling", msg);
	case 764:	// MSG_WOLF_SCARES_BOY
		return run(&Dispatcher::onWolfScaresBoy, "onWolfScaresBoy", msg);
	case 695:	// MSG_MUSHMAN_SHOW
		return run(&Dispatcher::onMushmanShow, "onMushmanShow", msg);
	case 998:	// MSG_STOP_NOW
		return run(&Dispatcher::onStopNow, "onStopNow", msg);
	case 827:	// MSGWAV_BOY_CHOOSE_CRY_BEAR
		return run(&Dispatcher::onBoyChooseCryBear, "onBoyChooseCryBear", msg);
	default:
		return false;
	}
}

// MSG_VORON_BOY_DIST (41DDC0) 920-940
void Dispatcher::onVoronBoyDist(Message *msg) {
	AniObject *voron = objectById(115);

	if (!voron || !_hero)
		return;

	if (!(voron->_flags & 8))
		return;

	if (ABS(voron->pivotX() - _hero->pivotX()) >= 250)
		return;

	post(0, 1049);
}

// MSG_TEST_HIT_BOY (41D9A2) 941-1059
void Dispatcher::onTestHitBoy(Message *msg) {
	const int parent = msg->_parentId & 0xFFFF;

	if (!_hero)
		return;

	if (parent == 54) {
		if (_chapter != 54)
			return;

		AniObject *stump = objectById(54);

		if (!stump)
			return;

		MessageQueue *queue;

		if (_env->aniPixelOverlap(stump, _hero)) {
			if (_hero->_id == 2) {
				if (!_inputEnabled)
					return;

				post(54, 1034);
				return;
			}

			if (_hero->_id != 163 || ((_hero->_flags & 1) && movementIdOf(_hero) == 187))
				return;

			_env->aniMoveToStaticChain(_hero, 318);
			queue = copyQueue(592);
		} else {
			if (_hero->_id != 163 || (_hero->_flags & 1))
				return;

			_env->aniMoveToStaticChain(_hero, 318);
			queue = copyQueue(592);
		}

		_env->aniSetMessageQueue(_hero, queue);
		_env->aniSetStepMotion(_hero, 0, 0, -12, 0, 0);
	} else if (parent == 115) {
		AniObject *voron = objectById(115);

		if (_chapter != 115 || !voron || movementIdOf(voron) != 120 || !_env->aniPixelOverlap(voron, _hero))
			return;

		post(0, 843);
		post(115, 1050);
	} else if (parent == 255) {
		if (_chapter != 255)
			return;

		AniObject *wolf = objectById(255);

		if (!wolf || !_env->aniPixelOverlap(wolf, _hero))
			return;

		post(0, 842);
		post(255, 1065);

		if (czechRules() && _hero->_id == 163)
			_wolfAttackCount = 0;
	}
}

// MSG_STOP_SHIFT (41DF67) 1067-1073
void Dispatcher::onStopShift(Message *msg) {
	AniObject *ani = objectById(msg->_parentId & 0xFFFF);

	if (ani)
		_env->aniSetStepMotion(ani, 0, 0, 0, 0, 0);
}

// MSG_VORON_SHIFT (41DE63) 1075-1110
void Dispatcher::onVoronShift(Message *msg) {
	AniObject *voron = objectById(115);
	Movement *heroMovement = _hero ? _hero->currMovement() : nullptr;

	if (!voron || !heroMovement || !voron->currMovement())
		return;

	const int offset = _env->aniMovementTotalOffsetX(voron, 120);
	int targetX;
	int targetY;
	int stepY;

	if (heroMovement->_id == 69 && (_hero->_flags & 1))
		targetX = heroMovement->pivotX() - 200;
	else
		targetX = heroMovement->pivotX() - 50;

	if (_ravenGlidePending) {
		targetY = _hero->pivotY() - _env->aniPivotXY(_hero).y + 60;
		stepY = (targetY - voron->currMovement()->pivotY() + 14) / 9;
		_ravenGlidePending = 0;
		_walkLeftAllowed = 0;
	} else {
		stepY = 0;
		targetY = voron->pivotY();
		_walkLeftAllowed = 1;
	}

	const int voronX = voron->currMovement()->pivotX();

	_env->aniSetStepMotion(voron, targetX, targetY, (targetX - voronX - offset) / 9, stepY, 0);
}

// MSG_BASKET_FALLING (41DF9B) 1117-1121
void Dispatcher::onBasketFalling(Message *msg) {
	if (_hero)
		_env->aniGotoMovementEnd(_hero);
}

// MSG_BASKET_HITS (41DFAB) 1122-1265
void Dispatcher::onBasketHits(Message *msg) {
	if (!_hero)
		return;

	_env->aniGotoMovementEnd(_hero);

	Movement *heroMovement = _hero->currMovement();
	const int moveX = heroMovement ? heroMovement->pivotX() : 0;

	if (_stageBasketDone) {
		scene()->_x = 0;
		scene()->_y = 0;

		MessageQueue *queue = copyQueue(315);
		Command *command = queue->getCommandByIndex(0);

		if (command)
			command->_x = moveX;

		_env->aniSetMessageQueue(_hero, queue);
	} else {
		MessageQueue *queue = copyQueue(203);
		Command *command = queue->getCommandByIndex(1);

		// the build of 1999 stops the squirrels here
		if (czechRules()) {
			AniObject *squirrel1 = objectById(216);
			AniObject *squirrel2 = objectById(228);

			// crash guard: the exe reads the squirrels without a test
			if (squirrel1)
				_env->aniSetMessageQueue(squirrel1, nullptr);

			if (squirrel2)
				_env->aniSetMessageQueue(squirrel2, nullptr);
		}

		if (command)
			command->_x = moveX;

		addCmdMsg(queue, 21, 0, 867);
		addCmdMsg(queue, 20, 0, 870);
		addCmdMsg(queue, 13, 188, 1006);
		addCmdMsg(queue, 10, 0, 635);
		addCmdMsg(queue, 9, 0, 633);
		addCmdMsg(queue, 8, 246, 1009);
		addCmdMsg(queue, 7, 0, 632);
		addCmdMsg(queue, 3, 0, 631);
		addCmdMsg(queue, 4, 0, 634);
		_env->aniSetMessageQueue(_hero, queue);
		_env->timerSetCount(_timers.carefull, 120);
	}
}

// MSG_TEST_DIST (41E403) 1268-2581
void Dispatcher::onTestDist(Message *msg) {
	if (czechRules())
		testDistCursor();

	testDistCameraScroll();

	if (_hero) {
		testDistCarefulZone();
		testDistForestDrift();
		testDistBackLayerFlag();

		// the blocks E to J leave the chain at LABEL_372 when they act, K is the else of J
		if (!(testDistStump() || testDistVoron() || testDistStartTriggers() || testDistBearApproach()
				|| testDistBearHero() || testDistWolfApproachBoy())) {
			if (czechRules())
				testDistSquirrelLook();
			else
				testDistSquirrelLookAndBasketWall();
		}

		// the build of 1999 tests the wall of the basket after the chain
		if (czechRules())
			testDistBasketWallCzech();

		testDistFinalRun();
		testDistMushman();
		testDistCottageEnter();
	}

	testDistBearWatch();
	testDistBasketWatch();
	testDistWolfChase();
	testDistWolfAttackWatch();
	testDistPotPickWatch();
	testDistBearGivePot();
	testDistStumpScareCamera();
}

// MSG_TEST_DIST block A (41E403) 1268-1320
void Dispatcher::testDistCameraScroll() {
	Movement *movement = _hero ? _hero->currMovement() : nullptr;
	Scene *sc = scene();
	const Common::Rect view = viewport();

	_env->cdFadeStep(0);

	if (!_cameraFollowOn || !movement)
		return;

	const int moveX = movement->pivotX();
	const int pivot = movement->getCurrDynamicPhaseXY().x;
	const int width = phaseWidth(movement);

	if (moveX + width - pivot > view.right - 50 && _env->heroFacesRight()) {
		sc->_x = 320;
	} else if (moveX - pivot >= view.left + 50 || _env->heroFacesRight()) {
		if (sc->_x <= 0 || moveX - pivot >= view.left + 50) {
			if (sc->_x >= 0 || moveX + width - pivot <= view.right - 50)
				sc->_x = _env->computeScroll(static_cast<int>(sc->_x));
			else
				sc->_x = 0;
		} else {
			sc->_x = 0;
		}
	} else if (_scrollLeftAllowed) {
		sc->_x = -320;
	}
}

// MSG_TEST_DIST block B (41E577) 1322-1343
void Dispatcher::testDistCarefulZone() {
	if (_heroStateId == 11 && containsPoint(_rectListA, Common::Point(_hero->pivotX(), _hero->pivotY())))
		post(2, 1002);
}

// MSG_TEST_DIST block C (41E5F9) 1344-1365
void Dispatcher::testDistForestDrift() {
	const int heroX = _hero->pivotX();
	const int pivot = _env->aniPivotXY(_hero).x;

	if ((heroX - pivot > 4500 && heroX + currSize(_hero).x - _env->aniPivotXY(_hero).x < 4750)
			|| (_hero->_id == 163 && heroX > 4500 && _chapter != 54)) {
		if (_env->heroFacesRight())
			_env->aniSetStepMotion(_hero, _pt0_400.x, _pt0_400.y, 0, 1, 0);
		else
			_env->aniSetStepMotion(_hero, _pt0_388.x, _pt0_388.y, 0, -1, 0);
	}
}

// MSG_TEST_DIST block D (41E6F3) 1366-1378
void Dispatcher::testDistBackLayerFlag() {
	const int heroX = _hero->pivotX();

	if (heroX - _env->aniPivotXY(_hero).x >= (czechRules() ? 5110 : 5120) || heroX + currSize(_hero).x - _env->aniPivotXY(_hero).x <= 4240)
		_env->aniSetFlags10(_hero, false);
	else
		_env->aniSetFlags10(_hero, true);
}

// MSG_TEST_DIST block E (41E762) 1380-1497
bool Dispatcher::testDistStump() {
	AniObject *stump = objectById(54);
	const Common::Rect view = viewport();
	const int heroX = _hero->pivotX();

	if (stump && _inputEnabled && !_chapter && !_finalRun) {
		if (stump->pivotX() + currSize(stump).x - _env->aniPivotXY(stump).x <= view.right
				|| (heroX >= 4800 && _hero->_id == 163) || (stump->pivotX() - 450 <= heroX && _hero->_id == 2)) {
			post(54, 1004);

			if (_stumpCarefullEnabled && _heroStateId == 11)
				post(2, 1002);

			return true;
		}
	}

	if (!_inputEnabled || _chapter != 54 || !stump)
		return false;

	Movement *heroMovement = _hero->currMovement();
	Movement *stumpMovement = stump->currMovement();
	bool beat = false;

	if (stumpMovement && _hero->_id == 2 && phaseWidth(stumpMovement) / 2 + view.right < stump->pivotX()) {
		post(54, 1008, 0, 0, 1);
		beat = true;
	}

	// the movement tested here is the one of the hero, not of the stump
	const int heroMovementId = heroMovement ? heroMovement->_id : 0;

	if (!beat && heroMovementId != 84 && heroMovementId != 88 && heroMovementId != 91 && heroMovementId != 93) {
		const int distance = stump->pivotX() - _env->aniPivotXY(_hero).x - _hero->pivotX();

		if (distance < 150)
			post(54, 1009, 0, 0, 1);
		else if (distance < 180 && (_hero->_flags & 1) && heroMovement && heroMovement->_currMovement)
			post(54, 1009, 0, 0, 1);
	}

	if (_hero->_id == 163 && _hero->pivotX() > 4950 && staticsIdOf(stump) != 58) {
		_env->aniSetMessageQueue(_hero, nullptr);
		_env->aniMoveToStaticChain(_hero, 318);
	}

	return true;
}

// MSG_TEST_DIST block F (41EB84) 1499-1580
bool Dispatcher::testDistVoron() {
	if (_chapter != 115)
		return false;

	if (_hero->pivotX() > 3900) {
		post(115, 1008);

		AniObject *voron = objectById(115);
		MessageQueue *queue = copyQueue(455);

		if (voron)
			_env->aniSetMessageQueue(voron, queue);

		return true;
	}

	// the original tests the chapter a second time, the build of 1999 adds the counter of the timer
	if (_chapter == 115 && _pt2730_380.x + 300 > _hero->pivotX() && (!czechRules() || voronEndCounter())) {
		post(115, 1008);

		AniObject *voron = objectById(115);
		MessageQueue *queue = copyQueue(455);

		if (voron)
			_env->aniSetMessageQueue(voron, queue);

		if (_heroStateId == 71) {
			_env->aniGotoMovementEnd(_hero);
			_env->aniSetMessageQueue(_hero, nullptr);
			_env->aniUpdate(_hero);
			post(2, 2003);
		}

		return true;
	}

	// the build of 1999 ends the chain here whenever the chapter is the raven
	if (czechRules()) {
		testDistVoronGone();
		return true;
	}

	return false;
}

// MSG_TEST_DIST block G (41EDF5) 1582-1620
bool Dispatcher::testDistStartTriggers() {
	const int heroX = _hero->pivotX();

	if (_hero->_id == 2 && heroX - _pt3650_380.x < 20 && _inputEnabled && !_stumpPassed) {
		if (!_chapter)
			post(115, 1004);

		return true;
	}

	if (heroX - _pt600_380.x < 0 && _inputEnabled) {
		if (!_stageWolfStarted && !_chapter)
			post(255, 1004);

		return true;
	}

	return false;
}

// MSG_TEST_DIST block H (41EF49) 1622-1659
bool Dispatcher::testDistBearApproach() {
	if (!_inputEnabled || _bearPassed || _chapter)
		return false;

	AniObject *bear = objectById(163);

	if (bear) {
		const int bearX = bear->pivotX();

		if (bearX - _env->aniPivotXY(bear).x > viewport().left || _hero->pivotX() - bearX < 200) {
			Movement *heroMovement = _hero->currMovement();

			if (!(_hero->_flags & 8) || (heroMovement && heroMovement->_id == 131)) {
				if (_heroStateId == 11)
					post(2, 1002);

				if (!_bearEncounterStarted)
					_bearApproachWatch = 1;
			}
		}
	}

	return true;
}

// MSG_TEST_DIST block I (41F071) 1661-1714
bool Dispatcher::testDistBearHero() {
	if (_hero->_id != 163)
		return false;

	if (_chapter == 255) {
		AniObject *wolf = objectById(255);

		if (wolf && !(wolf->_flags & 1)) {
			if (wolf->pivotX() - _env->aniPivotXY(wolf).x - 10 < _hero->pivotX() + _env->aniPivotXY(_hero).x)
				post(255, 1009);
		}

		return true;
	}

	if (!_bearWolfStarted && !_chapter) {
		AniObject *wolf = objectById(255);

		if (wolf && wolf->pivotX() - _hero->pivotX() < 500)
			post(255, 1004);

		return true;
	}

	return false;
}

// MSG_TEST_DIST block J (41F211) 1716-1733
bool Dispatcher::testDistWolfApproachBoy() {
	if (_hero->_id != 2 || !_stageWolfStarted || _chapter)
		return false;

	AniObject *wolf = objectById(255);

	if (wolf && wolf->pivotX() - _hero->pivotX() < 350)
		post(255, 1004);

	return true;
}

// MSG_TEST_DIST block K, the squirrels look at the boy at x 1600 (41D4FE) 1743-1792
void Dispatcher::testDistSquirrelLook() {
	AniObject *squirrel1 = objectById(216);
	AniObject *squirrel2 = objectById(228);
	const int heroX = _hero->pivotX();

	if (!squirrel1 || !squirrel2)
		return;

	if (_heroRightOfLookZone) {
		if (heroX - 1600 <= 0 || heroX - 1600 >= 30)
			return;

		_heroRightOfLookZone = 0;

		if ((squirrel1->_flags & 1) || (squirrel2->_flags & 1))
			return;
	} else {
		if (!_heroLeftOfLookZone) {
			_heroLeftOfLookZone = heroX - 1600 < -30;
			_heroRightOfLookZone = heroX - 1600 > 30;
			return;
		}

		// the original compares unsigned: only -30 < x - 1600 < 0 goes on
		if (!(heroX - 1600 > -30 && heroX - 1600 < 0))
			return;

		_heroLeftOfLookZone = 0;

		if ((squirrel1->_flags & 1) || (squirrel2->_flags & 1))
			return;
	}

	_env->queueNext(copyQueue(536));
}

// MSG_TEST_DIST block K (41D4FE) 1734-1827
void Dispatcher::testDistSquirrelLookAndBasketWall() {
	AniObject *basket = objectById(188);
	const int heroX = _hero->pivotX();
	bool look = !_stageWolfStarted || _albumSolvedCount < albumGamesNeeded() || _basketApproachWatch || _chapter == 255;

	if (!look)
		look = !basket || !basket->currMovement() || movementIdOf(basket) == 210;

	if (look) {
		if (!_stageWolfStarted)
			testDistSquirrelLook();

		return;
	}

	const int limit = basket->pivotX() + _env->aniPivotXY(basket).x + 80;

	if ((_hero->_flags & 1) && !(_hero->_flags & 8) && !(basket->_flags & 1) && heroX < limit) {
		const int id = movementIdOf(_hero);

		if (id != 52 && id != 570 && id != 573 && id != 275 && id != 284 && id != 286 && id != 598 && id != 291) {
			_env->aniMoveToStaticChain(_hero, _heroStateId);
			post(2, 1020);
		}
	}
}

// MSG_TEST_DIST block L (41F61F) 1829-1852
void Dispatcher::testDistFinalRun() {
	if (_finalRun && !_showFinalSent && _hero->pivotX() > 5500) {
		_env->aniMoveToStaticChain(_hero, 318);
		_env->aniSetMessageQueue(_hero, nullptr);
		_showFinalSent = 1;
		post(0, 2987);
	}
}

// MSG_TEST_DIST block M (41F6C2) 1854-2043 and 2583-2638
void Dispatcher::testDistMushman() {
	if (!_stageBasketDone || _chapter)
		return;

	AniObject *man = objectById(649);

	if (!man)
		return;

	if (!_mushmanAppearStarted) {
		if (man->pivotX() - 100 <= _hero->pivotX() || _stageWolfStarted) {
			if (man->pivotX() + 100 >= _hero->pivotX() || !_stageWolfStarted)
				return;
		}
	}

	int manX = man->pivotX();
	int heroX = _hero->pivotX();
	Movement *heroMovement = _hero->currMovement();

	// the mushman appears when the hero is more than 100 away and he is still a mushroom
	if (!(ABS(heroX - manX) <= 100 || (staticsIdOf(man) != 190 && staticsIdOf(man) != 16574) || (man->_flags & 1))) {
		MessageQueue *appear = nullptr;

		if (manX <= heroX || (_hero->_flags & 8) || (heroMovement && heroMovement->_id == 130)) {
			if (!(manX >= heroX || !(_hero->_flags & 8) || (heroMovement && heroMovement->_id == 131) || manX >= _mushmanLimitX))
				appear = copyQueue(660);
		} else {
			appear = copyQueue(657);
		}

		if (appear) {
			Command *command = appear->getCommandByIndex(0);

			if (command) {
				command->_x = manX;

				if (staticsIdOf(man) == 17070)
					command->_x = manX - 120;
			}

			_mushmanAppearStarted = 1;
			_env->aniSetMessageQueue(man, appear);
		}
	}

	// the follow part: LABEL_400
	MessageQueue *linked = nullptr;
	int staticsId = staticsIdOf(man);

	if (staticsId != 190 && staticsId != 16574 && staticsId != 686 && staticsId != 17070) {
		manX = man->pivotX();
		heroX = _hero->pivotX();
		heroMovement = _hero->currMovement();

		if (manX <= heroX || (_hero->_flags & 8) || (heroMovement && heroMovement->_id == 130)) {
			if (manX < heroX && (_hero->_flags & 8) && !(heroMovement && heroMovement->_id == 131) && manX < _mushmanLimitX) {
				const int heroEdge = heroX - currSize(_hero).x / 2 - 100;
				const int manEdge = manX + currSize(man).x / 2;

				if (heroEdge > manEdge) {
					if (!(man->_flags & 1))
						linked = _env->aniGetLinkedMovements(man, heroX - 60, 0, 654, 654, 17036);
				} else if (staticsIdOf(man) != 648) {
					_env->aniSetMessageQueue(man, nullptr);
					_env->aniMoveToStaticChain(man, 648);
					_env->aniStartMovement(man, 651, 0, -1, -1);
				}
			}
		} else {
			const int heroEdge = heroX + currSize(_hero).x / 2 + 100;
			const int manEdge = manX - currSize(man).x / 2;

			if (heroEdge < manEdge) {
				if (!(man->_flags & 1))
					linked = _env->aniGetLinkedMovements(man, heroX + 60, 0, 653, 653, 652);
			} else if (staticsIdOf(man) != 648) {
				_env->aniSetMessageQueue(man, nullptr);
				_env->aniMoveToStaticChain(man, 648);
				_env->aniStartMovement(man, 651, 0, -1, -1);
			}
		}

		if (linked) {
			g_ngi->_globalMessageQueueList->addMessageQueue(linked);
			_env->aniSetMessageQueue(man, linked);
		}
	}

	// LABEL_434: the mushman goes after the hero when it is far away
	const int mirrored = _hero->_flags & 8;
	heroMovement = _hero->currMovement();
	manX = man->pivotX();
	heroX = _hero->pivotX();
	bool walk = false;

	staticsId = staticsIdOf(man);

	if (mirrored || (heroMovement && heroMovement->_id == 130)) {
		if (manX > heroX && staticsId != 190 && staticsId != 16574 && staticsId != 686 && staticsId != 17070)
			walk = true;
	}

	if (!walk && (!mirrored || (heroMovement && heroMovement->_id == 131))) {
		staticsId = staticsIdOf(man);

		if (manX < heroX && staticsId != 190 && staticsId != 16574 && staticsId != 686 && staticsId != 17070)
			walk = true;
	}

	if (!walk) {
		manX = man->pivotX();

		if (_mushmanLimitX < manX && manX < _hero->pivotX())
			walk = true;
	}

	if (!walk)
		return;

	if (!(man->_flags & 8)) {
		Movement *manMovement = man->currMovement();

		if (!manMovement || (endStaticsId(manMovement) != 190 && endStaticsId(manMovement) != 686)) {
			_env->aniMoveToStaticChain(man, 652);
			_env->aniSetMessageQueue(man, copyQueue(658));
			return;
		}
	}

	if (man->_flags & 8) {
		Movement *manMovement = man->currMovement();

		if (!manMovement || (endStaticsId(manMovement) != 16574 && endStaticsId(manMovement) != 17070)) {
			_env->aniMoveToStaticChain(man, 17036);
			_env->aniSetMessageQueue(man, copyQueue(664));
		}
	}
}

// MSG_TEST_DIST block N (41FDF1) 2045-2107
void Dispatcher::testDistCottageEnter() {
	if (!_cottageEnterWatch || _hero->pivotX() >= 150)
		return;

	_cottageEnterWatch = 0;

	MessageQueue *queue = copyQueue(761);

	cmdMsg(queue, 340, 1004);
	_env->aniGotoMovementEnd(_hero);
	_env->aniSetMessageQueue(_hero, queue);
	_inputEnabled = 0;

	AniObject *man = objectById(649);

	if (man)
		_env->aniSetMessageQueue(man, copyQueue((man->_flags & 8) ? 679 : 678));
}

// MSG_TEST_DIST block O (41FFCF) 2108-2243
void Dispatcher::testDistBearWatch() {
	if (!_bearApproachWatch || !_hero)
		return;

	if (_bearClimbArmed) {
		Movement *movement = _hero->currMovement();

		if (movement) {
			const int moveX = movement->pivotX();
			const int moveY = movement->pivotY();

			if (_pt2320_380.x + 250 < moveX && moveY < _pt3315_374.y)
				_env->aniSetStepMotion(_hero, moveX, _pt3315_402.y, _pt0_1.x, _pt0_1.y, 0);
		}

		movement = _hero->currMovement();

		if (movement && _pt2320_380.x + 300 < movement->pivotX()) {
			_bearApproachWatch = 0;
			_env->aniSetStepMotion(_hero, 0, 0, 0, 0, 0);
			_walkRightAllowed = 0;
			_walkLeftAllowed = 0;
			_env->aniSetMessageQueue(_hero, nullptr);
			_env->aniShow2(_hero, 2635, 374, 12);

			if (_bearClimbWalkStarted)
				post(163, 1007);
		}
	} else if (!_bearPassed) {
		Movement *movement = _hero->currMovement();

		if (_pt2730_380.x + 100 > _hero->pivotX() && (!(_hero->_flags & 8) || (movement && movement->_id == 131))) {
			if (!movement || !movement->_flipFlag) {
				if (_heroStateId == 71) {
					post(2, 2003);
				} else if (!movement || movement->_id != 73) {
					_bearEncounterStarted = 1;
					_bearApproachWatch = 0;
					post(163, 1004);

					MessageQueue *queue = copyQueue(185);

					if (_pt2730_380.x + 60 <= _hero->pivotX()) {
						_env->aniMoveToStaticChain(_hero, 25);
					} else {
						queue->removeCommand(1, false);
						_env->aniMoveToStaticChain(_hero, 31);
					}

					cmdMsg(queue, 163, 1006);
					_walkRightAllowed = 0;
					heroPose(31, 24, 27);
					_env->aniSetMessageQueue(_hero, queue);
				}
			}
		}
	}
}

// MSG_TEST_DIST block P (420165) 2245-2305
void Dispatcher::testDistBasketWatch() {
	if (!_basketApproachWatch || !_hero)
		return;

	if (_stageBasketDone && !_chapter && _heroStateId == 276) {
		MessageQueue *start = queueById(202);
		Command *command = start ? start->getCommandByIndex(0) : nullptr;

		if (command && command->_x < viewport().left) {
			Movement *movement = _hero->currMovement();

			if (movement && _pt1875_380.x - 300 < movement->pivotX()) {
				scene()->_x = 0;
				scene()->_y = 0;
			}
		}

		if (_pt1875_380.x - 140 < _hero->pivotX()) {
			_basketApproachWatch = 0;
			post(0, 1060);

			// the build of 1999 has no such flag
			if (!czechRules())
				_basketStartBlocked = 0;
		}
	} else if (!_stageBasketDone && !_chapter) {
		if (_pt1875_380.x + 10 > _hero->pivotX()) {
			_basketApproachWatch = 0;
			post(0, 1060);
		}
	}
}

// MSG_TEST_DIST block Q (4204D8) 2306-2366
void Dispatcher::testDistWolfChase() {
	if (!_wolfLeaveWatch || !_hero)
		return;

	AniObject *wolf = objectById(255);

	if (_hero->_id == 2) {
		if (wolf && currSize(wolf).x / -2 > wolf->pivotX()) {
			post(255, 1008);
			_wolfLeaveWatch = 0;
		}

		return;
	}

	if (_hero->_id != 163)
		return;

	if (!_cameraFollowOn && wolf && currSize(wolf).x / 2 + viewport().right < wolf->pivotX()) {
		post(255, 1008);
		_wolfLeaveWatch = 0;
		return;
	}

	if (viewport().left > 3500) {
		_cameraFollowOn = 0;
		scene()->_x = 0;
	}
}

// MSG_TEST_DIST block R (420712) 2368-2479
void Dispatcher::testDistWolfAttackWatch() {
	if (!_wolfAttackWatch || !_hero)
		return;

	int heroX = _hero->pivotX();

	if (heroX > 960 && heroX < 2000) {
		post(255, 1052);
		_wolfAttackWatch = 0;
		return;
	}

	if (!(heroX >= 2950 || heroX <= 2000) && (!czechRules() || _hero->_id == 2)) {
		_wolfAttackWatch = 0;
		post(255, 1052);
		return;
	}

	// the bear walked off the screen to the left
	if (czechRules() && _hero->_id == 163 && currSize(_hero).x / 2 + heroX < viewport().left) {
		_wolfAttackWatch = 0;
		post(255, 1052);
		return;
	}

	AniObject *wolf = objectById(255);

	heroX = _hero->pivotX();

	if (!wolf)
		return;

	Movement *wolfMovement = wolf->currMovement();

	if (heroX >= 2000) {
		// the build of 1999 lets the wolf get to the bear without the gap
		const int gap = czechRules() && _hero->_id == 163 ? 0 : 10;

		if (wolf->pivotX() - currSize(wolf).x / 2 - gap >= currSize(_hero).x / 2 + heroX)
			return;

		if (!wolfMovement)
			return;

		if (wolfMovement->_id == 120 || wolfMovement->_id == 529)
			return;
	} else {
		Movement *heroMovement = _hero->currMovement();

		if (!wolfMovement || !heroMovement)
			return;

		if (wolf->pivotX() + phaseWidth(wolfMovement) / 2 + 10 <= heroX - phaseWidth(heroMovement) / 2)
			return;

		if (wolfMovement->_id == 119 || wolfMovement->_id == 262)
			return;
	}

	_env->aniGotoMovementEnd(wolf);
	post(255, 1009, 0, 0, 1);
}

// MSG_TEST_DIST block S (4207B3) 2482-2511
void Dispatcher::testDistPotPickWatch() {
	if (!_potPickWatch || !_hero)
		return;

	AniObject *pot = objectById(305);

	if (pot && ABS(pot->pivotX() - _hero->pivotX()) < 91) {
		_potPickWatch = 0;
		_env->aniMoveToStaticChain(_hero, (_hero->_flags & 8) ? 16395 : 11);
		_env->aniSetMessageQueue(_hero, nullptr);
		post(2, 1007);
	}
}

// MSG_TEST_DIST block T (420B60) 2512-2571
void Dispatcher::testDistBearGivePot() {
	if (!_hero)
		return;

	if (!_bearGivePotWatch) {
		if (czechRules() && _potCarrierRight)
			testDistPotCarrierRight();

		return;
	}

	AniObject *bear = objectById(163);

	if (!bear)
		return;

	// the build of 1999 starts 100 pixels sooner
	const int reach = czechRules() ? 100 : 0;

	if (bear->pivotX() - currSize(bear).x / 2 - reach <= currSize(_hero).x / 2 + _hero->pivotX()) {
		_env->timerDisarm(_timers.bearDefault);

		if (czechRules()) {
			_stanceGoDefault = 7;
			_stanceStopDefault = 3;
			_stanceStateDefault = 11;
			heroPose(11, 3, 7);
		}

		MessageQueue *queue = copyQueue(310);

		addCmdMsg(queue, 20, 163, 1068);
		addCmdMsg(queue, 16, 0, 745);
		addCmdMsg(queue, 13, 0, 744);
		_env->aniSetMessageQueue(_hero, queue);

		// the build of 2004 forgets the last walk target and counts the basket stage as done
		if (rules2004())
			_lastWalkTarget = Common::Point(0, 0);

		_inputEnabled = 0;
		_bearGivePotWatch = 0;

		if (rules2004()) {
			_stageBasketDone = 1;
			_stickLatch = 0;
		}
	}
}

// MSG_TEST_DIST block U (420D1E) 2573-2580
void Dispatcher::testDistStumpScareCamera() {
	if (!_stumpScareCamera || !_hero)
		return;

	AniObject *stump = objectById(54);
	Scene *sc = scene();

	if (stump && stump->pivotX() - 513 < _hero->pivotX() && viewport().left < 4730 && !static_cast<int>(sc->_x))
		sc->_x = 4730 - viewport().left;
}

// MSG_SHOW_POT (420E8E) 2642-2673
void Dispatcher::onShowPot(Message *msg) {
	AniObject *pot = objectById(305);

	if (!pot || !_hero)
		return;

	Common::Point pos(_hero->pivotX(), _hero->pivotY());

	pos -= _env->aniPivotXY(_hero);
	pos.y += currSize(_hero).y - 6;
	_env->aniShow2(pot, _pt2320_380.x + 77, 376, 306);
	pos += _env->aniPivotXY(pot);
	pos.y -= currSize(pot).y;

	if (_hero->_flags & 8)
		pos.x += currSize(_hero).x - currSize(pot).x;

	_env->aniShow2(pot, pos.x, pos.y, 306);
	pot->_z = 50;
}

// MSG_BOY_SCARED (420DC4) 2675-2700
void Dispatcher::onBoyScared(Message *msg) {
	if (!_hero)
		return;

	MessageQueue *queue = copyQueue(283);

	cmdMsg(queue, 163, 1008);
	_env->aniMoveToStaticChain(_hero, 87);
	_env->aniSetMessageQueue(_hero, queue);
	_inputEnabled = 0;
}

// MSG_BOY_HIDE (420FC7) 2706-2709
void Dispatcher::onBoyHide(Message *msg) {
	if (_hero)
		_env->aniHide(_hero);
}

// MSG_HIDE_POT (420FAB) 2711-2715
void Dispatcher::onHidePot(Message *msg) {
	AniObject *pot = objectById(305);

	if (pot)
		_env->aniHide(pot);
}

// MSG_SHOW_SQUIRREL (420FD7) 2723-2766
void Dispatcher::onShowSquirrel(Message *msg) {
	AniObject *squirrel = objectById(216);
	MessageQueue *appear = queueById(597);

	if (!squirrel || !appear)
		return;

	// the queue of the scene itself gets the command once, the first time
	if (!appear->getCommandByIndex(4)) {
		Command *command = new Command(0, kCmdMessage, 644, 0, 0, 0, 0, 0, 0, 0);

		command->_freeWithQueue = 0;
		addCommand(appear, 3, command);
	}

	MessageQueue *queue = copyQueue(333);

	addCmdMsg(queue, 3, 0, 643);
	_env->aniSetMessageQueue(squirrel, queue);
}

// MSG_DROP_STONE (421117) 2770-2827
void Dispatcher::onDropStone(Message *msg) {
	AniObject *stone = objectById(426);

	if (!stone || !_hero)
		return;

	const Common::Point heroPos(_hero->pivotX(), _hero->pivotY());
	MessageQueue *queue;
	Command *command;

	if (_hero->_flags & 8) {
		queue = copyQueue(431);
		command = queue->getCommandByIndex(0);

		const Common::Point pos = heroPos - _env->aniPivotXY(_hero);

		if (command) {
			command->_x = pos.x;
			command->_y = pos.y;
			command->_y += _ptm113_33.y;
			command->_x = command->_x - _ptm113_33.x;
			command->_x = command->_x + currSize(_hero).x;
		}
	} else {
		queue = copyQueue(430);
		command = queue->getCommandByIndex(0);

		const Common::Point pos = heroPos - _env->aniPivotXY(_hero) + _ptm113_33;

		if (command) {
			command->_x = pos.x;
			command->_y = pos.y;
		}
	}

	setQueueTail(stone, queue);
}

// MSG_NEGATIVE_SHIFT (42135C) 2831-2843
void Dispatcher::onNegativeShift(Message *msg) {
	AniObject *voron = objectById(115);

	if (!voron)
		return;

	_env->aniSetStepMotion(voron, voron->pivotX() - 40, voron->pivotY(), -3, 0, 0);
	_walkLeftAllowed = 1;
}

// MSG_STUMP_SCARES (4212D1) 2845-2859
void Dispatcher::onStumpScares(Message *msg) {
	if (!_hero || _hero->_id != 2 || _heroStateId != 11)
		return;

	_env->aniMoveToStaticChain(_hero, 16395);
	post(2, 1002);
}

// MSG_HIDE_MUSH (4216E8) 2867-2884
void Dispatcher::onHideMush(Message *msg) {
	if (_carriedMushroom < 0 || _carriedMushroom > 3)
		return;

	const int id = kMushroomIds[_carriedMushroom];
	AniObject *mushroom = objectById(id);

	if (!mushroom)
		return;

	_env->aniSetMessageQueue(mushroom, nullptr);

	if (mushroom->_flags & 1)
		_env->aniStopMovement(mushroom);

	_env->aniHide(mushroom);
	mushroom->_shadowsOn = 0;
	post(kMushroomIds[_carriedMushroom], 2105);
}

// MSG_MUSHROOM_SHOW (4213C8) 2886-2986
void Dispatcher::onMushroomShow(Message *msg) {
	if (_carriedMushroom < 0 || _carriedMushroom > 3 || !_hero)
		return;

	const int id = kMushroomIds[_carriedMushroom];
	AniObject *mushroom = objectById(id);
	Movement *fly = mushroom ? mushroom->getMovement(139) : nullptr;
	Statics *start = fly ? fly->_prevStatic : nullptr;

	if (!start)
		return;

	MessageQueue *queue;
	const Common::Point heroPos(_hero->pivotX(), _hero->pivotY());

	if (_hero->_flags & 8) {
		queue = copyQueue(494);
		setParentIdAll(queue, id);

		Command *command = queue->getCommandByIndex(0);
		const Common::Point pos = heroPos - _env->aniPivotXY(_hero);

		if (command) {
			command->_x = pos.x;
			command->_y = pos.y;
			command->_y += _ptm80_m2.y;
			command->_x = command->_x - _ptm80_m2.x;
			command->_x = command->_x + currSize(_hero).x;
			command->_x -= start->getDimensions().x;
			command->_x = start->getSomeXY().x + command->_x;
			command->_y += start->getSomeXY().y;
		}
	} else {
		queue = copyQueue(493);
		setParentIdAll(queue, id);

		Command *command = queue->getCommandByIndex(0);
		const Common::Point pos = heroPos - _env->aniPivotXY(_hero) + _ptm80_m2;

		if (command) {
			command->_x = pos.x;
			command->_y = pos.y;
			command->_x = start->getSomeXY().x + command->_x;
			command->_y += start->getSomeXY().y;
		}
	}

	cmdMsg(queue, id, 2104);
	cmdMsg(queue, 188, 1062);
	_env->aniSetMessageQueue(mushroom, queue);
}

// MSG_TEST_MUSH_HERE (42178B) 2994-3097
void Dispatcher::onTestMushHere(Message *msg) {
	if (!_hero)
		return;

	for (int i = 0; i < 4; i++) {
		AniObject *mushroom = objectById(kMushroomIds[i]);

		if (!mushroom || !(mushroom->_flags & 4) || (mushroom->_flags & 1) || movementIdOf(mushroom) != 466)
			continue;

		// facing left the mushroom must be to the left of the hero, else to the right
		const bool here = (_hero->_flags & 8) ? _hero->pivotX() < mushroom->pivotX() : _hero->pivotX() > mushroom->pivotX();

		if (!here)
			continue;

		_carriedMushroom = i;

		MessageQueue *queue;
		Command *command;

		if (_hero->_flags & 8) {
			queue = copyQueue(501);
			command = queue->getCommandByIndex(0);

			if (command)
				command->_messageNum = kTakeMushIdsRight[_carriedMushroom];
		} else {
			queue = copyQueue(496);
			command = queue->getCommandByIndex(0);

			if (command)
				command->_messageNum = kTakeMushIds[_carriedMushroom];
		}

		_env->aniSetMessageQueue(_hero, queue);
		_heroStateId = kBoyWithMushIds[_carriedMushroom];
		return;
	}

	_env->aniSetMessageQueue(_hero, copyQueue((_hero->_flags & 8) ? 503 : 502));
}

// MSG_TEST_BAD_MUSH (4219AD) 3099-3169
void Dispatcher::onTestBadMush(Message *msg) {
	if (_badMushId) {
		AniObject *mushroom = objectById(_badMushId);
		MessageQueue *queue = copyQueue(626);

		queue->addCommandToEnd(newCommand(_badMushId, kCmdMessage, 2104, 0, 0, 0, 1));
		setParentIdAll(queue, _badMushId);

		Command *command = queue->getCommandByIndex(0);

		if (command) {
			command->_x = _pt1890_290.x;
			command->_y = _pt1890_290.y;
		}

		if (mushroom)
			_env->aniSetMessageQueue(mushroom, queue);

		_badMushId = 0;
	}

	MessageQueue *talk = copyQueue(535);

	if (_env->crtRand() % 2)
		addCommand(talk, 2, newCommand(0, kCmdMessage, 638, 0, 0, 0, 0));
	else
		addCommand(talk, 2, newCommand(0, kCmdMessage, 867, 0, 0, 0, 0));

	_env->queueNext(talk);
}

// MSG_HIDE_SWING_MUSH (421BB4) 3175-3183
void Dispatcher::onHideSwingMush(Message *msg) {
	static const int ids[2] = { 464, 470 };

	for (int i = 0; i < 2; i++) {
		AniObject *mushroom = objectById(ids[i]);

		if (mushroom) {
			_env->aniStopMovementClearAnimEx(mushroom);
			_env->aniHide(mushroom);
		}
	}
}

// MSG_STONE_FALLING (421BF9) 3187-3236
void Dispatcher::onStoneFalling(Message *msg) {
	AniObject *stone = objectById(426);

	if (!stone || stone->pivotY() <= 400)
		return;

	MessageQueue *queue = nullptr;

	if (_stoneDirection == -1)
		queue = copyQueue(614);
	else if (_stoneDirection == 1)
		queue = copyQueue(615);

	// the original reads the queue without a test, a direction of 0 never reaches it
	if (!queue)
		return;

	Command *command = queue->getCommandByIndex(0);

	if (command) {
		command->_x = stone->pivotX();
		command->_y = stone->pivotY();
	}

	_env->aniGotoMovementEnd(stone);
	_env->aniSetMessageQueue(stone, queue);
}

// MSG_WOLF_SCARES_BOY (421DD9) 3240-3260
void Dispatcher::onWolfScaresBoy(Message *msg) {
	if (!_hero || (_hero->_flags & 1) || _env->timerCounter(_timers.idle) <= 36)
		return;

	// the build of 1999 scares the boy only in the left part of the forest
	if (czechRules() && (_hero->_id != 2 || _hero->pivotX() >= 2000))
		return;

	heroPose(31, 24, 27);
	post(2, 1019);
}

// MSG_MUSHMAN_SHOW (421D01) 3262-3291
void Dispatcher::onMushmanShow(Message *msg) {
	AniObject *man = objectById(649);

	if (!man || !_hero || (man->_flags & 4))
		return;

	MessageQueue *queue = copyQueue(696);
	Command *command = queue->getCommandByIndex(1);

	if (command) {
		if (_hero->_flags & 8)
			command->_x = _hero->pivotX() - _env->aniPivotXY(_hero).x - 100;
		else
			command->_x = _hero->pivotX() + _env->aniPivotXY(_hero).x - 10;
	}

	setQueueTail(man, queue);
}

// MSG_STOP_NOW (422083) 3295-3300
void Dispatcher::onStopNow(Message *msg) {
	AniObject *ani = objectById(msg->_parentId & 0xFFFF);

	if (ani)
		_env->aniStopMovement(ani);
}

// MSGWAV_BOY_CHOOSE_CRY_BEAR (421E76) 3302-3376
void Dispatcher::onBoyChooseCryBear(Message *msg) {
	MessageQueue *queue = copyQueue((_env->crtRand() % 2) ? 604 : 605);
	AniObject *bear = objectById(163);

	if (bear) {
		_env->aniSetMessageQueue(bear, nullptr);

		while (bear->_flags & 1)
			_env->aniUpdate(bear);

		_env->aniSetMessageQueue(bear, queue);
	}

	switch (_env->crtRand() % 3) {
	case 0:
		post(0, 828);
		break;
	case 1:
		post(0, 829);
		break;
	default:
		post(0, 830);
		break;
	}
}


// the self test of the handlers of the kinds up to 998 and of MSG_TEST_DIST

namespace {

// records the calls into the rest of the game; the messages the handlers post are noted, not run
class RecordEnv : public InertEnv {
public:
	void tickTimersAndSounds(Message *msg) override {
		if (!_top) {
			_top = true;
			return;
		}

		_log += Common::String::format("post(%d,%d) ", msg->_parentId & 0xFFFF, msg->_cmd);
		msg->_cmd = 9999;
	}
	int crtRand() override {
		return _rand;
	}
	void cdFadeStep(int mode) override {
		_log += "fade ";
	}
	bool heroFacesRight() override {
		return false;
	}
	int computeScroll(int scroll) override {
		_log += "scroll ";
		return scroll;
	}
	bool aniPixelOverlap(AniObject *ani, AniObject *other) override {
		return _overlap;
	}
	void aniSetStepMotion(AniObject *ani, int x, int y, int stepX, int stepY, int flag) override {
		_log += Common::String::format("step(%d,%d,%d,%d,%d) ", ani->_id, x, y, stepX, stepY);
	}
	void aniGotoMovementEnd(AniObject *ani) override {
		_log += Common::String::format("end(%d) ", ani->_id);
	}
	void aniMoveToStaticChain(AniObject *ani, int staticId) override {
		_log += Common::String::format("chain(%d,%d) ", ani->_id, staticId);
	}
	void aniSetMessageQueue(AniObject *ani, MessageQueue *queue) override {
		_log += Common::String::format("queue(%d,", ani->_id);

		if (queue) {
			_log += Common::String::format("n=%u,", queue->getCount());

			if (queue->getCount()) {
				const Command *last = queue->getCommandByIndex(queue->getCount() - 1);

				_log += Common::String::format("last=%d/%d", last->_parentId, last->_messageNum);
			}
		} else {
			_log += "-";
		}

		_log += ") ";
		delete queue;
	}
	void aniStopMovement(AniObject *ani) override {
		_log += Common::String::format("stop(%d) ", ani->_id);
	}
	void aniHide(AniObject *ani) override {
		_log += Common::String::format("hide(%d) ", ani->_id);
	}
	void aniShow2(AniObject *ani, int x, int y, int movementId) override {
		_log += Common::String::format("show(%d,%d,%d,%d) ", ani->_id, x, y, movementId);
	}
	void aniUpdate(AniObject *ani) override {
		ani->_flags &= ~1;
		_log += "update ";
	}
	void aniSetFlags10(AniObject *ani, bool on) override {
		_log += Common::String::format("back(%d) ", on);
	}
	void aniStartMovement(AniObject *ani, int movementId, int queueId, int x, int y) override {
		_log += Common::String::format("start(%d,%d) ", ani->_id, movementId);
	}
	void timerDisarm(TimedCommand *timer) override {
		_log += "disarm ";
	}
	void timerSetCount(TimedCommand *timer, int count) override {
		_log += Common::String::format("count(%d) ", count);
	}
	int timerCounter(TimedCommand *timer) override {
		return _counter;
	}
	void queueNext(MessageQueue *queue) override {
		_log += Common::String::format("next(n=%u) ", queue->getCount());
		delete queue;
	}

	Common::String _log;
	bool _top = false;
	bool _overlap = false;
	int _rand = 0;
	int _counter = 0;
};

struct PartATest {
	PartATest() : _dispatcher(&_env) {
		_dispatcher._cameraFollowOn = 0;
	}
	~PartATest() {
		_dispatcher._hero = nullptr;
	}

	AniObject *ani(int id) {
		return g_ngi->_currentScene->findAniObjectByCopy(id);
	}

	void place(int id, int x, int y) {
		AniObject *object = ani(id);

		if (object) {
			object->setPivotX(x);
			object->setPivotY(y);
		}
	}

	void run(int kind, int parent = 0) {
		_env._log.clear();
		_env._top = false;

		Message message(parent, kind, 0, 0, 0, 1, 0, 0, 0);

		_dispatcher.handle(&message, false);
	}

	void expect(const char *name, bool ok) {
		_checks++;

		if (!ok) {
			warning("DT dispatch_a: %s", name);
			_failures++;
		}
	}

	void check(const char *name, const char *expected) {
		_checks++;

		if (_env._log != expected) {
			warning("DT dispatch_a: %s: got '%s' expected '%s'", name, _env._log.c_str(), expected);
			_failures++;
		}
	}

	RecordEnv _env;
	Dispatcher _dispatcher;
	int _checks = 0;
	int _failures = 0;
};

} // End of anonymous namespace

bool selfTestDispatchA() {
	PartATest t;
	Dispatcher &d = t._dispatcher;
	AniObject *hero = t.ani(2);

	if (!hero || !t.ani(163) || !t.ani(115) || !t.ani(255) || !t.ani(54)) {
		warning("DT dispatch_a: the forest scene is not loaded");
		return false;
	}

	d._hero = hero;
	d._inputEnabled = 1;
	d._bearPassed = 1;
	d._stageWolfStarted = 0;
	t.place(2, 4050, 363);
	t.place(115, 100, 130);
	t.place(255, -200, 360);
	t.place(163, 2640, 390);
	t.place(54, 5300, 392);

	// 138: the voron is near the boy and looks left
	t.ani(115)->_flags = 8;
	t.place(2, 300, 363);
	t.run(138);
	t.check("138 near", "post(0,1049) ");
	t.place(2, 400, 363);
	t.run(138);
	t.check("138 far", "");
	t.ani(115)->_flags = 0;
	t.place(2, 300, 363);
	t.run(138);
	t.check("138 right", "");
	t.place(2, 4050, 363);

	// 183 and 998: the object of the sender
	t.run(183, 163);
	t.check("183", "step(163,0,0,0,0) ");
	t.run(998, 163);
	t.check("998", "stop(163) ");
	t.run(998, 9999);
	t.check("998 none", "");
	t.run(204);
	t.check("204", "end(2) ");

	// 79: the stump hits the boy, the voron and the wolf are tests of the chapter
	d._chapter = 54;
	t._env._overlap = true;
	t.run(79, 54);
	t.check("79 stump", "post(54,1034) ");
	d._inputEnabled = 0;
	t.run(79, 54);
	t.check("79 stump no input", "");
	d._inputEnabled = 1;
	d._chapter = 115;
	t.run(79, 54);
	t.check("79 stump chapter", "");
	d._chapter = 255;
	t.run(79, 255);
	t.check("79 wolf", "post(0,842) post(255,1065) ");
	t._env._overlap = false;
	t.run(79, 255);
	t.check("79 wolf apart", "");
	d._chapter = 0;

	// 282: the boy is scared
	t.run(282);
	t.check("282", "chain(2,87) queue(2,n=4,last=163/1008) ");
	d._inputEnabled = 1;

	// 330, 312, 463, 456
	t.run(330);
	t.check("330", "hide(2) ");
	t.run(312);
	t.check("312", "hide(305) ");
	t.run(463);
	t.check("463", "step(115,60,130,-3,0) ");
	t.expect("463 state", d._walkLeftAllowed == 1);
	d._heroStateId = 11;
	t.run(456);
	t.check("456", "chain(2,16395) post(2,1002) ");
	d._heroStateId = 0;
	t.run(456);
	t.check("456 other state", "");

	// 764: the wolf scares the boy at once after the idle count
	t._env._counter = 36;
	t.run(764);
	t.check("764 early", "");
	t._env._counter = 37;
	t.run(764);
	t.check("764", "post(2,1019) ");

	// 827: the bear cries after a random queue, then one of 828 to 830
	t._env._rand = 1;
	t.run(827);
	t.check("827 1", "queue(163,-) queue(163,n=1,last=163/166) post(0,829) ");
	t._env._rand = 2;
	t.run(827);
	t.check("827 2", "queue(163,-) queue(163,n=2,last=163/166) post(0,830) ");

	// 616: the stone falls, a direction of 0 never gets a queue
	t.place(426, 200, 450);
	d._stoneDirection = -1;
	t.run(616);
	t.check("616 left", "end(426) queue(426,n=4,last=426/0) ");
	d._stoneDirection = 0;
	t.run(616);
	t.check("616 none", "");
	t.place(426, 200, 300);
	d._stoneDirection = 1;
	t.run(616);
	t.check("616 high", "");

	// 214: the test of the distances
	t.place(2, 4050, 363);
	d._stumpPassed = 1;
	t.run(214);
	t.check("214 idle", "fade back(0) ");

	// block L: the final run
	d._finalRun = 1;
	t.place(2, 5600, 363);
	t.run(214);
	t.check("214 L", "fade back(0) chain(2,318) queue(2,-) post(0,2987) ");
	t.run(214);
	t.check("214 L once", "fade back(0) ");
	d._finalRun = 0;

	// block N: the cottage
	d._inputEnabled = 0;
	d._cottageEnterWatch = 1;
	t.place(2, 100, 363);
	t.run(214);
	t.check("214 N", "fade back(0) end(2) queue(2,n=6,last=340/1004) queue(649,n=3,last=649/0) ");
	d._inputEnabled = 1;

	// block Q: the wolf is out at the left
	t.place(2, 4050, 363);
	d._wolfLeaveWatch = 1;
	t.run(214);
	t.check("214 Q", "fade back(0) post(255,1008) ");
	t.expect("214 Q state", d._wolfLeaveWatch == 0);

	// block R: the wolf attack starts in the range 960 to 2000
	t.place(2, 1500, 363);
	d._wolfAttackWatch = 1;
	t.run(214);
	t.check("214 R", "fade back(0) post(255,1052) ");

	// block S: the pot is near
	t.place(2, 4050, 363);
	t.place(305, 4100, 363);
	hero->_flags |= 8;
	d._potPickWatch = 1;
	t.run(214);
	t.check("214 S", "fade back(0) chain(2,16395) queue(2,-) post(2,1007) ");
	hero->_flags &= ~8;
	d._potPickWatch = 1;
	t.run(214);
	t.check("214 S right", "fade back(0) chain(2,11) queue(2,-) post(2,1007) ");

	// block T: the bear comes to the boy
	d._bearGivePotWatch = 1;
	t.run(214);
	t.check("214 T", "fade back(0) disarm queue(2,n=24,last=163/960) ");

	debug("DT dispatch_a: %d checks, %d failures", t._checks, t._failures);

	return t._failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI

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
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc38controller.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

// lrand48() <= 85899344: the chance of 4 % of a draw (and 0x51EB850 in the code)
static const uint32 kChance = 85899344;
// The idle animations start after 4150 ms of idling
static const int kIdleTime = 4149;

// CSc38Controller::CSc38Controller (1959BC)
Sc38Controller::Sc38Controller(int sceneId) : FPController(sceneId), _tutorial("EXTRA_TUTORIAL_SEE_LIFT") {
	_tallyChatter._counter = 15;
	_shortyChatter._counter = 30;
}

// CSc38Controller::CleanXml (195968)
void Sc38Controller::cleanXml() {
	_tutorial = "EXTRA_TUTORIAL_SEE_LIFT";
}

// CSc38Controller::CanSwipeMan (195924): not while the boss puts the domino down or the hero does
bool Sc38Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);
	return (!_boss->_movement || _boss->_movement->_id != MV_GLV_PUTDOMINO) && (!hero()->_movement || hero()->_movement->_id != MV_MAN38_PUTDOMIN);
}

bool Sc38Controller::repeatsAllowed(Chatter &chatter, int queueId) {
	if (chatter._lastQueue == queueId) {
		chatter._repeats++;
	} else {
		chatter._lastQueue = queueId;
		chatter._repeats = 1;
	}
	return chatter._repeats <= 2 && queueId != 0;
}

// CSc38Controller::CountBehavior (195A4C): idle for 4150 ms, then a queue, the same at most twice
void Sc38Controller::countBehavior(uint32 elapsed) {
	if (_boss->_movement || !(_boss->_flags & 4)) {
		_bossChatter._counter = 0;
	} else {
		if (_bossWaits) {
			_bossWaits = false;
			_bossChatter._counter = 4150;
		}
		_bossChatter._counter += elapsed;
		if (_bossChatter._counter > kIdleTime) {
			const int state = _boss->_statics->_staticsId;
			if (state == ST_GLV_SLEEP2) {
				_bossChatter._counter = 0;
			} else if ((_domino0->_flags & 4) && _domino0->_statics->_staticsId == ST_DMN38_6) {
				if (state == ST_GLV_HAMMER) {
					_scene->runQueueWithAni(QU_GLV_TAKEDOMINO, _boss, 2);
					_bossChatter._counter = 0;
				} else if (state == ST_GLV_NOHAMMER) {
					_scene->runQueueWithAni(QU_GLV_TAKEDOMINO_NOHMR, _boss, 2);
					_bossChatter._counter = 0;
				}
			} else if ((_bottle->_flags & 4) && _bottle->_statics->_staticsId == ST_BTL38_FULL && state == ST_GLV_NOHAMMER) {
				_scene->runQueueWithAni(QU_GLV_DRINKBOTTLE, _boss, 2);
				_bossChatter._counter = 0;
			} else {
				int queueId = 0;
				if (random31() <= kChance && _boss->_statics->_staticsId == ST_GLV_HAMMER) {
					queueId = QU_GLV_HMRKICK;
				} else if (random31() > kChance) {
					if (random31() <= kChance) {
						const int current = _boss->_statics->_staticsId;
						if (current == ST_GLV_HAMMER)
							queueId = QU_GLV_DRINK;
						else if (current == ST_GLV_NOHAMMER)
							queueId = QU_GLV_DRINK_NOHMR;
					}
				} else {
					const int current = _boss->_statics->_staticsId;
					if (current == ST_GLV_HAMMER)
						queueId = QU_GLV_PROPOSE;
					else if (current == ST_GLV_NOHAMMER)
						queueId = QU_GLV_PROPOSE_NOHMR;
				}
				if (repeatsAllowed(_bossChatter, queueId)) {
					_scene->runQueue(queueId);
					_bossChatter._counter = 0;
				}
			}
		}
	}

	if (_tally->_movement || !(_tally->_flags & 4)) {
		_tallyChatter._counter = 0;
	} else {
		_tallyChatter._counter += elapsed;
		if (_tallyChatter._counter > kIdleTime) {
			int queueId = 0;
			if (random31() <= kChance) {
				const int current = _domino1->_statics->_staticsId;
				if (current == ST_DMN38_NORM3)
					queueId = QU_DLD_TAKE1;
				else if (current == ST_DMN38_NORM4)
					queueId = QU_DLD_TAKE2;
			} else if (random31() <= kChance) {
				queueId = QU_DLD_BLINK;
			} else if (random31() <= kChance) {
				queueId = QU_DLD_GLOT;
			} else if (random31() <= kChance) {
				queueId = QU_DLD_ICK;
			}
			if (repeatsAllowed(_tallyChatter, queueId)) {
				_scene->runQueue(queueId);
				_tallyChatter._counter = 0;
			}
		}
	}

	if (_shorty->_movement || !(_shorty->_flags & 4)) {
		_shortyChatter._counter = 0;
	} else {
		_shortyChatter._counter += elapsed;
		if (_shortyChatter._counter > kIdleTime) {
			int queueId = 0;
			if (random31() > kChance) {
				if (random31() <= kChance && _shorty->_statics->_staticsId == ST_MLS_LEFT2) {
					queueId = QU_MLS_BLINK;
				} else if (_boss->_statics->_staticsId != ST_GLV_SLEEP2 && _bossChatter._counter > 2490 && random31() <= 0x3FFFFFFE &&
						_shorty->_statics->_staticsId == ST_MLS_LEFT2) {
					queueId = QU_MLS_HAND;
				}
			} else {
				const int current = _shorty->_statics->_staticsId;
				if (current == ST_MLS_RIGHT2)
					queueId = QU_MLS_TURNL;
				else if (current == ST_MLS_LEFT2)
					queueId = QU_MLS_TURNR;
			}
			if (repeatsAllowed(_shortyChatter, queueId)) {
				_scene->runQueue(queueId);
				_shortyChatter._counter = 0;
			}
		}
	}
}

// CSc38Controller::OnHmrKick (195DE0)
void Sc38Controller::onHmrKick() {
	if (!_shorty->_movement && (_shorty->_flags & 4)) {
		if (_shortyChatter._counter > 1 && _shorty->_statics->_staticsId == ST_MLS_LEFT2 && random31() <= 214748363) {
			_scene->runQueue(QU_MLS_TURNR);
			_shortyChatter._counter = 0;
		}
	}
	const Common::Point center = _domino1->getCenter();
	_domino1->setCenter(Common::Point(center.x, center.y - 2));
	const int state = _dominos->_statics->_staticsId;
	if (state == ST_DMS_3)
		_dominos->startMovement(MV_DMS_THREE, 0, -1);
	else if (state == ST_DMS_4)
		_dominos->startMovement(MV_DMS_FOUR, 0, -1);
}

// CSc38Controller::OnPostHmrKick (195EC4)
void Sc38Controller::onPostHmrKick() {
	const Common::Point center = _domino1->getCenter();
	_domino1->setCenter(Common::Point(center.x, center.y + 2));
}

// CSc38Controller::OnDrink (195F00)
void Sc38Controller::onDrink() {
	if (!_shorty->_movement && (_shorty->_flags & 4)) {
		if (_shortyChatter._counter > 0 && _shorty->_statics->_staticsId == ST_MLS_LEFT2 && random31() <= 214748363) {
			_scene->runQueue(QU_MLS_TURNR);
			_shortyChatter._counter = 0;
		}
	}
}

// CSc38Controller::OnPropose (195F54)
void Sc38Controller::onPropose() {
	if (!_tally->_movement && (_tally->_flags & 4)) {
		if (_tallyChatter._counter > 0 && random31() != 0x7FFFFFFF) {
			_scene->runQueue(QU_DLD_DENY);
			_tallyChatter._counter = 0;
		}
	}
}

// CSc38Controller::OnHand (195F9C)
void Sc38Controller::onHand() {
	if (!_boss->_movement && (_boss->_flags & 4)) {
		if (_bossChatter._counter > 0 && random31() != 0x7FFFFFFF) {
			const int state = _boss->_statics->_staticsId;
			if (state == ST_GLV_HAMMER)
				_scene->runQueue(QU_GLV_TOSMALL);
			else if (state == ST_GLV_NOHAMMER)
				_scene->runQueue(QU_GLV_TOSMALL_NOHMR);
			else
				return;
			_bossChatter._counter = 0;
		}
	}
}

// CSc38Controller::OnTryTakeBottle (196008)
void Sc38Controller::onTryTakeBottle() {
	MessageQueue *queue = _boss->getMessageQueue();
	if (!queue || queue->canInterrupt()) {
		if (_boss->_statics->_staticsId == ST_GLV_NOHAMMER) {
			_boss->setStatic(ST_GLV_NOHAMMER);
			_boss->startMovement(MV_GLV_LOOKMAN, 0, -1);
		} else {
			_boss->setStatic(ST_GLV_HAMMER);
			_boss->startMovement(MV_GLV_LOOKHMR, 0, -1);
		}
		_bossChatter._counter = 0;
	}
}

// CSc38Controller::CheckTutorial (19608C): 60 seconds after the scene
void Sc38Controller::checkTutorial() {
	if (_tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 1)
		return;
	if (_tutorialTime >= 60.0f) {
		if (!g_ngi->_tutorialManager->activateTutorial(_tutorial)) {
			_tutorial = "UNDEF";
			_tutorialTime = -1.0f;
		}
	}
}

// CSc38Controller::TestBottle (19613C)
void Sc38Controller::testBottle() {
	if (g_ngi->lift().isButtonEnabled(sO_Level5)) {
		MessageQueue *queue = _scene->findMessageQueue(QU_SC38_SHOWBOTTLE);
		Command *command = queue->getCommandByIndex(0);
		float x = command->getParamFloat("x", 0.0f);
		float y = command->getParamFloat("y", 0.0f);
		float z = command->getParamFloat("z", 0.0f);
		if (z < -1000.0f)
			z = _bottle->_z;
		_bottle->setPosition(Common::Point((int)x, (int)y));
		_bottle->_z = (int)z;
		g_ngi->setState(sO_Bottle_38, g_ngi->getStateValue(sO_Bottle_38, sO_BlockedShe));
	}
}

// CSc38Controller::OnHide (196278)
void Sc38Controller::onHide() {
	_bossWaits = false;
	if (_dominos && (_dominos->_flags & 4) && _dominos->_statics->_staticsId == ST_DMS_4)
		_dominos->setStatic(ST_DMS_3);
	if (_tutorial != "UNDEF") {
		g_ngi->_tutorialManager->finishTutorial(_tutorial);
		_tutorial = "UNDEF";
	}
	FPController::onHide();
}

// CSc38Controller::OnShow (19630C)
void Sc38Controller::onShow() {
	FPController::onShow();
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (!controllerRunsSceneLogic()) {
		if (_tutorial != "UNDEF")
			_tutorialTime = 0;
		return;
	}

	_boss = _scene->findAniObjectById(ANI_GLAVAR, 0);
	_tally = _scene->findAniObjectById(ANI_DYLDA, 0);
	_shorty = _scene->findAniObjectById(ANI_MALYSH, 0);
	_domino0 = _scene->findAniObjectById(ANI_DOMINO38, 0);
	_dominos = _scene->findAniObjectById(ANI_DOMINOS, 0);
	_domino1 = _scene->findAniObjectById(ANI_DOMINO38, 1);
	_bottle = _scene->findAniObjectById(ANI_BOTTLE38, 0);
	_bossChatter = Chatter();
	_tallyChatter = Chatter();
	_shortyChatter = Chatter();
	_tallyChatter._counter = 1245;
	_shortyChatter._counter = 2490;

	if (g_ngi->getStateId(sO_Boss) == g_ngi->getStateValue(sO_Boss, sO_IsSleeping)) {
		_shorty->_flags &= ~4;
		_tally->stopMovement();
		_tally->_flags &= ~4;
		_domino0->_flags &= ~4;
		_dominos->_flags &= ~4;
		_domino1->_flags &= ~4;
	} else if (g_ngi->getStateId(sO_Boss) == g_ngi->getStateValue(sO_Boss, sO_WithoutHammer)) {
		_dominos->setPosition(Common::Point(598, 464));
		_dominos->_z = 21;
	}

	g_ngi->lift().initLift(_scene, hero(), QU_SC38_ENTERLIFT, QU_SC38_EXITLIFT);
	// the id of the statics of the button is the one of the Android project (not the Windows ST_LBN_0N of constants.h)
	uint32 buttonId;
	if (g_ngi->_gameProject->_objectIds.findId("ST_LBN_0N", buttonId))
		g_ngi->lift().enableButton(_scene, buttonId);
	if (_tutorial != "UNDEF")
		_tutorialTime = 0;
	testBottle();
}

// CSc38Controller::GetCursorType (196578): the lift
int Sc38Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	return FPController::getCursorType(x, y);
}

// CSc38Controller::OnUpdate (1965A8)
void Sc38Controller::onUpdate(uint32 elapsed) {
	if (_tutorialTime != -1.0f)
		_tutorialTime += (float)elapsed / 1000.0f;
	FPController::onUpdate(elapsed);
	if (controllerRunsSceneLogic())
		countBehavior(elapsed);
}

// CSc38Controller::OnMouseLKeyDown (196618) / OnMouseLKeyUp (196634)
bool Sc38Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	const bool result = FPController::onMouseLKeyDown(id, x, y);
	if (!result && controllerRunsSceneLogic())
		return g_ngi->lift().onButtonDown(x, y);
	return result;
}

bool Sc38Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	const bool result = FPController::onMouseLKeyUp(id, x, y);
	if (!result && controllerRunsSceneLogic())
		return g_ngi->lift().onButtonUp(x, y);
	return result;
}

// CSc38Controller::OnMessage (196650)
void Sc38Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC38_HMRKICK") {
		onHmrKick();
	} else if (message == "MSG_SC38_POSTHMRKICK") {
		onPostHmrKick();
	} else if (message == "MSG_SC38_DRINK") {
		onDrink();
	} else if (message == "MSG_SC38_POINT") {
		onHand();
	} else if (message == "MSG_SC38_PROPOSE") {
		onPropose();
	} else if (message == "MSG_SC38_TRYTAKEBOTTLE") {
		onTryTakeBottle();
	} else if (message == "MSG_SC38_TAKEDOMINO") {
		_bossWaits = true;
	} else if (message == "MSG_HIDE_MUG") {
		_scene->findAniObjectById(ANI_MUG38, 0)->_flags &= ~4;
	} else if (message == "MSG_SC38_MOVEDOMINO1") {
		_domino0->setPosition(Common::Point(539, 482));
		_domino0->_z = 25;
	} else if (message == "MSG_SC38_MOVEDOMINO2") {
		_domino0->setPosition(Common::Point(549, 482));
		_domino0->_z = 25;
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI

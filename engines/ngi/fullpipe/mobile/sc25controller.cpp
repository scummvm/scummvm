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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc25controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

namespace {

bool isNear(float value, float target) {
	return ABS(value - target) <= 3.0f;
}

// CUtils::ResetManLadderQueue (14FADC)
void resetManLadderQueue(AniObject *man, float x, float y, MessageQueue *queue) {
	const Vector2 center = man->getCenterF();
	float centerY = center.y;
	if (!man->currMovement()) {
		// CAniObject::GetMovement() is 0 while the hero has no movement
		Movement *current = nullptr;
		if (current) {
			const Vector2 size = current->getCenterMovementSizeF(0, -1);
			centerY -= size.y;
		}
	}
	float nextX = x;
	float nextY = y;
	float bestX = 0;
	float bestY = 0;
	int cur = queue->getCurCommandNum();
	int bestDistance = 20000;
	int bestIndex = -1;
	while (cur < (int)queue->getCount()) {
		Command *cmd = queue->getCommandByIndex(cur);
		Movement *movement = cmd ? man->getMovement(g_ngi->_gameProject->_objectIds.find(cmd->getParamString("mov", "").c_str())) : nullptr;
		if (movement) {
			if ((int)ABS(nextY - centerY) < bestDistance || bestIndex < 0) {
				bestX = nextX;
				bestY = nextY;
				bestDistance = (int)ABS(nextY - centerY);
				bestIndex = cur;
			}
			const Vector2 size = movement->getCenterMovementSizeF(0, -1);
			nextX += size.x;
			nextY += size.y;
		}
		cur++;
	}
	for (int i = 0; i < bestIndex; i++)
		queue->removeCommand(0, true);

	Command *first = queue->getCommandByIndex(0);
	if (man->currMovement() || !first || man->_lastMovementId != first->_cmd) {
		man->setCenterF(bestX, bestY);
		man->setQueue(nullptr);
	} else {
		queue->removeCommand(0, true);
		const int num = queue->getCurCommandNum();
		man->setStatic(man->_lastMovementId, false);
		man->setCenterF(bestX, bestY);
		man->_lastMovementId = num;
	}
}

} // End of anonymous namespace

// CSc25Controller::CSc25Controller (184EC8)
Sc25Controller::Sc25Controller(int sceneId) : FPController(sceneId) {
}

// CSc25Controller::~CSc25Controller (185284): the scene deletes its animations itself when it goes
Sc25Controller::~Sc25Controller() {
	if (_scene && !_scene->_destroying)
		cleanBeardeds();
}

// CSc25Controller::OnEnterMan (184F10)
void Sc25Controller::onEnterMan() {
	_scene->runQueue(_waterPresent ? QU_SC25_ENTERUP_WATER : QU_SC25_ENTERUP_FLOOR, 2, false);
}

// CSc25Controller::TryPutBoard (184F38)
void Sc25Controller::tryPutBoard() {
	const int staticsId = hero()->getStaticsId();
	if (staticsId == ST_MAN_STANDLADDER || staticsId == ST_MAN_LADDERDOWN_R) {
		hero()->setStatic(ST_MAN_STANDLADDER, false);
		hero()->setPosition(Common::Point(281, 481));
		_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_PUTBOARD), hero(), 2);
		_onBoard = true;
		_idleReady = false;
		_boardSelectable = false;
	}
}

// CSc25Controller::TryRowHand (184FB0)
void Sc25Controller::tryRowHand() {
	hero()->stopMovement(false);
	hero()->setStatic(hero()->getStaticsId(), (hero()->_flags & 8) != 0);
	const Vector2 center = hero()->getCenterF();
	if (hero()->getStaticsId() != ST_MAN25_ONBOARD)
		return;

	if (isNear(center.x, 371) && isNear(center.y, 502)) {
		hero()->setStatic(ST_MAN25_ONBOARD, false);
		_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_TRYROWHAND), hero(), 2);
		_idleReady = false;
	} else if (hero()->_flags & 8) {
		if (isNear(center.x, 633) && isNear(center.y, 502)) {
			hero()->setStatic(ST_MAN25_ONBOARD, true);
			_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_TRYROWHAND_R), hero(), 2);
			_idleReady = false;
		}
	}
}

// CSc25Controller::TryWater (1850B8)
void Sc25Controller::tryWater() {
	const int staticsId = hero()->getStaticsId();
	if (staticsId == ST_MAN_STANDLADDER || staticsId == ST_MAN_LADDERDOWN_R) {
		hero()->setStatic(ST_MAN_STANDLADDER, false);
		_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_TRYWATER), hero(), 2);
	}
}

// CSc25Controller::ShowBoardL (185100)
void Sc25Controller::showBoardL() {
	_board->_flags |= 4;
	_board->setStatic(ST_BRD25_RIGHT2, false);
	_board->setCenterF(453.0f, 557.0f);
	_board->_z = 28;
}

// CSc25Controller::ShowBoardLClose (185140)
void Sc25Controller::showBoardLClose() {
	_board->_flags |= 4;
	_board->setStatic(ST_BRD25_RIGHT2, true);
	_board->setCenterF(632.0f, 557.0f);
	_board->_z = 28;
}

// CSc25Controller::TryBackToTruba (185180)
void Sc25Controller::tryBackToTruba() {
	if (!hero()->currMovement() && hero()->getStaticsId() == ST_MAN_RIGHT && (hero()->_flags & 8)) {
		hero()->setStatic(ST_MAN_RIGHT, false);
		_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_BACKTOTRUBA), hero(), 2);
	}
}

// CSc25Controller::OnManIdleOnboard (1851D0)
void Sc25Controller::onManIdleOnboard() {
	const int staticsId = hero()->getStaticsId();
	const uint32 value = random31();
	if (value % 10 != 0) {
		if (staticsId == ST_MAN25_ONBOARD)
			hero()->startMovement(MV_MAN25_ONBOARD, 0, -1, (hero()->_flags & 8) != 0);
	} else if (staticsId == ST_MAN25_ONBOARD) {
		hero()->startMovement(MV_MAN25_CHIH, 0, -1, (hero()->_flags & 8) != 0);
	}
}

// CSc25Controller::DoStopBeardeds (185244)
void Sc25Controller::doStopBeardeds() {
	_beardedsActive = false;
}

// CSc25Controller::CleanBeardeds (18524C)
void Sc25Controller::cleanBeardeds() {
	for (AniObject *ani : _beardeds) {
		if (ani->_copyId != 0) {
			_scene->removeAni(ani);
			delete ani;
		}
	}
	_beardeds.clear();
}

// CSc25Controller::TrySwitchUp (1852D0)
bool Sc25Controller::trySwitchUp() {
	AniObject *man = hero();
	const int current = man->currMovement() ? man->_lastMovementId : man->getStaticsId();
	if (current != (man->currMovement() ? MV_MAN_GOLADDERDOWN : ST_MAN_STANDLADDER))
		return false;

	InteractionController *controller = getGameLoaderInteractionController();
	Interact *interact = controller->findInteraction(_scene, PIC_SC25_LADDERDOWN, g_ngi->_inputController->getObjectId());
	if (!interact)
		return false;

	MessageQueue *queue = new MessageQueue(interact->_messageQueue, 0, 0);
	if (queue->getCommandByIndex(0)->_args.getValOrDefault("type") == "GO_MCTL")
		queue->removeCommand(0, true);
	const Vector2 heroPos = interact->getHeroPos();
	_scene->runQueue(queue, 0);
	resetManLadderQueue(man, heroPos.x, heroPos.y, queue);
	return true;
}

// CSc25Controller::TryRow (1853F8)
void Sc25Controller::tryRow() {
	hero()->stopMovement(false);
	hero()->setStatic(hero()->getStaticsId(), (hero()->_flags & 8) != 0);
	const Vector2 center = hero()->getCenterF();
	if (hero()->getStaticsId() != ST_MAN25_ONBOARD)
		return;

	if (hero()->_flags & 8) {
		if (isNear(center.x, 633) && isNear(center.y, 502)) {
			hero()->setStatic(ST_MAN25_ONBOARD, true);
			if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_ROWTOLADDER), hero(), 2))
				warning("sc25::TryRow: m_scene->RunQueue() returned false!");
			_idleReady = false;
			g_ngi->_soundManager.play(SND_25_030, 0, -1.0f, -1.0f, 0);
		}
	} else if (isNear(center.x, 371) && isNear(center.y, 502)) {
		hero()->setStatic(ST_MAN25_ONBOARD, (hero()->_flags & 8) != 0);
		if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_ROWTOTRUBA), hero(), 2))
			warning("sc25::TryRow: m_scene->RunQueue() returned false!");
		_idleReady = false;
	}
}

// CSc25Controller::TryBoardToTruba (185594)
void Sc25Controller::tryBoardToTruba() {
	hero()->stopMovement(false);
	hero()->setStatic(hero()->getStaticsId(), (hero()->_flags & 8) != 0);
	const Vector2 center = hero()->getCenterF();
	if (hero()->getStaticsId() != ST_MAN25_ONBOARD)
		return;

	if (isNear(center.x, 635) && isNear(center.y, 502)) {
		hero()->setStatic(ST_MAN25_ONBOARD, false);
		if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_MANTOTRUBA), hero(), 2))
			warning("sc25::TryBoardToTruba: m_scene->RunQueue() returned false!");
	} else {
		if (!(hero()->_flags & 8))
			return;
		if (!isNear(center.x, 633))
			return;
		if (center.y - 502.0f > 3.0f)
			return;
		hero()->setStatic(ST_MAN25_ONBOARD, true);
		if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_MANTOTRUBA_R), hero(), 2))
			warning("sc25::TryBoardToTruba: m_scene->RunQueue() returned false!");
	}
	_idleReady = false;
}

// CSc25Controller::TryGetBoard (1856FC)
void Sc25Controller::tryGetBoard(int itemId) {
	hero()->stopMovement(false);
	const Vector2 center = hero()->getCenterF();
	if (!isNear(center.x, 788) || !isNear(center.y, 468))
		return;

	if (!hero()->currMovement())
		hero()->setStatic(ST_MAN_RIGHT, true);
	if (_board->getStaticsId() != ST_BRD25_RIGHT2)
		return;

	if (_board->_flags & 8) {
		if (itemId == 0) {
			hero()->setStatic(ST_MAN_RIGHT, true);
			if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_TRUBATOBOARD), hero(), 2))
				warning("sc25::TryGetBoard: m_scene->RunQueue() returned false!");
			_onBoard = true;
		}
		return;
	}

	switch (itemId) {
	case PIC_INV_BROOM:
		hero()->setStatic(ST_MAN_RIGHT, true);
		if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_TRYBROOM), hero(), 2))
			warning("sc25::TryGetBoard: m_scene->RunQueue() returned false!");
		g_ngi->_soundManager.play(SND_25_028, 0, -1.0f, -1.0f, 0);
		break;
	case PIC_INV_LOPAT:
		hero()->setStatic(ST_MAN_RIGHT, true);
		if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_TRYSPADE), hero(), 2))
			warning("sc25::TryGetBoard: m_scene->RunQueue() returned false!");
		g_ngi->_soundManager.play(SND_25_028, 0, -1.0f, -1.0f, 0);
		break;
	case PIC_INV_SWAB:
		hero()->setStatic(ST_MAN_RIGHT, true);
		if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_TRYSWAB), hero(), 2))
			warning("sc25::TryGetBoard: m_scene->RunQueue() returned false!");
		break;
	case 0:
		hero()->setStatic(ST_MAN_RIGHT, true);
		_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_TRYHAND), hero(), 2);
		g_ngi->_soundManager.play(SND_25_028, 0, -1.0f, -1.0f, 0);
		break;
	default:
		break;
	}
}

// CSc25Controller::TryLadderUp (185954)
void Sc25Controller::tryLadderUp() {
	const int staticsId = hero()->getStaticsId();
	if (staticsId == ST_MAN_STANDLADDER || staticsId == ST_MAN_LADDERDOWN_R) {
		hero()->setStatic(ST_MAN_STANDLADDER, false);
		if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_LADDERUP), hero(), 2))
			warning("sc25::TryLadderUp: m_scene->RunQueue() returned false!");
	}
}

// CSc25Controller::TryBearded (1859E0)
void Sc25Controller::tryBearded() {
	static const int queues[3] = { QU_SC25_BEARDED, QU_SC25_BEARDED2, QU_SC25_BEARDED3 };

	if (random31() > 14316556)
		return;

	for (int i = 0; i < 3; i++) {
		MessageQueue *queue = copyQueue(_scene, queues[i]);
		queue->setObjectCopyAll(_beardeds[i]->_copyId);
		queue->getCommandByIndex(0)->setParamFloat("x", (float)(random31() / 3904515 + 100));
		if (!_scene->runQueue(queue, 3))
			warning("sc25::TryBearded: m_scene->RunQueue() returned false!");
		if (i == 0)
			_beardedTimer = 0;
		if (i < 2 && random31() > 536870910)
			break;
	}
}

// CSc25Controller::TryBoardToLadder (185BC0)
void Sc25Controller::tryBoardToLadder() {
	hero()->stopMovement(false);
	hero()->setStatic(hero()->getStaticsId(), (hero()->_flags & 8) != 0);
	const Vector2 center = hero()->getCenterF();
	if (hero()->getStaticsId() != ST_MAN25_ONBOARD)
		return;

	if ((hero()->_flags & 8) && isNear(center.x, 191) && center.y - 502.0f <= 3.0f) {
		hero()->setStatic(ST_MAN25_ONBOARD, true);
		if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_BOARDTOLADDER), hero(), 2))
			warning("sc25::TryBoardToLadder: m_scene->RunQueue() returned false!");
	} else {
		if (!isNear(center.x, 371))
			return;
		if (!isNear(center.y, 502))
			return;
		hero()->setStatic(ST_MAN25_ONBOARD, false);
		if (!_scene->runQueueObject(_scene->findMessageQueue(QU_SC25_BACKTOLADDER), hero(), 2))
			warning("sc25::TryBoardToLadder: m_scene->RunQueue() returned false!");
	}
	_onBoard = false;
	_boardSelectable = true;
	_idleReady = false;
	const Task *task = g_ngi->_taskManager->findTask("GET_FROM_CURLING_SC27");
	if (task && (task->_state == Task::kStateActivated || task->_state == Task::kStateSeen)) {
		g_ngi->_taskManager->deactivateTask("GET_FROM_CURLING_SC27");
		g_ngi->_taskManager->activateTask("FIND_EXIT_VENTEL_SC26");
	}
}

// CSc25Controller::DoStartBeardeds (185E80)
void Sc25Controller::doStartBeardeds() {
	_beardedTimer = 0;
	AniObject *source = g_ngi->findScene(SC_COMMON)->findAniObjectById(ANI_BEARDED_CMN, 0);
	for (int i = 0; i < 3; i++) {
		AniObject *ani = new AniObject(source);
		_beardeds.push_back(ani);
		ani->setStatic(ST_BRDCMN_EMPTY, false);
		_scene->addAni(ani, false);
	}
	_beardedsActive = true;
}

// CSc25Controller::OnShow (185F08)
void Sc25Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_water = _scene->findAniObjectById(ANI_WATER25, 0);
	_board = _scene->findAniObjectById(ANI_BOARD25, 0);
	_board->_flags &= ~4;
	_drop = _scene->findAniObjectById(ANI_DROP_25, 0);
	_onBoard = false;
	if (g_ngi->getStateId(sO_Pool) < g_ngi->getStateValue(sO_Pool, sO_HalfFull)) {
		_waterPresent = false;
		_scrollY = true;
	} else {
		_waterPresent = true;
		_scrollY = false;
		g_ngi->playSound(SND_25_006, 1);
	}
	if (_waterPresent)
		_water->_flags |= 4;
	else
		_water->_flags &= ~4;

	if (hero()->getPosition().x > 700) {
		const Common::String state = g_ngi->getState(sO_Board_25);
		if (state != sO_FarAway) {
			if (state == sO_Nearby || state == sO_WithDudeOnRight)
				showBoardLClose();
		} else {
			showBoardL();
			g_ngi->playSound(SND_25_029, 0);
		}
		_boardSelectable = false;
	} else if (g_ngi->getState(sO_Board_25) != sO_WithDudeOnLeft) {
		_boardSelectable = true;
	} else if (g_ngi->_inventory->getItemByName("ANI_INV_BOARD")->_counter <= 0) {
		g_ngi->_inventory->addItem("ANI_INV_BOARD", 1);
	}
	_beardedsActive = false;
	_beardedTimer = 0;

	BehaviorController *behavior = _scene->_behaviorController.get();
	if (_waterPresent) {
		behavior->getAniQueue(_drop->getKey(), QU_DRP25_TOFLOOR)->setEnabled(false);
		behavior->getAniQueue(_drop->getKey(), QU_DRP25_TOWATER)->setEnabled(true);
		if (_scene->_currentEntranceId == TrubaRight) {
			behavior->disableAllMusic();
		} else {
			behavior->disableAllMusic();
			enableSound(SND_MUS_2, true);
		}
	} else {
		behavior->getAniQueue(_drop->getKey(), QU_DRP25_TOFLOOR)->setEnabled(true);
		behavior->getAniQueue(_drop->getKey(), QU_DRP25_TOWATER)->setEnabled(false);
	}
}

// CSc25Controller::OnHide (1862C8)
void Sc25Controller::onHide() {
	cleanBeardeds();
	FPController::onHide();
}

// CSc25Controller::GetCursorType (1862D8)
int Sc25Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic() || !_waterPresent)
		return FPController::getCursorType(x, y);

	CursorController *cursor = g_ngi->_inputController;
	const int objectId = cursor->getObjectId();
	if (cursor->isObjectHit(ANI_WATER25)) {
		if ((_boardSelectable && objectId == PIC_INV_BOARD) || (_onBoard && objectId == PIC_INV_LOPAT))
			return 102;
		if (objectId == 0)
			return 1;
	}
	if (!cursor->isObjectHit(ANI_BOARD25)
		|| (objectId != 0 && (uint)(objectId - PIC_INV_SWAB) > 1 && objectId != PIC_INV_BROOM))
		return FPController::getCursorType(x, y);
	return 102;
}

// CSc25Controller::OnUpdate (186374)
void Sc25Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;

	if (_beardedsActive) {
		_beardedTimer += elapsed;
		if (_beardedTimer > 9959)
			tryBearded();
	}
	if (_waterPresent && !_water->currMovement())
		_water->startMovement(MV_WTR25_FLOW, 0, -1);
	if (_onBoard && !hero()->currMovement() && !hero()->_queue && _idleReady)
		onManIdleOnboard();
	_idleReady = true;
	if ((_board->_flags & 4) && !_board->currMovement())
		_board->startMovement(MV_BRD25_RIGHT, 0, -1, (_board->_flags & 8) != 0);
}

// CSc25Controller::OnMouseLKeyUp (186448)
bool Sc25Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	const bool handled = FPController::onMouseLKeyUp(id, x, y);
	if (!controllerRunsSceneLogic() || handled)
		return handled;

	CursorController *cursor = g_ngi->_inputController;
	GameObject *hit = cursor->getInteractHitObject();
	if (_waterPresent) {
		if (hit && hero() != hit && !hero()->_queue) {
			switch (hit->_id) {
			case ANI_WATER25:
				if (_onBoard || cursor->getObjectId() != PIC_INV_BOARD) {
					if (_onBoard || cursor->getObjectId() != 0) {
						if (_onBoard && cursor->getObjectId() == PIC_INV_LOPAT)
							tryRow();
						else if (_onBoard && cursor->getObjectId() == 0)
							tryRowHand();
					} else {
						tryWater();
					}
				} else {
					tryPutBoard();
				}
				break;
			case ANI_BOARD25:
				tryGetBoard(cursor->getObjectId());
				break;
			case PIC_SC25_LADDERUP:
				trySwitchUp();
				break;
			default:
				break;
			}
			if (!hero()->_queue) {
				if (_onBoard && hit->_id == PIC_SC25_RTRUBA && cursor->getObjectId() == 0) {
					tryBoardToTruba();
				} else if (hit->_id != PIC_SC25_RTRUBA || cursor->getObjectId() != 0) {
					if (_onBoard && hit->_id == PIC_SC25_LADDERUP && cursor->getObjectId() == 0)
						tryBoardToLadder();
					else if (!_onBoard && hit->_id == PIC_SC25_LADDERUP && cursor->getObjectId() == 0)
						tryLadderUp();
				} else {
					tryBackToTruba();
				}
			}
		}
	} else if (hit && (uint)(hit->_id - PIC_SC25_LADDERUP) <= 1) {
		trySwitchUp();
	}
	return handled;
}

// CSc25Controller::OnRender (1865E4)
void Sc25Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
}

// CSc25Controller::OnMessage (1865EC)
void Sc25Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}

	if (message == "MSG_SC25_ENTERTRUBA") {
		tryBoardToTruba();
	} else if (message == "MSG_SC25_TOLADDER") {
		tryBoardToLadder();
	} else if (message == "MSG_SC25_ENTERMAN") {
		onEnterMan();
	} else if (message == "MSG_SC25_STARTBEARDEDS") {
		doStartBeardeds();
	} else if (message == "MSG_SC25_STOPBEARDEDS") {
		doStopBeardeds();
	} else if (message == "MSG_BRD_TURN") {
		const int sound = scaledRandom(3);
		if (sound == 0)
			g_ngi->playSound(SND_25_025, 0);
		else if (sound == 1)
			g_ngi->playSound(SND_25_026, 0);
		else
			g_ngi->playSound(SND_25_027, 0);
	} else if (message == "MSG_DISABLE_HELP_6_01") {
		g_ngi->_help->disableHelpWithId(PIC_HELP_6_01);
		bool hasBoth = false;
		const InventoryItem *pottie = g_ngi->_inventory->getItemByName("ANI_INV_POTTIE");
		if (pottie && pottie->_counter > 0) {
			const InventoryItem *spade = g_ngi->_inventory->getItemByName("ANI_INV_LOPAT");
			hasBoth = spade && spade->_counter > 0;
		}
		if (hasBoth) {
			g_ngi->_taskManager->deactivateTask("GET_POTTIE_LOPATA_SC25");
			g_ngi->_taskManager->activateTask("HALF_RELEASE_POOL_SC26");
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc25Controller::UpdateScroll (1868BC)
void Sc25Controller::updateScroll() {
	if (!controllerRunsSceneLogic()) {
		FPController::updateScroll();
		return;
	}

	bool started = true;
	Interact *interact = getGameLoaderInteractionController()->findInteractionByName("INT_144");
	if (interact->_messageQueue->getCurCommandNum() == -1) {
		MessageQueue *queue = _scene->findMessageQueue(QU_SC25_ENTERUP_FLOOR);
		started = queue->getCurCommandNum() != -1;
	}
	_smooth = started;
	FPController::updateScroll();
}

} // End of namespace NGI

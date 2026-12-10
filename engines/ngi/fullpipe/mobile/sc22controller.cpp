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
#include "ngi/objects.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/soundmanager.h"
#include "ngi/sceneobjects.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc22controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc22Controller::CSc22Controller (181430)
Sc22Controller::Sc22Controller(int sceneId) : FPController(sceneId) {
}

// CSc22Controller::~CSc22Controller (1813D0)
Sc22Controller::~Sc22Controller() {
}

// CSc22Controller::CleanXml (18139A)
void Sc22Controller::cleanXml() {
	_onStool = false;
	_busy = false;
}

// CSc22Controller::CanSwipeMan (1813AC)
bool Sc22Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);
	return !_busy;
}

// CSc22Controller::CheckConditions (181474)
void Sc22Controller::checkConditions() {
	_craneEnabled = _handleCount <= 1;
	if (_craneEnabled) {
		_scene->_behaviorController->getAniQueue(_sack->getKey(), QU_MSH_CRANEOUT)->setEnabled(true);
		_scene->_behaviorController->getAniQueue(_sack->getKey(), QU_MSH_MOVE)->setEnabled(false);
	} else {
		_scene->_behaviorController->getAniQueue(_sack->getKey(), QU_MSH_CRANEOUT)->setEnabled(false);
		_scene->_behaviorController->getAniQueue(_sack->getKey(), QU_MSH_MOVE)->setEnabled(true);
	}
	_craneEnabled = false;
}

// CSc22Controller::DoShowStool (1814E4)
void Sc22Controller::doShowStool() {
	_scene->runQueue(QU_SC22_SHOWSTOOL, 2);
}

// CSc22Controller::DoHideStool (1814F8)
void Sc22Controller::doHideStool() {
	_scene->findAniObjectById(ANI_TABURETTE, 0)->_flags &= ~4;
}

// CSc22Controller::OnHandleDown (18151C)
void Sc22Controller::onHandleDown() {
	if (_sack->currStatics()->_staticsId == ST_MSH_SIT) {
		_scene->runQueueWithAni(QU_MSH_CRANEOUT, hero(), 2);
		_busy = false;
	} else {
		_handleCount++;
		int queueId;
		if (_handleCount == 2) {
			_scene->runQueueWithAni(QU_SC22_FALLBROOM, hero(), 2);
			g_ngi->_taskManager->deactivateTask("USE_DEVICE_SC22");
			g_ngi->_taskManager->activateTask("GET_COIN_SC21");
			queueId = QU_SC22_FALLSACK_GMA;
		} else {
			queueId = QU_SC22_FALLSACK;
		}
		_scene->runQueueWithAni(queueId, hero(), 2);
		if (_handleCount == 1)
			g_ngi->setState(sO_Bag_22, g_ngi->getStateValue(sO_Bag_22, sO_FallenOnce));
		else if (_handleCount == 2)
			g_ngi->setState(sO_Bag_22, g_ngi->getStateValue(sO_Bag_22, sO_FallenTwice));
		else if (_handleCount != 0)
			g_ngi->setState(sO_Bag_22, g_ngi->getStateValue(sO_Bag_22, sO_BrushHasFallen));
		else
			g_ngi->setState(sO_Bag_22, g_ngi->getStateValue(sO_Bag_22, sO_NotFallen));
	}
	checkConditions();
}

// CSc22Controller::OnMouseDown (1816E8)
void Sc22Controller::onMouseDown() {
	if (hero()->getMessageQueue())
		return;
	MessageQueue *queue = copyQueue(_scene, QU_SC22_FROMSTOOL);
	queue->addCommandToEnd(messageCommand("MSG_SC22_CLICK"));
	queue->setIntState(2);
	if (!_scene->runQueueObject(queue, nullptr, 2)) {
		// CLogger::WriteLog(1, ...)
		warning("sc22::OnMouseDown: m_scene->RunQueue() returned false!");
	}
}

// CSc22Controller::OnClickHandle (1817C8)
void Sc22Controller::onClickHandle(bool fromQueue) {
	MessageQueue *heroQueue = hero()->getMessageQueue();
	if (heroQueue && heroQueue->getCount() && fromQueue) {
		Command *last = heroQueue->getCommandByIndex(heroQueue->getCount() - 1);
		const Common::String msg = last->_args.getValOrDefault("msg", "");
		if (msg == "MSG_SC22_CLICKSTOOL") {
			Scene *inventoryScene = g_ngi->findScene(SC_INV);
			PictureObject *picture = inventoryScene ? inventoryScene->findPictureObjectById(last->getParamInt("inv", 0), 0) : nullptr;
			g_ngi->_inputController->setObject(picture, 0, 0);
		}
		if (msg == "MSG_SC22_CLICKHANDLE" || msg == "MSG_SC22_CLICKSTOOL") {
			if (heroQueue->getCurCommandNum() == (int)heroQueue->getCount() - 2) {
				heroQueue->interrupt(false);
				hero()->setQueue(nullptr);
			}
		}
	}
	if (hero()->getMessageQueue() && canInterruptManQueue() && !_busy) {
		hero()->getMessageQueue()->interrupt(false);
		hero()->stopMovement();
		hero()->setQueue(nullptr);
		if (_interactionQueue)
			_interactionQueue->interrupt(false);
		if (_walkQueue)
			_walkQueue->interrupt(false);
		checkQueues();
	}
	if (hero()->getMessageQueue())
		return;

	CursorController *cursor = g_ngi->_inputController;
	if (cursor->getObjectId() == PIC_INV_STOOL) {
		const Vector2 center = hero()->getCenterF();
		if (fabsf(841.0f - center.x) <= 3.0f && fabsf(449.0f - hero()->getCenterF().y) <= 3.0f &&
				hero()->currStatics()->_staticsId == ST_MAN_RIGHT) {
			setSaving(false);
			g_ngi->_inventory->removeItem("ANI_INV_STOOL", -1);
			if (!_scene->runQueueWithAni(QU_SC22_PUTSTOOL, hero(), 2)) {
				// CLogger::WriteLog(1, ...)
				warning("sc22::OnClickHandle: m_scene->RunQueue() returned false!");
			}
			_busy = true;
			return;
		}
		MessageQueue *queue = mctlStartMove(841, 449, true, ST_MAN_RIGHT, false);
		if (queue) {
			Command *command = messageCommand("MSG_SC22_CLICKSTOOL");
			command->setParamInt("inv", PIC_INV_STOOL);
			queue->addCommandToEnd(command);
			queue->setIntState(2);
		}
		return;
	}
	if (cursor->getObjectId() == PIC_INV_BOX) {
		AniObject *stool = _scene->findAniObjectById(ANI_TABURETTE, 0);
		if (stool && (stool->_flags & 4))
			return;
		const Vector2 center = hero()->getCenterF();
		if (fabsf(841.0f - center.x) <= 3.0f && fabsf(449.0f - hero()->getCenterF().y) <= 3.0f &&
				hero()->currStatics()->_staticsId == ST_MAN_UP) {
			_scene->runQueueWithAni(QU_SC22_TRYBOX, hero(), 2);
			cursor->setObject(nullptr, 0, 0);
			return;
		}
		MessageQueue *queue = mctlStartMove(841, 449, true, ST_MAN_UP, false);
		if (!queue)
			return;
		Command *command = messageCommand("MSG_SC22_CLICKSTOOL");
		command->setParamInt("inv", PIC_INV_BOX);
		queue->addCommandToEnd(command);
		return;
	}
	if (cursor->getObjectId() != 0)
		return;
	if (_onStool) {
		if (hero()->currMovement())
			return;
		if (!_scene->runQueueWithAni(QU_SC22_HANDLEDOWN, hero(), 2)) {
			// CLogger::WriteLog(1, ...)
			warning("sc22::OnClickHandle: m_scene->RunQueue() returned false!");
		}
		_busy = true;
		return;
	}
	if (_stool && (_stool->_flags & 4)) {
		const Vector2 center = hero()->getCenterF();
		if (fabsf(841.0f - center.x) > 15.0f || fabsf(449.0f - hero()->getCenterF().y) > 15.0f ||
				hero()->currStatics()->_staticsId != ST_MAN_RIGHT) {
			MessageQueue *queue = mctlStartMove(841, 449, true, ST_MAN_RIGHT, false);
			if (!queue)
				return;
			queue->addCommandToEnd(messageCommand("MSG_SC22_CLICKHANDLE"));
			return;
		}
		if (!_scene->runQueueWithAni(QU_SC22_TOSTOOL, hero(), 2)) {
			// CLogger::WriteLog(1, ...)
			warning("sc22::OnClickHandle: m_scene->RunQueue() returned false!");
		}
		_busy = true;
		return;
	}
	const Vector2 center = hero()->getCenterF();
	if (fabsf(1010.0f - center.x) > 15.0f || fabsf(443.0f - hero()->getCenterF().y) > 15.0f ||
			hero()->currStatics()->_staticsId != ST_MAN_UP) {
		MessageQueue *queue = mctlStartMove(1010, 443, true, ST_MAN_UP, false);
		if (!queue)
			return;
		queue->addCommandToEnd(messageCommand("MSG_SC22_CLICKHANDLE"));
		return;
	}
	if (!_scene->runQueueWithAni(QU_SC22_TRYHANDLE, hero(), 2)) {
		// CLogger::WriteLog(1, ...)
		warning("sc22::OnClickHandle: m_scene->RunQueue() returned false!");
	}
}

// CSc22Controller::OnShow (181FD0)
void Sc22Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		HitregionObject *region = _scene->findAniObjectById(ANI_HANDLE_L, 0)->_hitregion;
		if (region)
			region->_bottom = 30.0f;
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
			g_ngi->_taskManager->activateTask("REPAIR_DEVICE_SC22");
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_sack = _scene->findAniObjectById(ANI_MESHOK, 0);
	_giraffe = _scene->findAniObjectById(ANI_GIRAFFE_MIDDLE, 0);
	_stool = _scene->findAniObjectById(ANI_TABURETTE, 0);
	_scene->findAniObjectById(ANI_HANDLE_L, 0)->_flags |= 4;
	_busy = false;
	_onStool = false;
	_craneEnabled = true;
	if (isState(sO_Bag_22, sO_NotFallen)) {
		_handleCount = 0;
	} else if (isState(sO_Bag_22, sO_FallenOnce)) {
		_handleCount = 1;
	} else if (isState(sO_Bag_22, sO_FallenTwice)) {
		_handleCount = 2;
	} else if (isState(sO_GrandmaAndStool, sO_WereInterrupted)) {
		_scene->_x = 450;
		_scene->runQueueWithAni(QU_SC22_FALLSACK_GMA, hero(), 2);
	} else {
		_sack->_flags &= ~4;
		_stool->_flags &= ~4;
		_handleCount = 2;
		_craneEnabled = false;
	}
	_giraffe->moveToStaticChain(isState(sO_LowerPipe_21, sO_IsOpened) ? ST_GRFM_AFTER : ST_GRFM_NORM);
	if (isState(sO_LowerPipe_21, sO_IsOpened)) {
		_scene->_behaviorController->enableAllMusic();
		_musicPlaying = false;
	} else if (isState(sO_CoinSlot_22, sO_IsFull)) {
		_scene->_behaviorController->disableAllMusic();
		if (isSoundPlayed(SND_MUS_SC04_LOOP))
			attenuateSound(SND_MUS_SC04_LOOP, (float)g_ngi->getMusicSetting() * 0.5f, 50.0f);
		else
			g_ngi->playSound(SND_MUS_SC04_START, 0, 0, (float)g_ngi->getMusicSetting() * 0.5f, 50.0f);
		_musicPlaying = true;
	} else {
		_scene->_behaviorController->enableAllMusic();
		_musicPlaying = false;
	}
	enableSound(SND_MUS_19, isState(sO_LowerHatch_23, sO_Opened));
	if (_craneEnabled) {
		_scene->_behaviorController->getAniQueue(_sack->getKey(), QU_MSH_CRANEOUT)->setEnabled(true);
		_scene->_behaviorController->getAniQueue(_sack->getKey(), QU_MSH_MOVE)->setEnabled(false);
	} else {
		_scene->_behaviorController->getAniQueue(_sack->getKey(), QU_MSH_CRANEOUT)->setEnabled(false);
		_scene->_behaviorController->getAniQueue(_sack->getKey(), QU_MSH_MOVE)->setEnabled(true);
	}
}

// CSc22Controller::OnHide (182498)
void Sc22Controller::onHide() {
	FPController::onHide();
	if (!controllerRunsSceneLogic())
		return;
	setSaving(true);
}

// CSc22Controller::GetCursorType (1824B0)
int Sc22Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	CursorController *cursor = g_ngi->_inputController;
	if (!cursor->isObjectHit(ANI_HANDLE_L))
		return FPController::getCursorType(x, y);
	if (!cursor->getObject())
		return 1;
	if (_onStool)
		return FPController::getCursorType(x, y);
	if (cursor->getObjectId() != PIC_INV_STOOL && cursor->getObjectId() != PIC_INV_BOX)
		return FPController::getCursorType(x, y);
	return 102;
}

// CSc22Controller::OnUpdate (182518)
void Sc22Controller::onUpdate(uint32 elapsed) {
	SoundManager &sounds = g_ngi->_soundManager;
	if (_musicPlaying) {
		if (!sounds.isPlayed(SND_MUS_SC04_START, 0) && !sounds.isPlayed(SND_MUS_SC04_LOOP, 0) &&
				!sounds.isPlayed(SND_MUS_SC04_STOP1, 0) && !sounds.isPlayed(SND_MUS_SC04_STOP2, 0)) {
			if (_hammerKicked) {
				_musicPlaying = false;
				_hammerKicked = false;
				sounds.play(SND_MUS_SC04_STOP2, 0, (float)g_ngi->getMusicSetting() * 0.5f, 50.0f, 0);
			} else {
				sounds.play(SND_MUS_SC04_LOOP, 0, (float)g_ngi->getMusicSetting() * 0.5f, 50.0f, 0);
			}
		}
	} else if (!sounds.isPlayed(SND_MUS_SC04_STOP2, 0) && !sounds.isPlayed(SND_MUS_SC04_LOOP, 0)) {
		_scene->_behaviorController->enableAllMusic();
	}
	FPController::onUpdate(elapsed);
}

// CSc22Controller::OnMouseLKeyDown (18261C)
bool Sc22Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	return FPController::onMouseLKeyDown(id, x, y);
}

// CSc22Controller::OnMouseLKeyUp (182624)
bool Sc22Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);
	const bool handled = FPController::onMouseLKeyUp(id, x, y);
	if (!handled) {
		GameObject *hit = g_ngi->_inputController->getInteractHitObject();
		if (hit && hit->_id == ANI_HANDLE_L) {
			onClickHandle(false);
			return true;
		}
		if (_onStool && hero()->currStatics()->_staticsId == ST_MAN_RIGHT && !hero()->currMovement())
			onMouseDown();
	}
	return handled;
}

// CSc22Controller::OnMessage (182688)
void Sc22Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC22_CLICKSTOOL" || message == "MSG_SC22_CLICKHANDLE") {
		onClickHandle(true);
	} else if (message == "MSG_SC22_HANDLEDOWN") {
		onHandleDown();
	} else if (message == "MSG_SHOW_INV_STOOL") {
		g_ngi->_inventory->getItemByName("ANI_INV_STOOL")->setState(0);
	} else if (message == "MSG_SC22_ONSTOOL") {
		_onStool = true;
		_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 0);
	} else if (message == "MSG_SC22_FROMSTOOL") {
		_onStool = false;
		_busy = false;
		_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 1);
	} else if (message == "MSG_SC22_SHOWSTOOL") {
		doShowStool();
	} else if (message == "MSG_SC22_HIDESTOOL") {
		doHideStool();
	} else if (message == "MSG_SC22_CHECKGMABOOT") {
		// nothing, the base class does not see it
	} else if (message == "MSG_SC22_CRANEOUT_GMA") {
		_scene->runQueue(QU_MSH_CRANEOUT_GMA, 2);
	} else if (message == "MSG_SC21_UPDATEASS") {
		g_ngi->findScene(SC_21)->message(message, param, queue);
	} else if (message == "MSG_SC22_PLAY_MUSIC") {
		_scene->_behaviorController->disableAllMusic();
		g_ngi->playSound(SND_MUS_SC04_START, 0, 0, (float)g_ngi->getMusicSetting() * 0.5f, 50.0f);
		_musicPlaying = true;
	} else if (message == "MSG_SC22_OPEN_LUK") {
		enableSound(SND_MUS_19, true);
	} else if (message == "MSG_HMRKICK_METAL") {
		_hammerKicked = true;
		g_ngi->stopAllSoundInstances(SND_MUS_SC04_START);
		g_ngi->stopAllSoundInstances(SND_MUS_SC04_LOOP);
	} else if (message == "MSG_MUSIC_VOL_CHANGED") {
		const int sounds[] = { SND_MUS_SC04_START, SND_MUS_SC04_LOOP, SND_MUS_SC04_STOP2 };
		for (uint i = 0; i < ARRAYSIZE(sounds); i++) {
			if (isSoundPlayed(sounds[i]))
				attenuateSound(sounds[i], (float)g_ngi->getMusicSetting() * 0.5f, 50.0f);
		}
	} else if (message == "MSG_DISABLESAVES") {
		setSaving(false);
	} else if (message == "MSG_ENABLESAVES") {
		setSaving(true);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc22Controller::UpdateScroll (182A24)
void Sc22Controller::updateScroll() {
	if (_follow)
		FPController::updateScroll();
}

} // End of namespace NGI

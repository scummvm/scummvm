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
#include "ngi/xmlwriter.h"
#include "ngi/objects.h"
#include "ngi/xmlnode.h"
#include "ngi/pathmanager.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc32controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc32Controller::CSc32Controller (1906C4)
Sc32Controller::Sc32Controller(int sceneId) : FPController(sceneId) {
}

// CSc32Controller::~CSc32Controller (19044C): the highlight goes with it
Sc32Controller::~Sc32Controller() {
}

// CSc32Controller::CleanXml (1903E8); SetXmlData, GetXmlData and GetSavePath are not ported
void Sc32Controller::cleanXml() {
	_sitting = false;
	_onLadder = false;
	_cactusCounter = -1;
	_cactusStarted = false;
	_timer = 0;
}

// CSc32Controller::CanSwipeMan (1906A0)
bool Sc32Controller::canSwipeMan(float x, float y) {
	if (_cactusCounter != -1)
		return false;
	if (_sitting)
		return !_cactusStarted;
	return true;
}

// CSc32Controller::IsCactusEnabled (190708)
bool Sc32Controller::isCactusEnabled() const {
	if (_cactusStarted)
		return false;
	return !_cactus->currMovement() && _cactus->currStatics()->_staticsId == ST_CTS_EMPTY && _cactusCounter <= 0x801;
}

// CSc32Controller::OnSpin (190750): the spin repeats while the cactus is not grown
void Sc32Controller::onSpin(MessageQueue *queue) {
	if (!queue || queue->getCount() == 0)
		return;
	if (queue->getCount() > 6) {
		while (queue->getCount() > 6)
			queue->removeCommand(queue->getCurCommandNum() + 1, true);
	}
	Command *next = queue->getCommandByIndex(queue->getCurCommandNum() + 1);
	const bool growing = _cactus->currMovement() ? _cactus->currMovement()->_id == MV_CTS_DEFAULT : _cactus->currStatics()->_staticsId == ST_CTS_GROWUP;
	if (_cactus->currMovement() && !growing)
		return;
	if (growing) {
		for (int i = 0; i < 12; i++)
			queue->addCommand(queue->getCurCommandNum() + 1, new Command(next));
		_cactus->setStatic(ST_CTS_GROWUP, false);
		_scene->runQueue(QU_CTS_BACK, 2);
		_cactusStarted = false;
		g_ngi->_taskManager->deactivateTask("USE_DEVICE_SC32");
		if (g_ngi->_inventory->getItemByName("ANI_INV_MUGFULL")->_counter != 0)
			g_ngi->_taskManager->activateTask("USE_CACTUS_SC32");
		else
			g_ngi->_taskManager->activateTask("GET_MUG_FULL_SC33");
	} else if (_cactus->currStatics()->_staticsId == ST_CTS_EMPTY && _cactusCounter < 0) {
		for (int i = 0; i < 2; i++)
			queue->addCommand(queue->getCurCommandNum() + 1, new Command(next));
		_scene->runQueue(QU_KDK_DRIZZLE, 4);
	}
}

// CSc32Controller::OnPrepareCactus (190914)
void Sc32Controller::onPrepareCactus() {
	g_ngi->_help->disableHelpWithId(PIC_HELP_8_01);
	_cactusCounter = 0;
	_cactusStarted = false;
}

// CSc32Controller::TryKubik (190934)
void Sc32Controller::tryKubik() {
	if (isState(sO_Cube, sO_In_33)) {
		random31();
		_scene->runQueue(QU_KBK32_GO, 3);
	}
}

// CSc32Controller::OnPushButton (1909AC)
void Sc32Controller::onPushButton() {
	if (isState(sO_ClockHandle, sO_In_32_Sticks)) {
		AniObject *handle = _scene->findAniObjectById(ANI_INV_HANDLE, 1);
		if (handle)
			handle->setStatic(ST_HDL_PLUGGED, false);
		_scene->runQueue(QU_SC32_FALLHANDLE, 2);
		_button->setStatic(ST_BTN32_OFF, false);
	}
}

// CSc32Controller::OnTrySit (190A54): the sit down command follows only if the cactus is free
void Sc32Controller::onTrySit(MessageQueue *queue) {
	if (!queue || queue->getCount() == 0)
		return;
	Command *next = queue->getCommandByIndex(queue->getCurCommandNum() + 1);
	if (isCactusEnabled()) {
		next->_cmd = kCmdStartMovement;
		_sitting = true;
		_scene->_motionController->deactivate();
		getGameLoaderInteractionController()->disable();
	} else {
		next->_cmd = kCmdNone;
	}
}

// CSc32Controller::OnCloseUpsell (190AA0)
void Sc32Controller::onCloseUpsell() {
	if (_cactus->currMovement())
		_cactus->stopMovement();
	_cactus->moveToStaticChain(ST_CTS_EMPTY);
	if (g_ngi->_inventory->getItemByName("ANI_INV_MUGFULL")->_counter == 0 && g_ngi->_inventory->getItemByName("ANI_INV_MUG")->_counter > 0) {
		g_ngi->_inventory->removeItem("ANI_INV_MUG", -1);
		g_ngi->_inventory->addItem("ANI_INV_MUGFULL", 1);
	}
	hero()->setStatic(ST_MAN_RIGHT, true);
	hero()->setCenterF(645.0f, 466.0f);
	_sitting = false;
	_cactusCounter = -1;
	_cactusStarted = false;
	getGameLoaderInteractionController()->enable();
}

// CSc32Controller::DoShowHandle (190BF8)
void Sc32Controller::doShowHandle() {
	if (!_scene->runQueue(QU_SC32_SHOWHANDLE, 4))
		warning("sc32::DoShowHandle: m_scene->RunQueue() returned false!");
	_button->setStatic(ST_BTN32_ON, false);
}

// CSc32Controller::DoStartCactus (190C68)
void Sc32Controller::doStartCactus() {
	if (hero()->currStatics()->_staticsId != ST_MAN32_SIT || !_sitting) {
		g_ngi->_taskManager->activateTask("USE_DEVICE_SC32");
		if (!_scene->runQueue(QU_CTS_GROW, 2))
			warning("sc32::DoStartCactus: m_scene->RunQueue() returned false!");
	} else {
		g_ngi->_taskManager->deactivateTask("USE_CACTUS_SC32");
		if (!_scene->runQueue(QU_CTS_GROWMAN, 2))
			warning("sc32::DoStartCactus: m_scene->RunQueue() returned false!");
	}
	unlockCatalogItem("ANI_CACTUS");
	_cactusCounter = -1;
	_cactusStarted = true;
}

// CSc32Controller::OnTryStandup (190DB0)
bool Sc32Controller::onTryStandup() {
	if ((uint)_cactusCounter > 0x802 && !hero()->currMovement()) {
		MessageQueue *queue = new MessageQueue(_scene, true, 1);
		queue->addCommandToEnd(movementCommand(hero()->_id, MV_MAN32_STANDUP, hero()->_copyId));
		if (_scene->runQueueObject(queue, hero(), 2)) {
			_scene->_motionController->activate();
			getGameLoaderInteractionController()->enable();
			_sitting = false;
			return true;
		}
		warning("sc32::OnTryStandup: m_scene->RunQueue() returned false!");
	}
	return false;
}

// CSc32Controller::TryLeaveLadder (190EB0)
void Sc32Controller::tryLeaveLadder(float x, float y, VisibleObject *hit) {
	MessageQueue *queue = copyQueue(_scene, QU_SC32_FROMLADDER);
	queue->setIntState(2);
	if (hit && hit->_id != PIC_SC32_LADDER)
		queue->addCommandToEnd(createMouseCommand(_scene, x, y, g_ngi->_inputController->getObjectId()));
	hero()->setStatic(ST_MAN_STANDLADDER, false);
	_scene->runQueueObject(queue, hero(), 4);
	_onLadder = false;
}

// CSc32Controller::OnSceneInit (190F4C)
void Sc32Controller::onSceneInit() {
	FPController::onSceneInit();
	_highlight.reset(new Highlight(_scene, PIC_KADKA_SEL));
}

// CSc32Controller::OnShow (190F78)
void Sc32Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
		if (_scene->_currentEntranceId != 0)
			g_ngi->_exitManager->setExitAngle(PIC_SC32_LADDER, 0.0f);
		g_ngi->_help->setChapter(9);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	if (_sitting || _cactusStarted) {
		hero()->setStatic(ST_MAN_RIGHT, true);
		hero()->setCenterF(645.0f, 466.0f);
	}
	_sitting = false;
	_cactusCounter = -1;
	_cactusStarted = false;
	_cactus = _scene->findAniObjectById(ANI_CACTUS, 0);
	_orange = _scene->findAniObjectById(ANI_TESTO_ORANGE, 0);
	_blue = _scene->findAniObjectById(ANI_TESTO_BLUE, 0);
	_green = _scene->findAniObjectById(ANI_TESTO_GREEN, 0);
	_button = _scene->findAniObjectById(ANI_BUTTON_32, 0);
	_orange->startMovement(MV_TSTO_FLOW, 0, -1);
	_orange->setCurFrame(15, true, false);
	_green->startMovement(MV_TSTG_FLOW, 0, -1);
	_green->setCurFrame(26, true, false);
	AniObject *handle = _scene->findAniObjectById(ANI_INV_HANDLE, 1);
	if (isState(sO_ClockHandle, sO_In_32_Lies)) {
		if (handle)
			handle->setStatic(ST_HDL_LAID, false);
	} else if (isState(sO_ClockHandle, sO_In_32_Sticks)) {
		if (handle)
			handle->setStatic(ST_HDL_PLUGGED, false);
		_button->setStatic(ST_BTN32_ON, false);
	}
	if (isState(sO_Cube, sO_In_32))
		_scene->runQueue(copyQueue(_scene, QU_KBK32_START), 3);
	if (isState(sO_Cactus, sO_NotGrown))
		_cactus->moveToStaticChain(ST_CTS_EMPTY);
	g_ngi->lift().enableButton(sO_Level9, 23094);
	g_ngi->lift().initLift(_scene, hero(), QU_SC32_ENTERLIFT, QU_SC32_EXITLIFT);
	if (g_ngi->lift().isButtonEnabled(sO_Level6)) {
		_scene->_behaviorController->disableAllMusic();
		enableSound(SND_MUS_19, true);
	}
}

// CSc32Controller::GetCursorType (191368): the lift buttons come first
int Sc32Controller::getCursorType(float x, float y) {
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	CursorController *cursor = g_ngi->_inputController;
	if (cursor->isObjectHit(PIC_SC32_LADDER))
		return _onLadder ? 2 : 4;
	if (cursor->isObjectHit(ANI_KADKA) && !cursor->getObjectId()) {
		const int movementId = hero()->_lastMovementId;
		if (_cactusCounter < 0 && !_cactusStarted && movementId != MV_MAN32_POUR && movementId != MV_MAN32_SPIN)
			return 1;
		if (_cactusStarted) {
			if (_cactusCounter <= 0)
				return 119;
		} else if ((uint)(_cactusCounter - 1) <= 0x801) {
			return 118;
		}
		if (movementId == MV_MAN32_POUR || movementId == MV_MAN32_SPIN)
			return 119;
	}
	VisibleObject *hit = cursor->getInteractHitObject();
	if (hit && (uint16)hit->_id == ANI_INV_HANDLE)
		return 1;
	return FPController::getCursorType(x, y);
}

// CSc32Controller::OnUpdate (19144C)
void Sc32Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	_timer += elapsed;
	if (_timer > 36900)
		tryKubik();
	if (_cactusCounter <= 3280) {
		if ((uint)_cactusCounter <= 0xCCF)
			_cactusCounter += elapsed;
	} else {
		doStartCactus();
	}
	_highlight->update(elapsed, !_cactusStarted && (uint)(_cactusCounter - 1) <= 0x801);
}

// CSc32Controller::OnMouseLKeyDown (1914BC)
bool Sc32Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (FPController::onMouseLKeyDown(id, x, y))
		return true;
	return g_ngi->lift().onButtonDown(x, y);
}

// CSc32Controller::OnMouseLKeyUp (1914D8): the base first, the lift last
bool Sc32Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (FPController::onMouseLKeyUp(id, x, y))
		return true;
	if (controllerRunsSceneLogic()) {
		bool result = false;
		VisibleObject *hit = g_ngi->_inputController->getInteractHitObject();
		if (_onLadder && !hero()->currMovement() && !hero()->_queue)
			tryLeaveLadder(x, y, hit);
		if (_sitting && !hero()->currMovement() && !_cactusStarted)
			result = onTryStandup();
		if (_cactusStarted && !_sitting && hit) {
			if (hit->_id == ANI_LIFTBUTTON) {
				if (MessageQueue *queue = _scene->findMessageQueue(QU_CTS_GROW))
					queue->stop(false);
				result = g_ngi->lift().onButtonUp(x, y);
			} else if (hit->_id == PIC_SC32_RTRUBA) {
				if (MessageQueue *queue = _scene->findMessageQueue(QU_CTS_GROW))
					queue->stop(false);
			}
		}
		if (result)
			return true;
	}
	return g_ngi->lift().onButtonUp(x, y);
}

// CSc32Controller::OnMessage (1915CC)
void Sc32Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC32_TRYSIT") {
		onTrySit(queue);
	} else if (message == "MSG_SC6_INSTHANDLE") {
		doShowHandle();
	} else if (message == "MSG_SC32_SPIN") {
		onSpin(queue);
	} else if (message == "MSG_SC32_STARTCACTUS") {
		onPrepareCactus();
	} else if (message == "MSG_SC6_BTNPUSH") {
		onPushButton();
	} else if (message == "MSG_TOLADDER") {
		_onLadder = true;
		_scene->_motionController->deactivate();
		getGameLoaderInteractionController()->disable();
	} else if (message == "MSG_FROMLADDER") {
		_scene->_motionController->activate();
		getGameLoaderInteractionController()->enable();
	} else if (message == "MSG_SC33_TRYKUBIK") {
		tryKubik();
	} else if (message == "MSG_SC32_TRUBATOFRONT") {
		_scene->findPictureObjectById(PIC_SC32_RTRUBA, 0)->_z = 0;
	} else if (message == "MSG_SC32_TRUBATOBACK") {
		_scene->findPictureObjectById(PIC_SC32_RTRUBA, 0)->_z = 20;
	} else if (message == "MSG_SC32_CACTUS_STOPED") {
		_cactusStarted = false;
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc32Controller::UpdateScroll (19176C)
void Sc32Controller::updateScroll() {
	if (_follow)
		FPController::updateScroll();
}

// CSc32Controller::GetSavePath (19049C)
Common::String Sc32Controller::getSavePath(bool temp) {
	const Common::String scene = g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(_scene->_sceneId));
	return PathManager::savePath(temp) + "/" + scene + "_controller.sav";
}

// CSc32Controller::GetXmlData (1905DC)
void Sc32Controller::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "SC32_CONTROLLER");
	xmlSerializeInt(text, "sitting", _sitting ? 1 : 0);
	xmlSerializeInt(text, "CactusStarted", _cactusStarted ? 1 : 0);
	xmlSerializeInt(text, "OnLadder", _onLadder ? 1 : 0);
	xmlCloseNodeWithAttr(text);
}

// CSc32Controller::SetXmlData (190404)
void Sc32Controller::setXmlData(const XmlNode &node) {
	_sitting = node.attrBool("sitting", false);
	_cactusStarted = node.attrBool("CactusStarted", false);
	_onLadder = node.attrBool("OnLadder", false);
}

} // End of namespace NGI

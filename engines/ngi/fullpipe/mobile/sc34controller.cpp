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
#include "ngi/xmlnode.h"
#include "ngi/pathmanager.h"
#include "ngi/objects.h"
#include "ngi/anihandler.h"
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
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc34controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/statemanager.h"

namespace NGI {

// CSc34Controller::CSc34Controller (192798)
Sc34Controller::Sc34Controller(int sceneId) : FPController(sceneId), _flyPack(new FlyPack()) {
}

// CSc34Controller::~CSc34Controller (192594): the fly pack goes with it
Sc34Controller::~Sc34Controller() {
}

// CSc34Controller::CleanXml (19254E)
void Sc34Controller::cleanXml() {
	_climbed = false;
	_onBoard = false;
	_onCactus = false;
}

// CSc34Controller::CanSwipeMan (19255E)
bool Sc34Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);
	if (_onCactus)
		return false;
	return !_onBoard;
}

// CSc34Controller::DoShowBox (192808)
void Sc34Controller::doShowBox() {
	_stool->moveToStaticChain(ST_STL34_BOX2);
	AniObject *stool = _scene->findAniObjectById(ANI_STOOL_34, 0);
	stool->setOldAniPos(919, 410, stool->_z);
}

// CSc34Controller::DoHideStool (192844)
void Sc34Controller::doHideStool() {
	_stool->_flags &= ~4;
}

// CSc34Controller::OnShowVent (192854)
void Sc34Controller::onShowVent() {
	if (_vent->currStatics()->_id == ST_VNT34_UP2)
		_vent->setStatic(ST_VNT34_RIGHT3, false);
	else if (_vent->currStatics()->_id == ST_VNT34_RIGHT3)
		_vent->setStatic(ST_VNT34_UP2, false);
	_vent->_flags |= 4;
}

// CSc34Controller::StartFly (192898)
void Sc34Controller::startFly() {
	_flyPack->addFly(_scene, 1072, -50, 100, 6);
	GutlFly &fly = _flyPack->_flies.back();
	fly.countdown = 1;
	fly.exitX = 1072;
	fly.exitY = -50;
	_flyTimer = scaledRandom(41500) + 41500;
}

// CSc34Controller::CheckBoard (192908)
void Sc34Controller::checkBoard() {
	if (isState(sO_Grandma, sO_AtPipeWithStool)) {
		if (isState(sO_Hatch_34, sO_Closed))
			g_ngi->setState(sO_Board_34, sO_ClosedWithBoot);
		else
			g_ngi->setState(sO_Board_34, sO_OpenedWithBoot);
	} else if (!isState(sO_Grandma, sO_OnStool)) {
		g_ngi->setState(sO_Board_34, sO_Passive);
	} else if (isState(sO_Hatch_34, sO_Closed)) {
		g_ngi->setState(sO_Board_34, sO_IsClosed);
	} else {
		g_ngi->setState(sO_Board_34, sO_IsOpened);
	}
}

// CSc34Controller::OnCactusMouseDown (192B54): the original drops the mouse command it makes
bool Sc34Controller::onCactusMouseDown(float x, float y) {
	if (hero()->currMovement() || _cactus->currMovement())
		return false;
	if (hero()->getMessageQueue())
		return false;
	MessageQueue *queue = copyQueue(_scene, QU_SC34_FROMCACTUS);
	delete createMouseCommand(_scene, x, y, g_ngi->_inputController->getObjectId());
	_scene->runQueueObject(queue, hero(), 4);
	return true;
}

// CSc34Controller::OnUnclimb (192BD0)
void Sc34Controller::onUnclimb() {
	_scene->_motionController->activate();
	getGameLoaderInteractionController()->_enabled = true;
	_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 1);
	_climbed = false;
	_savedX = g_ngi->_inputController->_hotSceneX;
	_savedY = g_ngi->_inputController->_hotSceneY;
}

// CSc34Controller::OnStandBoard (192C06)
void Sc34Controller::onStandBoard() {
	_scene->_motionController->deactivate();
	getGameLoaderInteractionController()->_enabled = false;
	_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 0);
	_onBoard = true;
}

// CSc34Controller::OnLeaveBoard (192C2E)
void Sc34Controller::onLeaveBoard() {
	_scene->_motionController->activate();
	getGameLoaderInteractionController()->_enabled = true;
	_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 1);
	_onBoard = false;
}

// CSc34Controller::OnClimb (192C56)
void Sc34Controller::onClimb() {
	_scene->_motionController->deactivate();
	getGameLoaderInteractionController()->_enabled = false;
	_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 0);
	_climbed = true;
	g_ngi->_aniHandler->detachAllObjects();
}

// CSc34Controller::DoShowStool (192C88)
void Sc34Controller::doShowStool() {
	if (!_scene->runQueue(QU_SC34_SHOWSTOOL, 4)) {
		// CLogger::WriteLog(1, ...)
		warning("sc34::DoShowStool: m_scene->RunQueue returned false!");
	}
}

// CSc34Controller::OnTestVent (192CE0)
void Sc34Controller::onTestVent() {
	const int movementId = hero()->getLastMovementId();
	if (movementId == MV_MAN34_TURNVENT_R) {
		_hatch->setStatic(ST_LUK34_CLOSED, false);
		if (!_scene->runQueue(QU_LUK34_OPEN, 4)) {
			// CLogger::WriteLog(1, ...)
			warning("sc34::OnTestVent: m_scene->RunQueue returned false!");
		}
		g_ngi->_taskManager->deactivateTask("USE_VENT_SC34");
		g_ngi->_taskManager->activateTask("RECONCILE_GRANDMA_SC20");
	} else if (movementId == MV_MAN34_TURNVENT_L) {
		_hatch->setStatic(ST_LUK34_OPEN, false);
		if (!_scene->runQueue(QU_LUK34_CLOSE, 4)) {
			// CLogger::WriteLog(1, ...)
			warning("sc34::OnTestVent: m_scene->RunQueue returned false!");
		}
		g_ngi->_taskManager->activateTask("USE_VENT_SC34");
	}
}

// CSc34Controller::OnMouseDown (192E2C)
bool Sc34Controller::onMouseDown(float x, float y) {
	if (hero()->currMovement())
		return false;
	const Vector2 center = hero()->getCenterF();
	const float heroX = center.x;
	const float heroY = center.y;
	VisibleObject *under = _scene->findAniObjectAt(x, y);
	MessageQueue *queue;
	if (under && under->_id == ANI_VENT_34) {
		if (fabsf(heroX - 887.0f) > 3.0f || fabsf(heroY - 369.0f) > 3.0f) {
			if (fabsf(heroX - 917.0f) <= 3.0f) {
				if (fabsf(heroY - 285.0f) <= 3.0f) {
					if (_vent->currStatics()->_id == ST_VNT34_UP2)
						hero()->startMovement(MV_MAN34_TURNVENT_R, 0, -1);
					else if (_vent->currStatics()->_id == ST_VNT34_RIGHT3)
						hero()->startMovement(MV_MAN34_TURNVENT_L, 0, -1);
				} else if (fabsf(heroY - 344.0f) <= 3.0f) {
					hero()->startMovement(MV_MAN34_TRY, 0, -1);
				}
			}
		} else {
			hero()->startMovement(MV_MAN34_TRYTABUR, 0, -1, false, false, false, -1);
		}
		return false;
	}
	if (fabsf(heroX - 887.0f) <= 3.0f && fabsf(heroY - 369.0f) <= 3.0f) {
		queue = copyQueue(_scene, QU_SC34_FROMSTOOL);
	} else {
		if (fabsf(heroX - 917.0f) > 3.0f)
			return false;
		if (fabsf(heroY - 285.0f) <= 3.0f) {
			queue = copyQueue(_scene, QU_SC34_FROMBOX);
			queue->addCommandToEnd(createMouseCommand(_scene, x, y, g_ngi->_inputController->getObjectId()));
			_scene->runQueueObject(queue, hero(), 2);
			checkBoard();
			return true;
		}
		if (heroY - 344.0f > 3.0f)
			return false;
		queue = copyQueue(_scene, QU_SC34_FROMBOX_FLOOR);
	}
	queue->addCommandToEnd(createMouseCommand(_scene, x, y, g_ngi->_inputController->getObjectId()));
	_scene->runQueueObject(queue, hero(), 2);
	return true;
}

// CSc34Controller::OnBoardMouseDown (193110)
bool Sc34Controller::onBoardMouseDown(float x, float y) {
	if (hero()->currMovement())
		return false;
	MessageQueue *queue = copyQueue(_scene, QU_SC34_LEAVEBOARD);
	queue->addCommandToEnd(createMouseCommand(_scene, x, y, g_ngi->_inputController->getObjectId()));
	_scene->runQueueObject(queue, hero(), 2);
	return true;
}

// CSc34Controller::OnShow (193180)
void Sc34Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_help->setChapter(10);
		g_ngi->_chapterManager->setActiveChapter(10);
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId)) {
			g_ngi->_taskManager->activateTask("USE_VENT_SC34");
			g_ngi->_chapterManager->showChapterDialog("CHAPTER_10", true);
		}
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_cactus = _scene->findAniObjectById(ANI_CACTUS_34, 0);
	_vent = _scene->findAniObjectById(ANI_VENT_34, 0);
	_hatch = _scene->findAniObjectById(ANI_LUK_34, 0);
	_boot = _scene->findAniObjectById(ANI_BOOT_34, 0);
	_stool = _scene->findAniObjectById(ANI_STOOL_34, 0);
	if (g_ngi->_inventory->getItemByName("ANI_INV_BOOT")->_counter > 0)
		_scene->findAniObjectById(ANI_BOOT_34, 0)->_flags &= ~4;
	if (isState(sO_Cactus, sO_Grew)) {
		_cactus->setStatic(ST_CTS34_GROWNEMPTY2, false);
		_cactus->_flags |= 4;
	} else {
		_cactus->_flags &= ~4;
		hero()->_flags &= ~4;
	}
	AniObject *board = _scene->findAniObjectById(ANI_BOARD_34, 0);
	if (board) {
		board->moveToStaticChain(ST_BRD34_RIGHT);
		board->_flags |= 4;
	}
	if (isState(sO_Grandma, sO_Walking))
		g_ngi->setState(sO_Grandma, sO_OnStool);
	if (isState(sO_Grandma, sO_AtPipeWithStool) && board)
		board->moveToStaticChain(ST_BRD34_RIGHT);
	checkBoard();
	_onBoard = false;
	_onCactus = false;
	_flyTimer = scaledRandom(41500) + 41500;
	_flyPack->init(g_ngi->_stateManager->getRootData("SC_34"), _scene);
	g_ngi->lift().enableButton(sO_Level7, projectId("ST_LBN_7N"));
	g_ngi->lift().initLift(_scene, hero(), QU_SC34_ENTERLIFT, QU_SC34_EXITLIFT);
	_scene->_behaviorController->getAniQueue(_cactus->getKey(), QU_CTS34_FALLEFT)->setEnabled(false);
	_scene->_behaviorController->getAniQueue(_cactus->getKey(), QU_CTS34_FALLRIGHT)->setEnabled(false);
	_savedX = 0.0f;
	_savedY = 0.0f;
}

// CSc34Controller::OnHide (193568)
void Sc34Controller::onHide() {
	if (controllerRunsSceneLogic())
		_flyPack->deleteAllFlies();
	FPController::onHide();
}

// CSc34Controller::GetCursorType (193580)
int Sc34Controller::getCursorType(float x, float y) {
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	CursorController *cursor = g_ngi->_inputController;
	if (cursor->isObjectHit(ANI_STOOL_34) && g_ngi->_inventory->getItem(ANI_INV_BOX))
		return 102;
	if (cursor->isObjectHit(ANI_STOOL_34) && cursor->getObjectId() == PIC_INV_BOX)
		return 102;
	if (cursor->isObjectHit(ANI_BOX_34) && g_ngi->_inventory->getItem(ANI_INV_STOOL))
		return 102;
	return FPController::getCursorType(x, y);
}

// CSc34Controller::OnUpdate (193620)
void Sc34Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	const int timer = _flyTimer;
	_flyTimer = timer - (int)elapsed;
	if (_flyTimer < 0)
		startFly();
	_flyPack->onUpdate(elapsed);
}

// CSc34Controller::OnMouseLKeyDown (193648)
bool Sc34Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (FPController::onMouseLKeyDown(id, x, y))
		return true;
	return g_ngi->lift().onButtonDown(x, y);
}

// CSc34Controller::OnMouseLKeyUp (193664)
bool Sc34Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (FPController::onMouseLKeyUp(id, x, y))
		return true;
	if (controllerRunsSceneLogic()) {
		bool handled;
		if (_climbed) {
			handled = onMouseDown(x, y);
		} else if (_onBoard) {
			handled = onBoardMouseDown(x, y);
		} else if (_onCactus) {
			handled = onCactusMouseDown(x, y);
		} else {
			handled = false;
		}
		if (handled)
			return true;
	}
	return g_ngi->lift().onButtonUp(x, y);
}

// CSc34Controller::OnMessage (1936D0)
void Sc34Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC34_CLIMB") {
		onClimb();
	} else if (message == "MSG_SC34_UNCLIMB") {
		onUnclimb();
	} else if (message == "MSG_SC22_SHOWSTOOL") {
		doShowStool();
	} else if (message == "MSG_SC22_HIDESTOOL") {
		doHideStool();
	} else if (message == "MSG_SC34_SHOWBOX") {
		doShowBox();
	} else if (message == "MSG_SC34_SHOWVENT") {
		onShowVent();
	} else if (message == "MSG_SC34_TESTVENT") {
		onTestVent();
	} else if (message == "MSG_SC34_RETRYVENT") {
		if (!hero()->currMovement()) {
			const int objectId = g_ngi->_inputController->getObjectId();
			if (objectId != 0)
				onItemFromCursor(g_ngi->_inventory->getItem(objectId)->_id);
			g_ngi->_inputController->setObject(nullptr, 0, 0);
			hero()->setStatic(ST_MAN_RIGHT, false);
			_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 1);
			Interact *interaction = getGameLoaderInteractionController()->findInteraction(_scene, _vent->_id, -1);
			interaction->run(_scene);
		}
	} else if (message == "MSG_SC34_ONBOARD") {
		onStandBoard();
	} else if (message == "MSG_SC34_LEAVEBOARD") {
		onLeaveBoard();
	} else if (message == "MSG_SC34_ONCACTUS") {
		_onCactus = true;
		_scene->_motionController->deactivate();
		getGameLoaderInteractionController()->_enabled = false;
		_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 0);
	} else if (message == "MSG_SC34_FROMCACTUS") {
		_onCactus = false;
		_scene->_motionController->activate();
		getGameLoaderInteractionController()->_enabled = true;
		_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 1);
	} else if (message == "MSG_SC4_HIDEBOOT") {
		_boot->_flags &= ~4;
	} else if (message == "MSG_SC34_ONBUMP") {
		_scene->_behaviorController->getAniQueue(_cactus->getKey(), QU_CTS34_FALLEFT)->setEnabled(true);
		_scene->_behaviorController->getAniQueue(_cactus->getKey(), QU_CTS34_FALLRIGHT)->setEnabled(true);
		g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_HEAD_2", 50, "UNDEF");
	} else if (message == "MSG_SC34_ADD_MAN_TO_ANIHADLER") {
		g_ngi->_aniHandler->detachAllObjects();
		g_ngi->_aniHandler->attachObject(hero()->_id);
		FPController::onMouseLKeyUp(0, _savedX, _savedY);
	} else if (message == "MSG_MOVECACTUS") {
		_cactus->setOldAniPos(519, 371, _cactus->_z);
	} else if (message == "MSG_BREAK_GRIT") {
		AniObject *grit;
		int frame;
		if (interactionCommandNum("INT_358") != -1) {
			grit = _scene->findAniObjectById(ANI_GRIT2, 0);
			if (!grit->currMovement()) {
				grit->startMovement(MV_GRIT2_FALL, 0, -1);
				return;
			}
			frame = 9;
		} else {
			if (interactionCommandNum("INT_359") == -1)
				return;
			grit = _scene->findAniObjectById(ANI_GRIT1, 0);
			if (!grit->currMovement()) {
				grit->startMovement(MV_GRIT1_FALL, 0, -1);
				return;
			}
			frame = 7;
		}
		grit->setCurFrame(frame, true);
	} else if (g_ngi->_gameVersion >= 201611 && message == "MSG_SHOW_INV_STOOL") {
		// 1.0.4 1A2B38
		InventoryItem *stool = g_ngi->_inventory->getItem(ANI_INV_STOOL);
		if (stool) // crash guard: the original does not test
			stool->setState(kInvStateNormal);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc34Controller::UpdateScroll (193B50)
void Sc34Controller::updateScroll() {
	if (_follow)
		FPController::updateScroll();
}

// CSc34Controller::GetSavePath (1925E0)
Common::String Sc34Controller::getSavePath(bool temp) {
	const Common::String scene = g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(_scene->_sceneId));
	return PathManager::savePath(temp) + "/" + scene + "_controller.sav";
}

// CSc34Controller::GetXmlData (192720)
void Sc34Controller::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "SC34_CONTROLLER");
	xmlSerializeInt(text, "climbed", _climbed ? 1 : 0);
	xmlCloseNodeWithAttr(text);
}

// CSc34Controller::SetXmlData (192578)
void Sc34Controller::setXmlData(const XmlNode &node) {
	_climbed = node.attrBool("climbed", false);
}

} // End of namespace NGI

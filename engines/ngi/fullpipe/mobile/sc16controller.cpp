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
#include "ngi/input.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc16controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc16Controller::CSc16Controller (17BA4C)
Sc16Controller::Sc16Controller(int sceneId) : FPController(sceneId), _laughSound(SND_16_034) {
}

// CSc16Controller::~CSc16Controller (17B9EC): the highlight goes with it
Sc16Controller::~Sc16Controller() {
}

// CSc16Controller::DoHideWire (17BAA4)
void Sc16Controller::doHideWire() {
	_wire->_flags &= ~4;
}

// CSc16Controller::DoShowWire (17BAB2)
void Sc16Controller::doShowWire() {
	_wire->_flags |= 4;
}

// CSc16Controller::DoHideMug (17BAC0)
void Sc16Controller::doHideMug() {
	_mug->_flags &= ~4;
}

// CSc16Controller::DoShowMug (17BAD0)
void Sc16Controller::doShowMug() {
	_scene->runQueue(QU_SC16_SHOWMUG, 3);
}

// CSc16Controller::DoShowMugFull (17BAE4)
void Sc16Controller::doShowMugFull() {
	_mug->setStatic(ST_MUG_FULL, false);
}

// CSc16Controller::DoHideMan (17BAFA)
void Sc16Controller::doHideMan() {
	hero()->setStatic(ST_MAN_RIGHT, false);
	hero()->_flags &= ~4;
	_mug->_flags &= ~4;
}

// CSc16Controller::DoShowMan (17BB24)
void Sc16Controller::doShowMan() {
	hero()->setStatic(ST_MAN_RIGHT, false);
	hero()->_flags |= 4;
	_mug->_flags |= 4;
}

// CSc16Controller::DoSwitchGirl (17BB50)
void Sc16Controller::doSwitchGirl() {
	AniObject *girl = _scene->findAniObjectById(ANI_GIRL, 0);
	girl->setStatic(ST_GRL_LAUGH, false);
	girl->startMovement(MV_GRL_FALL, 0, -1);
	_girlLaughs = false;
}

// CSc16Controller::MakeLaughSound (17BB9C)
void Sc16Controller::makeLaughSound() {
	switch (_laughSound) {
	case SND_16_035:
		_laughSound = SND_16_037;
		break;
	case SND_16_037:
		_laughSound = SND_16_034;
		break;
	case SND_16_034:
		_laughSound = SND_16_035;
		break;
	default:
		break;
	}
	g_ngi->playSound(_laughSound, 0);
}

// CSc16Controller::DoStartLaugh (17BC10)
void Sc16Controller::doStartLaugh() {
	AniObject *girl = _scene->findAniObjectById(ANI_GIRL, 0);
	girl->setStatic(ST_GRL_STAND, false);
	MessageQueue *queue = copyQueue(_scene, QU_SC16_GIRLLAUGH);
	queue->setObjectCopyAll(girl->_copyId);
	_scene->runQueue(queue, 2);
	g_ngi->_taskManager->deactivateTask("GET_PLACE_BIGWEEL_SC16");
	g_ngi->_taskManager->activateTask("RIDE_BIGWHEEL_SC18");
	_girlLaughs = true;
}

// CSc16Controller::DoFillMug (17BCC8)
void Sc16Controller::doFillMug() {
	MessageQueue *queue = nullptr;
	AniObject *child = nullptr;
	if (!(_mug->_flags & 4)) {
		_jettie->_z = 15;
		if (_boot->_flags & 4) {
			_boot->startMovement(MV_BT16_FILL, 0, -1);
		} else {
			_jettie->startMovement(MV_JTI_FLOWBY, 0, -1);
		}
		if (_boy) {
			queue = copyQueue(_scene, QU_SC16_BOYOUT);
			child = _boy;
		} else if (_girl) {
			queue = copyQueue(_scene, QU_SC16_GIRLOUT);
			child = _girl;
		} else {
			return;
		}
	} else {
		_jettie->_z = 2;
		_jettie->startMovement(MV_JTI_FLOWIN, 0, -1);
		if (hero()->currMovement() && hero()->getLastMovementId() == MV_MAN16_TAKEMUG) {
			hero()->setStatic(ST_MAN_RIGHT, false);
			_mug->_flags |= 4;
			g_ngi->setState(sO_Mug, g_ngi->getStateValue(sO_Mug, sO_AtUncle));
		}
		if (_boy) {
			queue = copyQueue(_scene, QU_SC16_BOYDRINK);
			child = _boy;
		} else if (_girl) {
			queue = copyQueue(_scene, QU_SC16_GIRLDRINK);
			child = _girl;
		} else {
			return;
		}
	}
	queue->setObjectCopyAll(child->_copyId);
	_scene->runQueue(queue, 3);
}

// CSc16Controller::CheckMug (17BF2C): the mug is full, nobody drinks or works the jet
bool Sc16Controller::checkMug() {
	if (!isState(sO_Mug, sO_In_16))
		return false;
	if (!(_mug->_flags & 4))
		return false;
	if ((_jettie->_flags & 4) && _jettie->currMovement())
		return false;
	if (_boy && _boy->currMovement() && _boy->getLastMovementId() == MV_BOY_DRINK)
		return false;
	return (!_girl || !_girl->currMovement() || _girl->getLastMovementId() != MV_GRL_DRINK) && _mug->currStatics()->_id == ST_MUG_FULL;
}

// CSc16Controller::DoMug (17C018)
void Sc16Controller::doMug() {
	if (!checkMug())
		return;
	if (_mug->currStatics()->_id == ST_MUG_FULL) {
		if (_boy) {
			_scene->stopAllQueues();
			_boy->moveToStaticChain(ST_BOY_STAND);
			MessageQueue *queue = copyQueue(_scene, QU_SC16_BOYKICK);
			queue->setObjectCopyAll(_boy->_copyId);
			_scene->runQueueObject(queue, hero(), 2);
		} else {
			_scene->stopAllQueues();
			MessageQueue *queue = copyQueue(_scene, QU_SC16_MANDRINK);
			_scene->runQueueObject(queue, hero(), 2);
			_scene->findAniObjectById(ANI_GIRL, 0)->moveToStaticChain(ST_GRL_STAND);
		}
		_scene->findAniObjectById(ANI_WIRE16, 0)->_flags |= 4;
	} else {
		_scene->runQueueWithAni(QU_SC16_TAKEMUG, hero(), 2);
	}
}

// CSc16Controller::DoTryBearded (17C0FC)
void Sc16Controller::doTryBearded() {
	if (!isState(sO_Bridge, sO_Unfolded))
		return;
	AniObject *bearded = _scene->findAniObjectById(ANI_BEARDED_CMN, 0);
	if (bearded && !bearded->currMovement() && !(bearded->_flags & 4))
		_scene->runQueue(QU_BRD16_STARTBEARDED, 3);
}

// CSc16Controller::OnMugFall (17C190)
void Sc16Controller::onMugFall() {
	if (isState(sO_Mug, sO_In_16))
		_scene->runQueue(QU_SC16_FALLMUG, 3);
}

// CSc16Controller::OnMugClick (17C208): the hero walks to the mug, then takes it
void Sc16Controller::onMugClick() {
	if (!canInterruptManQueue())
		return;
	const Vector2 center = hero()->getCenterF();
	if (fabsf(310.0f - center.x) < 3.0f && fabsf(449.0f - center.y) < 3.0f && !hero()->currMovement() &&
			hero()->currStatics()->_id == ST_MAN_RIGHT) {
		doMug();
		return;
	}
	MessageQueue *queue = mctlStartMove(310, 449, true, ST_MAN_RIGHT, false);
	if (!queue) {
		// Fixes bug in the original: a walk shorter than a step gives no queue, the tap was lost
		const Vector2 now = hero()->getCenterF();
		if (fabsf(310.0f - now.x) < 15.0f && fabsf(449.0f - now.y) < 15.0f && !hero()->currMovement() &&
				hero()->currStatics()->_id == ST_MAN_RIGHT)
			doMug();
		return;
	}
	if (queue->getCount() != 0)
		queue->addCommandToEnd(messageCommand("MSG_SC16_MUGCLICK"));
	else
		doMug();
}

// CSc16Controller::DoNextChild (17C344): the next of the children walks in
void Sc16Controller::doNextChild() {
	if (_boy)
		_children.push_back(_boy);
	else if (_girl)
		_children.push_back(_girl);
	if (_children.empty())
		return;
	AniObject *child = _children[0];
	_children.remove_at(0);
	if (!child)
		return;
	_countChildren = false;
	_girl = nullptr;
	_boy = nullptr;
	const int fullId = (child->_copyId << 16) | child->_id;
	if (fullId == ANI_BOY) {
		MessageQueue *queue = copyQueue(_scene, QU_SC16_GOBOY);
		queue->setObjectCopyAll(child->_copyId);
		_scene->runQueue(queue, 3);
		_boy = child;
	} else if (fullId == ANI_GIRL) {
		if (isState(sO_Girl, sO_IsRiding)) {
			MessageQueue *queue = copyQueue(_scene, QU_SC16_GOGIRL);
			queue->setObjectCopyAll(child->_copyId);
			_scene->runQueue(queue, 3);
			_girl = child;
		}
	} else {
		_countChildren = true;
	}
}

// CSc16Controller::OnSceneInit (17C490)
void Sc16Controller::onSceneInit() {
	FPController::onSceneInit();
	_highlight.reset(new Highlight(_scene, PIC_MUG_SEL));
}

// CSc16Controller::OnShow (17C4BC)
void Sc16Controller::onShow() {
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

	_children.clear();
	_boy = nullptr;
	_girl = nullptr;
	_countChildren = true;
	_childTimer = 0;
	_wire = _scene->findAniObjectById(ANI_WIRE16, 0);
	_mug = _scene->findAniObjectById(ANI_MUG, 0);
	_jettie = _scene->findAniObjectById(ANI_JETTIE, 0);
	_boot = _scene->findAniObjectById(ANI_BOOT_16, 0);
	_girlLaughs = false;
	_laughSound = SND_16_034;
	AniObject *bearded = _scene->findAniObjectById(ANI_BEARDED_CMN, 0);
	bearded->_flags &= ~4;
	if (isState(sO_Bridge, sO_Convoluted)) {
		_childrenMode = true;
		AniObject *boy = _scene->findAniObjectById(ANI_BOY, 0);
		_children.push_back(boy);
		_children.push_back(boy);
		_children.push_back(boy);
		_children.push_back(_scene->findAniObjectById(ANI_GIRL, 0));
		for (int i = 4; i != 0; --i)
			_children.push_back(boy);
	} else {
		g_ngi->setState(sO_Girl, sO_IsRiding);
		_childrenMode = false;
		bearded->setStatic(ST_BRDCMN_EMPTY, false);
	}
	AniObject *girl = _scene->findAniObjectById(ANI_GIRL, 0);
	if (isState(sO_Girl, sO_IsLaughing)) {
		girl->_flags |= 4;
		girl->setStatic(ST_GRL_POPA, false);
		girl->setCenterF(554.0f, 432.0f);
		girl->_z = 20;
	} else {
		girl->stopMovement();
		_scene->findAniObjectById(ANI_GIRL, 0)->_flags &= ~4;
	}
	if (isState(sO_Mug, sO_In_16)) {
		_mug->setStatic(ST_MUG_EMPTY, false);
		_mug->_flags |= 4;
		_mug->setOldAniPos(409, 459, 5);
	}
	_beardedTimer = 0;
}

// CSc16Controller::OnHide (17C858)
void Sc16Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	if (_boy) {
		_boy->stopMovement();
		_boy->_flags &= ~4;
		_boy = nullptr;
	}
	if (_girl) {
		_girl->stopMovement();
		_girl->_flags &= ~4;
		_girl = nullptr;
	}
	_children.clear();
	FPController::onHide();
}

// CSc16Controller::GetCursorType (17C8B4): the tumba takes an item, the full mug can be taken
int Sc16Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->_inputController->isObjectHit(ANI_SC16_TUMBA) && !g_ngi->_inputController->getObject())
		return 1;
	if (g_ngi->_inputController->isObjectHit(ANI_MUG) && _mug->currStatics()->_id == ST_MUG_FULL)
		return 118;
	return FPController::getCursorType(x, y);
}

// CSc16Controller::OnUpdate (17C90C)
void Sc16Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	if (_childrenMode) {
		if (_countChildren) {
			_childTimer += elapsed;
			if (_childTimer > 279) {
				doNextChild();
				_childTimer = 0;
			}
		}
	} else {
		_beardedTimer += elapsed;
		if (_beardedTimer > 19999) {
			_beardedTimer = 0;
			doTryBearded();
		}
	}
	if (_girlLaughs && hero()->currMovement() && hero()->getLastMovementId() == MV_MAN_TURN_RL)
		doSwitchGirl();
	_highlight->update(elapsed, checkMug());
}

// CSc16Controller::OnMessage (17C9A0)
void Sc16Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC16_HIDEWIRE") {
		doHideWire();
	} else if (message == "MSG_SC16_SHOWWIRE") {
		doShowWire();
	} else if (message == "MSG_SC16_HIDEMUG") {
		doHideMug();
	} else if (message == "MSG_SC16_SHOWMUG") {
		doShowMug();
	} else if (message == "MSG_SC16_SHOWMUGFULL") {
		doShowMugFull();
	} else if (message == "MSG_SC16_HIDEMAN") {
		doHideMan();
	} else if (message == "MSG_SC16_SHOWMAN") {
		doShowMan();
	} else if (message == "MSG_SC16_FILLMUG") {
		doFillMug();
	} else if (message == "MSG_SC16_MUGCLICK") {
		onMugClick();
	} else if (message == "MSG_SC16_STARTLAUGH") {
		doStartLaugh();
	} else if (message == "MSG_SC16_SHOWBEARDED") {
		doTryBearded();
	} else if (message == "MSG_SC16_LAUGHSOUND") {
		makeLaughSound();
	} else if (message == "MSG_SC16_NEED_INC_GO_TIME") {
		_countChildren = true;
	} else if (message == "MSG_SC16_FALLMUG") {
		onMugFall();
	} else if (message == "MSG_SC16_HIDE_BOY") {
		if (_boy)
			_boy->_flags &= ~4;
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI

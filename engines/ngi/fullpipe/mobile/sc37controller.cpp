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
#include "ngi/input.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc37controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

namespace {

// the ring is closed (or closing)
bool ringClosed(const AniObject *ring) {
	if (ring->currMovement())
		return ring->getLastMovementId() == MV_RNG_CLOSE;
	return ring->currStatics()->_staticsId == ST_RNG_CLOSED2;
}

} // End of anonymous namespace

// CSc37Controller::CSc37Controller (1949B8)
Sc37Controller::Sc37Controller(int sceneId) : FPController(sceneId) {
}

// CSc37Controller::~CSc37Controller (19496C)
Sc37Controller::~Sc37Controller() {
}

// CSc37Controller::CheckRings (1949F8)
void Sc37Controller::checkRings() {
	_ringsOpen = true;
	for (uint i = 0; i < _guards.size(); i++) {
		for (int j = 0; j < _guards[i].ringCount; j++) {
			AniObject *ring = _scene->findAniObjectById(ANI_RING, _guards[i].rings[j]);
			if (ringClosed(ring))
				_ringsOpen = false;
		}
	}
	if (_ringsOpen)
		g_ngi->setState(sO_LeftPipe_37, g_ngi->getStateValue(sO_LeftPipe_37, sO_IsOpened));
	else
		g_ngi->setState(sO_LeftPipe_37, g_ngi->getStateValue(sO_LeftPipe_37, sO_IsClosed));
}

// CSc37Controller::ClickGuard (194B18): the guard pulls, its rings turn
void Sc37Controller::clickGuard(int index) {
	Sc37Guard &guard = _guards[index];
	guard.ani->setStatic(ST_GRD37_STAND, false);
	guard.ani->startMovement(MV_GRD37_PULL, 0, -1);
	guard.toggle = !guard.toggle;
	for (int i = 0; i < guard.ringCount; i++) {
		AniObject *ring = _scene->findAniObjectById(ANI_RING, guard.rings[i]);
		if (ringClosed(ring)) {
			ring->moveToStaticChain(ST_RNG_CLOSED2);
			ring->startMovement(MV_RNG_OPEN, 0, -1);
		} else {
			ring->moveToStaticChain(ST_RNG_OPEN);
			ring->startMovement(MV_RNG_CLOSE, 0, -1);
		}
	}
	checkRings();
}

// CSc37Controller::TestGuards (194C20): the guards react when the hero passes them
void Sc37Controller::testGuards() {
	if (_lastHeroX != -1) {
		bool allLeft = true;
		for (uint i = 0; i < _guards.size(); i++) {
			const int low = _guards[i].low;
			const int high = _guards[i].high;
			if (_lastHeroX > low && _heroCenterX <= (float)low && !_guards[i].toggle)
				clickGuard(i);
			if (_lastHeroX < high && _heroCenterX >= (float)high && _guards[i].toggle)
				clickGuard(i);
			allLeft = allLeft && _heroCenterX <= (float)_guards[i].low;
		}
		if (allLeft && _ringsOpen)
			g_ngi->_taskManager->deactivateTask("USE_GUARDS_SC37");
	}
	_lastHeroX = (int)_heroCenterX;
}

// CSc37Controller::OnShow (194DEC)
void Sc37Controller::onShow() {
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

	for (int i = 0; i <= 12; i++) {
		_scene->findAniObjectById(ANI_RING, i)->setStatic(ST_RNG_OPEN, false);
		_scene->findAniObjectById(ANI_RING, i)->setCenterF((float)(299 - 20 * i), 444.0f);
	}
	_guards.clear();
	_lastHeroX = -1;

	static const int kRings[3][3] = { { 1, 4, 8 }, { 2, 5, 9 }, { 3, 7, 11 } };
	for (int g = 0; g < 3; g++) {
		Sc37Guard guard;
		guard.ani = _scene->findAniObjectById(ANI_GUARD_37, g);
		const int x = guard.ani->getPosition().x;
		guard.low = x - 40;
		guard.high = x + 40;
		guard.ringCount = 3;
		for (int i = 0; i < 3; i++)
			guard.rings[i] = kRings[g][i];
		guard.toggle = false;
		_guards.push_back(guard);
	}
	g_ngi->setState(sO_LeftPipe_37, g_ngi->getStateValue(sO_LeftPipe_37, sO_IsClosed));
	_ringsOpen = false;

	_plusMinus1 = _scene->findAniObjectById(ANI_PLUSMINUS, 4);
	for (int i = 0; i < _guards[0].ringCount; i++) {
		AniObject *ring = _scene->findAniObjectById(ANI_RING, _guards[0].rings[i]);
		const bool on = isState(sO_Guard_1, sO_On);
		_plusMinus1->setStatic(on ? ST_PMS_PLUS : ST_PMS_MINUS, false);
		const int staticsId = on ? ST_RNG_OPEN : ST_RNG_CLOSED2;
		if (ring->currStatics()->_staticsId != staticsId)
			ring->moveToStaticChain(staticsId);
	}
	_plusMinus2 = _scene->findAniObjectById(ANI_PLUSMINUS, 5);
	for (int i = 0; i < _guards[1].ringCount; i++) {
		AniObject *ring = _scene->findAniObjectById(ANI_RING, _guards[1].rings[i]);
		const bool on = isState(sO_Guard_2, sO_On);
		_plusMinus2->setStatic(on ? ST_PMS_PLUS : ST_PMS_MINUS, false);
		const int staticsId = on ? ST_RNG_OPEN : ST_RNG_CLOSED2;
		if (ring->currStatics()->_staticsId != staticsId)
			ring->moveToStaticChain(staticsId);
	}
	_plusMinus3 = _scene->findAniObjectById(ANI_PLUSMINUS, 6);
	for (int i = 0; i < _guards[2].ringCount; i++) {
		AniObject *ring = _scene->findAniObjectById(ANI_RING, _guards[2].rings[i]);
		const bool on = isState(sO_Guard_3, sO_On);
		_plusMinus3->setStatic(on ? ST_PMS_PLUS : ST_PMS_MINUS, false);
		const int staticsId = on ? ST_RNG_OPEN : ST_RNG_CLOSED2;
		if (ring->currStatics()->_staticsId != staticsId)
			ring->moveToStaticChain(staticsId);
	}
	unlockCatalogItem("ANI_GUARD_37");
}

// CSc37Controller::GetCursorType (195428)
int Sc37Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->_inputController->isObjectHit(PIC_SC37_MASK) && _ringsOpen)
		return 3;
	return FPController::getCursorType(x, y);
}

// CSc37Controller::OnUpdate (195488)
void Sc37Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	testGuards();
	_soundPending++;
}

// CSc37Controller::OnMessage (1954A0)
void Sc37Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC37_PULL") {
		static const char *const kStates[3] = { sO_Guard_1, sO_Guard_2, sO_Guard_3 };
		AniObject *const plusMinus[3] = { _plusMinus1, _plusMinus2, _plusMinus3 };
		for (int g = 0; g < 3; g++) {
			const AniObject *guardAni = _guards[g].ani;
			if (!guardAni->currMovement() || guardAni->getLastMovementId() != MV_GRD37_PULL)
				continue;
			bool set = false;
			if (isState(kStates[g], sO_On) && !_guards[g].toggle)
				set = true;
			else if (isState(kStates[g], sO_Off))
				set = _guards[g].toggle;
			plusMinus[g]->setStatic(set ? ST_PMS_PLUS : ST_PMS_MINUS, false);
			break;
		}
		if (_soundPending != 0) {
			g_ngi->playSound(SND_37_007, 0);
			_soundPending = 0;
		}
	} else if (message == "MSG_SC37_EXITLEFT") {
		clickGuard(0);
		clickGuard(1);
		clickGuard(2);
	} else if (message == "MSG_SC34_EXIT") {
		if (isState(sO_LeftPipe_37, sO_IsClosed)) {
			if (hero()->getMessageQueue())
				hero()->getMessageQueue()->stop(false);
		} else {
			_scene->_motionController->deactivate();
			getGameLoaderInteractionController()->disable();
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc37Controller::UpdateScroll (1958E0): left of x 500 the camera is turned round and limited
void Sc37Controller::updateScroll() {
	if (!controllerRunsSceneLogic()) {
		FPController::updateScroll();
		return;
	}
	if (!_follow)
		return;
	const Vector2 center = _follow->getCenterF();
	_heroCenterY = center.y;
	_heroCenterX = center.x;
	if (_heroCenterX < 500.0f) {
		_scene->_x = -_scene->_x;
		limitScroll();
	} else {
		FPController::updateScroll();
	}
}

} // End of namespace NGI

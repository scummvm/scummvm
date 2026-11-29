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

#include "common/debug.h"
#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/xmlnode.h"
#include "ngi/fullpipe/arcadeinterface.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc08controller.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

namespace {

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

// CAniObject +164: the statics of the object (0 when it has none)
int staticsId(const AniObject *ani) {
	return ani->_statics ? ani->_statics->_staticsId : 0;
}

// CAniObject::GetCurFrame (F112C): the frame of the running movement, -1 when the object does not move
int curFrame(const AniObject *ani) {
	return ani->_movement ? ani->_movement->_curFrame : -1;
}

// CAniObject::SetCurFrame (F0C76): the movement of the object goes to the frame (the position is the one of the movement, as AniObject::startMovement does it).
// The last argument of the original (stored in CMovement +63) is not modelled.
void setCurFrame(AniObject *ani, int frame) {
	if (ani->_movement) {
		ani->_movement->setCurFrame(frame);
		ani->setPos(ani->_movement->_x, ani->_movement->_y);
	}
}

// CBaseSettings::SetSaving (the saves are blocked while the arcade runs)
void setSaving(bool enable) {
	warnOnce("CBaseSettings::SetSaving (the saves are not blocked)");
}

// CHintManager::ShowHint, HideHint and SetHideCondition (the hint of the arcade)
void showHint() {
	warnOnce("CHintManager::ShowHint (the hint of the arcade is not shown)");
}

void hideHint() {
	warnOnce("CHintManager::HideHint (the hint of the arcade is not shown)");
}

void setHideHintCondition() {
	warnOnce("CHintManager::SetHideCondition (the hint of the arcade is not shown)");
}

// CScene::StopAllQueues (120C40): the queues of the scene stop, then CInteractionController::StoppedAllInteractions
void stopAllQueues(Scene *scene) {
	warnOnce("CScene::StopAllQueues");
}

// CInteractionController::SetVes (106DC8): the weight of the first interaction with the name
void setVes(int weight, const char *name) {
	warnOnce("CInteractionController::SetVes: the weights of INT_068 and INT_069 are not changed");
}

// CInteractionController::FindInteractionUnderCursor (106D94)
Interact *findInteractionUnderCursor() {
	warnOnce("CInteractionController::FindInteractionUnderCursor");
	return nullptr;
}

// CFPController::RunInteractionWithMouse (the interaction with the name runs, the hero goes to the touch)
void runInteractionWithMouse(const char *name, float x, float y) {
	warnOnce("CFPController::RunInteractionWithMouse");
}

} // End of anonymous namespace

// CSc08Controller::CSc08Controller (16FA14)
Sc08Controller::Sc08Controller(int sceneId) : FPController(sceneId), _tutorial("PREV_ARCADE_TUTORIAL_08"), _flyPack(new FlyPack()), _region(new Region()) {
	_region->createRectRgn(0.0f, 500.0f, 800.0f, 690.0f);
}

// CSc08Controller::~CSc08Controller (16F98C): the fly pack, the region and the vectors go with it
Sc08Controller::~Sc08Controller() {
}

// CSc08Controller::CanSwipeMan (16E8DC)
bool Sc08Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);
	return !_arcadeRunning;
}

// CSc08Controller::CanShowHelp (16E8E6)
bool Sc08Controller::canShowHelp() {
	return !_arcadeRunning;
}

// CSc08Controller::CleanXml (16E8F0)
void Sc08Controller::cleanXml() {
	_tutorial = "PREV_ARCADE_TUTORIAL_08";
}

// CSc08Controller::VmyatsControlFunc (16E92C): the crumpled place follows the depth of the man
void Sc08Controller::vmyatsControlFunc(uint32 elapsed) {
	if (!_arcadeRunning)
		return;

	_vmyatsTimer += elapsed;
	while (_vmyatsTimer > 25) {
		_vmyatsTimer -= 25;
		// CAniObject::GetCurFrame(_vmyats) and CVisibleObject::GetSize(_vmyats): the results are not used
		const float top = hero()->getPosition().y;
		int bottom = (int)(top + (float)hero()->getSize().y);
		if (staticsId(hero()) == ST_MAN8_FLYDOWN)
			bottom = (int)((float)bottom - 25.0f);
		const int depth = (bottom - 697) / 10 + 2;
		int frame;
		if (depth <= 10) {
			frame = depth & (~depth >> 31);
		} else {
			_manSpeed = 0;
			frame = 10;
		}
		if (frame != curFrame(_vmyats)) {
			setCurFrame(_vmyats, frame);
			if (frame != 0) {
				_vmyats->_flags |= 4;
				if (!_vmyats->_movement)
					_vmyats->startMovement(MV_VMT_DEF, 0, -1);
			} else {
				_vmyats->_flags &= ~4;
			}
		}
		if (bottom > 697)
			_manSpeed = stepSpeed(_step);
	}
}

// CSc08Controller::DoStandup (16EA44)
void Sc08Controller::doStandup() {
	_scene->runQueue(QU_SC8_STANDUP, 2);
	_onBelly = false;
}

// CSc08Controller::DoHideDestructedLadder (16EA60)
void Sc08Controller::doHideDestructedLadder() {
	_scene->findPictureObjectById(PIC_SC8_LADDER_D, 0)->_flags &= ~4;
}

// CSc08Controller::ResumeFlight (16EA7C)
void Sc08Controller::resumeFlight() {
	_manSpeed = 0.03f;
	_inAir = true;
	_stairsVisible = false;
}

// CSc08Controller::DoManDryg (16EA94): button up in the air: kick up or down, near the ground jump
void Sc08Controller::doManDryg() {
	const Common::Point center = hero()->getCenter();
	float centerY = center.y;
	const Common::Point size = hero()->getSize();
	if (!((697.0f - (centerY + (float)size.y * 0.5f)) < 150.0f)) {
		const int state = staticsId(hero());
		if (state == ST_MAN8_FLYUP)
			hero()->startMovement(MV_MAN8_DRYGUP, 0, -1);
		else if (state == ST_MAN8_FLYDOWN)
			hero()->startMovement(MV_MAN8_DRYGDOWN, 0, -1);
	} else {
		if (staticsId(hero()) == ST_MAN8_FLYDOWN) {
			centerY = centerY - 25.0f;
			hero()->setCenter(Common::Point(center.x, (int)centerY));
		}
		hero()->setStatic(ST_MAN8_STAND);
		hero()->setCenter(Common::Point(380, (int)centerY));
		hero()->startMovement(MV_MAN8_JUMP, 0, -1);
	}
}

// CSc08Controller::SwitchToArcadeNow (16EB9C): the baton sleeps, the stairway is locked
void Sc08Controller::switchToArcadeNow() {
	MovGraphLink *link = _scene->_motionController ? _scene->_motionController->getGraphLink(sO_Stairway) : nullptr;
	g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping));
	_batuta->moveToStatic(ST_BTT_SLEEPS);
	if (link)
		link->_flags |= 0x20000000;
}

// CSc08Controller::CheckTutorial (16EC40): the arcade tutorial once the baton sleeps
void Sc08Controller::checkTutorial() {
	if (_tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 1)
		return;
	if (g_ngi->_tutorialManager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	if (_tutorial == "PREV_ARCADE_TUTORIAL_08") {
		bool ready = false;
		if (g_ngi->getStateId(sO_TummyTrampie) == g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping) && _targetY == 0.0f)
			ready = _scene->_y >= 200.0f;
		if (ready)
			_tutorial = "ARCADE_TUTORIAL_08";
	} else {
		_tutorial = "UNDEF";
	}
	if (previous != _tutorial)
		checkTutorial();
}

// CSc08Controller::UpdateButtons (16EDC4): the up button slides in from the right while the arcade
// runs (0.15 px per ms), out when it is over or skipped; GuiElement positions are integers here
void Sc08Controller::updateButtons(uint32 elapsed) {
	if (!_arrowUp)
		return;

	// CRender +36 (the width of the game) and +8 + +24 (the margin of the widescreen)
	const float renderWidth = (float)g_ngi->gameWidth();
	const float renderMargin = 0.0f + (float)g_ngi->_wideOfs;
	const uint32 right = (uint32)(renderMargin + renderWidth);

	bool slideOut = false;
	if (_arcadeRunning) {
		if (_skipped) {
			if (!_arrowUp->_visible)
				return;
			slideOut = true;
		} else {
			if (!_arrowUp->_visible) {
				_arrowUp->setPos(Common::Point((int)((float)right + 50.0f), 495));
				_arrowUp->show();
				return;
			}
			const Common::Point size = _arrowUp->_size;
			const Common::Point pos = _arrowUp->_pos;
			const float target = ((float)right - (float)size.x) - 50.0f;
			if ((float)pos.x > target)
				_arrowUp->setPos(Common::Point((int)((float)pos.x - (float)elapsed * 0.15f), 495));
			else
				_arrowUp->setPos(Common::Point((int)target, 495));
			return;
		}
	} else if (_arrowUp->_visible) {
		slideOut = true;
	}

	if (slideOut) {
		const Common::Point pos = _arrowUp->_pos;
		_arrowUp->setPos(Common::Point((int)((float)pos.x + (float)elapsed * 0.15f), 495));
		if ((float)_arrowUp->_pos.x > (float)right)
			_arrowUp->hide();
	}
}

// CSc08Controller::DoSitdown (16EF8C): the man lands on his belly; nothing calls it
void Sc08Controller::doSitdown() {
	g_ngi->arcadeInterface().setCounter(0);
	const Common::Point center = hero()->getCenter();
	hero()->setStatic(ST_MAN8_FLYDOWN);
	hero()->setCenter(Common::Point(380, center.y));
	hero()->startMovement(MV_MAN8_SITDOWN, 0, -1);
	_vmyats->setStatic(ST_VMT_MIN);
	_vmyats->_flags &= ~4;
	_inAir = false;
	_onBelly = true;
}

// CSc08Controller::DoStep2 (16F018): the man reaches the top of the stairs
void Sc08Controller::doStep2() {
	g_ngi->arcadeInterface().setCounter(5);
	_scene->findPictureObjectById(PIC_SC8_LADDER, 0)->_flags &= ~4;
	hero()->setStatic(ST_MAN8_HANDSUP);
	hero()->setPosition(Common::Point(386, 236));
	hero()->_z = 10;
	hero()->_flags |= 4;
	_scene->runQueue(QU_SC8_FINISH, 2);
	_inAir = false;
	if (!_skipped)
		warnOnce("CAchievementsManager::AddActivatingCounter ACHIEVEMENT_ARCADE_8: achievements are not ported");
	g_ngi->arcadeInterface().scrollOut();
}

// CSc08Controller::DoWinArcade (16F12C)
void Sc08Controller::doWinArcade() {
	if (!_arcadeRunning)
		return;

	g_ngi->arcadeInterface().scrollOut();
	_arcadeRunning = false;
	_scene->_y = 0;
	_targetY = 0;
	doStep2();
	hideHint();
	g_ngi->_taskManager->deactivateTask("FIND_EXIT_BATUTA_SC8");
	setSaving(true);
}

// CSc08Controller::SkipArcade (16F1A4)
void Sc08Controller::skipArcade() {
	if (!controllerRunsSceneLogic()) {
		FPController::skipArcade();
		return;
	}
	g_ngi->arcadeInterface().scrollOut();
	_skipped = true;
	_step = (int)_stepSpeeds.size();
	// CFPController::FlurryArcadeSkip("ANI_BATUTA") is the analytics (CFlurryEventManager), not ported
}

// CSc08Controller::EndBatut (16F1FC)
void Sc08Controller::endBatut() {
	_arcadeRunning = false;
	_flyingUp = false;
	getGameLoaderInteractionController()->enable();
	if (_scene->_motionController)
		_scene->_motionController->activate();
	_scene->_behaviorController->enableAllQueuesForAni(_scene->findAniObjectById(ANI_MAN, 0), 1);
	_scene->_behaviorController->enableAllQueuesForAni(_batuta, 1);
	setSaving(true);
	hideHint();
}

// CSc08Controller::DoJumpoff (16F258)
void Sc08Controller::doJumpoff() {
	hero()->startMovement(MV_MAN8_JUMPOFF, 0, -1);
	endBatut();
}

// CSc08Controller::CountManRaising (16F288): the man is pulled up, 0.5 px per ms, out of the scene
void Sc08Controller::countManRaising(uint32 elapsed) {
	if (!_flyingUp)
		return;

	const Common::Point center = hero()->getCenter();
	const float y = (float)((double)(float)center.y + (double)elapsed * -0.5);
	hero()->setCenter(Common::Point(center.x, (int)y));
	if (y < 80.0f) {
		g_ngi->_taskManager->deactivateTask("FIND_EXIT_BATUTA_SC8");
		endBatut();
		g_ngi->_gameLoader->preloadScene(SC_9, TrubaDown); // CGame::SetScene
	}
}

// CSc08Controller::StartBatut (16F348)
void Sc08Controller::startBatut() {
	// FlurryArcadeStart("ANI_BATUTA") (analytics) is not ported
	ArcadeInterface &arcade = g_ngi->arcadeInterface();
	if (arcade.getState() == ArcadeInterface::kHidden) {
		arcade.init(-100.0f, 450.0f, 0.0f, -64.0f, 5, 0, false);
		arcade.scrollIn();
	}
	setSaving(false);
	_arcadeRunning = true;
	_inAir = true;
	_flyingUp = false;
	_onBelly = false;
	getGameLoaderInteractionController()->disable();
	if (_scene->_motionController)
		_scene->_motionController->deactivate();
	_batuta->stopMovement();
	_vmyats->setStatic(ST_VMT_MIN);
	_vmyats->setCenter(Common::Point(382, 697));
	_vmyats->_z = 29;
	_manSpeed = stepSpeed(1);
	_targetY = 0;
	_scene->_behaviorController->enableAllQueuesForAni(_scene->findAniObjectById(ANI_MAN, 0), 0);
	_scene->_behaviorController->enableAllQueuesForAni(_batuta, 0);
	showHint();
	if (g_ngi->getStateId(sO_WarmUp) == g_ngi->getStateValue(sO_WarmUp, sO_Fast))
		_step = (int)_stepSpeeds.size();
	else
		_step = 1;
	_stepGrace = 1;
}

// CSc08Controller::SwitchLadder (16F4E8): INT_068 (up) in the lower half, INT_069 in the upper
// the original sets the activity (+80) of FindInteraction(name); setActive does it by name
void Sc08Controller::switchLadder(bool ladderUp) {
	getGameLoaderInteractionController()->setActive("INT_068", 0, 0, ladderUp ? 0.0f : 1.0f, 0.0f);
	getGameLoaderInteractionController()->setActive("INT_069", 0, 0, ladderUp ? 1.0f : 0.0f, 0.0f);
}

// CSc08Controller::OnMouseDownSitting (16F564). Not called by anything in the original.
void Sc08Controller::onMouseDownSitting(float x, float y) {
	if (g_ngi->_inputController->isObjectHit(PIC_SC8_LADDERD))
		doJumpoff();
	else
		doStandup();
}

// CSc08Controller::DoStep1 (16F58C): the man bumps into the stairs (BADLUCK): the stairs break
void Sc08Controller::doStep1() {
	g_ngi->arcadeInterface().setCounter(4);
	_scene->findPictureObjectById(PIC_SC8_LADDER, 0)->_flags &= ~4;
	hero()->setStatic(ST_MAN8_HANDSUP);
	hero()->setPosition(Common::Point(376, 280));
	hero()->_z = 10;

	MessageQueue *queue = new MessageQueue(_scene, true, 1); // CMessageQueue(scene, 1, 1)
	Command *command = new Command(hero()->_id, kCmdStartMovement, MV_MAN8_BADLUCK, 0, 0, 0, 1, 0, 0, 0);
	command->_param = hero()->_copyId;
	command->_excFlags |= 2;
	queue->addCommandToEnd(command);
	queue->_interruptState = 2; // CMessageQueue::SetIntState(2)
	if (!queue->run(nullptr)) // CScene::RunQueue(queue, 4, 0)
		delete queue;

	g_ngi->setState(sO_StairsUp_8, g_ngi->getStateValue(sO_StairsUp_8, sO_Broken));
	_inAir = false;
}

// CSc08Controller::CountManFlight (16F6E8): the physics of the flight in steps of 25 ms
void Sc08Controller::countManFlight(uint32 elapsed) {
	_flightTimer += elapsed;
	Common::Point center = hero()->getCenter();
	float centerX = center.x;
	float centerY = center.y;
	if ((double)fabsf(_manSpeed) <= 0.08) {
		int counter = 0;
		if (centerY <= 535.0f)
			counter = (int)((((535.0f - centerY) * 3.0f) / 255.0f) + 1.0f);
		g_ngi->arcadeInterface().setCounter(counter);
	}

	while (_flightTimer > 25) {
		_flightTimer -= 25;
		const float speed = _manSpeed;
		const float newY = centerY + speed * 25.0f;
		if (_region->_bottom - 40.0f > newY)
			_manSpeed = speed + _gravity * 25.0f;
		if (speed != 0.0f && (_manSpeed / speed) < 0.0f) {
			if (_step > 1) {
				if (_stepGrace > 0)
					_stepGrace--;
				else
					_step--;
			}
		}
		const float limit = stepSpeed(_step);
		if (_manSpeed < limit)
			_manSpeed = limit;
		hero()->setCenter(Common::Point((int)centerX, (int)newY));
		// CVisibleObject::GetSize(hero): the result is not used
		center = hero()->getCenter();
		centerX = center.x;
		centerY = center.y;

		if (centerY <= 280.0f && _stairsVisible) {
			doStep1();
		} else if (centerY > 236.0f || _stairsVisible) {
			AniObject *man = hero();
			const bool moving = man->_movement != nullptr;
			if (moving || centerY < 660.0f || fabsf(_manSpeed) > 0.2f) {
				if (_manSpeed >= 0.0f && !moving) {
					if (staticsId(man) == ST_MAN8_HANDSUP)
						man->startMovement(MV_MAN8_HANDSDOWN, 0, -1);
					else
						man->setStatic(ST_MAN8_FLYDOWN);
				}
				if (centerY < 500.0f && !hero()->_movement) {
					if (_manSpeed < 0.0f)
						hero()->startMovement(MV_MAN8_HANDSUP, 0, -1);
				}
			} else {
				// on the ground and almost still: the original only calls GetSize here
			}
		} else {
			doStep2();
		}
	}
}

// CSc08Controller::ReadSettingsXml (16FB48): MAN g, one VEL step per limit; keeps the vectors
void Sc08Controller::readSettingsXml() {
	for (int i = 0; i != 5; ++i)
		_stepHeights.push_back(535.0f - (float)i * 63.75f);

	Common::ScopedPtr<XmlNode> document(loadXmlDocument(Common::Path("data/sc_8_settings.xml")));
	if (!document) {
		warning("Could not read sc_8_settings.xml");
		return;
	}
	const XmlNode &man = document->child("SETTINGS").child("MAN");
	_gravity = man.attrFloat("g", _gravity);
	for (uint i = 0; i < man.childCount(); i++)
		_stepSpeeds.push_back(man[i].attrFloat("step", 0.0f));
}

float Sc08Controller::stepSpeed(int step) const {
	if (step < 1 || (uint)step > _stepSpeeds.size()) {
		warnOnce("CSc08Controller: the speed limit of the step is not in sc_8_settings.xml");
		return 0.0f;
	}
	return _stepSpeeds[step - 1];
}

// CSc08Controller::OnShow (16FC80): camera margins and tutorial; the rest is in initScene
void Sc08Controller::onShow() {
	FPController::onShow();
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_arcadeRunning = false;
	_inAir = false;
	_flyingUp = false;
	_onBelly = false;
	_skipped = false;
	_batuta = _scene->findAniObjectById(ANI_BATUTA, 0);
	_vmyats = _scene->findAniObjectById(ANI_VMYATS, 0);
	_clock = _scene->findAniObjectById(ANI_CLOCK_8, 0);
	_snoringTimer = -1;
	readSettingsXml();
	if (!_arrowUp)
		_arrowUp = _scene->_guiManager ? _scene->_guiManager->getElement("BTN_ARROW_UP") : nullptr;
	if (_arrowUp && _arrowUp->_visible)
		_arrowUp->hide();

	const int tummyState = g_ngi->getStateId(sO_TummyTrampie);
	MovGraphLink *lock = _scene->_motionController ? _scene->_motionController->getGraphLink(sO_CloseThing) : nullptr;
	if (lock)
		lock->_flags &= ~0x20000000;
	_batuta->moveToStatic(ST_BTT_SLEEPS);
	if (tummyState == g_ngi->getStateValue(sO_TummyTrampie, sO_IsEating)) {
		_batuta->moveToStatic(ST_BTT_SPOON);
		_clock->stopMovement();
		_clock->setStatic(ST_CLK8_NORM);
	} else if (tummyState == g_ngi->getStateValue(sO_TummyTrampie, sO_IsDrinking)) {
		_batuta->moveToStatic(ST_BTT_NOSPOON);
		_clock->startMovement(MV_CLK8_GO, 0, -1);
		setCurFrame(_clock, 3);
	} else if (tummyState == g_ngi->getStateValue(sO_TummyTrampie, sO_IsScratchingBelly)) {
		_batuta->moveToStatic(ST_BTT_CHESHET);
		_clock->startMovement(MV_CLK8_GO, 0, -1);
		setCurFrame(_clock, 8);
	} else if (tummyState == g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping)) {
		_clock->startMovement(MV_CLK8_GO, 0, -1);
		setCurFrame(_clock, 2);
		if (lock)
			lock->_flags |= 0x20000000;
		_snoringTimer = 1;
		if (_scene->_currentEntranceId == 0) {
			hero()->setCenter(Common::Point(663, 436));
			hero()->_z = 20;
			hero()->setStatic(ST_MAN_RIGHT);
			hero()->_flags |= 8; // CVisibleObject +64: the man looks to the left (mirrored)
		}
	}

	if (g_ngi->getStateId(sO_StairsUp_8) == g_ngi->getStateValue(sO_StairsUp_8, sO_Broken)) {
		_stairsVisible = false;
		_scene->findPictureObjectById(PIC_SC8_LADDER_D, 0)->_flags |= 4;
	} else {
		_stairsVisible = true;
	}

	_flyPack->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_8"));
	_flyPack->addFly(_scene, 100, 100, 0, 0);
	if (g_ngi->getStateId(sO_TummyTrampie) == g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping))
		_scene->_behaviorController->disableAllMusic();
	_scene->_behaviorController->enableAllQueuesForAni(_scene->findAniObjectById(ANI_MAN, 0), 1);
	_scene->_behaviorController->enableAllQueuesForAni(_batuta, 1);
	_scrollY = false;
	const int entranceId = _scene->_currentEntranceId;
	if (g_ngi->_exitManager->getExitState(PIC_SC8_LADDERD) != 3 && entranceId == TrubaRight)
		g_ngi->_exitManager->setExitAngle(PIC_SC8_LADDERD, 180.0f);
	_vmyats->_flags &= ~4;
	_upsellShown = false;
}

// CSc08Controller::OnHide (1700F8)
void Sc08Controller::onHide() {
	if (controllerRunsSceneLogic())
		setSaving(true);
	_flyPack->deleteAllFlies();
	if (controllerRunsSceneLogic()) {
		hideHint();
		// the analytics event game_ANI_BATUTA_lose is not ported
	}
	FPController::onHide();
}

// CSc08Controller::OnKeyUp (1702EC): W (87) wins the arcade, Q (81) skips it
void Sc08Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
	if (!controllerRunsSceneLogic())
		return;
	if (key == 87) {
		switchToArcadeNow();
		startBatut();
		doWinArcade();
	} else if (key == 81) {
		skipArcade();
	}
}

// CSc08Controller::UpdateScroll (170320): in the arcade the camera follows the man vertically
void Sc08Controller::updateScroll() {
	if (!controllerRunsSceneLogic()) {
		FPController::updateScroll();
		return;
	}
	if (_follow) {
		if (!_arcadeRunning) {
			FPController::updateScroll();
			return;
		}
		const int renderHeight = g_ngi->_backgroundSurface.h; // CRender +40
		if ((float)_follow->getCenter().y < (float)_scene->_y + 300.0f) {
			_scene->_y = (int)((float)_follow->getCenter().y - 300.0f);
			if ((float)_scene->_y < 0.0f)
				_scene->_y = 0;
		}
		if ((float)_follow->getCenter().y > ((float)renderHeight + (float)_scene->_y) - 350.0f)
			_scene->_y = (int)(((float)_follow->getCenter().y + 350.0f) - (float)renderHeight);
	}
	limitScroll();
	testScroll();
}

// CSc08Controller::OnUpdate (1703EC)
void Sc08Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;

	vmyatsControlFunc(elapsed);
	_flyPack->onUpdate(elapsed);
	updateButtons(elapsed);
	if (_arcadeRunning) {
		if (_inAir)
			countManFlight(elapsed);
		if (_step == 1)
			_arcadeTime += elapsed;
		if (_arcadeTime > 0x752F) {
			if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
				g_ngi->arcadeInterface().scrollOut();
			// the analytics events lose_count and game_ANI_BATUTA_lose (CFlurryEventManager) are not ported
			g_ngi->_gameLoader->preloadScene(SC_7, TrubaLeft); // CGame::SetScene
			// CFPController::FlurryArcadeClean("ANI_BATUTA") is the analytics, not ported
		}
	} else {
		AniObject *man = hero();
		if (man->_movement && man->_movement->_id == MV_MAN_TOLADDERD && curFrame(man) == 8) {
			man->_z = 2;
		} else {
			man = hero();
			if (man->_movement && man->_movement->_id == MV_MAN_FROMLADDERUP && curFrame(man) == 13)
				man->_z = 20;
		}
		switchLadder(_follow->getCenter().y > 520.0f);
	}
	if (_flyingUp)
		countManRaising(elapsed);
	if (_snoringTimer > 0) {
		_snoringTimer -= elapsed;
		if (_snoringTimer <= 0) {
			g_ngi->playSound(SND_8_014, 0);
			_snoringTimer = 4000;
		}
	}
}

// CSc08Controller::OnRender (170EE0): the arcade interface over the scene
void Sc08Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		g_ngi->arcadeInterface().render(scroll);
}

// CSc08Controller::OnMouseLKeyDown (170740)
bool Sc08Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	const bool result = FPController::onMouseLKeyDown(id, x, y);
	if (controllerRunsSceneLogic())
		_arcadeTime = 0;
	return result;
}

// CSc08Controller::OnMouseLKeyUp (170750): INT_444 and INT_279 run as INT_068 / INT_069
bool Sc08Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	const bool result = FPController::onMouseLKeyUp(id, x, y);
	if (!controllerRunsSceneLogic())
		return result;
	if (!result) {
		Interact *interaction = findInteractionUnderCursor();
		if (interaction && canInterruptManQueue()) {
			bool matches = false;
			if (interaction->_actionName == "INT_444")
				matches = g_ngi->_exitManager->getExitDestAngle(PIC_SC8_LADDERD) == 180.0f;
			if (matches) {
				runInteractionWithMouse("INT_068", x, y);
				return true;
			}
			matches = false;
			if (interaction->_actionName == "INT_279")
				matches = g_ngi->_exitManager->getExitDestAngle(PIC_SC8_LADDERD) == 0.0f;
			if (matches) {
				runInteractionWithMouse("INT_069", x, y);
				return true;
			}
		}
	}
	return result;
}

// CSc08Controller::OnMessage (17085C)
void Sc08Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_STARTARCADE") {
		startBatut();
	} else if (message == "MSG_CLOSEUPSELL") {
		if (_upsellShown) {
			stopAllQueues(_scene);
			endBatut();
			_scene->_y = 352;
			hero()->setStatic(ST_MAN_RIGHT);
			hero()->_flags |= 8; // SetStatic(ST_MAN_RIGHT, mirror 1)
			hero()->setCenter(Common::Point(663, 436));
			PictureObject *ladder = _scene->findPictureObjectById(PIC_SC8_LADDER_D, 0);
			ladder->setPosition(Common::Point(327, 110));
			ladder->_flags |= 4;
			g_ngi->setState(sO_WarmUp, g_ngi->getStateValue(sO_WarmUp, sO_Fast));
			_upsellShown = false;
		}
	} else if (message == "MSG_COMPLTEUPSELL") {
		_upsellShown = false;
	} else if (message == "MSG_SC8_RESUMEFLIGHT") {
		resumeFlight();
	} else if (message == "MSG_SC8_GETHIMUP") {
		_manSpeed = 0;
		_flyingUp = true;
		// CSettings::GetIsFull and IsChapterUnlocked(1) are not ported (full version, no upsell scene)
		warnOnce("CSc08Controller::OnMessage MSG_SC8_GETHIMUP: CSettings::GetIsFull / IsChapterUnlocked (the upsell scene is not pushed)");
		const bool isFull = true;
		if (!isFull) {
			g_ngi->pushScene(SC_UPSELL);
			_upsellShown = true;
		}
	} else if (message == "MSG_SC8_ARCADENOW") {
		switchToArcadeNow();
	} else if (message == "MSG_SC8_HIDELADDER_D") {
		doHideDestructedLadder();
	} else if (message == "MSG_SC8_STANDUP") {
		_manSpeed = -0.1f;
		_vmyats->setStatic(ST_VMT_MIN);
		_vmyats->setCenter(Common::Point(382, 697));
		_vmyats->_z = 29;
		_inAir = true;
	} else if (message == "MSG_SC8_ENTERUP") {
		doStep2();
	} else if (message == "MSG_CMN_WINARCADE") {
		doWinArcade();
	} else if (message == "MSG_TOLADDER" || message == "MSG_FROMLADDER") {
		// CUtils::SetVes("INT_068", "INT_069", message)
		if (message == "MSG_TOLADDER") {
			setVes(1, "INT_068");
			setVes(5, "INT_069");
		} else {
			setVes(5, "INT_068");
			setVes(1, "INT_069");
		}
	} else if (message == "MSG_HIDE_BOX") {
		AniObject *box = _scene->findAniObjectById(ANI_SC8_BOX, 0);
		if (box)
			box->_flags &= ~4;
	} else if (message == "MSG_BREAK_GRIT") {
		// the grit breaks once the queue of INT_299 has started: CInteractionController::FindInteraction("INT_299")'s queue +56 (CMessageQueue::GetCurCommandNum) != -1.
		// The interaction is not found by name here and the queue has no command number, so the condition is false.
		warnOnce("CSc08Controller::OnMessage MSG_BREAK_GRIT: FindInteraction of INT_299 and the command number of its queue are not ported");
		const bool queueStarted = false;
		if (queueStarted) {
			AniObject *grit = _scene->findAniObjectById(ANI_GRIT2, 0);
			if (grit->_movement)
				setCurFrame(grit, 9);
			else
				grit->startMovement(MV_GRIT2_FALL, 0, -1);
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc08Controller::OnGuiEvent (170C70): button up: kick or jump; a push in the stairs region steps
void Sc08Controller::onGuiEvent(const Common::String &id, const Common::String &event) {
	FPController::onGuiEvent(id, event);
	if (!controllerRunsSceneLogic())
		return;
	if (event == "press" && id == "BTN_ARROW_UP") {
		if (_inAir)
			doManDryg();
		else if (_onBelly)
			doStandup();
		// the analytics counter total_moves_ANI_BATUTA (CFlurryEventManager) is not ported
		const Common::Point center = hero()->getCenter();
		if (_region->ptInRegion((float)center.x, (float)center.y) && (_manSpeed > 0.0f || _step == 1)) {
			const int steps = (int)_stepSpeeds.size();
			if (_step < steps)
				_step++;
			if (_step == steps) {
				// CFPController::FlurryArcadeEnd("ANI_BATUTA") is the analytics, not ported
			}
			_stepGrace = 1;
			// the analytics parameter first_move_ANI_BATUTA (CFlurryEventManager) is not ported
			setHideHintCondition();
		} else {
			// the analytics parameters first_move and failcount are not ported
		}
	}
}

// CSc08Controller::GetCursorType (170E58): ladder cursors, hidden (6) in the arcade
int Sc08Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (!_arcadeRunning) {
		if (!g_ngi->_inputController->isObjectHit(PIC_SC8_LADDERD))
			return FPController::getCursorType(x, y);
		if ((float)_follow->getCenter().y < 520.0f)
			return 2;
		return (_follow->getCenter().y > 750.0f) ? 4 : 0;
	}
	if (!_onBelly)
		return 6;
	if (!g_ngi->_inputController->isObjectHit(PIC_SC8_LADDERD))
		return FPController::getCursorType(x, y);
	return 4;
}

} // End of namespace NGI

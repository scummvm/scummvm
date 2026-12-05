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

#include "common/formats/xmlparser.h"
#include "common/hash-str.h"
#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/arcadeinterface.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/hintmanager.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc14controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

namespace {

// CInteractionController::FindInteraction(scene, objectId, -1) + CInteract::Run: true if found
bool runInteraction(Scene *scene, int objectId) {
	Interact *interaction = getGameLoaderInteractionController()->findInteraction(scene, objectId, -1);
	if (!interaction)
		return false;
	interaction->run(scene);
	return true;
}

// CInteractionController::FindInteraction(name, 0, 0): queue of interaction INT_239 has started
bool isInteractionQueueRunning(const char *name) {
	return interactionCommandNum(name) != -1;
}

// sc_14_settings.xml (CSc14Controller::ReadSettingsXml)
class Scene14SettingsParser : public Common::XMLParser {
public:
	float _grandmaFrameDelayK = 1.0f;
	float _manFrameDelayK = 1.0f;
	float _kickMaxDx = 180.0f;
	float _ballSpeedK = 1.0f;

private:
	CUSTOM_XML_PARSER(Scene14SettingsParser) {
		XML_KEY(SETTINGS)
			XML_KEY(GRANDMA)
				XML_PROP(frameDelayK, false)
			KEY_END()
			XML_KEY(MAN)
				XML_PROP(frameDelayK, false)
				XML_PROP(kickMaxDx, false)
			KEY_END()
			XML_KEY(BALL)
				XML_PROP(speedK, false)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_SETTINGS(ParserNode *) { return true; }

	bool parserCallback_GRANDMA(ParserNode *node) {
		_grandmaFrameDelayK = (float)atof(node->values.getValOrDefault("frameDelayK", "1.0").c_str());
		return true;
	}

	bool parserCallback_MAN(ParserNode *node) {
		_manFrameDelayK = (float)atof(node->values.getValOrDefault("frameDelayK", "1.0").c_str());
		_kickMaxDx = (float)atof(node->values.getValOrDefault("kickMaxDx", "180.0").c_str());
		return true;
	}

	bool parserCallback_BALL(ParserNode *node) {
		_ballSpeedK = (float)atof(node->values.getValOrDefault("speedK", "1.0").c_str());
		return true;
	}
};

} // End of anonymous namespace

// CSc14Controller::CSc14Controller (17A180)
Sc14Controller::Sc14Controller(int sceneId) : FPController(sceneId), _tutorial("ARCADE_TUTORIAL_14") {
}

// CSc14Controller::CleanXml (1786A4)
void Sc14Controller::cleanXml() {
	_tutorial = "ARCADE_TUTORIAL_14";
}

// CSc14Controller::CanSwipeMan (178684): not while the arcade runs, else when the hero may walk
bool Sc14Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);
	if (!_arcadeRunning)
		return _scene->_motionController->_isEnabled;
	return false;
}

// CSc14Controller::CanShowHelp (17869A)
bool Sc14Controller::canShowHelp() {
	return !_arcadeRunning;
}

// CSc14Controller::OnGrandmaJump (1786E0): jumps forward the way she jumped back, chances swapped
void Sc14Controller::onGrandmaJump() {
	BehaviorMove *jumpForward = _scene->_behaviorController->getAniQueue(_grandma->_id, QU_GMA_JUMPFW);
	BehaviorMove *jumpBack = _scene->_behaviorController->getAniQueue(_grandma->_id, QU_GMA_JUMPBK);
	if (jumpForward && jumpBack) {
		const uint32 percent = jumpForward->_percent;
		jumpForward->_percent = jumpBack->_percent;
		jumpBack->_percent = percent;
	}
}

// CSc14Controller::ManNextFunc (178720): dragged hero, next movement frame after 83 ms * setting
void Sc14Controller::manNextFunc(uint32 elapsed) {
	const uint32 counted = elapsed + _manFrameElapsed;
	_manFrameElapsed = counted;
	const float counter = (float)counted;
	if (counter > (float)(_manFrameDelayK * 83.0f)) {
		_manFrameElapsed = (uint32)(float)(counter - (float)(_manFrameDelayK * 83.0f));
		const int frame = hero()->getCurFrame();
		hero()->setCurFrame(frame + (!_manKicking ? 1 : 0));
	}
}

// CSc14Controller::StopDragging (178780)
void Sc14Controller::stopDragging() {
	_manFrameTimer = false;
	_manKicking = false;
}

// CSc14Controller::DoShowBallKickman (17878C): the ball flies from the hero to the grandma
void Sc14Controller::doShowBallKickman() {
	_ballX = _manX;
	_ballY = _manY;
	const float x = _ballX - 85.0f;
	_ballX = x;
	const float y = _ballY - 76.0f;
	_ballY = y;
	const float targetX = _grandmaX + 65.0f;
	const float targetY = _grandmaY - 102.0f;
	_ballDeltaX = -1.0f;
	const int distance = (int)(-(targetX - x));
	float divisor = (float)distance;
	if (distance == 0)
		divisor = 1.0f;
	_ballDeltaY = (float)((float)(targetY - y) - (float)((float)((float)((float)distance * 0.0f) * (float)distance) * 0.5f)) / divisor;
	_flyingBall->_flags |= 4;
	_flyingBall->setCenter(Common::Point((int)_ballX, (int)_ballY));
	_flyingBall->startMovement(MV_BAL14_SPIN, 0, -1);
	_flyingBall->_z = 5;
	_ballFlying = true;
}

// CSc14Controller::DoShowBallFly (17888C): the grandma throws the ball, it flies to the hero
void Sc14Controller::doShowBallFly() {
	if (!_balls.empty()) {
		_flyingBall = _balls.front();
		_balls.pop_front();
	}
	if (_grandma->_movement) {
		const Common::Point center = _grandma->getCenter();
		_ballX = center.x;
		_ballY = center.y;
	} else {
		_ballX = _grandmaX;
		_ballY = _grandmaY;
	}
	const float x = _ballX + 38.0f;
	const float y = _ballY - 77.0f;
	const float targetX = _manX - 26.0f;
	const float targetY = _manY - 40.0f;
	_ballDeltaX = 1.0f;
	const int distance = (int)(float)(targetX - x);
	const float rest = targetY - y;
	float divisor = (float)distance;
	if (distance == 0)
		divisor = 1.0f;
	const float deltaY = (float)(rest - (float)((float)((float)((float)distance * 0.0f) * (float)distance) * 0.5f)) / divisor;
	_ballDeltaY = deltaY;
	_ballX = x + 1.0f;
	_ballY = y + deltaY;
	_flyingBall->_flags |= 4;
	_flyingBall->setStatic(ST_BAL14_MAIN, false);
	_flyingBall->setCenter(Common::Point((int)_ballX, (int)_ballY));
	_flyingBall->_z = 5;
	_flyingBall->startMovement(MV_BAL14_SPIN, 0, -1);
	_ballFlying = true;
	debugC(1, kDebugInfo, "INFO t %u SC14 throw: ball %d.%d at %d,%d", g_system->getMillis(), _flyingBall->_id, _flyingBall->_copyId, (int)_ballX, (int)_ballY);
}

// CSc14Controller::DoShowBallFallgrandma2 (1789F8): ball that hit the grandma stays in front of her
void Sc14Controller::doShowBallFallgrandma2() {
	if (_flyingBall) {
		const float x = _grandmaX + 223.0f;
		const float y = _grandmaY + 35.0f;
		_flyingBall->_flags |= 4;
		_flyingBall->setCenter(Common::Point((int)x, (int)y));
		_flyingBall->setStatic(ST_BAL14_MAIN, false);
		_flyingBall->_z = 27;
		_pink = _flyingBall;
		_flyingBall = nullptr;
	}
}

// CSc14Controller::DoShowBallLast (178A5C)
void Sc14Controller::doShowBallLast() {
	if (_pink) {
		_pink->_flags |= 4;
		_pink->setStatic(ST_BAL14_MAIN, false);
		_pink->setCenter(Common::Point(693, 491));
		_pink->_z = 27;
	}
}

// CSc14Controller::CheckTutorial (178AA8): the tutorial of the arcade
void Sc14Controller::checkTutorial() {
	if (_tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 1)
		return;
	if (!g_ngi->_tutorialManager->activateTutorial(_tutorial))
		_tutorial = "UNDEF";
}

// CSc14Controller::DoShowBallDivegrandma (178B38): ball goes over the grandma, camera on the hero
void Sc14Controller::doShowBallDivegrandma() {
	if (_flyingBall) {
		const float x = _grandmaX + 506.0f;
		const float y = _grandmaY - 29.0f;
		_flyingBall->_flags |= 4;
		_flyingBall->setCenter(Common::Point((int)x, (int)y));
		_balls.push_back(_flyingBall);
		_flyingBall = nullptr;
	}
	_follow = hero();
}

// CSc14Controller::DoHideBallLast (178B94)
void Sc14Controller::doHideBallLast() {
	if (_pink) {
		_pink->_flags &= ~4;
		_balls.push_back(_pink);
		_pink = nullptr;
	}
}

// CSc14Controller::StartDragging (178BC0): the hero is dragged back, frames follow the settings
void Sc14Controller::startDragging() {
	CursorController *cursor = g_ngi->_inputController;
	_dragCursorX = cursor->_hotSceneX;
	_dragCursorY = cursor->_hotSceneY;
	_manFrameTimer = true;
	hero()->setStatic(ST_MAN_RIGHT, true);
	hero()->startMovement(MV_MAN14_DECLINE, 0, -1);
	Movement *movement = hero()->getMovement(MV_MAN14_DECLINE);
	if (movement)
		movement->_loopDelay = (int)(float)(_manFrameDelayK * 83.0f);
	_manKicking = true;
}

// CSc14Controller::StopArcade (178C38)
void Sc14Controller::stopArcade() {
	_arcadeRunning = false;
	getGameLoaderInteractionController()->enable();
	_scene->_motionController->activate();
	_scene->_behaviorController->enableAllQueuesForAni(hero(), true);
	BehaviorMove *blink = _scene->_behaviorController->getAniQueue(_grandma->_id, QU_GMA_BLINK);
	if (blink)
		blink->_percent = 21474836;
	BehaviorMove *throwing = _scene->_behaviorController->getAniQueue(_grandma->_id, QU_GMA_THROW);
	if (throwing)
		throwing->_percent = 0;
	_sceneMarginY = 200.0f;
	_sceneMarginX = 300.0f;
	_sceneOffsetY = 300.0f;
	_sceneOffsetX = 400.0f;
	_follow = hero();
	g_ngi->_hintManager->hideHint(_scene);
	setSaving(true);
}

// CSc14Controller::DoWinArcade (178CDC)
void Sc14Controller::doWinArcade() {
	if (!_arcadeRunning)
		return;
	if (_manKicking) {
		hero()->setStatic(ST_MAN_RIGHT, true);
		_manKicking = false;
	}
	if (_flyingBall) {
		_balls.push_back(_flyingBall);
		_flyingBall->_flags &= ~4;
		_flyingBall = nullptr;
	}
	_ballFlying = false;
	stopArcade();
	_grandmaHere = false;
	if (g_ngi->getStateId(sO_Grandma) == g_ngi->getStateValue(sO_Grandma, sO_In_14)) {
		g_ngi->setState(sO_Grandma, g_ngi->getStateValue(sO_Grandma, sO_In_15));
		MessageQueue *grandmaQueue = _grandma->getMessageQueue();
		if (grandmaQueue)
			grandmaQueue->stop(false);
		MessageQueue *startQueue = _scene->findMessageQueue(QU_SC14_STARTARCADE);
		if (startQueue)
			startQueue->stop(false);
		_grandma->setStatic(ST_GMA_SIT, false);
		_grandma->_flags &= ~4;
		g_ngi->_taskManager->deactivateTask("KICK_GRANDMA_SC14");
	}
}

// CSc14Controller::StartArcade (178E48): the hero stands at the plank, the grandma starts to throw
void Sc14Controller::startArcade() {
	// CFPController::FlurryArcadeStart("ANI_GRANDMA"): the analytics event is not ported
	ArcadeInterface &arcade = g_ngi->arcadeInterface();
	if (arcade.getState() == ArcadeInterface::kHidden) {
		arcade.init(510.0f, -100.0f, -64.0f, 0.0f, 6, 2, true);
		arcade.scrollIn();
	}
	setSaving(false);
	_arcadeRunning = true;
	_manCanKick = true;
	if (!hero()->_movement) {
		hero()->setStatic(ST_MAN_RIGHT, true);
		hero()->setCenter(Common::Point(1237, 451));
		hero()->_z = 19;
	}
	_scene->_motionController->deactivate();
	getGameLoaderInteractionController()->disable();
	_follow = nullptr;
	_scene->_behaviorController->enableAllQueuesForAni(hero(), false);
	_sceneMarginX = 50.0f;
	_pink = nullptr;
	_sceneOffsetX = 100.0f;
	_hitsLeft = 4;
	_scene->runQueue(QU_SC14_STARTARCADE, 2);
	g_ngi->_hintManager->showHint(_scene, 0, 0);
}

// CSc14Controller::OnLButtonUp (178F7C): button let go while dragged: he kicks, hits a near ball
bool Sc14Controller::onLButtonUp() {
	if (!hero()->_movement)
		return false;

	hero()->setCurFrame(11);
	_kickFrame = hero()->getCurFrame();
	debugC(1, kDebugInfo, "INFO t %u SC14 let go: ball %s, hero x %d, ball x %d", g_system->getMillis(), _flyingBall ? "flies" : "none", (int)_manX, _flyingBall ? _flyingBall->getPosition().x : 0);
	// analytics total_moves_ANI_GRANDMA: not ported
	stopDragging();
	if (_flyingBall && (float)(_manX - (float)_flyingBall->getPosition().x) < _kickMaxDx) {
		// analytics first_move_ANI_GRANDMA = 1: not ported
		hero()->stopMovement();
		hero()->moveToStaticChain(ST_MAN14_KICK);
		hero()->startMovement(MV_MAN14_KICK, 0, -1);
		_ballFlying = false;
		_flyingBall->stopMovement();
		_flyingBall->_flags &= ~4;
		if (_hitsLeft == 1)
			g_ngi->arcadeInterface().scrollOut();
		g_ngi->_hintManager->setHideCondition(_scene, 0);
	} else {
		// analytics first_move_ANI_GRANDMA = 0, failcount_ANI_GRANDMA: not ported
		hero()->stopMovement();
		hero()->moveToStaticChain(ST_MAN14_KICK);
		hero()->startMovement(MV_MAN14_KICKAIR, 0, -1);
	}
	return true;
}

// CSc14Controller::DoManSurrender (179158): the ball passed the hero at the end, arcade lost
void Sc14Controller::doManSurrender() {
	// analytics lose_count_ANI_GRANDMA, game_ANI_GRANDMA_lose, FlurryArcadeClean: not ported
	g_ngi->_achievementsManager->blockActivatingCounter("ACHIEVEMENT_ARCADE_14", 100);
	g_ngi->arcadeInterface().scrollOut();
	_arcadeRunning = false;
	if (hero()->_movement)
		hero()->stopMovement();
	_grandma->setStatic(ST_GMA_SIT, false);
	_scene->runQueue(QU_SC14_ENDARCADE, 2);
	getGameLoaderInteractionController()->disable();
	g_ngi->_hintManager->hideHint(_scene);
	runInteraction(_scene, PIC_SC14_RTRUBA);
	setSaving(true);
}

// CSc14Controller::DoGrandmaShoot (179374): the grandma throws a ball after 30 ms
void Sc14Controller::doGrandmaShoot() {
	_grandma->setStatic(ST_GMA_SIT, false);
	_grandma->setStatic(ST_GMA_SIT, false);
	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	queue->addCommandToEnd(pauseCommand(30));
	queue->addCommandToEnd(movementCommand(ANI_GRANDMA, MV_GMA_THROW));
	_scene->runQueueObject(queue, _grandma, 2);
}

// CSc14Controller::DoFallBall (179444): the ball falls to the ground, the grandma throws the next
void Sc14Controller::doFallBall() {
	debugC(1, kDebugInfo, "INFO t %u SC14 ball falls", g_system->getMillis());
	_flyingBall->stopMovement();
	_flyingBall->_z = 27;
	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	queue->addCommandToEnd(movementCommand(ANI_BALL14, MV_BAL14_FALL, _flyingBall->_copyId));
	queue->addCommandToEnd(hideCommand(ANI_BALL14, _flyingBall->_copyId));
	_scene->runQueueObject(queue, _flyingBall, 2);
	_balls.push_back(_flyingBall);
	_flyingBall = nullptr;
	doGrandmaShoot();
}

// CSc14Controller::DoGrandmaForward (179544): grandma jumps a step forward and throws
void Sc14Controller::doGrandmaForward() {
	_grandma->setStatic(ST_GMA_SIT, false);
	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	queue->addCommandToEnd(pauseCommand(30));
	queue->addCommandToEnd(movementCommand(ANI_GRANDMA, MV_GMA_JUMPFW));
	queue->addCommandToEnd(movementCommand(ANI_GRANDMA, MV_GMA_THROW));
	_scene->runQueueObject(queue, _grandma, 2);
	_heroCenterX = _heroCenterX + 71.0f;
	_targetX = _targetX + 71.0f;
	_follow = hero();
}

// CSc14Controller::DoManHit (179664): the ball hits the hero, he falls (the grandma comes forward)
void Sc14Controller::doManHit() {
	debugC(1, kDebugInfo, "INFO t %u SC14 ball hits the hero, hits left %d", g_system->getMillis(), _hitsLeft);
	if (!hero()->_movement || hero()->_lastMovementId != MV_MAN14_FALL) {
		stopDragging();
		hero()->moveToStaticChain(ST_MAN_RIGHT);
		hero()->startMovement(MV_MAN14_FALL, 0, -1);
		_flyingBall->stopMovement();
		_flyingBall->_flags &= ~4;
		if (_arcadeRunning)
			doGrandmaForward();
	}
	_hitsLeft++;
}

// CSc14Controller::DoManForward (1796E4): the hero steps forward, the camera follows the grandma
void Sc14Controller::doManForward() {
	hero()->setStatic(ST_MAN_RIGHT, true);
	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	queue->addCommandToEnd(movementCommand(hero()->_id, MV_MAN14_STEPFW));
	_scene->runQueueObject(queue, hero(), 2);
	_heroCenterX = _heroCenterX - 71.0f;
	_targetX = _targetX - 71.0f;
	_follow = _grandma;
}

// CSc14Controller::DoGrandmaHit (179788): ball hits the grandma, she backs off (last hit ends it)
void Sc14Controller::doGrandmaHit() {
	debugC(1, kDebugInfo, "INFO t %u SC14 ball hits the grandma, hits left %d", g_system->getMillis(), _hitsLeft);
	_flyingBall->stopMovement();
	_flyingBall->_flags &= ~4;
	if (_manKicking)
		stopDragging();
	if (_hitsLeft > 1) {
		_grandma->moveToStaticChain(ST_GMA_SIT);
		MessageQueue *queue = new MessageQueue(_scene, true, 1);
		if (_hitsLeft == 3 && !_pink) {
			queue->addCommandToEnd(movementCommand(ANI_GRANDMA, MV_GMA_BACKOFF2));
			queue->addCommandToEnd(movementCommand(ANI_GRANDMA, MV_GMA_THROW));
		} else {
			queue->addCommandToEnd(movementCommand(ANI_GRANDMA, MV_GMA_BACKOFF));
			queue->addCommandToEnd(movementCommand(ANI_GRANDMA, MV_GMA_THROW));
		}
		_scene->runQueueObject(queue, _grandma, 2);
		doManForward();
	} else {
		g_ngi->lift().enableButton(sO_Level4, projectId("ST_LBN_4N"));
		g_ngi->lift().initLift(_scene, hero(), QU_SC14_ENTERLIFT, QU_SC14_EXITLIFT);
		// CFPController::FlurryArcadeEnd("ANI_GRANDMA"): the analytics event is not ported
		g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_ARCADE_14", 100, "UNDEF");
		hero()->moveToStaticChain(ST_MAN_RIGHT);
		hero()->setOldAniPos(1020, 454, hero()->_z);
		stopDragging();
		_manCanKick = false;
		_scene->runQueue(QU_SC14_WINARCADE, 2);
	}
	_hitsLeft--;
}

// CSc14Controller::CountBallFlight (179A4C): ball moves by its speed (straight line, the gravity
// term is 0) and hits hero, grandma or ground; the float operations are the original's
void Sc14Controller::countBallFlight(uint32 elapsed) {
	const float deltaX = _ballDeltaX;
	const float speedK = _ballSpeedK;
	const float step = (float)elapsed;
	const float x = (float)((float)((float)(deltaX * speedK) * step) + _ballX);
	_ballX = x;
	const float deltaY = _ballDeltaY;
	const float y = (float)((float)((float)(deltaY * speedK) * step) + _ballY);
	_ballY = y;
	_ballDeltaY = deltaY + (float)(step * 0.0f);
	if (y > 517.0f) {
		doFallBall();
		_ballFlying = false;
		return;
	}
	if (x > (float)(_manX - 26.0f)) {
		g_ngi->arcadeInterface().decCounter();
		doManHit();
		_ballFlying = false;
		return;
	}
	if (deltaX < 0.0f) {
		const float targetX = _grandmaX + 65.0f;
		if (x < targetX && x > (float)(targetX - 200.0f)) {
			g_ngi->arcadeInterface().incCounter();
			doGrandmaHit();
			_ballFlying = false;
			return;
		}
	}
	if (_flyingBall)
		_flyingBall->setCenter(Common::Point((int)_ballX, (int)_ballY));
}

// CSc14Controller::DoShowBallFallman (179B70): ball that passed the hero lands behind him
void Sc14Controller::doShowBallFallman() {
	if (!_flyingBall)
		return;

	const float x = _manX - 166.0f;
	const float y = _manY + 40.0f;
	_flyingBall->_flags |= 4;
	_flyingBall->setStatic(ST_BAL14_TOGMA, false);
	_flyingBall->setCenter(Common::Point((int)x, (int)y));
	_flyingBall->_z = 27;
	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	queue->addCommandToEnd(movementCommand(ANI_BALL14, MV_BAL14_TOGMA, _flyingBall->_copyId));
	queue->addCommandToEnd(hideCommand(ANI_BALL14, _flyingBall->_copyId));
	_scene->runQueueObject(queue, _flyingBall, 2);
	_flyingBall->startMovement(MV_BAL14_TOGMA, 0, -1);
	_balls.push_back(_flyingBall);
	_flyingBall = nullptr;
	if (_manX >= 1300.0f)
		doManSurrender();
}

// CSc14Controller::DoShowBallFallgrandma (179CF8): ball that hit the grandma falls in front of her
void Sc14Controller::doShowBallFallgrandma() {
	if (!_flyingBall)
		return;

	const float x = _grandmaX + 190.0f;
	const float y = _grandmaY + 56.0f;
	_flyingBall->_flags |= 4;
	_flyingBall->setStatic(ST_BAL14_TOGMA, false);
	_flyingBall->setCenter(Common::Point((int)x, (int)y));
	_flyingBall->_z = 27;
	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	queue->addCommandToEnd(movementCommand(ANI_BALL14, MV_BAL14_TOGMA, _flyingBall->_copyId));
	queue->addCommandToEnd(hideCommand(ANI_BALL14, _flyingBall->_copyId));
	_scene->runQueueObject(queue, _flyingBall, 2);
	_balls.push_back(_flyingBall);
	_flyingBall = nullptr;
}

// CSc14Controller::SkipArcade (179E4C): grandma jumps back to the pipe as often as she came forward
void Sc14Controller::skipArcade() {
	if (!controllerRunsSceneLogic()) {
		FPController::skipArcade();
		return;
	}
	g_ngi->lift().enableButton(sO_Level4, projectId("ST_LBN_4N"));
	g_ngi->lift().initLift(_scene, hero(), QU_SC14_ENTERLIFT, QU_SC14_EXITLIFT);
	g_ngi->arcadeInterface().scrollOut();
	if (_manKicking) {
		hero()->setStatic(ST_MAN_RIGHT, true);
		_manKicking = false;
	}
	if (_flyingBall) {
		_balls.push_back(_flyingBall);
		_flyingBall->_flags &= ~4;
		_flyingBall = nullptr;
	}
	_ballFlying = false;
	stopArcade();
	_grandmaHere = false;
	_grandma->stopQueue(); // CVisibleObject::StopQueue (EF19A)
	if (_grandma->_movement)
		_grandma->stopMovement();
	_grandma->setStatic(ST_GMA_SIT, false);
	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	for (int i = 0; i < _hitsLeft; ++i)
		queue->addCommandToEnd(movementCommand(ANI_GRANDMA, MV_GMA_JUMPBK));
	queue->addCommandToEnd(movementCommand(ANI_GRANDMA, MV_GMA_TOTRUBA_EMPTY));
	queue->addCommandToEnd(messageCommand("MSG_SC14_RESTORESCROLL"));
	_scene->runQueueObject(queue, _grandma, 2);
	if (g_ngi->getStateId(sO_Grandma) == g_ngi->getStateValue(sO_Grandma, sO_In_14))
		g_ngi->setState(sO_Grandma, g_ngi->getStateValue(sO_Grandma, sO_In_15));
	_targetX = -(float)_scene->_x;
	_follow = nullptr;
	// CFPController::FlurryArcadeSkip("ANI_GRANDMA"): the analytics event is not ported
}

// CSc14Controller::ReadSettingsXml (17A29C)
void Sc14Controller::readSettingsXml() {
	Scene14SettingsParser settings;
	if (settings.loadFile("data/sc_14_settings.xml") && settings.parse()) {
		_grandmaFrameDelayK = settings._grandmaFrameDelayK;
		_manFrameDelayK = settings._manFrameDelayK;
		_kickMaxDx = settings._kickMaxDx;
		_ballSpeedK = settings._ballSpeedK;
	} else {
		warning("Could not read sc_14_settings.xml");
	}
}

// CSc14Controller::OnShow (17A3D8): grandma and balls, lift or arcade; beyond the base it is scene
// logic (Windows scene14_initScene). Base margins are not set (+316..+328 are own fields)
void Sc14Controller::onShow() {
	FPController::onShow();
	if (!controllerRunsSceneLogic())
		return;

	_grandma = _scene->findAniObjectById(ANI_GRANDMA, 0);
	_grandmaFrameDelayK = 1.0f;
	_manFrameDelayK = 1.0f;
	_ballSpeedK = 1.0f;
	_kickMaxDx = 180.0f;
	readSettingsXml();
	if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
		g_ngi->_taskManager->activateTask("KICK_GRANDMA_SC14");
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_arcadeRunning = false;
	_manKicking = false;
	_ballFlying = false;
	_manCanKick = false;
	_pink = nullptr;
	_sceneMarginX = 300.0f;
	_sceneMarginY = 200.0f;
	_sceneOffsetY = 300.0f;
	_sceneOffsetX = 400.0f;
	_flyingBall = nullptr;
	_balls.clear();
	hideAction(_scene, ANI_BALL14, 1);

	if (g_ngi->getStateId(sO_Grandma) != g_ngi->getStateValue(sO_Grandma, sO_In_14)) {
		_grandmaHere = false;
		_grandma->_flags &= ~4;
		g_ngi->lift().initLift(_scene, hero(), QU_SC14_ENTERLIFT, QU_SC14_EXITLIFT);
	} else {
		_grandmaHere = true;
		AniObject *ball = _scene->findAniObjectById(ANI_BALL14, 0);
		if (ball) {
			ball->_flags &= ~4;
			_balls.push_back(ball);
		}
		for (int i = 3; i != 0; --i) {
			AniObject *copy = new AniObject(ball);
			copy->_flags &= ~4;
			_balls.push_back(copy);
			_scene->addAni(copy, true);
		}
		_grandma->setStatic(ST_GMA_SIT, false);
		_grandma->setOldAniPos(713, 457, _grandma->_z);
		Movement *throwing = _grandma->getMovement(MV_GMA_THROW);
		if (throwing)
			throwing->_loopDelay = (int)(float)(_grandmaFrameDelayK * 83.0f);
		if (_scene->_currentEntranceId == 0) {
			hero()->setStatic(ST_MAN_RIGHT, false);
			hero()->_flags |= 8;
			hero()->setCenter(Common::Point(1448, 462));
			hero()->_z = 10;
			_scene->_x = 800;
			_scene->_y = 0;
		}
	}

	if (!_grandmaHere) {
		_scene->_behaviorController->disableAllMusic();
		enableSound(SND_MUS_19, true);
	}
	// CMovement::GetMovementSize(0, -1) of MV_MAN14_DECLINE/KICK/KICKAIR: result unused, not called
	warnOnce("CSc14Controller::OnShow: CMovement::GetMovementSize of the movements of the hero (the result is not used) is not called");
}

// CSc14Controller::OnKeyUp (17A6C0): W wins the arcade, Q skips it
void Sc14Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
	if (!controllerRunsSceneLogic())
		return;
	if (key == 87) {
		doWinArcade();
		g_ngi->lift().enableButton(sO_Level4, projectId("ST_LBN_4N"));
		g_ngi->lift().initLift(_scene, hero(), QU_SC14_ENTERLIFT, QU_SC14_EXITLIFT);
	} else if (key == 81) {
		skipArcade();
	}
}

// CSc14Controller::GetCursorType (17A738): the lift; the drag cursor while the arcade runs
int Sc14Controller::getCursorType(float x, float y) {
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (!_arcadeRunning)
		return FPController::getCursorType(x, y);
	if (_manKicking)
		return 107;
	return g_ngi->_inputController->isObjectHit(hero());
}

// CSc14Controller::OnUpdate (17A784): hero and grandma centers, the flight of the ball
void Sc14Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;

	if (_manFrameTimer)
		manNextFunc(elapsed);
	AniObject *man = hero();
	if (man->_movement && man->_lastMovementId == MV_MAN14_KICK) {
		const Common::Point center = man->getCenter();
		_manX = center.x;
		_manY = center.y;
		_manX = _manX + (float)(2 * man->getCurFrame());
	} else {
		const Common::Point center = man->getCenter();
		_manX = center.x;
		_manY = center.y;
	}
	const Common::Point grandmaCenter = _grandma->getCenter();
	_grandmaX = grandmaCenter.x;
	_grandmaY = grandmaCenter.y;
	if (_ballFlying)
		countBallFlight(elapsed);
}

// CSc14Controller::OnMouseLKeyDown (17A828): takes the hero; before the arcade: plank (x 1237)
bool Sc14Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return g_ngi->lift().onButtonDown(x, y) || FPController::onMouseLKeyDown(id, x, y);

	bool handled = false;
	if (_arcadeRunning) {
		if (_manCanKick && hero()->hit((int)x, (int)y) && !hero()->_movement)
			startDragging();
	} else {
		handled = g_ngi->lift().onButtonDown(x, y);
	}

	if (_scene->_motionController->_isEnabled) {
		if (_grandmaHere) {
			if (x <= 1237.0f) {
				y = 451.0f;
				x = 1237.0f;
			}
		} else if (!g_ngi->_inputController->getObject()) {
			if (_pink && (_pink->_flags & 4)) {
				const Common::Point center = _pink->getCenter();
				if (x < (float)center.x + 40.0f)
					return true;
			}
		}
	}
	if (handled)
		return true;
	return FPController::onMouseLKeyDown(id, x, y);
}

// CSc14Controller::OnMouseLKeyUp (17A904): before the arcade a tap walks to the plank, starts it;
// a tap at the grandma's ball takes it; lift buttons
bool Sc14Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return g_ngi->lift().onButtonUp(x, y) || FPController::onMouseLKeyUp(id, x, y);

	_touching = false;
	MotionController *motion = _scene->_motionController.get();
	if (motion->_isEnabled) {
		const bool canInterrupt = canInterruptManQueue();
		if (canInterrupt) {
			if (_grandmaHere) {
				if (motion->_objtype == kObjTypeMctlCompound) {
					if (x <= 1237.0f) {
						MessageQueue *queue = mctlStartMove(1237, 451, true, ST_MAN_RIGHT, true);
						if (queue) {
							queue->addCommandToEnd(messageCommand("MSG_SC14_STARTARCADE"));
							motion->deactivate();
							getGameLoaderInteractionController()->disable();
							return true;
						}
					}
				}
			} else if (!g_ngi->_inputController->getObject()) {
				if (_pink && (_pink->_flags & 4)) {
					Common::Point center = _pink->getCenter();
					if (x < (float)center.x + 40.0f) {
						AniObject *ball = _scene->findAniObjectById(_pink->_id, 0);
						if (ball->_statics)
							ball->setStatic(ball->_statics->_staticsId, false);
						center = _pink->getCenter();
						ball->setCenter(center);
						if (runInteraction(_scene, _pink->_id))
							return canInterrupt;
						return true;
					}
				}
			}
		}
	}

	bool result;
	if (_manKicking) {
		result = onLButtonUp();
	} else {
		if (_arcadeRunning)
			return FPController::onMouseLKeyUp(id, x, y);
		result = g_ngi->lift().onButtonUp(x, y);
	}
	if (result)
		return true;
	return FPController::onMouseLKeyUp(id, x, y);
}

// CSc14Controller::OnMessage (17AAB8)
void Sc14Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC14_GMAJUMP") {
		onGrandmaJump();
	} else if (message == "MSG_SC14_SHOWBALLFLY") {
		doShowBallFly();
	} else if (message == "MSG_SC14_SHOWBALLMAN") {
		doShowBallFallman();
	} else if (message == "MSG_SC14_SHOWBALLGMAHIT") {
		doShowBallFallgrandma();
	} else if (message == "MSG_SC14_SHOWBALLGMAHIT2") {
		doShowBallFallgrandma2();
	} else if (message == "MSG_SC14_SHOWBALLGMADIVE") {
		doShowBallDivegrandma();
	} else if (message == "MSG_SC14_MANKICKBALL") {
		doShowBallKickman();
	} else if (message == "MSG_SC14_SHOWBALLLAST") {
		doShowBallLast();
	} else if (message == "MSG_SC14_HIDEBALLLAST") {
		doHideBallLast();
	} else if (message == "MSG_SC14_HIDEPINK") {
		if (_pink)
			_pink->_flags &= ~4;
	} else if (message == "MSG_SC14_GMATOTRUBA") {
		_targetX = (float)_scene->_x;
	} else if (message == "MSG_SC14_STARTARCADE") {
		startArcade();
	} else if (message == "MSG_SC14_ENDARCADE") {
		stopArcade();
		_grandmaHere = false;
	} else if (message == "MSG_SC14_SCROLLLEFT") {
		_follow = nullptr;
		_targetX = _targetX - (float)_scene->_x;
	} else if (message == "MSG_SC14_RESTORESCROLL") {
		_follow = hero();
	} else if (message == "MSG_CMN_WINARCADE") {
		doWinArcade();
	} else if (message == "MSG_BREAK_GRIT") {
		if (isInteractionQueueRunning("INT_239")) {
			AniObject *grit = _scene->findAniObjectById(ANI_GRIT_14, 0);
			if (grit->_movement)
				grit->setCurFrame(7, true);
			else
				grit->startMovement(MV_GRT14_FALL, 0, -1);
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc14Controller::UpdateScroll (17AD44): arcade or interactions off: camera limited and smooth
void Sc14Controller::updateScroll() {
	if (!controllerRunsSceneLogic()) {
		FPController::updateScroll();
		return;
	}
	if (_arcadeRunning || !getGameLoaderInteractionController()->_enabled) {
		_smooth = true;
		limitScroll();
	} else {
		_smooth = false;
	}
	FPController::updateScroll();
}

// CSc14Controller::OnHide (17AD7C)
void Sc14Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	if (_arcadeRunning) {
		// analytics lose_count_ANI_GRANDMA, game_ANI_GRANDMA_lose: not ported
	}
	_arcadeRunning = false;
	setSaving(true);
	if (_pink && (_pink->_flags & 4))
		_pink->_flags &= ~4;
	if (_flyingBall && (_flyingBall->_flags & 4))
		_flyingBall->_flags &= ~4;
	g_ngi->_hintManager->hideHint(_scene);
	FPController::onHide();
}

// CSc14Controller::OnRender (17AF10): arcade interface over the scene (CheckInvItem not ported)
void Sc14Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
	if (!controllerRunsSceneLogic())
		return;
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		g_ngi->arcadeInterface().render();
}

} // End of namespace NGI

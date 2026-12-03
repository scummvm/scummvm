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
#include "common/hashmap.h"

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
#include "ngi/fullpipe/mobile/arcadeinterface.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/mobile/hintmanager.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc09controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

namespace {

// CAniObject +168: the original keeps the last started movement, here it is the running one
int movementId(const AniObject *ani) {
	if (ani->_movement)
		return ani->_movement->_id;
	return 0;
}

// CUtils::SetVes (14FCC8)
void setWeights(const char *first, const char *second, const Common::String &message) {
	if (message == "MSG_TOLADDER") {
		setInteractionWeight(first, 1);
		setInteractionWeight(second, 5);
	} else if (message == "MSG_FROMLADDER") {
		setInteractionWeight(first, 5);
		setInteractionWeight(second, 1);
	}
}

// sc_9_settings.xml (CSc09Controller::ReadSettingsXml): missing values keep their defaults
class Sc09SettingsParser : public Common::XMLParser {
public:
	Sc09SettingsParser(int &numToWin, float &ballSpeed, int &hangerCount, int &hangerStep, float &hangerSpeedK)
			: _numToWin(numToWin), _ballSpeed(ballSpeed), _hangerCount(hangerCount), _hangerStep(hangerStep), _hangerSpeedK(hangerSpeedK) {}

private:
	CUSTOM_XML_PARSER(Sc09SettingsParser) {
		XML_KEY(SETTINGS)
			XML_KEY(BALLS)
				XML_PROP(numToWin, false)
				XML_PROP(speed, false)
			KEY_END()
			XML_KEY(VISUNCHIK)
				XML_PROP(count, false)
				XML_PROP(dX, false)
				XML_PROP(speedK, false)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_SETTINGS(ParserNode *) {
		return true;
	}

	bool parserCallback_BALLS(ParserNode *node) {
		_numToWin = atoi(node->values.getValOrDefault("numToWin", "3").c_str());
		_ballSpeed = (float)atof(node->values.getValOrDefault("speed", "0.12").c_str());
		return true;
	}

	bool parserCallback_VISUNCHIK(ParserNode *node) {
		_hangerCount = atoi(node->values.getValOrDefault("count", "4").c_str());
		_hangerStep = atoi(node->values.getValOrDefault("dX", "75").c_str());
		_hangerSpeedK = (float)atof(node->values.getValOrDefault("speedK", "0.05").c_str());
		return true;
	}

	int &_numToWin;
	float &_ballSpeed;
	int &_hangerCount;
	int &_hangerStep;
	float &_hangerSpeedK;
};

} // End of anonymous namespace

// CSc09Controller::CSc09Controller (1722C4)
Sc09Controller::Sc09Controller(int sceneId) : FPController(sceneId), _tutorial("PREV_ARCADE_TUTORIAL_09") {
	_arcadeRunning = false;
	static const float offsets[16] = { 15, 0, 23, 0, 0, -15, 8, -15, 0, 15, 8, 15, -15, 0, -23, 0 };
	for (int i = 0; i < 16; i++)
		_hitOffsets[i] = offsets[i];
	_skipArcade = false;
}

// CSc09Controller::~CSc09Controller (1724B0); the scene owns the hanger copies here
Sc09Controller::~Sc09Controller() {
}

// CSc09Controller::CleanXml (172448)
void Sc09Controller::cleanXml() {
	_tutorial = "PREV_ARCADE_TUTORIAL_09";
	for (uint i = 0; i < _hangers.size(); i++) {
		AniObject *ani = _hangers[i].ani;
		if (ani->_copyId != 0) {
			// CAniObject::RemoveThis (EEB54): CScene::RemoveAni, then the destructor
			_scene->removeAni(ani);
			delete ani;
		}
	}
	_hangers.clear();
	_sceneBalls.clear();
	_arcadeStarted = false;
}

// CSc09Controller::OnRemoveCopies (170F02)
void Sc09Controller::onRemoveCopies() {
	_hangers.clear();
}

// CSc09Controller::IsInventoryEnabled (170F0E): not while a hanger is dragged
bool Sc09Controller::isInventoryEnabled() {
	return _dragIndex == -1;
}

// CSc09Controller::UpdateVisuns (170F20)
void Sc09Controller::updateVisuns(uint32 elapsed) {
	for (uint i = 0; i < _hangers.size(); i++) {
		Visunchik &hanger = _hangers[i];
		AniObject *ani = hanger.ani;
		if (hanger.timer != 0)
			ani->setStatic(ST_VSN_NORMAL);
		if (ani->_movement && movementId(ani) == MV_VSN_CYCLE2) {
			int frame;
			if (hanger.phase >= 0)
				frame = hanger.phase / -5 + 18;
			else
				frame = 18 - (int)((double)hanger.phase / 4.3);
			if (frame <= 0)
				frame = 1;
			else if (frame > 38)
				frame = 38;
			if (frame != ani->getCurFrame())
				ani->setCurFrame(frame);
		} else {
			if (hanger.timer != 0) {
				hanger.timer -= elapsed;
				if (hanger.timer <= 0) {
					ani->setStatic(ST_VSN_NORMAL);
					ani->startMovement(MV_VSN_CYCLE2, 0, -1);
					ani->setCurFrame(0);
					hanger.timer = 0;
					updateVisuns(0);
				}
			}
		}
	}
}

// CSc09Controller::OnMouseMove (171040): the hanger that is dragged swings
bool Sc09Controller::onMouseMove(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseMove(id, x, y);
	if (_dragIndex != -1) {
		AniObject *ani = _hangers[_dragIndex].ani;
		if (ani->_movement || movementId(ani) != MV_VSN_CYCLE2) {
			ani->setStatic(ST_VSN_NORMAL);
			ani->startMovement(MV_VSN_CYCLE2, 0, -1);
		}
		updateVisuns(0);
	}
	return false;
}

// CSc09Controller::CountloopVisuns (1710B8): the hangers that are not held swing back to the middle
void Sc09Controller::countloopVisuns(uint32 elapsed) {
	for (uint i = 0; i < _hangers.size(); i++) {
		if ((int)i == _dragIndex)
			continue;
		Visunchik &hanger = _hangers[i];
		if (hanger.timer != 0)
			continue;
		const float velocity = hanger.velocity;
		const int next = (int)((float)hanger.phase + (float)(velocity * (float)elapsed));
		if (next <= 85)
			hanger.phase = next;
		else
			hanger.phase = 85;
		if (hanger.phase < -85)
			hanger.phase = -85;
		if (hanger.phase < 0)
			hanger.velocity = velocity + _hangerSpeedK;
		else if (hanger.phase != 0)
			hanger.velocity = velocity - _hangerSpeedK;
		hanger.velocity = hanger.velocity * hanger.damping;
	}
}

// CSc09Controller::MoveVisun (17115E): the hanger swings from this phase and waits for the time
void Sc09Controller::moveVisun(uint index, int phase, int timer) {
	if (index >= _hangers.size())
		return;
	Visunchik &hanger = _hangers[index];
	hanger.phase = phase;
	hanger.velocity = 0;
	hanger.damping = 1.0f;
	hanger.timer = timer;
}

// CSc09Controller::DoShoot (171178): the hero shoots
void Sc09Controller::doShoot() {
	if (!hero()->_movement) {
		hero()->startMovement(MV_MAN9_CYCLESHOOT, 0, -1);
		_shootIdle = 0;
	}
}

// CSc09Controller::DoStartTiotia (1711AC): the aunt walks in from the right edge of the screen
void Sc09Controller::doStartTiotia() {
	MessageQueue *queue = _scene->findMessageQueue(QU_TTA9_GOL);
	if (!queue)
		return;
	MessageQueue *copy = new MessageQueue(queue, 0, 0);
	Command *command = copy->getCommandByIndex(0);
	const float sceneX = (float)_scene->_x;
	if (command)
		command->setParamFloat("x", (float)(sceneX + (float)g_ngi->gameWidth()) + 30.0f);
	_scene->runQueueObject(copy, nullptr, 3);
	unlockCatalogItem("ANI_TIOTIA");
}

// CSc09Controller::DoUpdatePath (171298)
void Sc09Controller::doUpdatePath() {
	MovGraphLink *link = _scene->_motionController->getGraphLink(sO_CloseThing);
	if (_gulperPresent) {
		if (link)
			link->_flags |= 0x20000000;
		const Common::Point center = hero()->getCenter();
		if ((float)center.y <= 450.0f) {
			hero()->setStatic(ST_MAN_UP);
			hero()->setCenter(Common::Point(1552, 493));
			onMessage("MSG_FROMLADDER", "", nullptr);
		}
	} else {
		if (link)
			link->_flags &= 0xDFFFFFFF;
		_shootIdle = 10000;
	}
}

// CSc09Controller::RenderPassage (171390): empty
void Sc09Controller::renderPassage() {
}

// CSc09Controller::CheckTutorial (171398)
void Sc09Controller::checkTutorial() {
	if (_tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 1)
		return;
	if (g_ngi->_tutorialManager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	if (_tutorial != "PREV_ARCADE_TUTORIAL_09") {
		_tutorial = "UNDEF";
	} else if (!_spitter) {
		// OnSceneInit is not called yet, the spitter is unknown
		warnOnce("CSc09Controller::CheckTutorial: OnSceneInit has not found the spitter yet");
	} else if (_spitter->isOnScreenEntirely(_scene)) {
		_tutorial = "ARCADE_TUTORIAL_09";
	}
	if (previous != _tutorial)
		checkTutorial();
}

// CSc09Controller::TestGrit (1714CC)
void Sc09Controller::testGrit() {
	if (!_grit->_statics || _grit->_statics->_staticsId != ST_GRT9_GRIT)
		return;
	const InventoryItem *coin = g_ngi->_inventory->getItemByName("ANI_INV_COIN");
	bool bootEgg = false;
	if (coin && coin->_counter == 0) {
		if (g_ngi->getStateId(sO_CoinSlot_1) == g_ngi->getStateValue(sO_CoinSlot_1, sO_Empty)) {
			bootEgg = (_eggs[0] && _eggs[0]->_value.intValue == ANI_INV_EGGBOOT) || (_eggs[1] && _eggs[1]->_value.intValue == ANI_INV_EGGBOOT)
				|| (_eggs[2] && _eggs[2]->_value.intValue == ANI_INV_EGGBOOT);
		}
	}
	if (bootEgg)
		_grit->setStatic(ST_GRT9_NORM);
}

// CSc09Controller::CanSwipeMan (1715DC): not while a hanger is dragged, nor on a hanger
bool Sc09Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (_dragIndex < 0) {
		if (hit)
			return (uint16)hit->_id != ANI_VISUNCHIK;
		return true;
	}
	return false;
}

// CSc09Controller::DoShowBall (171610): the next ball comes out at the spitter
void Sc09Controller::doShowBall() {
	warnOnce("CFlurryEventManager (the analytics events of the arcade) is not ported");
	if (!_sceneBalls.empty()) {
		AniObject *ball = _sceneBalls.front();
		_sceneBalls.pop_front();
		_flyingBalls.push_back(ball);
		ball->_flags |= 4;
		const Common::Point center = hero()->getCenter();
		const float x = (float)center.x + 94.0f;
		const float y = (float)hero()->getCenter().y - 162.0f;
		ball->setCenter(Common::Point((int)x, (int)y));
		ball->setStatic(ST_BALL9_NORM);
	}
}

// CSc09Controller::UpdateDragVisun (1716CC): the hanger that is dragged follows the finger
void Sc09Controller::updateDragVisun() {
	const float cursorY = g_ngi->_inputController->_hotSceneY;
	Visunchik &hanger = _hangers[_dragIndex];
	hanger.velocity = 0;
	hanger.phase = (int)((float)_dragPhase + (float)((cursorY - _dragStartY) * 0.5f));
	if (_dragMaxPhase != -1000 && hanger.phase != _dragMaxPhase) {
		g_ngi->playSound(SND_9_019, 0);
		_dragMaxPhase = -1000;
	}
}

// CSc09Controller::DoExplodeBall (1717D8): the ball bursts and goes back to the balls of the scene
void Sc09Controller::doExplodeBall(AniObject *ball) {
	warnOnce("CFlurryEventManager (the analytics events of the arcade) is not ported");
	_flyingBalls.remove(ball);
	MessageQueue *queue = _scene->findMessageQueue(QU_SC9_BALLEXPLODE);
	if (queue) {
		MessageQueue *copy = new MessageQueue(queue, 0, 0);
		copy->setObjectCopyAll(ball->_copyId);
		_scene->runQueueObject(copy, nullptr, 4);
	}
	_sceneBalls.push_back(ball);
}

// CSc09Controller::DoEatBall (1718AC)
void Sc09Controller::doEatBall() {
	warnOnce("CFlurryEventManager (the analytics events of the arcade) is not ported");
	if (_eatingBall) {
		_eatingBall->_flags &= ~4;
		_flyingBalls.remove(_eatingBall);
		_sceneBalls.push_back(_eatingBall);
		_numSwallowed++;
		const int swallowed = _numSwallowed;
		_eatingBall = nullptr;
		if (swallowed >= _numToWin) {
			_arcadeStarted = false;
			warnOnce("CFPController::FlurryArcadeEnd (the analytics events of the arcade) is not ported");
			_flyAway = true;
		}
	}
}

// CSc09Controller::StartEating (171974): the ball has reached the gulper, it opens its mouth
void Sc09Controller::startEating(AniObject *ball) {
	g_ngi->arcadeInterface().incCounter();
	if (_gulperPresent) {
		_eatingBall = ball;
		if (_gulper) {
			_gulper->stopMovement();
			_gulper->moveToStaticChain(ST_GLT_SIT);
			warnOnce("CBehaviorController::OnSetQueue is not ported (CSc09Controller::StartEating)");
			MessageQueue *queue = _scene->findMessageQueue(QU_SC9_EATBALL);
			if (queue) {
				MessageQueue *copy = new MessageQueue(queue, 0, 0);
				_scene->runQueueObject(copy, nullptr, 2);
			}
		}
	}
}

// CSc09Controller::CanShowHelp (1719F4): the arcade interface is hidden
bool Sc09Controller::canShowHelp() {
	return g_ngi->arcadeInterface().getState() == ArcadeInterface::kHidden;
}

// CSc09Controller::DoStopShoot (171A04)
void Sc09Controller::doStopShoot() {
	if (!_scene->_motionController->_isEnabled) {
		g_ngi->_hintManager->hideHint(_scene);
		hero()->setStatic(ST_MAN9_SHOOT);
		hero()->startMovement(MV_MAN9_ENDSHOOT, 0, -1);
		_shootIdle = 0;
		g_ngi->arcadeInterface().scrollOut();
		for (int i = 0; i < _hangerCount && i < (int)_hangers.size(); i++) {
			_hangers[i].damping = 0.99f;
			_hangers[0].timer = 0;
		}
		_scene->_motionController->activate();
		getGameLoaderInteractionController()->enable();
	}
}

// CSc09Controller::DoFlyAway (171A98): the gulper has eaten enough, it flies away
void Sc09Controller::doFlyAway() {
	g_ngi->arcadeInterface().scrollOut();
	g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_ARCADE_9", 100, "UNDEF");
	_flyAway = false;
	_gulper->stopMovement();
	_gulper->moveToStaticChain(ST_GLT_SIT);
	_gulper->startMovement(MV_GLT_FLYAWAY, 0, -1);
	g_ngi->setState(sO_Jug, g_ngi->getStateValue(sO_Jug, sO_Unblocked));
	g_ngi->setState(sO_RightStairs_9, g_ngi->getStateValue(sO_RightStairs_9, sO_IsOpened));
	g_ngi->_hintManager->hideHint(_scene);
	_gulperPresent = false;
	doStopShoot();
	doUpdatePath();
}

// CSc09Controller::DoWinArcade (171C18): the gulper is there: the arcade is won at once (the key W)
void Sc09Controller::doWinArcade() {
	if (_gulper->_flags & 4) {
		doStopShoot();
		_gulper->setStatic(ST_GLT_SIT);
		_gulper->startMovement(MV_GLT_FLYAWAY, 0, -1);
		g_ngi->_exitManager->setExitState(PIC_SC9_URTRUBA, 1);
		g_ngi->setState(sO_Jug, g_ngi->getStateValue(sO_Jug, sO_Unblocked));
		g_ngi->setState(sO_RightStairs_9, g_ngi->getStateValue(sO_RightStairs_9, sO_IsOpened));
		_gulperPresent = false;
		doUpdatePath();
		g_ngi->_hintManager->hideHint(_scene);
	}
}

// CSc09Controller::SkipArcade (171D20): the balls burst, the gulper flies away
void Sc09Controller::skipArcade() {
	if (!controllerRunsSceneLogic()) {
		FPController::skipArcade();
		return;
	}
	g_ngi->arcadeInterface().scrollOut();
	if (_gulper->_flags & 4) {
		if (!_skipArcade)
			doStopShoot();
		for (uint i = 0; i < _flyingBalls.size(); i++)
			doExplodeBall(_flyingBalls.front());
		if (_gulper->_movement && movementId(_gulper) == MV_GLT_EAT) {
			_skipArcade = true;
			return;
		}
	} else {
		if (!_skipArcade)
			doStopShoot();
		for (uint i = 0; i < _flyingBalls.size(); i++)
			doExplodeBall(_flyingBalls.front());
	}
	_flyAway = false;
	if (_gulper->_flags & 4) {
		_gulper->stopMovement();
		_gulper->moveToStaticChain(ST_GLT_SIT);
		_gulper->startMovement(MV_GLT_FLYAWAY, 0, -1);
	}
	g_ngi->setState(sO_Jug, g_ngi->getStateValue(sO_Jug, sO_Unblocked));
	g_ngi->setState(sO_RightStairs_9, g_ngi->getStateValue(sO_RightStairs_9, sO_IsOpened));
	g_ngi->_hintManager->hideHint(_scene);
	_gulperPresent = false;
	_skipArcade = false;
	_arcadeStarted = false;
	doUpdatePath();
	warnOnce("CFPController::FlurryArcadeSkip (the analytics events of the arcade) is not ported");
}

// CSc09Controller::CountBallFlight (171F04)
void Sc09Controller::countBallFlight(uint32 elapsed) {
	const uint count = _hangers.size();
	for (uint n = 0; n < _flyingBalls.size(); n++) {
		AniObject *ball = _flyingBalls.front();
		_flyingBalls.pop_front();
		_flyingBalls.push_back(ball);
		const Common::Point center = ball->getCenter();
		const float x = (float)center.x + (float)((float)elapsed * _ballSpeed);
		const float y = (float)center.y;
		ball->setCenter(Common::Point((int)x, (int)y));
		if (x <= 1398.0f || _eatingBall || !_gulperPresent) {
			bool explode = false;
			if (_gulperPresent || x <= 1600.0f) {
				for (uint i = 0; i < count; i++) {
					if (_hangers[i].ani->hit((int)x, (int)y)) {
						const int frame = _hangers[i].ani->getCurFrame();
						if (frame > 13 && frame <= 26) {
							explode = true;
							break;
						}
					}
					if (i != 0)
						g_ngi->_hintManager->setHideCondition(_scene, 0);
				}
			} else {
				explode = true;
			}
			if (explode)
				doExplodeBall(ball);
		} else {
			startEating(ball);
		}
	}
}

// CSc09Controller::DoStartShoot (172040)
void Sc09Controller::doStartShoot() {
	_spitter->stopMovement();
	const float targetX = (float)_spitter->getCenter().x - 10.0f;
	const float targetY = (float)_spitter->getCenter().y + 145.0f;
	_shootIdle = 0;
	if (fabsf(targetX - (float)hero()->getCenter().x) > 3.0f || fabsf(targetY - (float)hero()->getCenter().y) > 3.0f) {
		MessageQueue *queue = mctlStartMove((int)targetX, (int)targetY, true, ST_MAN_UP, false);
		if (queue)
			queue->addCommandToEnd(messageCommand("MSG_SC9_PLVCLICK"));
	} else {
		if (!hero()->_movement) {
			_spitter->setStatic(ST_PLV_SIT);
			_spitter->_flags &= ~4;
			hero()->startMovement(MV_MAN9_STARTSHOOT, 0, -1);
			g_ngi->stopAllSoundInstances(SND_9_006);
			moveVisun(0, 100, 1);
			moveVisun(1, 100, 350);
			moveVisun(2, 100, 700);
			moveVisun(3, 100, 1050);
		}
		_follow = nullptr;
		_targetX = 800.0f - (float)_scene->_x;
		_scene->_motionController->deactivate();
		warnOnce("CFPController::FlurryArcadeStart (the analytics events of the arcade) is not ported");
		_arcadeStarted = true;
		getGameLoaderInteractionController()->disable();
		if (_gulperPresent) {
			g_ngi->arcadeInterface().init(132.0f, -100.0f, 64.0f, 0.0f, 3, 0, true);
			g_ngi->arcadeInterface().setCounter(_numSwallowed);
			g_ngi->arcadeInterface().scrollIn();
			g_ngi->_hintManager->showHint(_scene, 0, 0);
		}
	}
}

// CSc09Controller::ReadSettingsXml (172B1C)
void Sc09Controller::readSettingsXml() {
	Sc09SettingsParser settings(_numToWin, _ballSpeed, _hangerCount, _hangerStep, _hangerSpeedK);
	if (!settings.loadFile("data/sc_9_settings.xml") || !settings.parse())
		warning("Could not read sc_9_settings.xml");
}

// CSc09Controller::OnShow (172604): only the camera margins are active
void Sc09Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_help->setChapter(3);
		g_ngi->_chapterManager->setActiveChapter(3);
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId)) {
			g_ngi->_chapterManager->showChapterDialog("CHAPTER_3", true);
			g_ngi->_taskManager->activateTask("FEED_GLOTATEL_SC9");
		}
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
		if (_scene->_currentEntranceId == 0 && !(_spitter->_flags & 4)) {
			const float x = (float)_spitter->getCenter().x - 10.0f;
			const float y = (float)_spitter->getCenter().y + 145.0f;
			hero()->setCenter(Common::Point((int)x, (int)y));
			hero()->setStatic(ST_MAN_UP);
		}
		_spitter->_flags |= 4;
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_eatingBall = nullptr;
	_numSwallowed = 0;
	_gulperPresent = true;
	doUpdatePath();
	_gulper->_flags |= 4;
	_gulper->setStatic(ST_GLT_SIT);
	_gulper->setPosition(Common::Point(1537, 182));
	_gulper->_z = 20;
	_onLadder = false;
	_dragIndex = -1;
	_dragPhase = -1;
	_dragMaxPhase = -1000;
	_flyAway = false;
	while (!_flyingBalls.empty()) {
		_flyingBalls.front()->_flags &= ~4;
		_flyingBalls.pop_front();
	}
	while (!_sceneBalls.empty()) {
		_sceneBalls.front()->_flags &= ~4;
		_sceneBalls.pop_front();
	}
	for (uint i = 0; i < _hangers.size(); i++) {
		AniObject *ani = _hangers[i].ani;
		if (ani->_copyId != 0) {
			// CAniObject::RemoveThis (EEB54): CScene::RemoveAni, then the destructor
			_scene->removeAni(ani);
			delete ani;
		}
	}
	_hangers.clear();

	AniObject *original = _scene->findAniObjectById(ANI_VISUNCHIK, 0);
	original->_hitAlpha = 128;
	original->moveToStaticChain(ST_VSN_NORMAL);
	Visunchik first;
	first.ani = original;
	first.phase = 0;
	first.field4 = 0;
	first.velocity = 0;
	first.damping = 1.0f;
	first.timer = 0;
	_hangers.push_back(first);
	for (int i = 1; i < _hangerCount; i++) {
		AniObject *copy = new AniObject(original);
		copy->_flags |= 4;
		const float x = (float)(_hangerStep * i) + (float)original->getCenter().x;
		const float y = (float)original->getCenter().y;
		copy->setCenter(Common::Point((int)x, (int)y));
		// CScene::AddAni(copy, 0): the copy number is the amount of objects with this id
		copy->assignCopyId(&_scene->_aniObjects);
		_scene->addAni(copy, true);
		Visunchik hanger;
		hanger.ani = copy;
		hanger.phase = 0;
		hanger.field4 = 0;
		hanger.velocity = 0;
		hanger.damping = 1.0f;
		hanger.timer = 0;
		_hangers.push_back(hanger);
	}

	while (!_sceneBalls.empty())
		_sceneBalls.pop_front();
	AniObject *ball = _scene->findAniObjectById(ANI_BALL9, 0);
	_sceneBalls.push_back(ball);
	for (int i = 4; i != 0; i--) {
		AniObject *copy = new AniObject(ball);
		_sceneBalls.push_back(copy);
		copy->assignCopyId(&_scene->_aniObjects);
		_scene->addAni(copy, true);
	}

	g_ngi->setState(sO_RightStairs_9, g_ngi->getStateValue(sO_RightStairs_9, sO_IsClosed));
	GameVar *objectStates = g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES");
	GameVar *eggs = objectStates ? objectStates->getSubVarByName(sO_GulpedEggs) : nullptr;
	_eggs[0] = eggs ? eggs->getSubVarByName(sO_Egg1) : nullptr;
	_eggs[1] = eggs ? eggs->getSubVarByName(sO_Egg2) : nullptr;
	_eggs[2] = eggs ? eggs->getSubVarByName(sO_Egg3) : nullptr;
	g_ngi->_exitManager->setExitState(PIC_SC9_URTRUBA, 0);
	g_ngi->lift().enableButton(sO_Level1, projectId("ST_LBN_1N"));
	_shootIdle = 0;
	g_ngi->_exitManager->setExitAngle(PIC_SC9_LADDER_R, 0.0f);
}

// CSc09Controller::OnSceneInit (172C48): the settings, the animations of the scene
void Sc09Controller::onSceneInit() {
	FPController::onSceneInit();
	_numToWin = 3;
	_hangerCount = 4;
	_hangerStep = 75;
	_ballSpeed = 0.12f;
	_hangerSpeedK = 0.05f;
	readSettingsXml();
	_gulper = _scene->findAniObjectById(ANI_GLOTATEL, 0);
	_spitter = _scene->findAniObjectById(ANI_PLEVATEL, 0);
	_grit = _scene->findAniObjectById(ANI_GRIT_9, 0);
}

// CSc09Controller::OnKeyUp (172CB0): W wins the arcade, Q skips it
void Sc09Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
	if (!controllerRunsSceneLogic())
		return;
	if (key == 87)
		doWinArcade();
	else if (key == 81)
		skipArcade();
}

// CSc09Controller::GetCursorType (172CD8): the lift, the arrow of the ladder, the shooting
int Sc09Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	CursorController *cursor = g_ngi->_inputController;
	if (cursor->getInteractHitObjectId() == PIC_SC9_LADDER_R) {
		if ((float)hero()->getCenter().y < 350.0f)
			return 2;
		return 4;
	}
	if (hero()->_statics && hero()->_statics->_staticsId == ST_MAN9_SHOOT) {
		if (_spitter->hit((int)cursor->_hotSceneX, (int)cursor->_hotSceneY))
			return 1;
	}
	return FPController::getCursorType(x, y);
}

// CSc09Controller::UpdateScroll (172D68)
void Sc09Controller::updateScroll() {
	if (!controllerRunsSceneLogic()) {
		FPController::updateScroll();
		return;
	}
	const float targetX = (float)_spitter->getCenter().x - 10.0f;
	const float targetY = (float)_spitter->getCenter().y;
	if (fabsf(targetX - (float)hero()->getCenter().x) > 20.0f || fabsf((float)(targetY + 145.0f) - (float)hero()->getCenter().y) > 20.0f) {
		if (_follow != nullptr) {
			FPController::updateScroll();
			return;
		}
	}
	if (_spitter->_flags & 4) {
		_follow = hero();
		_targetX = 0;
	}
}

// CSc09Controller::OnUpdate (172E0C): the hangers and the balls move in steps of 41 ms
void Sc09Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	if (!hero()->_movement && hero()->_statics && hero()->_statics->_staticsId == ST_MAN9_SHOOT)
		_shootIdle += elapsed;
	if ((uint32)_shootIdle > 9999) {
		doStopShoot();
		if (_arcadeStarted) {
			warnOnce("CFlurryEventManager (the analytics events of the arcade: lose_count) is not ported");
			_arcadeStarted = false;
		}
	}
	_updateTime += elapsed;
	while ((uint32)_updateTime > 41) {
		_updateTime -= 41;
		updateVisuns(41);
		countloopVisuns(41);
		countBallFlight(41);
	}
	if (_dragIndex >= 0) {
		_shootIdle = 0;
		updateDragVisun();
	}
	if (_flyAway && !_gulper->_movement) {
		_skipArcade = false;
		doFlyAway();
	}
	if (_skipArcade && !_gulper->_movement && (_gulper->_flags & 4))
		skipArcade();
	if (!_gulperPresent) {
		if (!_gulper->_movement)
			_gulper->_flags &= ~4;
	}
}

// CSc09Controller::OnRender (173920): the arcade interface over the scene
void Sc09Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		g_ngi->arcadeInterface().render();
	renderPassage();
}

// CSc09Controller::OnMouseLKeyDown (173110): a hanger is grabbed
bool Sc09Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyDown(id, x, y);
	_dragIndex = -1;
	if (!getGameLoaderInteractionController()->_enabled)
		return FPController::onMouseLKeyDown(id, x, y);
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	bool grabbed = false;
	for (uint i = 0; i < _hangers.size(); i++) {
		Visunchik &hanger = _hangers[i];
		if (hanger.ani == hit) {
			_dragIndex = i;
			_dragPhase = hanger.phase;
			_dragMaxPhase = hanger.phase;
			_dragStartX = x;
			_dragStartY = y;
			hanger.damping = 0.99f;
			hanger.timer = 0;
			g_ngi->playSound(SND_9_018, 0);
			grabbed = true;
			break;
		}
	}
	updateVisuns(0);
	if (!grabbed)
		return FPController::onMouseLKeyDown(id, x, y);
	return true;
}

// CSc09Controller::OnMouseLKeyUp (1731DC)
bool Sc09Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);
	_touching = false;
	_dragged = false;
	const int oldDragIndex = _dragIndex;
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	bool handled = false;
	if (hit) {
		if ((uint16)hit->_id == ANI_VISUNCHIK) {
			for (uint i = 0; i < _hangers.size(); i++) {
				if (_hangers[i].ani == hit) {
					if (_hangers[i].ani->getCurFrame() == 18)
						_hangers[i].ani->setStatic(ST_VSN_RIGHT);
				}
			}
			handled = true;
		}
	}
	_dragIndex = -1;

	bool feed = false;
	bool done = false;
	if (hit) {
		// the whole word of the original (+12) is compared: the copy number is 0
		if (hit->_id == ANI_GLOTATEL && hit->_copyId == 0) {
			feed = true;
			done = true;
		} else if (hit->_id == ANI_PLEVATEL && hit->_copyId == 0) {
			_shootIdle = 0;
			doStartShoot();
			handled = true;
			feed = true;
			done = true;
		}
	}
	if (!done) {
		if (hero()->_statics && hero()->_statics->_staticsId == ST_MAN9_SHOOT) {
			if (_spitter->hit((int)x, (int)y))
				doShoot();
		}
		if (canInterruptManQueue()) {
			Interact *under = findInteractionUnderCursor();
			if (_onLadder) {
				if (under) {
					bool other = false;
					if (under->_actionName != "INT_282")
						other = under->_actionName != "INT_281";
					if (other) {
						const bool opened = g_ngi->getStateId(sO_RightStairs_9) == g_ngi->getStateValue(sO_RightStairs_9, sO_IsOpened);
						if (!opened)
							runInteractionWithMouse("INT_234", x, y);
						else
							runInteractionWithMouse("INT_232", x, y);
						handled = true;
					}
				}
			} else if (under) {
				bool ladder = true;
				if (under->_actionName != "INT_282")
					ladder = under->_actionName == "INT_281";
				if (ladder) {
					const bool opened = g_ngi->getStateId(sO_RightStairs_9) == g_ngi->getStateValue(sO_RightStairs_9, sO_IsOpened);
					if (opened) {
						runInteractionWithMouse("INT_230", x, y);
						handled = true;
					}
				}
			}
		}
	}

	bool activate = false;
	if (g_ngi->getStateId(sO_Pipe_9) == g_ngi->getStateValue(sO_Pipe_9, sO_WithJug))
		activate = feed && !g_ngi->_taskManager->isTaskClosed("FEED_GLOTATEL_SC9");
	if (activate)
		g_ngi->_taskManager->activateTask("FEED_GLOTATEL_SC9");
	if (!handled && oldDragIndex == -1)
		return FPController::onMouseLKeyUp(id, x, y);
	return handled;
}

// CSc09Controller::OnMessage (1735DC)
void Sc09Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC9_SHOWBALL") {
		doShowBall();
	} else if (message == "MSG_SC9_EATBALL") {
		doEatBall();
	} else if (message == "MSG_SC9_PLVCLICK") {
		doStartShoot();
	} else if (message == "MSG_SC9_FLOWN") {
		_gulperPresent = false;
		doUpdatePath();
	} else if (message == "MSG_TOLADDER" || message == "MSG_FROMLADDER") {
		_onLadder = message == "MSG_TOLADDER";
		setWeights("INT_230", "INT_232", message);
		setWeights("INT_233", "INT_234", message);
	} else if (message == "MSG_CMN_WINARCADE") {
		doWinArcade();
	} else if (message == "MSG_SC9_STARTTIOTIA") {
		doStartTiotia();
	} else if (message == "MSG_SC4_HIDEBOOT") {
		AniObject *boot = _scene->findAniObjectById(ANI_SC9_BOOT, 0);
		if (boot)
			boot->_flags &= ~4;
	} else if (message == "MSG_SC9_RESETBHVR") {
		_scene->_behaviorController->resetTimer(ANI_MAN);
	} else if (message == "MSG_BREAK_GRIT") {
		if (interactionCommandNum("INT_238") != -1) {
			AniObject *grit = _scene->findAniObjectById(ANI_GRIT_9, 0);
			if (grit) {
				if (grit->_movement)
					grit->setCurFrame(9, true);
				else
					grit->startMovement(MV_GRT9_FALL, 0, -1);
			}
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc09Controller::OnHide (173894)
void Sc09Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	warnOnce("CFPController::FlurryArcadeClean (the analytics events of the arcade) is not ported");
	_arcadeStarted = false;
	hideAction(_scene, ANI_TIOTIA, 0);
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		doStopShoot();
	g_ngi->_hintManager->hideHint(_scene);
	for (uint i = 0; i < _hangers.size(); i++) {
		AniObject *ani = _hangers[i].ani;
		if (ani->_copyId != 0)
			ani->unloadMovements();
	}
	FPController::onHide();
}

} // End of namespace NGI

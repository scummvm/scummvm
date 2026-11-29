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
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/arcadeinterface.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc27controller.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

namespace {

// the marks of the subsystems that are not ported: once per kind
void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

// CAniObject::MoveToStatic (F1B0C) is not ported (the instant chain of linked movements, tracking/entities.csv "pending"); like the other ported controllers
// the object is put into the statics (SetStatic)
void moveToStatic(AniObject *ani, int staticsId) {
	warnOnce("CAniObject::MoveToStatic (CSc27Controller: SetStatic is used)");
	ani->setStatic(staticsId);
}

// CMessageQueue::Interrupt (10C882) = CMessageQueue::Stop (10C838): not ported
void interruptQueue(MessageQueue *queue) {
	warnOnce("CMessageQueue::Interrupt (CSc27Controller)");
}

// StopMovement(false) (slot 152), then the object's queue is interrupted (slot 64)
void stopMovementAndQueue(AniObject *ani) {
	ani->stopMovement();
	MessageQueue *queue = ani->getMessageQueue();
	if (queue)
		interruptQueue(queue);
}

// CBehaviorController::OnSetQueue (F3774): CBehaviorAni::Stop, not ported
void behaviorOnSetQueue(AniObject *ani) {
	warnOnce("CBehaviorController::OnSetQueue (CBehaviorAni::Stop, CSc27Controller)");
}

// CAniObject::GetCurFrame (F112C): -1 without a movement
int getCurFrame(const AniObject *ani) {
	if (ani->_movement)
		return ani->_movement->_curFrame;
	return -1;
}

// CAniObject::SetCurFrame (F0C76): only the movement of the object steps (CMovement::SetCurFrame, EFB00). The two flags of the original (a3 = `flag` is kept in
// CMovement +63, a4 is always 0 here and reaches CMovement::SetFrame, which then runs the command of every phase that it steps over) are not modelled by
// Movement::setCurFrame
void setCurFrame(AniObject *ani, int frame, bool flag) {
	(void)flag;
	if (ani->_movement)
		ani->_movement->setCurFrame(frame);
}

// CCommand(5) with "msg": the message goes to the controllers by its name (CScene::Message), to the scene handlers by its id
Command *messageCommand(const char *name) {
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(name, id);
	Command *command = new Command(0, kCmdMessage, id, 0, 0, 0, 0, 0, 0, 0);
	command->_messageName = name;
	command->_excFlags |= 3;
	return command;
}

// CCommand(3, 1) with "aniId", "moveId" and "copy": START_MOVEMENT that the queue waits for
Command *movementCommand(const AniObject *ani, int movementId) {
	Command *command = new Command(ani->_id, kCmdStartMovement, movementId, 0, 0, 0, 1, 0, 0, 0);
	command->_param = ani->_copyId;
	command->_excFlags |= 2;
	return command;
}

// a double from its two words (the constants of GenerateTest are read from the code)
double doubleFromWords(uint32 high, uint32 low) {
	const uint64 bits = ((uint64)high << 32) | low;
	double value;
	memcpy(&value, &bits, sizeof(value));
	return value;
}

// word_2D534E: movement of the rack ANI_BITAHANDLER from ST_BTH_5 .. ST_BTH_1 (odd entries are 0)
const int kRackMovements[9] = {
	MV_BTH_5_4, 0, MV_BTH_4_3, 0, MV_BTH_3_2, 0, MV_BTH_2_1, 0, MV_BTH_1_0
};

} // End of anonymous namespace

// sc_27_settings.xml (CSc27Controller::ReadSettingsXml): BETS and MAN, missing values keep OnShow's
class Sc27SettingsParser : public Common::XMLParser {
public:
	explicit Sc27SettingsParser(Sc27Controller *controller) : _controller(controller) {}

private:
	Sc27Controller *_controller;

	CUSTOM_XML_PARSER(Sc27SettingsParser) {
		XML_KEY(SETTINGS)
			XML_KEY(BETS)
				XML_PROP(frameDelayK, false)
				XML_PROP(shootParamMult, false)
				XML_PROP(shootParamAdd, false)
				XML_PROP(frict, false)
				XML_PROP(frict2, false)
				XML_PROP(minVel, false)
				XML_PROP(numBets, false)
				XML_PROP(numBetsToWin, false)
			KEY_END()
			XML_KEY(MAN)
				XML_PROP(frameDelayK, false)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_SETTINGS(ParserNode *) { return true; }

	bool parserCallback_BETS(ParserNode *node) {
		_controller->_shootParamMult = (float)atof(node->values.getValOrDefault("shootParamMult", "2.5").c_str());
		_controller->_shootParamAdd = (float)atof(node->values.getValOrDefault("shootParamAdd", "8.0").c_str());
		_controller->_friction = (float)atof(node->values.getValOrDefault("frict", "0.035").c_str());
		_controller->_friction2 = (float)atof(node->values.getValOrDefault("frict2", "0.4").c_str());
		_controller->_minVelocity = (float)atof(node->values.getValOrDefault("minVel", "0.5").c_str());
		_controller->_numBets = atoi(node->values.getValOrDefault("numBets", "5").c_str());
		_controller->_numBetsToWin = atoi(node->values.getValOrDefault("numBetsToWin", "3").c_str());
		return true;
	}

	bool parserCallback_MAN(ParserNode *node) {
		_controller->_frameDelayK = (float)atof(node->values.getValOrDefault("frameDelayK", "1.0").c_str());
		return true;
	}
};

// CSc27Controller::CSc27Controller (189E08)
Sc27Controller::Sc27Controller(int sceneId) : FPController(sceneId), _tutorial("ARCADE_TUTORIAL_27") {
}

// CSc27Controller::~CSc27Controller (189DA8): RemoveCopies left out, the scene destroys the objects
Sc27Controller::~Sc27Controller() {
}

// CSc27Controller::CanSwipeMan (188148): not while the arcade runs
bool Sc27Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);
	return !_arcadeRunning;
}

// CSc27Controller::CanShowHelp (188152): not while the arcade runs
bool Sc27Controller::canShowHelp() {
	if (!controllerRunsSceneLogic())
		return FPController::canShowHelp();
	return !_arcadeRunning;
}

// CSc27Controller::CleanXml (18815C)
void Sc27Controller::cleanXml() {
	_tutorial = "ARCADE_TUTORIAL_27";
}

// CSc27Controller::TestCollision (188198): the two bets touch (radii of the flattened ellipse)
bool Sc27Controller::testCollision(int first, int second) {
	const double angle = atan2(_bets[first]._y - _bets[second]._y, _bets[first]._x - _bets[second]._x);
	const double cosine = cos(angle);
	const double sine = sin(angle);
	const double radius = sqrt(cosine * cosine + sine * sine * 0.5 * 0.5);
	const double dx = _bets[first]._x - _bets[second]._x;
	const double dy = _bets[first]._y - _bets[second]._y;
	return sqrt(dx * dx + dy * dy) < radius * 27.0 + radius * 27.0;
}

// CSc27Controller::ManNextFunc (1882D0): every 83 ms the hero is drawn back one frame, up to 5
void Sc27Controller::manNextFunc(uint32 elapsed) {
	const int timer = elapsed + _manTimer;
	if (timer > 83) {
		_manTimer = timer - 83;
		int frame = getCurFrame(hero());
		bool flag = false;
		if (!_maxPhase) {
			if (frame > 4) {
				_maxPhase = true;
			} else {
				_manTimer = 0;
				frame = frame + 1;
				flag = true;
			}
		}
		_arrowScale = (float)(frame - 6) / 5.0f + 0.7f;
		setCurFrame(hero(), frame, flag);
	} else {
		_manTimer = timer;
	}
}

// CSc27Controller::StartDrag (188338)
void Sc27Controller::startDrag(float x, float y) {
	_dragStartX = x;
	_dragStartY = y;
	_aiming = true;
	_maxPhase = false;
	_manTimer = 0;
}

// CSc27Controller::CheckTutorial (188360): arcade tutorial, once the scene is alone on the stack
void Sc27Controller::checkTutorial() {
	if (_tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 1)
		return;
	if (!g_ngi->_tutorialManager->activateTutorial(_tutorial))
		_tutorial = "UNDEF";
}

// CSc27Controller::SwitchMaid (1883F0): with the swab she goes to the other side of the vent
void Sc27Controller::switchMaid() {
	if (g_ngi->getStateId(sO_Maid) == g_ngi->getStateValue(sO_Maid, sO_WithSwab)) {
		if (_maid->_movement || _maid->getMessageQueue()) {
			stopMovementAndQueue(_maid);
			behaviorOnSetQueue(_maid);
		}
		moveToStatic(_maid, ST_MID_SWAB2);
		_scene->runQueue(QU_MID_SWITCH, 3);
	}
}

// CSc27Controller::SwitchMaidBack (1884AC)
void Sc27Controller::switchMaidBack() {
	if (g_ngi->getStateId(sO_Maid) == g_ngi->getStateValue(sO_Maid, sO_WithSwab)) {
		if (_maid->_movement || _maid->getMessageQueue()) {
			stopMovementAndQueue(_maid);
			behaviorOnSetQueue(_maid);
		}
		moveToStatic(_maid, ST_MID_SWAB);
		_scene->runQueue(QU_MID_SWITCHBACK, 3);
	}
}

// CSc27Controller::DoPushButton (188568): no bets left, the driver pushes the button
void Sc27Controller::doPushButton() {
	if (g_ngi->getStateId(sO_Driver) == g_ngi->getStateValue(sO_Driver, sO_WithSteering)) {
		if (!_driver->_movement || _driver->getMessageQueue())
			stopMovementAndQueue(_driver);
		moveToStatic(_driver, ST_DRV_VENT);
		_scene->runQueueWithAni(QU_DRV_PUSHBUTTON, _driver, 2);
	} else {
		if (!_driver->_movement || _driver->getMessageQueue())
			stopMovementAndQueue(_driver);
		moveToStatic(_driver, ST_DRV_SITNOVENT);
		_scene->runQueueWithAni(QU_DRV_PUSHBUTTON_NOVENT, _driver, 2);
	}
	_buttonPushed = true;
}

// CSc27Controller::OnTakeVent (188658)
void Sc27Controller::onTakeVent() {
	if (g_ngi->getStateId(sO_Maid) == g_ngi->getStateValue(sO_Maid, sO_WithSwab)) {
		if (!_maid->_movement || _maid->getMessageQueue()) {
			stopMovementAndQueue(_maid);
			_takeVent = false;
			moveToStatic(_maid, ST_MID_SWAB2);
			_scene->runQueueWithAni(QU_MID_CLEANVENT, _maid, 3);
		}
	}
}

// CSc27Controller::TestHit (188710): highlights the bets in the hit zone, updates the counter
bool Sc27Controller::testHit(int index) {
	const bool hit = _hitZone->hit((int)_bets[index]._x, (int)_bets[index]._y);
	AniObject *ani = _bets[index]._ani;
	if (hit) {
		if (ani->_statics->_staticsId == ST_BTA_NORM && !ani->_movement) {
			ani->setStatic(ST_BTA_HILITE);
			g_ngi->arcadeInterface().incCounter();
		}
	} else if (ani->_statics->_staticsId == ST_BTA_HILITE && !ani->_movement) {
		ani->setStatic(ST_BTA_NORM);
		g_ngi->arcadeInterface().decCounter();
	}
	return hit;
}

// CSc27Controller::DoWipe (1887C8): bets still on screen are swept to the lower right
void Sc27Controller::doWipe() {
	if (g_ngi->arcadeInterface().getState() == ArcadeInterface::kShown)
		g_ngi->arcadeInterface().scrollOut();

	for (uint i = 0; i < _bets.size(); ++i) {
		if (_bets[i]._x < 800.0) {
			_bets[i]._angle = atan2(520.0 - _bets[i]._y, 800.0 - _bets[i]._x);
			_bets[i]._power = _bets[i]._power + 1.0;
		}
	}
}

// CSc27Controller::GetCursorTypeTop (188888): -1 unless a bet is under the cursor, none at the hero
int Sc27Controller::getCursorTypeTop(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorTypeTop(x, y);
	const bool noCursor = !g_ngi->_inputController->isObjectHit(ANI_BITA) || _nextBet != nullptr;
	return -(int)noCursor;
}

// CSc27Controller::UpdateDrag (1888B0): the frame of the hero follows the finger (6 .. 11)
void Sc27Controller::updateDrag() {
	int frame = (int)((_dragStartX - g_ngi->_inputController->_hotSceneX) / 20.0f + 6.0f);
	if (frame <= 5)
		frame = 6;
	else if (frame > 11)
		frame = 11;
	if (hero()->_movement)
		setCurFrame(hero(), frame, false);
}

// CSc27Controller::MakeCollision (188908): two bets push each other, slightly random directions
void Sc27Controller::makeCollision(int first, int second) {
	Bet &a = _bets[first];
	Bet &b = _bets[second];
	if (a._power == 0.0)
		return;

	const double direction = atan2(b._y - a._y, b._x - a._x);
	const double angleA = (double)random31() / 2147483647.0 * 0.03 - 0.015 + direction;
	const double powerA = a._power;
	const double deltaA = a._angle - angleA;
	const double pushAx = powerA * cos(deltaA) * (double)(((int)(b._x - a._x) >> 31) | 1);
	const double pushAy = powerA * sin(deltaA) * (double)(((int)(b._y - a._y) >> 31) | 1);
	a._powerCos = a._powerCos - pushAx * 1.1;
	a._powerSin = a._powerSin - pushAy * 1.1;

	const double directionB = atan2(a._y - b._y, a._x - b._x);
	const double randomB = (double)random31();
	const double powerB = b._power;
	const double deltaB = b._angle - (randomB / 2147483647.0 * 0.03 - 0.015 + directionB);
	const double pushBx = powerB * cos(deltaB) * (double)(((int)(a._x - b._x) >> 31) | 1);
	const double pushBy = powerB * sin(deltaB) * (double)(((int)(a._y - b._y) >> 31) | 1);
	b._powerCos = b._powerCos - pushBx * 1.1;
	b._powerSin = b._powerSin - pushBy * 1.1;

	const double cosine = cos(angleA);
	const double sine = sin(angleA);
	const double radius = sqrt(cosine * cosine + sine * sine * 0.5 * 0.5);
	const double dx = a._x - b._x;
	const double dy = a._y - b._y;
	const double distance = sqrt(dx * dx + dy * dy);
	const double angleOfA = a._angle;
	const double cosDelta = cos(angleA - angleOfA);
	const double cosOfA = cos(angleOfA);
	const double shift = (radius * 27.0 + radius * 27.0 - distance) / cosDelta + 1.0;
	a._x = a._x - cosOfA * shift;
	a._y = a._y - sin(a._angle) * shift;

	a._powerCos = a._powerCos + pushBx * 0.64;
	if (a._x <= 500.0)
		a._powerSin = 0.0;
	else
		a._powerSin = a._powerSin + pushBy * 0.64;
	a._angle = atan2(a._powerSin, a._powerCos);
	a._power = sqrt(a._powerCos * a._powerCos + a._powerSin * a._powerSin);

	b._powerCos = b._powerCos + pushAx * 0.64;
	if (b._x <= 500.0)
		b._powerSin = 0.0;
	else
		b._powerSin = b._powerSin + pushAy * 0.64;
	b._angle = atan2(b._powerSin, b._powerCos);
	b._power = sqrt(b._powerCos * b._powerCos + b._powerSin * b._powerSin);

	g_ngi->playSound(SND_27_026, 0);
}

// CSc27Controller::StopDrag (188EF8): the throw, strength is the frame he was drawn back to
void Sc27Controller::stopDrag() {
	_aiming = false;
	_maxPhase = false;
	_manTimer = 0;
	_manAnimating = false;
	const int frame = getCurFrame(hero());
	_launchPhase = frame - 6;
	int throwFrame = 27 - frame;
	if (throwFrame > 19)
		throwFrame = 20;
	else if (throwFrame <= 13)
		throwFrame = 14;
	g_ngi->playSound(SND_27_044, 0);
	_powerArrow->_flags &= ~4;
	_arrowScale = 0.7f;
	_powerArrow->_scaleX = 0.7f;
	_powerArrow->_scaleY = 1.0f;
	setCurFrame(hero(), throwFrame, true);
	warnOnce("CHintManager::SetHideCondition (CSc27Controller::StopDrag)");
}

// CSc27Controller::ShowNextBet (188F88)
void Sc27Controller::showNextBet() {
	if (_nextBet) {
		_nextBet->setStatic(ST_BTA_NORM);
		_nextBet->setCenter(Common::Point(186, 527));
		_nextBet->_z = 5;
		_nextBet->_flags |= 4;
	} else {
		// CLogger::WriteLog
		warning("ShowNextBet: m_pNextBet == 0");
	}
	_batHandler->_z = 985;
	PictureObject *pipe = _scene->findPictureObjectById(PIC_SC27_LTRUBA, 0);
	pipe->_z = 940;
}

// CSc27Controller::DoWin (18903C): the driver gives the vent, the controls are free again
void Sc27Controller::doWin() {
	// Flurry events (analytics) are not ported
	_startEvent = true;
	g_ngi->arcadeInterface().scrollOut();
	if (!_driver->_movement || _driver->getMessageQueue())
		stopMovementAndQueue(_driver);
	moveToStatic(_driver, ST_DRV_VENT);
	_scene->runQueueWithAni(QU_DRV_GIVEVENT, _driver, 2);
	_arcadeRunning = false;
	_scene->_motionController->activate();
	getGameLoaderInteractionController()->enable();
	_scene->_behaviorController->enableAllQueuesForAni(hero(), 1);
	warnOnce("CHintManager::HideHint (CSc27Controller)");
	warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc27Controller)");
}

// CSc27Controller::DoWinArcade (189174): MSG_CMN_WINARCADE and the key W
void Sc27Controller::doWinArcade() {
	if (g_ngi->getStateId(sO_Driver) == g_ngi->getStateValue(sO_Driver, sO_WithSteering)) {
		_aiming = false;
		_manTimer = 0;
		_manAnimating = false;
		hero()->setStatic(ST_MAN_RIGHT);
		doWin();
	}
}

// CSc27Controller::DoTakeBet (189200): MV_MAN27_THROWBET runs to the frame ManNextFunc stops at
void Sc27Controller::doTakeBet(MessageQueue *queue) {
	if (_startEvent) {
		// CFPController::FlurryArcadeStart "ANI_BET": analytics, not ported
	}
	if (!_arcadeRunning)
		warnOnce("CHintManager::ShowHint (CSc27Controller::DoTakeBet)");
	_startEvent = false;
	warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc27Controller)");
	hero()->startMovement(MV_MAN27_THROWBET, 0, -1);
	hero()->getMovement(MV_MAN27_THROWBET)->_loopDelay = 83 * (int)_frameDelayK;
	_scene->_motionController->deactivate();
	getGameLoaderInteractionController()->disable();
	_scene->_behaviorController->enableAllQueuesForAni(hero(), 0);
	_maxPhase = false;
	_nextBet->_flags &= ~4;
	_arcadeRunning = true;
	_manAnimating = true;
}

// CSc27Controller::SkipArcade (1892DC): the arcade ends when no bet moves any more
void Sc27Controller::skipArcade() {
	if (!controllerRunsSceneLogic()) {
		FPController::skipArcade();
		return;
	}
	g_ngi->arcadeInterface().scrollOut();
	if (_movingBets != 0) {
		_skipArcade = true;
	} else {
		_skipArcade = false;
		_aiming = false;
		_manTimer = 0;
		_manAnimating = false;
		_nextBet = nullptr;
		hero()->setStatic(ST_MAN_RIGHT);
		if (!_driver->_movement || _driver->getMessageQueue()) {
			stopMovementAndQueue(_driver);
		}
		if (g_ngi->getStateId(sO_Driver) == g_ngi->getStateValue(sO_Driver, sO_WithSteering)) {
			moveToStatic(_driver, ST_DRV_VENT);
			_scene->runQueueWithAni(QU_DRV_GIVEVENT, _driver, 2);
		}
		_arcadeRunning = false;
		_scene->_motionController->activate();
		getGameLoaderInteractionController()->enable();
		_scene->_behaviorController->enableAllQueuesForAni(hero(), 1);
		warnOnce("CHintManager::HideHint (CSc27Controller)");
		warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc27Controller)");
		// CFPController::FlurryArcadeSkip "ANI_BET": analytics, not ported
		_startEvent = true;
	}
}

// CSc27Controller::PrepareNextBet (189434): next spare bet and rack count down, or lost
void Sc27Controller::prepareNextBet(int highlighted) {
	if (_spareBets.empty() || _skipArcade) {
		_nextBet = nullptr;
		return;
	}

	_nextBet = _spareBets.front();
	_spareBets.pop_front();
	PictureObject *pipe = _scene->findPictureObjectById(PIC_SC27_LTRUBA, 0);
	pipe->_z = 987;

	const uint rack = _batHandler->_statics->_staticsId - ST_BTH_5;
	if (rack <= 8 && kRackMovements[rack] != 0) {
		const int movementId = kRackMovements[rack];
		MessageQueue *queue = new MessageQueue(_scene, true, 1); // CMessageQueue(scene, 1, 1)
		queue->_interruptState = 2; // SetIntState(2)
		_batHandler->_z = 985;
		queue->addCommandToEnd(movementCommand(_batHandler, movementId));
		queue->addCommandToEnd(messageCommand("MSG_SC27_CLICKBET"));
		// CScene::RunQueue(queue, 4, 0): added to the scene and run, the object does not get it
		if (!queue->run(nullptr)) {
			delete queue;
			// CLogger::WriteLog
			warning("sc27::PrepareNextBet: m_scene->RunQueue() returned false!");
		}
	} else {
		_scene->runQueue(QU_SC27_RESTARTBETS, 2);
		_scene->_motionController->activate();
		getGameLoaderInteractionController()->enable();
		_scene->_behaviorController->enableAllQueuesForAni(hero(), 1);
		_arcadeRunning = false;
		warnOnce("CHintManager::HideHint (CSc27Controller)");
		warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc27Controller)");
		// Flurry events (analytics) are not ported
	}
}

// CSc27Controller::DoRestart (1897A8): the bets that fell are put back, the next one is made ready
void Sc27Controller::doRestart() {
	// Flurry events (analytics) are not ported
	_wiping = false;
	for (uint i = 0; i < _fallenBets.size(); ++i) {
		_fallenBets[i]._ani->_flags &= ~4;
		_spareBets.push_back(_fallenBets[i]._ani);
	}
	_fallenBets.clear();
	prepareNextBet(0);
	_buttonPushed = false;
}

// CSc27Controller::OnStopAll (18989C): won, or the driver pushes the button, or next bet
void Sc27Controller::onStopAll() {
	if (!_wiping) {
		if (!_buttonPushed) {
			int highlighted = 0;
			for (uint i = 0; i < _bets.size(); ++i)
				highlighted += _bets[i]._ani->_statics->_staticsId == ST_BTA_HILITE;
			if (highlighted >= _numBetsToWin) {
				if (g_ngi->getStateId(sO_Driver) == g_ngi->getStateValue(sO_Driver, sO_WithSteering)) {
					doWin();
					warnOnce("CAchievementsManager::AddActivatingCounter ACHIEVEMENT_ARCADE_27 (CSc27Controller::OnStopAll)");
					switchMaidBack();
					return;
				}
			}
			if (_spareBets.empty()) {
				doPushButton();
				warnOnce("CAchievementsManager::BlockActivatingCounter ACHIEVEMENT_ARCADE_27 (CSc27Controller::OnStopAll)");
				// Flurry events (analytics) are not ported
				switchMaidBack();
				return;
			}
			prepareNextBet(highlighted);
		}
	}
	switchMaidBack();
}

// CSc27Controller::OnBetClick (189B88): MSG_SC27_CLICKBET: the hero walks to (181, 456), takes it
void Sc27Controller::onBetClick(MessageQueue *queue) {
	const Common::Point betCenter = _nextBet->getCenter();
	if (betCenter.x != 186 || betCenter.y != 527)
		return;

	if (g_ngi->arcadeInterface().getState() == ArcadeInterface::kHidden) {
		g_ngi->arcadeInterface().init(145.0f, -100.0f, 64.0f, 0.0f, 3, 0, true);
		g_ngi->arcadeInterface().scrollIn();
	}

	bool mirror;
	Common::Point heroCenter = hero()->getCenter();
	if (ABS(181.0f - heroCenter.x) > 3.0f) {
		mirror = false;
	} else {
		heroCenter = hero()->getCenter();
		if (ABS(456.0f - heroCenter.y) > 3.0f) {
			mirror = false;
		} else if (hero()->_movement) {
			mirror = false;
		} else {
			mirror = hero()->_statics->_staticsId == ST_MAN_RIGHT;
			if (mirror) {
				doTakeBet(queue);
				return;
			}
		}
	}

	MessageQueue *started = mctlStartMove(181, 456, true, ST_MAN_RIGHT, mirror);
	if (started)
		started->addCommandToEnd(messageCommand("MSG_SC27_CLICKBET"));
}

// CSc27Controller::RemoveCopies (189D00): the copies of the bets leave the scene
void Sc27Controller::removeCopies() {
	for (Common::List<AniObject *>::iterator it = _spareBets.begin(); it != _spareBets.end(); ++it) {
		AniObject *ani = *it;
		if (ani->_copyId != 0) {
			_scene->removeAni(ani);
			delete ani;
		}
	}
	_spareBets.clear();

	for (uint i = 0; i < _fallenBets.size(); ++i) {
		AniObject *ani = _fallenBets[i]._ani;
		if (ani->_copyId != 0) {
			_scene->removeAni(ani);
			delete ani;
		}
	}
	_fallenBets.clear();

	for (uint i = 0; i < _bets.size(); ++i) {
		AniObject *ani = _bets[i]._ani;
		if (ani->_copyId != 0) {
			_scene->removeAni(ani);
			delete ani;
		}
	}
	_bets.clear();
}

// CSc27Controller::DoShootBet (18A010): MSG_SC27_STARTBET: the bet flies from the hero
void Sc27Controller::doShootBet(AniObject *ani) {
	Bet bet;
	bet._ani = ani;
	bet._power = (float)((float)_launchPhase * _shootParamMult + _shootParamAdd);
	bet._powerCos = bet._power;
	bet._powerSin = bet._power * 0.0;
	Common::Point center = hero()->getCenter();
	bet._x = center.x;
	center = hero()->getCenter();
	const double angle = bet._angle;
	const double centerY = center.y;
	const double power = bet._power;
	const double x = power * cos(angle) + 42.0 + bet._x;
	bet._x = x;
	bet._y = power * sin(angle) + 63.0 + centerY;
	ani->setCenter(Common::Point((int)x, (int)bet._y));
	ani->_flags |= 4;
	_bets.push_back(bet);
	switchMaid();
}

// CSc27Controller::TestFall (18A148): a bet over the floor edge falls (MV_BTA_FALL) or is gone
bool Sc27Controller::testFall(int index) {
	const double x = _bets[index]._x;
	const double edge = (_bets[index]._y - 458.0) * 64.0 / 132.0 + 734.0;
	if (x <= edge)
		return false;

	AniObject *ani = _bets[index]._ani;
	if (x - edge > 15.0 || ani->_statics->_staticsId == ST_BTA_FALL) {
		ani->_z = 946;
		_fallenBets.push_back(_bets[index]);
		_bets.remove_at(index);
	} else if (!ani->_movement) {
		ani->startMovement(MV_BTA_FALL, 0, -1);
	}
	return true;
}

// CSc27Controller::RecalcBets (18A258): one step of the bets on the floor and of the fallen ones
void Sc27Controller::recalcBets() {
	const int oldMoving = _movingBets;
	_lostBets = 0;
	_movingBets = 0;

	for (int i = 0; i < (int)_bets.size(); ++i) {
		_bets[i]._x = _bets[i]._x + cos(_bets[i]._angle) * _bets[i]._power;
		_bets[i]._y = _bets[i]._y + sin(_bets[i]._angle) * _bets[i]._power;
		_bets[i]._ani->setCenter(Common::Point((int)_bets[i]._x, (int)_bets[i]._y));
		_bets[i]._ani->_z = (int)(600.0 - _bets[i]._y);

		float friction;
		if (cos(_bets[i]._angle) >= 0.0 || _bets[i]._x >= 362.0)
			friction = _friction;
		else
			friction = _friction2;
		_bets[i]._power = _bets[i]._power - _bets[i]._power * friction;
		_bets[i]._powerCos = _bets[i]._power * cos(_bets[i]._angle);
		_bets[i]._powerSin = _bets[i]._power * sin(_bets[i]._angle);
		if (_bets[i]._power >= _minVelocity) {
			++_movingBets;
		} else {
			_bets[i]._power = 0.0;
		}

		testHit(i);
		if (!testFall(i)) {
			if (!_wiping) {
				for (int j = 0; j < (int)_bets.size(); ++j) {
					if (i != j) {
						if (testCollision(i, j))
							makeCollision(i, j);
					}
				}
			}
		}
	}

	for (uint j = 0; j < _fallenBets.size(); ++j) {
		if (_fallenBets[j]._y >= 700.0) {
			++_lostBets;
		} else {
			_fallenBets[j]._x = _fallenBets[j]._x + _fallenBets[j]._powerCos;
			_fallenBets[j]._y = _fallenBets[j]._y + _fallenBets[j]._powerSin;
			_fallenBets[j]._ani->setCenter(Common::Point((int)_fallenBets[j]._x, (int)_fallenBets[j]._y));
			_fallenBets[j]._powerSin = _fallenBets[j]._powerSin + 1.0;
		}
	}

	if (oldMoving != _movingBets && _movingBets == 0)
		onStopAll();
	if (_wiping && _lostBets == _numBets)
		doRestart();
}

// CSc27Controller::GenerateTest (18A560): two bets for a collision test (nothing calls it)
void Sc27Controller::generateTest() {
	Bet first;
	first._ani = _scene->findAniObjectById(ANI_BITA, 1);
	first._power = doubleFromWords(0x402E0000, 0);
	first._angle = 0.0;
	first._x = doubleFromWords(0x40590000, 0);
	first._y = doubleFromWords(0x40731000, 0);
	first._powerCos = doubleFromWords(0x402E0000, 0);
	first._powerSin = 0.0;
	first._ani->setCenter(Common::Point(100, 305));
	first._ani->_flags |= 4;
	_bets.push_back(first);

	Bet second;
	second._ani = _scene->findAniObjectById(ANI_BITA, 2);
	second._power = doubleFromWords(0x402E0000, 0);
	second._angle = doubleFromWords(0xC00921FB, 0x544486E0);
	second._x = doubleFromWords(0x4085E000, 0);
	second._y = doubleFromWords(0x40727000, 0);
	second._powerCos = doubleFromWords(0xC02E0000, 0);
	second._powerSin = doubleFromWords(0x3DE50ACF, 0x743C301D);
	second._ani->setCenter(Common::Point(700, 295));
	second._ani->_flags |= 4;
	_bets.push_back(second);
}

// CSc27Controller::ReadSettingsXml (18A6A0)
void Sc27Controller::readSettingsXml() {
	Sc27SettingsParser settings(this);
	if (!settings.loadFile("data/sc_27_settings.xml") || !settings.parse())
		warning("Could not read sc_27_settings.xml");
}

// CSc27Controller::OnShow (18A810): after CFPController::OnShow only the camera margins and offsets
void Sc27Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (!controllerRunsSceneLogic())
		return;

	g_ngi->_taskManager->deactivateTask("GET_TO_CURLING_SC25");
	if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
		g_ngi->_taskManager->activateTask("GET_VENTIL_SC27");
	g_ngi->_taskManager->visitScene(_scene->_sceneId);

	_shootParamMult = 2.5f;
	_shootParamAdd = 8.0f;
	_frameDelayK = 1.0f;
	_friction = 0.035f;
	_friction2 = 0.4f;
	_minVelocity = 0.5f;
	_numBets = 5;
	_numBetsToWin = 3;
	_arrowScale = 0.7f;
	readSettingsXml();

	_hitZone = _scene->findPictureObjectById(PIC_SC27_HITZONE2, 0);
	_driver = _scene->findAniObjectById(ANI_VODILLA, 0);
	_maid = _scene->findAniObjectById(ANI_MAID, 0);
	_powerArrow = _scene->findPictureObjectById(PIC_POWER_ARROW, 0);
	_powerArrow->_rotation = 0;
	_powerArrow->_scaleX = _arrowScale;
	_powerArrow->_scaleY = 1.0f;
	_powerArrow->setPosition(Common::Point(220, 450)); // SetPos(220, 450, z): the z stays
	const Common::Point arrowCenter = _powerArrow->getCenter();
	_arrowCenterX = arrowCenter.x;
	_arrowCenterY = arrowCenter.y;

	_batHandler = _scene->findAniObjectById(ANI_BITAHANDLER, 0);
	_batHandler->setStatic(ST_BTH_4);
	_batHandler->setCenter(Common::Point(58, 513));
	_arcadeRunning = false;

	AniObject *bet = _scene->findAniObjectById(ANI_BITA, 0);
	_nextBet = bet;
	for (int i = 0; i < _numBets - 1; ++i) {
		AniObject *copy = new AniObject(bet);
		_spareBets.push_back(copy);
		_scene->addAni(copy, true);
		copy->_flags &= ~4;
	}
	showNextBet();

	_aiming = false;
	_maxPhase = false;
	_wiping = false;
	_buttonPushed = false;
	_manAnimating = false;
	_takeVent = false;
	_lostBets = 0;
	_movingBets = 0;
	_launchPhase = 0;
	_startEvent = true;

	if (g_ngi->getStateId(sO_Maid) == g_ngi->getStateValue(sO_Maid, sO_WithSwab)) {
		moveToStatic(_maid, ST_MID_SWAB2);
	} else if (g_ngi->getStateId(sO_Maid) == g_ngi->getStateValue(sO_Maid, sO_WithBroom)) {
		moveToStatic(_maid, ST_MID_BROOM);
	} else if (g_ngi->getStateId(sO_Maid) == g_ngi->getStateValue(sO_Maid, sO_WithSpade)) {
		moveToStatic(_maid, ST_MID_SPADE);
	}
}

// CSc27Controller::OnHide (18AB74)
void Sc27Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	// CFPController::FlurryArcadeClean "ANI_BET" and the lose events: analytics, not ported
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		g_ngi->arcadeInterface().scrollOut();
	warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc27Controller)");
	removeCopies();
	warnOnce("CHintManager::HideHint (CSc27Controller)");
	FPController::onHide();
}

// CSc27Controller::OnKeyUp (18ADB8): keys W (win) and Q (skip), test builds
void Sc27Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
	if (!controllerRunsSceneLogic())
		return;
	if (key == 87)
		doWinArcade();
	else if (key == 81)
		skipArcade();
}

// CSc27Controller::GetCursorType (18ADDE): throw cursor while drawn back, else pointer on the hero
int Sc27Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (_aiming)
		return 114;
	if (g_ngi->_inputController->isObjectHit(ANI_MAN) && _maxPhase)
		return 1;
	return FPController::getCursorType(x, y);
}

// CSc27Controller::OnUpdate (18AE1C)
void Sc27Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	if (_aiming)
		updateDrag();
	if (_wiping) {
		doWipe();
		if (!hero()->_movement) {
			if (hero()->_statics->_staticsId == ST_MAN_RIGHT)
				hero()->startMovement(MV_MAN27_FLOW, 0, -1);
		}
	}
	if (_manAnimating)
		manNextFunc(elapsed);
	if (_takeVent)
		onTakeVent();
	recalcBets();
	if (_skipArcade)
		skipArcade();
}

// CSc27Controller::OnMouseLKeyDown (18AEB8): touching the drawn back hero starts the aiming
bool Sc27Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	const bool result = FPController::onMouseLKeyDown(id, x, y);
	if (!result && controllerRunsSceneLogic() && _maxPhase) {
		if (g_ngi->_inputController->isObjectHit(hero()))
			startDrag(x, y);
	}
	return result;
}

// CSc27Controller::OnMouseLKeyUp (18AEF4): the finger is up: the throw
bool Sc27Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	const bool result = FPController::onMouseLKeyUp(id, x, y);
	if (!result && controllerRunsSceneLogic() && _aiming)
		stopDrag();
	return result;
}

// CSc27Controller::OnRender (18AF14): arcade interface and the throw arrow
void Sc27Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
	if (!controllerRunsSceneLogic())
		return;
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		g_ngi->arcadeInterface().render();
	if (_powerArrow && _aiming && _manAnimating) {
		_powerArrow->_scaleX = _arrowScale;
		_powerArrow->_scaleY = 1.0f;
		_powerArrow->setCenter(Common::Point((int)_arrowCenterX, (int)_arrowCenterY));
	}
}

// CSc27Controller::OnMessage (18AF7C)
void Sc27Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC27_STARTBET") {
		if (_nextBet)
			doShootBet(_nextBet);
	} else if (message == "MSG_SC27_CLICKBET") {
		if (_nextBet)
			onBetClick(queue);
	} else if (message == "MSG_SC27_STARTWIPE") {
		_wiping = true;
		g_ngi->playSound(SND_27_027, 0);
	} else if (message == "MSG_SC27_SHOWNEXTBET") {
		showNextBet();
	} else if (message == "MSG_SC27_HANDLERTOFRONT") {
		_batHandler->_z = 100;
	} else if (message == "MSG_SC27_TAKEVENT") {
		_takeVent = true;
	} else if (message == "MSG_CMN_WINARCADE") {
		doWinArcade();
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI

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
#include "ngi/objects.h"
#include "ngi/anihandler.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/arcadeinterface.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc11controller.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

namespace {

// constants of the compiled code, digits as in the decompile (the doubles are not the exact pi)
const double kPi = 3.14159265358979;
const double kHalfPi = 1.570796326794895;
const double kAngleStep = 0.017453292519943278;
// largest angle that still hits the pipe (60 degrees), largest one of a lost swing (105)
const double kHitAngle = 1.0471975511965967;
const double kLoseAngle = 1.8325957145940441;
// the rotation of an object that hangs straight down (the float 1.5707964f of the code)
const float kRotationDown = 1.5707964f;

// the glue of what is not ported: one warning for every place
void stubOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

// CRender +8 + +24: the widescreen margin (+8 is 0 here)
float renderMargin() {
	return (float)g_ngi->_wideOfs;
}

// CCommand(MESSAGE) with the parameters "msg" and "param" as the XML loader makes it
Command *messageCommand(const char *name, const char *param = nullptr) {
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(name, id);
	Command *command = new Command(0, kCmdMessage, id, 0, 0, 0, 0, 0, 0, 0);
	command->_messageName = name;
	command->_args["msg"] = name;
	if (param) {
		command->_args["param"] = param;
	}
	command->_excFlags = 2;
	return command;
}

// CInteractionController::FindInteraction(name, 0, 0): looked up by objects, the name is checked
Interact *findInteractionByName(const char *name, int objectId) {
	Interact *interaction = getGameLoaderInteractionController()->findInteraction(objectId, ANI_MAN, 0);
	if (interaction && interaction->_actionName == name) {
		return interaction;
	}
	return nullptr;
}

// CScene::RunQueue(scene, queue, state, 0): the scene takes the queue (CScene::AddQueue) and runs it, the state 4 keeps the one of the queue
void runQueueObject(Scene *scene, MessageQueue *queue, int state) {
	queue->_scene = scene;
	if (state != 4) {
		queue->_interruptState = state;
	}
	if (!queue->run(nullptr)) {
		delete queue;
	}
}

// sc_11_settings.xml (CSc11Controller::ReadSettingsXml)
class Scene11SettingsParser : public Common::XMLParser {
public:
	float _swingK = 3.0f;
	float _minAngle = 70.0f;
	float _maxAngle = 80.0f;
	float _minSpeed = 16.0f;

private:
	CUSTOM_XML_PARSER(Scene11SettingsParser) {
		XML_KEY(SETTINGS)
			XML_KEY(SWING)
				XML_PROP(swingK, false)
			KEY_END()
			XML_KEY(WIN)
				XML_PROP(minAngle, false)
				XML_PROP(maxAngle, false)
				XML_PROP(minSpeed, false)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_SETTINGS(ParserNode *) {
		return true;
	}

	bool parserCallback_SWING(ParserNode *node) {
		_swingK = (float)atof(node->values.getValOrDefault("swingK", "3.0").c_str());
		return true;
	}

	bool parserCallback_WIN(ParserNode *node) {
		_minAngle = (float)atof(node->values.getValOrDefault("minAngle", "70.0").c_str());
		_maxAngle = (float)atof(node->values.getValOrDefault("maxAngle", "80.0").c_str());
		_minSpeed = (float)atof(node->values.getValOrDefault("minSpeed", "16.0").c_str());
		return true;
	}
};

} // End of anonymous namespace

// CSc11Controller::CSc11Controller (174158)
Sc11Controller::Sc11Controller(int sceneId) : FPController(sceneId), _tutorial("PREV_ARCADE_TUTORIAL_11") {
	_arcadeRunning = false;
	_field344 = 0;
	_field348 = 0;
	_field352 = 0;
	_field356 = 1;
	_font = g_ngi->getFont("dbg.xml");
	_skipArcade = false;
}

// CSc11Controller::CleanXml (1740CC)
void Sc11Controller::cleanXml() {
	_tutorial = "PREV_ARCADE_TUTORIAL_11";
}

// CSc11Controller::CanSwipeMan (1740BC): byte +12 of the motion controller (+16)
bool Sc11Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic()) {
		return FPController::canSwipeMan(x, y);
	}
	return _scene->_motionController->_isEnabled;
}

// CSc11Controller::CanShowHelp (1740C2)
bool Sc11Controller::canShowHelp() {
	return !_arcadeRunning;
}

// CSc11Controller::SwingNextFunc (1742B8): the old version of the swing, nothing calls it
void Sc11Controller::swingNextFunc(AniObject *ani) {
	const float oldRotation = ani->_rotation;
	float rotation = oldRotation + (_oldSwingSpeed * 0.5f);
	if (rotation < 0.0f) {
		_oldSwingSpeed = 0.0f;
		rotation = 0.0f;
	}
	if ((double)rotation > kPi) {
		rotation = 3.1415927f;
		_oldSwingSpeed = 0.0f;
	}
	if (((double)oldRotation < kHalfPi || (double)rotation >= kHalfPi) && ((double)oldRotation >= kHalfPi || (double)rotation < kHalfPi)) {
		if ((double)rotation > kHalfPi) {
			_oldSwingSpeed = _oldSwingSpeed - 1.0f;
		} else if ((double)rotation < kHalfPi) {
			_oldSwingSpeed = _oldSwingSpeed + 1.0f;
		}
	} else {
		if (_oldSwingSpeed > 1.0f) {
			_oldSwingSpeed = _oldSwingSpeed - 1.0f;
		} else if (_oldSwingSpeed < -1.0f) {
			_oldSwingSpeed = _oldSwingSpeed + 1.0f;
		} else {
			_oldSwingSpeed = 0.0f;
		}
	}
	++_swingCounter;
	ani->_rotation = rotation;
}

// CSc11Controller::DoEncline (1743E0): the man leans to the first side
void Sc11Controller::doEncline() {
	_swingMan->setStatic(ST_MAN11_SWING_1);
	_swingDirection = 1;
	_swingMaxAngle = 4;
	_swingOldAngle = fabs(_swingAngle) * 0.12 / 1.6 + 0.12;
}

// CSc11Controller::DoDecline (174448): the man leans to the other side
void Sc11Controller::doDecline() {
	_swingMan->setStatic(ST_MAN11_SWING_2);
	_swingDirection = 2;
	_swingMaxAngle = -1;
	_swingOldAngle = -(fabs(_swingAngle) * 0.12 / 1.6 + 0.12);
}

// CSc11Controller::DoUncline (1744B0): the man sits straight
void Sc11Controller::doUncline() {
	_swingMan->setStatic(ST_MAN11_SWING_0);
	_swingDirection = 0;
	_swingMaxAngle = 1;
	_swingOldAngle = 0.0;
}

// CSc11Controller::OnArcadeClick (1744F0): BTN_ARROW_LEFT_RIGHT, the side the man leans to
void Sc11Controller::onArcadeClick() {
	int side = 1;
	if (_swingDirection != 2 && (_swingDirection == 1 || (double)_swing->_rotation <= kHalfPi)) {
		side = 2;
	}
	_swingDirectionPrevTurn = side;
}

// CSc11Controller::DoSwingerJumpdown (174534)
void Sc11Controller::doSwingerJumpdown() {
	_scene->runQueue(QU_SWR_JUMPDOWN, 2);
	_swingerSwinging = false;
	_swingerStands = true;
	_swingerEdge = (int)(float)_scene->_x;
}

// CSc11Controller::LeaveSwing (174590): the man leaves the swing, the empty swing takes its place
void Sc11Controller::leaveSwing() {
	if (_swingDirection != 0) {
		doUncline();
	}
	_swingMan->stopMovement();
	_swingMan->_flags &= ~4;
	_swing->_flags |= 4;
	_swing->setStatic(ST_KCH_STATIC);
	_swing->setCenter(Common::Point(691, 218));
	_swing->_z = 20;
	_swing->_rotation = _swingMan->_rotation;
	_swingInertia = 0.03;
}

// CSc11Controller::TryHitMan (174618): the man is hit by the swing when he stands at x 345 .. 355
void Sc11Controller::tryHitMan() {
	if ((float)hero()->getCenter().x > 345.0f) {
		if ((float)hero()->getCenter().x < 355.0f) {
			hero()->setStatic(ST_MAN_RIGHT);
			_scene->runQueueWithAni(QU_SC11_MANFALL, hero());
		}
	}
}

// CSc11Controller::DoShowSwing (174698)
void Sc11Controller::doShowSwing() {
	_swing->setStatic(ST_KCH_STATIC);
	_swing->setCenter(Common::Point(691, 218));
	_swing->_z = 20;
	_swing->_flags |= 4;
	_swing->_rotation = kRotationDown;
	g_ngi->setState(sO_Swingie, g_ngi->getStateValue(sO_Swingie, sO_IsStandingInBoots));
	g_ngi->_taskManager->deactivateTask("GET_SWING_SC11");
	g_ngi->_taskManager->activateTask("FIND_EXIT_SWING_SC11");
}

// CSc11Controller::DoMoveSwinger (174784): the uncle in the boots sits down when scrolled away
void Sc11Controller::doMoveSwinger() {
	if (g_ngi->getStateId(sO_Swingie) == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInBoots)) {
		_swingerSwinging = false;
		_swingerStands = false;
		_swinger->setStatic(ST_SWR_SIT);
		_swinger->setCenter(Common::Point(144, 389));
		g_ngi->setState(sO_Swingie, g_ngi->getStateValue(sO_Swingie, sO_IsSitting));
	}
}

// CSc11Controller::CheckTutorial (17485C): ARCADE_TUTORIAL_11 when the uncle is not swinging
void Sc11Controller::checkTutorial() {
	if (_tutorial == "UNDEF") {
		return;
	}
	if (g_ngi->_sceneStack.size() != 1) {
		return;
	}
	if (g_ngi->_tutorialManager->activateTutorial(_tutorial)) {
		return;
	}
	const Common::String previous = _tutorial;
	if (_tutorial != "PREV_ARCADE_TUTORIAL_11") {
		_tutorial = "UNDEF";
	}
	if (previous != _tutorial) {
		checkTutorial();
	}
}

// CSc11Controller::SwingNextFunc2 (174940): one physics step of the swing for an object
void Sc11Controller::swingNextFunc2(AniObject *ani) {
	const double angle = _swingAngle;
	const float oldRotation = ani->_rotation;
	float rotation = (float)(angle * kPi / (double)_swingK + kHalfPi);
	if (rotation < 0.0f) {
		rotation = 0.0f;
	}
	if ((double)rotation > kPi) {
		rotation = 3.1415927f;
	}
	const double oldAngle = _swingOldAngle;
	_swingAngleDiff = (angle - oldAngle) * -490.00000000000006;
	if (_skipArcade) {
		_swingSpeed = _swingSpeed + (_swingAngleDiff + _swingAngleDiff) * 0.0042;
	} else {
		_swingSpeed = _swingAngleDiff * 0.0042 + _swingSpeed - (_swingAngleDiff * 0.0042 + _swingSpeed) * _swingInertia;
	}
	const double newAngle = angle + _swingSpeed * 0.0042;
	if (newAngle < -1.5) {
		_swingSpeed = 0.0;
		_swingAngle = -1.5;
		_swingAngleDiff = 0.0;
	} else {
		_swingAngle = newAngle;
	}
	if (_swingAngle > 1.5) {
		_swingSpeed = 0.0;
		_swingAngle = 1.5;
		_swingAngleDiff = 0.0;
	}
	if ((double)fabsf((float)_swingMaxAngle - rotation) < kAngleStep && _swingSpeed != 0.0) {
		if (fabs(_swingSpeed) < 2.5) {
			_swingSpeed = 0.0;
			_swingAngleDiff = 0.0;
			_swingAngle = oldAngle;
		}
	}
	++_swingCounter;
	if (_arcadeRunning) {
		if ((uint32)_hintCounter <= 720) {
			++_hintCounter;
		}
	}
	if (_swingSpeed != 0.0) {
		const int oldInt = (int)oldRotation;
		const bool newSide = (double)rotation - kHalfPi >= 0.0;
		const bool oldSide = (double)oldInt - kHalfPi >= 0.0;
		if (newSide != oldSide && _arcadeRunning) {
			// the sound of the swing passing the middle: SND_11_031 going back, SND_11_020 going forth
			if ((float)oldInt >= rotation) {
				const Sound *playing = g_ngi->findSound(SND_11_031);
				if (!(playing && playing->isPlaying())) {
					g_ngi->stopAllSoundInstances(SND_11_020);
					g_ngi->playSound(SND_11_031, 0);
				}
			} else {
				const Sound *playing = g_ngi->findSound(SND_11_020);
				if (!(playing && playing->isPlaying())) {
					g_ngi->stopAllSoundInstances(SND_11_031);
					g_ngi->playSound(SND_11_020, 0);
				}
			}
		}
	}
	ani->_rotation = rotation;
}

// CSc11Controller::DoRestartMan (174C50): the man stands up after the jump
void Sc11Controller::doRestartMan() {
	_scene->runQueueWithAni(QU_SC11_RESTARTMAN, hero(), 2);
	getGameLoaderInteractionController()->_enabled = true;
	_scene->_motionController->activate();
}

// CSc11Controller::OnCloseUpsell (174C78)
void Sc11Controller::onCloseUpsell() {
	doRestartMan();
	_scrollToTube = false;
	_field267 = false;
}

// CSc11Controller::DoPutBoot (174C8C): the second boot is only put when the first one is there
void Sc11Controller::doPutBoot() {
	if (_boots->_flags & 4) {
		if (_boots->_statics->_staticsId != ST_BTS11_ONE) {
			return;
		}
		getGameLoaderInteractionController()->_enabled = false;
		_scene->_motionController->deactivate();
		_scene->_behaviorController->enableAllQueuesForAni(_scene->findAniObjectById(ANI_MAN, 0), 0);
		_scene->runQueueWithAni(QU_SC11_PUTBOOT2, hero(), 2);
	} else {
		_scene->runQueueWithAni(QU_SC11_PUTBOOT1, hero(), 2);
	}
}

// CSc11Controller::HideButtons (174CE8): the arcade buttons slide out (GUI positions are integers)
void Sc11Controller::hideButtons(uint32 elapsed) {
	stubOnce("CSc11Controller::HideButtons/UpdateButtons: the positions of GuiElement are integers, the original has floats (the steps of 0.15 per millisecond are truncated)");
	if (_leftRightButton->_visible) {
		const float width = (float)_leftRightButton->_size.x;
		float x = (float)_leftRightButton->_pos.x;
		_leftRightButton->setPos(Common::Point((int)(x - (float)((float)elapsed * 0.15f)), 495));
		x = (float)_leftRightButton->_pos.x;
		if (x < (-width - renderMargin())) {
			_leftRightButton->hide();
		}
	}
	if (_jumpButton->_visible) {
		float x = (float)_jumpButton->_pos.x;
		const int screenWidth = g_ngi->gameWidth();
		_jumpButton->setPos(Common::Point((int)(x + (float)((float)elapsed * 0.15f)), 495));
		x = (float)_jumpButton->_pos.x;
		if (x > (renderMargin() + (float)screenWidth)) {
			_jumpButton->hide();
		}
	}
}

// CSc11Controller::UpdateButtons (174E10): the buttons slide in while the arcade runs, else out
void Sc11Controller::updateButtons(uint32 elapsed) {
	if (!_arcadeRunning || _skipArcade) {
		hideButtons(elapsed);
		return;
	}
	stubOnce("CSc11Controller::HideButtons/UpdateButtons: the positions of GuiElement are integers, the original has floats (the steps of 0.15 per millisecond are truncated)");
	if (_leftRightButton->_visible) {
		const float x = (float)_leftRightButton->_pos.x;
		const float limit = 50.0f - renderMargin();
		if (x >= limit) {
			_leftRightButton->setPos(Common::Point((int)limit, 495));
		} else {
			_leftRightButton->setPos(Common::Point((int)(x + (float)((float)elapsed * 0.15f)), 495));
		}
	} else {
		const float width = (float)_leftRightButton->_size.x;
		const float x = (-width) - 50.0f;
		_leftRightButton->setPos(Common::Point((int)(x - renderMargin()), 495));
		_leftRightButton->show();
	}
	const int screenWidth = g_ngi->gameWidth();
	if (_jumpButton->_visible) {
		const float width = (float)_jumpButton->_size.x;
		const float x = (float)_jumpButton->_pos.x;
		const float limit = ((float)screenWidth - width) - 50.0f;
		if (x <= (renderMargin() + limit)) {
			_jumpButton->setPos(Common::Point((int)(renderMargin() + limit), 495));
		} else {
			_jumpButton->setPos(Common::Point((int)(x - (float)((float)elapsed * 0.15f)), 495));
		}
	} else {
		_jumpButton->setPos(Common::Point((int)(renderMargin() + ((float)screenWidth + 50.0f)), 495));
		_jumpButton->show();
	}
}

// CSc11Controller::DoRetire (175000): the arcade is lost at once, the man jumps from the swing
void Sc11Controller::doRetire() {
	_arcadeRunning = false;
	_hint->_flags &= ~4;
	_scrollToTube = false;
	_field267 = false;
	g_ngi->_aniHandler->detachAllObjects();
	g_ngi->_aniHandler->attachObject(hero()->_id);
	getGameLoaderInteractionController()->_enabled = true;
	_scene->_motionController->activate();
	_swingAngleDiff = 0.0;
	_swingSpeed = 0.0;
	_swingOldAngle = 0.0;
	_swingAngle = 0.0;
	_swingMan->_flags &= ~4;
	_swing->setStatic(ST_KCH_STATIC);
	_swing->setCenter(Common::Point(691, 218));
	_swing->_z = 20;
	_swing->_flags |= 4;
	hero()->_flags |= 4;
	hero()->setStatic(ST_MAN11_SWING);
	// CVisibleObject::SetPos(685, 373, z): the z of the hero stays
	hero()->setPosition(Common::Point(685, 373));
	hero()->startMovement(MV_MAN11_JUMPFROMSWING, 0, -1);
	_follow = hero();
	stubOnce("CHintManager::HideHint (CSc11Controller::DoRetire, DoWinArcade, OnRButtonDown, SkipArcade, OnHide): the hints are not ported");
	stubOnce("CBaseSettings::SetSaving (CSc11Controller): saving is not switched off and on during the arcade");
}

// CSc11Controller::DoWinArcade (175128): the key W of the original; SC_5 through TrubaUp
void Sc11Controller::doWinArcade() {
	if (_arcadeRunning) {
		_arcadeRunning = false;
		leaveSwing();
		g_ngi->_gameLoader->setScene(SC_5, TrubaUp);
		stubOnce("CHintManager::HideHint (CSc11Controller::DoRetire, DoWinArcade, OnRButtonDown, SkipArcade, OnHide): the hints are not ported");
		stubOnce("CBaseSettings::SetSaving (CSc11Controller): saving is not switched off and on during the arcade");
	}
}

// CSc11Controller::StartArcade (175170): the man is on the swing and the arcade starts
void Sc11Controller::startArcade() {
	// CFPController::FlurryArcadeStart("ANI_SWINGER"): the analytics events are not ported
	ArcadeInterface &arcade = g_ngi->arcadeInterface();
	if (arcade.getState() == ArcadeInterface::kHidden) {
		arcade.init(380.0f, -100.0f, 64.0f, 0.0f, 1, 0, true);
		arcade.scrollIn();
	}
	stubOnce("CBaseSettings::SetSaving (CSc11Controller): saving is not switched off and on during the arcade");
	_arcadeRunning = true;
	_scene->_motionController->deactivate();
	getGameLoaderInteractionController()->_enabled = false;
	_follow->_flags &= ~4;
	_swingCounter = 0;
	_swingInertia = 0.01;
	_swing->_flags &= ~4;
	_swing->stopMovement();
	hero()->stopMovement();
	hero()->_flags &= ~4;
	_swingMan->_flags |= 4;
	_swingMan->_z = 20;
	_swingMan->setStatic(ST_MAN11_SWING_0);
	_swingMan->setCenter(Common::Point(691, 218));
	_swingMan->_rotation = kRotationDown;
	_targetX = (1150.0f - ((float)_scene->_x + (float)g_ngi->gameWidth())) + renderMargin();
	g_ngi->_aniHandler->detachAllObjects();
	stubOnce("CHintManager::ShowHint / SetHideCondition (CSc11Controller::StartArcade): the hints are not ported");
}

// CSc11Controller::DoJumpToTruba (175308): the man jumps over the pipe, then SC_5
void Sc11Controller::doJumpToTruba() {
	_targetX = 1400.0f - ((float)_scene->_x + (float)g_ngi->gameWidth());
	_scrollToTube = true;
	leaveSwing();
	g_ngi->_aniHandler->detachAllObjects();
	g_ngi->_aniHandler->attachObject(hero()->_id);
	const double angle = _swingAngle;
	const double sine = sin(angle);
	const double cosine = cos(angle);
	hero()->_flags |= 4;
	const float x = (float)(691.0 - sine * 267.0);
	const float y = (float)(cosine * 267.0 + 218.0);
	hero()->setPosition(Common::Point((int)x, (int)y));
	hero()->_z = 10;
	hero()->setStatic(ST_MAN11_STARTJUMP);
	_follow = hero();

	MakeQueueStruct mkQueue;
	mkQueue.ani = hero();
	mkQueue.staticsId2 = ST_MAN_1PIX;
	mkQueue.movementId = MV_MAN11_JUMPHIT;
	mkQueue.cycleCount = 1;
	mkQueue.x1 = 1400;
	mkQueue.y1 = 0;
	mkQueue.destZ = 10;
	mkQueue.flags = 66;
	MessageQueue *queue = g_ngi->_aniHandler->makeRunQueue(&mkQueue);
	if (queue) {
		queue->_interruptState = 2;
		_crySound = SND_11_024;
		Scene *tubeScene = g_ngi->findScene(SC_5);
		AniObject *biglu = tubeScene ? tubeScene->findAniObjectById(ANI_BIGLUK, 0) : nullptr;
		if (biglu && biglu->_statics->_staticsId == ST_BLK_OPEN) {
			if (g_ngi->getStateId(sO_WeirdWacko) == g_ngi->getStateValue(sO_WeirdWacko, sO_WithPlunger)) {
				queue->addCommandToEnd(messageCommand("MSG_SHOW_UPSELL", "2"));
			}
		}
		Command *pause = new Command(0, kCmdPause, 36, 0, 0, 0, 1, 0, 0, 0);
		pause->_args["delay"] = "36";
		pause->_excFlags = 2;
		queue->addCommandToEnd(pause);
		Command *setScene = new Command(SC_5, kCmdSetScene, TrubaUp, 0, 0, 0, 0, 0, 0, 0);
		setScene->_args["scene"] = "SC_5";
		setScene->_args["entr"] = "TrubaUp";
		setScene->_excFlags = 2;
		queue->addCommandToEnd(setScene);
		runQueueObject(_scene, queue, 4);
		if (g_ngi->getStateId(sO_Swingie) == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInCorner)) {
			g_ngi->setState(sO_Swingie, g_ngi->getStateValue(sO_Swingie, sO_IsSitting));
		}
		g_ngi->setState(sO_DudeHasJumped, g_ngi->getStateValue(sO_DudeHasJumped, sO_Yes));
	}
}

// CSc11Controller::SkipArcade (1756D0): the first call marks the arcade as skipped, the physics
// then bring the swing to the winning angle (OnUpdate) and it is called again
void Sc11Controller::skipArcade() {
	if (!controllerRunsSceneLogic()) {
		FPController::skipArcade();
		return;
	}
	g_ngi->arcadeInterface().scrollOut();
	if (_skipArcade) {
		// the analytics events (total_moves, first_move, FlurryArcadeSkip) are not ported
		doJumpToTruba();
		_arcadeRunning = false;
		_hint->_flags &= ~4;
		stubOnce("CHintManager::HideHint (CSc11Controller::DoRetire, DoWinArcade, OnRButtonDown, SkipArcade, OnHide): the hints are not ported");
		_scene->_behaviorController->disableAllMusic();
		stubOnce("CBehaviorController::EnableSound (CSc11Controller): SND_MUS_7 / SND_MUS_11 are not switched on");
		stubOnce("CBaseSettings::SetSaving (CSc11Controller): saving is not switched off and on during the arcade");
	} else {
		_skipArcade = true;
	}
}

// CSc11Controller::DoBumpTruba (1757D8): too early, the man hits the pipe from below
void Sc11Controller::doBumpTruba(double angle) {
	leaveSwing();
	g_ngi->_aniHandler->detachAllObjects();
	g_ngi->_aniHandler->attachObject(hero()->_id);
	const double sine = sin(_swingAngle);
	const double cosine = cos(_swingAngle);
	hero()->_flags |= 4;
	const float x = (float)(691.0 - sine * 267.0);
	const float y = (float)(cosine * 267.0 + 218.0);
	hero()->setPosition(Common::Point((int)x, (int)y));
	hero()->_z = 10;
	hero()->setStatic(ST_MAN11_STARTJUMP);

	MakeQueueStruct mkQueue;
	mkQueue.ani = hero();
	mkQueue.staticsId2 = ST_MAN_1PIX;
	mkQueue.movementId = MV_MAN11_JUMPOVER;
	mkQueue.cycleCount = 1;
	mkQueue.x1 = 1163;
	mkQueue.y1 = 837 - (int)(angle * 153.0);
	mkQueue.flags = 78;
	MessageQueue *queue = g_ngi->_aniHandler->makeRunQueue(&mkQueue);
	if (queue) {
		queue->_interruptState = 2;
		_crySound = SND_11_022;
		queue->addCommandToEnd(messageCommand("MSG_SC11_RESTARTMAN"));
		runQueueObject(_scene, queue, 4);
	}
}

// CSc11Controller::DoMissTruba (175980): too late or too slow, the man hits the wall
void Sc11Controller::doMissTruba(double angle) {
	leaveSwing();
	g_ngi->_aniHandler->detachAllObjects();
	g_ngi->_aniHandler->attachObject(hero()->_id);
	if (angle < 0.0) {
		angle = 0.0;
	} else if (angle > 1.0) {
		angle = 1.0;
	}
	const double sine = sin(_swingAngle);
	const double cosine = cos(_swingAngle);
	hero()->_flags |= 4;
	const float x = (float)(691 - (int)(sine * 267.0));
	const float y = (float)((int)(cosine * 267.0) + 218);
	hero()->setPosition(Common::Point((int)x, (int)y));
	hero()->_z = 0;
	hero()->setStatic(ST_MAN11_STARTJUMP);

	MakeQueueStruct mkQueue;
	mkQueue.ani = hero();
	mkQueue.staticsId2 = ST_MAN_1PIX;
	mkQueue.movementId = MV_MAN11_JUMPHIT;
	mkQueue.cycleCount = 1;
	mkQueue.x1 = (int)(angle * 214.0) + 1017;
	mkQueue.y1 = 700;
	mkQueue.flags = 78;
	MessageQueue *queue = g_ngi->_aniHandler->makeRunQueue(&mkQueue);
	if (queue) {
		queue->_interruptState = 2;
		_crySound = SND_11_022;
		queue->addCommandToEnd(messageCommand("MSG_SC11_RESTARTMAN"));
		runQueueObject(_scene, queue, 4);
	}
}

// CSc11Controller::OnRButtonDown (175B58): the man jumps (BTN_ARROW_JUMP): win, bump or miss
// and speed. The analytics events (FlurryArcadeEnd ...) are not ported.
void Sc11Controller::onRButtonDown() {
	if (!_arcadeRunning) {
		return;
	}
	const float angle = _swingMan->_rotation;
	if (angle < 0.0f || (double)angle >= kHitAngle) {
		if ((double)angle >= kHitAngle) {
			if ((double)angle < kLoseAngle) {
				if (fabs(_swingSpeed) <= (double)_minSpeed) {
					doRetire();
					g_ngi->arcadeInterface().scrollOut();
				}
			}
		}
		return;
	}

	if (angle < _minAngle || angle > _maxAngle || _swingSpeed > (double)_minSpeed) {
		stubOnce("CSc11Controller::OnRButtonDown: CAchievementsManager::BlockActivatingCounter for ACHIEVEMENT_ARCADE_11, the achievements are not ported");
		if (angle >= _minAngle || _swingSpeed < (double)_minSpeed) {
			doMissTruba((double)(float)(angle / _minAngle) * _swingSpeed / (double)_minSpeed);
		} else {
			doBumpTruba((double)(float)(angle / _minAngle));
		}
		g_ngi->arcadeInterface().scrollOut();
	} else {
		stubOnce("CSc11Controller::OnRButtonDown: CAchievementsManager::AddActivatingCounter for ACHIEVEMENT_ARCADE_11, the achievements are not ported");
		g_ngi->arcadeInterface().incCounter();
		doJumpToTruba();
		g_ngi->arcadeInterface().incCounter();
	}
	_arcadeRunning = false;
	_hint->_flags &= ~4;
	stubOnce("CHintManager::HideHint (CSc11Controller::DoRetire, DoWinArcade, OnRButtonDown, SkipArcade, OnHide): the hints are not ported");
	_scene->_behaviorController->disableAllMusic();
	stubOnce("CBehaviorController::EnableSound (CSc11Controller): SND_MUS_7 / SND_MUS_11 are not switched on");
	stubOnce("CBaseSettings::SetSaving (CSc11Controller): saving is not switched off and on during the arcade");
	// the analytics events of a lost arcade are not ported
}

// CSc11Controller::TryPutBoot (1760A0): the hero walks to (348, 498) and puts the boot on
void Sc11Controller::tryPutBoot() {
	if (fabsf(348.0f - (float)hero()->getCenter().x) <= 3.0f) {
		if (fabsf(498.0f - (float)hero()->getCenter().y) <= 3.0f) {
			if (!hero()->_movement && hero()->_statics->_staticsId == ST_MAN_RIGHT) {
				doPutBoot();
				return;
			}
		}
	}
	MessageQueue *started = mctlStartMove(348, 498, true, ST_MAN_RIGHT, false);
	if (started) {
		started->addCommandToEnd(messageCommand("MSG_SC11_PUTBOOT"));
	}
}

// CSc11Controller::DoManToPipe (176190): the hero walks to (158, 524), then INT_070
void Sc11Controller::doManToPipe() {
	const Common::Point center = hero()->getCenter();
	if (getGameLoaderInteractionController()->_enabled) {
		if (fabsf(158.0f - (float)center.x) > 3.0f || fabsf(524.0f - (float)center.y) > 3.0f) {
			MessageQueue *started = mctlStartMove(158, 524, true, ST_MAN_RIGHT, true);
			if (started) {
				started->addCommandToEnd(messageCommand("MSG_SC11_MAN_TO_PIPE"));
				started->_interruptState = 2;
			}
		} else {
			Interact *interaction = findInteractionByName("INT_070", PIC_SC11_LTRUBA);
			if (interaction && interaction->_messageQueue) {
				// CScene::RunQueueWithAni(scene, queue, hero, 2)
				MessageQueue *queue = new MessageQueue(interaction->_messageQueue, 0, 0);
				queue->_scene = _scene;
				queue->_interruptState = 2;
				if (!queue->run(hero())) {
					delete queue;
				}
			}
		}
	}
}

// CSc11Controller::ReadSettingsXml (1762B0): the angles of the file are in degrees
void Sc11Controller::readSettingsXml() {
	Scene11SettingsParser settings;
	if (!settings.loadFile("data/sc_11_settings.xml") || !settings.parse()) {
		warning("Could not read sc_11_settings.xml");
		return;
	}
	_swingK = settings._swingK;
	_minAngle = (float)((double)settings._minAngle * kPi / 180.0);
	_maxAngle = (float)((double)settings._maxAngle * kPi / 180.0);
	_minSpeed = settings._minSpeed;
}

// the tutorial part of OnShow: the arcade tutorial when the uncle is not swinging
void Sc11Controller::setArcadeTutorial() {
	if (_tutorial == "PREV_ARCADE_TUTORIAL_11") {
		const int state = g_ngi->getStateId(sO_Swingie);
		if (state != g_ngi->getStateValue(sO_Swingie, sO_IsSwinging) && state != g_ngi->getStateValue(sO_Swingie, sO_IsSwingingWithBoot)) {
			_tutorial = "ARCADE_TUTORIAL_11";
		}
	}
}

// CSc11Controller::OnShow (176428): camera margins and tutorial, the rest with the scene logic
void Sc11Controller::onShow() {
	FPController::onShow();
	const bool logic = controllerRunsSceneLogic();
	if (logic) {
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId)) {
			g_ngi->_taskManager->activateTask("GET_SWING_SC11");
		}
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
		readSettingsXml();
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!logic) {
		setArcadeTutorial();
		return;
	}

	_swinger = _scene->findAniObjectById(ANI_SWINGER, 0);
	_boots = _scene->findAniObjectById(ANI_BOOTS_11, 0);
	_swingMan = _scene->findAniObjectById(ANI_MAN11, 0);
	_swing = _scene->findAniObjectById(ANI_KACHELI, 0);
	_hint = _scene->findPictureObjectById(PIC_SC11_HINT, 0);
	_hint->_flags &= ~4;
	if (!_leftRightButton) {
		_leftRightButton = _scene->_guiManager->getElement("BTN_ARROW_LEFT_RIGHT");
	}
	if (_leftRightButton->_visible) {
		_leftRightButton->hide();
	}
	if (!_jumpButton) {
		_jumpButton = _scene->_guiManager->getElement("BTN_ARROW_JUMP");
	}
	if (_jumpButton->_visible) {
		_jumpButton->hide();
	}
	_arcadeRunning = false;
	_scrollToTube = false;
	_field267 = false;
	_hintCounter = 0;
	_swingerEdge = 0;
	_crySound = 0;
	_swingAngle = 0.0;
	_swingOldAngle = 0.0;
	_swingSpeed = 0.0;
	_swingAngleDiff = 0.0;
	_swingInertia = 0.01;
	_field276 = 0;
	_oldSwingSpeed = 0.0f;
	_swingCounter = 0;
	_swingCounterPrevTurn = 0;
	_swingDirection = 0;
	_swingDirectionPrevTurn = 0;
	_skipArcade = false;

	const int swingieState = g_ngi->getStateId(sO_Swingie);
	if (swingieState == g_ngi->getStateValue(sO_Swingie, sO_IsSwinging) || swingieState == g_ngi->getStateValue(sO_Swingie, sO_IsSwingingWithBoot)) {
		_swingerSwinging = true;
		_swingerStands = false;
	} else {
		if (swingieState == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInBoots) || swingieState == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInCorner)) {
			_swingerSwinging = false;
			_swingerStands = true;
			_swinger->setStatic(ST_SWR_STAND3);
		} else {
			if (swingieState == g_ngi->getStateValue(sO_Swingie, sO_IsSitting)) {
				g_ngi->setState(sO_Swingie, g_ngi->getStateValue(sO_Swingie, sO_IsSitting));
				_swingerSwinging = false;
				_swingerStands = false;
				_swinger->stopMovement();
				_swinger->setStatic(ST_SWR_SIT);
				_swinger->setCenter(Common::Point(144, 389));
			} else {
				_swingerSwinging = false;
				_swingerStands = false;
				_swinger->stopMovement();
				_swinger->setStatic(ST_SWR_SITBALD);
				_swinger->setCenter(Common::Point(144, 415));
			}
		}
		_boots->_flags &= ~4;
	}

	if (!_swingerSwinging) {
		_swing->setStatic(ST_KCH_STATIC);
		_swing->setCenter(Common::Point(691, 218));
		_swing->_z = 20;
		_swing->_rotation = kRotationDown;
		_swingMan->_flags &= ~4;
		_swing->_flags |= 4;
	}

	if (g_ngi->getStateId(sO_DudeHasJumped) == g_ngi->getStateValue(sO_DudeHasJumped, sO_Yes)) {
		_scene->_behaviorController->disableAllMusic();
		stubOnce("CBehaviorController::EnableSound (CSc11Controller): SND_MUS_7 / SND_MUS_11 are not switched on");
	}

	if (_scene->_currentEntranceId == 0) {
		if (!(hero()->_flags & 4)) {
			hero()->_flags |= 4;
			if (hero()->_statics->_staticsId == ST_MAN11_SWING) {
				hero()->setStatic(ST_MAN_RIGHT);
			}
			hero()->setCenter(Common::Point(493, 522));
			hero()->_z = 10;
		}
	}

	setArcadeTutorial();
	_scene->_behaviorController->enableAllQueuesForAni(_scene->findAniObjectById(ANI_MAN, 0), 1);
}

// CSc11Controller::OnHide (177298): saving on, the arcade interface leaves, left pipe exit off
// until the scene is shown again. The analytics events (FlurryArcadeClean ...) are not ported.
void Sc11Controller::onHide() {
	const bool logic = controllerRunsSceneLogic();
	if (logic) {
		stubOnce("CBaseSettings::SetSaving (CSc11Controller): saving is not switched off and on during the arcade");
		g_ngi->arcadeInterface().scrollOut();
	}
	FPController::onHide();
	if (logic) {
		g_ngi->_exitManager->resetExitIntersect(PIC_SC11_LTRUBA, false);
		stubOnce("CAniObject::UnloadMovement / CPreloadManager::OnUnloadMove (CSc11Controller::OnHide): MV_KCH_MOVE2 is not unloaded");
		stubOnce("CHintManager::HideHint (CSc11Controller::DoRetire, DoWinArcade, OnRButtonDown, SkipArcade, OnHide): the hints are not ported");
	}
}

// CSc11Controller::OnKeyUp (176A98): keys 87 (win) and 81 (skip), for the tests of the original
void Sc11Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
	if (!controllerRunsSceneLogic()) {
		return;
	}
	if (key == 87) {
		if (!_swingerSwinging && !_swingerStands) {
			doWinArcade();
		}
	} else if (key == 81) {
		skipArcade();
	}
}

// CSc11Controller::GetCursorType (176AD0): the key cursor over the swinger with the boot
int Sc11Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic()) {
		return FPController::getCursorType(x, y);
	}
	if (g_ngi->_inputController->isObjectHit(_swinger) && g_ngi->_inputController->getObjectId() == PIC_INV_BOOT) {
		return 102;
	}
	return FPController::getCursorType(x, y);
}

// CSc11Controller::OnUpdate (176B10): buttons, touch commands, physics every 60 ms, the uncle
void Sc11Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	updateButtons(elapsed);
	if (_arcadeRunning) {
		if (_swingCounterPrevTurn > 0 && _swingCounter - _swingCounterPrevTurn > 72) {
			doUncline();
			_swingDirectionPrevTurn = 0;
			_swingCounterPrevTurn = 0;
		}
	}
	if (!_skipArcade) {
		if (_arcadeRunning && _swingDirection != _swingDirectionPrevTurn && _swingCounterPrevTurn > 0 && _swingCounter - _swingCounterPrevTurn > 2) {
			if (_swingDirectionPrevTurn == 1) {
				if (_swingDirection == 0) {
					doEncline();
				} else {
					doUncline();
				}
			} else if (_swingDirectionPrevTurn == 2) {
				if (_swingDirection == 0) {
					doDecline();
				} else {
					doUncline();
				}
			}
			_swingCounterPrevTurn = _swingCounter;
		}
	} else {
		if (_swingSpeed <= 0.0 || _swingSpeed > 1.5) {
			if (_swingSpeed >= -1.5 && _swingSpeed <= 0.0) {
				doDecline();
			}
		} else {
			doEncline();
		}
		if (_swingMan->_rotation >= _minAngle && _swingMan->_rotation <= _maxAngle && _swingSpeed <= (double)_minSpeed) {
			skipArcade();
			_skipArcade = false;
		}
	}

	_swingTimer += elapsed;
	if (_swingTimer > 60) {
		_swingTimer -= 60;
		swingNextFunc2(_swingMan);
		swingNextFunc2(_swing);
		if ((_swing->_flags & 4) && !_swing->_movement) {
			_swing->setCenter(Common::Point(691, 218));
		}
	}

	if (_swingerStands) {
		if ((float)_scene->_x >= 534.0f && _swingerEdge <= 533) {
			doMoveSwinger();
		}
		_swingerEdge = (int)(float)_scene->_x;
	}

	if (!_arcadeRunning && !_swingerSwinging) {
		if (_swingSpeed == 0.0) {
			if (fabs((double)_swing->_rotation - kHalfPi) < kAngleStep) {
				_swing->setStatic(ST_KCH_STATIC);
			}
		}
	}

	if (!_arcadeRunning && _swingerSwinging) {
		if (!_swinger->_movement) {
			if ((_boots->_flags & 4) && _boots->_statics->_staticsId == ST_BTS11_2) {
				doSwingerJumpdown();
			} else {
				_swinger->startMovement(MV_SWR_SWING, 0, -1);
			}
		}
	}
}

// CSc11Controller::OnMouseLKeyUp (176DC0): the boot on the swinger
bool Sc11Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	const bool result = FPController::onMouseLKeyUp(id, x, y);
	if (!controllerRunsSceneLogic()) {
		return result;
	}
	if (!result && !_arcadeRunning && _swingerSwinging) {
		if (g_ngi->_inputController->getInteractHitObject() == _swinger) {
			if (g_ngi->_inputController->getObjectId() == PIC_INV_BOOT) {
				tryPutBoot();
			}
		}
	}
	return result;
}

// CSc11Controller::OnMouseRKeyUp (176E10)
bool Sc11Controller::onMouseRKeyUp(uint32 id, float x, float y) {
	return FPController::onMouseRKeyUp(id, x, y);
}

// CSc11Controller::OnRender (176E18): the arcade interface over the scene
void Sc11Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden) {
		g_ngi->arcadeInterface().render();
	}
}

// CSc11Controller::OnMessage (176E3C)
void Sc11Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC11_SHOWSWING") {
		doShowSwing();
	} else if (message == "MSG_SC11_MANTOSWING") {
		startArcade();
	} else if (message == "MSG_SC11_RESTARTMAN") {
		doRestartMan();
	} else if (message == "MSG_SC11_HITMAN") {
		tryHitMan();
	} else if (message == "MSG_SC11_PUTBOOT") {
		tryPutBoot();
	} else if (message == "MSG_SC11_MANCRY") {
		g_ngi->playSound(_crySound, 0);
		_crySound = 0;
	} else if (message == "MSG_SC11_SITSWINGER") {
		if (g_ngi->getStateId(sO_Swingie) == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInBoots) ||
				g_ngi->getStateId(sO_Swingie) == g_ngi->getStateValue(sO_Swingie, sO_IsStandingInCorner)) {
			g_ngi->setState(sO_Swingie, g_ngi->getStateValue(sO_Swingie, sO_IsSitting));
		}
	} else if (message == "MSG_CMN_WINARCADE") {
		doWinArcade();
	} else if (message == "MSG_DO_START_ARCADE") {
		_swingerSwinging = false;
		_swingerStands = false;
		_swinger->stopMovement();
		_swinger->setStatic(ST_SWR_SITBALD);
		_swinger->setCenter(Common::Point(144, 415));
		_swing->setStatic(ST_KCH_STATIC);
		_swing->setCenter(Common::Point(691, 218));
		_swing->_z = 20;
		_swingMan->_flags &= ~4;
		_swing->_flags |= 4;
	} else if (message == "MSG_SC11_MAN_TO_PIPE") {
		doManToPipe();
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc11Controller::OnGuiEvent (177110): the buttons of the arcade
void Sc11Controller::onGuiEvent(const Common::String &id, const Common::String &event) {
	FPController::onGuiEvent(id, event);
	if (!controllerRunsSceneLogic()) {
		return;
	}
	if (event == "press") {
		if (id == "BTN_ARROW_LEFT_RIGHT") {
			onArcadeClick();
			_swingCounterPrevTurn = _swingCounter;
		} else if (id == "BTN_ARROW_JUMP") {
			onRButtonDown();
		}
	}
}

// CSc11Controller::UpdateScroll (1771A4): the camera follows the arcade targets, or the man to
// the pipe after the jump
void Sc11Controller::updateScroll() {
	if (!controllerRunsSceneLogic()) {
		FPController::updateScroll();
		return;
	}
	bool smooth = _arcadeRunning;
	if (!smooth) {
		// INT_071 (the man jumps to the swing) runs while its current command (+56) is not -1
		stubOnce("CSc11Controller::UpdateScroll: the running state of the queue of the interaction INT_071 (CMessageQueue +56) is not known, it counts as not running");
	}
	_smooth = smooth;
	if (_follow) {
		const Common::Point center = _follow->getCenter();
		_heroCenterX = (float)center.x;
		_heroCenterY = (float)center.y;
		const float sceneX = (float)_scene->_x;
		const int width = g_ngi->gameWidth();
		if (_scrollToTube) {
			const int right = width + (int)sceneX;
			if (_heroCenterX > (float)(right - 300)) {
				_scene->_x = (int)((float)((_heroCenterX - (float)right) + 300.0f) + (float)_scene->_x);
			}
			limitScroll();
		} else if (!_arcadeRunning) {
			FPController::updateScroll();
		}
	}
}

} // End of namespace NGI

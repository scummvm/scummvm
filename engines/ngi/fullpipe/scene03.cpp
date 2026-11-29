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

#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"

#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/statics.h"

#include "ngi/interaction.h"
#include "ngi/behavior.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/font.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/sc03controller.h"
#include "ngi/fullpipe/tutorialmanager.h"
#include "ngi/inventory.h"
#include "ngi/input.h"

namespace NGI {

// the egg states: Windows keeps them under the object, Android under ENUMSTATES (GetLogicStatePtr)
static GameVar *scene03_eggVariable(const char *name) {
	GameVar *v = g_ngi->_gameLoader->_gameVar->getSubVarByName("OBJSTATES")->getSubVarByName(sO_GulpedEggs);

	if (g_ngi->isAndroidFullPipe())
		v = v->getSubVarByName("ENUMSTATES");

	return v->getSubVarByName(name);
}

// Android: hint over the scene with the eggs still needed (CSc03Controller +244 time, +248 text)
static const int kEatenHintDuration = 4000;

// CSc03Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera (the rest is in scene03_initScene)
void Sc03Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	_boot = _scene->findAniObjectById(ANI_SC4_BOOT, 0);
}

// CSc03Controller::IsInventoryEnabled: CTutorialManager::IsTutorialCompleted
bool Sc03Controller::isInventoryEnabled() {
	return g_ngi->_tutorialManager->isTutorialCompleted();
}

// CSc03Controller::OnMouseLKeyDown and OnMouseLKeyUp (1644A0, 164518): after the tutorial of the ladder or of the egg the touch goes nowhere, and
// after the tutorial of the boot only a touch on the boot counts. Then the base class, then CLift::OnButtonDown / OnButtonUp (they stay in
// FPController::onTap and the lift code of the scene, D02/D17).
bool Sc03Controller::tutorialBlocksTouch() const {
	if (_tutorial == "AFTER_TUTORIAL_USE_LADDER" || _tutorial == "AFTER_TUTORIAL_GIVE_EGG")
		return true;
	return _tutorial == "AFTER_TUTORIAL_MAKE_TASK_BOOT" && _boot != g_ngi->_inputController->getHitObject();
}

bool Sc03Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (tutorialBlocksTouch())
		return true;
	return FPController::onMouseLKeyDown(id, x, y);
}

bool Sc03Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (tutorialBlocksTouch())
		return true;
	return FPController::onMouseLKeyUp(id, x, y);
}

bool Sc03Controller::hasEggBootOrEaten() const {
	return g_ngi->_inventory->getItemByName("ANI_INV_EGGBOOT")->_counter > 0 || g_vars->swallowedEgg1->_value.intValue != 0;
}

// CSc03Controller::CheckTutorial (163834): the tutorials of the third scene, MAKE_TASK_BOOT, SEE_INVENTORY, USE_LADDER, GIVE_EGG, LAST: each is
// followed by "AFTER_...", that waits for what the player has to do (the boot, an egg) before the next one is activated
void Sc03Controller::checkTutorial() {
	TutorialManager *manager = g_ngi->_tutorialManager.get();
	if (!manager->isActive()) {
		if (_tutorial != "UNDEF")
			_tutorial = "UNDEF";
		return;
	}
	if (!canInterruptManQueue() || _tutorial == "UNDEF" || g_ngi->_sceneStack.size() != 1)
		return;
	if (manager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	if (_tutorial == "TUTORIAL_MAKE_TASK_BOOT") {
		_tutorial = "AFTER_TUTORIAL_MAKE_TASK_BOOT";
	} else if (_tutorial == "AFTER_TUTORIAL_MAKE_TASK_BOOT") {
		if (g_ngi->_inventory->getItemByName("ANI_INV_BOOT")->_counter > 0 || hasEggBootOrEaten()) {
			manager->findTutorial("TUTORIAL_MAKE_TASK_BOOT")->setState(4);
			_tutorial = "TUTORIAL_SEE_INVENTORY";
		}
	} else if (_tutorial == "TUTORIAL_SEE_INVENTORY") {
		_tutorial = "AFTER_TUTORIAL_SEE_INVENTORY";
	} else if (_tutorial == "AFTER_TUTORIAL_SEE_INVENTORY") {
		g_ngi->_taskManager->showActiveTaskDialog(true);
		_tutorial = "TUTORIAL_USE_LADDER";
	} else if (_tutorial == "TUTORIAL_USE_LADDER") {
		_tutorial = "AFTER_TUTORIAL_USE_LADDER";
	} else if (_tutorial == "AFTER_TUTORIAL_USE_LADDER") {
		if (hasEggBootOrEaten())
			_tutorial = "TUTORIAL_GIVE_EGG";
	} else if (_tutorial == "TUTORIAL_GIVE_EGG") {
		_tutorial = "AFTER_TUTORIAL_GIVE_EGG";
	} else if (_tutorial == "AFTER_TUTORIAL_GIVE_EGG") {
		if (g_ngi->_inventory->getItemByName("ANI_INV_EGGBOOT")->_counter == 0) {
			manager->findTutorial("TUTORIAL_GIVE_EGG")->setState(4);
			_tutorial = "TUTORIAL_LAST";
		}
	} else {
		_tutorial = "UNDEF";
	}
	if (previous != _tutorial)
		checkTutorial();
}

// CSc03Controller::OnRender: a cloud with the text at a fixed place of the screen
void Sc03Controller::onRender(Common::Point) {
	if (g_vars->scene03_hintTimer <= 0 || !g_vars->scene03_hintFont)
		return;

	if (PictureObject *cloud = _scene->findPictureObjectById(23509, 0)) // 0x5BD5
		cloud->_picture->blitTo(g_ngi->_backgroundSurface, Common::Point(500, 200));
	g_vars->scene03_hintFont->drawCentered(g_ngi->_backgroundSurface, Common::Rect(520, 215, 520 + 113, 215 + 71), g_vars->scene03_hintText);
}

static void scene03_showEatenHint(const char *stringId) {
	const Common::Path directory(Common::String("data/res_") + g_ngi->getResourceLocale());
	if (!g_vars->scene03_hintFont) {
		g_vars->scene03_hintFont = new BitmapFont();
		if (!g_vars->scene03_hintFont->load(directory.join("Fonts/task_dlg_19.fnt"))) {
			delete g_vars->scene03_hintFont;
			g_vars->scene03_hintFont = nullptr;
		}
	}

	TextContainer strings;
	strings.load(directory);
	g_vars->scene03_hintText = strings.getText(stringId);
	g_vars->scene03_hintTimer = 0;
}

void NGIEngine::setSwallowedEggsState() {
	g_vars->swallowedEgg1 = scene03_eggVariable(sO_Egg1);
	g_vars->swallowedEgg2 = scene03_eggVariable(sO_Egg2);
	g_vars->swallowedEgg3 = scene03_eggVariable(sO_Egg3);

	g_vars->swallowedEgg1->_value.intValue = 0;
	g_vars->swallowedEgg2->_value.intValue = 0;
	g_vars->swallowedEgg3->_value.intValue = 0;
}

void scene03_initScene(Scene *sc) {
	debugC(1, kDebugSceneLogic, "scene03_initScene()");

#if 0
	Inventory2 *inv = getGameLoaderInventory();
	inv->addItem(ANI_INV_EGGAPL, 1);
	inv->addItem(ANI_INV_EGGDOM, 1);
	inv->addItem(ANI_INV_EGGCOIN, 1);
	inv->addItem(ANI_INV_EGGBOOT, 1);
	inv->addItem(ANI_INV_EGGGLS, 1);
	inv->recalcItemPos();
#endif

	g_vars->scene03_eggeater = sc->findAniObjectById(ANI_EGGEATER, -1);
	g_vars->scene03_domino = sc->findAniObjectById(ANI_DOMINO_3, -1);

	g_vars->swallowedEgg1 = scene03_eggVariable(sO_Egg1);
	g_vars->swallowedEgg2 = scene03_eggVariable(sO_Egg2);
	g_vars->swallowedEgg3 = scene03_eggVariable(sO_Egg3);

	if (g_ngi->isAndroidFullPipe()) {
		uint32 buttonId;
		if (g_ngi->_gameProject->_objectIds.findId("ST_LBN_2N", buttonId))
			g_ngi->lift_setButton(sO_Level2, buttonId);
		// CSc03Controller::OnShow: the hint over the scene is hidden
		g_vars->scene03_hintTimer = -1;
		g_vars->scene03_hintText.clear();
	} else {
		g_ngi->lift_setButton(sO_Level2, ST_LBN_2N);
	}

	g_ngi->lift_init(sc, QU_SC3_ENTERLIFT, QU_SC3_EXITLIFT);

	debugC(2, kDebugSceneLogic, "scene03: egg1: %d egg2: %d egg3: %d", g_vars->swallowedEgg1->_value.intValue,
		g_vars->swallowedEgg2->_value.intValue, g_vars->swallowedEgg3->_value.intValue);
}

void scene03_setEaterState() {
	if (g_ngi->getStateId(sO_EggGulperGaveCoin) == g_ngi->getStateValue(sO_EggGulperGaveCoin, sO_Yes)) {
		if (g_ngi->isAndroidFullPipe()) {
			// CSc03Controller::UpdateBehavior: queues QU_EGTR_SLIMSHOW, QU_EGTR_MD1_SHOW, QU_EGTR_MD2_SHOW
			BehaviorController *behavior = g_ngi->_currentScene->_behaviorController.get();
			if (behavior) {
				behavior->enableMoves(g_vars->scene03_eggeater, QU_EGTR_SLIMSHOW, false);
				behavior->enableMoves(g_vars->scene03_eggeater, QU_EGTR_MD1_SHOW, false);
				behavior->enableMoves(g_vars->scene03_eggeater, QU_EGTR_MD2_SHOW, false);
			}
			return;
		}

		g_ngi->_behaviorManager->enableAni(g_vars->scene03_eggeater, ST_EGTR_SLIM, QU_EGTR_SLIMSHOW, 0);
		g_ngi->_behaviorManager->enableAni(g_vars->scene03_eggeater, ST_EGTR_MID1, QU_EGTR_MD1_SHOW, 0);
		g_ngi->_behaviorManager->enableAni(g_vars->scene03_eggeater, ST_EGTR_MID2, QU_EGTR_MD2_SHOW, 0);
	}
}

int scene03_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_cursorId == PIC_CSR_DEFAULT && g_ngi->_objectIdAtCursor == PIC_SC3_DOMIN && g_vars->scene03_domino) {
		if (g_vars->scene03_domino->_flags & 4)
			g_ngi->_cursorId = PIC_CSR_ITN;
	}

	return g_ngi->_cursorId;
}

void sceneHandler03_eaterFat() {
	debugC(2, kDebugSceneLogic, "scene03: eaterFat");

	g_vars->scene03_eggeater->_flags &= 0xFF7F;

	g_vars->scene03_eggeater->startMovement(MV_EGTR_FATASK, 0, -1);
}

void sceneHandler03_addLastEaten(int item) {
	debugC(2, kDebugSceneLogic, "scene03: swallowEgg");

	if (!g_vars->swallowedEgg1->_value.intValue) {
		g_vars->swallowedEgg1->_value.intValue = item;
		if (g_ngi->isAndroidFullPipe())
			scene03_showEatenHint("STR_SC3_GIVE_ONE_EGG");
		debugC(2, kDebugSceneLogic, "scene03: setting egg1: %d", g_vars->swallowedEgg1->_value.intValue);
	} else if (!g_vars->swallowedEgg2->_value.intValue) {
		g_vars->swallowedEgg2->_value.intValue = item;
		if (g_ngi->isAndroidFullPipe())
			scene03_showEatenHint("STR_SC3_GIVE_TWO_EGG");
		debugC(2, kDebugSceneLogic, "scene03: setting egg2: %d", g_vars->swallowedEgg2->_value.intValue);
	} else if (!g_vars->swallowedEgg3->_value.intValue) {
		g_vars->swallowedEgg3->_value.intValue = item;
		debugC(2, kDebugSceneLogic, "scene03: setting egg3: %d", g_vars->swallowedEgg3->_value.intValue);

		g_ngi->setState(sO_EggGulperGaveCoin, g_ngi->getStateValue(sO_EggGulperGaveCoin, sO_Yes));

		scene03_setEaterState();
	}
}

void sceneHandler03_giveItem(Command *ex) {
	debugC(2, kDebugSceneLogic, "scene03: giveItem");

	if (ex->_parentId == ANI_INV_EGGAPL || ex->_parentId == ANI_INV_EGGDOM ||
		ex->_parentId == ANI_INV_EGGCOIN || ex->_parentId == ANI_INV_EGGBOOT ||
		ex->_parentId == ANI_INV_EGGGLS)
		sceneHandler03_addLastEaten(ex->_parentId);
}

int sceneHandler03_swallowedEgg1State() {
	return g_vars->swallowedEgg1->_value.intValue;
}

void sceneHandler03_giveCoin(Command *ex) {
	debugC(2, kDebugSceneLogic, "scene03: giveCoin");

	MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(ex->_parId);

	if (mq && mq->getCount() > 0) {
		Command *ex0 = mq->getCommandByIndex(0);
		Command *ex1 = mq->getCommandByIndex(1);

		if (sceneHandler03_swallowedEgg1State()) {
			ex0->_cmd = kCmdStartMovement;
			ex1->_cmd = kCmdStartMovement;

			if (g_ngi->usesXMLProject())
				g_ngi->_inventory->removeItem("ANI_INV_COIN", -1);
			else
				getGameLoaderInventory()->removeItem(ANI_INV_COIN, 1);
		} else {
			ex0->_cmd = kCmdNone;
			ex0->_excFlags |= 1;

			ex1->_cmd = kCmdNone;
			ex1->_excFlags |= 1;

			g_vars->scene03_eggeater->_flags &= 0xFF7Fu;
		}
	}
}

void sceneHandler03_goLadder() {
	handleObjectInteraction(g_ngi->_aniMan, g_ngi->_currentScene->findPictureObjectById(PIC_SC3_LADDER, 0), 0);
}

void sceneHandler03_pushEggStack() {
	debugC(2, kDebugSceneLogic, "scene03: pushEggStack");

	g_vars->swallowedEgg1->_value.intValue = g_vars->swallowedEgg2->_value.intValue;
	g_vars->swallowedEgg2->_value.intValue = g_vars->swallowedEgg3->_value.intValue;
	g_vars->swallowedEgg3->_value.intValue = 0;

	if (g_vars->swallowedEgg2->_value.intValue == ANI_INV_EGGBOOT
		 && g_vars->swallowedEgg1->_value.intValue == ANI_INV_EGGAPL) {
		g_vars->swallowedEgg1->_value.intValue = ANI_INV_EGGBOOT;
		g_vars->swallowedEgg2->_value.intValue = ANI_INV_EGGAPL;
  }
}

void sceneHandler03_releaseEgg() {
	debugC(2, kDebugSceneLogic, "scene03: releaseEgg");

	g_vars->scene03_eggeater->_flags &= 0xFF7F;

	g_vars->scene03_eggeater->show1(-1, -1, -1, 0);
}

void sceneHandler03_doTakeEgg(Command *ex) {
	debugC(2, kDebugSceneLogic, "scene03: taking egg");

	MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(ex->_parId);

	if (mq && mq->getCount() > 0) {
		Command *ex0 = mq->getCommandByIndex(0);
		Command *ex1 = mq->getCommandByIndex(1);

		int egg1 = sceneHandler03_swallowedEgg1State();

		if (egg1 && ex0) {
			ex0->_parentId = egg1;
			sceneHandler03_pushEggStack();
			// CSc03Controller::DoTakeEgg: giving the glass egg back completes the hint 2_03
			if (g_ngi->isAndroidFullPipe() && egg1 == ANI_INV_EGGGLS)
				g_ngi->setState("\xcf\xee\xe4\xf1\xea\xe0\xe7\xea\xe0\x5f\x32\x5f\x30\x33", 0);
		}

		if ( g_vars->swallowedEgg1->_value.intValue == ANI_INV_EGGAPL
			 && !g_vars->swallowedEgg2->_value.intValue
			 && !g_vars->swallowedEgg3->_value.intValue
			 && ex1) {

			if (ex1->_objtype == kObjTypeObjstateCommand) {
				ObjstateCommand *com = static_cast<ObjstateCommand *>(ex1);

				com->_value = g_ngi->getStateValue(sO_EggGulper, sO_WantsNothing);
			} else if (ex1->_cmd == kCmdSetLogic) {
				// the XML SET_LOGIC command keeps the state in the message number
				ex1->_messageNum = g_ngi->getStateValue(sO_EggGulper, sO_WantsNothing);
			}
		}
	}
}

// CSc03Controller::OnTakeCoin: the egg eater wants nothing more, its coin queue stops
static void sceneHandler03_onTakeCoin() {
	g_ngi->setState(sO_EggGulper, g_ngi->getStateValue(sO_EggGulper, sO_WantsNothing));

	BehaviorController *behavior = g_ngi->_currentScene->_behaviorController.get();
	if (behavior)
		behavior->enableMoves(g_vars->scene03_eggeater, 5334, false); // 0x14D6

	g_ngi->_taskManager->deactivateTask("FIND_COIN_SC3");
	g_ngi->_taskManager->activateTask("FIND_EXIT_BOTLE_SC4");
}

// The messages that the Android scene 3 identifies by name (CSc03Controller::OnMessage)
static bool sceneHandler03_namedMessage(const Common::String &name) {
	Scene *scene = g_ngi->_currentScene;
	if (name == "MSG_SC3_MOVEEGGEATER") {
		g_vars->scene03_eggeater->setPos(609, 424);
		g_vars->scene03_eggeater->_z = 60;
		return true;
	}
	if (name == "MSG_SC4_HIDEBOOT" || name == "MSG_HIDE_BOX") {
		// ids 0x40B, 0x3FC
		AniObject *ani = scene->findAniObjectById(name == "MSG_SC4_HIDEBOOT" ? 1035 : 1020, 0);
		if (ani)
			ani->_flags &= ~4;
		return true;
	}
	return false;
}

int sceneHandler03(Command *ex) {
	if (ex->_cmd != kCmdMessage && ex->_messageNum != kMsgUpdate)
		debugC(3, kDebugSceneLogic, "scene03: got message: kind %d, num: %d", ex->_cmd, ex->_messageNum);

	if (ex->_cmd != kCmdMessage) {
		if (ex->_cmd == kCmdRemoveInvItem)
			sceneHandler03_giveItem(ex);
		return 0;
	}

	if (g_ngi->isAndroidFullPipe() && !ex->_messageName.empty() && sceneHandler03_namedMessage(ex->_messageName))
		return 0;

	switch (ex->_messageNum) {
	case MSG_LIFT_EXITLIFT:
		g_ngi->lift_exitSeq(ex);
		break;

	case MSG_LIFT_CLOSEDOOR:
		g_ngi->lift_closedoorSeq();
		break;

	case MSG_SC3_ONTAKECOIN:
		if (g_ngi->isAndroidFullPipe())
			sceneHandler03_onTakeCoin();
		else
			sceneHandler03_eaterFat();
		break;

	case MSG_LIFT_STARTEXITQUEUE:
		g_ngi->lift_startExitQueue();
		break;

	case MSG_SC3_RELEASEEGG:
		if (g_ngi->isAndroidFullPipe())
			g_vars->scene03_eggeater->_flags |= 4; // CSc03Controller::PrepareReleaseEgg
		else
			sceneHandler03_releaseEgg();
		break;

	case MSG_LIFT_CLICKBUTTON:
		g_ngi->lift_clickButton();
		break;

	case MSG_SC3_HIDEDOMINO:
		g_vars->scene03_domino->_flags &= 0xFFFB;
		break;

	case MSG_SC3_TAKEEGG:
		sceneHandler03_doTakeEgg(ex);
		break;

	case MSG_LIFT_GO:
		g_ngi->lift_goAnimation();
		break;

	case MSG_SC3_UTRUBACLICK:
		sceneHandler03_goLadder();
		break;

	case MSG_SC3_TESTFAT:
		sceneHandler03_giveCoin(ex);
		break;

	case kMsgResetDest:
		g_ngi->lift_hoverButton(ex);
		break;

	case kMsgLButtonDown:
		{
			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(ex->_sceneClickX, ex->_sceneClickY);
			if (ani && ani->_id == ANI_LIFTBUTTON) {
				g_ngi->lift_animateButton(ani);
				ex->_cmd = kCmdNone;

				return 0;
			}

			if (g_ngi->_currentScene->getPictureObjectIdAtPos(ex->_sceneClickX, ex->_sceneClickY) == PIC_SC3_DOMIN) {
				if (g_vars->scene03_domino)
					if (g_vars->scene03_domino->_flags & 4)
						if (g_ngi->_aniMan->isIdle())
							if (!(g_ngi->_aniMan->_flags & 0x100) && g_ngi->_msgObjectId2 != g_vars->scene03_domino->_id) {
								handleObjectInteraction(g_ngi->_aniMan, g_vars->scene03_domino, ex->_param);
								ex->_cmd = kCmdNone;

								return 0;
							}
			}
		}
		break;

	case kMsgUpdate:
		{
			int res = 0;

			// Android: CFPController scrolls, Scene::update runs behaviors; CSc03Controller::OnUpdate: hint
			if (g_ngi->isAndroidFullPipe()) {
				if (g_vars->scene03_hintTimer != -1 && g_ngi->_tutorialManager->isTutorialCompleted()) {
					const int time = g_vars->scene03_hintTimer + (int)ex->_param;
					g_vars->scene03_hintTimer = time < kEatenHintDuration ? time : -1;
				}
				break;
			}

			if (g_ngi->_aniMan2) {
				if (g_ngi->_aniMan2->_x < g_ngi->_sceneRect.left + 200)
					g_ngi->_currentScene->_x = g_ngi->_aniMan2->_x - g_ngi->_sceneRect.left - 300;

				if (g_ngi->_aniMan2->_x > g_ngi->_sceneRect.right - 200)
					g_ngi->_currentScene->_x = g_ngi->_aniMan2->_x - g_ngi->_sceneRect.right + 300;

				res = 1;
			}

			g_ngi->_behaviorManager->update();

			g_ngi->startSceneTrack();

			return res;
		}
		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace NGI

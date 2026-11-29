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

#include "math/utils.h"

#include "ngi/ngi.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/font.h"
#include "ngi/gameloader.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/fpcontroller.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/statics.h"
#include "common/formats/xmlparser.h"

namespace NGI {

namespace {

enum TutorialStep { kFirst, kMoveMan, kSeeTask, kUseTask, kUseTransition, kLast, kDone };
const char *const tutorialIds[] = { "TUTORIAL_FIRST", "TUTORIAL_MOVE_MAN", "TUTORIAL_SEE_TASK", "TUTORIAL_USE_TASK", "TUTORIAL_USE_TRANSITION", "TUTORIAL_LAST" };

int resourceId(const Common::String &name) {
	uint32 id;
	return g_ngi->_gameProject->_objectIds.findId(name, id) ? id : 0;
}

// The exits of the current scene (the tutorial of this file does it for all of them, the controller of the original by scene number, see CTutorialController::SetExitManagerActivity)
void setSceneExits(int state) {
	for (uint i = 0; i < g_ngi->_exitManager->getNumExits(); i++) {
		Exit *exit = g_ngi->_exitManager->getExitNum(i);
		if (exit->getSceneId() == g_ngi->_currentScene->_sceneId)
			exit->setState(state);
	}
}

class Tutorial : public Common::XMLParser {
public:
	explicit Tutorial(const char *id) : _id(id) {}
	Common::String _text;
	Common::Point _bearded, _arrow;
	int _angle = 0, _cloud = 0, _button = 0, _viewButton = 0, _left = 0, _top = 0, _right = 0, _bottom = 0;
	bool _mirror = false, _hasArrow = false;

private:
	Common::String _id;

	CUSTOM_XML_PARSER(Tutorial) {
		XML_KEY(TUTORIALS)
		KEY_END()
	} PARSER_END()

	bool parserCallback_TUTORIALS(ParserNode *) { return true; }
	bool handleUnknownKey(ParserNode *node) override {
		node->layout = _XMLkeys;
		const auto &attrs = node->values;
		if (node->name == "TUTORIAL") {
			node->ignore = attrs.getValOrDefault("id") != _id;
			if (!node->ignore)
				_text = attrs.getValOrDefault("text_id");
		} else if (!getParentNode(node) || getParentNode(node)->values.getValOrDefault("id") != _id) {
			node->ignore = true;
		} else if (node->name == "BEARDED") {
			_bearded = Common::Point(number(node, "posX"), number(node, "posY"));
			_mirror = attrs.getValOrDefault("isMirror") == "true";
		} else if (node->name == "CLOUD") {
			_cloud = number(node, "view");
			_viewButton = number(node, "viewButton");
			_button = attrs.getValOrDefault("isButton") == "true" ? _viewButton : 0;
		} else if (node->name == "TEXT") {
			_left = number(node, "left_offset");
			_right = number(node, "right_offset");
			_top = number(node, "top_offset");
			_bottom = number(node, "bottom_offset");
		} else if (node->name == "ARROW") {
			_angle = number(node, "angle");
			_hasArrow = attrs.getValOrDefault("is") == "true";
			_arrow = Common::Point(number(node, "posX"), number(node, "posY"));
			// CTutorial::Init: "fitTo" sticks the arrow to an edge of the widescreen
			const Common::String fitTo = attrs.getValOrDefault("fitTo");
			if (fitTo == "left")
				_arrow.x -= g_ngi->_wideOfs;
			else if (fitTo == "right")
				_arrow.x += g_ngi->_wideOfs;
		} else {
			node->ignore = true;
		}
		return true;
	}

	static int number(ParserNode *node, const char *name) {
		return atoi(node->values.getValOrDefault(name).c_str());
	}
};

class ModalTutorial : public BaseModalObject {
public:
	const Scene *getScene() const override { return &_scene; }

	ModalTutorial(Scene &scene, TutorialStep step) : _scene(scene), _step(step), _layout(tutorialIds[step]) {}

	bool open() {
		const Common::Path directory(Common::String("data/res_") + g_ngi->getResourceLocale());
		TextContainer strings;
		if (!_layout.loadFile("data/tutorials.xml") || !_layout.parse() || !strings.load(directory) ||
			!_font.load(directory.join("Fonts/task_dlg_19.fnt")))
			return false;
		_text = strings.getText(_layout._text);
		_cloud = _scene.findPictureObjectById(resourceId(Common::String::format("PIC_SC_TUTORIAL_CLOUD_%d", _layout._cloud)), 0);
		_man = _scene.findAniObjectById(resourceId("ANI_SC_TUTORIAL_BEARDED"), 0);
		if (!_cloud || !_man || !_scene._guiManager || _text.empty())
			return false;
		for (const char *id : {"BTN_SC_TUTORIAL_CONTINUE", "BTN_SC_TUTORIAL_OK"}) {
			if (GuiElement *element = _scene._guiManager->getElement(id))
				element->hideAndDeactivate();
		}
		_button = _layout._button ? _scene._guiManager->getElement(_layout._button == 2 ? "BTN_SC_TUTORIAL_OK" : "BTN_SC_TUTORIAL_CONTINUE") : nullptr;
		_man->setPos(_layout._bearded.x, _layout._bearded.y);
		_man->_statics = _man->getStatic(resourceId("ST_SC_TUTORIAL_BEARDED_UP"));
		_man->_flags = 4 | (_layout._mirror ? 8 : 0);
		_man->startMovement(resourceId("MOV_SC_TUTORIAL_BEARDED_FALL"), 0, -1, _layout._mirror);
		setSceneExits(0);
		if (_step == kUseTransition)
			g_ngi->_exitManager->setExitState(resourceId("PIC_SC1_RTRUBA"), 1);
		debugC(1, kDebugSceneLogic, "Started %s", tutorialIds[_step]);
		return true;
	}

	bool init(int elapsed) override {
		if (_finished)
			return false;
		_man->update(elapsed);
		if (_arrow) {
			if (!_arrow->_movement)
				_arrow->startMovement(resourceId("MV_SC_TUTORIAL_ARROW"), 0, -1);
			_arrow->update(elapsed);
		}
		if (!_man->_movement && !_shown) {
			const Dims man = _man->getFullSize();
			const Dims cloud = _cloud->getFullSize();
			// CTutorialController::LoadLayout: clouds 4 and 5 are placed without subtracting their height
			_pos = Common::Point(_man->_x + (_layout._mirror ? man.x - 50 : 50 - cloud.x),
				_man->_y + man.y - (_layout._cloud > 3 ? 0 : cloud.y) - 50);
			// The button (and the bottom of the text) sits half a cloud down, with a different shift per cloud/tutorial
			int shift = 50;
			if (_layout._cloud == 4)
				shift = 70;
			else if (_layout._cloud == 2)
				shift = 40;
			else if (_step == kLast)
				shift = 57; // TUTORIAL_LAST (EXTRA_TUTORIAL_USE_DEVICES +15 and EXTRA_TUTORIAL_SEE_HELP +7 are not used here)
			// The size of the button picture of viewButton counts even when no button is shown (every tutorial has
			// viewButton="1"): the button and the bottom of the text sit that much higher
			Dims buttonSize;
			if (const PictureObject *picture = _scene.findPictureObjectById(resourceId(_layout._viewButton == 2 ? "PIC_SC_TUTORIAL_BTN_OK" :
					(_layout._viewButton == 3 ? "PIC_SC_TUTORIAL_BTN_YES" : "PIC_SC_TUTORIAL_BTN_CONTINUE")), 0))
				buttonSize = picture->getFullSize();
			if (_layout._viewButton < 1 || _layout._viewButton > 3)
				buttonSize = Dims();
			const int buttonY = _pos.y + (cloud.y - buttonSize.y) / 2 + shift;
			if (_button) {
				_button->setPos(Common::Point(_pos.x + (cloud.x - buttonSize.x) / 2, buttonY));
				_button->showAndActivate();
			}
			_bounds = Common::Rect(_pos.x + _layout._left, _pos.y + _layout._top,
				_pos.x + cloud.x + _layout._right, buttonY + _layout._bottom);
			if (_layout._hasArrow) {
				_arrow = _scene.findAniObjectById(resourceId("ANI_SC_TUTORIAL_ARROW"), 0);
				if (_arrow) {
					_arrow->setPos(_layout._arrow.x, _layout._arrow.y);
					_arrow->_rotation = Math::deg2rad(static_cast<float>(_layout._angle));
					_arrow->_flags |= 4;
				}
			}
			_shown = true;
			debugC(2, kDebugSceneLogic, "Showing %s cloud %d (%d x %d) at %d,%d, text %d,%d - %d,%d, man %d,%d (%d x %d)", tutorialIds[_step], _layout._cloud,
				cloud.x, cloud.y, _pos.x, _pos.y, _bounds.left, _bounds.top, _bounds.right, _bounds.bottom, _man->_x, _man->_y, man.x, man.y);
		}
		return true;
	}

	void update() override {
		g_ngi->_currentScene->render();
		if (g_ngi->_inventoryScene && g_ngi->_inventoryScene->_guiManager)
			g_ngi->_inventoryScene->_guiManager->render(g_ngi->_backgroundSurface);
		if (_step == kUseTask && _parentObj)
			_parentObj->update();
		_man->render();
		if (!_shown)
			return;
		_cloud->_picture->blitTo(g_ngi->_backgroundSurface, _pos);
		_font.drawCentered(g_ngi->_backgroundSurface, _bounds, _text);
		if (_arrow)
			_arrow->render();
		_scene._guiManager->render(g_ngi->_backgroundSurface);
	}

	bool handleMessage(Command *cmd) override {
		if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgLButtonUp)
			return false;
		const Common::Point pos(cmd->_x, cmd->_y);
		GameVar *root = g_ngi->getGameLoaderGameVar();
		if (g_ngi->_inventoryScene) {
			GuiManager *hud = g_ngi->_inventoryScene->_guiManager.get();
			GuiElement *skip = hud ? hud->getElement("BTN_SKIP") : nullptr;
			if (skip && skip->hit(pos)) {
				hud->onMouseMove(pos);
				hud->onMouseLKeyUp(pos);
				_finished = true;
				return true;
			}
		}
		if (!_shown)
			return false;
		if (_button) {
			if (!_button->hit(pos))
				return false;
			_scene._guiManager->onMouseMove(pos);
			_scene._guiManager->onMouseLKeyUp(pos);
		} else if (_step == kMoveMan) {
			Scene &room = *g_ngi->_currentScene;
			if (!room._motionController || !room._motionController->startMove(g_ngi->_aniMan, pos.x + room._x, pos.y + room._y, 0, 0))
				return false;
		} else if (_step == kSeeTask) {
			GuiElement *task = g_ngi->_inventoryScene->_guiManager->getElement("PIC_INV_TASK");
			if (!task || !task->hit(pos))
				return false;
		} else if (_step == kUseTransition) {
			const int pipe = resourceId("PIC_SC1_RTRUBA");
			PictureObject *picture = g_ngi->_currentScene->findPictureObjectAtPos(pos.x, pos.y);
			if (!picture || picture->_id != pipe)
				return false;
			root->setSubVarAsInt("Scene1ExitsDisabled", 0);
			Scene &scene = *g_ngi->_currentScene;
			if (!sceneController(scene).onTap(pos.x + scene._x, pos.y + scene._y)) {
				root->setSubVarAsInt("Scene1ExitsDisabled", 1);
				return false;
			}
		}
		root->setSubVarAsInt("TutorialStep", _step + 1);
		setSceneExits(1);
		_finished = true;
		debugC(1, kDebugSceneLogic, "Finished %s", tutorialIds[_step]);
		return true;
	}
	bool pollEvent() override { return true; }
	void saveload() override {}

private:
	Scene &_scene;
	TutorialStep _step;
	Tutorial _layout;
	BitmapFont _font;
	Common::String _text;
	AniObject *_man = nullptr, *_arrow = nullptr;
	PictureObject *_cloud = nullptr;
	GuiElement *_button = nullptr;
	Common::Point _pos;
	Common::Rect _bounds;
	bool _finished = false, _shown = false;
};

void showTutorial(TutorialStep step) {
	Scene *scene = g_ngi->findScene(resourceId("SC_TUTORIAL"));
	if (scene) {
		Common::ScopedPtr<ModalTutorial> dialog(new ModalTutorial(*scene, step));
		if (dialog->open()) {
			dialog->_parentObj = g_ngi->_modalObject;
			g_ngi->_modalObject = dialog.release();
			return;
		}
	}
	warning("Could not open tutorial %s", tutorialIds[step]);
	g_ngi->getGameLoaderGameVar()->setSubVarAsInt("TutorialDisabled", 1);
	g_ngi->getGameLoaderGameVar()->setSubVarAsInt("Scene1ExitsDisabled", 0);
}

} // End of anonymous namespace

// CTaskManager::ShowActiveTaskDialog: CGame::PushScene(SC_NOTEBOOK)
void sceneNotebook_show() {
	if (!g_ngi->_notebook)
		return;
	g_ngi->pushScene(SC_NOTEBOOK);
	if (g_ngi->getGameLoaderGameVar()->getSubVarAsInt("TutorialStep") == kUseTask)
		showTutorial(kUseTask);
}

// CTutorialManager::IsTutorialCompleted
bool sceneTutorial_isCompleted() {
	GameVar *root = g_ngi->getGameLoaderGameVar();
	return root->getSubVarAsInt("TutorialDisabled") || root->getSubVarAsInt("TutorialStep") >= kDone;
}

void sceneTutorial_check() {
	const int scene = g_ngi->_currentScene->_sceneId;
	if (scene != SC_1 && scene != SC_3)
		return;
	GameVar *root = g_ngi->getGameLoaderGameVar();
	if (root->getSubVarAsInt("TutorialDisabled"))
		return;
	const int step = root->getSubVarAsInt("TutorialStep");
	if (step >= kDone || ((scene == SC_3) != (step == kLast)))
		return;
	if (!g_ngi->_aniMan || g_ngi->_aniMan->_messageQueueId || g_ngi->_aniMan->_movement)
		return;
	for (const MessageQueue *queue : *g_ngi->_globalMessageQueueList)
		if (queue->_queueId == QU_SC1_ENTER && !queue->_isFinished)
			return;
	if (step == kUseTask)
		sceneNotebook_show();
	else
		showTutorial(static_cast<TutorialStep>(step));
}

} // End of namespace NGI

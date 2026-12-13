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

#include "common/savefile.h"
#include "common/system.h"

#include "engines/metaengine.h"

#include "graphics/surface.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/ui.h"

namespace NGI {

namespace Popovich {

enum {
	kCursorHand = 312,
	kSceneMenu = 10002,
	kSceneDbgMenu = 10001
};

static int windowMouseX() {
	return g_ngi->_mouseScreenPos.x;
}

static int windowMouseY() {
	return g_ngi->_mouseScreenPos.y;
}

// the dialog is the modal on top, the one that was on top is its parent (+4)
static void openModal(Modal5 *dialog, BaseModalObject *parent) {
	dialog->_parentObj = parent;
	g_ngi->_modalObject = dialog;
}

// uiButton_ctor (424100) with the scene of the menu
static UiButton *button(Scene *scene, int msg, int picId) {
	return new UiButton(scene, msg, picId);
}

// menu_ctor (4237E0)
Menu::Menu() {
	soundLists_pauseAll();

	// screen_makeThumbnail (404B00) is not called: the thumbnail is the ScummVM footer (D-a)
	_rect = g_ngi->_sceneRect;

	// the last scroll command of the queues is where the scene goes
	GlobalMessageQueueList &queues = *g_ngi->_globalMessageQueueList;

	for (uint i = 0; i < queues.size(); i++) {
		MessageQueue *queue = queues[i];

		for (uint j = 0; j < queue->getCount(); j++) {
			Command *cmd = queue->getCommandByIndex(j);

			if (cmd->_cmd == kCmdScrollScene) {
				_rect.left = cmd->_x;
				_rect.top = cmd->_y;
				_rect.right = _rect.left + 800;
				_rect.bottom = _rect.top + 600;
			}
		}
	}

	_fromStart = 0;

	if (g_ngi->_currentScene) {
		_scrollX = g_ngi->_currentScene->_x;
		_scrollY = g_ngi->_currentScene->_y;
	}

	_scene = g_ngi->findScene(kSceneMenu);
	_scene->setPictureObjectsFlag4(false);

	addWidget(button(_scene, 10051, 10051));
	addWidget(button(_scene, 2120, 2120));
	addWidget(button(_scene, 10053, 10053));
	addWidget(button(_scene, 10052, 10052));
	addWidget(button(_scene, 10055, 10055));
	addWidget(button(_scene, 2152, 2152));
	addWidget(button(_scene, 2153, 2153));
	addWidget(button(_scene, 2154, 2154));

	_widgets[0]->setEnabled(g_debugMenu);

	if (!g_ngi->_currentScene || _scene == g_ngi->_currentScene || g_ngi->_currentScene->_sceneId == 2463) {
		_widgets[1]->setEnabled(0);
		_widgets[3]->setEnabled(0);
	}
}

// menu_dtor (423C00)
Menu::~Menu() {
	soundLists_resumeAll();

	g_ngi->_sceneRect = _rect;

	Scene *current = g_ngi->_currentScene;

	if (current && _scene != current && !_fromStart) {
		current->_x = _scrollX;
		current->_y = _scrollY;

		CursorController_setScene(inputController(g_ngi->_gameLoader.get()), current->_sceneId);
	}
}

// menu_update (426A90)
void Menu::update() {
	g_ngi->_sceneRect = Common::Rect(0, 0, 800, 600);

	UiScreen::update();
}

// menu_close (424000)
int Menu::close() {
	if (_fromStart) {
		if (_result >= 0)
			_result = -1;

		return 0;
	}

	if (_result < 0)
		_result = 0;

	g_ngi->_sceneRect = _rect;

	return 1;
}

// menu_handleMessage (423CC0)
bool Menu::handleMessage(Command *cmd) {
	_depth++;

	const bool result = handleMenuMessage(cmd);

	if (--_depth == 0 && _deleteLater)
		delete this;

	return result;
}

bool Menu::handleMenuMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case 10051: {
		DbgMenu *picker = new DbgMenu();

		picker->_parentObj = _parentObj;
		picker->_rect = _rect;
		picker->_scrollX = _scrollX;
		picker->_scrollY = _scrollY;
		g_ngi->_modalObject = picker;

		// the original deletes the menu here, also while the loop of its widgets runs: guard
		_deleteLater = true;

		return true;
		}
	case 10052:
		openModal(new SaveDlg(), this);
		return false;
	case 10053:
		openModal(new LoadDlg(), this);
		return false;
	case 10055:
		openModal(new ExitDlg(), this);
		return true;
	case 2154:
		openModal(new OptionsDlg(), this);
		return true;
	case 2153: {
		Credits *credits = new Credits();

		credits->_parentObj = this;
		g_ngi->_modalObject = credits;
		return true;
		}
	case 2152:
		openModal(new NewGameDlg(), this);
		return true;
	case kMsgKeyDown:
		if (cmd->_param == 27) {
			close();
		} else {
			cheat_typeKey(cmd->_param);
			_widgets[0]->setEnabled(g_debugMenu);

		}

		return false;
	case 2120:
		close();
		return true;
	default:
		return false;
	}
}

// dbgMenu_ctor (425BC0): the 38 buttons of SC_DBGMENU and the slider of the detail level
DbgMenu::DbgMenu() {
	_rect = g_ngi->_sceneRect;

	if (g_ngi->_currentScene) {
		_scrollX = g_ngi->_currentScene->_x;
		_scrollY = g_ngi->_currentScene->_y;
	}

	_scene = GameLoader_getOrLoadScene(g_ngi->_gameLoader.get(), kSceneDbgMenu);

	for (int id = 10003; id <= 10040; id++)
		addWidget(button(_scene, id, id));

	UiSlider *slider = new UiSlider(_scene, 560, 660, 74, 10048, 10048, 10049, 2);

	if (settings_getDetailLevel() == 1)
		slider->setValue(0.0);
	else if (settings_getDetailLevel() == 2)
		slider->setValue(1.0);

	addWidget(slider);
}

// dbgMenu_dtor (426910)
DbgMenu::~DbgMenu() {
	g_ngi->_sceneRect = _rect;

	Scene *current = g_ngi->_currentScene;

	if (current) {
		current->_x = _scrollX;
		current->_y = _scrollY;

		CursorController_setScene(inputController(g_ngi->_gameLoader.get()), current->_sceneId);
	}
}

// dbgMenu_handleMessage (4269C0): a button picks the scene, the slider the detail level
bool DbgMenu::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
	case kMsgLButtonUp:
	case kMsgMouseMove:
	case kMsgKeyDown:
	case kMsgKeyUp:
	case kMsgRButtonDown2004:
	case 108:
		return false;
	case 10048:
		settings_setDetailLevel(cmd->_param == 1000 ? 2 : 1);
		return false;
	default:
		break;
	}

	if (g_ngi->_currentScene && g_ngi->_currentScene->_sceneId == kSceneMenu)
		g_ngi->_currentScene = nullptr;

	GameLoader_preloadScene(g_ngi->_gameLoader.get(), kSceneDbgMenu, cmd->_messageNum);
	_result = cmd->_messageNum;

	return false;
}

// menu_onChildClosed (423FE0)
void Menu::onChildClosed(BaseModalObject *child) {
	Modal5 *closed = dynamic_cast<Modal5 *>(child);

	if (closed && closed->_result == 2156)
		_result = 2156;
}

// exitDlg_ctor (424920)
ExitDlg::ExitDlg() {
	Scene *scene = g_ngi->findScene(kSceneMenu);

	addWidget(new UiImage(scene, 2155));
	addWidget(button(scene, 2156, 2156));
	addWidget(button(scene, 2157, 2157));
}

// exitDlg_handleMessage (424BA0)
bool ExitDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == 2156) {
		_result = 2156;

		Modal5 *parent = dynamic_cast<Modal5 *>(_parentObj);

		if (parent)
			parent->onChildClosed(this);

		// PostMessageA(hwndCallback, WM_CLOSE)
		NGIEngine::quitGame();

		return true;
	}

	if (cmd->_messageNum == 2157) {
		_result = 2157;
		return true;
	}

	return false;
}

// the nine slots of the load and the save dialog: a 3 x 3 grid
static void addSaveSlots(UiScreen *dialog, Scene *scene, int saving) {
	for (int i = 0; i < 9; i++) {
		dialog->addWidget(new SaveSlot(scene, 10003, 5810, 5811, 191 * (i % 3) + 154, 156 * (i / 3) + 123,
				191 * (i % 3) + 265, 156 * (i / 3) + 206, i, saving));
	}
}

// loadDlg_ctor (424C10)
LoadDlg::LoadDlg() {
	Scene *scene = g_ngi->findScene(kSceneMenu);

	addWidget(new UiImage(scene, 5814));
	addSaveSlots(this, scene, 0);
	addWidget(button(scene, 10002, 10057));
	addWidget(new UiImage(scene, 10058));
}

// loadDlg_handleMessage (424F50)
bool LoadDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == 10001 || cmd->_messageNum == 10002) {
		_result = 0;
		return true;
	}

	if (cmd->_messageNum != 10003)
		return false;

	Menu *menu = dynamic_cast<Menu *>(_parentObj);

	if (menu && g_ngi->_currentScene == menu->_scene)
		g_ngi->_currentScene = nullptr;

	// game_loadFromFile (403AE0): a ScummVM slot (D-a)
	loadGame(static_cast<SaveSlot *>(_widgets[cmd->_param + 1])->getSlot());

	_parentObj = nullptr;
	_result = 10003;

	return true;
}

// saveDlg_ctor (424FE0)
SaveDlg::SaveDlg() {
	Scene *scene = g_ngi->findScene(kSceneMenu);

	// the rect and the scroll are not set by the original until a slot is chosen
	_rect = g_ngi->_sceneRect;

	if (g_ngi->_currentScene) {
		_scrollX = g_ngi->_currentScene->_x;
		_scrollY = g_ngi->_currentScene->_y;
	}

	addWidget(new UiImage(scene, 10056));
	addSaveSlots(this, scene, 1);
	addWidget(button(scene, 10057, 10057));
	addWidget(new UiImage(scene, 10058));
}

// saveDlg_dtor (425310)
SaveDlg::~SaveDlg() {
	g_ngi->_sceneRect = _rect;

	Scene *current = g_ngi->_currentScene;

	if (current) {
		current->_x = _scrollX;
		current->_y = _scrollY;

		CursorController_setScene(inputController(g_ngi->_gameLoader.get()), current->_sceneId);
	}
}

// saveDlg_handleMessage (4253C0)
bool SaveDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum != 10003) {
		if (cmd->_messageNum == 10057) {
			_result = 0;
			return true;
		}

		return false;
	}

	Menu *menu = dynamic_cast<Menu *>(_parentObj);

	if (menu) {
		_rect = menu->_rect;
		_scrollX = menu->_scrollX;
		_scrollY = menu->_scrollY;
	}

	// writeFile and game_saveToFile (403A30): a ScummVM slot (D-a)
	TimeDate curTime;

	g_system->getTimeAndDate(curTime);

	saveGame(static_cast<SaveSlot *>(_widgets[cmd->_param + 1])->getSlot(), Common::String::format("%02d.%02d.%04d %02d.%02d",
			curTime.tm_mday, curTime.tm_mon + 1, curTime.tm_year + 1900, curTime.tm_hour, curTime.tm_min));

	_parentObj = nullptr;
	_result = 10003;

	deleteWidgets();

	delete menu;

	return true;
}

// saveSlot_ctor (425540)
SaveSlot::SaveSlot(Scene *scene, int msg, int emptyId, int highlightId, int left, int top, int right, int bottom, int index, int saving) {
	_msg = msg;
	_left = left;
	_bottom = bottom;
	_right = right;
	_top = top;
	_index = index;
	_saving = saving;
	_hovered = 0;
	_thumbnail = nullptr;
	_highlight = scene->findPictureObjectById((int16)highlightId, 0)->_picture;

	loadThumbnail();
}

// saveSlot_dtor (4254E0)
SaveSlot::~SaveSlot() {
	if (_thumbnail) {
		_thumbnail->free();
		delete _thumbnail;
	}
}

// saveSlot_loadThumbnail (4257E0): the thumbnail of the footer of the save, scaled to 112 x 84
void SaveSlot::loadThumbnail() {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(_index)));

	if (!file)
		return;

	ExtendedSavegameHeader header;

	if (!MetaEngine::readSavegameHeader(file.get(), &header, false))
		return;

	if (!header.thumbnail)
		return;

	Graphics::Surface *scaled = header.thumbnail->scale(112, 84, true);

	header.thumbnail->free();
	delete header.thumbnail;

	if (!scaled)
		return;

	_thumbnail = scaled->convertTo(g_ngi->_backgroundSurface.format);

	scaled->free();
	delete scaled;
}

// saveSlot_updateHover (425640)
void SaveSlot::updateHover() {
	if (windowMouseX() < _left || windowMouseX() > _right || windowMouseY() < _top || windowMouseY() > _bottom) {
		_hovered = 0;
		return;
	}

	if (_saving || _thumbnail) {
		g_ngi->_cursorId = kCursorHand;
		_hovered = 1;
	}
}

// saveSlot_onClick (4256B0)
void SaveSlot::onLeftDown() {
	if (windowMouseX() < _left || windowMouseX() > _right || windowMouseY() < _top || windowMouseY() > _bottom)
		return;

	if (!_saving && !_thumbnail)
		return;

	Command *cmd = new Command(0, kCmdMessage, _msg, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 3;
	cmd->_param = _index;
	cmd->handle();
}

// saveSlot_draw (425790)
void SaveSlot::draw() {
	if (_thumbnail)
		g_ngi->_backgroundSurface.blitFrom(*_thumbnail, Common::Point(_left, _top));

	if (_hovered)
		_highlight->render(_left, _top, 0, 0);
}

// newGameDlg_ctor (4258E0)
NewGameDlg::NewGameDlg() {
	Scene *scene = g_ngi->findScene(kSceneMenu);

	addWidget(new UiImage(scene, 2158));
	addWidget(button(scene, 2159, 2159));
	addWidget(button(scene, 2160, 2160));
}

// newGameDlg_handleMessage (425B60)
bool NewGameDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == 2159) {
		_parentObj = nullptr;
		_result = 2159;

		game_newGame();

		return true;
	}

	if (cmd->_messageNum == 2160) {
		_result = 2160;
		return true;
	}

	return false;
}

// optionsDlg_ctor (426AC0)
OptionsDlg::OptionsDlg() {
	Scene *scene = g_ngi->findScene(kSceneMenu);

	addWidget(new UiImage(scene, 2161));

	UiSlider *music = new UiSlider(scene, 450, 638, 220, 10010, 2163, 2162, 0);

	music->setValue((double)getMusicVolume() * 0.00392156862745098);
	addWidget(music);

	UiSlider *sound = new UiSlider(scene, 124, 312, 223, 10011, 2165, 2164, 0);

	sound->setValue((double)(g_ngi->_sfxVolume + 3000) * 0.0003333333333333333);
	addWidget(sound);

	addWidget(button(scene, 7398, 7398));

	int positions[4] = { 462, 469, 462, 490 };

	_detail = new RadioGroup(scene, 2498, positions, 2, settings_getDetailLevel() == 1);
	addWidget(_detail);

	positions[0] = 131;
	positions[1] = 470;
	positions[2] = 131;
	positions[3] = 491;

	_subtitles = new RadioGroup(scene, 2498, positions, 2, settings_getShowSubtitles() == 0);
	addWidget(_subtitles);
}

// optionsDlg_handleMessage (426F20)
bool OptionsDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case 7398:
		onClose();
		_result = 0;
		break;
	case 10010:
		setMusicVolume(255 * cmd->_param / 1000);
		break;
	case 10011:
		g_ngi->_sfxVolume = 3000 * cmd->_param / 1000 - 3000;

		if (g_ngi->_sfxVolume <= -3000)
			g_ngi->_sfxVolume = -10000;

		break;
	default:
		break;
	}

	return false;
}

// optionsDlg_onClose (426FE0)
void OptionsDlg::onClose() {
	if (_detail->_selected)
		settings_setDetailLevel(1);
	else
		settings_setDetailLevel(2);

	scene_setDetailLevel(g_ngi->_currentScene, settings_getDetailLevel());

	settings_setShowSubtitles(_subtitles->_selected == 0);

	// guard: the scene may have no dialogs
	if (g_ngi->_currentScene && g_ngi->_currentScene->_dialogs)
		g_ngi->_currentScene->_dialogs->setRender(settings_getShowSubtitles());

	storeVolumeToRegistry();
}

} // End of namespace Popovich

} // End of namespace NGI

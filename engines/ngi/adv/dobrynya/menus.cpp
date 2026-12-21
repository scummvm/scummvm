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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/dialogcontroller.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/ui.h"

namespace NGI {

namespace Dobrynya {

// The ids of the authors (gameobj.h)
enum {
	SC_MAINMENU = 370,
	PIC_MNU_SAVE = 516,
	PIC_MNU_LOAD = 517,
	PIC_MNU_BACK = 518,
	PIC_MNU_QUIT = 519,
	PIC_MNU_SETUP = 520,
	PIC_MNU_DEBUG = 521,
	PIC_MNU_NEW = 522,
	PIC_MNU_CREDITS = 894,
	SC_SLMENU = 895,
	PIC_SL_RAMKA = 896,
	PIC_SL_SELECTED = 897,
	PIC_SL_EXIT = 898,
	SC_SETMENU = 900,
	PIC_SL_LOADBGR = 1195,
	PIC_MST_SLIDER_MUSIC = 7743,
	PIC_MST_RADIOBUTTON = 7744,
	PIC_MST_SLIDER_SOUND = 7745,
	ANI_SC_EXITMENU_ZMEI = 1199,
	MV_SCEXIT_ZMEY_YES = 1200,
	ST_SCEXIT_ZMEY = 1201,
	MV_SCEXIT_ZMEY_TONO = 1202,
	ST_SCEXIT_ZMEY_NO = 1203,
	MV_SCEXIT_ZMEY_NO = 1204,
	MV_SCEXIT_ZMEY_FROMNO = 1205
};

// yesNoDlg_ctor (4226D0)
YesNoDialog::YesNoDialog(int sceneId, int yesId, int noId) {
	_yesId = yesId;
	_noId = noId;
	_hover = 0;
	_serpent = nullptr;
	_scene = g_ngi->findScene(sceneId);

	// the original leaves the serpent unset when the scene is missing
	if (!_scene)
		return;

	addWidget(new HoverButton(_scene, yesId, this));
	addWidget(new HoverButton(_scene, noId, this));

	_serpent = _scene->findAniObjectById(ANI_SC_EXITMENU_ZMEI, -1);
}

// yesNoDlg_handleMessage (422940)
bool YesNoDialog::handleMessage(Command *cmd) {
	if (UiScreen::handleMessage(cmd))
		return true;

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == _yesId) {
		_result = _yesId;
		return true;
	}

	if (cmd->_messageNum == _noId) {
		_result = 0;
		return true;
	}

	if (cmd->_messageNum == kMsgHoverOn) {
		if (cmd->_param == _yesId)
			_hover |= 2;
		else if (cmd->_param == _noId)
			_hover |= 1;

		return true;
	}

	if (cmd->_messageNum == kMsgHoverOff) {
		if (cmd->_param == _yesId)
			_hover &= ~2;
		else if (cmd->_param == _noId)
			_hover &= ~1;

		return true;
	}

	return false;
}

// yesNoDlg_init (422A00)
bool YesNoDialog::init(int counterdiff) {
	if (!_serpent)
		return UiScreen::init(counterdiff);

	_serpent->update(counterdiff);

	if (_hover & 1) {
		if (!_serpent->currMovement()) {
			if (_serpent->getStaticsId() == ST_SCEXIT_ZMEY) {
				_serpent->startMovement(MV_SCEXIT_ZMEY_YES, 0, -1);

				return UiScreen::init(counterdiff);
			}

			_serpent->startMovement(MV_SCEXIT_ZMEY_FROMNO, 0, -1);
		}
	} else if (_hover & 2) {
		if (!_serpent->currMovement()) {
			if (_serpent->getStaticsId() == ST_SCEXIT_ZMEY_NO)
				_serpent->startMovement(MV_SCEXIT_ZMEY_NO, 0, -1);
			else
				_serpent->startMovement(MV_SCEXIT_ZMEY_TONO, 0, -1);
		}
	} else if (!_serpent->currMovement() && _serpent->getStaticsId() == ST_SCEXIT_ZMEY_NO) {
		_serpent->startMovement(MV_SCEXIT_ZMEY_FROMNO, 0, -1);
	}

	return UiScreen::init(counterdiff);
}

// menu_ctor (421450)
Menu::Menu(int noSave, int noBack) {
	Popovich::soundLists_pauseAll();

	// screen_makeThumbnail (406B10) is not called: the thumbnail is the ScummVM footer
	_rect = g_ngi->_sceneRect;

	if (g_ngi->_currentScene) {
		_scrollX = g_ngi->_currentScene->_x;
		_scrollY = g_ngi->_currentScene->_y;
	}

	_noBack = noBack;
	_noSave = noSave;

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

	_scene = Popovich::GameLoader_getOrLoadScene(g_ngi->_gameLoader.get(), SC_MAINMENU);

	addWidget(new UiButton(_scene, PIC_MNU_DEBUG));
	addWidget(new UiButton(_scene, PIC_MNU_BACK));
	addWidget(new UiButton(_scene, PIC_MNU_SAVE));
	addWidget(new UiButton(_scene, PIC_MNU_LOAD));
	addWidget(new UiButton(_scene, PIC_MNU_QUIT));
	addWidget(new UiButton(_scene, PIC_MNU_SETUP));
	addWidget(new UiButton(_scene, PIC_MNU_NEW));
	addWidget(new UiButton(_scene, PIC_MNU_CREDITS));

	_widgets[0]->setEnabled(g_debugMenu);

	if (_noBack)
		_widgets[1]->setEnabled(0);

	if (_noSave)
		_widgets[2]->setEnabled(0);
}

// menu_dtor (421870)
Menu::~Menu() {
	g_ngi->_sceneRect = _rect;

	Scene *current = g_ngi->_currentScene;

	if (current) {
		current->_x = _scrollX;
		current->_y = _scrollY;

		Popovich::CursorController_setScene(Popovich::inputController(g_ngi->_gameLoader.get()), current->_sceneId);
	}
}

// menu_create (4213E0)
Menu *menu_create() {
	return new Menu(0, 0);
}

// menu_handleMessage (421920)
bool Menu::handleMessage(Command *cmd) {
	if (UiScreen::handleMessage(cmd)) {
		if (_noBack)
			_result = -1;

		return true;
	}

	if (cmd->_cmd == kCmdMessage) {
		switch (cmd->_messageNum) {
		case kMsgLButtonDown:
		case kMsgLButtonUp:
		case kMsgMouseMove:
		case kMsgKeyDown:
		case kMsgKeyUp:
		case kMsgRButtonDown2004:
		case 108:
			return false;
		default:
			_result = cmd->_messageNum;
			break;
		}
	}

	return false;
}

// slotScreen_ctor (421A50)
SlotScreen::SlotScreen(int mode) {
	_scene = g_ngi->findScene(SC_SLMENU);
	_mode = mode;

	for (int i = 0; i < 9; i++) {
		const int left = 208 * (i % 3) + 140;
		const int top = 120 * (i / 3) + 170;

		addWidget(new SaveSlot(_scene, 0, PIC_SL_RAMKA, PIC_SL_SELECTED, Common::Rect(left, top, left + 110, top + 80), i,
				mode == 1, Common::Point(-7, -16), Common::Point(0, -7)));
	}

	addWidget(new UiButton(_scene, PIC_SL_EXIT));

	_background = mode == 2 ? _scene->findPictureObjectById(PIC_SL_LOADBGR, 0) : nullptr;
}

// slotScreen_handleMessage (421D30)
bool SlotScreen::handleMessage(Command *cmd) {
	if (UiScreen::handleMessage(cmd))
		return true;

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
	default:
		break;
	}

	// guard: the slot is a widget of the array
	if (cmd->_messageNum != PIC_SL_EXIT && cmd->_param >= 0 && cmd->_param < 9) {
		const int slot = static_cast<SaveSlot *>(_widgets[cmd->_param])->getSlot();

		if (_mode == 2) {
			Popovich::UiScreen *menu = dynamic_cast<Popovich::UiScreen *>(_parentObj);

			if (menu && g_ngi->_currentScene == menu->_scene)
				g_ngi->_currentScene = nullptr;

			loadGame(slot);

			delete _parentObj;
			_parentObj = nullptr;
		} else if (_mode == 1) {
			// the thumbnail file (writeFile) is the footer of the ScummVM save
			TimeDate curTime;

			g_system->getTimeAndDate(curTime);

			saveGame(slot, Common::String::format("%02d.%02d.%04d %02d.%02d",
					curTime.tm_mday, curTime.tm_mon + 1, curTime.tm_year + 1900, curTime.tm_hour, curTime.tm_min));
		}
	}

	_result = 0;

	return true;
}

// slotScreen_update (421EA0)
void SlotScreen::update() {
	if (_background)
		_background->render();
	else
		UiScreen::update();

	for (uint i = 0; i < _widgets.size(); i++)
		_widgets[i]->draw();
}

// options_ctor (421F50)
OptionsDlg::OptionsDlg() {
	_scene = g_ngi->findScene(SC_SETMENU);

	UiSlider *music = new UiSlider(_scene, 104, 360, 315, 10010, PIC_MST_SLIDER_MUSIC, PIC_MST_SLIDER_MUSIC, 0);

	music->setValue((double)Popovich::getMusicVolume() * 0.00392156862745098);
	addWidget(music);

	UiSlider *sound = new UiSlider(_scene, 431, 687, 315, 10011, PIC_MST_SLIDER_SOUND, PIC_MST_SLIDER_SOUND, 0);

	sound->setValue((double)(g_ngi->_sfxVolume + 3000) * 0.0003333333333333333);
	addWidget(sound);

	int positions[4] = { 497, 434, 497, 473 };

	_detail = new RadioGroup(_scene, PIC_MST_RADIOBUTTON, positions, 2, settings_getDetailLevel() == 1);
	addWidget(_detail);

	positions[0] = 154;
	positions[2] = 154;

	_subtitles = new RadioGroup(_scene, PIC_MST_RADIOBUTTON, positions, 2, settings_getShowSubtitles() == 0);
	addWidget(_subtitles);
}

// options_handleMessage (422320)
bool OptionsDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == 10010) {
		Popovich::setMusicVolume(255 * cmd->_param / 1000);
	} else if (cmd->_messageNum == 10011) {
		g_ngi->_sfxVolume = 3000 * cmd->_param / 1000 - 3000;

		if (g_ngi->_sfxVolume <= -3000)
			g_ngi->_sfxVolume = -10000;
	}

	return false;
}

// options_update (422420)
void OptionsDlg::update() {
	if (_scene)
		_scene->draw();

	for (uint i = 0; i < _widgets.size(); i++)
		_widgets[i]->draw();
}

// options_onClose (4223B0)
void OptionsDlg::onClose() {
	if (_detail->_selected)
		settings_setDetailLevel(1);
	else
		settings_setDetailLevel(2);

	// guard: the original reads the current scene without a test
	if (g_ngi->_currentScene)
		Popovich::scene_setDetailLevel(g_ngi->_currentScene, settings_getDetailLevel());

	settings_setShowSubtitles(_subtitles->_selected == 0);

	if (g_ngi->_currentScene && g_ngi->_currentScene->_dialogs)
		g_ngi->_currentScene->_dialogs->setRender(settings_getShowSubtitles());

	storeVolumeToRegistry();
}

} // End of namespace Dobrynya

} // End of namespace NGI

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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/dialogcontroller.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/luntik/dialogs.h"
#include "ngi/luntik/framework.h"
#include "ngi/luntik/ids.h"
#include "ngi/luntik/settings.h"

namespace NGI {

namespace Luntik {

namespace {

enum {
	PIC_EXT_YES = 6892,
	PIC_EXT_NO = 6893,
	TK_EXT_LUN_002 = 7912,
	TK_EXT_LUN_003 = 7913,
	QU_EXT_ENTER = 6904,
	QU_CHP_ENTER = 6902,
	PIC_CHP_EXIT = 6878,
	PIC_CHP_OK = 6879,
	PIC_CHP_PLAYER_01 = 6880,
	PIC_CHP_PLAYER_01_ALT = 6886,
	TK_CHP_LUN_002 = 8067,
	MV_LUN_TALK_2 = 5257,
	kCursorHand = 7354,
	kCursorDefault = 7355
};

int mouseX() {
	return g_ngi->_mouseVirtX;
}

int mouseY() {
	return g_ngi->_mouseVirtY;
}

// the dialog is a widget of the scene that is on top
void postDialogMessage(int message) {
	Command *cmd = new Command(0, kCmdMessage, message, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 3;
	cmd->handle();
}

} // End of anonymous namespace

// uiButton_ctor (41A570)
Button::Button(Scene *scene, int pictureId, int sound) : _msg(pictureId), _sound(sound) {
	_pic = scene->findPictureObjectById(static_cast<int16>(pictureId), 0);

	// guard: the original reads the texture of the picture without a test
	if (_pic && _pic->_picture)
		_pic->_picture->getPixelData();

	if (_pic)
		_pic->setFlags(0);
}

// uiButton_dtor (41A5F0)
Button::~Button() {
	if (_pic)
		_pic->setFlags(0);
}

// PictureObject_isPixelHitAtPos (41DA90) at the cursor
bool Button::isHit() const {
	return _pic && _pic->hit(mouseX(), mouseY());
}

// uiButton_onClick (41A6E0): the message of the picture id is sent and handled at once
void Button::onLeftDown() {
	if (!isEnabled() || !isHit())
		return;

	postDialogMessage(_msg);
}

// uiButton_updateHover (41A640)
void Button::updateHover() {
	if ((_flags & 0x20) || !isEnabled() || !_pic)
		return;

	if (_pic->_flags & 4) {
		g_ngi->_cursorId = kCursorHand;

		if (!isHit())
			_pic->setFlags(0);
	} else if (isHit()) {
		_pic->setFlags(4);
		Popovich::sound_playById(_sound, 0, 0, -1);
	}
}

// uiButton_draw (41A790)
void Button::draw() {
	if (_pic && (_pic->_flags & 4))
		_pic->render();
}

// uiButton_setSelected (41A7A0)
void Button::setSelected(bool selected) {
	if (selected)
		_flags |= 0x20;
	else
		_flags &= ~0x20;

	if (_pic)
		_pic->setFlags(selected ? 4 : 0);
}

// uiHoverButton_updateHover (41A840): the hero says the talk id when the cursor comes onto the
// picture
void HoverButton::updateHover() {
	if ((_flags & 0x20) || !isEnabled() || !_pic)
		return;

	if (_pic->_flags & 4) {
		if (!isHit())
			_pic->setFlags(0);
	} else {
		g_ngi->_cursorId = kCursorHand;

		if (isHit()) {
			Popovich::sound_playById(_sound, 0, 0, -1);
			luntik_say(ANI_LUNTIK, _talkId);
			_pic->setFlags(4);
		}
	}
}

// uiTalkButton_updateHover (41A950)
void TalkButton::updateHover() {
	if ((_flags & 0x20) || !isEnabled() || !_pic)
		return;

	if (_pic->_flags & 4) {
		if (!isHit())
			_pic->setFlags(0);
	} else {
		g_ngi->_cursorId = kCursorHand;

		if (isHit()) {
			Popovich::sound_playById(_sound, 0, 0, -1);
			_pic->setFlags(4);
		}
	}
}

// uiTalkButton_onClick (41A9F0)
void TalkButton::onLeftDown() {
	if (!isEnabled() || !isHit())
		return;

	if (g_ngi->_currentScene && g_ngi->_currentScene->_dialogs)
		g_ngi->_currentScene->_dialogs->stopTalk(0);

	luntik_say(ANI_LUNTIK, _talkId);
	postDialogMessage(_msg);
}

// uiMarker_ctor (41AB60)
Marker::Marker(Scene *scene, int pictureId, int flags) {
	_pic = scene->findPictureObjectById(static_cast<int16>(pictureId), 0);

	if (_pic)
		_pic->setFlags(static_cast<int16>(flags));
}

// uiImage_dtor (41AAF0)
Marker::~Marker() {
	if (_pic) {
		if (_owned)
			delete _pic;
		else
			_pic->setFlags(0);
	}
}

// the slot of uiMarker is uiButton_draw (41A790)
void Marker::draw() {
	if (_pic && (_pic->_flags & 4))
		_pic->render();
}

// uiMarker_show (41ABD0)
void Marker::show() {
	if (_pic)
		_pic->_flags |= 4;
}

// uiScreen_dtor (41A2A0): the scene of the dialog goes unless it is the current one
UiDialog::~UiDialog() {
	deleteWidgets();

	if (_scene && g_ngi->_currentScene != _scene) {
		g_ngi->_gameLoader->unloadScene(_scene->_sceneId);
		_scene = nullptr;
	}
}

// uiScreen_handleMessage (41A410): the messages of kind 17 only
bool UiDialog::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	return Popovich::UiScreen::handleMessage(cmd);
}

// uiScreen_init (41A3B0): the cursor is the arrow of the game, the close hook runs when it is over
bool UiDialog::init(int counterdiff) {
	g_ngi->_cursorId = kCursorDefault;

	for (uint i = 0; i < _widgets.size(); i++)
		_widgets[i]->updateHover();

	if (_result < 0) {
		g_ngi->setCursor(g_ngi->_cursorId);
		return true;
	}

	onClose();

	return false;
}

// uiScreen_update (41A360)
void UiDialog::update() {
	Popovich::UiScreen::update();
}

// TalkingDialog_ctor (419070): the hero is the one of the game, its place is kept for the end
TalkingDialog::TalkingDialog() {
	_savedScene = nullptr;
	_hero = g_heroLuntik;
	_heroX = 0;
	_heroY = 0;
	_heroMovement = 0;
	_heroZ = 0;

	// guard: the original reads the hero without a test
	if (_hero) {
		const Common::Point pos = _hero->getPos();
		Statics *statics = _hero->currStatics();

		_heroX = pos.x;
		_heroY = pos.y;
		_heroMovement = statics ? static_cast<uint16>(statics->_id) : 0;
		_heroZ = _hero->_z;
	}
}

// TalkingDialog_dtorBody (419120): the global anis go back to the scene that was current
TalkingDialog::~TalkingDialog() {
	Popovich::GameLoader_detachGlobalAnis(g_ngi->_gameLoader.get());
	g_ngi->_currentScene = _savedScene;
	Popovich::GameLoader_attachGlobalAnis(g_ngi->_gameLoader.get(), g_ngi->_currentScene);

	if ((_heroX || _heroY) && g_heroLuntik) {
		g_heroLuntik->show1(_heroX, _heroY, MV_LUN_TALK_2, 0);
		g_heroLuntik->_z = _heroZ;
	}
}

// TalkingDialog_enter (4191C0)
void TalkingDialog::enter() {
	_savedScene = g_ngi->_currentScene;

	if (_savedScene && _savedScene->_dialogs)
		_savedScene->_dialogs->stopTalk(0);

	Popovich::GameLoader_detachGlobalAnis(g_ngi->_gameLoader.get());
	g_ngi->_currentScene = _scene;
	Popovich::GameLoader_attachGlobalAnis(g_ngi->_gameLoader.get(), _scene);
}

// TalkingDialog_handleMessage (419300): SPACE stops the talk
bool TalkingDialog::handleMessage(Command *cmd) {
	UiDialog::handleMessage(cmd);

	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgKeyDown && cmd->_param == 32 && g_ngi->_currentScene && g_ngi->_currentScene->_dialogs)
		g_ngi->_currentScene->_dialogs->stopTalk(0);

	return false;
}

// TalkingDialog_init (419210): the scene runs, a close flag asks the exit question at once
bool TalkingDialog::init(int counterdiff) {
	// guard: the dialogs of the game always have their scene
	if (_scene)
		static_cast<Popovich::PopScene *>(_scene)->update(counterdiff);

	if (!_closeFlag)
		return UiDialog::init(counterdiff);

	g_ngi->_modalObject = game_onEndModal(this);
	g_ngi->_modalObject = new YesNoDialog(SC_EXIT, PIC_EXT_YES, PIC_EXT_NO, TK_EXT_LUN_002, TK_EXT_LUN_003);

	return true;
}

// TalkingDialog_update (4192E0): the scene, then the subtitles of the hero
void TalkingDialog::update() {
	UiDialog::update();

	// guard: the dialogs of the game always have their scene
	if (_scene && _scene->_dialogs)
		_scene->_dialogs->render();
}

// YesNoDialog_ctor (417C10)
YesNoDialog::YesNoDialog(int sceneId, int yesId, int noId, int yesSound, int noSound) : _yesId(yesId), _noId(noId) {
	_scene = g_ngi->findScene(sceneId);

	if (_scene) {
		addWidget(new HoverButton(_scene, yesId, yesSound));
		addWidget(new HoverButton(_scene, noId, noSound));
	}

	enter();
	runQueueByIdWithAni(nullptr, QU_EXT_ENTER, 0);
}

// YesNoDialog_handleMessage (417E60)
bool YesNoDialog::handleMessage(Command *cmd) {
	TalkingDialog::handleMessage(cmd);

	if (cmd->_cmd == kCmdMessage) {
		if (cmd->_messageNum == _yesId)
			_result = _yesId;

		if (cmd->_messageNum == _noId)
			_result = 0;
	}

	return false;
}

// ChangePlayerDialog_ctor (4181A0): twelve buttons of the six profiles (two pictures each), exit
// and ok
ChangePlayerDialog::ChangePlayerDialog() {
	_scene = g_ngi->findScene(SC_CHANGEPLAYER);

	for (int i = 0; i < 2 * kPlayerCount; i++)
		addWidget(new TalkButton(_scene, PIC_CHP_PLAYER_01 + i, TK_CHP_LUN_002, SND_00_042));

	addWidget(new Button(_scene, PIC_CHP_EXIT, SND_00_042));
	addWidget(new Button(_scene, PIC_CHP_OK, SND_00_042));

	static_cast<Button *>(_widgets[g_currentPlayer])->setSelected(true);

	enter();
	runQueueByIdWithAni(nullptr, QU_CHP_ENTER, 0);

	_startPlayer = g_currentPlayer;
}

// ChangePlayerDialog_selectPlayer (418730)
void ChangePlayerDialog::selectPlayer(int player) {
	static_cast<Button *>(_widgets[g_currentPlayer])->setSelected(false);
	g_currentPlayer = player;
	settings_reloadLevelFlags();
	static_cast<Button *>(_widgets[g_currentPlayer])->setSelected(true);
}

// ChangePlayerDialog_handleMessage (418770)
bool ChangePlayerDialog::handleMessage(Command *cmd) {
	TalkingDialog::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	const int message = cmd->_messageNum;

	if (message == PIC_CHP_EXIT)
		_closeFlag = 1;
	else if (message == PIC_CHP_OK)
		_result = 0;
	else if (message >= PIC_CHP_PLAYER_01 && message < PIC_CHP_PLAYER_01 + kPlayerCount)
		selectPlayer(message - PIC_CHP_PLAYER_01);
	else if (message >= PIC_CHP_PLAYER_01_ALT && message < PIC_CHP_PLAYER_01_ALT + kPlayerCount)
		selectPlayer(message - PIC_CHP_PLAYER_01_ALT);

	return false;
}

// sub_418860: the profile is saved; another one that is chosen in a game scene restarts the scene
void ChangePlayerDialog::onClose() {
	settings_storeToRegistry();

	if (_startPlayer == g_currentPlayer)
		return;

	// ChangePlayerDialog_savedSceneIsGame (418890): the hubs have no level
	if (!_savedScene)
		return;

	const int sceneId = static_cast<uint16>(_savedScene->_sceneId);

	if (sceneId == SC_10 || sceneId == SC_20 || sceneId == SC_30 || sceneId == SC_40 || sceneId == SC_50)
		return;

	// ChangePlayerDialog_reenterSavedScene (4188D0)
	g_ngi->_currentScene = _savedScene;
	sceneObjects_clear();
	g_ngi->_currentScene = _scene;

	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = kMsgPreloadScene;
	cmd->_parentId = sceneId;
	cmd->_excFlags = 2;
	cmd->_param = sceneId;
	cmd->sendMessage();
}

// game_onEndModal (4012E0): the result 6892 leaves the game, a dialog that was talked in resumes
// the sounds
BaseModalObject *game_onEndModal(BaseModalObject *modal) {
	BaseModalObject *next = modal->_parentObj;
	UiDialog *dialog = dynamic_cast<UiDialog *>(modal);

	if (dialog) {
		if (dialog->_result) {
			if (dialog->_result == PIC_EXT_YES)
				NGIEngine::quitGame();
			else
				warning("gameOnEndModal : unexpected %s dialog result: %i.Doing nothing", "dialog", dialog->_result);
		} else if (dynamic_cast<TalkingDialog *>(modal)) {
			Popovich::soundLists_resumeAll();
		}

		dialog->_result = -1;
	}

	delete modal;

	return next;
}

// updateScreen_step (4017D0)
void modalClosed() {
	g_ngi->_modalObject = game_onEndModal(g_ngi->_modalObject);
}

// credits_ctor (417F10)
Credits::Credits() {
	_scene = g_ngi->findScene(SC_CREDITS);
	_credits = _scene ? _scene->findPictureObjectById(PIC_CREDITS_TEXT, 0) : nullptr;

	// guard: the original reads the picture without a test
	const int height = _credits ? _credits->getFullSize().y : 0;

	_countdown = height / 2 + 200;
	_minY = 600 - height;

	if (_credits)
		_credits->setPos(_x, _y);

	_musicState = Popovich::music_saveState();

	GameVar *userData = Popovich::GameLoader_getUserDataVar();
	GameVar *musicVar = userData ? userData->getSubVarByName("MUSIC") : nullptr;

	Popovich::music_load(musicVar ? musicVar->getChildByAttrInt("nIdScene", SC_CREDITS) : nullptr);
}

// credits_dtor (418040)
Credits::~Credits() {
	Popovich::stopAllSoundStreams();
	Popovich::music_restoreState(_musicState);
}

// credits_init (4180B0)
bool Credits::init(int counterdiff) {
	if (!_running && !_extra)
		return false;

	_countdown--;

	if (_countdown < 0)
		_running = 0;

	if (_credits)
		_credits->setPos(_x, _y);

	if (_y > -3500)
		_y -= 2;

	g_ngi->_cursorId = kCursorDefault;
	g_ngi->setCursor(kCursorDefault);
	Popovich::music_tick();

	return UiDialog::init(counterdiff);
}

// game_enterMenu (4048E0): the menus of the book
void game_enterMenu(int sceneId) {
	switch (sceneId) {
	case SC_CREDITS:
		g_ngi->_modalObject = new Credits();
		break;
	case SC_CHANGEPLAYER:
		g_ngi->_modalObject = new ChangePlayerDialog();
		break;
	case SC_ALBUM:
		warning("STUB/untested: AlbumDialog_ctor (4193C0)");
		break;
	default:
		break;
	}
}

// game_openDebugMenu (401360)
void game_openDebugMenu() {
	warning("STUB/untested: DebugMenu_ctor (417530)");
}

} // End of namespace Luntik

} // End of namespace NGI

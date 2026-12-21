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
#include "ngi/modal.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/ui.h"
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
	QU_ALB_ENTER = 6901,
	PIC_ALB_BONUS = 8097,
	PIC_ALB_SLOT_01 = 6848,
	PIC_ALB_MARKER_01 = 6842,
	PIC_ALB_OK = 6840,
	PIC_ALB_EXIT = 6841,
	MSG_ALB_RESPOS = 8096,
	TK_ALB_NOT_DONE = 8090,
	TK_ALB_DONE = 8091,
	TK_ALB_FIRST = 8092,
	TK_ALB_SECOND = 8093,
	TK_ALB_NEXT = 8094,
	TK_ALB_LAST = 8095,
	TK_ALB_INTRO = 7198,
	SND_ALB_DROP = 8139,
	SND_ALB_DONE = 8140,
	kAlbumLevels = 10,
	kAlbumGap = 205,
	kAlbumBase = 1205,
	kAlbumHidden = 1410,
	kAlbumBonusDone = 1138,
	kAlbumScrollTop = 786,
	kCursorHand = 7354,
	kCursorDefault = 7355,
	PIC_DBG_10 = 5002,
	PIC_DBG_52 = 5016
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

// the scenes of the levels in the order of the bits of the level mask
static const int kAlbumLevel[kAlbumLevels] = { 311, 312, 321, 322, 331, 332, 341, 342, 351, 352 };

// album_postRespos (418D80): the dialog moves the stacks
static void albumPostRespos() {
	Command *cmd = new Command(0, kCmdMessage, MSG_ALB_RESPOS, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 3;
	cmd->handle();
}

// AlbumSlot_ctor (4189A0)
AlbumSlot::AlbumSlot(Scene *scene, int picId, int picId2, int picId3, AlbumSlot *above, int sceneId) {
	_pic = scene->findPictureObjectById(static_cast<int16>(picId), 0);
	_pic2 = scene->findPictureObjectById(static_cast<int16>(picId2), 0);
	_pic3 = scene->findPictureObjectById(static_cast<int16>(picId3), 0);
	_sceneId = sceneId;
	_above = above;
}

// AlbumSlot_onClick (418A60)
void AlbumSlot::onLeftDown() {
	if (!_pic || !_pic->hit(mouseX(), mouseY()))
		return;

	if (g_ngi->_currentScene && g_ngi->_currentScene->_dialogs)
		g_ngi->_currentScene->_dialogs->stopTalk(0);

	luntik_say(ANI_LUNTIK, _done ? TK_ALB_DONE : TK_ALB_NOT_DONE);
}

// the place of the picture (vtable slot 8)
static Common::Point picturePos(PictureObject *pic) {
	return Common::Point(pic->pivotX(), pic->pivotY());
}

// moves a picture of the slot by the pixel offset
static void shiftPicture(PictureObject *pic, int dx, int dy) {
	if (!pic)
		return;

	const Common::Point pos = picturePos(pic);

	pic->setPos(pos.x + dx, pos.y + dy);
}

// AlbumSlot_update (418AD0)
void AlbumSlot::updateHover() {
	if (!isEnabled())
		return;

	if (_pic && _pic->hit(mouseX(), mouseY()))
		g_ngi->_cursorId = kCursorHand;

	if (_done) {
		if (_pic2)
			_pic2->_flags |= 4;

		if (_delay) {
			_delay--;
		} else {
			Popovich::sound_playById(SND_ALB_DROP, 0, 0, -1);
			setEnabled(0);
			albumPostRespos();
		}
	}

	if (_offsetY) {
		_offsetY -= _speed;

		if (_offsetY < 0) {
			_speed = -_speed;
			_offsetY = 0;
		}

		shiftPicture(_pic, 0, _speed);
		shiftPicture(_pic3, 0, _speed);
		shiftPicture(_pic2, 0, _speed);
	}
}

// AlbumSlot_setEnabled (418BD0)
void AlbumSlot::setEnabled(int flag) {
	UiWidget::setEnabled(flag);

	// guard: the original sets the flags of the pictures without a test
	if (flag) {
		if (_pic)
			_pic->_flags |= 4;

		if (_pic3)
			_pic3->_flags |= 4;
	} else {
		if (_pic)
			_pic->_flags &= ~4;

		if (_pic3)
			_pic3->_flags &= ~4;

		if (_pic2)
			_pic2->_flags &= ~4;
	}
}

// AlbumSlot_stackPosition (418C30)
void AlbumSlot::stackPosition(int now) {
	const int target = _above ? _above->getPos().y - kAlbumGap : kAlbumBase;

	_offsetX = 0;
	_offsetY = target - getPos().y;

	if (!now)
		return;

	shiftPicture(_pic, _offsetX, _offsetY);
	shiftPicture(_pic3, _offsetX, _offsetY);
	shiftPicture(_pic2, _offsetX, _offsetY);
	_offsetX = 0;
	_offsetY = 0;
}

// AlbumSlot_getPos (418CF0)
Common::Point AlbumSlot::getPos() const {
	if (isEnabled()) {
		const Common::Point pos = _pic ? picturePos(_pic) : Common::Point();

		return Common::Point(pos.x + _offsetX, pos.y + _offsetY);
	}

	if (_above)
		return _above->getPos();

	return Common::Point(_pic ? picturePos(_pic).x : 0, kAlbumHidden);
}

// AlbumSlot_getOffset (418E00)
Common::Point AlbumSlot::getOffset() const {
	if (!isEnabled())
		return Common::Point(0, 0);

	if (_done)
		return Common::Point(-1, -1);

	return Common::Point(_offsetX, _offsetY);
}

// AlbumBonus_setEnabled (418EC0): always shown
void AlbumBonus::setEnabled(int flag) {
	if (_pic)
		_pic->_flags |= 4;
}

// AlbumBonus_update (418ED0)
void AlbumBonus::updateHover() {
	AlbumSlot::updateHover();

	if (getPos().y == kAlbumBonusDone)
		_outroDue = true;
}

// AlbumBonus_stackPosition (418F80): the prize is above the higher of its two columns
void AlbumBonus::stackPosition(int now) {
	if (_other && _above && _other->getPos().y < _above->getPos().y)
		SWAP(_above, _other);

	AlbumSlot::stackPosition(0);
	_offsetY -= 67;

	if (now) {
		shiftPicture(_pic, _offsetX, _offsetY);
		_offsetX = 0;
		_offsetY = 0;
	}
}

// AlbumDialog_ctor (4193C0)
AlbumDialog::AlbumDialog(int level) {
	_level = level;
	_scene = g_ngi->findScene(SC_ALBUM);

	addWidget(new AlbumBonus(_scene, PIC_ALB_BONUS));

	for (int i = 0; i < kAlbumLevels; i++)
		addWidget(new AlbumSlot(_scene, PIC_ALB_SLOT_01 + i, PIC_ALB_SLOT_01 + 10 + i, PIC_ALB_SLOT_01 + 20 + i, nullptr, kAlbumLevel[i]));

	// two columns of five, the prize over both
	for (int i = 1; i <= 8; i++)
		slot(i)->_above = slot(i + 2);

	AlbumBonus *bonus = static_cast<AlbumBonus *>(_widgets[0]);

	bonus->_other = slot(2);
	bonus->_above = slot(1);

	for (int i = 0; i < kPlayerCount; i++)
		addWidget(new Marker(_scene, PIC_ALB_MARKER_01 + i, 0));

	static_cast<Marker *>(_widgets[1 + kAlbumLevels + g_currentPlayer])->show();

	addWidget(new Button(_scene, PIC_ALB_EXIT, SND_00_042));
	addWidget(new Button(_scene, PIC_ALB_OK, SND_00_042));

	if (level != -1)
		g_levelFlags &= ~(1u << level);

	refreshSlots(-1);
	setSlotsStack(1);
	enter();
	runQueueByIdWithAni(nullptr, QU_ALB_ENTER, 0);

	g_ngi->_currentScene->_x = 0;
	g_ngi->_currentScene->_y = kAlbumScrollTop;
}

AlbumSlot *AlbumDialog::slot(int index) const {
	return static_cast<AlbumSlot *>(_widgets[index]);
}

// AlbumDialog_dtorBody (419D10)
AlbumDialog::~AlbumDialog() {
	// guard: pow(2, -1) is 0 for the original, the shift needs a valid level
	if (_level >= 0)
		g_levelFlags |= 1u << _level;

	settings_saveLevelFlags();
}

// AlbumDialog_handleMessage (419F40)
bool AlbumDialog::handleMessage(Command *cmd) {
	TalkingDialog::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case PIC_ALB_OK:
		_result = 0;
		break;
	case PIC_ALB_EXIT:
		_closeFlag = 1;
		break;
	case MSG_ALB_RESPOS:
		setSlotsStack(0);
		break;
	default:
		break;
	}

	return false;
}

// AlbumDialog_init (419D80)
bool AlbumDialog::init(int counterdiff) {
	Scene *scene = g_ngi->_currentScene;
	const bool scrolling = scene->_x || scene->_y;

	switch (_state) {
	case 1:
		if (!scrolling) {
			luntik_say(ANI_LUNTIK, getTalkId());
			_state = 2;
		}

		break;
	case 2:
		if (!scene->_dialogs->isTalking(0)) {
			if (_level != -1) {
				g_levelFlags |= 1u << _level;
				scene->_y = g_ngi->_scrollSpeed * ((slot(_level + 1)->getPos().y - 1331) / g_ngi->_scrollSpeed);
			}

			_state = 4;
		}

		break;
	case 4:
		if (!scrolling) {
			refreshSlots(_level);
			setSlotsStack(1);
			_state = 8;
		}

		break;
	case 8:
		if (allSlotsSettled()) {
			Popovich::sound_playById(SND_ALB_DONE, 0, 0, -1);
			scene->_x = 0;
			scene->_y = kAlbumScrollTop;
			_state = 16;
		}

		break;
	default:
		break;
	}

	// the close flag lets the base class end this dialog and ask the exit question
	const bool closing = _closeFlag != 0;
	const bool result = TalkingDialog::init(counterdiff);

	if (closing)
		return result;

	// the prize is at its place: the end of the game
	if (static_cast<AlbumBonus *>(_widgets[0])->_outroDue)
		return playOutro();

	return result;
}

// AlbumBonus_update (418ED0): the movie plays first, then the album is closed
bool AlbumDialog::playOutro() {
	ModalVideoPlayer *player = new ModalVideoPlayer();

	player->_parentObj = nullptr;
	player->_endCommand = nullptr;
	Dobrynya::playVideo(player, "outro.avi");

	// this dialog is gone after the call
	game_onEndModal(this);
	g_ngi->_modalObject = player;

	return true;
}

// AlbumDialog_refreshSlots (419FA0)
void AlbumDialog::refreshSlots(int level) {
	_widgets[0]->setEnabled(1);

	for (int i = 1; i <= kAlbumLevels; i++) {
		AlbumSlot *item = slot(i);

		if (i - 1 == level) {
			item->setEnabled(1);
			item->markDone();
		} else if (g_levelFlags & (1u << (i - 1))) {
			item->setEnabled(0);
		} else {
			item->setEnabled(1);
		}
	}
}

// AlbumDialog_setSlotsStack (41A030): the last widget of the stack first
void AlbumDialog::setSlotsStack(int now) {
	for (int i = kAlbumLevels; i >= 0; i--)
		static_cast<AlbumSlot *>(_widgets[i])->stackPosition(now);
}

// AlbumDialog_allSlotsSettled (41A060)
bool AlbumDialog::allSlotsSettled() const {
	for (int i = kAlbumLevels; i >= 0; i--) {
		if (static_cast<AlbumSlot *>(_widgets[i])->getOffset().y)
			return false;
	}

	return true;
}

// AlbumDialog_countFinished (41A0A0)
int AlbumDialog::countFinished() const {
	int count = 0;

	for (int i = 0; i < kAlbumLevels; i++) {
		if (g_levelFlags & (1u << i))
			count++;
	}

	return _level != -1 ? count + 1 : count;
}

// AlbumDialog_getTalkId (41A0F0)
int AlbumDialog::getTalkId() const {
	if (_level == -1)
		return TK_ALB_INTRO;

	switch (countFinished()) {
	case 1:
		return TK_ALB_FIRST;
	case 2:
		return TK_ALB_SECOND;
	case 10:
		return TK_ALB_LAST;
	default:
		return TK_ALB_NEXT;
	}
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
		g_ngi->_modalObject = new AlbumDialog(-1);
		break;
	default:
		break;
	}
}

// DebugMenu_ctor (417530): the fifteen buttons PIC_DBG_10 to PIC_DBG_52
DebugMenu::DebugMenu() {
	_scene = Popovich::GameLoader_getOrLoadScene(g_ngi->_gameLoader.get(), SC_DBGMENU);

	for (int id = PIC_DBG_10; id <= PIC_DBG_52; id++)
		addWidget(new Button(_scene, id, SND_00_042));
}

// DebugMenu_handleMessage (417A90): a button preloads the scene of its picture id
bool DebugMenu::handleMessage(Command *cmd) {
	if (UiDialog::handleMessage(cmd))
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

	delete _parentObj;
	_parentObj = nullptr;

	Popovich::GameLoader_preloadScene(g_ngi->_gameLoader.get(), SC_DBGMENU, cmd->_messageNum);
	_result = cmd->_messageNum;

	return false;
}

// game_openDebugMenu (401360)
void game_openDebugMenu() {
	g_ngi->_modalObject = new DebugMenu();
}

} // End of namespace Luntik

} // End of namespace NGI

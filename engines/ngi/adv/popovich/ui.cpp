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

#include "common/debug.h"
#include "common/system.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/debugchannels.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/ui.h"

namespace NGI {

namespace Popovich {

// the cursor ids of the dialogs (dialogCursorId, 47D454): the arrow and the hand
enum {
	kCursorArrow = 311,
	kCursorHand = 312
};

// the mouse in the coordinates of the scene (X, Y 47E828) and of the window (Point 47E830)
static int sceneMouseX() {
	return g_ngi->_mouseVirtX;
}

static int sceneMouseY() {
	return g_ngi->_mouseVirtY;
}

static int windowMouseX() {
	return g_ngi->_mouseScreenPos.x;
}

static int windowMouseY() {
	return g_ngi->_mouseScreenPos.y;
}

// a message of the dialog for the modal on top (game_dispatchMessage 409190)
static void sendDialogMessage(int message, int param, int excFlags) {
	Command *cmd = new Command(0, kCmdMessage, message, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= excFlags;
	cmd->_param = param;
	cmd->handle();
}

// logo_ctor (4274F0), credits_ctor (422CB0): a black DIB_8888 picture with the texture alpha
static void drawCover(const Common::Rect &rect, byte alpha) {
	Bitmap cover;

	cover._width = rect.width();
	cover._height = rect.height();
	cover._type = MKTAG('C', 'B', 0x88, 0x88);
	cover._dataSize = 4 * cover._width * cover._height;
	cover._surface = new Graphics::ManagedSurface();
	cover._surface->create(cover._width, cover._height, Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24));
	cover._surface->fillRect(Common::Rect(0, 0, cover._width, cover._height), 0xFF000000);
	cover.putDib(rect.left, rect.top, Palette(), alpha);
}

// uiWidget_setEnabled (424060)
void UiWidget::setEnabled(int flag) {
	if (flag)
		_flags &= ~0x10;
	else
		_flags |= 0x10;
}

// uiWidget_isEnabled (424080)
bool UiWidget::isEnabled() const {
	return !(_flags & 0x10);
}

// uiButton_ctor (424100)
UiButton::UiButton(Scene *scene, int msg, int picId) {
	_pic = scene->findPictureObjectById((int16)picId, 0);

	// Texture_getPixelData: the picture is loaded
	if (_pic->_picture)
		_pic->_picture->getPixelData();

	_pic->setFlags(0);
	_msg = msg;
}

// uiButton_dtor (4240B0)
UiButton::~UiButton() {
	_pic->setFlags(0);
}

// uiButton_updateHover (4241E0)
void UiButton::updateHover() {
	if (!isEnabled() || !_pic->hit(sceneMouseX(), sceneMouseY())) {
		_pic->setFlags(0);
		return;
	}

	_pic->setFlags(4);
	g_ngi->_cursorId = kCursorHand;
}

// uiButton_onClick (424230)
void UiButton::onLeftDown() {
	if (!isEnabled())
		return;

	if (!_pic->hit(sceneMouseX(), sceneMouseY()))
		return;

	sendDialogMessage(_msg, 0, 3);
}

// uiButton_draw (4242E0)
void UiButton::draw() {
	if (_pic->_flags & 4)
		_pic->render();
}

// uiImage_ctor (4248C0)
UiImage::UiImage(Scene *scene, int picId) {
	_pic = scene->findPictureObjectById((int16)picId, 0);
	_pic->setFlags(4);
}

// the destructor of uiImage (424870)
UiImage::~UiImage() {
	if (_pic)
		_pic->setFlags(0);
}

// the slot of uiImage is uiButton_draw (4242E0)
void UiImage::draw() {
	if (_pic->_flags & 4)
		_pic->render();
}

// uiSlider_ctor (424370)
UiSlider::UiSlider(Scene *scene, int xLeft, int xRight, int y, int msg, int thumbId, int hoverId, int steps) {
	_hoverThumb = scene->findPictureObjectById((int16)hoverId, 0);
	_hoverThumb->setFlags(0);
	_thumb = scene->findPictureObjectById((int16)thumbId, 0);
	_thumb->setFlags(4);
	_xLeft = xLeft;
	_msg = msg;
	_xRight = xRight;
	_value = 0.0;
	_y = y;
	_halfWidth = _thumb->getFullSize().x / 2;
	_steps = steps;
	_dragging = 0;

	apply();
}

// uiSlider_dtor (424310)
UiSlider::~UiSlider() {
	_hoverThumb->setFlags(0);
	_thumb->setFlags(0);
}

// uiSlider_onMouseDown (424440)
void UiSlider::onLeftDown() {
	if (windowMouseX() >= _xLeft - _halfWidth && windowMouseX() <= _xRight + _halfWidth) {
		if (abs(windowMouseY() - _y) <= _halfWidth)
			_dragging = 1;
	}
}

// the value from the cursor position, snapped to the steps (onMouseUp 424480, update 424640)
void UiSlider::followMouse() {
	if (_steps <= 0) {
		_value = (double)(windowMouseX() - _xLeft) / (double)(_xRight - _xLeft);
	} else {
		const double steps = (double)(_steps - 1);
		const double pos = (double)(windowMouseX() - _xLeft) * steps / (double)(_xRight - _xLeft);
		const double half = pos < 0.0 ? -0.5 : 0.5;

		_value = (double)(int)(int64)(pos + half) / steps;
	}

	if (_value < 0.0)
		_value = 0.0;

	if (_value > 1.0)
		_value = 1.0;
}

// uiSlider_onMouseUp (424480)
void UiSlider::onLeftUp() {
	if (!_dragging)
		return;

	followMouse();
	apply();
	_dragging = 0;
}

// uiSlider_apply (424560)
void UiSlider::apply() {
	Command *cmd = new Command(0, kCmdMessage, _msg, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 2;

	const int x = _xLeft + (int64)((double)(_xRight - _xLeft) * _value);

	cmd->_param = (int64)(_value * 1000.0);

	_hoverThumb->setPos(x - _halfWidth, _y - _halfWidth);
	_thumb->setPos(x - _halfWidth, _y - _halfWidth);

	cmd->handle();
}

// uiSlider_update (424640)
void UiSlider::updateHover() {
	if (_dragging) {
		_hoverThumb->setFlags(4);
		g_ngi->_cursorId = kCursorHand;
		followMouse();
		apply();
		return;
	}

	if (!_hoverThumb->hit(windowMouseX(), windowMouseY())) {
		if (_hoverThumb->_flags & 4)
			_hoverThumb->setFlags(0);
	} else if (!(_hoverThumb->_flags & 4)) {
		_hoverThumb->setFlags(4);
	}

	if (windowMouseX() >= _xLeft - _halfWidth && windowMouseX() <= _xRight + _halfWidth) {
		if (abs(windowMouseY() - _y) <= _halfWidth)
			g_ngi->_cursorId = kCursorHand;
	}
}

// uiSlider_setValue (4247C0)
void UiSlider::setValue(double value) {
	if (value >= 0.0) {
		if (value > 1.0)
			value = 1.0;

		_value = value;
	} else {
		_value = 0.0;
	}

	apply();
}

// uiSlider_draw (424810)
void UiSlider::draw() {
	if (_hoverThumb->_flags & 4)
		_hoverThumb->render();
	else
		_thumb->render();
}

// radioItem_ctor (427070): a picture of its own that shares the texture
RadioItem::RadioItem(Scene *scene, int picId) {
	PictureObject *source = scene->findPictureObjectById((int16)picId, 0);

	_pic = new PictureObject(source);
	_pic->setFlags(4);
}

// the destructor of radioItem (427160)
RadioItem::~RadioItem() {
	delete _pic;
}

// radioItem_draw (4271C0)
void RadioItem::draw() {
	if (isEnabled() && _pic)
		_pic->render();
}

// radioItem_setPos (4271E0)
void RadioItem::setPos(int x, int y) {
	if (_pic)
		_pic->setPos(x, y);
}

// radioItem_hitTest (427210)
bool RadioItem::hitTest() {
	if (_pic)
		return _pic->hit(sceneMouseX(), sceneMouseY());

	return false;
}

// radioGroup_ctor (427260)
RadioGroup::RadioGroup(Scene *scene, int picId, const int *positions, int count, int selected) {
	_selected = selected >= count ? 0 : selected;

	for (int i = 0; i < count; i++) {
		RadioItem *item = new RadioItem(scene, picId);

		item->setPos(positions[2 * i], positions[2 * i + 1]);
		item->setEnabled(0);

		_items.push_back(item);
	}

	_items[_selected]->setEnabled(1);
}

// the destructor of radioGroup (427370)
RadioGroup::~RadioGroup() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i];
}

// radioGroup_onClick (427490)
void RadioGroup::onLeftDown() {
	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]->isEnabled() || !_items[i]->hitTest())
			continue;

		_items[i]->setEnabled(1);
		_items[_selected]->setEnabled(0);
		_selected = i;

		return;
	}
}

// radioGroup_updateHover (427410)
void RadioGroup::updateHover() {
	for (uint i = 0; i < _items.size(); i++) {
		if (!_items[i]->isEnabled() && _items[i]->hitTest()) {
			g_ngi->_cursorId = kCursorHand;
			return;
		}
	}
}

// radioGroup_draw (427460)
void RadioGroup::draw() {
	for (uint i = 0; i < _items.size(); i++)
		_items[i]->draw();
}

// uiScreen_dtor (423530)
UiScreen::~UiScreen() {
	deleteWidgets();
}

// uiScreen_deleteWidgets (423620)
void UiScreen::deleteWidgets() {
	for (uint i = 0; i < _widgets.size(); i++)
		delete _widgets[i];

	_widgets.clear();
}

void UiScreen::addWidget(UiWidget *widget) {
	_widgets.push_back(widget);
}

// uiScreen_update (423670)
void UiScreen::update() {
	if (_scene) {
		_scene->draw();
		return;
	}

	if (_parentObj)
		_parentObj->update();

	for (uint i = 0; i < _widgets.size(); i++)
		_widgets[i]->draw();
}

// uiScreen_init (4236C0)
bool UiScreen::init(int counterdiff) {
	g_ngi->_cursorId = kCursorArrow;

	for (uint i = 0; i < _widgets.size(); i++)
		_widgets[i]->updateHover();

	if (_result >= 0)
		return false;

	g_ngi->setCursor(g_ngi->_cursorId);

	return true;
}

// uiScreen_handleMessage (423710)
bool UiScreen::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		for (uint i = 0; i < _widgets.size(); i++)
			_widgets[i]->onLeftDown();

		return false;
	case kMsgLButtonUp:
		for (uint i = 0; i < _widgets.size(); i++)
			_widgets[i]->onLeftUp();

		return false;
	case kMsgKeyDown:
		if (cmd->_param != 27)
			return false;

		onClose();
		_result = 0;
		return true;
	case kMsgRButtonDown2004:
		for (uint i = 0; i < _widgets.size(); i++)
			_widgets[i]->onRightDown();

		return false;
	default:
		return false;
	}
}

// logo_ctor (4274F0)
Logo::Logo() {
	_logo = g_ngi->_currentScene->findPictureObjectById(2520, 0);
}

// logo_init (4276B0)
bool Logo::init(int counterdiff) {
	if (!_counter && _alpha == 0xFF)
		_finished = 1;

	const bool open = _finished == 0;

	if (_counter) {
		if (_counter != 100) {
			_counter--;
			g_ngi->setCursor(0);

			return open;
		}

		if (_alpha)
			_alpha -= 3;
		else
			_counter = 99;
	} else {
		_alpha += 3;
	}

	g_ngi->setCursor(0);

	return open;
}

// logo_update (427740)
void Logo::update() {
	_logo->render();

	drawCover(Common::Rect(215, 160, 215 + 375, 160 + 210), _alpha);
}

// logo_handleMessage (427760)
bool Logo::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
	case kMsgRButtonDown2004:
		_finished = 1;
		return true;
	case kMsgKeyDown:
		if (cmd->_param == 13 || cmd->_param == 27 || cmd->_param == 32) {
			_finished = 1;
			return true;
		}

		return false;
	default:
		return false;
	}
}

// the child of the node MUSIC with the name and the attribute (GameVar_findSubVarByAttrInt 439480)
static GameVar *findSubVarByAttrInt(GameVar *var, const char *name, const char *attr, int value) {
	if (!var)
		return nullptr;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (!scumm_stricmp(child->_varName.c_str(), name) && child->getAttrAsInt(attr) == value)
			return child;
	}

	return nullptr;
}

// uiScreen_initRuntimeStruct (423210): the cursor callback of SC_MAINMENU, the cursor id is 0
int uiScreen_initRuntimeStruct(int *cursor, int objectId, CObject *arg3) {
	*cursor = 0;

	return 1;
}

// credits_create (422C50)
int credits_create() {
	g_ngi->_modalObject = new Credits();

	return 1;
}

// credits_ctor (422CB0)
Credits::Credits() {
	_scene = g_ngi->findScene(2463);
	_credits = _scene->findPictureObjectById(2466, 0);
	_running = 1;
	_fadedIn = 0;
	_fade = 0;
	_countdown = _credits->getFullSize().y / 2 + 100;
	_y = 530;
	_minY = 600 - _credits->getFullSize().y;
	_x = 194;
	_credits->setPos(_x, _y);

	_close = new UiButton(_scene, 2464, 2464);
	_musicState = music_saveState();

	GameVar *music = GameLoader_getUserDataVar()->getSubVarByName("MUSIC");

	music_load(findSubVarByAttrInt(music, "SCENEMUSIC", "nIdScene", 2463));
}

// credits_dtor (422ED0)
Credits::~Credits() {
	delete _close;

	if (_scene != g_ngi->_currentScene)
		g_ngi->_gameLoader->unloadScene(2463);

	_scene = nullptr;
	_credits = nullptr;

	g_ngi->stopAllSoundStreams();
	music_restoreState(_musicState);
}

// credits_init (422F80)
bool Credits::init(int counterdiff) {
	if (_running || _fadedIn) {
		_countdown--;

		if (_countdown < 0)
			_running = 0;

		_credits->setPos(_x, _y);

		if (_y > -3310)
			_y -= 2;

		g_ngi->_cursorId = kCursorArrow;
		_close->updateHover();
		g_ngi->setCursor(g_ngi->_cursorId);
		music_tick();

		return true;
	}

	if (_parentObj)
		return false;

	Menu *menu = new Menu();

	menu->_fromStart = 1;
	g_ngi->_modalObject = menu;

	delete this;

	return true;
}

// credits_handleMessage (423070)
bool Credits::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		_close->onLeftDown();
		break;
	case kMsgKeyDown:
		if (cmd->_param == 27) {
			_running = 0;
			return true;
		}

		break;
	case 2464:
		_running = 0;
		return false;
	default:
		break;
	}

	return false;
}

// credits_update (4230C0)
void Credits::update() {
	if (!_fadedIn) {
		if (_running) {
			setFade((float)_fade, 1);
			_fade++;
		}
	} else if (!_running) {
		setFade((float)_fade, 0);
		_fade--;
	}

	_scene->draw();

	drawCover(Common::Rect(187, 160, 187 + 459, 160 + 273), _coverAlpha);

	_close->draw();
}

// credits_setFade (423130)
void Credits::setFade(float step, int in) {
	if (in) {
		if (step == 49.0f)
			_fadedIn = 1;
	} else if (step == 0.0f) {
		_fadedIn = 0;
	}

	_coverAlpha = (byte)(int)((1.0 - step * 0.02f) * 255.0);
}

// the video modal (ModalVideoPlayer_ctor 427EF0) is the modal on top, the video plays at once
static void playVideo(const char *name) {
	debugC(1, kDebugInfo, "INFO t %u video %s", g_system->getMillis(), transCyrillic(name));

	ModalVideoPlayer *player = new ModalVideoPlayer();

	g_ngi->_modalObject = player;

	// the headless recorder cannot time a video: the flag skipIntro ends it at once
	if (DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
		return;

	player->play(name);
}

// intro_playIntro1 (423440)
int intro_playIntro1() {
	if (g_ngi->_flgPlayIntro)
		playVideo("intro1.avi");

	return 1;
}

// the progress of the intro: g_introLogo (47FB38), 47FB3C, 47FB40, 47FB44
static int g_introLogo = 0;
static int g_introVideo2 = 0;
static int g_introVideo3 = 0;
static int g_introVideo1 = 0;

// intro_messageHandler (423220)
int intro_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgUpdate || !g_ngi->_currentScene || g_ngi->_modalObject)
		return 0;

	if (g_ngi->_flgPlayIntro) {
		if (!g_introLogo) {
			g_introLogo = 1;
			g_ngi->_modalObject = new Logo();

			return 0;
		}

		if (!g_introVideo2) {
			g_introVideo2 = 1;
			playVideo("intro2.avi");

			return 0;
		}

		if (!g_introVideo3) {
			g_introVideo3 = 1;
			playVideo("intro3.avi");

			return 0;
		}

		if (!g_introVideo1) {
			g_introVideo1 = 1;
			playVideo("intro.avi");

			return 0;
		}
	}

	g_ngi->_gameLoader->preloadScene(6087, 5356);

	return 0;
}

} // End of namespace Popovich

} // End of namespace NGI

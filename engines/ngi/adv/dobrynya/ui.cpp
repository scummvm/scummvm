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
#include "common/savefile.h"
#include "common/system.h"

#include "engines/metaengine.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/debugchannels.h"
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

// the mouse in the scene (4936A0, 4936A4) and in the window (Point 4936A8)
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

// uiScreen_init (423180)
bool UiScreen::init(int counterdiff) {
	g_ngi->_cursorId = kCursorArrow;

	for (uint i = 0; i < _widgets.size(); i++)
		_widgets[i]->updateHover();

	if (_result >= 0) {
		onClose();

		return false;
	}

	g_ngi->setCursor(g_ngi->_cursorId);

	return true;
}

// uiScreen_handleMessage (4231E0)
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

// uiButton_ctorSameId (423360)
UiButton::UiButton(Scene *scene, int id) : Popovich::UiButton(scene, id, id) {
}

// uiButton_updateHover (4233D0)
void UiButton::updateHover() {
	if (!isEnabled() || !_pic->hit(sceneMouseX(), sceneMouseY())) {
		_pic->setFlags(0);
		return;
	}

	_pic->setFlags(4);
	g_ngi->_cursorId = kCursorHand;
}

// uiHoverButton_ctor (422480)
HoverButton::HoverButton(Scene *scene, int id, BaseModalObject *owner) : UiButton(scene, id) {
	initCommands(owner);
}

// uiHoverButton_dtor (422500)
HoverButton::~HoverButton() {
	_owner = nullptr;
}

// uiHoverButton_initCommands (422570)
void HoverButton::initCommands(BaseModalObject *owner) {
	_owner = owner;
	_hoverOn._cmd = kCmdMessage;
	_hoverOn._messageNum = kMsgHoverOn;
	_hoverOn._param = _msg;
	_hoverOff._cmd = kCmdMessage;
	_hoverOff._messageNum = kMsgHoverOff;
	_hoverOff._param = _msg;
}

// uiHoverButton_updateHover (4225B0)
void HoverButton::updateHover() {
	if (isEnabled() && _pic->hit(sceneMouseX(), sceneMouseY())) {
		_pic->setFlags(4);
		g_ngi->_cursorId = kCursorHand;

		if (_owner)
			_owner->handleMessage(&_hoverOn);
	} else {
		_pic->setFlags(0);

		if (_owner)
			_owner->handleMessage(&_hoverOff);
	}
}

// uiSlider_ctor (423560)
UiSlider::UiSlider(Scene *scene, int xLeft, int xRight, int y, int msg, int thumbId, int hoverId, int steps) :
		Popovich::UiSlider(scene, xLeft, xRight, y, msg, thumbId, hoverId, steps) {
}

// the value from the cursor position, snapped to the steps (uiSlider_update 423830)
static void sliderFollowMouse(UiSlider *slider) {
	if (slider->_steps <= 0) {
		slider->_value = (double)(windowMouseX() - slider->_xLeft) / (double)(slider->_xRight - slider->_xLeft);
	} else {
		const double steps = (double)(slider->_steps - 1);
		const double pos = (double)(windowMouseX() - slider->_xLeft) * steps / (double)(slider->_xRight - slider->_xLeft);
		const double half = pos < 0.0 ? -0.5 : 0.5;

		slider->_value = (double)(int)(int64)(pos + half) / steps;
	}

	if (slider->_value < 0.0)
		slider->_value = 0.0;

	if (slider->_value > 1.0)
		slider->_value = 1.0;
}

// uiSlider_update (423830)
void UiSlider::updateHover() {
	if (_dragging) {
		_hoverThumb->setFlags(4);
		g_ngi->_cursorId = kCursorHand;
		sliderFollowMouse(this);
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

// uiImage_dtor (423A60); the picture of a radio item is never owned, so it is only hidden
UiImage::~UiImage() {
	if (!_pic)
		return;

	if (_owned)
		delete _pic;
	else
		_pic->setFlags(0);
}

// radioItem_ctor (423F40): a picture of its own that shares the texture
RadioItem::RadioItem(Scene *scene, int picId) {
	PictureObject *source = scene->findPictureObjectById((int16)picId, 0);

	// the texture is loaded first (MemoryObject vt+32)
	if (source->_picture)
		source->_picture->getPixelData();

	_pic = new PictureObject(source);
	_pic->setFlags(4);
}

// radioItem_draw (424090)
void RadioItem::draw() {
	if (isEnabled() && _pic)
		_pic->render();
}

// radioItem_setPos (4240B0)
void RadioItem::setPos(int x, int y) {
	if (_pic)
		_pic->setPos(x, y);
}

// radioItem_hitTest (4240E0)
bool RadioItem::hitTest() {
	if (_pic)
		return _pic->hit(sceneMouseX(), sceneMouseY());

	return false;
}

// radioGroup_ctor (424130)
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

RadioGroup::~RadioGroup() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i];
}

// radioGroup_onClick (424360)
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

// radioGroup_updateHover (4242E0)
void RadioGroup::updateHover() {
	for (uint i = 0; i < _items.size(); i++) {
		if (!_items[i]->isEnabled() && _items[i]->hitTest()) {
			g_ngi->_cursorId = kCursorHand;
			return;
		}
	}
}

// radioGroup_draw (424330)
void RadioGroup::draw() {
	for (uint i = 0; i < _items.size(); i++)
		_items[i]->draw();
}

// saveSlot_ctor (423B60)
SaveSlot::SaveSlot(Scene *scene, int msg, int frameId, int highlightId, const Common::Rect &rect, int index, int saving,
		const Common::Point &highlightOffset, const Common::Point &frameOffset) {
	_msg = msg;
	_left = rect.left;
	_bottom = rect.bottom;
	_right = rect.right;
	_top = rect.top;
	_index = index;
	_saving = saving;

	PictureObject *highlight = scene->findPictureObjectById((int16)highlightId, 0);

	_highlight = highlight ? highlight->_picture : nullptr;

	PictureObject *frame = scene->findPictureObjectById((int16)frameId, 0);

	_frame = frame ? frame->_picture : nullptr;
	_hovered = 0;
	_thumbnail = nullptr;

	loadThumbnail();

	_highlightDx = highlightOffset.x;
	_highlightDy = highlightOffset.y;
	_frameDx = frameOffset.x;
	_frameDy = frameOffset.y;
}

SaveSlot::~SaveSlot() {
	if (_thumbnail) {
		_thumbnail->free();
		delete _thumbnail;
	}
}

// saveSlot_loadThumbnail (423E20): the footer thumbnail scaled to 108 x 81 (screen_makeThumbnail)
void SaveSlot::loadThumbnail() {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(_index)));

	if (!file)
		return;

	ExtendedSavegameHeader header;

	if (!MetaEngine::readSavegameHeader(file.get(), &header, false))
		return;

	if (!header.thumbnail)
		return;

	Graphics::Surface *scaled = header.thumbnail->scale(108, 81, true);

	header.thumbnail->free();
	delete header.thumbnail;

	if (!scaled)
		return;

	_thumbnail = scaled->convertTo(g_ngi->_backgroundSurface.format);

	scaled->free();
	delete scaled;
}

// saveSlot_updateHover (423C90)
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

// saveSlot_onClick (423CE0)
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

// saveSlot_draw (423DA0)
void SaveSlot::draw() {
	if (_thumbnail)
		g_ngi->_backgroundSurface.blitFrom(*_thumbnail, Common::Point(_left, _top));

	if (_frame)
		_frame->render(_left + _frameDx, _top + _frameDy, 0, 0);

	if (_hovered && _highlight)
		_highlight->render(_left + _highlightDx, _top + _highlightDy, 0, 0);
}

// The ids of the authors (gameobj.h)
enum {
	SC_COMMON = 300,
	PIC_PIPE_LOGO = 8391
};

// ModalVideoPlayer_play (4246f0)
void playVideo(ModalVideoPlayer *player, const char *name) {
	debugC(1, kDebugInfo, "INFO t %u video %s", g_system->getMillis(), transCyrillic(name));

	// the headless recorder cannot time a video: the flag skipIntro ends it at once
	if (player && !DebugMan.isDebugChannelEnabled(kDebugSkipIntro))
		player->play(name);
}

// logo_ctor (4203F0): a black DIB_8888 picture with the texture alpha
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

// mainmenu_drawBackground (4201D0)
void mainmenu_drawBackground() {
	Popovich::video_clearScreen();
}

// logo_ctor (4203F0)
Logo::Logo() {
	Scene *scene = g_ngi->findScene(SC_COMMON);

	// guard: the original reads the scene without a test
	_logo = scene ? scene->findPictureObjectById(PIC_PIPE_LOGO, 0) : nullptr;
}

// logo_init (4205B0)
bool Logo::init(int counterdiff) {
	if (!_counter && _alpha == 0xFF)
		_finished = 1;

	const bool open = _finished == 0;

	if (_counter) {
		if (_counter != 100)
			_counter--;
		else if (_alpha)
			_alpha -= 3;
		else
			_counter = 99;
	} else {
		_alpha += 3;
	}

	g_ngi->setCursor(0);

	if (!_finished)
		return open;

	// the modal object 493B08 = +4, the movie plays on the next player of the chain
	g_ngi->_modalObject = _parentObj;

	playVideo(dynamic_cast<ModalVideoPlayer *>(_parentObj), "intro2.avi");

	_finished = 0;

	delete this;

	return true;
}

// logo_update (420670)
void Logo::update() {
	if (_logo)
		_logo->render();

	drawCover(Common::Rect(215, 160, 215 + 375, 160 + 210), _alpha);
}

// logo_handleMessage (420690)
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

// The ids of the authors (gameobj.h)
enum {
	SC_CREDITSMENU = 907,
	PIC_CREDITS_TEXT = 8392
};

// the child of the node MUSIC with the name and the attribute (GameVar_findSubVarByAttrInt 439310)
static GameVar *findSubVarByAttrInt(GameVar *var, const char *name, const char *attr, int value) {
	if (!var)
		return nullptr;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (!scumm_stricmp(child->_varName.c_str(), name) && child->getAttrAsInt(attr) == value)
			return child;
	}

	return nullptr;
}

// credits_ctor (422B50)
Credits::Credits() {
	_scene = g_ngi->findScene(SC_CREDITSMENU);
	_credits = _scene->findPictureObjectById(PIC_CREDITS_TEXT, 0);
	_running = 1;
	_extra = 0;
	_countdown = _credits->getFullSize().y / 2 + 200;
	_y = 530;
	_minY = 600 - _credits->getFullSize().y;
	_x = 194;
	_credits->setPos(_x, _y);
	_musicState = Popovich::music_saveState();

	GameVar *music = Popovich::GameLoader_getUserDataVar()->getSubVarByName("MUSIC");

	Popovich::music_load(findSubVarByAttrInt(music, "SCENEMUSIC", "nIdScene", SC_CREDITSMENU));
}

// credits_dtor (422C80)
Credits::~Credits() {
	g_ngi->stopAllSoundStreams();
	Popovich::music_restoreState(_musicState);
}

// credits_init (422CF0)
bool Credits::init(int counterdiff) {
	if (!_running && !_extra)
		return false;

	_countdown--;

	if (_countdown < 0)
		_running = 0;

	_credits->setPos(_x, _y);

	if (_y > -3500)
		_y -= 2;

	g_ngi->_cursorId = kCursorArrow;
	g_ngi->setCursor(kCursorArrow);
	Popovich::music_tick();

	return UiScreen::init(counterdiff);
}

// modalObject_ctor (422D90)
ModalObject::ModalObject(int pictureId, int time) {
	_pictureId = pictureId;
	_picture = nullptr;
	_active = 1;
	_time = time;
}

// modalObject_setup (422DD0)
bool ModalObject::initPicture() {
	if (_pictureId) {
		Scene *scene = g_ngi->findScene(SC_COMMON);

		if (scene)
			_picture = scene->findPictureObjectById((int16)_pictureId, 0);

		if (_picture) {
			const Common::Point size = _picture->getFullSize();

			_picture->setPos(g_ngi->_sceneRect.left + (800 - size.x) / 2, g_ngi->_sceneRect.top + (600 - size.y) / 2);
		}
	}

	return _picture != nullptr;
}

// modalObject_update (422E60)
void ModalObject::update() {
	if (!_picture)
		return;

	// guard: the original reads the current scene without a test
	if (g_ngi->_currentScene)
		g_ngi->_currentScene->draw();

	_picture->render();
}

// modalObject_handleMessage (422E90)
bool ModalObject::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum != kMsgLButtonDown && cmd->_messageNum != kMsgRButtonDown2004)
		return false;

	_active = 0;

	return true;
}

// modalObject_init (422EC0)
bool ModalObject::init(int counterdiff) {
	if (_time > 0) {
		_time -= counterdiff;

		if (_time <= 0)
			_active = 0;
	}

	return _active;
}

} // End of namespace Dobrynya

} // End of namespace NGI

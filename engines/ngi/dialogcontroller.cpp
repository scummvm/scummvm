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
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/dialogcontroller.h"
#include "ngi/font.h"
#include "ngi/gfx.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/soundmanager.h"
#include "ngi/statics.h"

namespace NGI {

// DialogControllerParams::DialogControllerParams (F66EC)
DialogControllerParams::DialogControllerParams() {
	_render = false;
	_font = nullptr;
	_color.r = 1.0f;
	_color.g = 1.0f;
	_color.b = 1.0f;
	_color.a = 1.0f;
	_x = 20.0f;
	_y = 650.0f;
	_width = 900.0f;
	_height = 200.0f;
	_spaceEnabled = true;
	_stopIfSoundStopped = true;
	_playSound = true;
	_sceneId = 0;
	_bgrSceneId = 0;
	_bgrPictureId = 0;
	_bgr = nullptr;
}

// DialogControllerParams::Init (F6998)
void DialogControllerParams::init(const XmlNode &node) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	_render = node.attrBool("render", false);
	_font = g_ngi->getFont(node.attrStr("font", "dlg.fnt"));
	_color = node.attrColor("color", 1.0f, 1.0f, 1.0f, 1.0f);
	_x = node.attrFloat("x", 20.0f);
	_y = node.attrFloat("y", 650.0f);
	_width = node.attrFloat("w", 900.0f);
	_height = node.attrFloat("h", 200.0f);
	_spaceEnabled = node.attrBool("space_enabled", true);
	_stopIfSoundStopped = node.attrBool("stop_if_sound_stopped", true);
	_playSound = node.attrBool("play_sound", true);
	_bgrSceneId = ids.find(node.attrStr("bgr_scene", ""));
	_bgrPictureId = ids.find(node.attrStr("bgr_pic", ""));
}

// DialogControllerParams::InitForScene (F6B28)
void DialogControllerParams::initForScene(const XmlNode &node, const DialogControllerParams &defaults, uint sceneId) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	_sceneId = sceneId;
	_render = node.attrBool("render", true);
	if (node.checkAttr("font"))
		_font = g_ngi->getFont(node.attrStr("font", ""));
	else
		_font = defaults._font;
	_color = node.attrColor("color", defaults._color.r, defaults._color.g, defaults._color.b, defaults._color.a);
	_x = node.attrFloat("x", defaults._x);
	_y = node.attrFloat("y", defaults._y);
	_width = node.attrFloat("w", defaults._width);
	_height = node.attrFloat("h", defaults._height);
	_spaceEnabled = node.attrBool("space_enabled", defaults._spaceEnabled);
	_stopIfSoundStopped = node.attrBool("stop_if_sound_stopped", defaults._stopIfSoundStopped);
	_playSound = node.attrBool("play_sound", defaults._playSound);
	if (node.checkAttr("bgr_scene"))
		_bgrSceneId = ids.find(node.attrStr("bgr_scene", ""));
	else
		_bgrSceneId = defaults._bgrSceneId;
	if (node.checkAttr("bgr_pic"))
		_bgrPictureId = ids.find(node.attrStr("bgr_pic", ""));
	else
		_bgrPictureId = defaults._bgrPictureId;
}

// DialogControllerParams::GetTextSize (F6734)
Vector2 DialogControllerParams::getTextSize(const Common::String &text) const {
	Vector2 size;
	size.x = 0;
	size.y = 0;
	if (!_font) {
		warning("STUB/untested: DialogControllerParams::GetTextSize: no font (the original crashes)");
		return size;
	}
	return _font->getWrappedTextSize(text, _width, 0);
}

// DialogControllerParams::RecalcBgr (F675C)
void DialogControllerParams::recalcBgr(const Common::String &text) {
	const float height = getTextSize(text).y + 5.0f;
	// CRender +40 is the height of the screen
	_y = static_cast<float>(g_ngi->_backgroundSurface.h) - height;
	_bgr->_scaleY = height;
	_bgr->_scaleX = 1.0f;
	// the virtual SetPos(vector3(0, y, 0)): the depth is written too
	_bgr->setPositionF(0.0f, _y);
	_bgr->_z = 0.0f;
}

// DialogControllerParams::Print (F67DC): CFont::Print without the vertical alignment (FAF74)
void DialogControllerParams::print(const Common::String &text) const {
	if (!_font) {
		warning("STUB/untested: DialogControllerParams::Print: no font (the original crashes)");
		return;
	}
	_font->print(g_ngi->_backgroundSurface, text, _x, _y, _width, _height, BitmapFont::kAlignLeft, 0, _color, 0);
}

// DialogControllerParams::GetBgr (F681E)
PictureObject *DialogControllerParams::getBgr() {
	if (!_bgr) {
		if (Scene *scene = g_ngi->findScene(_bgrSceneId))
			_bgr = scene->findPictureObjectById(_bgrPictureId, 0);
		if (!_bgr) {
			if (Scene *scene = g_ngi->findScene(_sceneId))
				_bgr = scene->findPictureObjectById(_bgrPictureId, 0);
		}
	}
	return _bgr;
}

// CDialogPart::CDialogPart (F700C)
DialogPart::DialogPart(const XmlNode &node) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	_sceneId = 0;
	_aniId = ids.find(node.attrStr("ani", ""));
	_copyId = node.attrInt("copy", 0);
	_movementId = ids.find(node.attrStr("mov", ""));
	_sequence = node.attrInt("sequence", 0);
	_curItem = -1;
	_id = ids.find(node.attrStr("id", ""));
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() != "ITEM")
			continue;
		DialogItem *item = new DialogItem();
		item->_text = g_ngi->getText(child.attrStr("text", ""));
		item->_soundId = ids.find(child.attrStr("snd", ""));
		_items.push_back(item);
	}
}

// CDialogPart::~CDialogPart (F65C4)
DialogPart::~DialogPart() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i];
}

// CDialogPart::GetCurItem (F65FC)
DialogItem *DialogPart::getCurItem() const {
	if (_curItem >= 0 && static_cast<uint>(_curItem) < _items.size())
		return _items[_curItem];
	return nullptr;
}

// CDialogPart::GetNextItem (F6624)
DialogItem *DialogPart::getNextItem() {
	const int count = static_cast<int>(_items.size());
	if (count == 0)
		return nullptr;

	switch (_sequence) {
	case 0:
		// lrand48() % count
		_curItem = static_cast<int>(g_ngi->_rnd.getRandomNumber(0x7FFFFFFF) % count);
		return _items[_curItem];
	case 1:
		_curItem = _curItem + 1 < count ? _curItem + 1 : 0;
		return _items[_curItem];
	case 2:
		_curItem = _curItem + 1 >= count ? count - 1 : _curItem + 1;
		return _items[_curItem];
	case 3:
		// the second time the sound of the line is gone
		if (_curItem >= 0)
			_items[_curItem]->_soundId = 0;
		else
			_curItem++;
		return _items[_curItem];
	default:
		return nullptr;
	}
}

// CDialogController::InitForScene (F6CDC)
void DialogController::initForScene(const XmlNode &node, uint sceneId) {
	warning("STUB/untested: CDialogController::InitForScene (F6CDC) is not ported");
}

// CDialogController::AddDialogParts (F7670)
void DialogController::addDialogParts(const XmlNode &node) {
	warning("STUB/untested: CDialogController::AddDialogParts (F7670) is not ported");
}

// CDialogController::Stop (F74EC)
void DialogController::stop(uint partId) {
	warning("STUB/untested: CDialogController::Stop (F74EC) is not ported");
}

} // End of namespace NGI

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
#include "ngi/messages.h"
#include "ngi/ngi32.h"
#include "ngi/objects.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/sound.h"
#include "ngi/scene.h"
#include "ngi/soundmanager.h"
#include "ngi/statics.h"

namespace NGI {

// AKEYCODE_F2: the key that skips the line
static const uint kKeySkip = 132;

namespace {

// 200502 dwFlags of a part
enum {
	kFlagBlocking = 1,
	kFlagCycled = 2,
	kFlagOnce = 4,
	kFlagSpecial = 8,
	kHiddenFlag = 0x80,
	kTalkQueueId = 500,
	kWrapWidth = 766,
	kTalkCounter = 10
};

// AniObject_getPos (200502 436D20): the position of the running movement, else the own one
Common::Point getAniPos(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (movement)
		return Common::Point(movement->pivotX(), movement->pivotY());

	return Common::Point(ani->pivotX(), ani->pivotY());
}

// the double of the original: rand() * n / 32768
int randomBelow(int n) {
	return static_cast<int>(static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * static_cast<double>(n) * 0.00003051850947599719);
}

} // End of anonymous namespace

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

void DialogController::relocalize() {
	for (const auto &part : _parts) {
		for (DialogItem *item : part._value->getAllItems())
			item->_text = g_ngi->retranslate(item->_text);
	}
}

// CDialogPart::CDialogPart (F700C)
DialogPart::DialogPart(const XmlNode &node) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	_sceneId = 0;
	_flags = 0;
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

// CDialogPart_ctorFromVar (200502 436EF0)
DialogPart::DialogPart(GameVar *var) {
	_flags = Popovich::GameVar_getAttrInt(var, "dwFlags");
	_aniId = Popovich::GameVar_getAttrInt(var, "nAniId");
	_id = Popovich::GameVar_getAttrInt(var, "nId");
	_movementId = Popovich::GameVar_getAttrInt(var, "nMoveId");
	_copyId = 0;
	_sceneId = 0;
	_sequence = 0;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		DialogItem *item = new DialogItem();
		const char *text = Popovich::GameVar_getAttrString(child, "csText");

		if (text && *text)
			item->_text = text;

		item->_soundId = Popovich::GameVar_getAttrInt(child, "nSoundId");
		_items.push_back(item);
	}

	_curItem = -1;
}

// CDialogPart_copyCtor (luntik 425E60): the ids, the flags, the last line and a copy of every line
DialogPart::DialogPart(const DialogPart *src) {
	_id = src->_id;
	_aniId = src->_aniId;
	_copyId = 0;
	_movementId = src->_movementId;
	_sceneId = 0;
	_flags = src->_flags;
	_sequence = 0;
	_curItem = src->_curItem;

	for (uint i = 0; i < src->_items.size(); i++) {
		DialogItem *item = new DialogItem();

		item->_text = src->_items[i]->_text;
		item->_soundId = src->_items[i]->_soundId;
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

	if (g_ngi->usesEngine2005()) {
		// CDialogPart_getNextItem (4371D0): a new copy of the line, the caller owns it
		if (count == 1) {
			_curItem = 0;
		} else if (!(_flags & kFlagCycled) && !(_flags & kFlagOnce)) {
			_curItem = getRandomIndex();
		} else if (_curItem == -1) {
			_curItem = 0;
		} else if (_curItem != count - 1) {
			_curItem++;
		} else if (_flags & kFlagCycled) {
			_curItem = 0;
		}

		return _curItem == -1 ? nullptr : new DialogItem(*_items[_curItem]);
	}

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

// CDialogPart_getRandomIndex (200502 4372D0)
int DialogPart::getRandomIndex() {
	int result;

	do {
		result = randomBelow(_items.size());
	} while (result == _curItem);

	return result;
}

// CDialogPart_getRandomAniMovement (200502 437310)
Movement *DialogPart::getRandomAniMovement() {
	if (!_movements.size())
		return nullptr;

	return _movements[randomBelow(_movements.size())];
}

// CDialogPart_saveState (200502 437140)
bool DialogPart::saveState(GameVar *var) {
	if (((_flags & kFlagCycled) || (_flags & kFlagOnce)) && _items.size() > 1) {
		Popovich::GameVar_setAttrInt(var, "nDpId", _id);
		Popovich::GameVar_setAttrInt(var, "nLastIndex", _curItem);
		return true;
	}

	return false;
}

// CDialogPart_loadState (200502 437190)
void DialogPart::loadState(GameVar *var) {
	if (((_flags & kFlagCycled) || (_flags & kFlagOnce)) && _items.size() > 1 && var)
		_curItem = Popovich::GameVar_getAttrInt(var, "nLastIndex");
}

// CDialogController::CDialogController (F731C)
DialogController::DialogController() : _current(nullptr), _params(&_defaultParams) {
	// CDialogController_ctorDefault (200502 437350)
	if (g_ngi->usesEngine2005())
		_fontInfo = new FontInfo();
}

// CDialogController_ctorFromVar (200502 437410)
DialogController::DialogController(GameVar *var) : _current(nullptr), _params(&_defaultParams) {
	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj)
		_partList.push_back(new DialogPart(child));

	const char *name = Popovich::GameVar_getAttrString(var, "sFontName");

	if (name)
		_fontName = name;

	_fontInfo = new FontInfo();

	byte *font = Popovich::loadFileRaw(Common::Path(_fontName));

	if (font)
		ngiGetFntInfo(font, _fontInfo);

	_fontInfo->_color = 0;
}

// CDialogController::~CDialogController (F7280)
DialogController::~DialogController() {
	for (Common::HashMap<uint, DialogPart *>::iterator it = _parts.begin(); it != _parts.end(); ++it)
		delete it->_value;

	for (uint i = 0; i < _partList.size(); i++)
		delete _partList[i];

	delete _currentItem;
	delete _fontInfo;
}

// CDialogController::Init (F6B1C)
void DialogController::init(const XmlNode &node) {
	_defaultParams.init(node);
}

// CDialogController::InitForScene (F6CDC): the first node of a scene stays
void DialogController::initForScene(const XmlNode &node, uint sceneId) {
	DialogControllerParams params;
	params.initForScene(node, _defaultParams, sceneId);
	if (!_sceneParams.contains(sceneId))
		_sceneParams[sceneId] = params;
}

// CDialogController::AddDialogParts (F7670)
void DialogController::addDialogParts(const XmlNode &node) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() != "DIALOGPART")
			continue;
		const uint id = ids.find(child.attrStr("id", ""));
		if (!_parts.contains(id))
			_parts[id] = new DialogPart(child);
	}
}

// CDialogController::OnSetScene (F73F6)
void DialogController::onSetScene(uint sceneId) {
	Common::HashMap<uint, DialogControllerParams>::iterator it = _sceneParams.find(sceneId);
	_params = it == _sceneParams.end() ? &_defaultParams : &it->_value;
}

// CDialogController::GetPart (F7458)
DialogPart *DialogController::getPart(uint partId) const {
	if (g_ngi->usesEngine2005()) {
		// CDialogController_getPart (437830): the loop ends on the last part when no id matches
		DialogPart *result = nullptr;

		for (uint i = 0; i < _partList.size(); i++) {
			result = _partList[i];

			if (result->_id == partId)
				return result;
		}

		// CDialogController_getPart (luntik 426890): no part with the id is 0
		return g_ngi->_gameVersion >= 200611 ? nullptr : result;
	}

	Common::HashMap<uint, DialogPart *>::const_iterator it = _parts.find(partId);
	return it == _parts.end() ? nullptr : it->_value;
}

// the parts of the controller come from the file; a game adds a copy of a part of another scene
void DialogController::addPart(DialogPart *part) {
	_partList.push_back(part);
}

// CDialogController_getPartByIndex (luntik 4268C0): the index counts from 1, 0 for none
DialogPart *DialogController::getPartByIndex(uint index) const {
	return index >= 1 && index <= _partList.size() ? _partList[index - 1] : nullptr;
}

// CDialogController::IsTalked (F685A)
bool DialogController::isTalked(uint partId) const {
	if (partId == 0)
		return _current != nullptr;
	return _current && partId == _current->_id;
}

// CDialogController::GetCurTalkId (F6876)
uint DialogController::getCurTalkId() const {
	return _current ? _current->_id : 0;
}

// CDialogController::GetCurTalkText (F6884)
Common::String DialogController::getCurTalkText() const {
	if (!_current)
		return Common::String();
	// the original copies the string of a null item when the part has no line
	if (const DialogItem *item = _current->getCurItem())
		return item->_text;
	return Common::String();
}

// CDialogController::SetSpaceEnabled (F6936)
void DialogController::setSpaceEnabled(bool enabled) {
	_defaultParams._spaceEnabled = enabled;
}

// CDialogController::IsSpaceEnabled (F693C)
bool DialogController::isSpaceEnabled() const {
	return _defaultParams._spaceEnabled;
}

// CDialogController::SetRender (F6946)
void DialogController::setRender(bool render) {
	_defaultParams._render = render;
}

// CDialogController::StartItem (F6D90)
void DialogController::startItem(Scene *scene) {
	const DialogItem *item = _current->getNextItem();
	if (!item) {
		warning("Can't find dialog item for CMD_SAY");
		return;
	}

	if (!scene)
		scene = g_ngi->getCurrentScene();
	if (AniObject *ani = scene->findAniObjectById(_current->_aniId, _current->_copyId))
		ani->startMovement(_current->_movementId, 0, -1, false, true, false, -1, false);
	const float volume = _params->_playSound ? -1.0f : 0.0f;
	g_ngi->_soundManager.playInScene(scene->_sceneId, item->_soundId, 0, volume, volume, 0);
	_current->_sceneId = scene->_sceneId;
	if (g_ngi->getCurrentScene()->_behaviorController)
		g_ngi->getCurrentScene()->_behaviorController->onStartTalk();
}

// CDialogController::Stop (F6E6C)
void DialogController::stopPart(DialogPart *part) {
	if (part->_sceneId != 0) {
		// FindAni (F7A10)
		if (Scene *scene = g_ngi->findScene(part->_sceneId)) {
			if (AniObject *ani = scene->findAniObjectById(part->_aniId, part->_copyId))
				ani->stopMovementById(part->_movementId);
		}
	}
	if (const DialogItem *item = part->getCurItem())
		g_ngi->_soundManager.stop(item->_soundId);
}

// CDialogController::StopCurrent (F6EA4)
void DialogController::stopCurrent() {
	if (!_current)
		return;
	g_ngi->getCurrentScene()->message("DIALOGSTOPPED", Common::String::format("%d", _current->_id), nullptr);
	stopPart(_current);
	_current = nullptr;
	if (PictureObject *bgr = _params->getBgr()) {
		bgr->_scaleX = 1.0f;
		bgr->_scaleY = 1.0f;
	}
}

// CDialogController::Say (F7484)
void DialogController::say(uint partId, Scene *scene) {
	stopCurrent();
	_current = getPart(partId);
	if (_current)
		startItem(scene);
	else
		warning("Can't find dialog part for CMD_SAY");
}

// CDialogController::Stop (F74EC)
void DialogController::stop(uint partId) {
	if (partId == 0) {
		stopCurrent();
		return;
	}
	if (DialogPart *part = getPart(partId))
		stopPart(part);
}

// CDialogController::Pause (F750A)
void DialogController::pause(uint partId) {
	DialogPart *part = partId != 0 ? getPart(partId) : _current;
	if (!part)
		return;
	if (const DialogItem *item = part->getCurItem())
		g_ngi->_soundManager.pause(item->_soundId);
	if (_current == part)
		_current = nullptr;
}

// CDialogController::Resume (F7540)
void DialogController::resume(uint partId) {
	DialogPart *part = partId != 0 ? getPart(partId) : _current;
	if (!part)
		return;
	const DialogItem *item = part->getCurItem();
	if (!item || !g_ngi->_soundManager.isPlayed(item->_soundId, 0))
		return;
	g_ngi->_soundManager.resume(item->_soundId);
	if (_current != part) {
		if (_current)
			stopPart(_current);
		_current = part;
	}
}

// CDialogController::ResetTalkId (F758E)
void DialogController::resetTalkId(uint partId) {
	if (DialogPart *part = getPart(partId))
		part->resetCurItem();
}

// CDialogController::IncrementCycledTalkId (F759E)
void DialogController::incrementCycledTalkId(uint partId) {
	if (DialogPart *part = getPart(partId))
		part->getNextItem();
}

// CDialogController::SetAniAndMovement (F75AE)
void DialogController::setAniAndMovement(uint partId, uint aniId, uint movementId, int copyId) {
	if (DialogPart *part = getPart(partId)) {
		part->_aniId = aniId;
		part->_movementId = movementId;
		part->_copyId = copyId;
	}
}

// CDialogController::OnKeyDown (F6F40)
void DialogController::onKeyDown(uint key) {
	if (key == kKeySkip && _params->_spaceEnabled)
		stopCurrent();
}

// CDialogController::OnMouseLKeyDown (F692E): empty
void DialogController::onMouseLKeyDown(uint) {
}

// CDialogController::OnMouseRKeyDown (F6930): empty
void DialogController::onMouseRKeyDown(uint) {
}

// CDialogController::OnMouseLKeyUp (F6932): empty
void DialogController::onMouseLKeyUp(uint) {
}

// CDialogController::OnMouseRKeyUp (F6934): empty
void DialogController::onMouseRKeyUp(uint) {
}

// CDialogController::Update (F6F56)
void DialogController::update(uint) {
	if (g_ngi->usesEngine2005()) {
		update2005();
		return;
	}

	if (!_current)
		return;
	const DialogItem *item = _current->getCurItem();
	// the original reads the sound of a null item
	if (item && !g_ngi->_soundManager.isPlayed(item->_soundId, 0) && _params->_stopIfSoundStopped)
		stopCurrent();
}

// CDialogController::Render (F68B0): the offset is not used, the strip is drawn at 0, 0
void DialogController::render(float, float) {
	if (g_ngi->usesEngine2005()) {
		render2005();
		return;
	}

	if (!_params->_render || !_defaultParams._render || !_current)
		return;
	// the original reads the text of a null item
	const DialogItem *item = _current->getCurItem();
	if (!item)
		return;
	if (PictureObject *bgr = _params->getBgr()) {
		if (bgr->getSizeF().y <= 1.0f)
			_params->recalcBgr(item->_text);
		else
			bgr->render(Common::Point(0, 0));
	}
	_params->print(item->_text);
}

// CDialogController_saveState (200502 437650)
void DialogController::saveState(GameVar *var) {
	for (uint i = 0; i < _partList.size(); i++) {
		GameVar *state = Popovich::GameVar_createInt("DIALOGPART_STATE", 0);

		if (_partList[i]->saveState(state))
			Popovich::GameVar_addSubVar(var, state);
		else
			delete state;
	}
}

// CDialogController_loadState (200502 4376B0); guard: no node
void DialogController::loadState(GameVar *var) {
	if (!_partList.size() || !var || !var->_subVars)
		return;

	for (uint i = 0; i < _partList.size(); i++) {
		GameVar *state = var->_subVars;

		while (state && _partList[i]->_id != static_cast<uint>(Popovich::GameVar_getAttrInt(state, "nDpId")))
			state = state->_nextVarObj;

		_partList[i]->loadState(state);
	}
}

// CDialogController_isTalking (200502 437710)
bool DialogController::isTalking(int mode) const {
	if (!mode)
		return _queue.size() != 0;

	for (uint i = 0; i < _queue.size(); i++) {
		if (!(_queue[i]._part->_flags & kFlagSpecial))
			return true;
	}

	return false;
}

// CDialogController_isObjectTalking (200502 437760)
bool DialogController::isObjectTalking(int aniId) const {
	for (uint i = 0; i < _queue.size(); i++) {
		if (_queue[i]._ani && aniId == static_cast<int16>(_queue[i]._ani->_id))
			return true;
	}

	return false;
}

// CDialogController_isFirstSpeechBlocking (200502 4377A0)
bool DialogController::isFirstSpeechBlocking() const {
	if (!isTalking(0))
		return false;

	return !(_queue[0]._part->_flags & kFlagBlocking);
}

// CDialogController_isPartSpecial (200502 4377E0)
bool DialogController::isPartSpecial(const DialogPart *part) const {
	if (!isTalking(0))
		return false;

	if (!part)
		part = _queue[0]._part;

	return (part->_flags & kFlagSpecial) != 0;
}

// CDialogController_getPartAniId (200502 437860)
int DialogController::getPartAniId(int partId) const {
	DialogPart *part = getPart(partId);

	return part ? static_cast<int16>(part->_aniId) : 0;
}

// CDialogController_wrapText (200502 437890): the lines are cut into the buffer of the text
void DialogController::wrapText() {
	if (!_currentItem)
		return;

	const int length = _currentItem->_text.size();

	if (!length)
		return;

	char *buffer = _currentItem->_text.begin();
	char *lineStart = buffer;
	char *cursor = buffer;
	char *measure = buffer;

	buffer[length] = 0;

	while (true) {
		char *space = strchr(cursor + 1, ' ');

		if (space)
			*space = 0;

		if (ngiGetTextWidth(_fontInfo, measure) <= kWrapWidth) {
			cursor = space;
		} else {
			_lines.push_back(lineStart);

			if (cursor == lineStart) {
				if (!space)
					break;

				*space = 0;
				lineStart = space + 1;
				cursor = space + 1;
			} else {
				*cursor = 0;
				lineStart = ++cursor;
			}
		}

		if (!space)
			break;

		measure = lineStart;
		*space = ' ';
	}

	if (*lineStart)
		_lines.push_back(lineStart);
}

// CDialogController_say (200502 437AC0)
int DialogController::say(int partId, int queueId) {
	DialogPart *part = getPart(partId);

	if (!part)
		return 0;

	if (_currentItem) {
		if (!isPartSpecial(nullptr)) {
			// CDialogController_say (4379A0): the queue of a special part is updated at once
			if (g_ngi->usesEngine2006() && (part->_flags & kFlagSpecial)) {
				MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(queueId);

				if (queue)
					queue->update();

				return 0;
			}

			return startItem(part, queueId, false);
		}

		delete _currentItem;
		_lines.clear();
	}

	// guard: a part without lines gives none
	_currentItem = part->getNextItem();

	return startItem(part, queueId, true);
}

// CDialogController_startItem (200502 437B50); guard: no current line
int DialogController::startItem(DialogPart *part, int queueId, bool newItem) {
	int result = 0;
	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(part->_aniId, -1);
	DialogQueueEntry entry;
	Popovich::PSound *sound = nullptr;

	entry._queueId = queueId;

	if (newItem) {
		if (_currentItem)
			sound = Popovich::sound_findById(_currentItem->_soundId);
	} else {
		DialogItem *next = part->getNextItem();

		// guard: a part without lines gives none
		if (next)
			sound = Popovich::sound_findById(next->_soundId);

		delete next;
	}

	if (sound)
		entry._sound = sound;

	entry._counter = kTalkCounter;
	entry._part = part;

	if (ani) {
		ani->_flags &= ~kHiddenFlag;

		Movement *random = part->getRandomAniMovement();
		int movementId;

		if (random)
			movementId = random->_id;
		else
			movementId = part->_movementId;

		const int currentStatics = ani->currStatics() ? ani->currStatics()->_id : 0;
		int startStatics;

		if (random) {
			startStatics = random->_prevStatic ? random->_prevStatic->_id : 0;
		} else {
			Movement *movement = ani->getMovement(movementId);

			if (movement) {
				startStatics = movement->_prevStatic ? movement->_prevStatic->_id : 0;
			} else {
				startStatics = 0;
				movementId = 0;
			}
		}

		if (currentStatics && startStatics) {
			if (currentStatics != startStatics) {
				const Common::Point pos = getAniPos(ani);

				ani->setStatic(startStatics);
				ani->setPos(pos.x, pos.y);
			}

			if (random)
				result = ani->startMovement(random->_id, kTalkQueueId, -1);
			else
				result = ani->startAnimEx(part->_movementId, kTalkQueueId, -1, -1);

			entry._ani = ani;

			if (sound) {
				Command *cmd = new Command(0, kCmdSound, sound->_id, 0, 0, 0, 1, 0, 0, 0);

				cmd->_z = 5;
				cmd->_sceneClickX = ani->_id;
				cmd->_sceneClickY = ani->_copyId;
				cmd->_excFlags |= 2;
				cmd->_param = 0;
				cmd->postMessage();
			}

			if (newItem) {
				_currentAniId = ani->_id;
				wrapText();
			}
		}
	} else {
		entry._ani = nullptr;

		if (sound) {
			Command *cmd = new Command(0, kCmdSound, sound->_id, 0, 0, 0, 1, 0, 0, 0);

			cmd->_sceneClickX = 0;
			cmd->_z = 5;
			cmd->_excFlags |= 2;
			cmd->_param = 0;
			cmd->postMessage();
		}

		if (newItem) {
			_currentAniId = 0;
			wrapText();
		}
	}

	if (isPartSpecial(part))
		_queue.push_back(entry);
	else
		_queue.insert_at(0, entry);

	return result;
}

// CDialogController_stopTalk (200502 438110)
int DialogController::stopTalk(int aniId) {
	int result = 0;

	if (!isFirstSpeechBlocking())
		return 0;

	if (!aniId) {
		if (!isPartSpecial(nullptr))
			return removeEntry(0);

		return 0;
	}

	for (int i = 0; i < static_cast<int>(_queue.size()); i++) {
		const DialogQueueEntry entry = _queue[i];

		if (!entry._ani || aniId == static_cast<int16>(entry._ani->_id))
			result = removeEntry(i);
	}

	return result;
}

// CDialogController_removeEntry (200502 4381E0)
int DialogController::removeEntry(int index) {
	DialogQueueEntry entry = _queue[index];

	resetEntry(&entry);

	// guard: the index of the last line is tested before the sound is looked up
	if (const DialogItem *item = entry._part->getCurItem()) {
		Popovich::PSound *sound = Popovich::sound_findById(item->_soundId);

		if (sound)
			sound->stop();
	}

	int aniId = 0;

	if (entry._ani) {
		aniId = static_cast<int16>(entry._ani->_id);
		entry._ani->_flags &= ~kHiddenFlag;
	}

	_queue.remove_at(index);

	if (_currentItem && aniId == _currentAniId) {
		delete _currentItem;
		_currentItem = nullptr;
		_currentAniId = 0;
		_lines.clear();
	}

	MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(entry._queueId);

	if (queue)
		queue->update();

	return 1;
}

// CDialogController_update (200502 4382E0)
void DialogController::update2005() {
	if (!isTalking(0))
		return;

	for (int i = 0; i < static_cast<int>(_queue.size()); i++) {
		DialogQueueEntry entry = _queue[i];

		if (!entry._sound)
			continue;

		if (entry._sound->getStatus()) {
			if (entry._ani && !entry._ani->currMovement()) {
				Movement *random = entry._part->getRandomAniMovement();

				if (random)
					entry._ani->startMovement(random->_id, kTalkQueueId, -1);
			}

			continue;
		}

		if (entry._counter == kTalkCounter) {
			if (!isPartSpecial(entry._part)) {
				MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(entry._queueId);

				if (queue) {
					uint index = 0;

					if (queue->getCount() > 0) {
						while (queue->getCommandByIndex(index)->_cmd != 11) {
							if (++index >= queue->getCount())
								break;
						}

						if (index < queue->getCount()) {
							resetEntry(&entry);
							entry._counter--;
							_queue[i] = entry;
							continue;
						}
					}
				}
			}
		} else if (entry._counter) {
			entry._counter--;
			_queue[i] = entry;
			continue;
		}

		removeEntry(i);
	}
}

// CDialogController_render (200502 438440)
void DialogController::render2005() {
	if (!_defaultParams._render || !_fontInfo->_file || !_currentItem || !_lines.size())
		return;

	Popovich::dialog_drawTextBox(_fontInfo, _lines.data(), _lines.size(), 10, 550, 790, 0xFFFFFF, 7, 3);
}

// CDialogController_resetEntry (200502 438490); guard: the movement of the part may be missing
int DialogController::resetEntry(DialogQueueEntry *entry) {
	if (entry && entry->_ani) {
		AniObject *ani = entry->_ani;
		Movement *movement = ani->getMovement(entry->_part->_movementId);

		if (movement && movement->_prevStatic)
			ani->setStatic(movement->_prevStatic->_id);

		ani->_animExFlag = 0;
		ani->stopMovement();
		ani->_flags |= kHiddenFlag;
	}

	return 0;
}

} // End of namespace NGI

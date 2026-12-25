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
#include "ngi/ngi32.h"
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/framework.h"
#include "ngi/aw/vladimir/ui.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

enum {
	// the hot bit of m_dwItemFlags
	kItemHot = 1
};

template<class T>
static CSerializable *make() {
	return new T();
}

const ClassInfo g_classInfosDialogs[kDialogClassCount] = {
	{ "CAwDlgLabel", 376, 0x44EA70, &make<CAwDlgLabel>, "CAwDlgItem" },
	{ "CKeyLabel", 384, 0x402180, &make<CKeyLabel>, "CAwDlgLabel" },
	{ "CAwDlgAniButton", 440, 0x44E3E0, &make<CAwDlgAniButton>, "CAwDlgButton" },
	{ "CAwDlgMain", 992, 0x44D730, &make<CAwDlgMain>, "CAwDialog" },
	{ "CDlgCreditsMenu", 1000, 0x450520, &make<CDlgCreditsMenu>, "CAwDialog" },
	{ "CDelayDialog", 1008, 0x450AE0, &make<CDelayDialog>, "CAwDialog" },
	{ "CHintPicture", 360, 0x41AE90, &make<CHintPicture>, "CAwPicture" },
	{ "CSheduledCommand", 80, 0x49ED10, &make<CSheduledCommand>, "CSerializable" },
	{ "CZController", 320, 0x4A0700, &make<CZController>, "CGameObject" }
};

const ClassInfo *CAwDlgLabel::getRuntimeClass() const {
	return &g_classInfosDialogs[kClassAwDlgLabel];
}

const ClassInfo *CKeyLabel::getRuntimeClass() const {
	return &g_classInfosDialogs[kClassKeyLabel];
}

const ClassInfo *CAwDlgAniButton::getRuntimeClass() const {
	return &g_classInfosDialogs[kClassAwDlgAniButton];
}

const ClassInfo *CAwDlgMain::getRuntimeClass() const {
	return &g_classInfosDialogs[kClassAwDlgMain];
}

const ClassInfo *CDlgCreditsMenu::getRuntimeClass() const {
	return &g_classInfosDialogs[kClassDlgCreditsMenu];
}

const ClassInfo *CDelayDialog::getRuntimeClass() const {
	return &g_classInfosDialogs[kClassDelayDialog];
}

const ClassInfo *CHintPicture::getRuntimeClass() const {
	return &g_classInfosDialogs[kClassHintPicture];
}

const ClassInfo *CSheduledCommand::getRuntimeClass() const {
	return &g_classInfosDialogs[kClassSheduledCommand];
}

const ClassInfo *CZController::getRuntimeClass() const {
	return &g_classInfosDialogs[kClassZController];
}

// ---- CAwDlgLabel, CKeyLabel ----

// CAwDlgLabel_vf5 (44EBE0)
int CAwDlgLabel::serialize(GameVar *node, int save, int flag) {
	CAwDlgItem::serialize(node, save, flag);

	if (save) {
		GameVar *array = Popovich::GameVar_createInt("STRINGARRAY", 0);

		array->setAttrAsString("sName", Serializable_memberName("m_arStrings"));

		for (uint i = 0; i < _strings.size(); i++) {
			GameVar *item = Popovich::GameVar_createInt(Serializable_memberName("m_arStrings"), 0);

			item->setAttrAsString("sName", _strings[i].c_str());
			Popovich::GameVar_addSubVar(array, item);
		}

		Popovich::GameVar_addSubVar(node, array);

		return 0;
	}

	GameVar *array = findSubVar(node, "STRINGARRAY", "m_arStrings");

	if (array) {
		for (GameVar *child = array->_subVars; child; child = child->_nextVarObj) {
			const char *text = child->getAttrAsString("sName");

			_strings.push_back(text ? text : "");
		}
	}

	return 0;
}

// CAwDlgLabel_vf16 (44ED00)
int CAwDlgLabel::draw(void *screen, const WinPoint *offset) {
	CAwPicture::draw(screen, offset);

	WinPoint pos;

	getPosition(&pos);

	int y = pos.y;

	for (uint i = 0; i < _strings.size(); i++) {
		if (!_strings[i].empty())
			drawTextGameFont(_strings[i].c_str(), pos.x, y);

		y += 15;
	}

	return 0;
}

// CKeyLabel_vf5 (4024C0)
int CKeyLabel::serialize(GameVar *node, int save, int flag) {
	CAwDlgLabel::serialize(node, save, flag);

	Serializable_int(node, save, "m_nKeyNum", _keyNum);

	return _keyNum;
}

// CKeyLabel_vf14 (402380)
int CKeyLabel::postLoad() {
	_strings.clear();

	const Common::String name = getProject()->_inpCtl.getKeyName(_keyNum);

	if (name == "LEFT")
		_idVis = 5989; // PIC_HLP_LEFT
	else if (name == "RIGHT")
		_idVis = 5990; // PIC_HLP_RIGHT
	else if (name == "UP")
		_idVis = 5991; // PIC_HLP_UP
	else if (name == "DOWN")
		_idVis = 5992; // PIC_HLP_DN
	else
		_strings.push_back(name);

	return 1;
}

// ---- CAwDlgMain ----

// CAwDlgMain_vf25 (44D7F0)
int CAwDlgMain::onResult() {
	return getCurrentSceneEntry() != nullptr;
}

// ---- CAwDlgAniButton ----

// CAwDlgAniButton_vf16 (44E4C0)
int CAwDlgAniButton::draw(void *screen, const WinPoint *offset) {
	const WinPoint topLeft = _region.getTopLeft();

	if (_itemFlags & kItemHot) {
		WinPoint pos;

		pos.x = offset->x + topLeft.x;
		pos.y = offset->y + topLeft.y;

		setAniPos(pos);

		// guard: the original calls the object without a test
		if (_ani)
			_ani->render();

		return 0;
	}

	if (_texture && _ani)
		_ani->setPos(offset->x + topLeft.x, offset->y + topLeft.y);

	return 0;
}

// CAwDlgAniButton_vf13 (44E560)
int CAwDlgAniButton::hitTest(int x, int y) {
	if (!_idVis)
		return CGameObject::hitTest(x, y);

	if (!_ani)
		load();

	if (_ani)
		return picture_isPixelOpaque(_ani, x, y);

	return CGameObject::hitTest(x, y);
}

// CAwDlgAniButton_setAniPos (44E5C0)
void CAwDlgAniButton::setAniPos(const WinPoint &pos) {
	if (!_ani)
		load();

	if (_ani)
		_ani->setPos(pos.x, pos.y);
}

// CAwDlgAniButton_vf17 (44E5F0)
int CAwDlgAniButton::load() {
	if (!_ani) {
		// guard: the original takes the repository and the movement without a test
		CRepository *repo = getProject()->_currentRepo;

		if (repo)
			_ani = repositoryCreateAniObject(repo, _idVis, 0);

		if (_ani) {
			Movement *movement = _ani->getMovementByIndex(1);

			if (movement)
				_ani->startMovement(movement->_id, 0, -1);
		}
	}

	setAniPos(_region.getTopLeft());

	return 1;
}

// CAwDlgAniButton_vf18 (44E660)
int CAwDlgAniButton::unload() {
	if (_ani) {
		delete _ani;
		_ani = nullptr;
	}

	return 0;
}

// ---- CDlgCreditsMenu ----

// CDlgCreditsMenu_vf14 (450640)
int CDlgCreditsMenu::postLoad() {
	CScene::postLoad();

	if (!_parent)
		open(0, nullptr);

	return 1;
}

// CDlgCreditsMenu_vf25 (450670)
int CDlgCreditsMenu::onResult() {
	if (getCurrentSceneEntry() && isKindOf(getCurrentSceneEntry(), "CDlgCreditsMenu"))
		project_enterScene(_idBack, 1);

	return 1;
}

// ---- CDelayDialog ----

// CDelayDialog_vf5 (450BC0)
int CDelayDialog::serialize(GameVar *node, int save, int flag) {
	CAwDialog::serialize(node, save, flag);

	Serializable_int(node, save, "m_nMaxDelay", _maxDelay);

	return _maxDelay;
}

// CDelayDialog_vf19 (450C30)
int CDelayDialog::draw(void *screen) {
	// guard: the original calls the scene without a test
	if (_scene)
		_scene->draw(screen);

	return CAwDialog::draw(screen);
}

// CDelayDialog_vf9 (450C60)
int CDelayDialog::update(int dt) {
	CAwDialog::update(dt);

	_elapsed += dt;

	if (_maxDelay < _elapsed)
		close(0);

	return _elapsed;
}

// ---- CHintPicture ----

// CHintPicture_vf5 (41B030)
int CHintPicture::serialize(GameVar *node, int save, int flag) {
	CAwPicture::serialize(node, save, flag);

	Serializable_int(node, save, "m_nStartDelay", _startDelay);
	Serializable_int(node, save, "m_nBlinkingNum", _blinkingNum);
	Serializable_int(node, save, "m_nPutDelay", _putDelay);

	return _putDelay;
}

// CHintPicture_vf9 (41AF90)
int CHintPicture::update(int dt) {
	_timer += dt;

	if (_visible) {
		if (_putDelay < _timer) {
			_blinkingNum--;

			if (_blinkingNum <= 0) {
				getCurrentScene()->removeChild(this);

				delete this;

				return 0;
			}

			_visible = 0;
			_timer = 0;
		}
	} else if (_startDelay < _timer) {
		_timer = 0;
		_visible = 1;
	}

	return _timer;
}

// CHintPicture_vf16 (41B120)
int CHintPicture::draw(void *screen, const WinPoint *offset) {
	if (_visible)
		return CAwPicture::draw(screen, offset);

	return 0;
}

} // End of namespace Vladimir

} // End of namespace NGI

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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/ngi32.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Lostpilots {

// dword_51499C: the debug frames of the dialog items
extern int g_debugDraw;

enum {
	// the hot bit of m_dwItemFlags
	kItemHot = 1
};

// AwDialog_ctor (444830)
CAwDialog::CAwDialog() : _result(-1), _deleteOnClose(0), _parent(nullptr), _opened(0), _mouseControlled(1), _selected(-1) {
}

// AwDialog_draw (444900)
int CAwDialog::draw(void *screen) {
	CScene::draw(screen);

	if (_mouseControlled)
		getProject()->showCursor();

	return _mouseControlled;
}

// AwDialog_updateHover (444940)
int CAwDialog::update(int ms) {
	if (!_opened)
		return 0;

	if (_mouseControlled && g_ngi->_gameVersion >= 200605) {
		// CAwDialog_vf9 (44CBE0): only the first item under the cursor gets hot, with its sound
		bool found = false;

		for (uint i = 0; i < _items.size(); i++) {
			CAwDlgItem *item = _items[i];

			if (!found && item->isSelectable()) {
				const WinPoint pos = getCursorPos();

				if (item->hitTest(pos.x, pos.y)) {
					if (!(item->_itemFlags & kItemHot))
						sound_playById(item->_idSndHot, 0, 0, -1);

					found = true;
					item->_itemFlags |= kItemHot;

					continue;
				}
			}

			item->_itemFlags &= ~kItemHot;
		}
	} else if (_mouseControlled) {
		for (uint i = 0; i < _items.size(); i++) {
			CAwDlgItem *item = _items[i];
			const WinPoint pos = getCursorPos();

			if (item->isSelectable() && item->hitTest(pos.x, pos.y))
				item->_itemFlags |= kItemHot;
			else
				item->_itemFlags &= ~kItemHot;
		}
	}

	CScene::update(ms);

	if (_result == -1 || !onResult())
		return _result;

	const int deleteIt = _deleteOnClose;

	_opened = 0;

	getProject()->removeModal(this, deleteIt);

	// this is gone when the project deleted it: nothing of the dialog is used below
	CScene *scene = getCurrentScene();

	if (scene) {
		CProject *project = getProject();

		project->_currentRepo = project->getSceneById(scene->_idRepo);
	}

	return 1;
}

// common_returnTrue (4520C0)
int CAwDialog::onResult() {
	return 1;
}

// AwDialog_vfn18_initPoint (4484C0)
void *CAwDialog::getScrollPos(void *out) {
	int *point = static_cast<int *>(out);

	point[0] = 0;
	point[1] = 0;

	return out;
}

// AwDialog_tickItems (444A60)
void CAwDialog::updateFrame(int ms) {
	for (uint i = 0; i < _items.size(); i++)
		_items[i]->tick(ms);
}

// AwDialog_handleMessage (444AA0)
int CAwDialog::handleMessage(Command *cmd, int parId) {
	int result = 0;

	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgKeyDown && cmd->_param == 10) {
		_result = 0;

		return 1;
	}

	if (!_mouseControlled) {
		if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgKeyDown)
			return onKey(cmd->_param);

		return result;
	}

	for (uint i = 0; i < _items.size(); i++) {
		CAwDlgItem *item = _items[i];

		if (g_ngi->_gameVersion >= 200605) {
			// CAwDialog_vf7 (44CD80): the item that update made hot
			if (!(item->_itemFlags & kItemHot))
				continue;
		} else {
			const WinPoint pos = getCursorPos();

			if (!item->hitTest(pos.x, pos.y))
				continue;
		}

		if (cmd->_cmd == kCmdMessage) {
			if (cmd->_messageNum == kMsgLButtonDown) {
				item->onLButtonDown();
				result = 1;
			} else if (cmd->_messageNum == kMsgLButtonUp) {
				item->onLButtonUp();
				result = 1;
			} else if (cmd->_messageNum == kMsgRButtonDown2004) {
				item->onRButtonDown();
				result = 1;
			} else if (item->handleMessage(cmd, parId)) {
				result = 1;
			}
		} else if (item->handleMessage(cmd, parId)) {
			result = 1;
		}
	}

	return result;
}

// AwDialog_onKey (444BE0)
int CAwDialog::onKey(int key) {
	switch (key) {
	case 1:
	case 3:
		selectItem(-1);
		return 1;
	case 2:
	case 4:
		selectItem(1);
		return 1;
	case 8:
		if (_selected != -1)
			_items[_selected]->onLButtonDown();

		return 1;
	default:
		return 0;
	}
}

// AwDialog_selectItem (444C60)
void CAwDialog::selectItem(int step) {
	if (_selected == -1)
		return;

	// guard: the original loops for ever when no item can be selected
	for (uint tries = 0; tries <= _items.size(); tries++) {
		_items[_selected]->_itemFlags &= ~kItemHot;

		_selected += step;

		if (_selected > (int)_items.size() - 1)
			_selected = 0;
		else if (_selected < 0)
			_selected = _items.size() - 1;

		if (_items[_selected]->isSelectable()) {
			_items[_selected]->_itemFlags |= kItemHot;

			return;
		}
	}
}

// AwDialog_close (444D00)
void CAwDialog::close(int deleteOnClose) {
	_result = 0;

	if (deleteOnClose)
		_deleteOnClose = 1;
}

// AwDialog_closeChain (444D20)
void CAwDialog::closeChain() {
	if (_parent)
		_parent->closeChain();

	close(0);
}

// AwDialog_open (444D40)
int CAwDialog::open(int deleteOnClose, CAwDialog *parent) {
	linkItems();

	_deleteOnClose = deleteOnClose;
	_result = -1;
	_parent = parent;
	_opened = 1;

	for (uint i = 0; i < _items.size(); i++) {
		_items[i]->_dialog = this;
		_items[i]->postLoad();
		_items[i]->_itemFlags &= ~kItemHot;
	}

	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]->isSelectable()) {
			_selected = i;
			_items[i]->_itemFlags |= kItemHot;

			break;
		}
	}

	return 0;
}

// AwDialog_linkItems (444E10)
int CAwDialog::linkItems() {
	_items.clear();

	for (uint i = 0; i < _children.size(); i++) {
		CAwDlgItem *item = dynamic_cast<CAwDlgItem *>(getChild(i));

		if (item)
			_items.push_back(item);
	}

	return _items.size();
}
// AwDlgItem: the items have no constructor of their own (CreateObject 445A90)
CAwDlgItem::CAwDlgItem() : _dialog(nullptr), _itemFlags(0), _idSndHot(0) {
}

// AwDlgItem_serialize (445B70)
int CAwDlgItem::serialize(GameVar *node, int save, int flag) {
	CAwPicture::serialize(node, save, flag);

	if (save) {
		warning("CAwDlgItem::serialize: the save direction is the project writer, not part of the game");

		return 0;
	}

	_itemFlags = node->getAttrAsInt("dwItemFlags");

	// CAwDlgItem_vf5 (44DF20)
	if (g_ngi->_gameVersion >= 200605)
		Serializable_int(node, 0, "m_nIdSndHot", _idSndHot);

	return _itemFlags;
}

// nullsub_1 (401A30), nullsub_24 (48A710) and CLoc1Guard_vf31 (405670) of the item family
int CAwDlgItem::onLButtonDown() {
	return 0;
}

int CAwDlgItem::onLButtonUp() {
	return 0;
}

void CAwDlgItem::onRButtonDown() {
}

void CAwDlgItem::tick(int ms) {
}

int CAwDlgItem::isSelectable() {
	return 1;
}

// AwDlgButton_ctor (445C70)
CAwDlgButton::CAwDlgButton() : _idSnd(0) {
}

// AwDlgButton_serialize (445E50)
int CAwDlgButton::serialize(GameVar *node, int save, int flag) {
	CAwDlgItem::serialize(node, save, flag);

	if (save) {
		warning("CAwDlgButton::serialize: the save direction is the project writer, not part of the game");

		return 0;
	}

	_idSnd = node->getAttrAsInt("nIdSnd");

	if (flag) {
		// GameVar_findSubVarByAttrString (415C90), ExCommand_initFromXml
		GameVar *event = node->getChildByAttrString("sName", "Event");

		if (event)
			ExCommand_initFromXml(&_event, event);
	}

	return _idSnd;
}

// AwDlgButton_hitTest2 (445F30)
int CAwDlgButton::hitTest(int x, int y) {
	if (VisibleObject_getIdVis(this) && (_texture || (load(), _texture)))
		return CAwPicture_isPixelOpaque(this, x, y);

	return CGameObject::hitTest(x, y);
}

// AwDlgButton_updateRect (445F90)
int CAwDlgButton::postLoad() {
	if (_texture || (load(), _texture)) {
		const WinRect rect = CVisibleObject_getRect(this);

		setImagePos(Common::Point(rect.left, rect.top));
	}

	return 1;
}

// AwDlgButton_hitTest (445D60)
int CAwDlgButton::draw(void *screen, const WinPoint *a2) {
	if (!_texture)
		return 0;

	if (_itemFlags & kItemHot)
		return CAwPicture::draw(screen, a2);

	const WinPoint *offset = a2;
	const WinPoint topLeft = Region_getTopLeft(this);

	CAwPicture_setImagePos(this, offset->x + topLeft.x, offset->y + topLeft.y);

	return 0;
}

// AwDlgButton_onClick (445DD0)
int CAwDlgButton::onLButtonDown() {
	sound_playById(_idSnd, 0, 0, -1);

	_event._excFlags &= ~2;
	_event.postMessage();

	if (_itemFlags & 4) {
		_dialog->closeChain();

		return 0;
	}

	if (_itemFlags & 2)
		_dialog->close(0);

	return _itemFlags & 2;
}

// AwDlgButton_setImagePos (445FD0)
void CAwDlgButton::setImagePos(const Common::Point &pos) {
	if (!_texture)
		load();

	if (_texture)
		CAwPicture_setImagePos(this, pos.x, pos.y);
}

// CKeyButton_vf43 (402000)
int CKeyButton::draw(void *screen, const WinPoint *a2) {
	CAwDlgButton::draw(screen, a2);

	const WinPoint *offset = a2;
	const WinRect rect = CVisibleObject_getRect(this);

	drawText2(StaticGameObject_getName(this).c_str(), rect.right + offset->x, rect.bottom + offset->y);

	return 0;
}

// AwDebugButton_hitTest (4461B0)
int CAwDebugButton::hitTest(int x, int y) {
	if (g_debugDraw)
		return CGameObject::hitTest(x, y);

	return 0;
}

// AwDebugButton_drawFrame (4460E0)
int CAwDebugButton::draw(void *screen, const WinPoint *offset) {
	if (!g_debugDraw)
		return 0;

	const WinRect rect = Region_getBoundsRect(this);
	const int left = rect.left;
	const int top = rect.top;
	const int right = rect.right;
	const int bottom = rect.bottom;
	const uint32 color = 0xDC00 + ((_itemFlags & 1) ? 0xDB2400 : 0);

	vrtLine(color, 0xFFFFFFFF, left, top, right, top);
	vrtLine(color, 0xFFFFFFFF, left, top, left, bottom);
	vrtLine(color, 0xFFFFFFFF, left, bottom, right, bottom);
	vrtLine(color, 0xFFFFFFFF, right, bottom, right, top);

	drawText(StaticGameObject_getName(this).c_str(), left + 3, top + 1);

	return 0;
}

// AwDlgButtonYesNo_serialize (4462E0)
int CAwDlgButtonYesNo::serialize(GameVar *node, int save, int flag) {
	CAwDlgButton::serialize(node, save, flag);

	if (!flag || save)
		return 0;

	GameVar *params = node->getChildByAttrString("sName", "Params");

	if (params)
		_params.serialize(params, 0, flag);

	return 1;
}

// AwDlgButtonYesNo_play (4463B0)
int CAwDlgButtonYesNo::onLButtonDown() {
	sound_playById(_idSnd, 0, 0, -1);

	getProject()->showYesNo(_params, _event, _idSnd);

	return 0;
}

// AwDlgLabel_draw (4464A0)
int CAwDlgLabel::draw(void *screen, const WinPoint *a2) {
	const WinPoint *offset = a2;
	int pos[2];

	getPosition(pos);

	drawText2(StaticGameObject_getName(this).c_str(), pos[0] + offset->x, pos[1] + offset->y);

	return 0;
}

// AwDlgYesNoParams_ctor (4454E0)
CAwDlgYesNoParams::CAwDlgYesNoParams() : _idBgr(0), _idYes(0), _idNo(0), _flags(2) {
}

// AwDlgYesNoParams_copy (445540)
void CAwDlgYesNoParams::copy(const CAwDlgYesNoParams &src) {
	_idBgr = src._idBgr;
	_idYes = src._idYes;
	_idNo = src._idNo;
	_flags = src._flags;
}

// AwDlgYesNoParams_serialize (445560)
int CAwDlgYesNoParams::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	if (save) {
		warning("CAwDlgYesNoParams::serialize: the save direction is the project writer, not part of the game");

		return 0;
	}

	_idBgr = node->getAttrAsInt("nIdBgr");
	_idYes = node->getAttrAsInt("nIdYes");
	_idNo = node->getAttrAsInt("nIdNo");
	_flags = node->getAttrAsInt("dwFlags");

	return _flags;
}

// AwDlgYesNo_ctor (445770)
CAwDlgYesNo::CAwDlgYesNo() {
}

CAwDlgYesNo::CAwDlgYesNo(const CAwDlgYesNoParams &params) {
	_params.copy(params);
}

// AwDlgYesNo_open (4457D0)
int CAwDlgYesNo::open(int deleteOnClose, CAwDialog *parent) {
	if (parent)
		_idRepo = parent->_idRepo;

	CAwPicture *background = new CAwPicture();

	VisibleObject_setIdVis(background, _params._idBgr);
	background->load();

	const Common::Point size = CAwPicture_getImageSize(background);

	if (_params._flags & 2) {
		const WinPoint screen = getProject()->getScreenSize();

		background->setPosition((screen.x - size.x) / 2, (screen.y - size.y) / 2);
	}

	CAwDlgButton *yes = new CAwDlgButton();

	yes->_dialog = this;
	yes->_itemFlags = 6;

	VisibleObject_setIdVis(yes, _params._idYes);
	yes->load();
	yes->setPosition(293, 288);

	CAwDlgButton *no = new CAwDlgButton();

	no->_dialog = this;
	no->_itemFlags = 2;

	VisibleObject_setIdVis(no, _params._idNo);
	no->load();
	no->setPosition(444, 288);

	Scene_addChild(this, background);
	Scene_addChild(this, yes);
	Scene_addChild(this, no);

	return CAwDialog::open(deleteOnClose, parent);
}

// AwDlgMessage_ctorDefault (446580)
CAwDlgMessage::CAwDlgMessage() : _x(0), _y(0) {
}

// AwDlgMessage_ctor (4465F0)
CAwDlgMessage::CAwDlgMessage(const Common::String &text, int x, int y) : _text(text), _x(x), _y(y) {
}

// AwDlgMessage_draw (4466D0)
int CAwDlgMessage::draw(void *screen) {
	CAwDialog::draw(screen);

	drawText2(_text.c_str(), _x + 20, _y + 20);

	return 0;
}

// AwDlgMessage_open (446710)
int CAwDlgMessage::open(int deleteOnClose, CAwDialog *parent) {
	CAwDynamicDxPicture *background = CAwDynamicDxPicture_ctorSized(390, 80, 0x7F000000);

	background->setPosition(_x, _y);

	Region_setZ(background, 1000);
	Scene_addChild(this, background);

	CAwDlgButton *button = new CAwDlgButton();

	button->_dialog = this;
	button->_itemFlags = 2;

	VisibleObject_setIdVis(button, 0);
	StaticGameObject_setName(button, "OK");
	Region_setBounds(button, 0, 0, 50, 25);

	button->setPosition(_x + 190, _y + 48);

	Scene_addChild(this, button);

	return CAwDialog::open(1, parent);
}

// AwDlgSlider_ctor (446920)
CAwDlgSlider::CAwDlgSlider() : _x1(0), _x2(0), _cur(0.0), _dragging(0), _positions(0), _dragOffset(0) {
}

// AwDlgSlider_serialize (446990)
int CAwDlgSlider::serialize(GameVar *node, int save, int flag) {
	CAwDlgButton::serialize(node, save, flag);

	if (save) {
		warning("CAwDlgSlider::serialize: the save direction is the project writer, not part of the game");

		return 0;
	}

	_x1 = node->getAttrAsInt("nX1");
	_x2 = node->getAttrAsInt("nX2");
	_cur = node->getAttrAsFloat("fCur");
	_positions = node->getAttrAsInt("nPositions");

	return _positions;
}

// AwDlgSlider_update (446AA0)
int CAwDlgSlider::postLoad() {
	CAwDlgButton::postLoad();

	if (_event._messageNum == 203)
		setValue(Popovich::getMusicVolume() * 0.00392156862745098);
	else if (_event._messageNum == 204)
		setValue((double)(g_ngi->_sfxVolume + 3000) * 0.0003333333333333333);

	return 1;
}

// AwDlgSlider_hitTest (446B00)
int CAwDlgSlider::hitTest(int x, int y) {
	if (_dragging)
		return 1;

	return CGameObject::hitTest(x, y);
}

// AwDlgSlider_beginDrag (446B30)
int CAwDlgSlider::onLButtonDown() {
	int pos[2];

	_dragging = 1;

	getPosition(pos);

	_dragOffset = getCursorPos().x - pos[0];

	return _dragOffset;
}

// AwDlgSlider_endDrag (446B70)
int CAwDlgSlider::onLButtonUp() {
	if (_dragging) {
		update(0);

		_dragOffset = 0;
		_dragging = 0;
	}

	return 0;
}

// AwDlgSlider_applyValue (446BA0)
void CAwDlgSlider::applyValue() {
	int pos[2];

	_event._excFlags &= ~2;

	const int x = _x1 + (int)((double)(_x2 - _x1) * _cur);

	_event._param = (int)(_cur * 1000.0);

	getPosition(pos);
	setPosition(x, pos[1]);

	_event.postMessage();
}

// AwDlgSlider_onMouseMove (446C30)
int CAwDlgSlider::update(int ms) {
	if (!_dragging)
		return 0;

	const int x1 = _x1;
	double value;

	if (_positions <= 0) {
		value = (double)(getCursorPos().x - _dragOffset - x1) / (double)(_x2 - x1);
	} else {
		double half = 0.5;

		if ((double)(getCursorPos().x - x1 - _dragOffset) * (double)(_positions - 1) / (double)(_x2 - x1) < 0.0)
			half = -0.5;

		const double steps = (double)(_positions - 1);

		value = (double)(int)((double)(getCursorPos().x - x1 - _dragOffset) * steps / (double)(_x2 - x1) + half) / steps;
	}

	_cur = value;

	if (_cur < 0.0)
		_cur = 0.0;

	if (_cur > 1.0)
		_cur = 1.0;

	applyValue();

	return 1;
}

// AwDlgSlider_setValue (446DD0)
void CAwDlgSlider::setValue(double value) {
	if (value >= 0.0) {
		_cur = value > 1.0 ? 1.0 : value;
	} else {
		_cur = 0.0;
	}

	applyValue();
}

// AwDlgSlider_draw (446E20)
int CAwDlgSlider::draw(void *screen, const WinPoint *offset) {
	return CAwPicture::draw(screen, offset);
}


// AwDialog_serialize (444FD0)
int CAwDialog::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	if (save) {
		warning("CAwDialog::serialize: the save direction is the project writer, not part of the game");

		return 0;
	}

	_idRepo = node->getAttrAsInt("nIdRepo");

	_mouseControlled = node->getAttrAsInt("bMouseControlled");

	// CAwDialog_vf5 (44D260)
	if (g_ngi->_gameVersion >= 200605)
		Serializable_string(node, 0, "m_sIntroAviName", _introAvi);

	if (flag) {
		GameVar *size = node->getChildByAttrString("sName", "csSceneSize");

		Scene_setSceneSize(this, size ? size->getAttrAsInt("cx") : 0, size ? size->getAttrAsInt("cy") : 0);

		size = node->getChildByAttrString("sName", "csBinSize");

		Scene_setBinSize(this, size ? size->getAttrAsInt("cx") : 0, size ? size->getAttrAsInt("cy") : 0);

		GameVar *array = node->getChildByAttrString("sName", "aGameObjs");

		if (array) {
			for (GameVar *child = array->_subVars; child; child = child->_nextVarObj) {
				CSerializable *object = Serializable_createByName(child->_varName.c_str());

				if (!object)
					continue;

				object->serialize(child, 0, flag);

				_children.push_back(static_cast<CGameObject *>(object));
			}
		}

		Scene_sortChildren(this);
	}

	return 0;
}

// AwDialog_setItemRect (4459E0): the item of the yes button gets the event
void CAwDlgYesNo::setYesEvent(const Command &event) {
	for (uint i = 0; i < _items.size(); i++) {
		if (VisibleObject_getIdVis(_items[i]) == _params._idYes) {
			CAwDlgButton *button = dynamic_cast<CAwDlgButton *>(_items[i]);

			if (button)
				button->_event = event;

			return;
		}
	}
}

// AwDialog_setSliderTarget (445A40)
void CAwDialog::setButtonSounds(int idSnd) {
	for (uint i = 0; i < _items.size(); i++) {
		CAwDlgButton *button = dynamic_cast<CAwDlgButton *>(_items[i]);

		if (button)
			button->_idSnd = idSnd;
	}
}

// CDlgLoadMenu_vf19 (401410)
int CDlgLoadMenu::draw(void *screen) {
	return CAwDialog::draw(screen);
}

// CDlgLoadMenu_refreshSlots (4011E0)
int CDlgLoadMenu::linkItems() {
	_items.clear();

	for (uint i = 0; i < _children.size(); i++) {
		CAwDlgItem *item = dynamic_cast<CAwDlgItem *>(getChild(i));

		if (!item)
			continue;

		CAwDlgButton *button = dynamic_cast<CAwDlgButton *>(item);

		if (button) {
			const Command *event = button->getRectPtr();

			// the buttons of the levels beyond the last one stay out of the list
			if (event->_messageNum == 200 && (uint16)event->_parentId > (uint)getProject()->_playerData._idLastLevel) {
				VisibleObject_setVisibleFlag(getChild(i + 1), 0);

				continue;
			}

			VisibleObject_setVisibleFlag(getChild(i + 1), 1);
		}

		_items.push_back(item);
	}

	return _items.size();
}

// CAwMultiLineMessage ctor (446EC0)
CAwMultiLineMessage::CAwMultiLineMessage() : _width(0), _height(0), _x(253), _y(194) {
	_font = getProject()->getFontInfo2();
}

// AwMultiLineMessage_open (447000)
int CAwMultiLineMessage::open(int deleteOnClose, CAwDialog *parent) {
	const int count = _lines.size();

	_height = 5 * (3 * count + 12);

	if (count <= 0) {
		_width = _height;
	} else {
		_width = _lines[0].size();

		for (int i = 0; i < count; i++) {
			if ((int)_lines[i].size() > _width)
				_width = _lines[i].size();
		}

		_width = 12 * (_width + 5);
	}

	CRepository *repo = Project_getCurrentSceneRepo(getProject());

	_idRepo = repo ? repo->getId() : 0;

	return CAwDialog::open(deleteOnClose, parent);
}

// AwMultiLineMessage_draw (4470A0)
int CAwMultiLineMessage::draw(void *screen) {
	CAwDialog::draw(screen);

	const int x = _x + 30;
	int y = _y + 35;

	for (uint i = 0; i < _lines.size(); i++) {
		if (_lines[i].size() && _font)
			vrtPutText(_font, _lines[i].c_str(), x, y);

		y += 15;
	}

	return _lines.size();
}

// CNewKeyDialog_ctor (401D10)
CNewKeyDialog::CNewKeyDialog() {
	_lines.clear();
	_lines.push_back("\xcd\xe0\xe6\xec\xe8\xf2\xe5 \xed\xe5\xee\xe1\xf5\xee\xe4\xe8\xec\xf3\xfe \xea\xed\xee\xef\xea\xf3");
	_lines.push_back("\xe8\xeb\xe8 Esc \xe4\xeb\xff \xee\xf2\xec\xe5\xed\xfb");
}

// CNewKeyDialog_vf19 (401EB0)
int CNewKeyDialog::draw(void *screen) {
	return CAwMultiLineMessage::draw(screen);
}

// CNewKeyDialog_vf22 (401DF0)
int CNewKeyDialog::open(int deleteOnClose, CAwDialog *parent) {
	CAwMultiLineMessage::open(deleteOnClose, parent);

	CAwDynamicDxPicture *background = CAwDynamicDxPicture_ctorSized(_width, _height, 0x7F000000);

	background->setPosition(460, 290);

	Region_setZ(background, 1000);
	Scene_addChild(this, background);

	_x = 460;
	_y = 290;

	return 460;
}

// CNewKeyDialog_vf6 (401EC0)
int CNewKeyDialog::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum != kMsgKeyDown)
		return _parent ? _parent->handleMessage(cmd, parId) : 0;

	// 27 is Escape
	if (cmd->_auxParam == 27)
		_result = 0;
	else
		_result = cmd->_auxParam;

	return 1;
}

// CNewKeyDialog_vf23 (401F20)
int CNewKeyDialog::onResult() {
	if (_result)
		return 0;

	return 1;
}

// CNewKeyDialog_vf8 (401F40)
int CNewKeyDialog::update(int ms) {
	if (_parent)
		_parent->update(ms);

	return CAwDialog::update(ms);
}

// AwDlgRestartQuerry_ctor (4471C0)
CAwDlgRestartQuerry::CAwDlgRestartQuerry() {
}

CAwDlgRestartQuerry::CAwDlgRestartQuerry(const Common::String &heroName) {
	setText(heroName);
}

// AwDlgRestartQuerry_setText (447220)
void CAwDlgRestartQuerry::setText(const Common::String &heroName) {
	_lines.push_back(Common::String::format("%s \xf2\xf0\xe0\xe3\xe8\xf7\xe5\xf1\xea\xe8 \xef\xee\xe3\xe8\xe1.", heroName.c_str()));
	_lines.push_back("\xc7\xe0\xe3\xf0\xf3\xe7\xe8\xf2\xfc \xf7\xe5\xea-\xef\xee\xe9\xed\xf2?");
}

// AwDlgRestartQuerry_open (4472C0)
int CAwDlgRestartQuerry::open(int deleteOnClose, CAwDialog *parent) {
	CProject *project = getProject();

	CAwPicture *background = new CAwPicture();

	VisibleObject_setIdVis(background, Project_getGraphicId(project, 3));
	background->load();
	background->setPosition(_x, _y);

	Region_setZ(background, 1000);
	Scene_addChild(this, background);

	CAwDlgButton *yes = new CAwDlgButton();

	yes->_dialog = this;
	yes->_itemFlags = 2;

	VisibleObject_setIdVis(yes, Project_getGraphicId(getProject(), 4));
	yes->load();
	StaticGameObject_setName(yes, "\xc4\xe0");

	yes->_idSnd = getProject()->_idEnterMenuSnd;

	Region_setBounds(yes, 0, 0, 50, 25);

	yes->_event._cmd = kCmdMessage;
	yes->_event._auxParam = 1;
	yes->_event._messageNum = 200;

	Scene_addChild(this, yes);

	CAwDlgButton *no = new CAwDlgButton();

	no->_dialog = this;
	no->_itemFlags = 2;

	VisibleObject_setIdVis(no, Project_getGraphicId(getProject(), 5));
	no->load();
	StaticGameObject_setName(no, "\xcd\xe5\xf2");

	no->_idSnd = getProject()->_idEnterMenuSnd;

	Region_setBounds(no, 0, 0, 50, 25);

	Scene_addChild(this, no);

	CAwMultiLineMessage::open(deleteOnClose, parent);

	yes->setPosition(_x + 50, _y + 130);
	no->setPosition(_x + 200, _y + 130);

	Scene_sortByDepth(this);

	return 0;
}

// AwDlgRestart_ctor (447600)
CAwDlgRestart::CAwDlgRestart() : _timeMs(5000) {
	CAwDlgRestart::buildLines();
}

// AwDlgRestart_clearText (4476F0)
void CAwDlgRestart::buildLines() {
	_lines.clear();
	_lines.push_back("\xc2\xf1\xe5 \xe3\xe5\xf0\xee\xe8 \xf2\xf0\xe0\xe3\xe8\xf7\xe5\xf1\xea\xe8");
	_lines.push_back("\xef\xee\xe3\xe8\xe1\xeb\xe8. \xcf\xe5\xf0\xe5\xe7\xe0\xef\xf3\xf1\xea ");
	_lines.push_back(Common::String::format("\xf3\xf0\xee\xe2\xed\xff \xf7\xe5\xf0\xe5\xe7 %i \xf1\xe5\xea\xf3\xed\xe4.", _timeMs / 1000));
}

// AwDlgRestart_open (4477E0)
int CAwDlgRestart::open(int deleteOnClose, CAwDialog *parent) {
	_event._cmd = kCmdMessage;
	_event._auxParam = 1;
	_event._messageNum = 200;

	CAwPicture *background = new CAwPicture();

	VisibleObject_setIdVis(background, Project_getGraphicId(getProject(), 1));
	background->load();
	background->setPosition(_x, _y);

	Region_setZ(background, 1000);
	Scene_addChild(this, background);

	return CAwMultiLineMessage::open(deleteOnClose, parent);
}

// AwDlgRestart_makeCommand (4478B0)
void CAwDlgRestart::makeCommand() {
	Command *cmd = new Command(&_event);

	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// AwDlgRestart_update (447920)
int CAwDlgRestart::update(int ms) {
	if (_timeMs <= 0) {
		close(0);
	} else {
		_timeMs -= ms;

		buildLines();
	}

	return CAwDialog::update(ms);
}

// AwDlgRestart_handleMessage (447970)
int CAwDlgRestart::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != kCmdMessage)
		return CAwDialog::handleMessage(cmd, parId);

	if (cmd->_messageNum != kMsgLButtonDown && cmd->_messageNum != kMsgKeyDown)
		return CAwDialog::handleMessage(cmd, parId);

	close(0);

	return 1;
}

// AwDlgRestart_vfn23 (4479B0)
int CAwDlgRestart::onResult() {
	makeCommand();

	return 1;
}

// AwDlgRestartEnd_ctor (447A60)
CAwDlgRestartEnd::CAwDlgRestartEnd() {
	CAwDlgRestartEnd::buildLines();
}

// AwDlgRestartEnd_clearText (447AE0)
void CAwDlgRestartEnd::buildLines() {
	_lines.clear();
	_lines.push_back("\xc2\xfb \xef\xf0\xee\xf8\xeb\xe8 \xf3\xf0\xee\xe2\xe5\xed\xfc,");
	_lines.push_back("\xed\xee \xef\xee\xf2\xe5\xf0\xff\xeb\xe8 \xf1\xe2\xee\xe8\xf5");
	_lines.push_back("    \xf2\xee\xe2\xe0\xf0\xe8\xf9\xe5\xe9.");
	_lines.push_back("\xc0 \xe4\xe0\xeb\xfc\xf8\xe5 \xe8\xe4\xf2\xe8 \xec\xee\xe6\xed\xee");
	_lines.push_back("\xf2\xee\xeb\xfc\xea\xee \xe2\xf1\xe5\xec \xe2\xec\xe5\xf1\xf2\xe5.");
	_lines.push_back("\xcf\xe5\xf0\xe5\xe7\xe0\xef\xf3\xf1\xea \xf3\xf0\xee\xe2\xed\xff \xf7\xe5\xf0\xe5\xe7");
	_lines.push_back(Common::String::format("%i \xf1\xe5\xea\xf3\xed\xe4.", _timeMs / 1000));
}

// AwDlgCreditsMenu_open (447D10): the body of CDlgCreditsMenu::open
int AwDlgCreditsMenu_open(CAwDialog *dialog, int a1, CAwDialog *a2) {
	dialog->CAwDialog::open(a1, nullptr);

	for (uint i = 0; i < dialog->_children.size(); i++)
		dialog->getChild(i)->postLoad();

	return dialog->_children.size();
}

// CCredits_ctor (447DE0)
CCredits::CCredits() : _velScroll(0.0f), _begY(0), _endY(0) {
	_vel[0] = 0.0;
	_vel[1] = 0.0;
	_vel[2] = 0.0;
}

// Credits_serialize (447EE0)
int CCredits::serialize(GameVar *node, int save, int flag) {
	CAwDlgItem::serialize(node, save, flag);

	if (save) {
		warning("CCredits::serialize: the save direction is the project writer, not part of the game");

		return 0;
	}

	_velScroll = (float)node->getAttrAsFloat("fVel");
	_begY = node->getAttrAsInt("nBegY");
	_endY = node->getAttrAsInt("nEndY");

	return _endY;
}

// Credits_start (447FC0)
int CCredits::postLoad() {
	setPosition(220, 469);

	_vel[0] = 0.0;
	_vel[1] = -_velScroll;
	_vel[2] = 0.0;

	return 1;
}

// Credits_update (448070)
void CCredits::tick(int frameMs) {
	int pos[2];

	getPosition(pos);

	if (_endY >= pos[1]) {
		getPosition(pos);

		setPosition(pos[0], _begY);

		return;
	}

	const double ms = (double)frameMs;
	double origin[3];

	_vel[1] = ms * _vel[1];

	Region_getOrigin(this, origin);

	origin[0] += _vel[0];
	origin[1] += _vel[1];
	origin[2] += _vel[2];

	Region_setOrigin(this, origin);

	_vel[1] = _vel[1] / ms;
}

// messageBox (448180)
void messageBox(const Common::String &text, int x, int y, CAwDialog *parent) {
	CAwDlgMessage *message = new CAwDlgMessage(text, x, y);

	message->open(1, parent);

	getProject()->pushModal(message, 1);
}

// the rows of the buttons of the keys (50C480) and the default keys (50C4B0)
static const int kKeyButtonY[12] = { 44, 87, 129, 171, 212, 253, 296, 338, 380, 421, 463, 505 };
static const int kDefaultKeys[12] = { 37, 39, 38, 40, 17, 32, 18, 9, 16, 73, 121, 13 };

// CDefineKeysDialog_ctor (4014B0)
CDefineKeysDialog::CDefineKeysDialog() : _newKeyDialog(nullptr), _curKey(-1), _idSndWarn(0) {
	loadKeys();

	createButtons();
}

// CDefineKeysDialog_vf5 (4015B0), 200605
int CDefineKeysDialog::serialize(GameVar *node, int save, int flag) {
	const int result = CAwDialog::serialize(node, save, flag);

	if (g_ngi->_gameVersion >= 200605 && !save) {
		Serializable_int(node, 0, "m_nIdSndWarn", _idSndWarn);

		return _idSndWarn;
	}

	return result;
}

// CDefineKeysDialog_loadKeys (401C40)
void CDefineKeysDialog::loadKeys() {
	_keys.clear();
	_keys.copyFrom(getProject()->_inpCtl);
	_keys.setUpperBound(11);
}

// CDefineKeysDialog_createButtons (4018E0)
void CDefineKeysDialog::createButtons() {
	for (uint i = 0; i < _keys._keys.size() && i < ARRAYSIZE(kKeyButtonY); i++) {
		CKeyButton *button = new CKeyButton();

		StaticGameObject_setName(button, _keys.getKeyName(i));

		button->setPosition(354, kKeyButtonY[i]);

		Region_setBounds(button, 0, 0, 40, 10);
		Region_updateBounds(button);

		button->_event._cmd = kCmdMessage;
		button->_event._messageNum = i;

		VisibleObject_setIdVis(button, 1049);

		Scene_addChild(this, button);
	}
}

// CDefineKeysDialog_refreshLabels (401A70)
void CDefineKeysDialog::refreshLabels() {
	for (uint i = 0; i < _keys._keys.size(); i++) {
		// guard: the original takes the child without a test
		if (i < _children.size())
			StaticGameObject_setName(getChild(i), _keys.getKeyName(i));
	}
}

// CDefineKeysDialog_resetKeys (401B60)
void CDefineKeysDialog::resetKeys() {
	for (uint i = 0; i < _keys._keys.size() && i < ARRAYSIZE(kDefaultKeys); i++) {
		CKeyToMessage *key = new CKeyToMessage(*_keys._keys[i]);

		key->_key = kDefaultKeys[i];

		delete _keys._keys[i];
		_keys._keys[i] = key;
	}

	if (_newKeyDialog && _newKeyDialog->_opened)
		_newKeyDialog->_result = _keys._keys[_curKey]->_key;

	refreshLabels();
}

// CDefineKeysDialog_vf22 (4015B0)
int CDefineKeysDialog::open(int deleteOnClose, CAwDialog *parent) {
	loadKeys();
	refreshLabels();

	_newKeyDialog = nullptr;
	_curKey = -1;

	return CAwDialog::open(deleteOnClose, parent);
}

// CDefineKeysDialog_vf8 (4015F0)
int CDefineKeysDialog::update(int ms) {
	CAwDialog::update(ms);

	if (!_newKeyDialog)
		return 0;

	const int newKey = _newKeyDialog->_result;

	if (newKey) {
		const int found = _keys.findByKey(newKey);

		_items[_curKey]->_itemFlags |= kItemHot;

		if (found == -1) {
			CKeyToMessage *key = new CKeyToMessage(*_keys._keys[_curKey]);

			key->_key = _newKeyDialog->_result;

			delete _keys._keys[_curKey];
			_keys._keys[_curKey] = key;

			// 200605 (401660)
			if (g_ngi->_gameVersion >= 200605)
				_newKeyDialog->close(0);
		} else if (_keys._keys[_curKey]->_key != _newKeyDialog->_result && _curKey != 12) {
			// 200605 (401660): the warning sound and a wider box
			const bool wide = g_ngi->_gameVersion >= 200605;

			if (wide)
				sound_playById(_idSndWarn, 0, 0, -1);

			_newKeyDialog->_result = _keys._keys[_curKey]->_key;

			const Common::String text = Common::String::format("\xca\xeb\xe0\xe2\xe8\xf8\xe0 %s \xf3\xe6\xe5 \xe8\xf1\xef\xee\xeb\xfc\xe7\xf3\xe5\xf2\xf1\xff",
					_keys.getKeyName(found).c_str());

			messageBox(text, wide ? 460 : 400, 200, this);
		}
	}

	if (_newKeyDialog->_opened != 1) {
		delete _newKeyDialog;
		_newKeyDialog = nullptr;
	}

	refreshLabels();

	return 1;
}

// CDefineKeysDialog_vf6 (4017C0)
int CDefineKeysDialog::handleMessage(Command *cmd, int parId) {
	if (CAwDialog::handleMessage(cmd, parId) == 1 || cmd->_cmd != kCmdMessage)
		return 0;

	const int id = cmd->_messageNum;

	if ((int)_keys._keys.size() <= id) {
		// 1046 is the OK button, 1048 the button of the default keys
		if (id == 1046)
			_result = 1046;
		else if (id == 1048)
			resetKeys();

		return 0;
	}

	if (!_newKeyDialog) {
		_newKeyDialog = new CNewKeyDialog();
		_newKeyDialog->open(0, this);

		getProject()->pushModal(_newKeyDialog, 1);
	}

	_curKey = id;

	_newKeyDialog->_result = _keys._keys[id]->_key;

	return 1;
}

// CDefineKeysDialog_vf23 (401B00)
int CDefineKeysDialog::onResult() {
	if (_newKeyDialog) {
		_newKeyDialog->close(1);
		_newKeyDialog = nullptr;
	}

	if (_result) {
		if (_result == 1048)
			resetKeys();

		getProject()->_inpCtl.copyFrom(_keys);
	}

	return 1;
}

} // End of namespace Lostpilots

} // End of namespace NGI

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
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"

// CAwDoor and its family, CAwButton and its family, CActiveZone

namespace NGI {

namespace Lostpilots {

// flags of CGameObject (+12)
enum {
	kFlagSolid = 0x01,
	kFlagActive = 0x08
};

// the flags of the buttons (_btnFlags)
enum {
	kBtnActive = 0x01,
	kBtnOnce = 0x02,
	kBtnFixed = 0x04
};

// the message kind of the objects
enum {
	kMsgObject = 17
};

// the event of a node: ExCommand_initFromXml (418BD0) when the member is there
static void loadEvent(GameVar *node, const char *member, Command *event) {
	GameVar *eventNode = Serializable_findMember(node, member);

	if (eventNode)
		ExCommand_initFromXml(event, eventNode);
}

// the event is posted again: bit 2 of the flags is cleared and the message goes out
static void postEvent(Command *event) {
	event->_excFlags &= ~2;
	event->postMessage();
}

// ---- CAwDoor ----

// CAwDoor_ctor (471450)
CAwDoor::CAwDoor() {
	_categoryBits = -1;
	_collideBits = -1;
}

// CAwDoor_vf5 (471570)
int CAwDoor::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	if (save)
		return 0;

	_idAnimOpened = Serializable_getInt(node, "m_nIdAnimOpened");
	_idAnimClosed = Serializable_getInt(node, "m_nIdAnimClosed");
	_idSndOpened = Serializable_getInt(node, "m_nIdSndOpened");
	_idSndClosed = Serializable_getInt(node, "m_nIdSndClosed");
	_opened = Serializable_getInt(node, "m_bOpened");
	_doorOpenedZ = Serializable_getInt(node, "m_nDoorOpenedZ");
	_doorClosedZ = Serializable_getInt(node, "m_nDoorClosedZ");
	_idLamp = Serializable_getInt(node, "m_nIdLamp");

	return _idLamp;
}

// CAwDoor_vf6 (471770)
int CAwDoor::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 105)
		return 0;

	toggle();

	return 1;
}

// CAwDoor_toggle (4717A0)
int CAwDoor::toggle() {
	if (_opened == 1)
		return close();

	return open();
}

// CAwDoor_open (4717C0)
int CAwDoor::open() {
	playMovement(_idAnimOpened, 0);
	setFlags(_flags & ~kFlagSolid);
	_region.setZ(_doorOpenedZ);
	Scene_sortByDepth(getCurrentScene());

	int result = _idSndOpened;

	if (result != 0)
		result = startSound(_idSndOpened, 0);

	CDoorLamp *lamp = _lamp;
	_opened = 1;

	if (lamp) {
		lamp->setOpened();
		return 0;
	}

	return result;
}

// CAwDoor_close (471830)
int CAwDoor::close() {
	playMovement(_idAnimClosed, 0);
	setFlags(_flags | kFlagSolid);
	_region.setZ(_doorClosedZ);
	Scene_sortByDepth(getCurrentScene());

	int result = _idSndClosed;

	if (result != 0)
		result = startSound(_idSndClosed, 0);

	CDoorLamp *lamp = _lamp;
	_opened = 0;

	if (lamp) {
		lamp->setClosed();
		return 0;
	}

	return result;
}

// CAwDoor_vf13 (4718A0)
int CAwDoor::postLoad() {
	int z;

	if (_opened == 1) {
		playMovement(_idAnimOpened, 0);
		z = _doorOpenedZ;
	} else {
		playMovement(_idAnimClosed, 0);
		z = _doorClosedZ;
	}

	_region.setZ(z);

	if (_idLamp)
		_lamp = static_cast<CDoorLamp *>(Scene_getChildById(getCurrentScene(), _idLamp));

	return 1;
}

// CAwDoor_clone (40BF30)
CGameObject *CAwDoor::clone() {
	return new CAwDoor(*this);
}

// ---- CLoc3Door ----

// CLoc3Door_vf5 (40C020)
int CLoc3Door::serialize(GameVar *node, int save, int flag) {
	int result = CAwDoor::serialize(node, save, flag);

	if (flag && !save) {
		loadEvent(node, "m_Event1", &_event1);
		loadEvent(node, "m_Event2", &_event2);
	}

	return result;
}

// CLoc3Door_vf6 (40C140)
int CLoc3Door::handleMessage(Command *msg, int parId) {
	if (msg->_cmd == kMsgObject) {
		if (msg->_messageNum == 100) {
			if ((_flags & kFlagSolid) == 0) {
				close();
				postEvent(&_event1);
				postEvent(&_event2);
			}

			return 1;
		}

		if (msg->_messageNum == 105) {
			if (_flags & kFlagSolid) {
				open();
				postEvent(&_event1);
				postEvent(&_event2);
			}

			return 1;
		}
	}

	return 0;
}

// ---- CAwDelayDoor ----

// CAwDelayDoor_vf5 (471AA0)
int CAwDelayDoor::serialize(GameVar *node, int save, int flag) {
	CAwDoor::serialize(node, save, flag);

	if (save)
		return 0;

	_workingDelay = Serializable_getInt(node, "m_nWorkingDelay");

	return _workingDelay;
}

// CAwDelayDoor_vf6 (471B10)
int CAwDelayDoor::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 105)
		return 0;

	if (_delay <= 0)
		_delay = _workingDelay;

	_toggles++;

	return 1;
}

// CAwDelayDoor_vf8 (471B60)
int CAwDelayDoor::update(int ms) {
	if (_toggles > 0) {
		if (_delay <= 0) {
			toggle();
			_toggles--;
			_delay = _workingDelay;

			return CPhysicalObject::update(ms);
		}

		_delay -= ms;
	}

	return CPhysicalObject::update(ms);
}

// CAwDelayDoor_clone (4719D0)
CGameObject *CAwDelayDoor::clone() {
	return new CAwDelayDoor(*this);
}

// ---- CContactDoor ----

// CContactDoor_serialize (483C90)
int CContactDoor::serialize(GameVar *node, int save, int flag) {
	CAwDoor::serialize(node, save, flag);

	if (save)
		return 0;

	_locked = Serializable_getInt(node, "m_bLocked");

	return _locked;
}

// ContactDoor_onMessage (483D00)
int CContactDoor::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject)
		return CAwDoor::handleMessage(msg, parId);

	if (msg->_messageNum != 100 && msg->_messageNum != 105)
		return CAwDoor::handleMessage(msg, parId);

	_locked = _locked == 0;

	if (_lamp)
		_lamp->startAuto();

	return 1;
}

// ContactDoor_onContact (483D50)
int CContactDoor::onContact(CCollision *info) {
	CPhysicalObject *other = static_cast<CPhysicalObject *>(info->_other);

	if (_locked != 1 && !(other->_flags & kFlagActive) && _opened != 1 && !(other->_categoryBits & 4))
		open();

	return 0;
}

// ContactDoor_update (483DA0)
int CContactDoor::update(int ms) {
	if (_opened != 0) {
		WinRect rect = _region.getBoundsRect();

		inflateRect(&rect, 2, 0);

		if (!getCurrentScene()->findObjectInRowOfCells(rect, nullptr, this, -1))
			close();
	}

	return CPhysicalObject::update(ms);
}

// ContactDoor_clone (483BD0)
CGameObject *CContactDoor::clone() {
	return new CContactDoor(*this);
}

// ---- CAwButton ----

// CAwButton_ctor (46F220)
CAwButton::CAwButton() {
	_collideBits = -391;
}

// CAwButton_copyCtor (46F2E0)
CAwButton::CAwButton(const CAwButton &src) : CPhysicalObject(src), _btnFlags(src._btnFlags),
		_numStates(src._numStates), _curStateId(src._curStateId), _idAnimto1(src._idAnimto1),
		_idAnimto0(src._idAnimto0), _idSndto1(src._idSndto1), _idSndto0(src._idSndto0),
		_event(src._event), _idInvItem(src._idInvItem), _timer(500), _side(src._side) {
}

// CAwButton_vf5 (46F620)
int CAwButton::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	if (save)
		return 0;

	_btnFlags = Serializable_getInt(node, "m_dwBtnFlags");
	_idAnimto0 = Serializable_getInt(node, "m_nIdAnimto0");
	_idAnimto1 = Serializable_getInt(node, "m_nIdAnimto1");
	_idSndto0 = Serializable_getInt(node, "m_nIdSndto0");
	_idSndto1 = Serializable_getInt(node, "m_nIdSndto1");

	if (flag)
		loadEvent(node, "m_Event", &_event);

	_idInvItem = Serializable_getInt(node, "m_nIdInvItem");
	_curStateId = Serializable_getInt(node, "m_nCurState");

	if (_btnFlags & kBtnFixed)
		_collideBits |= 0x82;

	return _curStateId;
}

// CAwButton_showWrongKeyHint (46F880): "Ключ не подходит, нужен другой"
void CAwButton::showWrongKeyHint() {
	CScene *scene = getCurrentScene();
	WinPoint scroll;

	scene->getScrollPos(&scroll);

	WinPoint pos;

	getPosition(&pos);

	const int x = pos.x - scroll.x;
	const int y = pos.y - scroll.y;

	CHintScreen *hint = new CHintScreen(Common::String("\312\353\376\367 \355\345 \357\356\344\365\356\344\350\362, "
			"\355\363\346\345\355 \344\360\363\343\356\351"), nullptr, x - 150, y, getProject()->getFontInfo2(), 0);

	hint->wrapText();
	getProject()->pushModal(hint, 1);
}

// CAwButton_vf21 (46F960)
int CAwButton::activate(int invId) {
	if (!(_btnFlags & kBtnActive))
		return 0;

	if (_idInvItem != invId) {
		if (_idInvItem != 0 && invId != 0)
			showWrongKeyHint();

		return 0;
	}

	postEvent(&_event);

	if (++_curStateId >= _numStates)
		_curStateId = 0;

	int idAnim;
	int idSnd;

	if (_curStateId == 0) {
		idAnim = _idAnimto0;
		idSnd = _idSndto0;
	} else if (_curStateId == 1) {
		idAnim = _idAnimto1;
		idSnd = _idSndto1;
	} else {
		idAnim = 0;
		idSnd = 0;
	}

	if (idAnim != 0 && _idVis != 0) {
		playMovement(idAnim, 0);

		if (idSnd != 0)
			startSound(idSnd, 0);
	}

	if (_btnFlags & kBtnOnce)
		_btnFlags &= ~kBtnActive;

	if (!(_btnFlags & kBtnActive)) {
		_collideBits = 0;
		_categoryBits = 0;
	}

	return 1;
}

// CAwButton_vf22 (46F440)
int CAwButton::attachBody(PhysWorld *world) {
	return CPhysicalObject::attachBody(world) != 0;
}

// CLoc4Doberman_vf23 (40E770): the slot of the button is the plain after-move step
int CAwButton::afterMove(int ms) {
	return CPhysicalObject::afterMove(ms);
}

// CAwButton_vf8 (46F460)
int CAwButton::update(int ms) {
	if ((_btnFlags & kBtnFixed) && (_btnFlags & kBtnActive)) {
		bool reset = false;

		if (_flags & 0xF0) {
			if (_curStateId == 0) {
				_timer = 500;
				activate(0);
				reset = true;
			}
		} else if (_curStateId == 1) {
			_timer -= ms;

			if (_timer <= 0) {
				activate(0);
				reset = true;
			}
		}

		if (reset && _side >= 0 && _side <= 3) {
			WinPoint pos;

			getPosition(&pos);
			moveBodyTo(pos.x, pos.y);
		}
	}

	return CPhysicalObject::update(ms);
}

// the side of the object that holds the button at (x, y): 0 left, 1 right, 2 top, 3 bottom
static void findButtonSide(CAwButton *button, CGameObject *holder) {
	const WinRect own = button->_region.getBoundsRect();
	const WinRect other = holder->_region.getBoundsRect();

	if (own.left < other.left)
		button->_side = 0;
	else if (own.top < other.top)
		button->_side = 2;
	else if (own.right > other.right)
		button->_side = 1;
	else if (own.bottom > other.bottom)
		button->_side = 3;
}

// the object under the centre of the button, none for a button that is not fixed
static CGameObject *findButtonHolder(CAwButton *button) {
	if (!(button->_btnFlags & kBtnFixed))
		return nullptr;

	WinRect rect;

	button->getRect(&rect);

	const int x = (rect.left + rect.right) / 2;
	const int y = (rect.top + rect.bottom) / 2;

	return Scene_findObjectAtPoint(getCurrentScene(), x, y, "CVisibleObject", button);
}

// CAwButton_vf6 (46FA90)
int CAwButton::handleMessage(Command *msg, int parId) {
	if ((_btnFlags & kBtnFixed) || msg->_cmd != kMsgObject || msg->_messageNum != 103)
		return 0;

	activate(0);

	return 1;
}

// CAwButton_vf13 (46FAD0)
int CAwButton::postLoad() {
	CGameObject *holder = findButtonHolder(this);

	if (holder) {
		findButtonSide(this, holder);

		return 1;
	}

	if (_idVis != 0) {
		if (!_ani)
			load();

		if (_ani) {
			const int id = _curStateId == 0 ? _idAnimto0 : _idAnimto1;

			if ((_curStateId == 0 || _curStateId == 1) && id != 0) {
				Movement *movement = _ani->getMovement((int16)id);

				// the original reads the movement without a test
				if (movement && _ani->currStatics() != movement->_nextStatic)
					playMovement(id, 0);
			}
		}
	}

	return 1;
}

// ---- CLoc3CycledButton ----

// CLoc3CycledButton_vf19 (40C2F0)
int CLoc3CycledButton::playMovement(int movementId, int cycled) {
	return CAnimatedObject::playMovement(movementId, 1);
}

// CLoc3CycledButton_vf13 (40C300)
int CLoc3CycledButton::postLoad() {
	CGameObject *holder = findButtonHolder(this);

	if (holder) {
		findButtonSide(this, holder);

		return 1;
	}

	if (_idVis == 0)
		return 1;

	if (!_ani) {
		load();

		if (!_ani)
			return 1;
	}

	int idAnim;

	if (_curStateId == 0) {
		idAnim = _idAnimto0;
	} else if (_curStateId == 1) {
		idAnim = _idAnimto1;
	} else {
		return 1;
	}

	if (idAnim != 0)
		startMovement(idAnim);

	return 1;
}

// CLoc3CycledButton_advance (40C640)
void CLoc3CycledButton::advance() {
	if (!(_btnFlags & kBtnActive))
		return;

	if (++_curStateId >= _numStates)
		_curStateId = 0;

	int idAnim;
	int idSnd;

	if (_curStateId == 0) {
		idAnim = _idAnimto0;
		idSnd = _idSndto0;
	} else if (_curStateId == 1) {
		idAnim = _idAnimto1;
		idSnd = _idSndto1;
	} else {
		idAnim = 0;
		idSnd = 0;
	}

	if (idAnim != 0 && _idVis != 0) {
		playMovement(idAnim, 0);

		if (idSnd != 0)
			startSound(idSnd, 0);
	}

	if (_btnFlags & kBtnOnce)
		_btnFlags &= ~kBtnActive;

	if (!(_btnFlags & kBtnActive)) {
		_collideBits = 0;
		_categoryBits = 0;
	}
}

// ---- CLoc3DoubleButton ----

// CLoc3DoubleButton_vf21 (40C560)
int CLoc3DoubleButton::activate(int invId) {
	if (!(_btnFlags & kBtnActive))
		return 0;

	if (_idInvItem != invId)
		return 0;

	postEvent(&_event);

	if (_btnFlags & kBtnOnce)
		_btnFlags &= ~kBtnActive;

	if (!(_btnFlags & kBtnActive)) {
		_collideBits = 0;
		_categoryBits = 0;
	}

	return 1;
}

// CLoc3DoubleButton_vf6 (40C5F0)
int CLoc3DoubleButton::handleMessage(Command *msg, int parId) {
	if ((_btnFlags & kBtnFixed) || msg->_cmd != kMsgObject || msg->_messageNum != 103)
		return 0;

	if (msg->_auxParam != 0)
		activate(0);
	else
		advance();

	return 1;
}

// ---- CAwBridge ----

// CAwBridge_ctor (474960)
CAwBridge::CAwBridge() {
	_collideBits = -1;
}

// CAwBridge_vf5 (4749C0)
int CAwBridge::serialize(GameVar *node, int save, int flag) {
	CAwButton::serialize(node, save, flag);

	if (save)
		return 0;

	_idHor = Serializable_getInt(node, "m_nIdHor");

	return _idHor;
}

// CAwBridge_vf6 (474A30)
int CAwBridge::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 105)
		return 0;

	activate(0);

	return 1;
}

// CAwBridge_vf21 (474A60)
int CAwBridge::activate(int invId) {
	if (!CAwButton::activate(0))
		return 0;

	if (!_hor)
		_hor = Scene_getChildById(getCurrentScene(), _idHor);

	if (!_hor)
		return 1;

	int flags;

	if (_curStateId == 0) {
		_flags |= kFlagSolid;
		flags = _hor->_flags & ~kFlagSolid;
	} else if (_curStateId == 1) {
		_flags &= ~kFlagSolid;
		flags = _hor->_flags | kFlagSolid;
	} else {
		return 1;
	}

	_hor->setFlags(flags);

	return 1;
}

// ---- CActiveZone ----

// CActiveZone_ctor (46FD30)
CActiveZone::CActiveZone() {
	_categoryBits = 0;
	_collideBits = 0;
	setFlags(_flags | kFlagActive);
}

// CActiveZone_vf5 (46FE70)
int CActiveZone::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	if (save)
		return 0;

	_idButton = Serializable_getInt(node, "m_nIdButton");

	return _idButton;
}

// CActiveZone_vf6 (46FEE0)
int CActiveZone::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 100)
		return 0;

	if (!_button)
		_button = Scene_getChildById(getCurrentScene(), _idButton);

	CPhysicalObject *button = dynamic_cast<CPhysicalObject *>(_button);

	if (button)
		return button->activate(msg->_auxParam);

	return 0;
}

// CActiveZone_vf9 (46FF40)
int CActiveZone::debugDraw(void *screen, WinPoint *offset) {
	if (!_button)
		_button = Scene_getChildById(getCurrentScene(), _idButton);

	if (_button) {
		const WinPoint from = _region.getTopLeft();
		const WinPoint to = _button->_region.getTopLeft();

		vrtLine(220, 0x3FFF3FFF, offset->x + from.x, offset->y + from.y, offset->x + to.x, offset->y + to.y);
	}

	return CPhysicalObject::debugDraw(screen, offset);
}

// CActiveZone_clone (46FDA0)
CGameObject *CActiveZone::clone() {
	return new CActiveZone(*this);
}

} // End of namespace Lostpilots

} // End of namespace NGI

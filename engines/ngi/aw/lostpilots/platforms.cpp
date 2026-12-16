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
#include "ngi/messages.h"
#include "ngi/aw/lostpilots/framework.h"

// CFloatingPlatform, CMovingBlock, CMovingBlockSwitcher, CSynchItemStore, CSynchronizer(Ex)

namespace NGI {

namespace Lostpilots {

// the message kind of the objects
enum {
	kMsgObject = 17
};

// flags of CGameObject (+12)
enum {
	kFlagActive = 0x08,
	kFlagHidden = 0x400
};

// m_dwPlatformFlags (+528) of CFloatingPlatform and CMovingBlock
enum {
	kPlatformBack = 0x01,
	kPlatformDive = 0x02,
	kPlatformFixed = 0x04,
	kPlatformCarry = 0x08,
	kPlatformWaiting = 0x10,
	kPlatformPaused = 0x20,
	kPlatformFollow = 0x40,
	kPlatformArrived = 0x100
};

// the slot of the current item in a CFloatingPlatform (four path items, then the current)
enum {
	kCurrentItem = 4
};

static WinPoint posInt(CGameObject *object) {
	WinPoint p;

	object->getPosition(&p);

	return p;
}

static CFloatPoint toFloat(const LPPoint &p) {
	return CFloatPoint(p.x, p.y, p.z);
}

// Region_hitTest (451D00) of the region of the item at the position of the object
static bool hitItem(CGameObject *item, const LPPoint &pos) {
	const WinPoint p = toFloat(pos).toIntPoint();

	return item && item->_region.hitTest(p.x, p.y);
}

// the owner of a speed lock is the body of the platform
static int bodyOwner(PhysBody *body) {
	return (int)(intptr_t)body;
}

// PhysicalObject_setSpeedX (454790) of the carried object: speed, velocity as float bits, body
static void carryObject(CGameObject *object, float speed, double velocity, PhysBody *body) {
	CPhysicalObject *physical = dynamic_cast<CPhysicalObject *>(object);

	// guard: the original reads the physics members of any object
	if (!physical)
		return;

	const float velocityFloat = (float)velocity;
	int dir;

	memcpy(&dir, &velocityFloat, sizeof(dir));
	physical->setSpeedX(speed, dir, bodyOwner(body));
}

// the slider of a block runs along the axis to the current item
static void setBlockSpeed(CMovingBlock *block) {
	// guard: the original reads the current item without a test
	if (block->_curItemNum < 0 || (uint)block->_curItemNum >= block->_items.size())
		return;

	const CFloatPoint delta = toFloat(static_cast<CPhysicalObject *>(block->_items[block->_curItemNum])->getPos());
	CFloatPoint direction = delta.sub(toFloat(block->_curState._pos));

	direction.normalize();
	odeJointSetSliderParam(block->_slider, 2, (direction._y + direction._x) * block->_floatForce);
}

// ---- CFloatingPlatform ----

// CFloatingPlatform_ctor (46E100)
CFloatingPlatform::CFloatingPlatform() {
	_categoryBits = 512;
	_collideBits = -577;
}

// CFloatingPlatform_vf5 (46E2A0)
int CFloatingPlatform::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_aPathItems", _pathItems, flag);
		else
			Serializable_loadArray(node, "m_aPathItems", _pathItems, flag);
	}

	Serializable_float(node, save, "m_fFloatForce", _floatForce);
	Serializable_int(node, save, "m_nNumDiving", _numDiving);
	Serializable_int(node, save, "m_nIdSnd", _idSnd);
	Serializable_int(node, save, "m_nCurNum", _curNum);
	Serializable_int(node, save, "m_nCurItemNum", _curItemNum);
	Serializable_int(node, save, "m_dwPlatformFlags", _platformFlags);

	return _platformFlags;
}

// CFloatingPlatform_carryRider (47DA30): the line follows, what stands on it gets the speed
void CFloatingPlatform::carryRider(const CFloatPoint &force) {
	if (!_line)
		return;

	const WinPoint p = posInt(this);

	_line->moveBodyTo(p.x, p.y - 3);
	odeBodySetLinearVel(_line->_body, 0, 0, 0);

	if (_timer >= 0 && !(_platformFlags & kPlatformCarry))
		return;

	Common::Array<CGameObject *> found;

	_platformFlags &= ~kPlatformCarry;
	_timer = 100;

	WinRect rect;

	getRect(&rect);

	if (!getCurrentScene()->findObjectsInRect(rect, &found, nullptr, this))
		return;

	for (uint i = 0; i < found.size(); i++) {
		CGameObject *object = found[i];
		CPhysicalObject *physical = dynamic_cast<CPhysicalObject *>(object);

		// guard: the original reads the category of any object
		if ((object->_flags & kFlagActive) || _line == object || !physical || (physical->_categoryBits & 0x60))
			continue;

		WinRect objectRect;
		WinRect ownRect;

		CVisibleObject_getRect(object, &objectRect);
		getRect(&ownRect);

		if (objectRect.bottom < ownRect.bottom) {
			carryObject(object, (float)force._x, odeBodyGetLinearVel(_body)[0], _body);
			_platformFlags |= kPlatformCarry;
		}
	}
}

// CFloatingPlatform_vf23 (46E6E0)
int CFloatingPlatform::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	CFloatPoint force(0, 0, 0);

	if (!(_platformFlags & kPlatformFixed) && _items.size() > kCurrentItem && _items[kCurrentItem]) {
		CGameObject *item = _items[kCurrentItem];

		if (_platformFlags & kPlatformWaiting) {
			const WinPoint p = posInt(item);

			moveBodyTo(p.x, p.y);
		} else {
			const CFloatPoint origin = item->_region.getOrigin();
			CFloatPoint direction = origin.sub(toFloat(_curState._pos));

			direction.normalize();

			if (!(_platformFlags & kPlatformBack) && (_curItemNum == 2 || _curItemNum == 3))
				direction.scaleSelf(_floatForce);
			else
				direction.scaleSelf(5.0);

			const double *v = odeBodyGetLinearVel(_body);
			const CFloatPoint velocity(v[0], v[1], v[2]);

			force = direction.sub(velocity);
			force.scaleSelf(100.0);
			odeBodyAddForce(_body, force._x, force._y, 0.0);
		}
	}

	if (g_ngi->_gameVersion >= 200605) {
		carryRider(force);

		return 0;
	}

	if (_line) {
		const WinPoint p = posInt(this);

		_line->moveBodyTo(p.x, p.y - 3);
		odeBodySetLinearVel(_line->_body, 0, 0, 0);

		if (_timer < 0 || (_platformFlags & kPlatformCarry)) {
			Common::Array<CGameObject *> found; // the scratch array of the platform (516C28)

			_platformFlags &= ~kPlatformCarry;
			_timer = 300;

			WinRect rect;

			getRect(&rect);

			if (getCurrentScene()->findObjectsInRect(rect, &found, nullptr, this)) {
				for (uint i = 0; i < found.size(); i++) {
					CGameObject *object = found[i];
					CPhysicalObject *physical = dynamic_cast<CPhysicalObject *>(object);

					if (!(object->_flags & kFlagActive) && _line != object && physical && !(physical->_categoryBits & 0x60)) {
						carryObject(object, (float)force._x, odeBodyGetLinearVel(_body)[0], _body);
						_platformFlags |= kPlatformCarry;
					}
				}
			}
		}
	}

	return 0;
}

// CFloatingPlatform_vf8 (46EA80)
int CFloatingPlatform::update(int ms) {
	CPhysicalObject::update(ms);

	if (!(_platformFlags & kPlatformFixed) && _items.size() > kCurrentItem && _items[kCurrentItem]) {
		CGameObject *item = _items[kCurrentItem];

		if (hitItem(item, _curState._pos)) {
			static_cast<CPathItem *>(item)->setOccupied(this);

			if (static_cast<CPathItem *>(item)->isLeaveAllowed(0)) {
				_platformFlags &= ~kPlatformWaiting;
				static_cast<CPathItem *>(item)->onLeave(0);
				nextItem();
			} else {
				_platformFlags |= kPlatformWaiting;
			}
		}
	}

	_timer -= ms;

	return _timer;
}

// CFloatingPlatform_vf22 (46EB40)
int CFloatingPlatform::attachBody(PhysWorld *world) {
	int result = CPhysicalObject::attachBody(world);

	if (result != 0) {
		odeBodySetGravityMode(_body, 0);

		return 1;
	}

	return result;
}

// CFloatingPlatform_vf13 (46EB70)
int CFloatingPlatform::postLoad() {
	CPhysicalObject::postLoad();

	for (uint i = 0; i < _pathItems.size(); i++) {
		const int id = CMovementId_getId(static_cast<CMovementId *>(_pathItems[i]));

		if (id != 0)
			_items.push_back(Scene_getChildById(getCurrentScene(), id));
		else
			_items.push_back(nullptr);
	}

	// guard: the current item number is inside the items in the data
	CGameObject *current = _curItemNum >= 0 && (uint)_curItemNum < _items.size() ? _items[_curItemNum] : nullptr;

	_items.push_back(current);
	createLine();

	return 1;
}

// CFloatingPlatform_vf30 (46ED90): the helper line on top of the platform
int CFloatingPlatform::createLine() {
	if (_line)
		return 0;

	CLine *line = new CLine();

	_line = line;
	line->_categoryBits = _categoryBits;
	line->_collideBits = _collideBits | 2;
	line->setFlags(1025);

	LPRect rect;

	CRegion_getRcData(this, &rect);
	line->_contactDepth = (int)(rect.bottom - rect.top);

	CRegion_getRcData(this, &rect);
	const int right = (int)rect.right;
	CRegion_getRcData(this, &rect);
	line->setBounds((int)rect.left, 0, right, 0);
	line->_region.updateBounds();
	Scene_addChild(getCurrentScene(), line);

	const WinPoint p = posInt(this);

	line->moveBodyTo(p.x, p.y - 3);

	return 0;
}

// CFloatingPlatform_vf31 (46EF30)
int CFloatingPlatform::removeLine() {
	if (_line) {
		_line->removeFromProject();
		_line = nullptr;
	}

	return 0;
}

// CFloatingPlatform_vf29 (46EF50): the next path item
int CFloatingPlatform::nextItem() {
	// guard: the four items and the current one
	if (_items.size() <= kCurrentItem)
		return 0;

	CGameObject *current = _items[kCurrentItem];

	if (current == _items[2]) {
		const int curNum = _curNum;

		if (curNum == _numDiving && !(_platformFlags & kPlatformDive)) {
			startSound(_idSnd, 0);
			_platformFlags |= kPlatformBack;
			_curItemNum = 0;
			_curNum = 0;
			_collideBits &= ~0x20;
			_items[kCurrentItem] = _items[_curItemNum];

			return 0;
		}

		_curItemNum = 3;

		if (_numDiving != -1) {
			_curNum = curNum + 1;
			_items[kCurrentItem] = _items[_curItemNum];

			return 0;
		}
	} else if (current == _items[3]) {
		_curItemNum = 2;

		if (_curNum == 0) {
			_collideBits |= 0x20;
			_platformFlags &= ~kPlatformBack;
			_items[kCurrentItem] = _items[_curItemNum];

			return 0;
		}
	} else if (current == _items[0]) {
		_curItemNum = 1;
		_platformFlags &= ~kPlatformBack;
	} else {
		_curItemNum = 3;
		_platformFlags |= kPlatformBack;
	}

	_items[kCurrentItem] = _items[_curItemNum];

	return 0;
}

// CFloatingPlatform_vf9 (46F0A0)
int CFloatingPlatform::debugDraw(void *screen, WinPoint *offset) {
	const WinPoint pos = posInt(this);
	const Common::String text = Common::String::format("m_nCurNum = %d", _curNum);

	drawText(text.c_str(), offset->x + pos.x, offset->y + pos.y);

	return CPhysicalObject::debugDraw(screen, offset);
}

// CFloatingPlatform_vf6 (46F110)
int CFloatingPlatform::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject)
		return 0;

	switch (msg->_messageNum) {
	case 100:
		activate(msg->_param);

		return 1;
	case 107:
		return 1;
	case 111:
		removeLine();

		return 1;
	case 112:
		createLine();

		return 1;
	default:
		return 0;
	}
}

// ---- CMovingBlock ----

// CMovingBlock_ctor (47DC50)
CMovingBlock::CMovingBlock() {
	_curItemNum = 0;
	memset(&_feedback, 0, sizeof(_feedback));
	_moveRect.left = _moveRect.top = _moveRect.right = _moveRect.bottom = 0;
}

// CMovingBlock_vf13 (47DCB0)
int CMovingBlock::postLoad() {
	CPhysicalObject::postLoad();

	for (uint i = 0; i < _pathItems.size(); i++) {
		CGameObject *object = Scene_getChildById(getCurrentScene(), CMovementId_getId(static_cast<CMovementId *>(_pathItems[i])));

		if (object && isKindOf(object, "CPathItem"))
			_items.push_back(object);
	}

	const CFloatPoint axis = getItemDelta();

	odeJointSetSliderAxis(_slider, axis._x, axis._y, axis._z);
	odeJointSetSliderParam(_slider, 3, 1000.0);

	if (!_items.empty() && !(_platformFlags & kPlatformPaused)) {
		setBlockSpeed(this);
		startSound(_idSnd, 1);
	}

	if (_curItemNum >= 0 && (uint)_curItemNum < _items.size() && hitItem(_items[_curItemNum], _curState._pos))
		static_cast<CPathItem *>(_items[_curItemNum])->setOccupied(this);

	return 1;
}

// CMovingBlock_vf22 (47DEE0)
int CMovingBlock::attachBody(PhysWorld *world) {
	if (!CFloatingPlatform::attachBody(world))
		return 0;

	odeBodySetGravityMode(_body, 0);
	_slider = odeJointCreateSlider(world, nullptr);
	odeJointAttach(_slider, _body, nullptr);
	odeJointSetFeedback(_slider, &_feedback);

	return 1;
}

// CMovingBlock_attachObject (47DF50): the character that stands against the block is pushed away
int CMovingBlock::attachObject(CGameObject *object) {
	if (!isKindOf(object, "CCharacter"))
		return 0;

	double axis[4];

	odeJointGetSliderAxis(_slider, axis);

	WinRect object_rect;

	static_cast<CVisibleObject *>(object)->getRect(&object_rect);

	const int left = object_rect.left;
	const int top = object_rect.top;
	const int right = object_rect.right;
	const int bottom = object_rect.bottom;
	// CopyRect (the source is null) leaves the rectangle as it is: empty
	WinRect rect;

	rect.left = rect.top = rect.right = rect.bottom = 0;
	const int flags = object->_flags;
	bool hit = false;

	if (axis[0] != 0.0) {
		rect.top = top + 5;
		rect.bottom = bottom - 5;

		if (flags & 0x40) {
			if (flags & 0x80) {
				hit = true;
			} else {
				rect.left = right;
				rect.right = right + 1;
			}
		} else if (flags & 0x80) {
			rect.right = left;
			rect.left = left - 1;
		}
	} else if (axis[1] != 0.0) {
		rect.left = left + 5;
		rect.right = right - 5;

		if (flags & 0x20) {
			if (flags & 0x10) {
				hit = true;
			} else {
				rect.top = bottom;
				rect.bottom = bottom + 1;
			}
		} else if (flags & 0x10) {
			rect.bottom = top;
			rect.top = top - 1;
		}
	}

	if (!hit) {
		// IsRectEmpty
		if (rect.left >= rect.right || rect.top >= rect.bottom)
			return 0;

		CGameObject *found = getCurrentScene()->findObjectInRowOfCells(rect, nullptr, nullptr, -1);

		if (!found)
			return 0;

		if ((static_cast<CPhysicalObject *>(found)->_categoryBits & static_cast<CPhysicalObject *>(object)->_collideBits) == 0)
			return 0;
	}

	return static_cast<CCharacter *>(object)->takeDamage(10, 5);
}

// CMovingBlock_vf24 (47E120)
int CMovingBlock::onContact(CCollision *info) {
	if (_platformFlags & kPlatformPaused)
		return 0;

	if (!(_platformFlags & kPlatformFollow) && !(_flags & kFlagHidden)) {
		const CFloatPoint delta = getItemDelta();

		if (delta._x != 0.0)
			_platformFlags |= kPlatformCarry;
	}

	if (odeJointGetSliderParam(_slider, 2) == 0.0)
		return 0;

	if (_platformFlags & kPlatformArrived)
		return 0;

	const double *v = odeBodyGetLinearVel(_body);

	if (!(fabs(v[0]) < 0.01) || !(fabs(odeBodyGetLinearVel(_body)[1]) < 0.01)) {
		_contacts = 0;

		return 0;
	}

	_contacts++;

	if (_contacts == 0)
		return 0;

	calcMoveRect();

	WinRect other;
	WinRect common;

	static_cast<CVisibleObject *>(info->_other)->getRect(&other);

	if (!intersectRect(_moveRect, other, &common))
		return 0;

	attachObject(info->_other);
	_contacts = 0;

	return 0;
}

// CMovingBlock_vf23 (47E290)
int CMovingBlock::afterMove(int ms) {
	if (!(_platformFlags & kPlatformPaused) && (_platformFlags & kPlatformCarry)) {
		Common::Array<CGameObject *> found; // the scratch array of the platform (516C28)

		_platformFlags &= ~kPlatformCarry;

		WinRect rect;

		getRect(&rect);

		const int bottom = rect.top;

		getRect(&rect);

		const int right = rect.right;

		getRect(&rect);

		const int top = rect.top - 5;

		getRect(&rect);

		WinRect search;

		search.left = rect.left;
		search.top = top;
		search.right = right;
		search.bottom = bottom;

		if (getCurrentScene()->findObjectsInRect(search, &found, nullptr, this)) {
			for (uint i = 0; i < found.size(); i++) {
				CGameObject *object = found[i];
				CPhysicalObject *physical = dynamic_cast<CPhysicalObject *>(object);

				if (!(object->_flags & kFlagActive) && physical && (physical->_categoryBits & _collideBits)) {
					if (odeJointGetSliderParam(_slider, 2) != 0.0) {
						const PhysJointFeedback *feedback = odeJointGetFeedback(_slider);
						const double velocity = odeJointGetSliderParam(_slider, 2);

						carryObject(object, (float)feedback->_f1[0], velocity, _body);
						_platformFlags |= kPlatformCarry;
					}
				}
			}
		}
	}

	return CPhysicalObject::afterMove(ms);
}

// MovingBlock_update (47E400)
int CMovingBlock::update(int ms) {
	CPhysicalObject::update(ms);

	if (!(_platformFlags & kPlatformPaused) && _curItemNum >= 0 && (uint)_curItemNum < _items.size()) {
		CGameObject *item = _items[_curItemNum];

		if (hitItem(item, _curState._pos)) {
			static_cast<CPathItem *>(item)->setOccupied(this);

			if (_platformFlags & kPlatformFollow) {
				const WinPoint p = posInt(item);

				moveBodyTo(p.x, p.y);
			}

			if (static_cast<CPathItem *>(item)->isLeaveAllowed(0)) {
				_platformFlags = (_platformFlags & ~kPlatformWaiting) | kPlatformArrived;
				static_cast<CPathItem *>(item)->onLeave(0);
				nextItem();
			} else {
				_platformFlags |= kPlatformWaiting;
				odeJointSetSliderParam(_slider, 2, 0.0);
			}
		}

		if ((_platformFlags & kPlatformArrived) &&
				(fabs(odeBodyGetLinearVel(_body)[0]) >= 0.01 || fabs(odeBodyGetLinearVel(_body)[1]) >= 0.01))
			_platformFlags &= ~kPlatformArrived;
	}

	return 0;
}

// MovingBlock_nextItem (47E580)
int CMovingBlock::nextItem() {
	if (_curItemNum >= (int)_items.size() - 1)
		_curItemNum = 0;
	else
		_curItemNum++;

	setBlockSpeed(this);

	return 0;
}

// MovingBlock_pause (47E650)
void CMovingBlock::pause() {
	runQueue();
	_platformFlags |= kPlatformPaused;
	odeJointSetSliderParam(_slider, 2, 0.0);
}

// MovingBlock_resume (47E680)
void CMovingBlock::resume() {
	startSound(_idSnd, 1);
	_platformFlags &= ~kPlatformPaused;
	setBlockSpeed(this);
}

// MovingBlock_getItemDelta (47E750): the direction to the current item as (|dx|, |dy|) normalised
CFloatPoint CMovingBlock::getItemDelta() {
	CFloatPoint delta;

	// guard: the original reads the current item without a test
	if (_curItemNum < 0 || (uint)_curItemNum >= _items.size())
		return delta;

	CGameObject *item = _items[_curItemNum];
	const WinPoint itemPos = posInt(item);
	const WinPoint pos = posInt(this);

	delta._x = fabs((double)(itemPos.x - pos.x));
	delta._y = fabs((double)(itemPos.y - pos.y));
	delta.normalize();

	return delta;
}

// MovingBlock_calcMoveRect (47E7F0): the rectangle in which a character is carried
void CMovingBlock::calcMoveRect() {
	// guard: the original reads the current item without a test
	if (_curItemNum < 0 || (uint)_curItemNum >= _items.size())
		return;

	CGameObject *item = _items[_curItemNum];
	const WinPoint itemPos = posInt(item);
	WinRect rect;

	getRect(&rect);

	const WinPoint pos = posInt(this);

	if (pos.x == itemPos.x) {
		_moveRect.left = rect.left + 5;
		_moveRect.right = rect.right - 5;
	} else if (pos.x <= itemPos.x) {
		_moveRect.left = pos.x;
		_moveRect.right = rect.right + 40;
	} else {
		_moveRect.left = rect.left - 40;
		_moveRect.right = pos.x;
	}

	if (pos.y == itemPos.y) {
		_moveRect.top = rect.top + 5;
		_moveRect.bottom = rect.bottom - 5;
	} else if (pos.y <= itemPos.y) {
		_moveRect.top = pos.y;
		_moveRect.bottom = rect.bottom + 40;
	} else {
		_moveRect.top = rect.top - 40;
		_moveRect.bottom = pos.y;
	}
}

// MovingBlock_drawDebug (47E9E0)
int CMovingBlock::debugDraw(void *screen, WinPoint *offset) {
	calcMoveRect();

	WinRect rect = _moveRect;

	offsetRect(&rect, offset->x, offset->y);
	drawRectLines(14474240, rect);

	if (_curItemNum >= 0 && (uint)_curItemNum < _items.size()) {
		static_cast<CVisibleObject *>(_items[_curItemNum])->getRect(&rect);
		inflateRect(&rect, 5, 5);
		offsetRect(&rect, offset->x, offset->y);
		drawRectLines(14474240, rect);
	}

	return CPhysicalObject::debugDraw(screen, offset);
}

// MovingBlock_toggle (47EB90)
int CMovingBlock::activate(int invId) {
	if (_platformFlags & kPlatformPaused)
		resume();
	else
		pause();

	return 1;
}

// nullsub_1 (401A30)
int CMovingBlock::createLine() {
	return 0;
}

// nullsub_1 (401A30)
int CMovingBlock::removeLine() {
	return 0;
}

// ---- CMovingBlockSwitcher ----

// MovingBlockSwitcher_serialize (4865B0)
int CMovingBlockSwitcher::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwSwitcherFlags", _switcherFlags);

	if (save) {
		Serializable_saveIntArray(node, "m_aIdItems", _idItems);

		return _switcherFlags;
	}

	GameVar *ids = Serializable_findMember(node, "m_aIdItems");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_idItems.push_back(child->getAttrAsInt("nId"));
	}

	return _switcherFlags;
}

// MovingBlockSwitcher_postLoad (486870)
int CMovingBlockSwitcher::postLoad() {
	for (uint i = 0; i < _idItems.size(); i++) {
		CGameObject *object = Scene_getChildById(getCurrentScene(), _idItems[i]);

		if (object && isKindOf(object, "CPathItem"))
			_items.push_back(object);
	}

	return 1;
}

// MovingBlockSwitcher_onMessage (486A80)
int CMovingBlockSwitcher::handleMessage(Command *msg, int parId) {
	if ((_switcherFlags & 4) || msg->_cmd != kMsgObject || msg->_messageNum != 100)
		return 0;

	_switcherFlags |= 4;

	return 1;
}

// MovingBlockSwitcher_update (486AD0)
int CMovingBlockSwitcher::update(int ms) {
	if (_switcherFlags & 4) {
		bool all = true;

		for (uint i = 0; i < _items.size(); i++) {
			CGameObject *occupant = static_cast<CPathItem *>(_items[i])->_occupied;

			if (occupant && isKindOf(occupant, "CMovingBlock")) {
				if (_switcherFlags & 1)
					static_cast<CMovingBlock *>(occupant)->pause();
				else if (_switcherFlags & 2)
					static_cast<CMovingBlock *>(occupant)->resume();
			} else {
				all = false;
			}
		}

		if (all) {
			_switcherFlags &= ~4;

			if (_switcherFlags & 1)
				_switcherFlags = (_switcherFlags & ~3) | 2;
			else if (_switcherFlags & 2)
				_switcherFlags = (_switcherFlags & ~3) | 1;
		}
	}

	return 0;
}

// ---- CSynchItemStore ----

// SynchItemStore_serialize (47F860)
int CSynchItemStore::serialize(GameVar *node, int save, int flag) {
	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_apSynItemIds", _synItemIds, flag);
		else
			Serializable_loadArray(node, "m_apSynItemIds", _synItemIds, flag);
	}

	Serializable_int(node, save, "m_nCurrentSynchItem", _currentSynch);

	return _currentSynch;
}

// SynchItemStore_resolveItems (47FB20)
int CSynchItemStore::resolveItems() {
	for (uint i = 0; i < _synItemIds.size(); i++) {
		CGameObject *object = Scene_getChildById(getCurrentScene(), CMovementId_getId(static_cast<CMovementId *>(_synItemIds[i])));

		if (!object || !isKindOf(object, "CPathItem") || !(static_cast<CPathItem *>(object)->_pathItemFlags & 1))
			return 0;

		_items.push_back(object);
	}

	return 1;
}

// SynchItemStore_nextItem (47FD00)
void CSynchItemStore::nextItem() {
	if (_currentSynch >= (int)_items.size() - 1)
		_currentSynch = 0;
	else
		_currentSynch++;
}

// SynchItemStore_getCurrentItem (47FD20)
CGameObject *CSynchItemStore::getCurrentItem() {
	// guard: the store has its items
	if (_currentSynch < 0 || (uint)_currentSynch >= _items.size())
		return nullptr;

	return _items[_currentSynch];
}

// SynchItemStore_setCurrent (47FD30)
int CSynchItemStore::setCurrent(CGameObject *item) {
	const int count = _items.size();

	if (count > 0 && item == _items[count - 1]) {
		_currentSynch = count - 1;

		return 1;
	}

	for (int i = 0; i < count; i++) {
		if (item == _items[i]) {
			_currentSynch = i;

			return 1;
		}
	}

	return 0;
}

// ---- CSynchronizer ----

// Synchronizer_serialize (47FF20)
int CSynchronizer::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_apSynItems", _synItems, flag);
		else
			Serializable_loadArray(node, "m_apSynItems", _synItems, flag);
	}

	Serializable_int(node, save, "m_dwSynchFlags", _synchFlags);

	return _synchFlags;
}

// Synchronizer_postLoad (480230)
int CSynchronizer::postLoad() {
	for (uint i = 0; i < _synItems.size(); i++) {
		if (static_cast<CSynchItemStore *>(_synItems[i])->resolveItems() != 1)
			return 0;
	}

	return 1;
}

// the current item of every store may leave and every store goes on
static void releaseStores(Common::Array<CSerializable *> &stores) {
	for (uint i = 0; i < stores.size(); i++) {
		CSynchItemStore *store = static_cast<CSynchItemStore *>(stores[i]);

		static_cast<CPathItem *>(store->getCurrentItem())->setCanLeave();
		store->nextItem();
	}
}

// Synchronizer_update (480270)
int CSynchronizer::update(int ms) {
	if (_synchFlags & 1)
		return 0;

	for (uint i = 0; i < _synItems.size(); i++) {
		if (static_cast<CPathItem *>(static_cast<CSynchItemStore *>(_synItems[i])->getCurrentItem())->isReady() != 1)
			return 0;
	}

	releaseStores(_synItems);

	return 0;
}

// Synchronizer_drawDebug (480300)
int CSynchronizer::debugDraw(void *screen, WinPoint *offset) {
	if (!(_synchFlags & 1)) {
		for (uint i = 0; i < _synItems.size(); i++) {
			CGameObject *item = static_cast<CSynchItemStore *>(_synItems[i])->getCurrentItem();
			WinRect rect;

			static_cast<CVisibleObject *>(item)->getRect(&rect);
			inflateRect(&rect, 10, 10);
			offsetRect(&rect, offset->x, offset->y);
			drawRectLines(56540, rect);
		}
	}

	return 0;
}

// Synchronizer_onMessage (480430)
int CSynchronizer::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 100)
		return 0;

	toggle(0);

	return 1;
}

// Synchronizer_toggle (480460)
int CSynchronizer::toggle(int flag) {
	if (_synchFlags & 1)
		_synchFlags &= ~1;
	else
		_synchFlags |= 1;

	return 1;
}

// ---- CSynchronizerEx ----

// SynchronizerEx_serialize (480640)
int CSynchronizerEx::serialize(GameVar *node, int save, int flag) {
	CSynchronizer::serialize(node, save, flag);

	Serializable_int(node, save, "m_nCorrectFlags", _correctFlags);

	if (save) {
		Serializable_saveIntArray(node, "m_anIdPlatforms", _idPlatforms);

		return _correctFlags;
	}

	GameVar *ids = Serializable_findMember(node, "m_anIdPlatforms");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_idPlatforms.push_back(child->getAttrAsInt("nId"));
	}

	return _correctFlags;
}

// SynchronizerEx_postLoad (480900)
int CSynchronizerEx::postLoad() {
	if (!CSynchronizer::postLoad())
		return 0;

	for (uint i = 0; i < _idPlatforms.size(); i++)
		_platforms.push_back(Scene_getChildById(getCurrentScene(), _idPlatforms[i]));

	return 1;
}

// SynchronizerEx_onMessage (480AF0)
int CSynchronizerEx::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 107)
		return 0;

	checkCorrectFlags(msg->_param);

	return 1;
}

// SynchronizerEx_platformsInPlace (480C10)
int CSynchronizerEx::platformsInPlace() {
	for (uint i = 0; i < _synItems.size() && i < _platforms.size(); i++) {
		CFloatingPlatform *platform = static_cast<CFloatingPlatform *>(_platforms[i]);

		// guard: the platform has its items
		if (!platform || platform->_items.size() <= kCurrentItem ||
				!static_cast<CSynchItemStore *>(_synItems[i])->setCurrent(platform->_items[kCurrentItem]))
			return 0;
	}

	return 1;
}

// SynchronizerEx_checkCorrectFlags (480C70)
void CSynchronizerEx::checkCorrectFlags(int flags) {
	if (flags & _correctFlags) {
		_synchFlags |= 2;
	} else {
		_synchFlags = (_synchFlags & ~3) | 1;

		for (uint i = 0; i < _synItems.size(); i++) {
			CSynchItemStore *store = static_cast<CSynchItemStore *>(_synItems[i]);

			for (uint k = 0; k < store->_items.size(); k++) {
				static_cast<CPathItem *>(store->getCurrentItem())->setCanLeave();
				store->nextItem();
			}
		}
	}
}

// SynchronizerEx_update (480B20)
int CSynchronizerEx::update(int ms) {
	CSynchronizer::update(ms);

	if (_synchFlags & 2) {
		for (uint i = 0; i < _synItems.size(); i++) {
			CSynchItemStore *store = static_cast<CSynchItemStore *>(_synItems[i]);

			for (uint k = 0; k < store->_items.size(); k++) {
				static_cast<CPathItem *>(store->getCurrentItem())->setCanLeave();
				store->nextItem();
			}
		}

		if (platformsInPlace() == 1) {
			for (uint i = 0; i < _synItems.size(); i++) {
				CSynchItemStore *store = static_cast<CSynchItemStore *>(_synItems[i]);

				for (uint k = 0; k < store->_items.size(); k++) {
					static_cast<CPathItem *>(store->getCurrentItem())->onLeave(0);
					store->nextItem();
				}
			}

			_synchFlags &= ~3;
		}
	}

	return 0;
}

// the current item of CFloatingPlatform: the fifth entry of +504 (kCurrentItem of platforms.cpp)
CGameObject *CFloatingPlatform_getCurrentItem(CFloatingPlatform *platform) {
	return platform->_items.size() > 4 ? platform->_items[4] : nullptr;
}

} // End of namespace Lostpilots

} // End of namespace NGI

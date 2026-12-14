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
#include "ngi/aw/lostpilots/framework.h"

// CLift and its family

namespace NGI {

namespace Lostpilots {

// the message kind of the objects
enum {
	kMsgObject = 17,
	kMsgKeyDown = 36
};

// the keys that start a lift: up and down
enum {
	kKeyUp = 3,
	kKeyDown = 4
};

// m_dwLiftFlags (+520)
enum {
	kLiftMoving = 0x01,
	kLiftWaiting = 0x04,
	kLiftAtTop = 0x08,
	kLiftAtBottom = 0x10,
	kLiftReturned = 0x20
};

// the slider of the lift: pixels to metres
static const double kInv70 = 0.014285714285714285;

static WinPoint posInt(CGameObject *object) {
	WinPoint p;

	object->getPosition(&p);

	return p;
}

// Region_hitTest (451D00) of the region of the item at the position of the lift
static bool hitItem(CGameObject *item, const LPPoint &pos) {
	const WinPoint p = CFloatPoint(pos.x, pos.y, pos.z).toIntPoint();

	return item && item->_region.hitTest(p.x, p.y);
}

// ---- CLift ----

// CLift_ctor (4779E0)
CLift::CLift() {
	_categoryBits = 1;
	_collideBits = -73;
}

// CLift_vf5 (477B70)
int CLift::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_aPathItems", _pathItems, flag);
		else
			Serializable_loadArray(node, "m_aPathItems", _pathItems, flag);
	}

	Serializable_float(node, save, "m_fFloatForce", _floatForce);
	Serializable_int(node, save, "m_nIdStartSnd", _idStartSnd);
	Serializable_int(node, save, "m_nIdCycledSnd", _idCycledSnd);
	Serializable_int(node, save, "m_nIdStopSnd", _idStopSnd);

	return _idStopSnd;
}

CGameObject *&CLift::currentItem() {
	static CGameObject *none;

	// guard: the lift has no stops before it is loaded
	if (_curItem < 0 || (uint)_curItem >= _items.size()) {
		none = nullptr;

		return none;
	}

	return _items[_curItem];
}

// CLift_getPathItem (478590)
CGameObject *CLift::getPathItem(int role) {
	for (uint i = 0; i < _pathItems.size(); i++) {
		if (static_cast<CMovementId *>(_pathItems[i])->_idName == role)
			return _items[i];
	}

	return nullptr;
}

// the y of the item against the base of the lift, in metres
static double itemSlider(CLift *lift, CGameObject *item) {
	// guard: the original reads the position of the item without a test
	const int y = item ? posInt(item).y : lift->_baseY;

	return (double)(y - lift->_baseY) * kInv70;
}

// CLift_vf13 (477F30)
int CLift::postLoad() {
	CPhysicalObject::postLoad();

	for (uint i = 0; i < _pathItems.size(); i++) {
		const int id = CMovementId_getId(static_cast<CMovementId *>(_pathItems[i]));

		if (id != 0)
			_items.push_back(Scene_getChildById(getCurrentScene(), id));
		else
			_items.push_back(nullptr);
	}

	_curItem = _items.size();

	// guard: the original reads the first item of an empty array
	_items.push_back(_items.empty() ? nullptr : _items[0]);
	_baseY = posInt(this).y;
	_slider = odeJointCreateSlider(getCurrentScene()->_world, nullptr);
	odeJointAttach(_slider, _body, nullptr);
	odeJointSetSliderAxis(_slider, 0.0, 1.0, 0.0);
	odeJointSetSliderParam(_slider, 0, itemSlider(this, getPathItem(0)));

	if (_liftFlags & kLiftMoving) {
		odeJointSetSliderParam(_slider, 1, itemSlider(this, getPathItem(1)));
		startSound(_idCycledSnd, 1);
	} else {
		odeJointSetSliderParam(_slider, 1, 0.0);
	}

	return 1;
}

// CLift_vf15 (478130)
int CLift::restartSound() {
	const int result = _liftFlags & kLiftMoving;

	if (result) {
		runQueue();

		return startSound(_idCycledSnd, 1);
	}

	return result;
}

// CLift_vf23 (478160)
int CLift::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	if ((_liftFlags & kLiftMoving) && currentItem()) {
		const CFloatPoint origin = currentItem()->_region.getOrigin();
		CFloatPoint direction = origin.sub(CFloatPoint(_curState._pos.x, _curState._pos.y, _curState._pos.z));

		direction.normalize();
		direction.scaleSelf(_floatForce);

		const double *v = odeBodyGetLinearVel(_body);
		const CFloatPoint velocity(v[0], v[1], v[2]);
		CFloatPoint force = direction.sub(velocity);

		force.scaleSelf(100.0);
		odeBodyAddForce(_body, force._x, force._y, 0.0);
	}

	return 0;
}

// CLift_vf9 (4782F0)
int CLift::debugDraw(void *screen, WinPoint *offset) {
	WinRect rect;

	getRect(&rect);
	rect.top -= 30;
	offsetRect(&rect, offset->x, offset->y);
	drawRectLines(14474240, rect);

	for (uint i = 0; i < _items.size(); i++) {
		// guard: an item that is not in the scene
		if (!_items[i])
			continue;

		const WinPoint from = _region.getTopLeft();
		const WinPoint to = _items[i]->_region.getTopLeft();

		vrtLine(200, 0xFFFFFFFF, offset->x + from.x, offset->y + from.y, offset->x + to.x, offset->y + to.y);
	}

	return CPhysicalObject::debugDraw(screen, offset);
}

// CLift_checkArrived (478470)
void CLift::checkArrived() {
	if (currentItem() == getPathItem(1)) {
		_liftFlags = (_liftFlags & 0xE7) | kLiftAtTop;

		if (getPathItem(2) != nullptr)
			currentItem() = getPathItem(2);
		else
			currentItem() = getPathItem(0);
	} else if (currentItem() == getPathItem(0)) {
		_liftFlags = (_liftFlags & 0xFFFFFFE7) | kLiftAtBottom;

		if (getPathItem(2) != nullptr)
			currentItem() = getPathItem(2);
		else
			currentItem() = getPathItem(1);
	} else if (_liftFlags & kLiftAtBottom) {
		currentItem() = getPathItem(1);
	} else if (_liftFlags & kLiftAtTop) {
		currentItem() = getPathItem(0);
	}
}

// CLift_nextStopUp (4785D0)
CGameObject *CLift::nextStopUp() {
	if (currentItem() == getPathItem(1)) {
		if (getPathItem(2) != nullptr)
			return getPathItem(2);
	} else if (currentItem() == getPathItem(0)) {
		return currentItem();
	}

	return getPathItem(0);
}

// CLift_nextStopDown (478640)
CGameObject *CLift::nextStopDown() {
	CGameObject *item = currentItem();

	if (item == getPathItem(1))
		return item;

	if (currentItem() == getPathItem(0) && getPathItem(2) != nullptr)
		return getPathItem(2);

	return getPathItem(1);
}

// CLift_startUp (4786B0)
void CLift::startUp() {
	_liftFlags |= kLiftMoving;
	currentItem() = nextStopUp();
	odeJointSetSliderParam(_slider, 1, itemSlider(this, getPathItem(1)));
	runQueue();
	startSound(_idStartSnd, 0);
	startSound(_idCycledSnd, 1);
}

// CLift_startDown (478750)
void CLift::startDown() {
	_liftFlags |= kLiftMoving;
	currentItem() = nextStopDown();
	odeJointSetSliderParam(_slider, 1, itemSlider(this, getPathItem(1)));
	runQueue();
	startSound(_idStartSnd, 0);
	startSound(_idCycledSnd, 1);
}

// CLift_stop (4787F0)
void CLift::stop() {
	_liftFlags &= ~kLiftMoving;
	odeJointSetSliderParam(_slider, 1, (double)(posInt(this).y - _baseY) * kInv70);
	runQueue();
	startSound(_idStopSnd, 0);
}

// CLift_startToItem1 (478860)
void CLift::startToItem1() {
	_liftFlags |= kLiftMoving;
	odeJointSetSliderParam(_slider, 1, itemSlider(this, getPathItem(1)));
	runQueue();
	startSound(_idStartSnd, 0);
	startSound(_idCycledSnd, 1);
}

// CLift_hasObjectAbove (4788F0)
bool CLift::hasObjectAbove() {
	WinRect rect;

	getRect(&rect);
	rect.top -= 30;

	return getCurrentScene()->findObjectInRowOfCells(rect, "CHero", nullptr, -1) != nullptr;
}

// CLift_getHeroOnLift (478940)
bool CLift::getHeroOnLift() {
	WinRect rect;

	getRect(&rect);
	rect.top -= 30;

	CScene *scene = getCurrentScene();

	if (!scene)
		return false;

	CGameObject *hero = Scene_getCurrentHero(scene);

	if (!hero)
		return false;

	WinRect heroRect;
	WinRect common;

	static_cast<CVisibleObject *>(hero)->getRect(&heroRect);

	return intersectRect(rect, heroRect, &common);
}

// ---- CControlledLift ----

// CControlledLift_vf5 (478AA0)
int CControlledLift::serialize(GameVar *node, int save, int flag) {
	return CLift::serialize(node, save, flag);
}

// CControlledLift_vf8 (478AC0)
int CControlledLift::update(int ms) {
	if (hitItem(currentItem(), _curState._pos) && (_liftFlags & kLiftMoving))
		stop();

	return CPhysicalObject::update(ms);
}

// the hero on the lift starts it with the up and down keys
static int handleKeys(CLift *lift, Command *msg) {
	if (!(lift->_liftFlags & kLiftMoving) && lift->getHeroOnLift() && msg->_cmd == kMsgObject &&
			msg->_messageNum == kMsgKeyDown) {
		if (msg->_param == kKeyUp) {
			lift->startUp();

			return 1;
		}

		if (msg->_param == kKeyDown) {
			lift->startDown();

			return 1;
		}
	}

	return 0;
}

// CWaitedLift_vf6 (479350)
int CControlledLift::handleMessage(Command *msg, int parId) {
	return handleKeys(this, msg);
}

// ---- CAutoLift ----

// CAutoLift_vf5 (478C10)
int CAutoLift::serialize(GameVar *node, int save, int flag) {
	CLift::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwLiftFlags", _liftFlags);

	return _liftFlags;
}

// CAutoLift_vf8 (478C80)
int CAutoLift::update(int ms) {
	if (hitItem(currentItem(), _curState._pos)) {
		static_cast<CPathItem *>(currentItem())->setOccupied(this);

		if (static_cast<CPathItem *>(currentItem())->isLeaveAllowed(0)) {
			static_cast<CPathItem *>(currentItem())->onLeave(0);
			checkArrived();
		}
	}

	return CPhysicalObject::update(ms);
}

// CAutoLift_vf6 (478D20)
int CAutoLift::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject)
		return 0;

	if (msg->_messageNum == kMsgKeyDown) {
		if (!(_liftFlags & kLiftMoving) && getHeroOnLift()) {
			if (msg->_param == kKeyUp) {
				startUp();

				return 1;
			}

			if (msg->_param == kKeyDown) {
				startDown();

				return 1;
			}
		}

		return 0;
	}

	if (msg->_messageNum != 100)
		return 0;

	if (_liftFlags & kLiftMoving)
		stop();
	else
		startToItem1();

	return 1;
}

// ---- CAutoReturnedLift ----

// CAutoReturnedLift_vf5 (478EA0)
int CAutoReturnedLift::serialize(GameVar *node, int save, int flag) {
	CLift::serialize(node, save, flag);

	Serializable_int(node, save, "m_nNameRetItem", _nameRetItem);

	return _nameRetItem;
}

// CAutoReturnedLift_vf8 (478F10)
int CAutoReturnedLift::update(int ms) {
	if (!hitItem(currentItem(), _curState._pos))
		return CPhysicalObject::update(ms);

	if (_nameRetItem != -1) {
		CGameObject *item = currentItem();

		if (item == getPathItem(_nameRetItem)) {
			checkArrived();
			_liftFlags |= kLiftReturned;

			return CPhysicalObject::update(ms);
		}

		if (item == _items[0] && (_liftFlags & kLiftReturned) && (_liftFlags & kLiftMoving)) {
			stop();
			_liftFlags &= ~kLiftReturned;

			return CPhysicalObject::update(ms);
		}

		if (!(_liftFlags & kLiftMoving))
			return CPhysicalObject::update(ms);

		checkArrived();

		return CPhysicalObject::update(ms);
	}

	if (currentItem() != _items[0]) {
		checkArrived();

		return CPhysicalObject::update(ms);
	}

	if (_liftFlags & kLiftMoving)
		stop();

	return CPhysicalObject::update(ms);
}

// CWaitedLift_vf6 (479350)
int CAutoReturnedLift::handleMessage(Command *msg, int parId) {
	return handleKeys(this, msg);
}

// ---- CEmptyReturnedLift ----

// CEmptyReturnedLift_vf8 (4790E0)
int CEmptyReturnedLift::update(int ms) {
	if (hitItem(currentItem(), _curState._pos)) {
		if (currentItem() != _items[0] && !hasObjectAbove()) {
			checkArrived();
			startToItem1();

			return CPhysicalObject::update(ms);
		}

		if (_liftFlags & kLiftMoving)
			stop();
	}

	return CPhysicalObject::update(ms);
}

// CWaitedLift_vf6 (479350)
int CEmptyReturnedLift::handleMessage(Command *msg, int parId) {
	return handleKeys(this, msg);
}

// ---- CWaitedLift ----

// CControlledLift_vf5 (478AA0)
int CWaitedLift::serialize(GameVar *node, int save, int flag) {
	return CLift::serialize(node, save, flag);
}

// CWaitedLift_ctor (479220)
CWaitedLift::CWaitedLift() {
	_liftFlags = 1;
}

// CWaitedLift_vf8 (479270)
int CWaitedLift::update(int ms) {
	if (_liftFlags & kLiftWaiting) {
		if (!hasObjectAbove()) {
			_liftFlags &= ~kLiftWaiting;
			startToItem1();
		}
	} else if (hasObjectAbove()) {
		_liftFlags |= kLiftWaiting;
		stop();
	}

	if (hitItem(currentItem(), _curState._pos)) {
		if (!(_liftFlags & kLiftWaiting)) {
			checkArrived();

			return CPhysicalObject::update(ms);
		}

		if (_liftFlags & kLiftMoving)
			stop();
	}

	return CPhysicalObject::update(ms);
}

// CWaitedLift_vf6 (479350)
int CWaitedLift::handleMessage(Command *msg, int parId) {
	return handleKeys(this, msg);
}

} // End of namespace Lostpilots

} // End of namespace NGI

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
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/render.h"

namespace NGI {

namespace Lostpilots {

// The vertex buffer at 516870 that CSwPool_vf18 draws
static DxVertex g_poolVertices[4];

// CSwPool_ctor (475050)
// +452 = -1 is a member of CPhysicalObject
CSwPool::CSwPool() {
}

// CSwPool_dtor (475180)
CSwPool::~CSwPool() {
	_texture.reset();

	for (uint i = 0; i < _fishes.size(); i++)
		delete _fishes[i];
}

// CSwPool_vf5 (475290)
int CSwPool::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nMaxDepth", _maxDepth);
	Serializable_int(node, save, "m_nMinDepth", _minDepth);
	Serializable_float(node, save, "m_fFillingSpeed", _fillingSpeed);
	Serializable_int(node, save, "m_dwSwPoolFlags", _swPoolFlags);
	Serializable_int(node, save, "m_nAttackHitpoints", _attackHitpoints);
	Serializable_int(node, save, "m_nAttackDelay", _attackDelayMax);
	Serializable_int(node, save, "m_nIdSwimmingWall", _idSwimmingWall);

	if (save) {
		Serializable_saveIntArray(node, "m_aIdPlatforms", _idPlatforms);
	} else {
		GameVar *platforms = findSubVar(node, "IntArray", "m_aIdPlatforms");

		if (platforms) {
			for (GameVar *child = platforms->_subVars; child; child = child->_nextVarObj)
				_idPlatforms.push_back(child->getAttrAsInt("nId"));
		}
	}

	Serializable_int(node, save, "m_nIdUp", _idUp);
	Serializable_int(node, save, "m_nIdDown", _idDown);
	Serializable_string(node, save, "m_sFile", _file);

	if (flag && save) {
		Serializable_saveMember(node, "m_SrcFish", &_fishRef, flag);
	} else if (flag) {
		GameVar *fish = findSubVar(node, "Fish", "m_SrcFish");

		if (fish)
			_fishRef.serialize(fish, 0, flag);
	}

	Serializable_int(node, save, "m_nNumFishes", _numFishes);
	Serializable_int(node, save, "m_nMinTimeCross", _minTimeCross);
	Serializable_int(node, save, "m_nMaxTimeCross", _maxTimeCross);
	_categoryBits = 32;

	return _maxTimeCross;
}

// CSwPool_vf6 (4758E0)
int CSwPool::handleMessage(Command *msg, int flag) {
	if (msg->_cmd == 17) {
		if (msg->_messageNum == 100) {
			activate(0);

			return 1;
		}

		if (msg->_messageNum == 107) {
			setFlags(msg->_param);

			return 1;
		}
	}

	return 0;
}

// CSwPool_randomPointInWater (475920)
WinPoint CSwPool::randomPointInWater() {
	WinRect rect;

	getRect(&rect);

	const int x = randomRange(rect.right - 30, rect.left + 30);
	const int top = (_swPoolFlags & 8) ? rect.bottom - _minDepth : rect.top;
	const int y = randomRange(rect.bottom - 30, top);
	WinPoint point;

	point.x = x;
	point.y = y;

	return point;
}

// CSwPool_steerFish (4759D0): the fish swims to a new point, the time for the way is random
void CSwPool::steerFish(int index) {
	const WinPoint target = randomPointInWater();
	CFish *fish = _fishes[index];
	WinRect rect;

	getRect(&rect);
	const int width = rect.right - rect.left;
	WinPoint position;

	fish->getPosition(&position);

	const double distance = dist2d(position, target);
	const int time = randomRange(_maxTimeCross, _minTimeCross);

	fish->setTarget(Common::Point(target.x, target.y), (int)((double)time * distance / (double)width));
}

// CSwPool_vf21 (475D10): the next state of the water level
int CSwPool::activate(int flag) {
	const int flags = _swPoolFlags;

	if ((flags & 2) || (flags & 0x20))
		_swPoolFlags = 4;
	else if (flags & 8)
		_swPoolFlags = 32;
	else if ((flags & 1) || (flags & 0x10))
		_swPoolFlags = 8;
	else if (flags & 4)
		_swPoolFlags = 16;

	for (uint i = 0; i < _fishes.size(); i++)
		steerFish(i);

	_swPoolFlags |= 0x40;

	return 1;
}

// CSwPool_setFlags (476590)
void CSwPool::setFlags(int flags) {
	_swPoolFlags = flags | 0x40;

	for (uint i = 0; i < _fishes.size(); i++)
		steerFish(i);
}

// CSwPool_syncChild (4765D0): the child object follows the top of the pool
void CSwPool::syncChild() {
	if (_child) {
		WinRect rect;

		getRect(&rect);

		const int top = rect.top;
		WinPoint position;

		_child->getPosition(&position);
		_child->_region._pos._z = 0.0;
		_child->_region._pos._x = (double)position.x;
		_child->_region._pos._y = (double)top;
	}
}

// CSwPool_vf16 (476190)
int CSwPool::load() {
	if (_texture)
		return 1;

	_texture = dxCreateTextureFromFile(_file);

	return _texture ? 1 : 0;
}

// CSwPool_drawQuad (4762C0): the quad of the region at the offset
void CSwPool::drawQuad(float x, float y) {
	const CFloatRect rect = _region.getWorldPointRect();

	dxQuad(g_poolVertices, (float)(x + rect._left), (float)(y + rect._top), (float)(x + rect._right), (float)(y + rect._bottom), 0.0f, 0.0f, 1.0f, 1.0f);
}

// CSwPool_vf18 (476470): the fish, then the water
int CSwPool::draw(void *screen, const WinPoint *offset) {
	if (!_texture)
		load();

	for (uint i = 0; i < _fishes.size(); i++)
		_fishes[i]->draw(screen, offset);

	drawQuad((float)offset->x, (float)offset->y);

	if (_texture)
		dxDrawStrip(*_texture, g_poolVertices);

	return CVisibleObject::draw(screen, offset);
}

// CSwPool_updateGeom (475DC0): the box of the water, in metres
void CSwPool::updateGeom() {
	CFloatRect rect = _region.getWorldPointRect();

	odeGeomSetPosition(_geom, (rect._left + rect._right) * 0.007142857142857143,
			(rect._top + rect._bottom) * 0.007142857142857143, 0.0);

	rect = _region.getWorldPointRect();

	odeGeomBoxSetLengths(_geom, (rect._right - rect._left) * 0.01428571428571429,
			(rect._bottom - rect._top) * 0.01428571428571429, 1.0);
}

// CSwPool_vf8 (475A80)
int CSwPool::update(int ms) {
	CFloatRect rect = _region._data;

	for (uint i = 0; i < _fishes.size(); i++) {
		_fishes[i]->update(ms);

		if (_fishes[i]->isActive())
			steerFish(i);
	}

	if (_swPoolFlags & 4) {
		const double depth = (double)_maxDepth;

		if (depth > rect._bottom - rect._top) {
			rect._top = rect._top - (double)(uint)ms * _fillingSpeed;
			_region._data = rect;
		} else {
			_swPoolFlags = (_swPoolFlags & 0xFFFFFFBA) | 0x41;
			rect._top = rect._bottom - depth;
		}

		updateGeom();
		syncChild();
	} else if (_swPoolFlags & 8) {
		const double depth = (double)_minDepth;

		if (rect._bottom - rect._top > depth) {
			rect._top = (double)(uint)ms * _fillingSpeed + rect._top;
			_region._data = rect;
		} else {
			_swPoolFlags = (_swPoolFlags & 0xFFFFFFB5) | 0x42;
			rect._top = rect._bottom - depth;
		}

		updateGeom();
		syncChild();
	}

	if (_swPoolFlags & 0x40) {
		_swPoolFlags &= ~0x40;

		for (uint i = 0; i < _idPlatforms.size(); i++) {
			Command *cmd = new Command(0, 17, 107, 0, 0, 0, 1, 0, 0, 0);

			cmd->_param = _swPoolFlags;
			cmd->_excFlags |= 3;
			cmd->_parentId = static_cast<int16>(_idPlatforms[i]);
			cmd->postMessage();
		}
	}

	if (_attackTimer > 0)
		_attackTimer -= ms;

	if (_attackTimer <= 0) {
		WinRect bounds = _region.getBoundsRect();

		bounds.top += 3;
		Scene_moveObjectChecked(getCurrentScene(), bounds, nullptr, _attackHitpoints, 4, 2);
		_attackTimer += _attackDelayMax;
	}

	return CPhysicalObject::update(ms);
}

// CSwPool_vf13 (475FC0): the swimming wall, the child objects and the fish
int CSwPool::postLoad() {
	CScene *scene = getCurrentScene();

	if (_idSwimmingWall) {
		CPhysicalObject *wall = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _idSwimmingWall));
		PhysJoint *slider = odeJointCreateSlider(scene->_world, nullptr);

		// guard: the original reads the wall without a test
		if (wall)
			odeJointAttach(slider, wall->_body, nullptr);

		odeJointSetSliderAxis(slider, 0.0, 1.0, 0.0);
	}

	if (_idUp)
		_child = Scene_getChildById(scene, _idUp);

	if (_idDown)
		_child2 = Scene_getChildById(scene, _idDown);

	for (int i = 0; i < _numFishes; i++) {
		_fishes.push_back(new CFish(_fishRef));
		_fishes[i]->postLoad();

		const WinPoint point = randomPointInWater();

		_fishes[i]->setPosition(point.x, point.y);
		steerFish(i);
	}

	return 1;
}

// CSwPool_vf17 (4761B0): the texture goes
int CSwPool::unload() {
	_texture.reset();

	return 0;
}

// CSwPool_vf28 (476140): the rectangle, not lower than the full depth
void *CSwPool::getGridRect(void *outPtr) {
	WinRect rect;

	getRect(&rect);

	if (rect.bottom - rect.top < _maxDepth)
		rect.top = rect.bottom - _maxDepth;

	int *out = static_cast<int *>(outPtr);

	out[0] = rect.left;
	out[1] = rect.top;
	out[2] = rect.right;
	out[3] = rect.bottom;

	return outPtr;
}

// CSwPool_vf9 (476540)
int CSwPool::debugDraw(void *screen, WinPoint *offset) {
	CPhysicalObject::debugDraw(screen, offset);

	for (uint i = 0; i < _fishes.size(); i++)
		_fishes[i]->debugDraw(screen, offset);

	return (int)_fishes.size();
}

} // End of namespace Lostpilots

} // End of namespace NGI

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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"

// CScene: the physics step, the scroll world and the contacts

namespace NGI {

namespace Lostpilots {

static const double kPixelToMeter = 1.0 / 70.0;

// the CCharacter class of the RTTI table (50F618)
static bool isCharacter(const CGameObject *obj) {
	return CGameObject_isKindOf(obj, "CCharacter");
}

// the low byte of a flag word is replaced, the rest stays: LOBYTE(flags) = flags | mask
static void orFlags(CGameObject *obj, int mask) {
	CGameObject_setFlags(obj, CGameObject_getFlags(obj) | mask);
}

static void clearFlags(CGameObject *obj, int mask) {
	CGameObject_setFlags(obj, CGameObject_getFlags(obj) & ~mask);
}

static LPRect worldRect(CGameObject *obj) {
	LPRect r;
	Region_getWorldPointRect(CGameObject_getRegion(obj), &r);
	return r;
}

// (double)(int)abs32((__int64)v)
static double absTrunc(double v) {
	int t = (int)(int64)v;
	return (double)(t < 0 ? -t : t);
}

// Collision_markBoth_0x20 (44E490)
static void markBoth20(CPhysicalObject *a, CPhysicalObject *b) {
	if ((CGameObject_getFlags(a) & 8) == 0)
		orFlags(a, 0x20);
	orFlags(b, 0x20);
}

// Collision_markBoth_0x10 (44E4D0)
static void markBoth10(CPhysicalObject *a, CPhysicalObject *b) {
	if ((CGameObject_getFlags(a) & 8) == 0) {
		orFlags(a, 0x10);
		orFlags(b, 0x10);
	}
	if ((CGameObject_getFlags(b) & 0x400) != 0 && (CGameObject_getFlags(a) & 8) == 0) {
		if (0.0 == odeBodyGetLinearVel(a->_body)[0]) {
			const double *va = odeBodyGetLinearVel(a->_body);
			double y = va[1];
			const double *vb = odeBodyGetLinearVel(b->_body);
			odeBodySetLinearVel(a->_body, vb[0], y, 0.0);
		} else {
			odeBodyAddForce(a->_body, odeBodyGetForce(b->_body)[0] * 0.3, 0.0, 0.0);
		}
	}
}

// Collision_resolveRects (44E5C0)
static void resolveRects(CPhysicalObject *a, CPhysicalObject *b) {
	if (a->_categoryBits == 2 && b->_categoryBits == 128)
		return;
	LPRect ra = worldRect(a);
	LPRect rb = worldRect(b);
	double ca = (ra.right + ra.left) * 0.5;
	double cb = (rb.right + rb.left) * 0.5;
	if (ca < cb) {
		orFlags(a, 0x80);
		orFlags(b, 0x40);
	} else if (ca > cb) {
		orFlags(a, 0x40);
		orFlags(b, 0x80);
	}
}

// Scene_resetHud (44FC90)
void CScene::resetHud() {
	_hudX = 50;
	_hudFlags &= ~1;
	_hudY = 38;
	_hudTimer = 0;
}

// Scene_resetHud2 (44FCC0)
void CScene::resetHud2() {
	if ((_hudFlags & 2) == 0) {
		_hudFlags |= 1;
		_hudX = 150;
		_hudY = 114;
		_hudTimer = 500;
	}
}

// Scene_isHeroAtRest (44FD00)
bool CScene::isHeroAtRest() {
	if (!_cursorObject)
		return false;
	if (fabs(odeBodyGetLinearVel(_scrollBinders[0]->_body)[0]) >= (double)0.01f)
		return false;
	if (fabs(odeBodyGetLinearVel(_scrollBinders[0]->_body)[1]) >= (double)0.01f)
		return false;
	int pos[2];
	_cursorObject->getPosition(pos);
	return !(pos[0] >= _scroll.left && pos[0] < _scroll.right && pos[1] >= _scroll.top && pos[1] < _scroll.bottom);
}

// Scene_heroInView (44FDA0)
void CScene::heroInView() {
	int pos[2];
	_cursorObject->getPosition(pos);
	if (pos[0] >= 0 && pos[1] >= 0 && pos[0] <= _sceneWidth && pos[1] <= _sceneHeight)
		_scrollBinders[0]->moveBodyTo(pos[0], pos[1]);
}

// Scene_findObjectInCell (44B820)
CGameObject *CScene::findObjectInCell(int x, int y, const char *className, CGameObject *exclude, int mask) {
	Cell *cell = _grid[x / _cellWidth + _gridColumns * (y / _cellHeight)];
	for (uint i = 0; i < cell->_objects.size(); i++) {
		CGameObject *obj = cell->_objects[i];
		if (obj->hitTest(x, y) && obj != exclude && (!className || CGameObject_isKindOf(obj, className)) &&
				(mask & static_cast<CPhysicalObject *>(obj)->_categoryBits) != 0)
			return obj;
	}
	return nullptr;
}

// Scene_resolveContact (44E770)
CPhysicalObject *CScene::resolveContact(CPhysicalObject *a, CPhysicalObject *b) {
	if (a->_categoryBits == 128 || b->_categoryBits == 128)
		return nullptr;

	CPhysicalObject *result = nullptr;
	LPRect ra = worldRect(a);
	LPRect rb = worldRect(b);
	float overlap = (float)(ra.bottom - rb.top);
	const double *force = odeBodyGetForce(a->_body);
	double ca = (ra.right + ra.left) * 0.5;
	double cb = (rb.right + rb.left) * 0.5;

	if (ca < cb) {
		if ((CGameObject_getFlags(a) & 8) == 0)
			orFlags(a, 0x80);
		if ((CGameObject_getFlags(b) & 8) == 0)
			orFlags(b, 0x40);
	} else if (ca > cb) {
		if ((CGameObject_getFlags(a) & 8) == 0)
			orFlags(a, 0x40);
		if ((CGameObject_getFlags(b) & 8) == 0)
			orFlags(b, 0x80);
	}

	if (overlap > 30.0)
		return result;

	int pos[2];
	a->getPosition(pos);
	WinRect rect;
	CVisibleObject_getRect(a, &rect);
	double fy = (double)rect.top - overlap;
	CGameObject *obj = findObjectInCell(pos[0], (int)(int64)fy, nullptr, a, -1);
	if (obj && (CGameObject_getFlags(obj) & 1) != 0 && (static_cast<CPhysicalObject *>(obj)->_collideBits & a->_categoryBits) != 0 &&
			(a->_collideBits & static_cast<CPhysicalObject *>(obj)->_categoryBits) != 0)
		return result;

	if (force[0] > 0.0 && (CGameObject_getFlags(a) & 0x80) != 0) {
		if (overlap >= 15.0 && _hero == a)
			resetHud2();
		PhysGeom *g = a->_geom;
		double y = odeGeomGetPosition(g)[1] - (overlap + 0.01) * kPixelToMeter;
		double x = odeGeomGetPosition(g)[0] + kPixelToMeter;
		odeGeomSetPosition(g, x, y, 0.0);
		orFlags(a, 0x100);
		clearFlags(a, 0x80);
		result = a;
	} else {
		if (force[0] >= 0.0 || (CGameObject_getFlags(a) & 0x40) == 0)
			return result;
		if (overlap >= 15.0 && _hero == a)
			resetHud2();
		PhysGeom *g = a->_geom;
		double y = odeGeomGetPosition(g)[1] - (overlap + 0.01) * kPixelToMeter;
		double x = odeGeomGetPosition(g)[0] - kPixelToMeter;
		odeGeomSetPosition(g, x, y, 0.0);
		orFlags(a, 0x100);
		clearFlags(a, 0x40);
		result = a;
	}
	return result;
}

// Scene_clear (44B080)
int CScene::clear() {
	for (uint i = 0; i < _physObjects.size(); i++)
		_physObjects[i]->releaseBody();
	for (uint i = 0; i < _scrollBinders.size(); i++)
		_scrollBinders[i]->releaseBody();
	if (_world) {
		odeWorldDestroy(_world);
		_world = nullptr;
	}
	if (_contactGroup) {
		odeJointGroupDestroy(_contactGroup);
		_contactGroup = nullptr;
	}
	if (_scrollWorld) {
		odeWorldDestroy(_scrollWorld);
		_scrollWorld = nullptr;
	}
	_world = odeWorldCreate();
	_contactGroup = odeJointGroupCreate(0);
	_scrollWorld = odeWorldCreate();
	for (uint i = 0; i < _physObjects.size(); i++)
		_physObjects[i]->attachBody(_world);
	for (uint i = 0; i < _scrollBinders.size(); i++)
		_scrollBinders[i]->attachBody(_scrollWorld);
	odeWorldSetContactSurfaceLayer(_world, 0.02);
	odeWorldSetContactMaxCorrectingVel(_world, 1.5);
	odeWorldSetGravity(_world, 0.0, kGravity, 0.0);
	odeWorldSetContactSurfaceLayer(_scrollWorld, 0.001);
	odeWorldSetContactMaxCorrectingVel(_scrollWorld, 1.5);
	odeWorldSetGravity(_scrollWorld, 0.0, 0.0, 0.0);
	return 1;
}

// the rotation of a body is cleared: identity quaternion and no angular velocity
static void resetRotation(PhysBody *body) {
	odeBodyGetAngularVel(body);
	odeBodyGetQuaternion(body);
	const double q[4] = { 1.0, 0.0, 0.0, 0.0 };
	odeBodySetQuaternion(body, q);
	odeBodySetAngularVel(body, 0.0, 0.0, 0.0);
}

// Scene_updateObjects (44C8F0)
void CScene::updateObjects(int ms) {
	for (uint i = 0; i < _scrollBinders.size(); i++) {
		for (uint j = 0; j < _scrollBinders.size(); j++) {
			if (j == i)
				continue;
			CScrollBinder *a = _scrollBinders[i];
			CScrollBinder *b = _scrollBinders[j];
			if ((CGameObject_getFlags(a) & 8) == 0) {
				int n = odeCollide(a->_geom, b->_geom, &_contacts);
				for (int k = 0; k < n; k++) {
					PhysBody *bodyB = (CGameObject_getFlags(b) & 8) != 0 ? nullptr : b->_body;
					PhysBody *bodyA = (CGameObject_getFlags(a) & 8) != 0 ? nullptr : a->_body;
					odeContactJoint(_scrollWorld, _contactGroup, &_contacts, k, 0.0001, 1e-05, bodyA, bodyB);
				}
			}
		}
	}
	if (_scrollWorld) {
		odeWorldQuickStep(_scrollWorld, (double)ms * 0.001);
		odeJointGroupEmpty(_contactGroup);
	}
	for (uint i = 0; i < _scrollBinders.size(); i++) {
		if ((CGameObject_getFlags(_scrollBinders[i]) & 0x200) == 0)
			resetRotation(_scrollBinders[i]->_body);
		_scrollBinders[i]->afterMove(ms);
	}
}

// Scene_sortAndCollide (44CBB0)
int CScene::stepPhysics(int ms) {
	if ((unsigned int)ms > 10) {
		stepPhysics((unsigned int)ms >> 1);
		return stepPhysics(ms - (int)((unsigned int)ms >> 1));
	}

	sortGridCells();

	for (uint i = 0; i < _physObjects.size(); i++) {
		// guard: an object whose attachBody is not ported has no body
		if (_physObjects[i]->_body)
			_physObjects[i]->afterMove(ms);

		CGameObject_setFlags(_physObjects[i], CGameObject_getFlags(_physObjects[i]) & ~0xF0);
	}

	CPhysicalObject *resolved = nullptr;
	for (uint c = 0; c < _grid.size(); c++) {
		Common::Array<CGameObject *> &objs = _grid[c]->_objects;
		for (uint ia = 0; ia < objs.size(); ia++) {
			for (uint ib = 0; ib < objs.size(); ib++) {
				if (ib == ia)
					continue;
				CPhysicalObject *a = static_cast<CPhysicalObject *>(objs[ia]);
				CPhysicalObject *b = static_cast<CPhysicalObject *>(objs[ib]);
				if ((CGameObject_getFlags(a) & 8) != 0)
					continue;
				if (!isCharacter(a) && isCharacter(b))
					continue;
				if ((b->_collideBits & a->_categoryBits) == 0 || (a->_collideBits & b->_categoryBits) == 0)
					continue;
				if ((CGameObject_getFlags(a) & 1) == 0 || (CGameObject_getFlags(b) & 1) == 0)
					continue;

				for (PhysGeom *ga = a->_geom; ga; ga = odeGeomGetBodyNext(ga)) {
					for (PhysGeom *gb = b->_geom; gb; gb = odeGeomGetBodyNext(gb)) {
						int n = odeCollide(ga, gb, &_contacts);
						if (n <= 0)
							continue;
						_contactCount += n;
						for (int k = 0; k < n; k++) {
							double normal[3];
							odeContactNormal(&_contacts, k, normal);
							double nx = absTrunc(normal[0]);
							if (nx >= 0.001 || normal[1] + 1.0 >= 0.001) {
								if (nx >= 0.001 || absTrunc(normal[1] - 1.0) >= 0.001) {
									if (absTrunc(normal[1]) < 0.001) {
										resolveRects(a, b);
										if (isCharacter(a)) {
											if (resolved != a)
												resolved = resolveContact(a, b);
										}
									}
								} else {
									if (static_cast<int8>(b->_categoryBits) >= 0 && (ga != a->_geom || gb != b->_geom))
										continue;
									markBoth20(a, b);
								}
							} else {
								if (static_cast<int8>(b->_categoryBits) >= 0 && (ga != a->_geom || gb != b->_geom))
									continue;
								markBoth10(a, b);
							}
							PhysBody *bodyB = (CGameObject_getFlags(b) & 8) != 0 ? nullptr : b->_body;
							PhysBody *bodyA = (CGameObject_getFlags(a) & 8) != 0 ? nullptr : a->_body;
							odeContactJoint(_world, _contactGroup, &_contacts, k, 0.18, 1e-05, bodyA, bodyB);
						}

						CCollision info;
						info._pointX = 0;
						info._pointY = 0;
						info._a = LPPoint();
						info._b = LPPoint();
						info._other = b;
						a->onContact(&info);
						if ((CGameObject_getFlags(b) & 8) != 0 || isCharacter(a)) {
							info._other = a;
							b->onContact(&info);
						}
					}
				}
			}
		}
	}

	if (resolved && odeBodyGetNumJoints(resolved->_body) > 0) {
		while (odeBodyGetNumJoints(resolved->_body) > 0) {
			PhysJoint *joint = odeBodyGetJoint(resolved->_body, 0);
			if (resolved->_body == odeJointGetBody(joint, 0))
				odeJointAttach(joint, nullptr, odeJointGetBody(joint, 1));
			else
				odeJointAttach(joint, odeJointGetBody(joint, 0), nullptr);
		}
	}

	if (_world) {
		odeWorldQuickStep(_world, (double)ms * 0.001);
		odeJointGroupEmpty(_contactGroup);
	}

	for (uint i = 0; i < _physObjects.size(); i++) {
		CPhysicalObject *obj = _physObjects[i];
		if (!obj->_body)
			continue;

		if ((CGameObject_getFlags(obj) & 0x200) == 0) {
			resetRotation(obj->_body);
			const double *lin = odeBodyGetLinearVel(obj->_body);
			const double *ang = odeBodyGetAngularVel(obj->_body);
			double k1 = (double)ms * 0.003;
			double k2 = (double)ms * 0.0001;
			double lz = lin[2] - lin[2] * k1;
			odeBodySetLinearVel(obj->_body, lin[0] - lin[0] * k1, lin[1] - lin[1] * k2, lz);
			double az = ang[2] - ang[2] * k1;
			odeBodySetAngularVel(obj->_body, ang[0] - ang[0] * k1, ang[1] - ang[1] * k2, az);
		}
	}

	// the frame statistics
	_frames++;
	unsigned int total = (unsigned int)ms + _statMs;
	_statMs = total;
	_statMs2 += (unsigned int)ms;
	int ret = (int)total;
	if (total > 1000) {
		double frames = (double)_frames;
		double fps = frames / (double)total * 1000.0;
		_fps = (int)(int64)((fps < 0.0 ? -0.5 : 0.5) + fps);
		double avg = (double)_contactCount / frames;
		_contactAvg = (int)(int64)((avg < 0.0 ? -0.5 : 0.5) + avg);
		double avg2 = (double)_statA / frames;
		_statB = (int)(int64)((avg2 < 0.0 ? -0.5 : 0.5) + avg2);
		ret = _statB;
		_frames = 0;
		_contactCount = 0;
		_statA = 0;
		_statMs = 0;
	}
	return ret;
}

// Scene_update2 (44C150)
void CScene::updateFrame(int ms) {
	if ((_hudFlags & 1) != 0) {
		if (_hudTimer <= 0) {
			if (_hudTimer < 0)
				resetHud();
		} else {
			_hudTimer -= ms;
		}
	}

	const double kStep = 0.17073170731707318;
	const double kFast = 0.7317073170731707;
	// the dead zone of the camera without a hero
	if (!_cursorObject) {
		int cx = _limitX - (_scroll.right - _scroll.left) / 2 - _scroll.left;
		if (_hudX >= cx) {
			if (-_hudX <= cx)
				_camVel.x = 0;
			else
				_camVel.x = -kStep;
		} else {
			_camVel.x = kStep;
		}
		int cy = _limitY - (_scroll.bottom - _scroll.top) / 2 - _scroll.top;
		if (_hudY >= cy) {
			if (-_hudY <= cy)
				_camVel.y = 0;
			else
				_camVel.y = -kStep;
		} else {
			_camVel.y = kStep;
		}
	} else {
		if ((_hudFlags & 2) == 0) {
			if (isHeroAtRest()) {
				resetHud();
				_hudTimer = 1000;
				_hudFlags |= 2;
			}
		} else if (!isHeroAtRest()) {
			_hudTimer = 0;
			_hudFlags &= ~2;
		} else {
			_hudTimer -= ms;
			if (_hudTimer < 0)
				heroInView();
		}

		const double *v = odeBodyGetLinearVel(_cursorObject->_body);
		_camVel.y = v[1] * 0.07;
		_camVel.x = odeBodyGetLinearVel(_cursorObject->_body)[0] * 0.07;
		_camVel.z = 0.0;

		int pos[2];
		_cursorObject->getPosition(pos);
		int px = pos[0];
		int py = pos[1];
		if (_forceX != -1)
			px = _forceX;
		if (_forceY != -1)
			py = _forceY;
		int dy = py - (_scroll.bottom - _scroll.top) / 2 - _scroll.top;
		int dx = px - (_scroll.right - _scroll.left) / 2 - _scroll.left;

		if (_forceX == -1 || !dx) {
			if (fabs((double)(unsigned int)ms * _camVel.x) < 0.5)
				_camVel.x = 0;
		} else if (dx > -6) {
			if (dx >= 6)
				_camVel.x = kStep;
			else
				_camVel.x = 0;
		} else {
			_camVel.x = -kStep;
		}
		if (_forceY == -1 || !dy) {
			if (fabs((double)(unsigned int)ms * _camVel.y) < 0.5)
				_camVel.y = 0;
		} else if (dy > -6) {
			if (dy >= 6)
				_camVel.y = kStep;
			else
				_camVel.y = 0;
		} else {
			_camVel.y = -kStep;
		}

		if (_hudX >= dx) {
			if (-_hudX <= dx)
				_camAccX = (double)dx / (double)ms / (double)_hudX * 0.1;
			else
				_camVel.x = -kFast;
		} else {
			_camVel.x = kFast;
		}
		if (_hudY >= dy) {
			if (-_hudY <= dy)
				_camAccY = (double)dy / (double)ms / (double)_hudY * 0.1;
			else
				_camVel.y = -kFast;
		} else {
			_camVel.y = kFast;
		}

		if (_camAccX > 0.0 && dx < 0)
			_camAccX = 0;
		if (_camAccX < 0.0 && dx > 0)
			_camAccX = 0;
		if (_camAccY > 0.0 && dy < 0)
			_camAccY = 0;
		if (_camAccY < 0.0 && dy > 0)
			_camAccY = 0;
		if (0.0 != _camVel.x || (_forceX != -1 && dx))
			_camVel.x = _camAccX + _camVel.x;
		if (0.0 != _camVel.y || (_forceY != -1 && dy))
			_camVel.y = _camVel.y + _camAccY;
	}

	_camVel.x = _camVel.x * 0.5;
	_camVel.y = _camVel.y * 0.5;

	PhysBody *body = _scrollBinders[0]->_body;
	const double *bv = odeBodyGetLinearVel(body);
	double fx = (_camVel.x - bv[0]) * 10.0;
	double fy = (_camVel.y - bv[1]) * 10.0;
	odeBodyAddForce(_scrollBinders[0]->_body, fx, fy, 0.0);

	updateObjects(ms);

	Region_getOrigin(CGameObject_getRegion(_scrollBinders[0]), &_scrollPos);
	_prevScrollPos = _scrollPos;
	WinRect r;
	CVisibleObject_getRect(_scrollBinders[0], &r);
	_scroll = r;
}

// Scene_findObjectInRowOfCells (44B8C0): the first object in the cells of the rectangle
CGameObject *CScene::findObjectInRowOfCells(const WinRect &rect, const char *className, CGameObject *exclude, int mask) {
	const int first = _gridColumns * (rect.top / _cellHeight) + rect.left / _cellWidth;
	const int last = _gridColumns * (rect.top / _cellHeight) + rect.right / _cellWidth;
	const int rows = rect.bottom / _cellHeight - rect.top / _cellHeight + 1;

	for (int row = 0; row < rows; row++) {
		for (int cell = first; cell <= last; cell++) {
			Common::Array<CGameObject *> &objects = _grid[cell + _gridColumns * row]->_objects;

			for (uint i = 0; i < objects.size(); i++) {
				CGameObject *obj = objects[i];

				if (!obj->_region.intersectsRect(rect))
					continue;

				if (obj != exclude && (!className || isKindOf(obj, className)) &&
						(mask & static_cast<CPhysicalObject *>(obj)->_categoryBits) != 0)
					return obj;
			}
		}
	}

	return nullptr;
}

// Scene_findObjectsInRect (44BA10): adds the objects of the cells once; 1 when any was added
int CScene::findObjectsInRect(const WinRect &rect, Common::Array<CGameObject *> *objects, const char *className,
		CGameObject *exclude) {
	int added = 0;
	const int first = _gridColumns * (rect.top / _cellHeight) + rect.left / _cellWidth;
	const int last = _gridColumns * (rect.top / _cellHeight) + rect.right / _cellWidth;
	const int rows = rect.bottom / _cellHeight - rect.top / _cellHeight + 1;

	for (int row = 0; row < rows; row++) {
		for (int cell = first; cell <= last; cell++) {
			Common::Array<CGameObject *> &list = _grid[cell + _gridColumns * row]->_objects;

			for (uint i = 0; i < list.size(); i++) {
				CGameObject *obj = list[i];

				if (!obj->_region.intersectsRect(rect) || obj == exclude || (className && !isKindOf(obj, className)))
					continue;

				bool known = false;

				for (uint k = 0; k < objects->size(); k++) {
					if ((*objects)[k] == obj)
						known = true;
				}

				if (!known) {
					objects->push_back(obj);
					added = 1;
				}
			}
		}
	}

	return added;
}

// Scene_countActiveObjects (44E300): the heroes of the end of the object array whose bit 2 is set
int CScene::countActiveObjects() {
	int count = 0;

	for (int i = (int)_physObjects.size() - 1; i >= 0; i--) {
		if ((_physObjects[i]->_categoryBits & 2) && isKindOf(_physObjects[i], "CHero"))
			count++;
		else if (count)
			return count;
	}

	return count;
}

// Scene_findActiveObjectById (44E2B0): the object with the id among those with bit 2
CGameObject *CScene::findActiveObjectById(int id) {
	CGameObject *found = nullptr;

	for (int i = (int)_physObjects.size() - 1; i >= 0; i--) {
		if (_physObjects[i]->_categoryBits & 2) {
			found = _physObjects[i];

			if (id == found->getId())
				return found;
		} else if (found) {
			return found;
		}
	}

	return found;
}

// Scene_resetControlled (44FF20): every other character of the ring stops talking
void CScene::resetControlled() {
	if (!_hero)
		return;

	CCharacter *character = static_cast<CCharacter *>(bringToFront(_hero));

	do {
		if (character->isTalking())
			character->stopTalking();

		character = static_cast<CCharacter *>(bringToFront(character));
	} while (character != _hero);
}

// Scene_anyControlledAvailable (44FED0): a character of the ring talks
int CScene::anyControlledAvailable() {
	if (!_hero)
		return 0;

	CCharacter *character = static_cast<CCharacter *>(bringToFront(_hero));

	if (character->isTalking())
		return 1;

	while (true) {
		character = static_cast<CCharacter *>(bringToFront(character));

		if (character == _hero)
			break;

		if (character->isTalking())
			return 1;
	}

	return 0;
}

// Scene_regionOfObjects (44BDE0): 0 when a visible object of the mask is on the line
int CScene::regionOfObjects(const int *pos, int heroX, int mask) {
	Common::Array<CGameObject *> found;
	int left = heroX;
	int right = pos[0];

	if (heroX > pos[0]) {
		left = pos[0];
		right = heroX;
	}

	WinRect rect;

	rect.left = left;
	rect.top = pos[1] - 1;
	rect.right = right;
	rect.bottom = pos[1];

	findObjectsInRect(rect, &found, nullptr, nullptr);

	for (uint i = 0; i < found.size(); i++) {
		CPhysicalObject *obj = static_cast<CPhysicalObject *>(found[i]);

		if ((mask & obj->_collideBits) && (CGameObject_getFlags(obj) & 1))
			return 0;
	}

	return 1;
}

// Scene_findPathBlocker (44D610): the objects of the cell under the point that take the message 100
int CScene::findPathBlocker(int x, int y, int heroId, int itemId) {
	int count = 0;
	Command cmd;

	cmd._cmd = 17;
	cmd._messageNum = 100;
	cmd._excFlags = 0;
	cmd._invId = heroId;
	cmd._auxParam = itemId;

	Cell *cell = _grid[x / _cellWidth + _gridColumns * (y / _cellHeight)];

	for (uint i = 0; i < cell->_objects.size(); i++) {
		CGameObject *obj = cell->_objects[i];

		if (!obj->hitTest(x, y))
			continue;

		cmd._parentId = (uint16)obj->getId();

		if ((uint16)cmd._parentId != heroId && obj->handleMessage(&cmd, 0))
			count++;
	}

	return count;
}

// Scene_collectObjectsInRect (44D8F0): the message 103 to the nearest object of the class
CGameObject *CScene::collectObjectsInRect(const WinRect &rect, CGameObject *source, const char *className, int damage, int a7, int mask, int flag) {
	Command cmd;
	CGameObject *found = nullptr;

	cmd._cmd = 17;
	cmd._messageNum = 103;
	cmd._excFlags = 0;
	cmd._param = source->getId();
	cmd._auxParam = damage;
	cmd._invId = a7;

	int pos[2];

	source->getPosition(pos);
	cmd._sceneClickX = (rect.right + rect.left) / 2 - pos[0];

	for (uint i = 0; i < _physObjects.size(); i++) {
		CPhysicalObject *obj = _physObjects[i];

		if (!obj->_region.intersectsRect(rect) || !(mask & obj->_categoryBits))
			continue;

		if (obj->getId() == source->getId() || (className && !isKindOf(obj, className)))
			continue;

		if (!found) {
			found = obj;
		} else if (cmd._sceneClickX < 0) {
			WinRect other;
			WinRect current;

			CVisibleObject_getRect(obj, &other);
			CVisibleObject_getRect(found, &current);

			if (current.right < other.right)
				found = obj;
		} else if (cmd._sceneClickX > 0) {
			WinRect other;
			WinRect current;

			CVisibleObject_getRect(obj, &other);
			CVisibleObject_getRect(found, &current);

			if (current.left > other.left)
				found = obj;
		} else {
			int sourcePos[2];
			int foundPos[2];
			int objPos[2];

			source->getPosition(sourcePos);
			found->getPosition(foundPos);
			obj->getPosition(objPos);

			if (abs(sourcePos[0]) - abs(foundPos[0]) > abs(sourcePos[0]) - abs(objPos[0]))
				found = obj;
		}

		if (found && !flag) {
			cmd._parentId = (uint16)found->getId();

			if (found->handleMessage(&cmd, 0))
				break;

			found = nullptr;
		}
	}

	if (found && flag) {
		cmd._parentId = (uint16)found->getId();
		found->handleMessage(&cmd, 0);
	}

	return found;
}

// Scene_findPhysObjectInRect (44D8A0): the nearest hero in the rectangle gets the message at once
CGameObject *CScene::findPhysObjectInRect(const WinRect &rect, CGameObject *source, int damage, int a7, int mask) {
	return collectObjectsInRect(rect, source, "CHero", damage, a7, mask, 1);
}

// the free functions of the other classes
int Scene_findObjectsInRect(CScene *scene, const WinRect &rect, Common::Array<CGameObject *> *objects,
		const char *className, CGameObject *exclude) {
	return scene->findObjectsInRect(rect, objects, className, exclude);
}

bool Scene_findObjectsInRect(CScene *scene, const WinRect &rect, Common::Array<CGameObject *> &out,
		const char *className, CGameObject *exclude) {
	return scene->findObjectsInRect(rect, &out, className, exclude) > 0;
}

CGameObject *Scene_findObjectInRowOfCells(CScene *scene, const WinRect &rect, const char *className,
		CGameObject *exclude, int mask) {
	return scene->findObjectInRowOfCells(rect, className, exclude, mask);
}

int Scene_countActiveObjects(CScene *scene) {
	return scene->countActiveObjects();
}

void Scene_resetControlled(CScene *scene) {
	scene->resetControlled();
}

CGameObject *Scene_findActiveObjectById(CScene *scene, int id) {
	return scene->findActiveObjectById(id);
}

int Scene_findPathBlocker(CScene *scene, int x, int y, int heroId, int itemId) {
	return scene->findPathBlocker(x, y, heroId, itemId);
}

int Scene_anyControlledAvailable(CScene *scene) {
	return scene->anyControlledAvailable();
}

int Scene_regionOfObjects(CScene *scene, const int *pos, int heroX, int category) {
	return scene->regionOfObjects(pos, heroX, category);
}

void Scene_collectObjectsInRect(CScene *scene, const WinRect &rect, CGameObject *except, const char *className, int damage,
		int a6, int a7, int a8) {
	scene->collectObjectsInRect(rect, except, className, damage, a6, a7, a8);
}

} // End of namespace Lostpilots

} // End of namespace NGI

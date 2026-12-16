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
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/hero.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

template<class T>
static CSerializable *make() {
	return new T();
}

const ClassInfo kHKVHelperDataClass = {
	"CHKVHelperData", 40, 0x402aa0, &make<CHKVHelperData>, nullptr
};

const ClassInfo kImmortalPicClass = {
	"CImmortalPic", 424, 0x406c40, &make<CImmortalPic>, "CDxAnimatedObject"
};

// hero_isCommandDown (405760)
bool hero_isCommandDown(int command) {
	return getProject()->_inpCtl.isPressed(command, 1);
}

// hero_rangeOverlap (414090)
int hero_rangeOverlap(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int *a8) {
	if ((a5 < a1 || a5 > a2) && (a3 < a1 || a3 > a2))
		return 0;

	a8[0] = a1;
	a8[2] = a2;

	return 1;
}

// range_overlap (40D8E0)
int range_overlap(int a1, int a2, int a3, int a4) {
	const bool inside = (a3 > a1 && a3 < a2) || (a4 > a1 && a4 < a2);
	const bool around = a3 < a1 && a4 > a2;

	return inside || around;
}

// CHKVHelperData_ctor (402B30)
CHKVHelperData::CHKVHelperData() {
	_startJumpOffsLeft.x = _startJumpOffsLeft.y = 0;
	_startJumpOffsRight.x = _startJumpOffsRight.y = 0;
	_startJumpOffs2Left.x = _startJumpOffs2Left.y = 0;
	_startJumpOffs2Right.x = _startJumpOffs2Right.y = 0;
}

// CHKVHelperData_ctorCopy (402B70)
CHKVHelperData::CHKVHelperData(const CHKVHelperData &src) : CSerializable() {
	_startJumpPhase = src._startJumpPhase;
	_startJumpOffsLeft = src._startJumpOffsLeft;
	_startJumpOffsRight = src._startJumpOffsRight;
	_startJumpOffs2Left = src._startJumpOffs2Left;
	_startJumpOffs2Right = src._startJumpOffs2Right;
}

const ClassInfo *CHKVHelperData::getRuntimeClass() const {
	return &kHKVHelperDataClass;
}

// a POINT member in both directions: saved as a node, read when the node is there
static void servePoint(GameVar *node, int save, const char *member, WinPoint &point) {
	if (save) {
		Serializable_savePoint(node, member, point.x, point.y);
		return;
	}

	GameVar *sub = findSubVar(node, "POINT", member);

	if (sub) {
		point.x = sub->getAttrAsInt("x");
		point.y = sub->getAttrAsInt("y");
	}
}

// CHKVHelperData_vf5 (402BD0)
int CHKVHelperData::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Serializable_int(node, save, "m_nStartJumpPhase", _startJumpPhase);

	if (flag) {
		servePoint(node, save, "m_ptStartJumpOffsLeft", _startJumpOffsLeft);
		servePoint(node, save, "m_ptStartJumpOffsRight", _startJumpOffsRight);
		servePoint(node, save, "m_ptStartJumpOffs2Left", _startJumpOffs2Left);
		servePoint(node, save, "m_ptStartJumpOffs2Right", _startJumpOffs2Right);
	}

	return _startJumpPhase;
}

// CImmortalPic_ctor (406CD0)
CImmortalPic::CImmortalPic() {
}

const ClassInfo *CImmortalPic::getRuntimeClass() const {
	return &kImmortalPicClass;
}

// CImmortalPic_vf5 (406EF0)
int CImmortalPic::serialize(GameVar *node, int save, int flag) {
	CDxAnimatedObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdVisAlt", _idVisAlt);
	Serializable_int(node, save, "m_nIdSnd", _idSnd);
	Serializable_int(node, save, "m_nDifPhase", _difPhase);

	return _difPhase;
}

// CImmortalPic_vf17 (406DC0): the movements of the scene repository; the scene 400 has none
int CImmortalPic::load() {
	if (getCurrentSceneEntry()->getId() == 400)
		return 0;

	CRepository *repo = Project_getCurrentSceneRepo(getProject());

	_movement.clearPhases();

	// guard: the original has a repository
	if (repo)
		repo->copyMovement(_idVis, &_movement);

	_movementAlt.clearPhases();

	if (repo)
		return repo->copyMovement(_idVisAlt, &_movementAlt);

	return 0;
}

// CImmortalPic_vf18 (406ED0)
int CImmortalPic::unload() {
	CDxAnimatedObject::unload();

	_movementAlt.clearPhases();

	return 0;
}

// CImmortalPic_vf9 (406FD0)
int CImmortalPic::update(int ms) {
	if (!_active)
		return CDxAnimatedObject::update(ms);

	const int count = _movementAlt._phases.size();

	if (count <= 0)
		return count;

	if (!(_dxAniFlags & 2)) {
		if ((_dxAniFlags & 4) || _movement._curPhase < (int)_movement._phases.size())
			_movementAlt.advance(ms);
	}

	const int phase = _movementAlt._curPhase;

	if (phase < _savedPhase) {
		const int limit = phase - _savedPhase + count - 1;

		if (_difPhase >= limit)
			return _difPhase;
	} else {
		const int passed = phase - _savedPhase;

		if (_difPhase >= passed)
			return passed;
	}

	return setActive(0);
}

// CImmortalPic_vf16 (407090)
int CImmortalPic::draw(void *screen, const WinPoint *offset) {
	if (!_active)
		return CDxAnimatedObject::draw(screen, offset);

	const int count = _movementAlt._phases.size();

	if (count > 0 && (_dxAniFlags & 1)) {
		WinRect rect;

		getRect(&rect);
		offsetRect(&rect, offset->x, offset->y);
		_movementAlt.drawStretched(rect, (_dxAniFlags >> 5) & 1, (_dxAniFlags >> 6) & 1);
	}

	return count;
}

// CImmortalPic_setActive (407140)
int CImmortalPic::setActive(int active) {
	const int old = _active;

	if (active) {
		if (!old) {
			sound_playById(_idSnd, 0, 0, -1);
			_savedPhase = _movement._curPhase;
			_movementAlt._curPhase = _movement._curPhase;
			_active = 1;
		}
	} else if (old) {
		_active = 0;
		_movement._curPhase = _movementAlt._curPhase;
	}

	return old;
}

} // End of namespace Vladimir

} // End of namespace NGI

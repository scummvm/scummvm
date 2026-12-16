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
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/spawner.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

static CSerializable *makeSpawner() {
	return new CSpawner();
}

// the class record of CSpawner (GetRuntimeClass 484C10)
const ClassInfo kSpawnerClass = {
	"CSpawner", 0x178, 0x484c10, &makeSpawner, "CDxAnimatedObject"
};

// CSpawner_ctor (484C40)
CSpawner::CSpawner() {
}

const ClassInfo *CSpawner::getRuntimeClass() const {
	return &kSpawnerClass;
}

// CSpawner_vf5 (484CB0)
int CSpawner::serialize(GameVar *node, int save, int flag) {
	CDxAnimatedObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwSpawnFlags", _spawnFlags);
	Serializable_int(node, save, "m_nMaxSpawns", _maxSpawns);
	Serializable_int(node, save, "m_nIdSrcObject", _idSrcObject);
	Serializable_int(node, save, "m_nIdSrcScene", _idSrcScene);
	Serializable_int(node, save, "m_dwHeroFlags", _heroFlags);

	if (!save)
		_spawnsLeft = _maxSpawns;

	return _spawnsLeft;
}

// CSpawner_update (484E10)
int CSpawner::update(int ms) {
	if (!(_spawnFlags & 8))
		return 0;

	CDxAnimatedObject::update(ms);

	_respawnTimer -= ms;

	if ((int)_movement._phases.size() - 1 == _movement._curPhase)
		_dxAniFlags &= ~1;

	if (_respawnTimer < 0) {
		_spawnFlags &= ~8;

		CGameObject *source = Scene_getChildById(getCurrentScene(), _idSrcObject);

		// guard: the original calls the slot of any object
		if (source && isKindOf(source, "CHero"))
			return static_cast<CHeroBase *>(source)->setInvincible(0);
	}

	return _respawnTimer;
}

// CSpawner_vf9 (484E90)
int CSpawner::debugDraw(void *screen, WinPoint *offset) {
	WinRect rect = _region.getBoundsRect();
	const uint32 color = _spawnsLeft <= 0 ? 10066329 : 16776960;

	offsetRect(&rect, offset->x, offset->y);
	vrtLine(color, 0xFFFFFFFF, rect.left, rect.top, rect.right, rect.bottom);
	vrtLine(color, 0xFFFFFFFF, rect.right, rect.top, rect.left, rect.bottom);
	drawText(_name.c_str(), rect.left, rect.bottom);

	return 0;
}

// CSpawner_draw (484F60)
int CSpawner::draw(void *screen, const WinPoint *offset) {
	if (_spawnFlags & 8)
		return CDxAnimatedObject::draw(screen, offset);

	return 0;
}

// CSpawner_spawn (484F80)
void CSpawner::spawn() {
	if (!(_spawnFlags & 1))
		return;

	CScene *scene = getCurrentScene();
	CGameObject *object = Scene_getChildById(scene, _idSrcObject);

	if (!object)
		return;

	WinPoint pos;

	getPosition(&pos);
	object->setPosition(pos.x, pos.y);
	object->setFlags(object->_flags & 0xFEFFFFFF);

	if ((_spawnFlags & 2) && isKindOf(object, "CPhysicalObject"))
		scene->setCursorId(object);

	if ((_spawnFlags & 4) && isKindOf(object, "CHero"))
		scene->setCursor(object, 0);

	if (_heroFlags != 0 && isKindOf(object, "CHero"))
		static_cast<CHeroBase *>(object)->_heroFlags = _heroFlags;
}

// CSpawner_findOrAddSource (485070)
void CSpawner::findOrAddSource(int atCursor) {
	CScene *scene = getCurrentScene();

	if (Scene_getChildById(scene, _idSrcObject))
		return;

	CGameObject *object = Scene_getChildById(getProject()->getCurrentContainer(), _idSrcObject);

	if (!object || !isKindOf(object, "CHero"))
		return;

	CHeroBase *hero = static_cast<CHeroBase *>(object);

	_dxAniFlags |= 5;
	_movement._curPhase = 0;
	hero->resetState();
	Scene_addChild(scene, hero);
	spawn();

	if (atCursor) {
		const WinPoint cursor = getCursorPos();
		WinPoint scroll;

		scene->getScrollPos(&scroll);
		hero->setPosition(cursor.x + scroll.x, cursor.y + scroll.y);
	} else {
		hero->setInvincible(1);
		_spawnFlags |= 8;
		_respawnTimer = 3000;
	}
}

// CSpawner_postLoad (485180)
int CSpawner::postLoad() {
	if (_spawnsLeft == 0)
		return 0;

	_spawnsLeft--;
	spawn();

	return 1;
}

} // End of namespace Vladimir

} // End of namespace NGI

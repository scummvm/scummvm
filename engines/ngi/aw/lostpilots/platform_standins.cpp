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

#include "common/hash-str.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"

// STUB bodies of path item and dialog sequence functions not ported yet (declared in framework.h)

namespace NGI {

namespace Lostpilots {

static void standin(const char *name) {
	static Common::StringMap warned;

	if (warned.contains(name))
		return;

	warned.setVal(name, "");

	warning("STUB/untested: %s (stand-in)", name);
}

// GameObject_removeFromProject (4545A0): the body needs Scene_removeChild
void CGameObject::removeFromProject() {
	standin("GameObject_removeFromProject (4545A0)");
}

CGameObject *Scene_findObjectAtPoint(CScene *scene, int x, int y, const char *className, CGameObject *exclude) {
	return scene->findObjectAtPoint(x, y, className, exclude);
}

int Scene_findObjectsInRect(CScene *scene, const WinRect &rect,
		Common::Array<CGameObject *> *objects, const char *className,
		CGameObject *exclude) {
	standin("Scene_findObjectsInRect (44BA10)");

	return 0;
}

CGameObject *Scene_findObjectInRowOfCells(CScene *scene, const WinRect &rect,
		const char *className,
		CGameObject *exclude,
		int mask) {
	standin("Scene_findObjectInRowOfCells (44B8C0)");

	return nullptr;
}

int Scene_raycastCount(CScene *scene, const WinRect &rect, const char *className) {
	return Scene_raycast(scene, rect.left, rect.top, rect.right, rect.bottom, className);
}

int Scene_countActiveObjects(CScene *scene) {
	standin("Scene_countActiveObjects (44E300)");

	return 0;
}

void Scene_resetControlled(CScene *scene) {
	standin("Scene_resetControlled (44FF20)");
}

void Scene_setCursorId(CScene *scene, CGameObject *object) {
	scene->setCursorId(object);
}

void Scene_setCursor(CScene *scene, CGameObject *object, int flag) {
	scene->setCursor(object, flag);
}

void CPathItem_setOccupied(CGameObject *item, CGameObject *occupant) {
	standin("CPathItem_setOccupied (469890)");
}

int CPathItem_isLeaveAllowed(CGameObject *item, CGameObject *by) {
	standin("CPathItem_isLeaveAllowed (4698F0)");

	return 0;
}

void CPathItem_onLeave(CGameObject *item, CGameObject *by) {
	standin("CPathItem_onLeave (4698C0)");
}

void CPathItem_setCanLeave(CGameObject *item) {
	standin("CPathItem_setCanLeave (4699E0)");
}

int CPathItem_isReady(CGameObject *item) {
	standin("CPathItem_isReady (469990)");

	return 0;
}

CGameObject *CPathItem_getOccupant(CGameObject *item) {
	standin("CPathItem +472");

	return nullptr;
}

int CPathItem_getFlags(CGameObject *item) {
	standin("CPathItem +496");

	return 0;
}

int CMovementId_getIdName(CMovementId *movement) {
	standin("CMovementId +4");

	return 0;
}

void CDialogSequence_reset(CDialogSequence *dialog) {
	standin("CDialogSequence_reset (46DDF0)");
}

void CDialogSequence_playNext(CDialogSequence *dialog) {
	standin("CDialogSequence_playNext (46DE00)");
}

void CDialogSequence_skip(CDialogSequence *dialog) {
	standin("CDialogSequence_skip (46DEB0)");
}

void CDialogSequence_update(CDialogSequence *dialog) {
	standin("CDialogSequence_update (46DED0)");
}

int CDialogSequence_getState(CDialogSequence *dialog) {
	standin("CDialogSequence +4");

	return 0;
}

void CHero_setHeroFlags(CGameObject *hero, int flags) {
	standin("CHero +976");
}

} // End of namespace Lostpilots

} // End of namespace NGI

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

// Adapters of the real members (path items, dialog sequences, scene) and STUB bodies where the
// function is not ported yet; the declarations are in framework.h.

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
	static_cast<CPathItem *>(item)->setOccupied(occupant);
}

int CPathItem_isLeaveAllowed(CGameObject *item, CGameObject *by) {
	return static_cast<CPathItem *>(item)->isLeaveAllowed(0);
}

void CPathItem_onLeave(CGameObject *item, CGameObject *by) {
	static_cast<CPathItem *>(item)->onLeave(0);
}

void CPathItem_setCanLeave(CGameObject *item) {
	static_cast<CPathItem *>(item)->setCanLeave();
}

int CPathItem_isReady(CGameObject *item) {
	return static_cast<CPathItem *>(item)->isReady();
}

CGameObject *CPathItem_getOccupant(CGameObject *item) {
	return static_cast<CPathItem *>(item)->_occupied;
}

int CPathItem_getFlags(CGameObject *item) {
	return static_cast<CPathItem *>(item)->_pathItemFlags;
}

int CMovementId_getIdName(CMovementId *movement) {
	return movement->_idName;
}

void CDialogSequence_reset(CDialogSequence *dialog) {
	dialog->reset();
}

void CDialogSequence_playNext(CDialogSequence *dialog) {
	dialog->playNext();
}

void CDialogSequence_skip(CDialogSequence *dialog) {
	dialog->skip();
}

void CDialogSequence_update(CDialogSequence *dialog) {
	dialog->update();
}

int CDialogSequence_getState(CDialogSequence *dialog) {
	return dialog->_playing;
}

void CHero_setHeroFlags(CGameObject *hero, int flags) {
	static_cast<CHero *>(hero)->_heroFlags = flags;
}

} // End of namespace Lostpilots

} // End of namespace NGI

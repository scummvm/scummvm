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
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"

// STUB bodies of the repository and scene queue functions not ported yet (declared in framework.h)

namespace NGI {

namespace Lostpilots {

static void standin(const char *name) {
	static Common::StringMap warned;

	if (warned.contains(name))
		return;

	warned.setVal(name, "");

	warning("STUB/untested: %s (stand-in)", name);
}

byte *loadRepositoryFile(const char *name, int *size) {
	standin("loadRepositoryFile");
	*size = 0;
	return nullptr;
}

void freeRepositoryFile(byte *data) {
	free(data);
}

Texture *lrGetTexture(int id) {
	standin("Repository_getTexture");
	return nullptr;
}

AniObject *lrCreateAniObject(int id) {
	standin("Repository_createAniObject");
	return nullptr;
}

bool lrCopyMovement(int id, CDxMovement *dest) {
	standin("Repository_copyMovement");
	return false;
}

int Scene_createQueue(CScene *scene) {
	standin("Scene_createQueue");
	return 0;
}

void Scene_deleteQueue(CScene *scene, int queueId) {
	standin("Scene_deleteQueue");
}

void Scene_setQueueParams(CScene *scene, int queueId, int x, int y) {
	standin("Scene_setQueueParams");
}

void Scene_runQueueCommands(CScene *scene, int queueId) {
	standin("Scene_runQueueCommands");
}

void Scene_clampToViewport(CScene *scene, int x, int y, int *volume, int *pan) {
	standin("Scene_clampToViewport");
	*volume = 0;
	*pan = 0;
}

bool Scene_playSoundInQueue(CScene *scene, int soundId, int flag, int queueId, int volume, int pan) {
	standin("Sound_play");
	return false;
}

CGameObject *Scene_findObjectAtPoint2(CScene *scene, int x, int y, const char *className, CGameObject *except) {
	standin("Scene_findObjectAtPoint2");
	return nullptr;
}

int CHeroTrigger_getFlag284(CGameObject *trigger) {
	standin("CHeroTrigger +284");
	return 0;
}

CGameObject *Scene_raycast(CScene *scene, int x1, int y1, int x2, int y2, const char *className) {
	standin("Scene_raycast");
	return nullptr;
}

void Scene_moveObjectChecked(CScene *scene, const WinRect &rect, CGameObject *source, int a6, int a7, int a8) {
	standin("Scene_moveObjectChecked");
}

int CMovementId_getId(CMovementId *movement) {
	standin("CMovementId +8");
	return 0;
}

// GameVar_findSubVarByAttrString (415C90): the child node of a class with sName = member
GameVar *findSubVar(GameVar *node, const char *className, const char *member) {
	const char *name = Serializable_memberName(member);

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		const char *value = child->getAttrAsString("sName");

		if (!scumm_stricmp(child->_varName.c_str(), className) && value && !scumm_stricmp(value, name))
			return child;
	}

	return nullptr;
}

} // End of namespace Lostpilots

} // End of namespace NGI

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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/ui.h"

// Stand-ins for the repository wrappers and the scene; delete this file when they are ported

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

void project_enterScene(int id, int flag) {
	warning("STUB/untested: project_enterScene(%d, %d)", id, flag);
}

int CVladimirScene_getLayer(CScene *scene, CGameObject *obj) {
	warning("STUB/untested: CVladimirScene_getLayer");

	return obj ? 0 : -1;
}

AniObject *repositoryCreateAniObject(CRepository *repo, int id, int noWrap) {
	warning("STUB/untested: repositoryCreateAniObject, the lostpilots one is used");

	return repo->createAniObject(id);
}

} // End of namespace Vladimir

} // End of namespace NGI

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

int CHeroTrigger_getFlag284(CGameObject *trigger) {
	standin("CHeroTrigger +284");
	return 0;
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

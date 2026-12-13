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

#include "common/file.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/utils.h"

namespace NGI {

namespace Popovich {

// GameVar_findSubVarByAttrString (439420); guard: the attribute must be a string
GameVar *GameVar_findSubVarByAttrString(GameVar *var, const char *attr, const char *value) {
	if (!var)
		return nullptr;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		GameVar *node = child->getAttr(attr);

		if (node && node->_varType == 2 && !scumm_stricmp(node->_value.stringValue, value))
			return child;
	}

	return nullptr;
}

// GameVar_findSubVarByAttrInt (439480)
GameVar *GameVar_findSubVarByAttrInt(GameVar *var, const char *attr, int value) {
	if (!var)
		return nullptr;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		GameVar *node = child->getAttr(attr);

		if (node && node->_value.intValue == value)
			return child;
	}

	return nullptr;
}

// GameVar_countSubVarsByName (439520); guard: no node
int GameVar_countSubVarsByName(GameVar *var, const char *name) {
	int count = 0;

	if (!var)
		return 0;

	for (GameVar *child = var->_subVars; child; child = child->_nextVarObj) {
		if (!scumm_stricmp(child->_varName.c_str(), name))
			count++;
	}

	return count;
}

// GameVar_createInt (439310)
GameVar *GameVar_createInt(const char *name, int value) {
	GameVar *var = new GameVar();

	var->_varName = name;
	var->_varType = 0;
	var->_value.intValue = value;

	return var;
}

// GameVar_ctorCopy (438E80); the field +36 of the node is not kept
GameVar *GameVar_ctorCopy(const GameVar *src, bool copyChildren, bool copySiblings) {
	GameVar *var = new GameVar();

	var->_varName = src->_varName;
	var->_varType = src->_varType;

	if (src->_varType == 2)
		var->_value.stringValue = scumm_strdup(src->_value.stringValue);
	else
		var->_value = src->_value;

	var->_parentVarObj = nullptr;
	var->_prevVarObj = nullptr;

	if (src->_firstChild) {
		var->_firstChild = GameVar_ctorCopy(src->_firstChild, true, true);

		for (GameVar *attr = var->_firstChild; attr; attr = attr->_nextVarObj)
			attr->_parentVarObj = var;
	} else {
		var->_firstChild = nullptr;
	}

	if (copyChildren && src->_subVars) {
		var->_subVars = GameVar_ctorCopy(src->_subVars, true, true);
		var->_subVars->_parentVarObj = var;

		for (GameVar *child = var->_subVars; child; child = child->_nextVarObj)
			child->_parentVarObj = var;
	} else {
		var->_subVars = nullptr;
	}

	if (copySiblings && src->_nextVarObj) {
		var->_nextVarObj = GameVar_ctorCopy(src->_nextVarObj, copyChildren, true);
		var->_nextVarObj->_prevVarObj = var;
	} else {
		var->_nextVarObj = nullptr;
	}

	return var;
}

// var_loadArchive (439CD0): readCGameVarObject (438CF0) reads an object of the class CGameVar
GameVar *var_loadArchive(const Common::Path &path) {
	Common::File file;

	if (!file.open(path))
		return nullptr;

	MfcArchive archive(&file);

	return archive.readClass<GameVar>();
}

// loadFileRaw (43B160): the whole file, the original allocates with ngiAlloc
byte *loadFileRaw(const Common::Path &path) {
	Common::File file;

	// guard: a node without a font name asks for the empty file, the open fails in the original
	if (path.empty())
		return nullptr;

	if (!file.open(path))
		return nullptr;

	const uint32 size = file.size();
	byte *data = static_cast<byte *>(malloc(size));

	file.read(data, size);

	return data;
}

// writeFile (43B240)
void writeFile(const Common::Path &path, const byte *data, uint32 size) {
	Common::DumpFile file;

	if (file.open(path))
		file.write(data, size);
}

} // End of namespace Popovich

} // End of namespace NGI

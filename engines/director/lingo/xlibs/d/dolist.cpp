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

/*************************************
 *
 * USED IN:
 * Secrets of the Pyramids (Mac)
 * Mindscape's Wonder Land (Mac)
 * Grackon's Curse (Mac)
 * Return to Jurassic (Mac)
 * Ednovation demos (Mac)
 *
 *************************************/

#include "director/alert.h"
#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/d/dolist.h"

/**************************************************
 *
 * USED IN:
 * The Apartment (XCMDGlue)
 *
 **************************************************/

/*
 * HyperCard XCMD
 * DoList okTitle, cancelTitle, items, mode [, left, top]
 * DoList dialogID, items, mode
 *   items: separated by commas
 *   mode: "DIS" and "CON" select several items, all others one
 * The result is the number of selected items and the items, separated by commas, or 0 after Cancel
 */

namespace Director {

const char *const DoListXCMD::xlibName = "DoList";
const XlibFileDesc DoListXCMD::fileNames[] = {
	{ "DoList",		nullptr },
	{ nullptr,		nullptr },
};

static const BuiltinProto builtins[] = {
	{ "DoList", DoListXCMD::m_doList, -1, 0, 200, CBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void DoListXCMD::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void DoListXCMD::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

void DoListXCMD::m_doList(int nargs) {
	// Lingo has Unicode, the dialog the characters of its font
	Common::StringArray args;
	for (int i = 0; i < nargs; i++)
		args.insert_at(0, g_lingo->pop().asString().decode(Common::kUtf8).encode(g_director->getPlatformEncoding()));

	g_lingo->_theResult = Datum(Common::String("0"));
	if (args.size() == 3) {
		warning("STUB: DoListXCMD::m_doList: The dialog '%s' of a resource file", args[0].c_str());
		return;
	}

	if (args.size() != 4 && args.size() != 6) {
		warning("DoListXCMD::m_doList: Unsupported number of arguments: %d", args.size());
		return;
	}

	Common::StringArray items(1);
	for (uint i = 0; i < args[2].size(); i++) {
		if (args[2][i] == ',')
			items.push_back(Common::String());
		else
			items.back() += args[2][i];
	}

	const ListMode mode = args[3].equalsIgnoreCase("DIS") ? kListDisjoint : args[3].equalsIgnoreCase("CON") ? kListContiguous : kListSingle;
	const Common::Point pos = args.size() == 6 ? Common::Point(atoi(args[4].c_str()), atoi(args[5].c_str())) : Common::Point(100, 100);

	const Common::Array<int> selected = showListDialog(pos, args[0], args[1], items, mode);
	Common::String result = Common::String::format("%d", selected.size());
	for (int i : selected)
		result += "," + items[i];
	g_lingo->_theResult = Datum(result.decode(g_director->getPlatformEncoding()).encode(Common::kUtf8));
}

}

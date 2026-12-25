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

#include "common/tokenizer.h"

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
 * DoList okTitle, cancelTitle, items [, mode [, left, top]]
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
	Common::StringArray args;
	for (int i = 0; i < nargs; i++)
		args.insert_at(0, g_lingo->pop().asString());

	// shortcut: only one item can be selected, extend the dialog when a movie uses the other modes
	if (args.size() != 4 && args.size() != 6) {
		warning("DoListXCMD::m_doList: Unsupported number of arguments: %d", args.size());
		g_lingo->_theResult = Datum(Common::String("0"));
		return;
	}
	if (args[3].hasPrefixIgnoreCase("DIS") || args[3].hasPrefixIgnoreCase("CON"))
		warning("STUB: DoListXCMD::m_doList: Selecting several items");

	Common::StringArray items = Common::StringTokenizer(args[2], ",").split();
	const Common::Point pos = args.size() == 6 ? Common::Point(atoi(args[4].c_str()), atoi(args[5].c_str())) : Common::Point(100, 100);
	const int selected = showListDialog(pos, args[0], args[1], items);
	g_lingo->_theResult = Datum(selected < 0 ? Common::String("0") : "1," + items[selected]);
}

}

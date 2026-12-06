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

#include "common/algorithm.h"
#include "common/memstream.h"
#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/xmlnode.h"
#include "ngi/debugger/testmode.h"

namespace NGI {

namespace {

uint g_failed = 0;

void check(bool ok, const char *name) {
	if (!ok)
		g_failed++;
	warning("XMLCHECK %s %s", ok ? "PASS" : "FAIL", name);
}

XmlNode *parseText(const char *text) {
	const uint size = strlen(text);
	byte *copy = static_cast<byte *>(malloc(size));
	memcpy(copy, text, size);
	return loadXmlDocument(new Common::MemoryReadStream(copy, size, DisposeAfterUse::YES), "xmlcheck");
}

void checkDocument() {
	Common::ScopedPtr<XmlNode> document(parseText("<?xml version=\"1.0\"?><ROOT a=\"1\" b=\"2 3\" c=\"x y z w\" e=\"\"><ONE n=\"1\"/><TWO n=\"2\"><THREE/></TWO><ONE n=\"3\"/></ROOT>"));
	check(document != nullptr, "loadXmlDocument(stream) parses");
	if (!document)
		return;
	const XmlNode &root = document->first();
	check(root.name() == "ROOT" && root.childCount() == 3 && root.attrCount() == 4, "document: root, children and attributes");
	check(root.child("TWO").first().name() == "THREE" && root[2].attrInt("n", 0) == 3, "document: tree shape");

	// the order of the attributes is the order of the parser, so they are compared as a set
	Common::Array<Common::String> pairs;
	bool consistent = true;
	for (uint i = 0; i < root.attrCount(); i++) {
		pairs.push_back(Common::String(root.attrName(i)) + "=" + root.attrValue(i));
		consistent = consistent && Common::String(root.attrValue(i)) == root.attrStr(root.attrName(i), "?");
	}
	Common::sort(pairs.begin(), pairs.end());
	check(pairs.size() == 4 && pairs[0] == "a=1" && pairs[1] == "b=2 3" && pairs[2] == "c=x y z w" && pairs[3] == "e=", "attrName(i), attrValue(i) list every attribute");
	check(consistent, "attrValue(i) is the value of attrName(i)");
	check(Common::String(root.attrName(9)) == root.attrName(0) && Common::String(root.attrValue(9)) == root.attrValue(0), "attrName/attrValue out of range: the first attribute");
	check(Common::String(root.child("TWO").first().attrName(0)).empty() && Common::String(root.child("TWO").first().attrValue(3)).empty(), "attrName/attrValue without attributes: empty");
	check(Common::String(root.child("NOPE").attrName(0)).empty(), "attrName of a node that was not found: empty");

	Common::ScopedPtr<XmlNode> vectors(parseText("<?xml version=\"1.0\"?><V col=\"1.0 0.646 0.592 0.529\" col2=\"0.5\" v4=\"1 2 3 4\" v3=\"5 6 7\" v1=\"0.5\" f=\"0.5 -1.25 2e1 3\" bad=\"a b\"/>"));
	if (!vectors) {
		check(false, "attrVector4: the test document");
		return;
	}
	const XmlNode &node = vectors->first();
	const XmlVector4 full = node.attrVector4("v4", 0, 0, 0, 0);
	check(full.x == 1 && full.y == 2 && full.z == 3 && full.w == 4, "attrVector4: four numbers");
	const XmlVector4 three = node.attrVector4("v3", 9, 9, 9, 9);
	check(three.x == 5 && three.y == 6 && three.z == 7 && three.w == 0, "attrVector4: a missing number is 0");
	const XmlVector4 one = node.attrVector4("v1", 9, 9, 9, 9);
	check(one.x == 0.5f && one.y == 0 && one.z == 0 && one.w == 0, "attrVector4: one number");
	const XmlVector4 floats = node.attrVector4("f", 0, 0, 0, 0);
	check(floats.x == 0.5f && floats.y == -1.25f && floats.z == 20.0f && floats.w == 3.0f, "attrVector4: floats");
	const XmlVector4 text = node.attrVector4("bad", 9, 9, 9, 9);
	check(text.x == 0 && text.y == 0 && text.z == 0 && text.w == 0, "attrVector4: no numbers");
	const XmlVector4 defaults = node.attrVector4("missing", 7, 8, 9, 10);
	check(defaults.x == 7 && defaults.y == 8 && defaults.z == 9 && defaults.w == 10, "attrVector4: the defaults of a missing attribute");
	const XmlVector2 pair = node.attrVector2("v4", 0, 0);
	check(pair.x == 1 && pair.y == 2, "attrVector2 is as it was");

	const XmlColor color = node.attrColor("col", 0, 0, 0, 0);
	check(color.a == 1.0f && color.r == 0.646f && color.g == 0.592f && color.b == 0.529f, "attrColor: the first number is the alpha");
	const XmlColor partial = node.attrColor("col2", 9, 9, 9, 9);
	check(partial.a == 0.5f && partial.r == 0 && partial.g == 0 && partial.b == 0, "attrColor: a missing number is 0");
	const XmlColor colorDefaults = node.attrColor("missing", 0.1f, 0.2f, 0.3f, 0.4f);
	check(colorDefaults.r == 0.1f && colorDefaults.g == 0.2f && colorDefaults.b == 0.3f && colorDefaults.a == 0.4f, "attrColor: the defaults of a missing attribute");

	check(loadXmlDocument(static_cast<Common::SeekableReadStream *>(nullptr), "none") == nullptr, "loadXmlDocument(null stream) fails");
}

void checkCapture() {
	XmlCapture capture;
	Common::StringMap none;
	Common::StringMap rootValues;
	rootValues["a"] = "1";
	Common::StringMap itemValues;
	itemValues["id"] = "7";

	check(!capture.active() && capture.root().empty() && !capture.add("X", 4, none) && !capture.isRootClosing(3), "capture: nothing before start");
	capture.start("PHYSICS", 3, rootValues);
	check(capture.active() && capture.root().name() == "PHYSICS" && capture.root().attrInt("a", 0) == 1, "capture: start");
	check(capture.isRootClosing(3) && !capture.isRootClosing(4), "capture: the closing node of the root");
	check(capture.add("MAT", 4, itemValues) && capture.add("X", 5, none) && capture.add("Y", 4, none), "capture: nodes below the root");
	check(!capture.add("Z", 6, none) && !capture.add("W", 3, none) && !capture.add("V", 2, none), "capture: nodes too deep or not below the root");
	const XmlNode &root = capture.root();
	check(root.childCount() == 2 && root[0u].name() == "MAT" && root[0u].attrInt("id", 0) == 7 && root[0u].first().name() == "X" && root[1u].name() == "Y", "capture: tree shape");
	capture.start("PHYSOBJ", 5, none);
	check(capture.root().name() == "PHYSOBJ" && capture.root().childCount() == 0 && capture.isRootClosing(5), "capture: a new start drops the old one");
	capture.clear();
	check(!capture.active() && capture.root().empty(), "capture: clear");
}

void checkIds() {
	if (!g_ngi->_gameProject) {
		check(false, "ObjectIdList::find: no project");
		return;
	}
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	check(ids.find("SC_1") == 301 && ids.find("SC_COMMON") == 321, "ObjectIdList::find: known names");
	uint32 byFind = 0;
	check(ids.findId("ANI_MAN", byFind) && ids.find("ANI_MAN") == byFind, "ObjectIdList::find: same as findId");
	check(ids.find("NO_SUCH_ID_XYZ") == 0 && ids.find("") == 0, "ObjectIdList::find: unknown and empty names give 0");
}

} // End of anonymous namespace

void runXmlCheck() {
	g_failed = 0;
	checkDocument();
	checkCapture();
	checkIds();
	if (g_failed)
		warning("XMLCHECK FAILED %u", g_failed);
	else
		warning("XMLCHECK ALL PASSED");
	g_ngi->quitGame();
}

} // End of namespace NGI

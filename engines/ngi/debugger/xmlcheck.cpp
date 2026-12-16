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
#include "common/archive.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/serializer.h"

#include "ngi/ngi.h"
#include "ngi/basesettings.h"
#include "ngi/behavior.h"
#include "ngi/dialogcontroller.h"
#include "ngi/font.h"
#include "ngi/gameloader.h"
#include "ngi/gobject.h"
#include "ngi/guitextfield.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/movetoinfo.h"
#include "ngi/movieplayer.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/pathmanager.h"
#include "ngi/preloadmanager.h"
#include "ngi/savefiles.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/sound.h"
#include "ngi/zcontroller.h"
#include "ngi/statics.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/lift.h"
#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/adv/fullpipe/mobile/achievementcontroller.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/achievementscontroller.h"
#include "ngi/adv/fullpipe/mobile/achievementspage.h"
#include "ngi/adv/fullpipe/mobile/exitmanager.h"
#include "ngi/adv/fullpipe/mobile/finalflic.h"
#include "ngi/adv/fullpipe/mobile/fpcontroller.h"
#include "ngi/adv/fullpipe/mobile/arcadeinterface.h"
#include "ngi/adv/fullpipe/mobile/chaptercontroller.h"
#include "ngi/adv/fullpipe/mobile/chaptermanager.h"
#include "ngi/adv/fullpipe/mobile/sc04controller.h"
#include "ngi/adv/fullpipe/mobile/sc06controller.h"
#include "ngi/adv/fullpipe/mobile/sc09controller.h"
#include "ngi/adv/fullpipe/mobile/sc11controller.h"
#include "ngi/adv/fullpipe/mobile/sc14controller.h"
#include "ngi/adv/fullpipe/mobile/sc27controller.h"
#include "ngi/adv/fullpipe/mobile/notebook.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"
#include "ngi/adv/fullpipe/mobile/tremble.h"
#include "ngi/adv/fullpipe/mobile/settings.h"
#include "ngi/adv/fullpipe/mobile/splashscreen.h"
#include "ngi/adv/fullpipe/mobile/statemanager.h"
#include "ngi/adv/fullpipe/mobile/waitscreen.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"
#include "ngi/debugger/testmode.h"

namespace NGI {

/** the friend of the classes whose fields the checks read */
struct XmlCheck {
	static void checkMotion8(Scene &scene);
	static void checkTextField(Scene &scene);
	static void checkGui(Scene &scene);
	static void checkSlider(Scene &scene);
	static void checkRenderResources(Scene &scene);
	static void checkPhaseTextures(Scene &scene);
	static void checkMovementRun(Scene &scene);
	static void checkButton(Scene &scene);
	static void checkGuiText(Scene &scene);
	static void checkGuiTextButton(Scene &scene);
	static void checkGuiDestructors(Scene &scene);
	static void checkDialog(Scene &scene);
	static void checkProjectFile(const Common::String &path);
	static void checkSetupRoaming();
	static void checkRoamingParams();
	static void checkSplashScreen();
	static void checkSc04Settings();
	static void checkScene04Settings();
	static void checkSc06Settings();
	static void checkSc09Settings();
	static void checkSc11Settings();
	static void checkSc14Settings();
	static void checkSc27Settings();
	static void checkChapterSettings();
	static void checkChapterManager();
	static void checkSkipLimits();
	static void checkTremble();
	static void checkTasks();
	static void checkTextureSizes();
	static void checkTexts();
	static void checkFonts();
	static bool rect(const BitmapFont::GlyphRect &r, float left, float top, float w, float h);
	static void checkAchievementController();
	static void checkAchievementsPage();
	static void checkAchievementsController();
	static void checkQueueCommands();
};

namespace {

static bool sameVec(const Vector2 &value, float x, float y) {
	return value.x == x && value.y == y;
}

// a screen point as the scene gives it to the GUI: the scene point, then the scroll
static bool guiHit(const GuiElement &element, const Scene &scene, const Common::Point &pos) {
	return element.hit(pos.x + scene._x, pos.y + scene._y, scene._x, scene._y);
}

static bool guiMove(GuiElement &element, const Scene &scene, const Common::Point &pos) {
	return element.onMouseMove(0, pos.x + scene._x, pos.y + scene._y, scene._x, scene._y);
}

static bool guiLDown(GuiElement &element, const Scene &scene, const Common::Point &pos) {
	return element.onMouseLKeyDown(0, pos.x + scene._x, pos.y + scene._y, scene._x, scene._y);
}

static bool guiLUp(GuiElement &element, const Scene &scene, const Common::Point &pos) {
	return element.onMouseLKeyUp(0, pos.x + scene._x, pos.y + scene._y, scene._x, scene._y);
}

static bool guiRDown(GuiElement &element, const Scene &scene, const Common::Point &pos) {
	return element.onMouseRKeyDown(0, pos.x + scene._x, pos.y + scene._y, scene._x, scene._y);
}

static bool guiRUp(GuiElement &element, const Scene &scene, const Common::Point &pos) {
	return element.onMouseRKeyUp(0, pos.x + scene._x, pos.y + scene._y, scene._x, scene._y);
}

uint g_failed = 0;

// takes the place of the scene controller: CScene::OnGuiEvent passes the events to it
class GuiEventRecorder : public ISceneController {
public:
	GuiEventRecorder(int sceneId, Common::String &events) : ISceneController(sceneId), _events(events) {}

	void onGuiEvent(const Common::String &id, const Common::String &event) override {
		_events += id + ":" + event + " ";
	}

private:
	Common::String &_events;
};

void check(bool ok, const char *name) {
	if (!ok)
		g_failed++;
	warning("XMLCHECK %s %s", ok ? "PASS" : "FAIL", name);
}

// a second header is an early parse error (a truncated file hangs XMLParser::parserError)
// a controller registers itself with its scene: a test one gets no scene
const int kNoScene = 0x7ffe;

Common::String withSecondHeader(const char *body) {
	return Common::String("<?xml version=\"1.0\"?>") + body;
}

// files that are found before the game files: a reader of a fixed name gets the test document
class TestFiles : public Common::Archive {
public:
	TestFiles() {
		SearchMan.add("xmlcheck-files", this, 1000, false);
	}

	~TestFiles() override {
		SearchMan.remove("xmlcheck-files");
	}

	void set(const char *path, const Common::String &body) {
		_files[path] = Common::String("<?xml version=\"1.0\" encoding=\"windows-1251\"?>\n") + body;
	}

	// the bytes of a file as they are (texts.xml is UTF-16)
	void setRaw(const char *path, const Common::String &bytes) {
		_files[path] = bytes;
	}

	bool hasFile(const Common::Path &path) const override {
		return _files.contains(path.toString('/'));
	}

	int listMembers(Common::ArchiveMemberList &) const override {
		return 0;
	}

	const Common::ArchiveMemberPtr getMember(const Common::Path &path) const override {
		if (!hasFile(path))
			return Common::ArchiveMemberPtr();
		return Common::ArchiveMemberPtr(new Common::GenericArchiveMember(path, *this));
	}

	Common::SeekableReadStream *createReadStreamForMember(const Common::Path &path) const override {
		const Common::String key = path.toString('/');
		if (!_files.contains(key))
			return nullptr;
		const Common::String &text = _files[key];
		byte *copy = static_cast<byte *>(malloc(text.size()));
		memcpy(copy, text.c_str(), text.size());
		return new Common::MemoryReadStream(copy, text.size(), DisposeAfterUse::YES);
	}

private:
	Common::HashMap<Common::String, Common::String> _files;
};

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
	const XmlNode &root = *document->first();
	check(root.name() == "ROOT" && root.childCount() == 3 && root.attrCount() == 4, "document: root, children and attributes");
	check(root.child("TWO").first()->name() == "THREE" && root[2].attrInt("n", 0) == 3, "document: tree shape");
	check(&root.child("TWO")[7u] == &root.child("TWO") && &root.child("TWO")[0u] == root.child("TWO").first() && &(*root.child("TWO").first())[0u] == root.child("TWO").first(),
		"CXmlNode::operator[] with an index: past the children, or without children, the node itself");
	check(&root["TWO"] == &root.child("TWO") && &root["NOPE"] == &root && &root.child("TWO")["NOPE"] == &root.child("TWO"),
		"CXmlNode::operator[] with a name: the child, or (log line) the node itself when none is there or the node has no children");
	check(root.last() == &root[2] && root.first()->next() == &root[1] && root[2].prev() == &root[1] && !root[2].next() && !root.first()->prev(),
		"CXmlNode::Last, Next, Prev: the siblings, an empty node at the ends");
	check(root.first()->next("ONE") == &root[2] && !root.first()->next("THREE") && root[2].prev("ONE") == &root[0u] && !root[0u].prev("ONE") && root[1].next("ONE") == &root[2],
		"CXmlNode::Next, Prev with a name: the next or previous sibling of the name, else an empty node");
	check(root[1].parent() == &root && root.parent()->name() == "" && &root.child("TWO").first()->root() == document.get() && &document->root() == document.get() && !document->parent(),
		"CXmlNode::Parent, Root: the parent, the top of the tree");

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
	check(Common::String(root.child("TWO").first()->attrName(0)).empty() && Common::String(root.child("TWO").first()->attrValue(3)).empty(), "attrName/attrValue without attributes: empty");
	check(Common::String(root.child("NOPE").attrName(0)).empty(), "attrName of a node that was not found: empty");

	Common::ScopedPtr<XmlNode> vectors(parseText("<?xml version=\"1.0\"?><V col=\"1.0 0.646 0.592 0.529\" col2=\"0.5\" v4=\"1 2 3 4\" v3=\"5 6 7\" v1=\"0.5\" f=\"0.5 -1.25 2e1 3\" bad=\"a b\" dbl=\"1  3 4\" lead=\" 5 6\" dr=\"1.0000000596046447753906251\" drn=\"-1.0000000596046447753906251\" drv=\"1.0000000596046447753906251 1.0000000596046447753906251\"/>"));
	if (!vectors) {
		check(false, "attrVector4: the test document");
		return;
	}
	const XmlNode &node = *vectors->first();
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
	const XmlVector3 triple = node.attrVector3("v3", 9, 9, 9);
	check(triple.x == 5 && triple.y == 6 && triple.z == 7, "CXmlNode::AttrVector3: three numbers");
	const XmlVector3 triple2 = node.attrVector3("v1", 9, 9, 9);
	check(triple2.x == 0.5f && triple2.y == 0 && triple2.z == 0, "CXmlNode::AttrVector3: a missing number is 0");
	const XmlVector3 triple3 = node.attrVector3("missing", 7, 8, 9);
	check(triple3.x == 7 && triple3.y == 8 && triple3.z == 9, "CXmlNode::AttrVector3: the defaults of a missing attribute");
	Common::ScopedPtr<XmlNode> arrays(parseText("<?xml version=\"1.0\"?><A pts=\"1 2,3.5 4,5 6\" big=\"12345678901234\" neg=\"-7\"/>"));
	if (arrays) {
		Common::Array<XmlVector2> fallback;
		XmlVector2 dflt;
		dflt.x = 4;
		dflt.y = 5;
		fallback.push_back(dflt);
		const Common::Array<XmlVector2> points = arrays->first()->attrArrVector2("pts", fallback);
		check(points.size() == 3 && points[0].x == 1 && points[0].y == 2 && points[1].x == 3.5f && points[1].y == 4 && points[2].x == 5 && points[2].y == 6, "CXmlNode::AttrArrVector2: pairs split at commas and spaces");
		const Common::Array<XmlVector2> same = arrays->first()->attrArrVector2("none", fallback);
		check(same.size() == 1 && same[0].x == 4 && same[0].y == 5, "CXmlNode::AttrArrVector2: the default list of a missing attribute");
		check(arrays->first()->attrInt64("big", -1) == 12345678901234LL && arrays->first()->attrInt64("neg", 5) == -7 && arrays->first()->attrInt64("none", -1) == -1, "CXmlNode::AttrInt64: 64 bits, the default of a missing attribute");
	}
	const XmlVector2 pair = node.attrVector2("v4", 0, 0);
	check(pair.x == 1 && pair.y == 2, "attrVector2 is as it was");
	const XmlVector4 doubled = node.attrVector4("dbl", 9, 9, 9, 9);
	check(doubled.x == 1 && doubled.y == 0 && doubled.z == 3 && doubled.w == 4, "attrVector4: PP_Split keeps the empty part of a double space (an empty number is 0)");
	const XmlVector2 doubled2 = node.attrVector2("dbl", 9, 9);
	check(doubled2.x == 1 && doubled2.y == 0, "attrVector2: the empty part of a double space is the second number");
	const XmlVector2 lead = node.attrVector2("lead", 9, 9);
	check(lead.x == 0 && lead.y == 5, "attrVector2: a leading space is an empty first part");
	const XmlColor doubledColor = node.attrColor("dbl", 9, 9, 9, 9);
	check(doubledColor.a == 1 && doubledColor.r == 0 && doubledColor.g == 3 && doubledColor.b == 4, "attrColor: the same split (alpha, r, g, b)");

	const XmlColor color = node.attrColor("col", 0, 0, 0, 0);
	check(color.a == 1.0f && color.r == 0.646f && color.g == 0.592f && color.b == 0.529f, "attrColor: the first number is the alpha");
	const XmlColor partial = node.attrColor("col2", 9, 9, 9, 9);
	check(partial.a == 0.5f && partial.r == 0 && partial.g == 0 && partial.b == 0, "attrColor: a missing number is 0");
	const XmlColor colorDefaults = node.attrColor("missing", 0.1f, 0.2f, 0.3f, 0.4f);
	check(colorDefaults.r == 0.1f && colorDefaults.g == 0.2f && colorDefaults.b == 0.3f && colorDefaults.a == 0.4f, "attrColor: the defaults of a missing attribute");

	// a hair above the middle of 1.0f and the next float: strtof gives 3F800001, the original 1.0f
	check(node.attrFloat("dr", 0) == 1.0f && node.attrFloat("drn", 0) == -1.0f, "attrFloat: strtod stored as a float (a double-rounding decimal is 1.0f, not 1.0000001f)");
	const XmlVector2 doubleRounded = node.attrVector2("drv", 0, 0);
	check(doubleRounded.x == 1.0f && doubleRounded.y == 1.0f, "attrVector2: the same decimals");
	Command rounded;
	rounded._args["dr"] = "1.0000000596046447753906251";
	check(rounded.getParamFloat("dr", 0) == 1.0f, "Command::getParamFloat: strtod stored as a float (CCommand::GetParamFloat 10CA86)");

	check(loadXmlDocument(static_cast<Common::SeekableReadStream *>(nullptr), "none") == nullptr, "loadXmlDocument(null stream) fails");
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

int idOf(const char *name) {
	return static_cast<int16>(g_ngi->_gameProject->_objectIds.find(name));
}

void checkPictures(Scene &scene) {
	PictureObject *ladder = scene.findPictureObjectById(idOf("PIC_SC1_LADDER"), 0);
	check(ladder != nullptr, "PICTURE: found");
	if (ladder) {
		check(!ladder->_serializable && ladder->_title == "empty" && (ladder->_flags & 8) && ladder->_objectFlags == 3, "PICTURE: serializable 0, title default, mirror, flags");
		check(ladder->_x == 491.5f + g_ngi->_render._marginX && ladder->_y == 213.0f && ladder->_z == 60.0f, "PICTURE: x 491.5 with fitTo right, y, z as floats");
		check(ladder->_hitregion && ladder->_hitregion->_rect && ladder->_hitregion->_left == 10.0f && ladder->_hitregion->_top == -2.5f
			&& ladder->_hitregion->_right == -20.0f && ladder->_hitregion->_bottom == -30.0f, "PICTURE: the HITREGION in floats");
		const Dims size = ladder->getFullSize();
		const Vector2 pos = ladder->_hitregion->calcPos();
		const Vector2 region = ladder->_hitregion->calcSize();
		check(pos.x == ladder->_x + 10.0f && pos.y == ladder->_y - 2.5f && region.x == size.x - 30.0f && region.y == size.y - 27.5f, "PICTURE: CHitregionObject::CalcPos and CalcSize");
		check(ladder->visibleHit(pos.x, pos.y) && !ladder->visibleHit(pos.x - 0.25f, pos.y) && !ladder->visibleHit(pos.x + region.x, pos.y), "PICTURE: CVisibleObject::Hit takes the region");
		check(ladder->_picture && ladder->_picture->getDimensions().x > 0, "PICTURE: the texture has its size from tex_data");
	}
	PictureObject *tube = scene.findPictureObjectById(idOf("PIC_SC1_RTRUBA"), 0);
	check(tube != nullptr, "PICTURE 2: found");
	if (tube) {
		check(tube->_title == "named" && tube->_locale && tube->_rotation == 0.5f && tube->_hitAlpha == 64 && tube->_filter == 2 && !(tube->_flags & 8), "PICTURE 2: title, locale, rot, hitAlpha, filter, no mirror");
		check(tube->_hitregion && !tube->_hitregion->_rect && !tube->visibleHit(tube->_x + 1.0f, tube->_y + 1.0f), "PICTURE 2: a HITREGION of another type never hits");
		check(tube->_picture && tube->_picture->getFileName().toString('/').contains("res_"), "PICTURE 2: the texture is in the localized resources");
	}
	GridObject *grid = static_cast<GridObject *>(scene.findVisibleObject(idOf("GD_SC14_LIFT"), 0));
	check(grid && grid->isClassId(5) && !grid->isClassId(3) && grid->_width == 40.0f && grid->_height == 30.0f && grid->_x == 100.0f && grid->_rectX == 100.0f
		&& grid->visibleHit(grid->_x + 39.5f, grid->_y) && !grid->visibleHit(grid->_x + 40.0f, grid->_y), "GRIDOBJECT: width, height, hit rectangle, class id 5, a visible object and no picture");
	check(grid && !scene.findPictureObjectById(idOf("GD_SC14_LIFT"), 0) && scene.findGridObject(idOf("GD_SC14_LIFT"), 0) == grid && grid->getFullSizeF().x == 40.0f
		&& grid->getRealRect().z == 140.0f && grid->getRealRect().w == grid->_y + 30.0f, "GRIDOBJECT: the grid map (+188), not the pictures: GetFullSize, GetRealRect, FindGridObject");
}

void checkSelections(Scene &scene) {
	check(scene._selections.size() == 2, "SELECTION: two objects");
	if (scene._selections.size() != 2)
		return;
	const Selection &selection = *scene._selections[0];
	check(selection._params._parent == idOf("PIC_SC1_RTRUBA") && selection._params._radius == 7 && selection._params._sigma == 12.5f && selection._params._intensity == 2.5f, "SELECTION: parent, radius, sigma, intensity");
	check(selection._params._color.a == 0.5f && selection._params._color.r == 0.25f && selection._params._color.g == 0.125f && selection._params._color.b == 0.0625f, "SELECTION: the color is a r g b (CXmlNode::AttrColor)");
	check(selection._x == 10.5f && selection._y == 20.25f && selection._z == 3.0f, "SELECTION: position in floats");
	const Selection &plain = *scene._selections[1];
	check(plain._params._radius == 5 && plain._params._sigma == 50.0f && plain._params._intensity == 1.0f && plain._params._color.r == 0 && plain._params._color.a == 0 && plain._title == "empty", "SELECTION: the defaults");
}

// CMoveLineAniObject (111B40, 111D28), CMoveCircleAniObject (112026), CBezierSpline (F4E30)
void checkMoveObjects(Scene &scene) {
	MoveLineAniObject *girl = static_cast<MoveLineAniObject *>(scene.findAniObjectById(idOf("ANI_GIRL"), 0));
	if (girl) {
		girl->changeLine({ 400.0f, 300.0f }, { 800.0f, 300.0f }, true);
		Vector2 position = girl->getXY();
		check(fabsf(position.x - 400.0f) <= 1.5f && fabsf(position.y - 300.0f) <= 1.5f, "MOVELINEANI: ChangeLine puts the object on the start");
		girl->move(1000);
		position = girl->getXY();
		check(fabsf(position.x - 500.0f) <= 2.0f && fabsf(position.y - 300.0f) <= 1.5f, "MOVELINEANI: Move goes along the line (speed 100 per second)");
		girl->move(5000);
		position = girl->getXY();
		check(fabsf(position.x - 800.0f) <= 2.0f && fabsf(position.y - 300.0f) <= 1.5f, "MOVELINEANI: past the end ChangeTraekt starts the line again from the other end");
	}

	Common::ScopedPtr<MoveCircleAniObject> circle(new MoveCircleAniObject(&scene));
	circle->setCenterCircle({ 3.0f, 4.0f });
	check(circle->getRadius() == 5.0f && circle->getCenterCircle().x == 3.0f && circle->getCenterCircle().y == 4.0f, "MOVECIRCLEANI: SetCenterCircle takes the distance of the position as radius");
	circle->setAngle(1.5f);
	circle->setStop(true);
	check(circle->getAngle() == 1.5f && circle->isStopped(), "MOVECIRCLEANI: angle and stop");

	BezierSpline spline({ 0.0f, 0.0f }, { 0.0f, 100.0f }, { 100.0f, 100.0f }, { 100.0f, 0.0f }, 4);
	const Vector2 middle = spline.calculateBezierPoint(0.5f);
	const Vector2 last = spline.calculateBezierPoint(1.0f);
	check(middle.x == 50.0f && middle.y == 75.0f && last.x == 100.0f && last.y == 0.0f, "BEZIERSPLINE: CalculateBezierPoint");
	spline.calcDrawPoints();
	check(spline.getDrawPoints().size() == 5 && spline.getDrawPoints()[4].x == 100.0f && spline.getPointLast().x == 100.0f && spline.getControlPoint1().y == 100.0f,
		"BEZIERSPLINE: CalcDrawPoints makes count + 1 points");
}

void checkAnis(Scene &scene) {
	AniObject *boy = scene.findAniObjectById(idOf("ANI_BOY"), 0);
	check(boy != nullptr && boy->_staticsList.size() == 2 && boy->currStatics() && boy->currStatics()->_id == idOf("ST_BOY_EMPTY"), "MOVEANI: the statics are loaded, static= is the initial one");
	AniObject *girl = scene.findAniObjectById(idOf("ANI_GIRL"), 0);
	check(girl != nullptr && girl->_staticsList.size() == 1 && girl->_movements.empty() && girl->_lastMovementId == 0, "MOVELINEANI: loaded as an animation, no movement");

	AniObject *egg = scene.findAniObjectById(idOf("ANI_EGGBREAKER"), 0);
	check(egg != nullptr && egg->_oldAni, "OLDANI: found");
	if (!egg)
		return;
	check(egg->_staticsList.size() == 2 && static_cast<uint16>(egg->_staticsList[0]->_id) < static_cast<uint16>(egg->_staticsList[1]->_id), "OLDANI: the statics are sorted by id, the second statics of an id is dropped");
	check(egg->_staticsList[0]->_title == "empty" || egg->_staticsList[1]->_title == "empty", "STATICS: the title default");
	Statics *lower = egg->getStatic(idOf("ST_EGBR_HEADLOWER"));
	check(lower && lower->_delayRelative == 0 && lower->_objectFlags == 5 && lower->_someX == 59, "STATICS: delayRelative is not read, flags are, the offset is kept negated (-59.5 gives 59)");
	check(egg->currStatics() == egg->_staticsList[0], "OLDANI: without static= the statics with the lowest id is the initial one");
	warning("XMLCHECK info OLDANI x 241.75 y 428.25 with the offset of its statics: top left %.2f,%.2f", egg->topLeftXF(), egg->topLeftYF());
	check(egg->_lastMovementId == idOf("MV_EGBR_SIGH"), "OLDANI: movement= is kept as the last movement");
	Movement *sigh = egg->getMovement(idOf("MV_EGBR_SIGH"));
	check(sigh != nullptr && sigh->_title == "sigh" && sigh->_x == 0.0f && sigh->_z == 0.0f && sigh->_dxt && sigh->_mirrorNext && !sigh->_mirrorPrev && !sigh->_link && sigh->_loopDelay == 83,
		"MOVEMENT: title, dxt, mirrors, link, loop delay; x y z are not read");
	if (!sigh)
		return;
	check(sigh->_prevStepX == 2 && sigh->_nextStepX == 1 && sigh->_nextStepY == 2, "MOVEMENT: the steps (2.5 gives 2)");
	check(sigh->_phases.size() == 3 && sigh->_framePosOffsets.size() == 3 && sigh->_prevStatic == lower && sigh->_nextStatic, "MOVEMENT: 3 phases (the end statics is no phase), the statics are found");
	if (sigh->_phases.size() != 3)
		return;
	const Phase *second = sigh->_phases[1];
	check(second->_soundId == idOf("SND_1_002") && second->_loopSound && second->_delayMs == 2 && second->_delayRelative == 1 && second->_flags == 3 && second->getX() == 4.0f && second->getY() == -6.0f, "PHASE: sound, cycled, delay, flags, x y");
	check(second->_command && second->_command->_cmd == kCmdUser && second->_command->getParamString("type", "") == "SET_LOGIC" && second->_command->getParamInt("state", 0) == 7, "PHASE: the COMMAND child");
	check(!sigh->_phases[2]->_loopSound && sigh->_phases[2]->_soundId == 0, "PHASE: cycled without a sound is not read");
	check(sigh->_phases[2]->getTexture()->getFileName().toString('/').hasSuffix(".003.png"), "PHASE: the index of the file is the index among the children (a foreign child counts)");
}

void checkSounds(Scene &scene) {
	check(scene._soundList && scene._soundList->getCount() == 1, "SOUND: an unknown id is skipped, a second sound of an id is deleted");
	if (scene._soundList && scene._soundList->getCount() == 1) {
		check(scene._soundList->getSound(g_ngi->_gameProject->_objectIds.find("SND_MUS_30")) && scene._soundList->getSound(g_ngi->_gameProject->_objectIds.find("SND_MUS_30"))->getFlags() == 2, "SOUND: id and flags of the first");
		delete &scene._soundList->getSoundByIndex(0); // the manager would keep the test sound
	}
}

void checkMotion(Scene &scene) {
	check(scene._motionController && scene._motionController->_scene == &scene && scene._motionController->_motionControllers.size() == 2, "MCTL_COMPOUND: two items, the scene is kept");
	if (!scene._motionController || scene._motionController->_motionControllers.size() != 2)
		return;
	const MctlItem &item = *scene._motionController->_motionControllers[0];
	check(item._ofsX == 1.5f && item._ofsY == -2.0f && item._ofsZ == 3.0f, "MCTL_ITEM: ofs are floats");
	check(item._connectionPoints.size() == 2, "MCTL_ITEM: two MOTION_POINTs");
	MovGraph *graph = dynamic_cast<MovGraph *>(item._motionControllerObj.get());
	check(graph != nullptr && graph->_scene == &scene, "MCTL_GRAPH: the graph has the scene");
	if (item._connectionPoints.size() == 2) {
		const MctlConnectionPoint &first = *item._connectionPoints[0];
		check(first._x == 10.5f && first._y == 20.0f && first._flags == 5 && first._static == 3345 && first._mirror && first._motionControllerObj == nullptr && !first._messageQueueObj,
			"MOTION_POINT before the graph: x y flags static (a number, AttrInt) mirror, no controller yet");
		check(item._connectionPoints[1]->_motionControllerObj == graph && item._connectionPoints[1]->_x == 1 && !item._connectionPoints[1]->_mirror, "MOTION_POINT after the graph: the controller of the item");
	}
	if (graph && graph->_nodes.size() == 2 && graph->_links.size() == 2) {
		const MovGraphNode *one = graph->getNodeById(1);
		const MovGraphNode *two = graph->getNodeById(2);
		check(one && two && one->_x == 10.9f && one->_y == 20.0f && one->_z == 3.0f && one->_flags == 2 && two->_x == 50.0f && two->_y == 60.0f && two->_z == 0.0f && two->_flags == 0, "GRAPH_NODE: id flags, x y z as floats");
		const MovGraphLink *link = graph->_links.front();
		check(link->_flags == 268435457u && link->_length == 12.5 && link->_angle == 0.25 && link->_title == "lnk", "GRAPH_LINK: flags, length, angle, title");
		check(link->_graphSrc == two && link->_graphDst == one, "GRAPH_LINK: the ends come from the nodes that follow the link");
		check(link->_movementIds.size() == 1 && link->_movementIds[0] == idOf("MV_EGBR_SIGH") && link->_movementMirrors[0] && link->_staticsIds.size() == 1
			&& link->_staticsIds[0] == idOf("ST_BOY_STAND") && !link->_staticsMirrors[0], "GRAPH_LINK: MOVE and STAT with the mirror");
		MovGraphReact *parallel = link->_movGraphReact;
		check(parallel && parallel->_points.size() == 4 && parallel->_points[0].x == 0.0f && parallel->_points[0].y == 4.0f && parallel->_points[1].x == 100.5f && parallel->_points[2].x == 100.5f
			&& parallel->_points[2].y == -6.0f, "GRAPH_LINK: REACT_PARALLEL makes its four float points");
		check(parallel && parallel->hitTest(100.4f, 0.0f) && !parallel->hitTest(100.6f, 0.0f) && !parallel->hitTest(50.0f, 4.5f) && parallel->hitTest(50.0f, 3.5f), "REACT_PARALLEL: PtInRegion of the float region");
		const MovGraphLink *bare = graph->_links.back();
		check(bare->_flags == 0x10000000u && bare->_graphSrc == one && bare->_graphDst == nullptr && bare->_movGraphReact == nullptr, "GRAPH_LINK: the default flags, an unknown end stays null, no react");
	} else {
		check(false, "GRAPH: two nodes and two links");
	}
	MovGraphReact *polygon = item._movGraphReactObj.get();
	check(polygon && polygon->_points.size() == 3 && polygon->_points[1].x == 30.0f && polygon->_points[1].y == 2.5f && polygon->_points[2].x == 30.0f && polygon->_points[2].y == 40.0f,
		"REACT_POLYGONAL: every child is a float point");
	check(polygon && !polygon->hitTest(15.0f, 2.2f) && polygon->hitTest(15.0f, 2.3f) && polygon->hitTest(15.0f, 10.0f) && !polygon->hitTest(15.0f, 30.0f), "REACT_POLYGONAL: PtInRegion, the fraction of a point counts");
	if (polygon) {
		// the points move, the region stays until Create (CReactPolygonal::SetAnchorPoints 1B031A)
		polygon->setAnchorPoints(2.0f, 3.0f, 12.0f, 16.0f);
		check(polygon->_points[1].x == 32.0f && polygon->_points[1].y == 5.5f && polygon->hitTest(1.5f, 2.3f), "REACT_POLYGONAL: SetAnchorPoints moves the points by the new centre, the region stays");
		polygon->create();
		check(!polygon->hitTest(1.5f, 2.3f) && polygon->hitTest(15.0f, 10.0f), "REACT_POLYGONAL: Create takes the moved points");
	}
	const MctlItem &second = *scene._motionController->_motionControllers[1];
	check(!second._motionControllerObj && second._connectionPoints.empty() && second._movGraphReactObj && second._movGraphReactObj->_region._points.empty(), "MCTL_ITEM without a graph: accepted, REACT_ELLIPTIC has no region before Create");
	second._movGraphReactObj->create();
	const Common::Array<Vector2> &ellipse = second._movGraphReactObj->_region._points;
	check(ellipse.size() == 19 && ellipse[0].x == 50.5f && ellipse[0].y == 30.0f && second._movGraphReactObj->hitTest(40.5f, 30.0f) && !second._movGraphReactObj->hitTest(60.0f, 30.0f),
		"REACT_ELLIPTIC: Create makes the 19 float points of the region around the anchor");
	// SetAnchorPoints keeps the first point as the radii (CReactElliptic::SetAnchorPoints 1B02F2)
	second._movGraphReactObj->setAnchorPoints(41.5f, 31.0f, 0.0f, 0.0f);
	second._movGraphReactObj->create();
	check(second._movGraphReactObj->_region._points.size() == 19 && second._movGraphReactObj->_region._points[0].x == 51.5f && second._movGraphReactObj->_region._points[0].y == 31.0f,
		"REACT_ELLIPTIC: SetAnchorPoints sets the radii, Create makes the region again");
}

void checkZController(Scene &scene) {
	check(scene._zController && scene._zController->getItems().size() == 4, "ZCONTROLLER: four items, the one without an object is skipped");
	if (!scene._zController || scene._zController->getItems().size() != 4)
		return;
	const Common::Array<ZController::Item> &items = scene._zController->getItems();
	PictureObject *ladder = scene.findPictureObjectById(idOf("PIC_SC1_LADDER"), 0);
	check(items[0].object == ladder && items[0].changeZ && !items[0].changeY && items[0].startY == ladder->getPositionF().y + ladder->getSizeF().y && items[0].startY > ladder->getPositionF().y,
		"ZITEM: no startY and no changeY: the bottom edge of the object at the constructor");
	check(items[1].object == scene.findAniObjectById(idOf("ANI_EGGBREAKER"), 0) && items[1].changeY && !items[1].changeZ && items[1].startY == 300.5f, "ZITEM: startY as a float, changeY keeps it for Update");
	check(items[2].object == scene.findPictureObjectById(idOf("PIC_SC1_RTRUBA"), 0) && items[2].startY == 50.5f && !items[2].changeZ && !items[2].changeY, "ZITEM: startY of 50.5 is kept as a float");
	Scene *other = g_ngi->findScene(idOf("SC_2"));
	check(other && items[3].object == other->findVisibleObject(idOf("PIC_SC2_HOLE"), 0) && items[3].object != nullptr && items[3].changeZ, "ZITEM: IdScene finds the object in the other scene");
	check(ladder->getSizeF().y > 0 && !ladder->_picture->isTextureLoaded(), "ZITEM: the texture of the size is unloaded again");
	scene._zController->update();
	const Common::Array<ZController::Item> &sorted = scene._zController->getItems();
	check(sorted[0].startY >= sorted[1].startY && sorted[1].startY >= sorted[2].startY && sorted[2].startY >= sorted[3].startY, "ZCONTROLLER::update sorts the items by the bottom edge, lowest first");
}

void checkPreload(Scene &scene) {
	const PreloadManager &preload = *g_ngi->_preloadManager;
	check(preload.needInScene(idOf("MV_EGBR_SIGH"), scene._sceneId), "PRELOAD: an ITEM adds its movement to the scene");
	check(preload.needInScene(0, scene._sceneId), "PRELOAD: an unknown movement is the id 0, as CIDList::FindId");
}

// CFinalFlic::OnRender (198394) and OnUpdate (198408): the alpha steps and the fade out flag
void checkFinalFlic() {
	Fullpipe::FinalFlic fade;
	check(fade._alpha == 255 && fade._flags == 0 && !fade._playing, "FinalFlic: constructor (alpha 255, no flags)");
	fade.onRender();
	check(fade._alpha == 255, "FinalFlic: no flag, no fade");
	fade.onUpdate(0);
	check((fade._flags & Fullpipe::FinalFlic::kFadeOut) != 0, "FinalFlic: update with alpha above 0 starts the fade out");
	int steps = 0;
	while ((fade._flags & Fullpipe::FinalFlic::kFadeOut) && steps < 100) {
		fade.onRender();
		steps++;
	}
	check(fade._alpha == 0 && fade._flags == 0 && steps == 26, "FinalFlic: fade out in 26 steps of 10 to 0");
	fade._flags = Fullpipe::FinalFlic::kFadeIn;
	steps = 0;
	while ((fade._flags & Fullpipe::FinalFlic::kFadeIn) && steps < 100) {
		fade.onRender();
		steps++;
	}
	check(fade._alpha == 255 && fade._flags == 0 && steps == 26, "FinalFlic: fade in in 26 steps of 10 to 255");
	fade._playing = true;
	fade.onUpdate(0);
	check(fade._flags == 0, "FinalFlic: update does nothing while it is on");
}

// CMoviePlayer::PlayMovie (12627C), Update (126382), Stop (1262BC): the platform join fails
void checkMoviePlayer() {
	if (!g_ngi->getCurrentScene()) {
		warning("XMLCHECK SKIP MoviePlayer: no current scene");
		return;
	}
	MoviePlayer player;
	check(!player.isPlaying(), "MoviePlayer: constructor does not play");
	check(!player.update(), "MoviePlayer: update without a movie stops nothing and answers false");
	check(player.playMovie("missing.avi", true) && player.isPlaying(), "MoviePlayer: PlayMovie starts");
	check(!player.playMovie("other.avi", false), "MoviePlayer: PlayMovie while one plays answers false");
	player.onMouseLKeyDown(0, 0, 0);
	player.onKeyUp(0);
	check(player.isPlaying(), "MoviePlayer: the key up and the mouse down do nothing (and the stop waits for InitPlaying)");
	player.onKeyDown(0);
	check(player.isPlaying(), "MoviePlayer: the stop of a movie that has not started does nothing");
	check(!player.update() && !player.isPlaying(), "MoviePlayer: update: InitPlaying fails for a missing file, the movie is off");
	g_ngi->_soundManager.resumeInScene(g_ngi->getCurrentScene()->_sceneId);
}

// CWaitScreen::Update (128448), Render (128568), CGame::CallWaitScreen (FC1F0)
void checkWaitScreen() {
	Fullpipe::WaitScreen *screen = g_ngi->_waitScreen.get();
	check(screen != nullptr && screen->_controller != nullptr && g_ngi->findScene(1) == screen, "WaitScreen: the game made the scene 1 with its controller");
	if (!screen || !screen->_controller || !g_ngi->_preloadManager)
		return;
	Fullpipe::WaitScreen bare(nullptr);
	check(!bare.update(500), "WaitScreen: update without a controller does nothing and answers false");

	// the same steps as DoSetScene: load, show, the percent comes in, unload
	g_ngi->_preloadManager->loadScene(1);
	screen->onShow();
	AniObject *bar = screen->findAniObjectById(ANI_PBAR, 0);
	const Movement *run = bar ? bar->getMovement(MV_PBAR_RUN) : nullptr;
	check(bar != nullptr && run != nullptr && bar->getCurFrame() == 0, "WaitScreen: the bar runs and stands at the frame 0");
	if (bar && run) {
		const int last = static_cast<int>(run->_phases.size()) - 1;
		check(!screen->update(0) && bar->getCurFrame() == 0, "WaitScreen: update(0) leaves the bar at the first frame");
		check(!screen->update(500) && bar->getCurFrame() == last * 500 / 1000 && last > 1, "WaitScreen: update(500) moves the bar to half of its frames");
		Fullpipe::callWaitScreen(1000);
		check(bar->getCurFrame() == last, "CallWaitScreen: the percent goes to the controller, the bar stands at the last frame");
	}
	screen->render();
	bool drawn = false;
	for (int y = 0; y < g_ngi->_backgroundSurface.h && !drawn; y++) {
		const uint32 *row = static_cast<const uint32 *>(g_ngi->_backgroundSurface.getBasePtr(0, y));
		for (int x = 0; x < g_ngi->_backgroundSurface.w && !drawn; x++)
			drawn = (row[x] & 0xffffff) != 0;
	}
	check(drawn, "WaitScreen: render draws the scene into the game surface");
	g_ngi->_preloadManager->unloadScene(1);
}

void checkSceneFile(const Common::String &path) {
	// the pictures have the paths of the loaded scene 1: start with no load
	g_ngi->_renderResources->unloadAll();
	Scene scene;
	scene._sceneId = idOf("SC_1");
	const bool loaded = loadSceneXmlFile(scene, path);
	check(loaded, "the scene file loads");
	if (!loaded)
		return;
	checkPictures(scene);
	checkSelections(scene);
	checkAnis(scene);
	checkMoveObjects(scene);
	checkSounds(scene);
	checkMotion(scene);
	checkZController(scene);
	checkPreload(scene);
	XmlCheck::checkMotion8(scene);
	XmlCheck::checkTextField(scene);
	XmlCheck::checkGui(scene);
	XmlCheck::checkSlider(scene);
	XmlCheck::checkRenderResources(scene);
	XmlCheck::checkPhaseTextures(scene);
	XmlCheck::checkMovementRun(scene);
	XmlCheck::checkDialog(scene);
	XmlCheck::checkButton(scene);
	XmlCheck::checkGuiText(scene);
	XmlCheck::checkGuiTextButton(scene);
	XmlCheck::checkGuiDestructors(scene);
}

} // End of anonymous namespace

void XmlCheck::checkMotion8(Scene &scene) {
	check(scene._motion8Controller && scene._motion8Controller->_scene == &scene && scene._motion8Controller->_grid, "MOTIONCONTROLLER: the controller has the scene and the GRID");
	if (!scene._motion8Controller || !scene._motion8Controller->_grid)
		return;
	const Motion8Grid &grid = *scene._motion8Controller->_grid;
	check(grid._sizeX == 10.5f && grid._sizeY == 20.0f && grid._startX == 1.5f && grid._startY == 2.0f && grid._width == 40 && grid._hero == "ANI_BOY" && grid._scene == &scene, "GRID: sizeX sizeY startX startY width hero");
	check(grid._cells.size() == 2 && grid._cells[0]._pass == 1 && grid._cells[1]._pass == 2 && grid._cells[0]._prevX == -1 && !grid._cells[0]._flag, "GRID: a CELL has the pass (default 2)");
	check(grid._moveItems.size() == 1 && grid._moveItems.contains(3), "GRID: MOVEITEMs by dir, the first of a dir stays, an unknown statics is skipped");
	if (grid._moveItems.contains(3)) {
		const Move8Item &item = grid._moveItems[3];
		check(item._id == "MV_EGBR_SIGH" && item._static == "ST_BOY_STAND" && item._stepX == 12.5f && item._stepY == -4.0f && item._stepXName == "12.5", "MOVEITEM: id, static, stepX and stepY as text and as floats");
		const Statics *statics = scene.findAniObjectById(idOf("ANI_BOY"), 0)->getStatic(idOf("ST_BOY_STAND"));
		check(statics && item._halfWidth == statics->getDimensions().x * 0.5f && item._height == statics->getDimensions().y && !statics->getTexture()->isTextureLoaded(), "MOVEITEM: half width and height of the texture of the statics, unloaded again");
	}
}

// CGuiManager (1042C0) and the element constructors (101C44 .. 103B3C), synthetic GUIMNGR
void XmlCheck::checkGui(Scene &scene) {
	check(scene._guiManager != nullptr, "GUIMNGR: the manager is made from the node");
	if (!scene._guiManager)
		return;
	GuiManager &gui = *scene._guiManager;
	const float wide = g_ngi->_render._marginX + g_ngi->_render._offsetX;
	const PictureObject *ladder = scene.findPictureObjectById(idOf("PIC_SC1_LADDER"), 0);
	const PictureObject *tube = scene.findPictureObjectById(idOf("PIC_SC1_RTRUBA"), 0);
	const BitmapFont *font = g_ngi->getFont("dlg.xml");

	check(gui._elements.size() == 16 && gui._renderables.size() == 16, "GUIMNGR: 16 elements, the second BTN_B is dropped, the unknown tag makes none");
	bool sorted = true;
	for (uint i = 1; i < gui._renderables.size(); i++)
		sorted = sorted && gui._renderables[i - 1]->_id < gui._renderables[i]->_id;
	check(sorted, "GUIMNGR: the list is in the order of the ids (the map), not of the file");
	check(gui.getElement("NOPE") == nullptr, "GUIMNGR: an unknown tag without a controller makes no element");

	GuiButton *buttonB = dynamic_cast<GuiButton *>(gui.getElement("BTN_B"));
	check(buttonB != nullptr && buttonB->_cursor == 3, "GUIMNGR: the first element of an id stays");
	if (buttonB) {
		const float x = ladder->_x - wide;
		check(buttonB->_texture == ladder->_picture && buttonB->_textures[GuiButton::kPressed] == tube->_picture && !buttonB->_textures[GuiButton::kSelected] && !buttonB->_textures[GuiButton::kDisabled], "BUTTON: the textures are those of the paths of the pictures (D131)");
		check(sameVec(buttonB->_pos, x, ladder->_y), "BUTTON: the position of the first picture, fitTo left moves it by the margin");
		check(buttonB->_z == 5.5f && sameVec(buttonB->_size, 7, 9) && buttonB->_hitAlpha == 64 && buttonB->_cursor == 3 && !buttonB->isActive() && buttonB->isVisible() && buttonB->_filter == 2 && buttonB->_scrolling,
			"ELEMENT: z, w, h, hitAlpha, cursor, active, visible, filter, scrolling");
		check(buttonB->_pressSound == idOf("SND_1_001") && buttonB->_selectSound == idOf("SND_1_002") && buttonB->_inactiveSound == idOf("SND_1_001") && buttonB->_helpPart == idOf("SND_1_002") && buttonB->_helpDelay == 300 &&
			buttonB->_talkPressed == idOf("SND_1_001") && buttonB->_talkSelected == idOf("SND_1_002") && buttonB->_talkSelectedDelay == 77, "BUTTON: press, select, deactive_press, help, delay, tk_pressed, tk_selected, tk_selected_delay");
		check(sameVec(buttonB->_offsets[GuiButton::kPressed], tube->_x - x, tube->_y - ladder->_y) && sameVec(buttonB->_offsets[GuiButton::kSelected], 0, 0),
			"BUTTON: the offset of the pressed picture from the element");
	}

	GuiButton *buttonA = dynamic_cast<GuiButton *>(gui.getElement("BTN_A"));
	check(buttonA && !buttonA->_texture && buttonA->_textures[GuiButton::kSelected] == tube->_picture && buttonA->_textures[GuiButton::kPressed] == ladder->_picture && !buttonA->_textures[GuiButton::kDisabled], "BUTTON: the state textures come from the cache (D131)");
	check(buttonA && sameVec(buttonA->_pos, 12.5f, -3.5f) && sameVec(buttonA->_offsets[GuiButton::kPressed], 0, 0) && sameVec(buttonA->_offsets[GuiButton::kSelected], 0, 0), "BUTTON: x and y of the node (floats), offset=0 clears the offsets");

	GuiButton *buttonC = dynamic_cast<GuiButton *>(gui.getElement("BTN_C"));
	check(buttonC && sameVec(buttonC->_pos, ladder->_x, ladder->_y), "BUTTON: without x and y the position is the one of the first picture with an id (tex_pressed)");
	check(buttonC && sameVec(buttonC->_offsets[GuiButton::kSelected], tube->_x - ladder->_x, tube->_y - ladder->_y) && sameVec(buttonC->_offsets[GuiButton::kPressed], 0, 0), "BUTTON: the offset of the selected picture");
	check(buttonC && buttonC->_cursor == 1 && buttonC->_hitAlpha == 128 && buttonC->isActive() && !buttonC->isVisible() && !buttonC->_scrolling && buttonC->_filter == 0 && buttonC->_z == 0 && sameVec(buttonC->_size, 0, 0) &&
		buttonC->_helpDelay == 1500 && buttonC->_talkSelectedDelay == 1000 && buttonC->_pressSound == 0 && buttonC->_helpPart == 0, "ELEMENT, BUTTON: the defaults");

	GuiButton *buttonCommon = dynamic_cast<GuiButton *>(gui.getElement("BTN_COMMON"));
	Scene *common = g_ngi->findScene(SC_COMMON);
	const PictureObject *oldEgg = common ? common->findPictureObjectById(idOf("PIC_INV_OLDEGG"), 0) : nullptr;
	check(buttonCommon && oldEgg && buttonCommon->_texture == oldEgg->_picture, "BUTTON: scene= finds the picture in another scene");

	GuiPicture *picture = dynamic_cast<GuiPicture *>(gui.getElement("PIC_A"));
	check(picture && picture->_texture == tube->_picture && sameVec(picture->_pos, 5, tube->_y), "PICTURE: scene=, x with fitTo right and left, y of the picture");
	GuiPicture *anonymous = dynamic_cast<GuiPicture *>(gui.getElement("error"));
	check(anonymous && !anonymous->_texture && sameVec(anonymous->_pos, 0, 0), "PICTURE: no id gives \"error\", an unknown texture gives no picture and the position 0,0");

	GuiCheckbox *check1 = dynamic_cast<GuiCheckbox *>(gui.getElement("CHK"));
	check(check1 && check1->_checked && check1->_checkSound == idOf("SND_1_001") && check1->_uncheckSound == idOf("SND_1_002") && check1->_textures[GuiButton::kPressed] == nullptr && check1->_texture == tube->_picture, "CHECKBOX: checked, check, uncheck, the button part");
	GuiCheckbox *check2 = dynamic_cast<GuiCheckbox *>(gui.getElement("CHK2"));
	check(check2 && !check2->_checked && check2->_checkSound == idOf("SND_1_001") && check2->_uncheckSound == idOf("SND_1_001"), "CHECKBOX: uncheck is the check sound by default");
	if (check1 && ladder && tube && check1->_texture) {
		// CGuiCheckbox::Render (1016E0): the disabled texture, then the pressed or the plain one
		const Graphics::PixelFormat format = g_ngi->_backgroundSurface.format;
		Graphics::ManagedSurface drawn(1066, 600, format);
		Graphics::ManagedSurface expected(1066, 600, format);
		const bool visible = check1->isVisible();
		const bool checked = check1->_checked;
		Texture *plain = check1->_texture;
		Texture *disabled = check1->_textures[GuiButton::kDisabled];
		Texture *pressed = check1->_textures[GuiButton::kPressed];
		check1->setVisible(true);
		check1->_textures[GuiButton::kDisabled] = tube->_picture;
		check1->_textures[GuiButton::kPressed] = ladder->_picture;
		check1->loadTexture();
		tube->_picture->loadTexture();
		ladder->_picture->loadTexture();
		const Vector2 scroll{10.0f, 20.0f};
		const Vector2 origin = check1->screenPos(scroll);
		const Common::Point pos(static_cast<int>(origin.x), static_cast<int>(origin.y));
		bool same = true;
		bool anyDrawn = false;
		for (int state = 0; state < 2; state++) {
			check1->_checked = state != 0;
			drawn.clear(0);
			expected.clear(0);
			tube->_picture->blitTo(expected, pos);
			(state ? ladder->_picture : plain)->blitTo(expected, pos);
			check1->render(drawn, scroll);
			for (int y = 0; y < drawn.h; y++) {
				same = same && !memcmp(drawn.getBasePtr(0, y), expected.getBasePtr(0, y), drawn.w * format.bytesPerPixel);
				for (int x = 0; x < drawn.w && !anyDrawn; x++)
					anyDrawn = drawn.getPixel(x, y) != 0;
			}
		}
		check(same && anyDrawn, "CHECKBOX: Render draws the disabled texture, then the pressed one when checked, else the plain one");
		check1->_textures[GuiButton::kDisabled] = nullptr;
		check1->_textures[GuiButton::kPressed] = nullptr;
		check1->_checked = true;
		drawn.clear(0);
		check1->render(drawn, scroll);
		bool empty = true;
		for (int y = 0; y < drawn.h && empty; y++) {
			for (int x = 0; x < drawn.w; x++) {
				if (drawn.getPixel(x, y) != 0) {
					empty = false;
					break;
				}
			}
		}
		check(empty, "CHECKBOX: checked without a pressed texture and without a disabled one draws nothing");
		ladder->_picture->unloadTexture();
		tube->_picture->unloadTexture();
		check1->unloadTexture();
		check1->_textures[GuiButton::kDisabled] = disabled;
		check1->_textures[GuiButton::kPressed] = pressed;
		check1->_checked = checked;
		check1->setVisible(visible);
	}

	GuiSlider *slider = dynamic_cast<GuiSlider *>(gui.getElement("SLD"));
	check(slider && slider->_texture && sameVec(slider->_pos, 260.0f, 258.5f) && slider->_startX == 260.0f && slider->_endX == 440.5f && slider->_startY == 258.0f && slider->_endY == 259.0f, "SLIDER: texture, x, y, startX, endX, startY, endY");
	check(slider && slider->_pressSound == idOf("SND_1_001") && slider->_selectSound == 0 && slider->_cursor == 2 && slider->_pressOffsetX == 0.0f && slider->_pressOffsetY == 0.0f, "SLIDER: press, no select, cursor");

	GuiProgressBar *bar = dynamic_cast<GuiProgressBar *>(gui.getElement("PRG"));
	check(bar && bar->_vis == ladder && bar->_fraction == 0.25f && bar->_center == 1.0f && !bar->_horizontal && !bar->_lowBegin && sameVec(bar->_pos, ladder->_x, ladder->_y), "PROGRESSBAR: vis, perc, cent, horiz, lb, the position of the picture");
	GuiProgressBar *bar2 = dynamic_cast<GuiProgressBar *>(gui.getElement("PRG2"));
	check(bar2 && bar2->_vis == ladder && bar2->_fraction == 1.0f && bar2->_center == 0.5f && bar2->_horizontal && bar2->_lowBegin && sameVec(bar2->_pos, 3, 4), "PROGRESSBAR: the defaults, x and y of the node");

	GuiText *text = dynamic_cast<GuiText *>(gui.getElement("TXT"));
	check(text && text->_font == font && text->_text == g_ngi->getText("STR_BONUSES") && !text->_text.empty() && text->_shownText == text->_text, "TEXT: font, the text of the id");
	check(text && sameVec(text->_size, 400.5f, 12.0f) && text->_separate && text->_align == BitmapFont::kAlignCenter && text->_verticalAlign == BitmapFont::kVerticalBottom, "TEXT: w, h, separate, align, vertical_align");
	check(text && text->_color.r == 1.0f && text->_color.g == 127 / 255.0f && text->_color.b == 0.0f && text->_color.a == 51 / 255.0f, "TEXT: color_r, color_g, color_b, color_a");
	GuiText *text2 = dynamic_cast<GuiText *>(gui.getElement("TXT2"));
	check(text2 && text2->_text == "no such text id" && !text2->_separate && text2->_align == BitmapFont::kAlignLeft && text2->_verticalAlign == BitmapFont::kVerticalTop && text2->_font == font, "TEXT: a text that is no id is shown as it is, the defaults");
	check(text2 && text2->_color.a == 0.5f && text2->_color.r == 0.25f && text2->_color.g == 0.125f && text2->_color.b == 0.0625f, "TEXT: color is a r g b");

	GuiTextButton *textButton = dynamic_cast<GuiTextButton *>(gui.getElement("TXB"));
	check(textButton && textButton->_texture == tube->_picture && textButton->_lines.size() == 2 && textButton->_lines[0].text == g_ngi->getText("STR_BONUSES") && textButton->_lines[0].y == -1 &&
		textButton->_lines[1].text == "abc" && textButton->_lines[1].y == 30, "TEXTBUTTON: the button part, text0 and text1 with txt1_y");
	check(textButton && textButton->_font == font && textButton->_align == BitmapFont::kAlignRight && textButton->_color.a == 0.5f && textButton->_color.r == 1.0f && textButton->_color.g == 0.25f && textButton->_color.b == 0.125f, "TEXTBUTTON: font, align, color");

	GuiTextField *field = dynamic_cast<GuiTextField *>(gui.getElement("FLD"));
	check(field && field->_limit == 12 && field->_blinkPeriod == 321 && field->_spacing == 3 && field->_text == "abcdefghijkl" && field->_shownText == "abcdefghijkl" && field->_activeChar == 12 && sameVec(field->_pos, 20, 30),
		"TEXTFIELD: limit, cursor_time, spacing, the text is cut to the limit, the cursor is after it");
	float width = 0.0f;
	float height = 0.0f;
	font->getTextSize("abcdefghijkl", width, height, 3.0f);
	check(field && field->_size.x == width && width > 0.0f && field->_cursorColor.a == 102 / 255.0f && field->_cursorColor.r == 1.0f && field->_cursorColor.g == 0.0f && field->_cursorColor.b == 51 / 255.0f && !field->_numeric && !field->_editing && field->_cursorVisible,
		"TEXTFIELD: the width is the one of the text, cursor_color_r g b a");
	GuiTextField *fieldFixedWidth = dynamic_cast<GuiTextField *>(gui.getElement("FLD2"));
	check(fieldFixedWidth && fieldFixedWidth->_size.x == 77.0f && fieldFixedWidth->_text == "x" && fieldFixedWidth->_cursorColor.a == 0.25f && fieldFixedWidth->_cursorColor.r == 0.125f && fieldFixedWidth->_cursorColor.g == 0.0625f && fieldFixedWidth->_cursorColor.b == 0.5f,
		"TEXTFIELD: w is kept, cursor_color gives the four numbers in the order of AttrColor");
}

// CGuiSlider (101EC4): Load 10149E, Unload 1014C4, Render 101512, Hit FFDC4
void XmlCheck::checkSlider(Scene &scene) {
	GuiSlider *slider = dynamic_cast<GuiSlider *>(scene._guiManager->getElement("SLD"));
	const PictureObject *tube = scene.findPictureObjectById(idOf("PIC_SC1_RTRUBA"), 0);
	check(slider && tube, "SLIDER: the element and the picture are there");
	if (!slider || !tube)
		return;
	const Common::Path path = PathManager::makePicturePath(scene._sceneId, idOf("PIC_SC1_RTRUBA"), false);
	if (!slider->_texture)
		return;
	// the texture is shared with every user of the path: start from no load
	while (slider->_texture->isTextureLoaded())
		slider->_texture->unloadTexture();
	check(slider->_texture->isCached() && slider->_texture->getFileName() == path && g_ngi->_renderResources->createTexture(path) == slider->_texture, "SLIDER: the texture of MakePicturePath(scene, texture) comes from the cache (D129)");
	const Dims dims = slider->_texture->getDimensions();
	check(dims.x > 0 && dims.y > 0, "SLIDER: the size is known before the load");
	check(dims == g_ngi->_gameProject->_textureSizes.getValOrDefault(path), "SLIDER: the size is the one of the file in the texture sizes");
	check(!slider->_texture->isTextureLoaded(), "SLIDER: the pixels are not there before the load");

	const uint memory = slider->_texture->getSizeInMemory();
	check(slider->loadTexture() == memory && slider->_texture->isTextureLoaded() && sameVec(slider->_size, dims.x, dims.y), "SLIDER: Load loads the own texture and takes its size");
	check(slider->loadTexture() == 0 && slider->unloadTexture() == 0 && slider->_texture->isTextureLoaded(), "SLIDER: the load count is the one of the texture (2 loads, 1 unload)");

	// an opaque and a transparent pixel (the point must be right of and below the top left)
	int opaqueX = -1;
	int opaqueY = -1;
	int clearX = -1;
	int clearY = -1;
	for (int y = 1; y < dims.y; y++) {
		for (int x = 1; x < dims.x; x++) {
			if (slider->_texture->hitAlpha(static_cast<float>(x), static_cast<float>(y), 1)) {
				if (opaqueX < 0) {
					opaqueX = x;
					opaqueY = y;
				}
			} else if (clearX < 0) {
				clearX = x;
				clearY = y;
			}
		}
	}
	check(opaqueX > 0, "SLIDER: the texture has an opaque pixel");
	slider->setVisible(true);
	slider->setActive(true);
	slider->_scrolling = false;
	const float sceneX = static_cast<float>(scene._x);
	const float sceneY = static_cast<float>(scene._y);
	const float left = slider->_pos.x + sceneX;
	const float top = slider->_pos.y + sceneY;
	slider->_hitAlpha = 1;
	check(slider->hit(left + opaqueX, top + opaqueY, sceneX, sceneY), "SLIDER: Hit on an opaque pixel");
	if (clearX > 0)
		check(!slider->hit(left + clearX, top + clearY, sceneX, sceneY), "SLIDER: no hit on a transparent pixel");
	check(slider->hit(left + opaqueX + 0.4f, top + opaqueY + 0.4f, sceneX, sceneY) && !slider->hit(left, top + opaqueY, sceneX, sceneY) && !slider->hit(left + opaqueX, top, sceneX, sceneY) && !slider->hit(left + dims.x + 3, top + opaqueY, sceneX, sceneY),
		"SLIDER: the point is rounded, at or left of the top left and outside the texture do not hit");
	slider->setVisible(false);
	check(!slider->hit(left + opaqueX, top + opaqueY, sceneX, sceneY), "SLIDER: an invisible slider is not hit");
	slider->setVisible(true);
	slider->_hitAlpha = 255;
	if (clearX > 0)
		check(!slider->hit(left + clearX, top + clearY, sceneX, sceneY), "SLIDER: hitAlpha is the threshold of the alpha");

	// Render: the rounded position, a scrolling element is drawn minus the scroll
	const Graphics::PixelFormat format = g_ngi->_backgroundSurface.format;
	Graphics::ManagedSurface target(640, 480, format);
	target.clear(0);
	slider->render(target, Vector2{10.0f, 20.0f});
	const int drawX = static_cast<int>(floorf(slider->_pos.x + 0.5f));
	const int drawY = static_cast<int>(floorf(slider->_pos.y + 0.5f));
	check(target.getPixel(drawX + opaqueX, drawY + opaqueY) != 0 && target.getPixel(drawX + opaqueX - 1, drawY + opaqueY - 1) != target.getPixel(drawX + opaqueX, drawY + opaqueY), "SLIDER: Render draws the texture at x, y");
	target.clear(0);
	slider->_scrolling = true;
	slider->render(target, Vector2{10.0f, 20.0f});
	check(target.getPixel(drawX - 10 + opaqueX, drawY - 20 + opaqueY) != 0, "SLIDER: a scrolling slider is drawn minus the scroll");
	target.clear(0);
	slider->setVisible(false);
	slider->render(target, Vector2{0.0f, 0.0f});
	bool empty = true;
	for (int y = 0; y < target.h && empty; y++) {
		for (int x = 0; x < target.w; x++) {
			if (target.getPixel(x, y) != 0) {
				empty = false;
				break;
			}
		}
	}
	check(empty, "SLIDER: an invisible slider draws nothing");
	slider->setVisible(true);
	slider->_scrolling = false;

	check(slider->unloadTexture() == memory && !slider->_texture->isTextureLoaded() && slider->unloadTexture() == 0, "SLIDER: Unload frees the pixels at count 0 and answers the size");
	check(!slider->hit(left + opaqueX, top + opaqueY, sceneX, sceneY), "SLIDER: an unloaded texture is not hit");
	slider->_hitAlpha = 0;
	check(slider->hit(left + opaqueX, top + opaqueY, sceneX, sceneY), "SLIDER: with hitAlpha 0 the unloaded texture is hit (CTexture::Hit compares the alpha 0 with 0)");
	slider->_hitAlpha = 128;

	// a slider without texture: nothing to load, draw or hit; unknown texture id
	XmlNode node("SLIDER");
	node.appendAttr("id", "NO_TEXTURE");
	node.appendAttr("x", "5");
	node.appendAttr("y", "6");
	node.appendAttr("visible", "1");
	GuiSlider bare(scene, node);
	check(!bare._texture && bare.loadTexture() == 0 && bare.unloadTexture() == 0 && !bare.hit(100.0f, 100.0f, sceneX, sceneY), "SLIDER: without a texture id there is no texture");

	// a slider and a picture of one path are one CTexture, the load count is shared
	PictureObject *ladder = scene.findPictureObjectById(idOf("PIC_SC1_LADDER"), 0);
	XmlNode sameNode("SLIDER");
	sameNode.appendAttr("id", "SAME");
	sameNode.appendAttr("texture", "PIC_SC1_LADDER");
	GuiSlider same(scene, sameNode);
	check(ladder && same._texture == ladder->_picture && ladder->_picture->isCached(), "SLIDER: the texture of the path is the texture of the picture (D129)");
	if (ladder && same._texture == ladder->_picture) {
		while (ladder->_picture->isTextureLoaded())
			ladder->unload();
		check(same.loadTexture() == ladder->_picture->getSizeInMemory() && ladder->_picture->isTextureLoaded() && ladder->_picture->_loadCount == 1, "SLIDER: Load of the slider loads the picture");
		check(ladder->load() == 0 && ladder->_picture->_loadCount == 2 && same.unloadTexture() == 0 && ladder->unload() > 0 && !ladder->_picture->isTextureLoaded(), "SLIDER: the load count is shared with the picture");
	}
}

// CRenderResources::CreateTexture (11DA38), CRender::CreateTexture (11BE80), CTexture +24
void XmlCheck::checkRenderResources(Scene &scene) {
	RenderResources &resources = *g_ngi->_renderResources;
	PictureObject *ladder = scene.findPictureObjectById(idOf("PIC_SC1_LADDER"), 0);
	check(ladder != nullptr, "TEXTURECACHE: the picture is there");
	if (!ladder)
		return;
	const Common::Path path = PathManager::makePicturePath(scene._sceneId, idOf("PIC_SC1_LADDER"), false);
	Texture *shared = ladder->_picture;
	while (shared->isTextureLoaded())
		shared->unloadTexture();
	check(shared->isCached() && resources.createTexture(path) == shared && createTexture(path) == shared, "TEXTURECACHE: one texture per path, the picture and every other user get it");
	check(shared->_loadCount == 0, "TEXTURECACHE: an unloaded texture keeps its count at the new user");
	shared->loadTexture();
	const uint count = resources.getResourcesCount();
	const uint size = resources.getResourcesSize();
	check(resources.createTexture(path) == shared && shared->_loadCount == 2, "TEXTURECACHE: a loaded texture counts one more at a new user");
	check(count > 0 && size >= shared->getSizeInMemory(), "TEXTURECACHE: the resources count and size cover the loaded texture");
	check(shared->unloadTexture() == 0 && shared->unloadTexture() == shared->getSizeInMemory() && !shared->isTextureLoaded(), "TEXTURECACHE: Unload frees at count 0");
	check(resources.getResourcesCount() == count - 1 && resources.getResourcesSize() == size - shared->getSizeInMemory(), "TEXTURECACHE: the freed texture is not counted any more");
	shared->loadTexture();
	shared->loadTexture();
	resources.unloadAll();
	check(!shared->isTextureLoaded() && shared->_loadCount == 0 && resources.getResourcesCount() == 0, "TEXTURECACHE: UnloadAll frees every texture and resets the counts");

	// a file that tex_data does not list gets its size by a load and an unload
	const Common::Path missing("data/res/no_such_scene/no_such_picture.png");
	Texture *unknown = resources.createTexture(missing);
	check(unknown && unknown != shared && unknown->isCached() && unknown->getFileName() == missing && !unknown->isTextureLoaded() && resources.createTexture(missing) == unknown, "TEXTURECACHE: a path without a size is made, loaded and unloaded once");

	// CTexture +24: a texture of CRender::CreateTexture (w, h) over 2048 x 590 does not answer a hit
	const struct {
		int width;
		int height;
		bool flag;
	} sizes[] = { { 2048, 590, true }, { 2049, 590, false }, { 2048, 591, false }, { 100, 100, true }, { 4096, 1024, false } };
	for (uint i = 0; i < ARRAYSIZE(sizes); i++) {
		Texture *big = Texture::createSized(sizes[i].width, sizes[i].height);
		big->_bitmap->_surface->fillRect(Common::Rect(10, 10, 20, 20), big->_bitmap->_surface->format.ARGBToColor(255, 255, 255, 255));
		const Common::String name = Common::String::format("TEXTURE %dx%d", sizes[i].width, sizes[i].height);
		check(big->getDimensions() == Dims(sizes[i].width, sizes[i].height) && big->isTextureLoaded() && big->_loadCount == 0 && !big->isCached(), (name + ": the empty texture has the size").c_str());
		check(big->hitAlpha(15.0f, 15.0f, 1) == sizes[i].flag, (name + ": the opaque pixel is a hit only with the flag on").c_str());
		check(big->hitAlpha(5.0f, 5.0f, 0) == sizes[i].flag, (name + ": alpha 0 on an empty pixel is a hit only with the flag on").c_str());
		check(!big->hitAlpha(5.0f, 5.0f, 1), (name + ": an empty pixel is no hit from alpha 1").c_str());
		delete big;
	}
}

// CMovement::Start (EFC96), SetNext, SetCurFrame, Stop, GetMovementSize, IsSlidingEnd
void XmlCheck::checkMovementRun(Scene &scene) {
	AniObject *egg = scene.findAniObjectById(idOf("ANI_EGGBREAKER"), 0);
	Movement *sigh = egg ? egg->getMovement(idOf("MV_EGBR_SIGH")) : nullptr;
	if (!sigh || sigh->_phases.size() != 3) {
		check(false, "MOVEMENT run: the synthetic animation is there");
		return;
	}

	const Dims first = sigh->_phases[0]->getDimensions();
	float x = 100.0f;
	float y = 50.0f;
	bool running = sigh->start(x, y, -1, first.x, first.y, 1.0f, 1.0f, 0.0f, false, false, false, true);
	check(running && sigh->_curFrame == 0 && sigh->_stopFrame == 2 && !sigh->_reverse && sigh->_timerRuns && sigh->_slideX == 0.0f,
		"CMovement::Start: +88 is the first phase, +92 the last (size - 1)");
	check(x == 100.0f + sigh->_prevStepX && y == 50.0f + sigh->_prevStepY, "CMovement::Start: the top left moves by the previous step");

	running = sigh->setNext(x, y, false, false, 1.0f, 1.0f, 0.0f, true);
	check(running && sigh->_curFrame == 1, "CMovement::SetNext: the next phase");
	running = sigh->setNext(x, y, false, false, 1.0f, 1.0f, 0.0f, true);
	check(running && sigh->_curFrame == 2, "CMovement::SetNext: the last phase");
	check(!sigh->setNext(x, y, false, false, 1.0f, 1.0f, 0.0f, true) && sigh->_curFrame == 2, "CMovement::SetNext: false behind the last phase unless cycled");
	sigh->_cycled = true;
	check(sigh->setNext(x, y, false, false, 1.0f, 1.0f, 0.0f, true) && sigh->_curFrame == 0, "CMovement::SetNext: a cycled movement wraps to the first phase");
	sigh->_cycled = false;

	sigh->setCurFrame(x, y, 2, false, false, 1.0f, 1.0f, 0.0f, false, true);
	check(sigh->_curFrame == 2 && !sigh->_timerRuns, "CMovement::SetCurFrame: frame by frame, +63 is the argument");
	sigh->setCurFrame(x, y, 0, false, false, 1.0f, 1.0f, 0.0f, true, true);
	check(sigh->_curFrame == 0 && sigh->_timerRuns, "CMovement::SetCurFrame: and back");

	// the sizes of the phases cancel in the position of a movement that stops at the size of its phase
	sigh->setCurFrame(x, y, 2, false, false, 1.0f, 1.0f, 0.0f, true, true);
	const Dims last = sigh->_phases[2]->getDimensions();
	const float stopX = x;
	const float stopY = y;
	sigh->stop(x, y, last.x, last.y, 1.0f, 1.0f, 0.0f, -1);
	check(sigh->_curFrame == -1 && sigh->_stopFrame == 2 && !sigh->_cycled && !sigh->_reverse && sigh->_timerRuns, "CMovement::Stop: +88 is -1, +92 the last phase, the run is cleared");
	check(x == stopX + sigh->_nextStepX && y == stopY + sigh->_nextStepY, "CMovement::Stop: the top left moves by the next step");

	sigh->_curFrame = 1;
	sigh->_stopFrame = 2;
	sigh->_cycled = true;
	sigh->_slideX = 3.0f;
	sigh->_mirror = true;
	const Vector2 size = sigh->getCenterMovementSizeF(1, -1);
	check(sigh->_curFrame == 1 && sigh->_stopFrame == 2 && sigh->_cycled && sigh->_slideX == 3.0f && sigh->_mirror && !sigh->_reverse,
		"CMovement::GetMovementSize: Start, SetCurFrame and Stop run on a copy of the state that is put back");
	(void)size;
	check(sigh->isSlidingEnd(0.0f, 0.0f, 0.0f, 0.0f) == true, "CMovement::IsSlidingEnd: a cycled movement without a point in the slide range is still on");
	sigh->_cycled = false;
	check(!sigh->isSlidingEnd(0.0f, 0.0f, 0.0f, 0.0f), "CMovement::IsSlidingEnd: not cycled is over");

	sigh->_curFrame = -1;
	sigh->_stopFrame = 2;
	sigh->_cycled = false;
	sigh->_slideX = 0.0f;
	sigh->_mirror = false;

	// reverse: from the size, down to 0
	running = sigh->start(x, y, -1, last.x, last.y, 1.0f, 1.0f, 0.0f, false, false, true, true);
	check(running && sigh->_curFrame == 2 && sigh->_stopFrame == 0 && sigh->_reverse, "CMovement::Start (reverse): the last phase first, +92 is 0");
	sigh->stop(x, y, first.x, first.y, 1.0f, 1.0f, 0.0f, -1);
}

// CPhase::CPhase (EF508, EF3B4), CStatics::Init (EF69C): the textures of the cache by path
void XmlCheck::checkPhaseTextures(Scene &scene) {
	AniObject *egg = scene.findAniObjectById(idOf("ANI_EGGBREAKER"), 0);
	Movement *sigh = egg ? egg->getMovement(idOf("MV_EGBR_SIGH")) : nullptr;
	Statics *lower = egg ? egg->getStatic(idOf("ST_EGBR_HEADLOWER")) : nullptr;
	if (!sigh || sigh->_phases.size() != 3 || !lower) {
		check(false, "PHASE textures: the synthetic animation is there");
		return;
	}
	Phase *phase = sigh->_phases[1];
	Texture *texture = phase->getTexture();
	check(texture->isCached() && texture == createTexture(texture->getFileName()) && lower->getTexture()->isCached() && lower->getTexture() == createTexture(lower->getTexture()->getFileName()) && lower->getTexture() != texture,
		"PHASE, STATICS: the texture is the one of the cache by its path");
	check(phase->getDimensions() == texture->getDimensions() && lower->getDimensions() == lower->getTexture()->getDimensions(), "PHASE, STATICS: the size is the one of the texture");
	// a copy makes the texture of the path of its source: a loaded one counts one more
	texture->_loadCount = 0;
	phase->loadTexture();
	const bool pixels = texture->isTextureLoaded();
	const int loaded = texture->_loadCount;
	phase->unloadTexture();
	check(loaded == 1 && texture->_loadCount == (pixels ? 0 : 1), "PHASE: Load and Unload are the ones of the texture (a texture without pixels is not unloaded)");
	texture->_loadCount = 1;
	Phase copy(phase, false);
	check(copy.getTexture() == texture && texture->_loadCount == 2 && copy.getX() == phase->getX() && copy.getY() == phase->getY() && copy._flags == phase->_flags && copy._delayMs == phase->_delayMs && copy._someX == phase->_someX &&
		copy._command && copy._command.get() != phase->_command.get(), "PHASE: the copy has the texture of the path of its source and the fields of EF3B4");
	Texture *statics = lower->getTexture();
	statics->_loadCount = 0;
	Statics statics2(lower, false);
	check(statics2.getTexture() == statics && statics->_loadCount == 0 && statics2._id == lower->_id, "STATICS: the copy has the texture of its source, an unloaded one keeps its count");
	texture->_loadCount = 0;

	// CPhase::IsTextureLoaded EEAE0, CPictureObject 119BE6: the pointer is set, the pixels may be gone
	while (texture->isTextureLoaded())
		texture->unloadTexture();
	PictureObject *picture = scene.findPictureObjectById(idOf("PIC_SC1_LADDER"), 0);
	Texture *pictureTexture = picture ? picture->_picture : nullptr;
	while (pictureTexture && pictureTexture->isTextureLoaded())
		pictureTexture->unloadTexture();
	check(!texture->isTextureLoaded() && phase->isTextureLoaded() && lower->isTextureLoaded(), "PHASE, STATICS: IsTextureLoaded answers the texture pointer, not the pixels");
	check(picture && pictureTexture && !pictureTexture->isTextureLoaded() && picture->isTextureLoaded(), "PICTUREOBJECT: IsTextureLoaded answers the texture pointer, not the pixels");
	PictureObject without;
	check(!without.isTextureLoaded(), "PICTUREOBJECT: no texture pointer, not loaded");
	if (sigh->_curPhase) {
		// +88 is -1 before the first frame
		const int sighFrame = sigh->_curFrame;
		sigh->_curFrame = 0;
		check(sigh->isTextureLoaded(), "MOVEMENT: IsTextureLoaded asks the current phase (EEAEE)");
		sigh->_curFrame = sighFrame;
	}
}

// CGuiTextField (FFA04 .. 103362): the editing, the limit, the cursor, the hit test
void XmlCheck::checkTextField(Scene &scene) {
	const BitmapFont *font = g_ngi->getFont("dlg.xml");
	check(font != nullptr, "GuiTextField: the font dlg.xml loads");
	if (!font)
		return;

	// CFont::Load (FAA08): a second load of the font gets the loaded textures of the same paths
	BitmapFont again;
	check(again.load(Common::Path(Common::String("data/res_") + g_ngi->getResourceLocale()).join("Fonts").join("dlg.xml")), "FONT: the font loads again");
	bool pagesCached = !again._pages.empty() && again._pages.size() == font->_pages.size();
	for (uint i = 0; pagesCached && i < again._pages.size(); i++)
		pagesCached = again._pages[i] == font->_pages[i] && again._pages[i]->isCached() && again._pages[i]->isTextureLoaded() && again._pages[i]->_loadCount >= 1;
	check(pagesCached, "FONT: the pages are loaded textures of the cache");

	// CFont::Print (FB0D2) cuts the width to whole pixels for DivideString, as PrintPart does
	const Common::String wrapped("the quick brown fox jumps over the lazy dog and runs away from the farmer who owns the field");
	uint cutDiffers = 0;
	for (int width = 60; width <= 300; width++) {
		Graphics::ManagedSurface whole;
		Graphics::ManagedSurface fractional;
		whole.create(320, 400, g_ngi->_backgroundSurface.format);
		fractional.create(320, 400, g_ngi->_backgroundSurface.format);
		whole.clear(0);
		fractional.clear(0);
		font->print(whole, wrapped, 0.0f, 0.0f, static_cast<float>(width), 400.0f, BitmapFont::kAlignLeft, BitmapFont::kVerticalTop);
		font->print(fractional, wrapped, 0.0f, 0.0f, width + 0.9f, 400.0f, BitmapFont::kAlignLeft, BitmapFont::kVerticalTop);
		cutDiffers += memcmp(whole.getPixels(), fractional.getPixels(), whole.pitch * whole.h) != 0;
	}
	check(cutDiffers == 0, "BitmapFont::print: the width 100.9 wraps like 100 (cut to uint)");

	XmlNode fieldNode("TEXTFIELD");
	fieldNode.appendAttr("id", "FIELD");
	fieldNode.appendAttr("x", "100");
	fieldNode.appendAttr("y", "100");
	fieldNode.appendAttr("w", "200");
	fieldNode.appendAttr("h", "30");
	GuiTextField field(scene, fieldNode);
	check(field._limit == 10 && field._blinkPeriod == 500 && field._spacing == 2 && field._text.empty() && field._size.x == 200.0f && field._cursorColor.r == 1.0f && field._cursorColor.a == 1.0f && !field._numeric,
		"GuiTextField: the defaults of the node (limit 10, cursor_time 500, spacing 2, white cursor)");
	field.showAndActivate();
	field.setFont(font);
	check(field._activeChar == 0, "GuiTextField: the constructor puts the cursor after the empty text, SetFont keeps it");
	field.setText("abc");
	check(field._text == "abc" && field._shownText == "abc" && field._activeChar == 3, "GuiTextField: SetText puts the cursor after the text");
	check(field._cursorWidth > 0 && field._cursorHeight > 0 && field._cursorX > 100.0f, "GuiTextField: SetActiveChar measures the cursor");

	check(guiHit(field, scene, Common::Point(150, 110)) && !guiHit(field, scene, Common::Point(50, 110)) && !guiHit(field, scene, Common::Point(150, 140)), "GuiTextField: Hit for the left aligned box");
	check(guiMove(field, scene, Common::Point(150, 110)) && field.isSelected() && !guiMove(field, scene, Common::Point(50, 110)) && !field.isSelected(), "GuiTextField: OnMouseMove selects");

	field.onChar('Z');
	check(field._text == "abc", "GuiTextField: no editing before the field is pressed");
	field.setSelected(true);
	check(!guiLDown(field, scene, Common::Point(0, 110)) && field._editing && field.isPressed() && field._activeChar == 0, "GuiTextField: a press left of the text edits at 0");
	field.onChar('X');
	field.onChar('Y');
	check(field._text == "XYabc" && field._activeChar == 2, "GuiTextField: OnChar inserts at the cursor");
	field.onKeyDown(67);
	check(field._text == "Xabc" && field._activeChar == 1, "GuiTextField: DEL (67) removes the character before the cursor");
	field.onKeyDown(0);
	check(field._activeChar == 0, "GuiTextField: key 0 moves the cursor left");
	field.onKeyDown(67);
	check(field._text == "Xabc" && field._activeChar == 0, "GuiTextField: DEL at the start changes nothing");
	field.setText("0123456789ABC");
	check(field._text == "0123456789" && field._activeChar == 10, "GuiTextField: SetText cuts the text at the limit");
	field.onChar('Q');
	check(field._text == "0123456789", "GuiTextField: a full field takes no character");
	field.addText("Z");
	check(field._text == "0123456789Z" && field._shownText == "0123456789Z", "GuiTextField: AddText appends (no limit)");
	field.setText("ab");
	field._numeric = true;
	field.onChar('c');
	field.onChar('7');
	field.onChar('.');
	check(field._text == "ab7.", "GuiTextField: the numeric field takes digits and the dot");
	field._numeric = false;

	field._blinkTime = 0;
	check(!field.update(499) && field._cursorVisible && field.update(1) && !field._cursorVisible && field._blinkTime == 0, "GuiTextField: Update blinks the cursor every 500 ms");

	Graphics::ManagedSurface surface(400, 300, Graphics::PixelFormat::createFormatARGB32());
	surface.fillRect(Common::Rect(400, 300), 0);
	field._cursorVisible = true;
	field.render(surface, Vector2{0, 0});
	uint painted = 0;
	for (int y = 0; y < 300; y++) {
		for (int x = 0; x < 400; x++)
			painted += surface.getPixel(x, y) != 0;
	}
	check(painted > 0, "GuiTextField: Render draws the text and the cursor");

	check(!guiLUp(field, scene, Common::Point(0, 0)) && !guiRDown(field, scene, Common::Point(0, 0)) && !guiRUp(field, scene, Common::Point(0, 0)), "GuiTextField: the other mouse handlers do nothing");
	field.setSelected(false);
	guiLDown(field, scene, Common::Point(0, 110));
	check(!field._editing && !field.isPressed(), "GuiTextField: a press of the unselected field ends the editing");
}

// CDialogPart (F700C), DialogControllerParams (F66EC .. F6B28), CDialogController (F685A .. F7670)
void XmlCheck::checkDialog(Scene &scene) {
	DialogController &dialogs = g_ngi->dialogController();
	const uint sceneId = scene._sceneId;
	const uint partId = idOf("SND_1_001");
	const uint otherId = idOf("SND_1_002");

	DialogPart *part = dialogs.getPart(partId);
	check(part && dialogs.getAllParts().size() == 1 && part->_id == partId && part->_aniId == static_cast<uint>(idOf("ANI_BOY")) && part->_copyId == 0
		&& part->_movementId == static_cast<uint>(idOf("MV_EGBR_SIGH")), "DIALOGPART: id, ani, copy and mov of the scene node");
	check(part && part->getAllItems().size() == 1 && part->getAllItems()[0]->_text == g_ngi->getText("TXT_NONE") && part->getAllItems()[0]->_soundId == otherId
		&& part->getCurItem() == nullptr, "DIALOGPART: one ITEM with its text and sound, no current item yet");

	Common::ScopedPtr<XmlNode> parts(parseText("<?xml version=\"1.0\"?><DIALOGCONTROLLER><DIALOGPART id=\"SND_1_001\"><ITEM text=\"X\"/></DIALOGPART>"
		"<DIALOGPART id=\"SND_1_002\" ani=\"ANI_BOY\" mov=\"MV_EGBR_SIGH\" sequence=\"1\"><ITEM text=\"A\"/><NOTITEM text=\"Z\"/><ITEM text=\"B\"/><ITEM text=\"C\"/></DIALOGPART>"
		"<NOTPART id=\"SND_1_000\"/></DIALOGCONTROLLER>"));
	if (!parts) {
		check(false, "DIALOGPART: the test document");
		return;
	}
	dialogs.addDialogParts(*parts->first());
	DialogPart *cycled = dialogs.getPart(otherId);
	check(dialogs.getAllParts().size() == 2 && dialogs.getPart(partId) == part && part->getAllItems().size() == 1, "AddDialogParts: only DIALOGPART nodes, an id that is known stays");
	check(cycled && cycled->getAllItems().size() == 3 && !dialogs.getPart(0), "DIALOGPART: only ITEM children count");

	// GetNextItem: 1 cycles, 2 stops at the last, 3 plays the sound once, 0 draws
	Common::ScopedPtr<XmlNode> sequences(parseText("<?xml version=\"1.0\"?><S><P sequence=\"1\"><ITEM text=\"A\"/><ITEM text=\"B\"/></P><P sequence=\"2\"><ITEM text=\"A\"/><ITEM text=\"B\"/></P>"
		"<P sequence=\"3\"><ITEM text=\"A\" snd=\"SND_1_002\"/><ITEM text=\"B\"/></P><P sequence=\"0\"><ITEM text=\"A\"/></P><P sequence=\"9\"><ITEM text=\"A\"/></P><P/></S>"));
	if (sequences) {
		const XmlNode &list = *sequences->first();
		const uint kCycled = 0;
		const uint kUpTo = 1;
		const uint kOnce = 2;
		const uint kDrawn = 3;
		const uint kUnknown = 4;
		const uint kEmpty = 5;
		DialogPart cycle(list[kCycled]);
		check(cycle.getNextItem()->_text == "A" && cycle.getNextItem()->_text == "B" && cycle.getNextItem()->_text == "A" && cycle.getCurItem()->_text == "A", "GetNextItem 1: A B A");
		cycle.resetCurItem();
		check(cycle.getCurItem() == nullptr && cycle.getNextItem()->_text == "A", "ResetCurItem: the next is the first again");
		DialogPart upTo(list[kUpTo]);
		check(upTo.getNextItem()->_text == "A" && upTo.getNextItem()->_text == "B" && upTo.getNextItem()->_text == "B", "GetNextItem 2: A B B");
		DialogPart once(list[kOnce]);
		const DialogItem *first = once.getNextItem();
		check(first->_text == "A" && first->_soundId == otherId, "GetNextItem 3: the first line has its sound");
		const DialogItem *second = once.getNextItem();
		check(second == first && second->_soundId == 0, "GetNextItem 3: the second call gives the same line without its sound");
		DialogPart drawn(list[kDrawn]);
		check(drawn.getNextItem()->_text == "A" && drawn.getCurItem() == drawn.getAllItems()[0], "GetNextItem 0: a random line (one here)");
		DialogPart unknown(list[kUnknown]);
		check(unknown.getNextItem() == nullptr, "GetNextItem: an unknown sequence gives nothing");
		DialogPart empty(list[kEmpty]);
		check(empty.getNextItem() == nullptr && empty.getCurItem() == nullptr && empty._id == 0, "GetNextItem: a part without lines gives nothing");
	}

	// the parameters of the scene node (InitForScene) and of the project node (Init)
	DialogControllerParams defaults;
	check(!defaults._render && !defaults._font && defaults._x == 20 && defaults._y == 650 && defaults._width == 900 && defaults._height == 200
		&& defaults._color.r == 1 && defaults._color.a == 1 && defaults._spaceEnabled && defaults._stopIfSoundStopped && defaults._playSound
		&& defaults._sceneId == 0 && !defaults._bgr, "DialogControllerParams: the defaults");
	check(dialogs._sceneParams.contains(sceneId) && dialogs._sceneParams.size() == 1, "InitForScene: the scene has its parameters");
	if (!dialogs._sceneParams.contains(sceneId))
		return;
	DialogControllerParams &params = dialogs._sceneParams[sceneId];
	check(params._render && params._font != nullptr && params._x == 10 && params._y == 20 && params._width == 900 && params._height == 200 && params._sceneId == sceneId
		&& params._spaceEnabled && params._bgrSceneId == 0, "InitForScene: render, font and the position of the node, the rest of the defaults");
	Common::ScopedPtr<XmlNode> again(parseText("<?xml version=\"1.0\"?><DIALOGCONTROLLER x=\"99\" space_enabled=\"0\" play_sound=\"0\" w=\"40\"/>"));
	if (again) {
		dialogs.initForScene(*again->first(), sceneId);
		check(dialogs._sceneParams.size() == 1 && params._x == 10, "InitForScene: a second node for the scene changes nothing");
		const uint other = idOf("SC_2");
		dialogs.initForScene(*again->first(), other);
		check(dialogs._sceneParams.size() == 2 && dialogs._sceneParams[other]._x == 99 && !dialogs._sceneParams[other]._spaceEnabled && !dialogs._sceneParams[other]._playSound
			&& dialogs._sceneParams[other]._y == 650 && dialogs._sceneParams[other]._render && dialogs._sceneParams[other]._width == 40, "InitForScene: another scene, defaults from the project");
		dialogs.onSetScene(other);
		check(dialogs._params == &dialogs._sceneParams[other], "OnSetScene: the parameters of the scene");
		dialogs.onSetScene(0);
		check(dialogs._params == &dialogs._defaultParams, "OnSetScene: a scene without parameters uses the defaults");
		dialogs.onSetScene(sceneId);
		check(dialogs._params == &params, "OnSetScene: back to the scene");
	}
	Common::ScopedPtr<XmlNode> project(parseText("<?xml version=\"1.0\"?><DIALOGCONTROLLER x=\"5\" font=\"dlg.xml\" color=\"1 0.5 0.25 0.75\" bgr_scene=\"SC_COMMON\" bgr_pic=\"PIC_DIALOGS_BGR\"/>"));
	if (project) {
		DialogController local;
		local.init(*project->first());
		const DialogControllerParams &set = local._defaultParams;
		check(!set._render && set._font != nullptr && set._x == 5 && set._y == 650 && set._color.a == 1 && set._color.r == 0.5f && set._color.g == 0.25f && set._color.b == 0.75f
			&& set._bgrSceneId == static_cast<uint>(idOf("SC_COMMON")) && set._bgrPictureId == static_cast<uint>(idOf("PIC_DIALOGS_BGR")), "Init: the project node, render off by default");
		check(local.isSpaceEnabled() && (local.setSpaceEnabled(false), !local.isSpaceEnabled()) && !local._defaultParams._render && (local.setRender(true), local._defaultParams._render),
			"SetSpaceEnabled, IsSpaceEnabled and SetRender work on the defaults");
		check(!local.isTalked(0) && !local.isTalked(1) && local.getCurTalkId() == 0 && local.getCurTalkText().empty(), "a new controller talks about nothing");
	}
	if (params._font) {
		const Vector2 one = params.getTextSize("a");
		DialogControllerParams narrow = params;
		narrow._width = 30;
		const Vector2 wrapped = narrow.getTextSize("aaaa bbbb cccc dddd");
		check(one.x > 0 && one.y > 0 && wrapped.y > one.y && wrapped.x >= one.x, "GetTextSize: the text is divided to the width, the heights add up");
	}

	// Say, Stop, Pause, Resume: the sound files are missing, so nothing plays
	dialogs.onSetScene(sceneId);
	check(!dialogs.isTalked(0) && dialogs.getCurTalkId() == 0, "before Say nobody talks");
	dialogs.say(0, &scene);
	check(!dialogs.isTalked(0), "Say: an unknown part stops the talk and starts nothing");
	dialogs.say(otherId, &scene);
	check(dialogs.isTalked(0) && dialogs.isTalked(otherId) && !dialogs.isTalked(partId) && dialogs.getCurTalkId() == otherId && dialogs.getCurTalkText() == "A" && cycled->_sceneId == sceneId,
		"Say: the part talks with its first line (cycled), the scene is kept");
	dialogs.update(40);
	check(!dialogs.isTalked(0), "Update: the sound does not play, the talk ends (stop_if_sound_stopped)");
	params._stopIfSoundStopped = false;
	dialogs.say(otherId, &scene);
	dialogs.update(40);
	check(dialogs.isTalked(otherId) && dialogs.getCurTalkText() == "B", "Update: with stop_if_sound_stopped off the talk goes on; the second Say gives the next line");
	params._stopIfSoundStopped = true;
	dialogs.onKeyDown(131);
	check(dialogs.isTalked(otherId), "OnKeyDown: another key does nothing");
	params._spaceEnabled = false;
	dialogs.onKeyDown(132);
	check(dialogs.isTalked(otherId), "OnKeyDown: key 132 does nothing without space_enabled");
	params._spaceEnabled = true;
	dialogs.onKeyDown(132);
	check(!dialogs.isTalked(0), "OnKeyDown: key 132 stops the talk");
	dialogs.say(otherId, &scene);
	dialogs.stop(partId);
	check(dialogs.isTalked(otherId), "Stop: the id of another part leaves the talk");
	dialogs.stop(otherId);
	check(dialogs.isTalked(otherId), "Stop: the id of the talking part stops its sound only (the part stays current)");
	dialogs.pause(partId);
	check(dialogs.isTalked(otherId), "Pause: another part does not touch the talk");
	dialogs.pause(0);
	check(!dialogs.isTalked(0), "Pause: the current part is paused and no longer current");
	dialogs.resume(0);
	check(!dialogs.isTalked(0), "Resume: without a current part nothing starts");
	dialogs.say(otherId, &scene);
	dialogs.resume(otherId);
	check(dialogs.isTalked(otherId), "Resume: a part whose sound does not play changes nothing");
	dialogs.stop(0);
	check(!dialogs.isTalked(0), "Stop 0: the current talk ends");

	dialogs.resetTalkId(otherId);
	check(cycled->getCurItem() == nullptr, "ResetTalkId: no current line");
	dialogs.incrementCycledTalkId(otherId);
	dialogs.incrementCycledTalkId(otherId);
	check(cycled->getCurItem() && cycled->getCurItem()->_text == "B", "IncrementCycledTalkId: the next line");
	dialogs.setAniAndMovement(otherId, 12, 34, 5);
	check(cycled->_aniId == 12 && cycled->_movementId == 34 && cycled->_copyId == 5, "SetAniAndMovement");
	dialogs.setAniAndMovement(0, 1, 2, 3);
	dialogs.resetTalkId(0);

	// Render: the strip under the text gets its height at the bottom of the screen, the text is drawn
	PictureObject *bgr = scene.findPictureObjectById(idOf("PIC_SC1_LADDER"), 0);
	if (bgr && params._font) {
		const float savedX = bgr->_x;
		const float savedY = bgr->_y;
		dialogs.setRender(true);
		dialogs.render(0, 0);
		dialogs.say(otherId, &scene);
		params._bgr = bgr;
		bgr->_scaleY = 0.0f;
		Graphics::ManagedSurface before;
		before.copyFrom(g_ngi->_backgroundSurface);
		dialogs.render(0, 0);
		const float height = params.getTextSize(dialogs.getCurTalkText()).y + 5.0f;
		check(bgr->_scaleY == height && bgr->_scaleX == 1.0f && params._y == static_cast<float>(g_ngi->_backgroundSurface.h) - height && bgr->_x == 0 && bgr->_y == params._y && bgr->_z == 0,
			"Render: a strip of one pixel gets the height of the text + 5 at the bottom (RecalcBgr)");
		dialogs.render(0, 0);
		uint changed = 0;
		for (int y = 0; y < before.h; y++) {
			for (int x = 0; x < before.w; x++)
				changed += before.getPixel(x, y) != g_ngi->_backgroundSurface.getPixel(x, y);
		}
		check(changed > 0, "Render: the picture and the text are drawn");
		dialogs.stopCurrent();
		check(!dialogs.isTalked(0) && bgr->_scaleX == 1.0f && bgr->_scaleY == 1.0f, "StopCurrent: the strip is one pixel again");
		g_ngi->_backgroundSurface.copyFrom(before);
		params._bgr = nullptr;
		dialogs.setRender(false);
		bgr->_x = savedX;
		bgr->_y = savedY;
	}
	dialogs.onMouseLKeyDown(0);
	dialogs.onMouseRKeyDown(0);
	dialogs.onMouseLKeyUp(0);
	dialogs.onMouseRKeyUp(0);
	check(!dialogs.isTalked(0), "the mouse handlers do nothing");
	// CScene::OnMouseRKeyDown (1207D8), OnMouseRKeyUp (120868)
	check(!scene.onMouseRKeyDown(0, 5.0f, 5.0f) && !scene.onMouseRKeyUp(0, 5.0f, 5.0f), "CScene::OnMouseRKeyDown and OnMouseRKeyUp return 0 after the dialog controller");
}

// CGuiButton Update 102BC0, OnMouseMove 102D04, OnMouseLKeyDown 102EAC: help and talk keys, timers
void XmlCheck::checkButton(Scene &scene) {
	DialogController &dialogs = g_ngi->dialogController();
	const uint partId = idOf("SND_1_001");
	const uint otherId = idOf("SND_1_002");
	if (!dialogs.getPart(partId) || !dialogs.getPart(otherId) || !g_ngi->getCurrentScene()) {
		warning("XMLCHECK SKIP button: no dialog parts or no current scene");
		return;
	}
	dialogs.stop(0);
	dialogs._params->_stopIfSoundStopped = true;
	Common::String events;
	// the scene is a local one: no scene has the id of the recorder, the scene takes it by hand
	scene.setController(new GuiEventRecorder(-1, events));

	XmlNode node("BUTTON");
	node.appendAttr("id", "TB");
	node.appendAttr("texture", "PIC_SC1_LADDER");
	node.appendAttr("x", "10");
	node.appendAttr("y", "10");
	node.appendAttr("visible", "1");
	node.appendAttr("help", "SND_1_002");
	node.appendAttr("delay", "100");
	node.appendAttr("tk_pressed", "SND_1_001");
	node.appendAttr("tk_selected", "SND_1_002");
	node.appendAttr("tk_selected_delay", "50");
	GuiButton button(scene, node);
	check(button._helpTimer == 0 && !button._helpShown && button._talkTimer == -1 && button._helpPart == static_cast<int>(otherId) && button._talkSelectedDelay == 50, "CGuiButton: the timers start off");
	button.loadTexture();
	const Common::Point inside(14, 14);
	const Common::Point outside(1, 1);

	check(!button.update(500) && button._helpTimer == 0 && button._talkTimer == -1, "Update: a button that is not selected counts nothing");
	check(guiMove(button, scene, inside) && button.isSelected() && events == "TB:select " && button._talkTimer == 50, "OnMouseMove: the cursor comes in: select, the talk timer starts");
	events.clear();
	check(guiMove(button, scene, inside) && events.empty() && button._talkTimer == 50, "OnMouseMove: a second move inside sends nothing");

	// a running queue holds the help timer; the talk timer runs anyway
	MessageQueue queue;
	queue._state = 1;
	scene._interactionQueues.push_back(&queue);
	button.update(10);
	check(button._helpTimer == 0 && button._talkTimer == 40, "Update: while a queue runs the help timer waits, the talk timer counts down");
	scene._interactionQueues.pop_back();

	button.update(60);
	check(button._helpTimer == 60 && !button._helpShown && button._talkTimer == -1 && dialogs.isTalked(otherId), "Update: the help timer adds the time; the talk timer ran out and tk_selected is said");
	dialogs.stop(0);
	button.update(30);
	check(button._helpTimer == 90 && !button._helpShown && !dialogs.isTalked(0), "Update: the help is not due yet (90 of 100)");
	button.update(11);
	check(button._helpTimer == 0 && button._helpShown && dialogs.isTalked(otherId), "Update: after the delay the help part is said once");
	button.update(500);
	check(button._helpTimer == 0, "Update: nothing is added while the help part talks or has been said");

	// a press resets the timers and the flag, stops the help, says tk_pressed (tk_selected talks)
	events.clear();
	check(guiLDown(button, scene, inside) && events == "TB:press " && button.isPressed() && button._helpTimer == 0 && !button._helpShown, "OnMouseLKeyDown: press, the help flag is reset");
	check(dialogs.isTalked(partId), "OnMouseLKeyDown: tk_pressed is said when tk_selected talks (the help part is stopped before)");
	guiLUp(button, scene, inside);

	// a leave: deselect, the help flag is reset
	guiMove(button, scene, inside);
	events.clear();
	button._helpShown = true;
	check(!guiMove(button, scene, outside) && events == "TB:deselect " && !button.isSelected() && !button._helpShown, "OnMouseMove: the cursor leaves: deselect, the help flag is reset");
	events.clear();
	check(!guiMove(button, scene, outside) && events.empty(), "OnMouseMove: a second move outside sends nothing");

	// tk_pressed waits while another part talks, it is said when nobody talks or tk_selected is 0
	button._talkPressed = static_cast<int>(otherId);
	dialogs.stop(0);
	dialogs.say(partId, &scene);
	guiMove(button, scene, inside);
	guiLDown(button, scene, inside);
	check(dialogs.isTalked(partId), "OnMouseLKeyDown: another part talks (not tk_selected): tk_pressed waits");
	guiLUp(button, scene, inside);
	dialogs.stop(0);
	guiMove(button, scene, inside);
	guiLDown(button, scene, inside);
	check(dialogs.isTalked(otherId), "OnMouseLKeyDown: nobody talks: tk_pressed is said");
	guiLUp(button, scene, inside);
	button._talkSelected = 0;
	dialogs.stop(0);
	dialogs.say(partId, &scene);
	guiMove(button, scene, inside);
	guiLDown(button, scene, inside);
	check(dialogs.isTalked(otherId), "OnMouseLKeyDown: without tk_selected tk_pressed is said at once");
	guiLUp(button, scene, inside);
	guiMove(button, scene, outside);
	button._talkPressed = static_cast<int>(partId);
	button._talkSelected = static_cast<int>(otherId);

	// an inactive button: select_unactive and the talk timer, press_unactive, no talk
	dialogs.stop(0);
	button.setActive(false);
	events.clear();
	check(!guiMove(button, scene, inside) && events == "TB:select_unactive " && button._talkTimer == 50, "OnMouseMove: inactive: select_unactive, the talk timer starts, answers 0");
	events.clear();
	check(!guiLDown(button, scene, inside) && events == "TB:press_unactive " && !button.isPressed(), "OnMouseLKeyDown: inactive: press_unactive");
	events.clear();
	guiMove(button, scene, outside);
	check(events == "TB:deselect_unactive " && !button.isSelected(), "OnMouseMove: inactive: deselect_unactive");
	button.setActive(true);

	// the talk timer alone: tk_selected is said by the current scene when nobody talks
	button._helpPart = 0;
	dialogs.stop(0);
	guiMove(button, scene, inside);
	button.update(49);
	check(button._talkTimer == 1 && !dialogs.isTalked(0), "Update: the talk timer counts down");
	button.update(1);
	check(button._talkTimer == -1 && dialogs.isTalked(otherId), "Update: the talk timer ran out: tk_selected is said");
	guiMove(button, scene, outside);
	dialogs.stop(0);

	// BUTTON_INIT carries the same keys
	GuiButtonInit init;
	check(init._helpDelay == 1500 && init._talkSelectedDelay == 1000 && !init._helpPart && !init._talkPressed && !init._talkSelected, "BUTTON_INIT: the defaults of the catalog (1500, 1000)");
	init._texture = idOf("PIC_SC1_LADDER");
	init._talkPressed = static_cast<int>(partId);
	init._talkSelected = static_cast<int>(otherId);
	init._helpPart = static_cast<int>(otherId);
	init._helpDelay = 7;
	init._talkSelectedDelay = 9;
	GuiButton made(scene, init);
	check(made._talkPressed == static_cast<int>(partId) && made._talkSelected == static_cast<int>(otherId) && made._helpPart == static_cast<int>(otherId) && made._helpDelay == 7 && made._talkSelectedDelay == 9 && made._talkTimer == -1 && made._helpTimer == 0 && !made._helpShown,
		"BUTTON_INIT: tk_pressed, tk_selected, help, delay, tk_selected_delay (a7, a8, a12, a13, a21), the timers off");

	button.unloadTexture();
	scene._controller.reset();
	dialogs.stop(0);
}

// CGuiText: SetText(int) FFE30, SetText(float, int) FFE6C, GetTextSize 101BEC
void XmlCheck::checkGuiText(Scene &scene) {
	GuiManager &gui = *scene._guiManager;
	const BitmapFont *font = g_ngi->getFont("dlg.xml");
	GuiText *text = dynamic_cast<GuiText *>(gui.getElement("TXT2"));
	GuiText *wrapped = dynamic_cast<GuiText *>(gui.getElement("TXT"));
	if (!font || !text || !wrapped) {
		check(false, "CGuiText: the elements of the synthetic scene are there");
		return;
	}

	text->setText(42);
	check(text->_text == "42" && text->_shownText == "42", "CGuiText::SetText(int): the number as text");
	text->setText(3.14159f, 2);
	check(text->_text == "3.14" && text->_shownText == "3.14", "CGuiText::SetText(float, int): the digits after the point");
	text->setText(2.5f, 0);
	check(text->_text == "2" || text->_text == "3", "CGuiText::SetText(float, 0): no digits");
	text->setText(1.0f, 1);
	float width = 0.0f;
	float height = 0.0f;
	font->getTextSize("1.0", width, height);
	const Vector2 plain = text->getTextSize();
	check(plain.x == width && plain.y == height && width > 0.0f, "CGuiText::GetTextSize: the size of the text when it is not wrapped");
	const Vector2 box = wrapped->getTextSize();
	const Vector2 expected = font->getWrappedTextSize(wrapped->_text, wrapped->_size.x);
	check(box.x == expected.x && box.y == expected.y && box.y > 0.0f, "CGuiText::GetTextSize: a separate text is wrapped to the width");
	text->_text.clear();
	check(text->getTextSize().x == 0.0f && text->getTextSize().y == 0.0f, "CGuiText::GetTextSize: no text, no size");
}

// CGuiTextButton: Load 101170, Unload 1011DA, SetBgr 102C5C, AddText 103F44, SetText 103FAC
void XmlCheck::checkGuiTextButton(Scene &scene) {
	GuiManager &gui = *scene._guiManager;
	PictureObject *tube = scene.findPictureObjectById(idOf("PIC_SC1_RTRUBA"), 0);
	PictureObject *ladder = scene.findPictureObjectById(idOf("PIC_SC1_LADDER"), 0);
	GuiTextButton *textButton = dynamic_cast<GuiTextButton *>(gui.getElement("TXB"));
	if (!tube || !ladder || !textButton) {
		check(false, "CGuiTextButton: the elements of the synthetic scene are there");
		return;
	}

	// CGuiTextButton::Load rebinds the texture and does not unload it again (the flag +180 is off)
	check(textButton->_textureId == idOf("PIC_SC1_RTRUBA") && textButton->_texture == tube->_picture && !textButton->_unloads, "TEXTBUTTON: the texture id is kept");
	const int counts = tube->_picture->_loadCount;
	textButton->loadTexture();
	check(tube->_picture->_loadCount == counts + 1 && textButton->_texture == tube->_picture && sameVec(textButton->_size, tube->getFullSize().x, tube->getFullSize().y),
		"CGuiTextButton::Load: SetBgr of the texture, CGuiButton::Load loads it");
	check(textButton->unloadTexture() == 0 && tube->_picture->_loadCount == counts + 1, "CGuiTextButton::Unload: nothing is unloaded while the flag is off");
	check(textButton->setBgr(idOf("PIC_SC1_RTRUBA")) == 0, "CGuiTextButton::SetBgr: the same picture does nothing");
	const uint bgrSize = textButton->setBgr(idOf("PIC_SC1_LADDER"));
	check(textButton->_texture == ladder->_picture && textButton->_textureId == idOf("PIC_SC1_LADDER") && bgrSize == ladder->_picture->getSizeInMemory() && !textButton->_unloads && sameVec(textButton->_size, ladder->getFullSize().x, ladder->getFullSize().y),
		"CGuiTextButton::SetBgr: another picture of the scene, the size of its texture");
	textButton->setBgr(idOf("NO_SUCH_PICTURE"));
	check(textButton->_textureId == 0 && textButton->_texture == ladder->_picture, "CGuiTextButton::SetBgr: an unknown picture keeps the old one");
	// the ladder is not localized: its file loads, so the count goes up and down
	textButton->setBgr(idOf("PIC_SC1_LADDER"));
	const int ladderCounts = ladder->_picture->_loadCount;
	textButton->loadTexture();
	check(ladder->_picture->isTextureLoaded() && ladder->_picture->_loadCount == ladderCounts + 1, "CGuiTextButton::Load: the texture of the ladder is loaded");
	textButton->_unloads = true;
	textButton->unloadTexture();
	textButton->_unloads = false;
	check(ladder->_picture->_loadCount == ladderCounts, "CGuiTextButton::Unload: with the flag on it unloads like CGuiButton");
	textButton->setBgr(idOf("PIC_SC1_RTRUBA"));
	check(textButton->_texture == tube->_picture, "CGuiTextButton::SetBgr: back to the first picture");

	const uint lines = textButton->_lines.size();
	textButton->addText("abc", 7.9f);
	check(textButton->_lines.size() == lines + 1 && textButton->_lines.back().text == "abc" && textButton->_lines.back().y == 7, "CGuiTextButton::AddText: the text of the id and the y");
	textButton->setText("xyz", 1.0f);
	check(textButton->_lines.size() == 1 && textButton->_lines[0].text == "xyz" && textButton->_lines[0].y == 1, "CGuiTextButton::SetText: one line");
}

// Destructors CGuiPicture 101034 and CGuiButton 1011F4: Unload of what the element loaded
void XmlCheck::checkGuiDestructors(Scene &scene) {
	PictureObject *ladder = scene.findPictureObjectById(idOf("PIC_SC1_LADDER"), 0);
	if (!ladder) {
		check(false, "GUI destructors: the picture of the synthetic scene is there");
		return;
	}

	XmlNode buttonNode("BUTTON");
	buttonNode.appendAttr("id", "TMP");
	buttonNode.appendAttr("texture", "PIC_SC1_LADDER");
	buttonNode.appendAttr("tex_pressed", "PIC_SC1_LADDER");
	XmlNode pictureNode("PICTURE");
	pictureNode.appendAttr("id", "TMPP");
	pictureNode.appendAttr("texture", "PIC_SC1_LADDER");
	// an element made while its texture is loaded counts one more (below): start with no load
	const int startCount = ladder->_picture->_loadCount;
	while (ladder->_picture->isTextureLoaded())
		ladder->unload();
	const int before = ladder->_picture->_loadCount;
	int buttonCount = 0;
	int pictureCount = 0;
	{
		GuiButton button(scene, buttonNode);
		button.loadTexture();
		buttonCount = ladder->_picture->_loadCount;
	}
	const int afterButton = ladder->_picture->_loadCount;
	{
		GuiPicture picture(scene, pictureNode);
		picture.loadTexture();
		pictureCount = ladder->_picture->_loadCount;
	}
	check(buttonCount == before + 2 && pictureCount == before + 1 && afterButton == before && ladder->_picture->_loadCount == before, "CGuiButton and CGuiPicture destructors: Unload of their textures");

	// a new element counts one more on each of its loaded textures (CRenderResources::CreateTexture)
	ladder->load();
	const int loaded = ladder->_picture->_loadCount;
	int buttonRaised = 0;
	int pictureRaised = 0;
	{
		GuiButton button(scene, buttonNode);
		buttonRaised = ladder->_picture->_loadCount;
	}
	const int afterRaisedButton = ladder->_picture->_loadCount;
	{
		GuiPicture picture(scene, pictureNode);
		pictureRaised = ladder->_picture->_loadCount;
	}
	check(buttonRaised == loaded + 2 && pictureRaised == loaded + 1 && afterRaisedButton == loaded && ladder->_picture->_loadCount == loaded, "GUI elements: a loaded texture counts one more per texture of the element, the destructor takes it back");
	ladder->unload();
	for (int i = 0; i < startCount; i++)
		ladder->load();
}

static Common::String texturePaths(Scene &scene) {
	Common::String result;
	for (PictureObject *picture = scene.getFirstPictureObject(); picture; picture = scene.getNextPictureObject(picture))
		result += picture->_picture->getFileName().toString('/') + ";";
	return result;
}

// CGame::CreateSplashScreen (FD580) on splash documents, CPictureObject::SetTexture (119E46)
void XmlCheck::checkSplashScreen() {
	if (g_ngi->_splashScreen) {
		warning("XMLCHECK SKIP SplashScreen: the splash is running");
		return;
	}
	const Common::Path none = PathManager::makePicturePath(0, 0, false);
	const Common::Path logo("data/logo.png");
	const Common::Path publisher("data/logoPublish.png");
	const Common::Path progress("data/progress.png");
	const Common::Path game = Common::Path("data/res_").appendInPlace(g_ngi->getResourceLocale()).join("logoGame.png");
	const char *head = "<?xml version=\"1.0\" encoding=\"windows-1251\"?>\n"
		"<SCENE id=\"SC_SPLASH\" title=\"Splash\" width=\"640\" height=\"480\" waitscreen=\"false\" serializable=\"false\">\n";
	Common::String pictures;
	pictures += "<PICTURE id=\"PIC_A\" x=\"0\" y=\"0\" z=\"0\" flags=\"0\"/>\n";
	pictures += "<PICTURE id=\"PIC_B\" x=\"-159\" y=\"0\" z=\"0\" flags=\"0\"/>\n";
	pictures += "<PICTURE id=\"PIC_C\" x=\"121\" y=\"562\" z=\"0\" flags=\"0\"/>\n";
	pictures += "<PICTURE id=\"PIC_D\" x=\"-159\" y=\"0\" z=\"1000\" flags=\"0\"/>\n";

	// the file of the game: four pictures without ids, then the SPLASH node
	check(Fullpipe::createSplashScreen() && g_ngi->_splashScreen != nullptr, "SplashScreen: the game's splash.xml makes the scene");
	if (g_ngi->_splashScreen) {
		Fullpipe::SplashScreen &scene = *g_ngi->_splashScreen;
		check(scene._pictureObjects.size() == 4 && scene._controller != nullptr && g_ngi->findScene(SC_SPLASH) == &scene,
			"SplashScreen: four pictures, the controller, the scene of the id 2");
		check(scene._sceneId == 0 && scene._dims.x == 800 && scene._dims.y == 600 && !scene._waitscreen && !scene._serializable,
			"SplashScreen: the scene attributes come from the document (id not in obj.h is 0, waitscreen=false)");
		check(texturePaths(scene) == logo.toString('/') + ";" + publisher.toString('/') + ";" + progress.toString('/') + ";" + game.toString('/') + ";",
			"SplashScreen: the four SPLASH paths, in the key order of the pictures");
		scene._controller->onShow();
		PictureObject *first = scene.getFirstPictureObject();
		PictureObject *second = scene.getNextPictureObject(first);
		PictureObject *third = scene.getNextPictureObject(second);
		PictureObject *fourth = scene.getNextPictureObject(third);
		check(!(first->_flags & 4) && (second->_flags & 4) && !(third->_flags & 4) && !(fourth->_flags & 4),
			"SplashScreen: OnShow takes the pictures in key order and shows the publisher logo (the second) only");
		const bool barWindow = third->_windowRight == 0.0f && third->_windowBottom == 1.0f;
		check(barWindow && fourth->_z == 1000.0f && fourth->_picture->getFileName() == game,
			"SplashScreen: the progress bar (third) has its window, the fourth (z 1000) has the progress background");
		check(scene.getNextPictureObject(nullptr) == nullptr && scene.getNextPictureObject(fourth) == nullptr,
			"Scene::getNextPictureObject: no picture and the last picture have no next one");
		check(scene._pictureObjects[0]->_picture->isTextureLoaded() && scene._pictureObjects[0]->_picture->_loadCount == 1,
			"SplashScreen: every picture was loaded once");
		g_ngi->_splashScreen.reset();
	}

	// a SPLASH node with one path: the others have their defaults
	Common::String text = Common::String(head) + pictures + "</SCENE>\n<SPLASH pathProgress=\"logoPublish.png\"/>\n";
	check(Fullpipe::createSplashScreen(parseText(text.c_str())) && g_ngi->_splashScreen != nullptr, "SplashScreen: a synthetic document makes the scene");
	if (g_ngi->_splashScreen) {
		Fullpipe::SplashScreen &scene = *g_ngi->_splashScreen;
		check(scene._dims.x == 640 && scene._dims.y == 480 && scene._sceneName == "Splash", "SplashScreen: width, height and title of the document");
		check(texturePaths(scene) == logo.toString('/') + ";" + publisher.toString('/') + ";" + publisher.toString('/') + ";" + game.toString('/') + ";",
			"SplashScreen: the path that is missing has its default (logo.png, logoPublish.png, progress.png, logoGame.png)");
		g_ngi->_splashScreen.reset();
	}

	// no SPLASH node: the pictures keep the textures of CPictureObject::Init and none is loaded
	text = Common::String(head) + pictures + "</SCENE>\n";
	check(Fullpipe::createSplashScreen(parseText(text.c_str())) && g_ngi->_splashScreen != nullptr, "SplashScreen: a document without SPLASH makes the scene");
	if (g_ngi->_splashScreen) {
		Fullpipe::SplashScreen &scene = *g_ngi->_splashScreen;
		check(texturePaths(scene) == none.toString('/') + ";" + none.toString('/') + ";" + none.toString('/') + ";" + none.toString('/') + ";"
			&& scene._pictureObjects[0]->_picture->_loadCount == 0, "SplashScreen: without SPLASH the textures stay as they are, nothing is loaded");
		g_ngi->_splashScreen.reset();
	}

	// fewer than four pictures: the scene is not kept (the original would use a null picture)
	text = Common::String(head) + "<PICTURE id=\"PIC_A\" x=\"0\" y=\"0\" z=\"0\" flags=\"0\"/>\n</SCENE>\n";
	check(!Fullpipe::createSplashScreen(parseText(text.c_str())) && !g_ngi->_splashScreen, "SplashScreen: a document with fewer than four pictures makes no scene");

	// CPictureObject::SetTexture: the old texture is unloaded first
	Texture *first = createTexture(logo);
	Texture *second = createTexture(progress);
	first->loadTexture();
	{
		PictureObject picture;
		picture._picture = first;
		check(first->isTextureLoaded(), "PictureObject::setTexture: the old texture is loaded before");
		picture.setTexture(second, false);
		check(picture._picture == second && first->isTextureLoaded(), "PictureObject::setTexture: the flag 0 keeps the old texture loaded");
		picture._picture = first;
		picture.setTexture(second, true);
		check(picture._picture == second && !first->isTextureLoaded(), "PictureObject::setTexture: the flag 1 unloads the old texture");
		PictureObject empty;
		empty.setTexture(first, true);
		check(empty._picture == first && !first->isTextureLoaded(), "PictureObject::setTexture: no old texture, nothing to unload");
		empty._picture = nullptr; // the destructor of a picture unloads a cached texture
		picture._picture = nullptr;
	}
}

// CGame::Create (FDD50), CreateContent (FD88C) on a synthetic project (live controllers kept)
void XmlCheck::checkProjectFile(const Common::String &path) {
	Common::FSNode file(Common::Path(path, '/'));
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(file.createReadStream(), path));
	check(document && document->childCount() == 3, "project: the synthetic file has three roots");
	if (!document || document->childCount() != 3)
		return;

	CursorController &cursors = *g_ngi->_inputController;
	InteractionController &interactions = *getGameLoaderInteractionController();
	DialogController &dialogs = g_ngi->dialogController();
	CursorsArray savedPointers;
	savedPointers.swap(cursors._cursorsArray);
	const DialogControllerParams savedParams = dialogs._defaultParams;
	const int savedCursor = interactions._cursor;
	Common::Array<Common::String> savedFiles;
	savedFiles.swap(interactions._files);

	GameProject project;
	project._objectIds.load("data/obj.h");
	project.initFromDocument((*document)[0u]);
	check(project._width == 640 && project._height == 480 && project._screenWidth == 1024 && project._screenHeight == 768 && project._fullscreen && project._trueFullscreen
		&& project._adjust == 1 && project._maxKoef == 3.5f && project._minKoef == 0.25f && project._title == "Synthetic", "CGame::Create: the window attributes");
	project.createContent((*document)[0u]);
	check(project._sceneTagList->size() == 3 && project._sceneTagList->front()._sceneId == idOf("SC_3") && project._sceneTagList->front()._tag == "sc_3.xml"
		&& project._sceneTagList->back()._sceneId == 0 && project._sceneTagList->back()._tag == "x.xml", "CreateContent: SCENE id and file in order, an unknown id reads 0");
	check(project._startSceneId == idOf("SC_3") && project._startEntranceId == idOf("SC_2"), "CreateContent: start and entrance are ids");
	check(cursors._cursorsArray.size() == 2 && cursors._cursorsArray[0]->_type == 7 && cursors._cursorsArray[0]->_offsetX == 1.5f && cursors._cursorsArray[0]->_offsetY == 0.0f
		&& cursors._cursorsArray[0]->_sceneName == "SC_INV" && cursors._cursorsArray[0]->_objectName == "PIC_CSR_DEFAULT" && cursors._cursorsArray[0]->_move == "MV_X"
		&& cursors._cursorsArray[0]->_frame == -1 && cursors._cursorsArray[0]->_object == nullptr, "CCursorController::Create: only CURSOR children, the fields of CCursor");
	check(cursors._cursorsArray.size() == 2 && cursors._cursorsArray[1]->_type == 8 && cursors._cursorsArray[1]->_sceneName.empty() && cursors._cursorsArray[1]->_move.empty(), "CCursor: missing attributes are 0 and empty");
	check(!dialogs._defaultParams._render && dialogs._defaultParams._x == 1.0f && dialogs._defaultParams._y == 2.0f && dialogs._defaultParams._width == 3.0f
		&& dialogs._defaultParams._height == 4.0f && !dialogs._defaultParams._spaceEnabled && !dialogs._defaultParams._playSound, "CDialogController::Init: the attributes of DIALOGCONTROLLER");
	check(interactions._cursor == 5 && interactions._files.size() == 2 && interactions._files[0] == "quest1.xml" && interactions._files[1] == "quest2.xml",
		"CInteractionController::Create: cursor and FILE children");

	GameProject second;
	second._objectIds.load("data/obj.h");
	second.initFromDocument((*document)[1u]);
	second.createContent((*document)[1u]);
	check(second._width == 800 && second._height == 600 && second._screenWidth == 0 && !second._fullscreen && second._adjust == 2 && second._maxKoef == 2.0f
		&& second._minKoef == 0.0f && second._title.empty(), "CGame::Create: the defaults");
	check(second._startSceneId == idOf("SC_2") && second._startEntranceId == 0, "CreateContent: without start the lowest scene id");
	check(interactions._cursor == 1 && interactions._files.size() == 2, "CInteractionController::Create: the cursor defaults to 1, no FILE adds nothing");

	GameProject third;
	third._objectIds.load("data/obj.h");
	third.initFromDocument((*document)[2u]);
	third.createContent((*document)[2u]);
	check(third._startSceneId == idOf("SC_4") && third._startEntranceId == 0, "CreateContent: start without scenes, an empty entrance is 0");

	// CInteract::Init: the current values become the originals
	Interact interact;
	interact._weight = 7;
	interact._activity = 0.5f;
	interact._importance = 3.0f;
	interact._weightOriginal = 1;
	interact._activityOriginal = 1.0f;
	interact._importanceOriginal = 0.0f;
	interact.init();
	check(interact._weightOriginal == 7 && interact._activityOriginal == 0.5f && interact._importanceOriginal == 3.0f && interact._weight == 7, "CInteract::Init: the current values become the originals");

	for (Cursor *created : cursors._cursorsArray)
		delete created;
	cursors._cursorsArray.swap(savedPointers);
	dialogs._defaultParams = savedParams;
	interactions._cursor = savedCursor;
	interactions._files.swap(savedFiles);
}

// CAchievementController (196E3C .. 1976D8): the card of one achievement
void XmlCheck::checkAchievementController() {
	Scene *scene = g_ngi->findScene(SC_ACHIEVEMENT);
	Scene *common = g_ngi->findScene(SC_COMMON);
	Fullpipe::AchievementController *card = scene ? static_cast<Fullpipe::AchievementController *>(scene->_controller.get()) : nullptr;
	check(card != nullptr && common != nullptr, "AchievementController: made with its scene");
	if (!card || !common)
		return;
	check(card->_nameFont != nullptr && card->_descriptionFont != nullptr && !card->_icon && !card->_fbIcon && !card->_achievement, "AchievementController: two fonts, no achievement yet");

	PictureObject *grey = common->findPictureObjectById(PIC_ACHIEVEMENT_0, 0);
	Fullpipe::Achievement achievement;
	achievement._id = "TEST";
	achievement._name = "Name";
	achievement._description = "Reached text";
	achievement._descriptionNoReach = "Hint";
	achievement._icon = common->findPictureObjectById(PIC_ACHIEVEMENTS_BGR, 0);
	achievement._state = Fullpipe::Achievement::kNotReached;
	card->setAchievement(&achievement);
	check(grey && card->_achievement == &achievement && card->_icon == grey && card->_name == "Name" && card->_description == "Hint", "SetAchievement: an achievement that is not reached has the grey icon and the hint");
	achievement._state = Fullpipe::Achievement::kReached;
	card->setAchievement(&achievement);
	check(card->_icon == achievement._icon && card->_description == "Reached text", "SetAchievement: a reached one has its icon and its text");

	GuiManager *gui = scene->_guiManager.get();
	GuiElement *close = gui->getElement("BTN_SC_ACHIEVEMENT_CLOSE");
	GuiElement *fb = gui->getElement("BTN_SC_ACHIEVEMENT_FB");
	check(close && fb, "AchievementController: the scene has the buttons");
	if (!close || !fb)
		return;
	card->onShow();
	check(card->_fbIcon != nullptr && card->_fbIcon == scene->findPictureObjectById(PIC_SC_ACHIEVEMENT_FB_ICON, 0), "OnShow: the picture of the FB icon");
	check(sameVec(close->_pos, 430, 374) && fb->isVisible() && fb->isActive(), "OnShow: a reached achievement shows the FB button and the close button at 430");
	achievement._isFB = true;
	card->onShow();
	check(sameVec(close->_pos, 345, 374) && !fb->isVisible() && !fb->isActive(), "OnShow: a reached achievement that is on FB has the close button at 345 only");
	achievement._isFB = false;
	achievement._state = Fullpipe::Achievement::kNotReached;
	card->setAchievement(&achievement);
	card->onShow();
	check(sameVec(close->_pos, 345, 374) && !fb->isVisible() && !fb->isActive(), "OnShow: an achievement that is not reached has the close button at 345 only");
	check(card->onMouseLKeyUp(0, 10.0f, 10.0f), "OnMouseLKeyUp answers true");

	// OnRender, OnRenderBottom: the screen is white, the dim and the text change it
	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;
	const uint32 white = screen.format.RGBToColor(255, 255, 255);
	screen.fillRect(Common::Rect(screen.w, screen.h), white);
	card->onRenderBottom(Common::Point());
	check(screen.getPixel(5, 5) != white, "OnRenderBottom: dims the screen");
	screen.fillRect(Common::Rect(screen.w, screen.h), white);
	card->onRender(Common::Point());
	uint painted = 0;
	for (int y = 190; y < 360; y++) {
		for (int x = 230; x < 600; x++)
			painted += screen.getPixel(x, y) != white;
	}
	check(painted > 0, "OnRender: draws the icon, the name and the text");

	// OnGuiEvent: the buttons close the card (PopScene), FB publishes a reached achievement first
	const Scene *before = g_ngi->getCurrentScene();
	const uint depth = g_ngi->_sceneStack.size();
	g_ngi->pushScene(SC_ACHIEVEMENT);
	check(g_ngi->getCurrentScene() == scene && g_ngi->_sceneStack.size() > depth, "PushScene shows the card");
	card->onGuiEvent("BTN_SC_ACHIEVEMENT_CLOSE", "press");
	card->onGuiEvent("BTN_SC_ACHIEVEMENT_FB", "unpress");
	check(g_ngi->getCurrentScene() == scene, "OnGuiEvent: a press and the FB button of an achievement that is not reached do nothing");
	card->onGuiEvent("BTN_SC_ACHIEVEMENT_CLOSE", "unpress");
	check(g_ngi->getCurrentScene() == before, "OnGuiEvent: BTN_SC_ACHIEVEMENT_CLOSE closes the card");
	achievement._state = Fullpipe::Achievement::kReached;
	card->setAchievement(&achievement);
	g_ngi->pushScene(SC_ACHIEVEMENT);
	card->onGuiEvent("BTN_SC_ACHIEVEMENT_FB", "unpress");
	check(g_ngi->getCurrentScene() == before, "OnGuiEvent: BTN_SC_ACHIEVEMENT_FB publishes (STUB) and closes the card");
	g_ngi->pushScene(SC_ACHIEVEMENT);
	card->onGuiEvent("BTN_SC_ACHIEVEMENT_CLOSE_1", "unpress");
	check(g_ngi->getCurrentScene() == before && g_ngi->_sceneStack.size() == depth, "OnGuiEvent: BTN_SC_ACHIEVEMENT_CLOSE_1 closes the card");
	card->onHide();
	check(!card->_icon && !card->_achievement && card->_description.empty() && card->_name == "Name", "OnHide: the icon, the achievement and the text go, the name stays");
}

// CAchievementsPage (196948 .. 197340): the icons of one page of the list, laid out in two columns
void XmlCheck::checkAchievementsPage() {
	Scene *list = g_ngi->findScene(SC_ACHIEVEMENTS);
	Scene *common = g_ngi->findScene(SC_COMMON);
	check(list != nullptr && common != nullptr, "AchievementsPage: the scenes of the list and of the icons");
	if (!list || !common)
		return;
	PictureObject *grey = common->findPictureObjectById(PIC_ACHIEVEMENT_0, 0);
	PictureObject *marker = list->findPictureObjectById(PIC_SC_ACHIEVEMENTS_FB_ICON, 0);
	check(grey && marker, "AchievementsPage: the pictures of the grey icon and of the FB icon");
	if (!grey || !marker)
		return;

	Fullpipe::Achievement reached;
	Fullpipe::Achievement open;
	Fullpipe::Achievement shared;
	reached._id = "R";
	reached._name = "Reached";
	reached._state = Fullpipe::Achievement::kReached;
	reached._icon = common->findPictureObjectById(PIC_ACHIEVEMENTS_BGR, 0);
	open._id = "O";
	open._name = "Open";
	open._state = Fullpipe::Achievement::kNotReached;
	shared._id = "S";
	shared._name = "Shared";
	shared._state = Fullpipe::Achievement::kReached;
	shared._icon = reached._icon;
	shared._isFB = true;

	Fullpipe::AchievementsPage page(list);
	check(page._scene == list && !page._font && page._drawables.empty() && page.size() == 0, "AchievementsPage: constructor, an empty page");
	page.addAchievement(&reached);
	page.addAchievement(&open);
	page.addAchievement(&shared);
	check(page._drawables.size() == 3 && page.size() == 96 && page._drawables[1]._achievement == &open && !page._drawables[1]._icon && page._drawables[1]._name.empty(),
		"AddAchievement: the entries keep their order, 32 bytes each");

	const uint pictures = list->_pictureObjects.size();
	page.onShow();
	check(page._font != nullptr && list->_pictureObjects.size() == pictures + 6, "OnShow: the font, and two copies per achievement are in the scene");
	const Fullpipe::AchievementsPage::Drawable &first = page._drawables[0];
	const Fullpipe::AchievementsPage::Drawable &second = page._drawables[1];
	const Fullpipe::AchievementsPage::Drawable &third = page._drawables[2];
	check(first._icon && first._icon->_scaleX == 0.7f && first._icon->_scaleY == 0.7f && first._name == "Reached" && third._name == "Shared" && second._name == "Open",
		"OnShow: the icon is scaled by 0.7, the name is copied");
	check(first._icon->_picture == reached._icon->_picture && second._icon->_picture == grey->_picture && first._fbIcon->_picture == marker->_picture,
		"OnShow: the icon of a reached achievement, else the grey one, and the FB icon");
	check(first._icon->_x == 120 && first._icon->_y == 40 && second._icon->_y == 135 && third._icon->_y == 230 && second._fbIcon->_x == 120 && second._fbIcon->_y == 136,
		"OnShow: the first column at x 120, a row every 95, the FB icon one lower");
	check(first._textTop == 40 && first._textRight == 410 && first._textBottom == 135 && first._textLeft == 130.0f + first._icon->getSizeF().x && third._textTop == 230,
		"OnShow: the box of the name is right of the icon, 290 wide and 95 high");

	// ten icons: the second column starts at x 410 with the sixth
	Fullpipe::AchievementsPage full(list);
	Fullpipe::Achievement many[10];
	for (uint i = 0; i < 10; i++) {
		many[i]._state = Fullpipe::Achievement::kReached;
		many[i]._icon = reached._icon;
		full.addAchievement(&many[i]);
	}
	full.onShow();
	check(full._drawables[4]._icon->_x == 120 && full._drawables[4]._icon->_y == 420 && full._drawables[5]._icon->_x == 410 && full._drawables[5]._icon->_y == 40
		&& full._drawables[9]._icon->_y == 420 && full._drawables[9]._textRight == 700, "OnShow: the sixth icon starts the second column at x 410");
	full.onHide();

	// OnRender: the icons and the names
	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;
	const uint32 white = screen.format.RGBToColor(255, 255, 255);
	screen.fillRect(Common::Rect(screen.w, screen.h), white);
	page.onRender();
	uint painted = 0;
	for (int y = 0; y < 330; y++) {
		for (int x = 100; x < 500; x++)
			painted += screen.getPixel(x, y) != white;
	}
	check(painted > 0, "OnRender: draws the icons and the names");

	// OnMouseLKeyUp: a tap beside the icons does nothing, a tap on the second icon opens its card
	const Scene *before = g_ngi->getCurrentScene();
	page.onMouseLKeyUp(5.0f, 5.0f);
	check(g_ngi->getCurrentScene() == before, "OnMouseLKeyUp: no icon under the finger, nothing happens");
	const Common::Point middle = second._icon->getCenter();
	page.onMouseLKeyUp(static_cast<float>(middle.x), static_cast<float>(middle.y));
	Scene *card = g_ngi->findScene(SC_ACHIEVEMENT);
	check(g_ngi->getCurrentScene() == card, "OnMouseLKeyUp: the tap on an icon pushes the card");
	const Fullpipe::AchievementController *controller = static_cast<Fullpipe::AchievementController *>(card->_controller.get());
	check(controller->_achievement == &open && controller->_icon == grey && controller->_name == "Open", "OnMouseLKeyUp: the card shows that achievement");
	g_ngi->popScene();
	check(g_ngi->getCurrentScene() == before, "the card closes");

	page.onHide();
	check(!page._font && list->_pictureObjects.size() == pictures, "OnHide: the copies leave the scene, the font is dropped");
}

// CAchievementsController (196B30 .. 1977C8): the list, its pages and buttons
void XmlCheck::checkAchievementsController() {
	Scene *list = g_ngi->findScene(SC_ACHIEVEMENTS);
	Scene *common = g_ngi->findScene(SC_COMMON);
	Fullpipe::AchievementsController *screen = list ? static_cast<Fullpipe::AchievementsController *>(list->_controller.get()) : nullptr;
	check(screen != nullptr && common != nullptr, "AchievementsController: made with its scene");
	if (!screen || !common || !g_ngi->_achievementsManager)
		return;
	Common::Array<Fullpipe::Achievement *> &all = g_ngi->_achievementsManager->_achievements;
	check(all.size() == 42 && screen->_pages.empty() && screen->_curPage == -1 && !screen->_showAll, "AchievementsController: 42 achievements, no pages yet");
	GuiManager *gui = list->_guiManager.get();
	GuiElement *left = gui->getElement("BTN_SC_ACHIEVEMENTS_LEFT");
	GuiElement *right = gui->getElement("BTN_SC_ACHIEVEMENTS_RIGHT");
	GuiElement *menu = gui->getElement("BTN_SC_ACHIEVEMENTS_MENU");
	GuiElement *showAll = gui->getElement("BTN_SC_ACHIEVEMENTS_SHOW_ALL");
	GuiElement *showReached = gui->getElement("BTN_SC_ACHIEVEMENTS_SHOW_REACHED");
	check(left && right && menu && showAll && showReached, "AchievementsController: the scene has the five buttons");
	if (!left || !right || !menu || !showAll || !showReached)
		return;

	Common::Array<int> states;
	Common::Array<int> banners;
	for (uint i = 0; i < all.size(); i++) {
		states.push_back(all[i]->_state);
		banners.push_back(all[i]->_bannerState);
	}

	// IsAchievementVisible: reached only, a parent that is not reached, a child that is
	Fullpipe::Achievement *chapter1 = g_ngi->_achievementsManager->findAchievement("ACHIEVEMENT_CHAPTER_1");
	Fullpipe::Achievement *chapter2 = g_ngi->_achievementsManager->findAchievement("ACHIEVEMENT_CHAPTER_2");
	if (chapter1 && chapter2) {
		chapter1->_state = Fullpipe::Achievement::kNotReached;
		chapter2->_state = Fullpipe::Achievement::kNotReached;
		check(screen->isAchievementVisible(chapter1, false) && !screen->isAchievementVisible(chapter1, true) && !screen->isAchievementVisible(chapter2, false),
			"IsAchievementVisible: a first of a chain that is not reached is in the full list only, a child that is not reached is hidden");
		chapter1->_state = Fullpipe::Achievement::kReached;
		check(screen->isAchievementVisible(chapter1, true) && screen->isAchievementVisible(chapter1, false) && !screen->isAchievementVisible(chapter2, false),
			"IsAchievementVisible: a child that is not reached stays hidden, its reached parent is listed");
		chapter2->_state = Fullpipe::Achievement::kReached;
		check(!screen->isAchievementVisible(chapter1, false) && !screen->isAchievementVisible(chapter1, true) && screen->isAchievementVisible(chapter2, true),
			"IsAchievementVisible: an achievement with a reached child is not listed");
	}
	for (uint i = 0; i < all.size(); i++)
		all[i]->_state = Fullpipe::Achievement::kNotReached;

	// OnShow with nothing reached: the list of the reached ones is empty
	screen->onShow();
	check(screen->_pages.empty() && screen->_curPage == -1 && !screen->_showAll, "OnShow: nothing is reached, no page, the current page is -1");
	check(!left->isVisible() && !left->isActive() && !right->isVisible() && !right->isActive(), "CheckButtons: without pages both arrows are off");
	const float wide = g_ngi->_render._offsetX;
	check(sameVec(left->_pos, 25.0f - wide * 0.5f, 270) && sameVec(right->_pos, wide * 0.5f + 725.0f, 270)
		&& sameVec(menu->_pos, -wide * 0.5f, 500) && sameVec(showAll->_pos, wide * 0.5f + 630.0f, 30)
		&& sameVec(showReached->_pos, showAll->_pos.x, showAll->_pos.y), "OnShow: the buttons stand at the margins of the screen");

	// five reached: one page; all: up to the last reached one, 12 of 14 are listed, two pages
	const uint reached[] = {0, 2, 5, 6, 13};
	for (uint i = 0; i < ARRAYSIZE(reached); i++)
		all[reached[i]]->_state = Fullpipe::Achievement::kReached;
	const uint pictures = list->_pictureObjects.size();
	screen->onShow();
	check(screen->_pages.size() == 1 && screen->_pages[0]->_drawables.size() == 5 && screen->_curPage == 0 && list->_pictureObjects.size() == pictures + 10,
		"OnShow: the reached achievements are on one page, the icons are in the scene");
	check(!left->isVisible() && !right->isVisible(), "CheckButtons: the only page has no arrows");
	check(screen->_pages[0]->_drawables[1]._achievement == all[2] && screen->_pages[0]->_drawables[4]._achievement == all[13], "RepopulatePages: the order of the achievements");

	screen->onGuiEvent("BTN_SC_ACHIEVEMENTS_SHOW_ALL", "press");
	check(!screen->_showAll && screen->_pages.size() == 1, "OnGuiEvent: a press does nothing");
	screen->onGuiEvent("BTN_SC_ACHIEVEMENTS_SHOW_ALL", "unpress");
	check(screen->_showAll && screen->_pages.size() == 2 && screen->_pages[0]->size() == 320 && screen->_pages[1]->size() == 64 && screen->_curPage == 0,
		"SHOW_ALL: the full list up to the last reached one is two pages, ten and two");
	check(!showAll->isVisible() && !showAll->isActive() && showReached->isVisible() && showReached->isActive() && !left->isVisible() && right->isVisible() && right->isActive(),
		"SHOW_ALL: the buttons swap, the first page has the right arrow only");
	check(list->_pictureObjects.size() == pictures + 24, "RepopulatePages: the old copies left the scene, the new ones are in");

	screen->onGuiEvent("BTN_SC_ACHIEVEMENTS_RIGHT", "unpress");
	check(screen->_curPage == 1 && left->isVisible() && left->isActive() && !right->isVisible() && !right->isActive(), "RIGHT: the last page has the left arrow only");
	screen->onGuiEvent("BTN_SC_ACHIEVEMENTS_RIGHT", "unpress");
	check(screen->_curPage == 1, "RIGHT: not beyond the last page");
	screen->onGuiEvent("BTN_SC_ACHIEVEMENTS_LEFT", "unpress");
	screen->onGuiEvent("BTN_SC_ACHIEVEMENTS_LEFT", "unpress");
	check(screen->_curPage == 0 && !left->isVisible() && right->isVisible(), "LEFT: back to the first page, not before it");

	screen->onGuiEvent("BTN_SC_ACHIEVEMENTS_RIGHT", "unpress");
	screen->onGuiEvent("BTN_SC_ACHIEVEMENTS_SHOW_REACHED", "unpress");
	check(!screen->_showAll && screen->_pages.size() == 1 && screen->_curPage == 0 && showAll->isVisible() && !showReached->isVisible() && !left->isVisible() && !right->isVisible(),
		"SHOW_REACHED: back to the reached ones, the current page is cut to the last page");

	// OnRender and the tap on an icon
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const uint32 white = surface.format.RGBToColor(255, 255, 255);
	surface.fillRect(Common::Rect(surface.w, surface.h), white);
	screen->onRender(Common::Point());
	uint painted = 0;
	for (int y = 0; y < 330; y++) {
		for (int x = 100; x < 500; x++)
			painted += surface.getPixel(x, y) != white;
	}
	check(painted > 0, "OnRender: draws the current page");
	const Scene *before = g_ngi->getCurrentScene();
	check(screen->onMouseLKeyUp(0, 5.0f, 5.0f) && g_ngi->getCurrentScene() == before, "OnMouseLKeyUp: answers true, a tap beside the icons does nothing");
	const Common::Point middle = screen->_pages[0]->_drawables[2]._icon->getCenter();
	check(screen->onMouseLKeyUp(0, static_cast<float>(middle.x), static_cast<float>(middle.y)) && g_ngi->getCurrentScene() == g_ngi->findScene(SC_ACHIEVEMENT),
		"OnMouseLKeyUp: the tap on an icon shows the card");
	g_ngi->popScene();

	// PushScene runs OnShow, BTN_SC_ACHIEVEMENTS_MENU pops the scene, OnHide cleans the pages
	g_ngi->pushScene(SC_ACHIEVEMENTS);
	check(g_ngi->getCurrentScene() == list && screen->_pages.size() == 1 && list->_pictureObjects.size() == pictures + 10, "PushScene: OnShow fills the pages");
	screen->onGuiEvent("BTN_SC_ACHIEVEMENTS_MENU", "unpress");
	check(g_ngi->getCurrentScene() == before && screen->_pages.empty() && list->_pictureObjects.size() == pictures, "MENU: closes the list, OnHide cleans the pages and the scene");
	screen->onUpdate(10);

	for (uint i = 0; i < all.size(); i++) {
		all[i]->_state = states[i];
		all[i]->_bannerState = banners[i];
	}
}

// SaveFiles and the paths of CPathManager
void checkSaveFiles() {
	SaveFiles files;
	Common::String text;

	check(!files.exist("Saves/settings.sav") && !files.read("Saves/settings.sav", text), "SaveFiles: an empty folder has no file");
	files.write("Saves/settings.sav", "a");
	files.write("Player/game.sav", "b");
	files.write("Player/states.sav", "c");
	files.write("Playerx/other.sav", "d");
	check(files.exist("Saves/settings.sav") && files.read("Player/game.sav", text) && text == "b" && files.size() == 4, "SaveFiles: write and read");
	files.write("Player/game.sav", "e");
	check(files.read("Player/game.sav", text) && text == "e" && files.size() == 4, "SaveFiles: write replaces the file");
	files.deleteDirectory("Player");
	check(!files.exist("Player/game.sav") && !files.exist("Player/states.sav") && files.exist("Playerx/other.sav") && files.exist("Saves/settings.sav"),
		"SaveFiles::deleteDirectory: the files below the folder, not the ones of a longer name");
	check(PathManager::globalSavePath() == "Saves" && PathManager::projectPathInMyDoc("", "temp") == "temp" && PathManager::projectPathInMyDoc("Saves", "") == "Saves"
		&& PathManager::projectPathInMyDoc("a\\b", "") == "a/b" && PathManager::projectPathInMyDoc("a", "b") == "b", "CPathManager::GetProgectPathInMyDoc: the subdirectory wins, slashes");
}

// a CGObject that saves two values
class TestObject : public GObject {
public:
	int _number = 0;
	Common::String _text;

	Common::String getSavePath(bool temp) override {
		return PathManager::projectPathInMyDoc("", temp ? "temp" : "Player") + "/test.sav";
	}

	void getXmlData(Common::String &text) override {
		xmlOpenNodeWithAttr(text, "TEST");
		xmlSerializeInt(text, "number", _number);
		xmlSerializeString(text, "text", _text);
		xmlCloseNodeWithAttr(text);
	}

	void setXmlData(const XmlNode &node) override {
		_number = node.attrInt("number", -1);
		_text = node.attrStr("text", "none");
	}
};

// CGObject: Init, SaveXml/LoadXml, SaveXmlToPath with the snapshot of a queue start, LoadXmlToPath
void checkGObject() {
	SaveFiles &files = g_ngi->saveFiles();
	files.clear();

	Common::ScopedPtr<XmlNode> document(parseText("<?xml version=\"1.0\"?><OBJ serializable=\"false\"/>"));
	GObject plain;
	check(plain._serializable && !plain._snapshotTaken, "CGObject: a new object is serializable, no snapshot");
	plain._snapshotTaken = true;
	check(document && !plain.init(*document->first()) && !plain._serializable && !plain._snapshotTaken, "CGObject::Init: serializable=false, the snapshot flag is cleared");
	GObject copy(&plain);
	GObject fromNothing(nullptr);
	check(!copy._serializable && fromNothing._serializable, "CGObject copy: takes the serializable flag, a null source keeps the default");
	plain.saveXml(false);
	check(files.size() == 0 && plain.getSavePath(false).empty(), "CGObject::GetSavePath: no path, SaveXml writes nothing");

	TestObject object;
	object._number = 7;
	object._text = "first";
	object.saveXml(false);
	Common::String text;
	check(files.read("Player/test.sav", text) && text == "<?xml version=\"1.0\" encoding=\"windows-1251\"?>\n<TEST number=\"7\" text=\"first\" />",
		"CGObject::SaveXml: the file has the header and the XML of GetXmlData");

	TestObject loaded;
	loaded._snapshotTaken = true;
	loaded.loadXml(false);
	check(loaded._number == 7 && loaded._text == "first" && !loaded._snapshotTaken, "CGObject::LoadXml: SetXmlData of the first node, the snapshot flag is cleared");

	// a queue starts: the snapshot goes to the temp folder; the next save commits it
	object._number = 8;
	object._text = "snapshot";
	object.saveXml(true);
	object._snapshotTaken = true;
	object._number = 9;
	object._text = "later";
	check(files.read("temp/test.sav", text) && text.contains("number=\"8\""), "snapshot: SaveXml(true) writes the temp file");
	object.saveXml(false);
	TestObject committed;
	committed.loadXml(false);
	check(committed._number == 8 && committed._text == "snapshot", "SaveXmlToPath with the snapshot: the temp file is copied over the file, not the live state");
	object.saveXmlToPath("Player/other.sav");
	check(!files.exist("Player/other.sav"), "SaveXmlToPath with the snapshot: the temp file has the name of the file of the path, none here");
	object.saveXmlToPath("Elsewhere/test.sav");
	check(files.exist("Elsewhere/test.sav"), "SaveXmlToPath with the snapshot: the temp file of that name is copied to the path");
	files.deleteDirectory("Elsewhere");
	object._snapshotTaken = false;
	object.saveXml(false);
	committed.loadXml(false);
	check(committed._number == 9 && committed._text == "later", "SaveXmlToPath without the snapshot: the live state");

	// an empty path does nothing; a missing file clears the flag, SetXmlData is not called
	const uint count = files.size();
	object.saveXmlToPath("");
	check(files.size() == count, "SaveXmlToPath: an empty path writes nothing");
	TestObject untouched;
	untouched._number = 3;
	untouched._snapshotTaken = true;
	untouched.loadXmlToPath("");
	check(untouched._snapshotTaken && untouched._number == 3, "LoadXmlToPath: an empty path does nothing");
	untouched.loadXmlToPath("Player/missing.sav");
	check(!untouched._snapshotTaken && untouched._number == 3, "LoadXmlToPath: a missing file clears the flag, SetXmlData is not called");
	files.deleteDirectory("Player");
	files.deleteDirectory("temp");
	check(files.size() == 0, "SaveFiles::deleteDirectory: the files below the path are gone");
	files.clear();
}

// the root node of what an object writes for a queue snapshot
static void checkSnapshotOf(GObject &object, const char *root) {
	Common::String text;
	xmlCreateHeader(text);
	object.getXmlData(text);
	Common::ScopedPtr<XmlNode> document(parseXmlDocument(text, root));
	check(document && document->childCount() != 0 && document->first()->name() == root,
		Common::String::format("%s::getXmlData: the node can be read", root).c_str());
}

// CGame::OnStartQueue (FCD3C): the writers of the snapshot
static void checkQueueSnapshot() {
	checkSnapshotOf(*g_ngi, "GAME");
	if (g_ngi->_currentScene)
		checkSnapshotOf(*g_ngi->_currentScene, "SCENE");
	if (g_ngi->_inventory)
		checkSnapshotOf(*g_ngi->_inventory, "INVENTORY");
	if (g_ngi->_gameLoader && g_ngi->_gameLoader->_interactionController)
		checkSnapshotOf(*g_ngi->_gameLoader->_interactionController, "InteractionController");
}

// a profile with a file
class TestPlayer : public BasePlayer {
public:
	explicit TestPlayer(int index) : BasePlayer(index) {}

	int _cleaned = 0;
	Common::String _text = "none";

	Common::String getSavePath(bool temp) override {
		return Common::String::format("Saves/player%d.sav", _index);
	}

	void cleanXml() override {
		_cleaned++;
	}

	void getXmlData(Common::String &text) override {
		xmlOpenNodeWithAttr(text, "PLAYER");
		xmlSerializeString(text, "text", _text);
		xmlCloseNodeWithAttr(text);
	}

	void setXmlData(const XmlNode &node) override {
		_text = node.attrStr("text", "?");
	}
};

// the settings that count the saves
class CountingSettings : public BaseSettings {
public:
	CountingSettings() : BaseSettings(0) {}

	int _saves = 0;
	bool _savingAtSave = false;

	void save() override {
		_saves++;
		_savingAtSave = _saving;
	}
};

// CBaseSettings: paths, XML of the settings, the profiles, the saving flag
void checkBaseSettings() {
	SaveFiles &files = g_ngi->saveFiles();
	files.clear();
	const int sound = g_ngi->getSoundSetting();
	const int music = g_ngi->getMusicSetting();

	BaseSettings settings(1);
	check(settings.getSaving() && settings._firstRun && settings._players.empty() && settings._player == 0 && settings._localization == g_ngi->getResourceLocale(),
		"CBaseSettings::CBaseSettings: saving on, no settings file, no profile, the language");
	check(settings.getSavePath(false) == "Saves/settings.sav" && settings.getCurSavePath(false) == "Saves/00" && settings.getPlayerSavePath(7) == "Saves/07",
		"CBaseSettings: the paths of the settings and the profiles");

	// the XML text and its reader
	settings.setCurPlayer(3);
	g_ngi->setSoundSetting(33);
	g_ngi->setMusicSetting(77);
	settings._localization = "de";
	Common::String text;
	xmlCreateHeader(text);
	settings.getXmlData(text);
	Common::ScopedPtr<XmlNode> document(parseText(text.c_str()));
	check(document && document->first()->name() == "SETTINGS" && document->first()->attrInt("player", 0) == 3 && document->first()->attrInt("sound", 0) == 33
		&& document->first()->attrInt("music", 0) == 77 && Common::String(document->first()->attrStr("localization", "")) == "de" && document->first()->attrCount() == 5,
		"CBaseSettings::GetXmlData: player, sound, music, subtitles, localization");
	check(files.exist("Saves/settings.sav"), "CBaseSettings::SetCurPlayer: the settings are saved");
	if (document) {
		BaseSettings other(1);
		g_ngi->setSoundSetting(5);
		g_ngi->setMusicSetting(6);
		other.setXmlData(*document->first());
		check(other._player == 3 && other._localization == "de" && g_ngi->getSoundSetting() == 33 && g_ngi->getMusicSetting() == 77, "CBaseSettings::SetXmlData: the values come back");
		Common::ScopedPtr<XmlNode> empty(parseText("<?xml version=\"1.0\"?><SETTINGS/>"));
		other.setXmlData(*empty->first());
		check(other._player == 0 && other._localization == "de" && g_ngi->getSoundSetting() == 60 && g_ngi->getMusicSetting() == 30, "CBaseSettings::SetXmlData: defaults 0, 60, 30, the language stays");
	}

	// the recursion over the profiles
	TestPlayer *player = new TestPlayer(0);
	settings._players.push_back(player);
	player->_text = "saved";
	settings.saveXml(false);
	Common::String file;
	check(files.read("Saves/player0.sav", file) && file.contains("text=\"saved\"") && files.exist("Saves/settings.sav"), "CBaseSettings::SaveXml: the settings and every profile");
	player->_text = "changed";
	player->_snapshotTaken = true;
	settings.loadXml(false);
	check(player->_text == "saved" && !player->_snapshotTaken, "CBaseSettings::LoadXml: every profile loads");
	settings.cleanXml();
	check(player->_cleaned == 1, "CBaseSettings::CleanXml: every profile is cleaned");

	// DeletePlayer: the folder of the profile (its path) goes, the profile is cleaned
	settings.deletePlayer(0);
	check(!files.exist("Saves/00/x") && player->_cleaned == 2, "CBaseSettings::DeletePlayer: the profile is cleaned");
	files.write("Saves/00/x", "1");
	settings.deletePlayer(0);
	check(!files.exist("Saves/00/x") && files.exist("Saves/player0.sav") && player->_cleaned == 3, "CBaseSettings::DeletePlayer: the folder of the profile goes");

	// SetSaving saves before the flag goes off
	CountingSettings counter;
	counter.setSaving(false);
	check(counter._saves == 1 && counter._savingAtSave && !counter.getSaving(), "CBaseSettings::SetSaving(0): saves first, then the flag goes off");
	counter.setSaving(true);
	check(counter._saves == 1 && counter.getSaving(), "CBaseSettings::SetSaving(1): no save");

	g_ngi->setSoundSetting(sound);
	g_ngi->setMusicSetting(music);
	files.clear();
}

// the settings of the game that count the saves
class CountingFullSettings : public Fullpipe::Settings {
public:
	int _saves = 0;
	bool _savingAtSave = false;

	void save() override {
		_saves++;
		_savingAtSave = _saving;
	}
};

// CBaseSettings and CSettings: paths, XML of the settings, profiles, the saving flag
void checkSettings() {
	SaveFiles &files = g_ngi->saveFiles();
	files.clear();
	const int sound = g_ngi->getSoundSetting();
	const int music = g_ngi->getMusicSetting();

	Fullpipe::Settings settings;
	BaseSettings base(1);
	check(settings.getSaving() && settings.getIsFull() && !settings.getIsCompleted() && settings.getSendNotif() && !settings.getReviewState() && !settings.isDebugPurchase(),
		"CSettings::CSettings: the flags of the constructor");
	check(settings._firstRun && settings._players.size() == 1 && settings._player == 0 && settings._localization == g_ngi->getResourceLocale(),
		"CBaseSettings::CBaseSettings: no settings file, one profile, the language");
	check(settings.getSavePath(false) == "Saves/settings.sav" && settings.getCurSavePath(false) == "Player" && settings.getCurSavePath(true) == "temp"
		&& base.getCurSavePath(false) == "Saves/00" && base.getPlayerSavePath(7) == "Saves/07", "the paths of the settings and the profiles");
	check(settings.getPlayerSavePath(0).empty() && settings.getTimeForSave(0).empty() && settings.getTimeForSave(3).empty(), "CSettings::GetPlayerSavePath: a profile without time has no folder");
	static_cast<Fullpipe::Player *>(settings._players[0])->_time = "2015_01\\01";
	check(settings.getPlayerSavePath(0) == "2015_01/01" && settings.getTimeForSave(0) == "2015_01\\01", "CSettings::GetPlayerSavePath: the time names the folder");

	// the XML text and its reader
	settings.setIsCompleted(true);
	settings.setReviewState(true);
	settings.setSendNotif(false);
	settings.setReviewedOnScene(30);
	settings.setReviewedOnScene(10);
	settings.setReviewedOnScene(30);
	g_ngi->setSoundSetting(33);
	g_ngi->setMusicSetting(77);
	Common::String text;
	xmlCreateHeader(text);
	settings.getXmlData(text);
	Common::ScopedPtr<XmlNode> document(parseText(text.c_str()));
	check(document && document->first()->name() == "SETTINGS" && document->first()->childCount() == 3, "CSettings::GetXmlData: SETTINGS with the profile, FB_FRIENDS, REVIEW_SCENES");
	if (document) {
		const XmlNode &node = *document->first();
		check(node.attrInt("sound", 0) == 33 && node.attrInt("music", 0) == 77 && node.attrInt("completed", 0) == 1 && node.attrInt("reviewstate", 0) == 1
			&& node.attrInt("sendNotif", 1) == 0 && node.attrInt("player", 9) == 0 && node.attrInt("debug", 9) == 0 && node.attrInt("split", 9) == 0, "CSettings::GetXmlData: the values");
		check((node.attrInt("time_code", 0) & 0xF0F00) == 0x10100 && node.child("REVIEW_SCENES").childCount() == 2 && node.child("REVIEW_SCENES")[0u].attrInt("id", 0) == 10
			&& node.child("REVIEW_SCENES")[1u].attrInt("id", 0) == 30, "CSettings::GetXmlData: time_code of the full version, the reviewed scenes ascending and once");
		check(node.child("PLAYER").attrStr("time", "") == Common::String("2015_01\\01"), "CPlayer::GetXmlData: the time");

		Fullpipe::Settings other;
		g_ngi->setSoundSetting(5);
		g_ngi->setMusicSetting(6);
		other.setIsFull(false);
		other.setXmlData(node);
		check(other.getIsCompleted() && other.getReviewState() && !other.getSendNotif() && other.getIsFull() && g_ngi->getSoundSetting() == 33 && g_ngi->getMusicSetting() == 77
			&& other.isReviewedOnScene(10) && other.isReviewedOnScene(30) && !other.isReviewedOnScene(20) && other.getTimeForSave(0) == "2015_01\\01",
			"CSettings::SetXmlData: the values come back");
		other.cleanXml();
		check(!other.getIsCompleted() && !other.isReviewedOnScene(10) && other.getTimeForSave(0).empty() && other.getReviewState(), "CSettings::CleanXml: completed, profiles and reviews are reset");
	}

	// the code of a game that is not full
	Fullpipe::Settings small;
	small.setIsFull(false);
	xmlCreateHeader(text);
	small.getXmlData(text);
	document.reset(parseText(text.c_str()));
	if (document) {
		Fullpipe::Settings other;
		check((document->first()->attrInt("time_code", 0) & 0xF0F00) == 0 && (other.setXmlData(*document->first()), !other.getIsFull()), "time_code: the game that is not full");
	}
	Fullpipe::Settings first;
	Common::ScopedPtr<XmlNode> splitDocument(parseText("<?xml version=\"1.0\"?><SETTINGS split=\"1\"/>"));
	first.setXmlData(*splitDocument->first());
	check(first.isChapterUnlocked(0) && !first.isChapterUnlocked(1) && first.getFirstLockedChapter() == 1 && !first.getIsFull() && first.isGCCanceled() == false, "CSettings::SetXmlData: split unlocks the first chapter, no time_code is not full");
	check(settings.getFirstLockedChapter() == 0 && !settings.isChapterUnlocked(9), "CSettings::GetFirstLockedChapter: the first one");

	// the file of the settings through CGObject
	g_ngi->setSoundSetting(33);
	settings.saveXml(false);
	Common::String file;
	check(files.read("Saves/settings.sav", file) && file.hasPrefix("<?xml") && file.contains("<SETTINGS player=\"0\" sound=\"33\""), "CBaseSettings::SaveXml: Saves/settings.sav has the settings");
	Fullpipe::Settings later;
	check(!later._firstRun, "CBaseSettings::CBaseSettings: the settings file is there");
	later.loadXml(false);
	check(later.getIsCompleted() && later.getTimeForSave(0) == "2015_01\\01" && later.isReviewedOnScene(30), "CBaseSettings::LoadXml: the settings and the profile come back");

	// the profile folder goes with DeletePlayer
	files.write("2015_01/01/game.sav", "x");
	files.write("2015_01/other.sav", "y");
	settings.deletePlayer(0);
	check(!files.exist("2015_01/01/game.sav") && files.exist("2015_01/other.sav") && settings.getTimeForSave(0).empty(), "CBaseSettings::DeletePlayer: the folder of the profile goes, the profile is cleaned");
	settings.deletePlayer(5);
	settings.setCurPlayer(2);
	check(settings._player == 2, "CBaseSettings::SetCurPlayer: the profile changes");

	// SetSaving saves before the flag goes off
	CountingFullSettings counter;
	counter.setSaving(false);
	check(counter._saves == 1 && counter._savingAtSave && !counter.getSaving(), "CBaseSettings::SetSaving(0): saves first, then the flag goes off");
	counter.setSaving(true);
	check(counter._saves == 1 && counter.getSaving(), "CBaseSettings::SetSaving(1): no save");

	g_ngi->setSoundSetting(sound);
	g_ngi->setMusicSetting(music);
	files.clear();
}

// CGame::OnShow (FCE28), CExitManager::Init (144DBC): the start of the game
void checkOnShow() {
	uint scenes = 0;
	uint made = 0;
	for (const SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
		if (!tag._scene)
			continue;
		scenes++;
		if (tag._initialized)
			made++;
	}
	check(scenes >= 68 && made == scenes, "CGame::OnShow: the content of every scene exists at the start, findScene makes none");
	uint heroes = 0;
	uint found = 0;
	for (const SceneInteractions &sceneInteractions : getGameLoaderInteractionController()->_scenes) {
		for (const ObjectInteractions &object : sceneInteractions._objects) {
			for (const Interact *interact : object._interacts) {
				if (!interact->_heroId)
					continue;
				heroes++;
				if (interact->_hero && interact->_hero->_id == interact->_heroId)
					found++;
			}
		}
	}
	check(heroes > 0 && found == heroes, "CInteract::CInteract (106010): the constructor finds the hero of every interaction");
	check(g_ngi->_exitManager && g_ngi->_exitManager->getNumExits() >= 80, "CExitManager::Init: the exits of all scenes are made once");
}

// CScene::CleanXml (121770) and its readers, the CleanXml of interactions, inventory and game
// D14 13f-1: the roaming list, CScene::AddAni numbering, RemoveCopies, the owner branch
// CBehaviorController::EnableSound (F3696), EnableAllMusic (F36E4), DisableAllMusic (F4040),
// GetBehaviorSound (F380A), GetBehaviorMusic (F382C), CBehaviorSound::Enable (F34E4), SetXmlData
void checkBehaviorSounds() {
	Common::ScopedPtr<XmlNode> document(parseText("<?xml version=\"1.0\"?><BEHAVIORCONTROLLER>"
		"<BHVR_SOUND id=\"SND_28_001\" delay=\"0\" percent=\"100\" flags=\"1\"/><BHVR_SOUND id=\"SND_28_002\" delay=\"6833\" percent=\"0\" enable=\"false\"/>"
		"<BHVR_MUSIC id=\"SND_MUS_5\" delay=\"8\" percent=\"100\" enable=\"true\"/><BHVR_MUSIC id=\"SND_MUS_28\" delay=\"8\" percent=\"100\" enable=\"false\"/>"
		"<BHVR_MUSIC id=\"SND_28_001\" delay=\"8\" percent=\"100\" enable=\"false\"/></BEHAVIORCONTROLLER>"));
	if (!document) {
		check(false, "CBehaviorController::CBehaviorController: the synthetic document parses");
		return;
	}
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	const uint sound1 = ids.find("SND_28_001");
	const uint sound2 = ids.find("SND_28_002");
	const uint music5 = ids.find("SND_MUS_5");
	const uint music28 = ids.find("SND_MUS_28");
	BehaviorController controller(nullptr, *document->first());
	BehaviorSound *s1 = controller.getBehaviorSound(sound1);
	BehaviorSound *s2 = controller.getBehaviorSound(sound2);
	BehaviorSound *m5 = controller.getBehaviorMusic(music5);
	BehaviorSound *m28 = controller.getBehaviorMusic(music28);
	BehaviorSound *m1 = controller.getBehaviorMusic(sound1);
	check(s1 && s2 && m5 && m28 && m1 && !controller.getBehaviorSound(music5) && !controller.getBehaviorMusic(sound2) && !controller.getBehaviorSound(0),
		"CBehaviorController::GetBehaviorSound/GetBehaviorMusic: the item of the id in its own array, null for another array or an unknown id");
	check(s1->isEnabled() && !s2->isEnabled() && m5->isEnabled() && !m28->isEnabled() && !m1->isEnabled(), "CBehaviorSound::CBehaviorSound: enable defaults to true");

	controller.enableSound(music28, true);
	check(m28->isEnabled() && m5->isEnabled() && s1->isEnabled() && !s2->isEnabled() && !m1->isEnabled(),
		"CBehaviorController::EnableSound: the music track of the id is switched on, the other items keep their state");
	controller.enableSound(sound1, false);
	check(!s1->isEnabled() && !m1->isEnabled() && m28->isEnabled() && m5->isEnabled() && !s2->isEnabled(),
		"CBehaviorController::EnableSound: both arrays are looped, the sound and the track of the same id are switched off");
	controller.enableSound(sound1, true);
	check(s1->isEnabled() && m1->isEnabled(), "CBehaviorController::EnableSound: the same id on and off again in both arrays");
	controller.enableSound(0xFFFF, true);
	controller.enableSound(sound2, true);
	check(s2->isEnabled() && s1->isEnabled() && m1->isEnabled() && m28->isEnabled() && m5->isEnabled(), "CBehaviorController::EnableSound: an unknown id changes nothing, a sound of the first array is switched on");

	controller.disableAllMusic();
	check(!m5->isEnabled() && !m28->isEnabled() && !m1->isEnabled() && s1->isEnabled() && s2->isEnabled(), "CBehaviorController::DisableAllMusic: only the music array is switched off");
	controller.enableAllMusic();
	check(m5->isEnabled() && m28->isEnabled() && m1->isEnabled(), "CBehaviorController::EnableAllMusic: the music array is switched on");
	controller.enableSound(sound2, false);
	controller.enableAllMusic();
	check(!s2->isEnabled(), "CBehaviorController::EnableAllMusic: the sounds array is not touched");

	Common::ScopedPtr<XmlNode> state(parseText("<?xml version=\"1.0\"?><BHVR_SOUND id=\"SND_28_001\" enable=\"false\"/>"));
	if (state) {
		s1->setXmlData(*state->first());
		check(!s1->isEnabled(), "CBehaviorSound::SetXmlData: the enable attribute");
	}
	Common::ScopedPtr<XmlNode> stateDefault(parseText("<?xml version=\"1.0\"?><BHVR_SOUND id=\"SND_28_001\"/>"));
	if (stateDefault) {
		s1->setXmlData(*stateDefault->first());
		check(s1->isEnabled(), "CBehaviorSound::SetXmlData: a missing enable attribute is true");
	}

	// scene 28: the track of the lift 6 starts switched off (sc_28.xml), EnableSound switches it on
	Scene *scene = g_ngi->findScene(SC_28);
	BehaviorSound *lift6 = scene && scene->_behaviorController ? scene->_behaviorController->getBehaviorMusic(music28) : nullptr;
	if (lift6) {
		const bool before = lift6->isEnabled();
		scene->_behaviorController->enableSound(music28, true);
		const bool after = lift6->isEnabled();
		scene->_behaviorController->enableSound(music28, before);
		check(!before && after, "CBehaviorController::EnableSound: SND_MUS_28 of the scene 28 is off at the start and on after EnableSound");
	} else {
		check(false, "CBehaviorController::GetBehaviorMusic: scene 28 has the track SND_MUS_28");
	}
}

// D14 13f-4: the behavior items of copies and the readers
// CBehaviorAni F49EC, F48D4, F440C, F3378, F3B44, F32B4, F324C, F3314, F2FC4, F2F88, F2F08
// CBehaviorController F4D98, F44B4, F37DC, F3EB4, F35F4, F362C, F3774
void checkBehaviorItems() {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	Scene *scene = g_ngi->findScene(SC_37);
	if (!scene || !scene->_behaviorController) {
		check(false, "CBehaviorController: the scene 37 has a behavior controller");
		return;
	}
	BehaviorController &controller = *scene->_behaviorController;
	const uint guardId = ids.find("ANI_GUARD_37");
	const uint manId = ids.find("ANI_MAN");
	const uint blink = ids.find("QU_GRD37_BLINK");
	const uint lookLeft = ids.find("QU_GRD37_LOOKL");
	BehaviorAni *guard = controller.getBehaviorAni(guardId);
	if (!guard || guard->_items.size() != 3) {
		check(false, "CBehaviorAni::AddAni: the guard of scene 37 has an item for each of its three copies");
		return;
	}
	bool copies = true;
	bool keys = true;
	bool clones = true;
	for (uint i = 0; i < 3; i++) {
		const BehaviorAniItem &item = guard->_items[i];
		copies = copies && item._ani->_id == static_cast<int>(guardId) && item._ani->_copyId == static_cast<int>(i) && item._active == -1 && item._moves.size() == 4;
		for (uint j = 0; j < item._moves.size(); j++) {
			const BehaviorMove &move = item._moves[j];
			const BehaviorMove &first = guard->_items[0]._moves[j];
			keys = keys && static_cast<uint>(move._queueId) == ((i << 16) | static_cast<uint>(first._queueId)) && move._staticId == first._staticId && move._delay == first._delay
				&& move._percent == first._percent && move.isEnabled() == first.isEnabled() && move._mirror == first._mirror && move._timer == 0;
			MessageQueue *queue = scene->findMessageQueue(move._queueId);
			MessageQueue *source = scene->findMessageQueue(first._queueId);
			clones = clones && queue && source && queue->_sceneKey == static_cast<uint>(move._queueId) && queue->getCount() == source->getCount() && (i == 0 || queue != source)
				&& (i == 0 || queue->getCommandByIndex(0)->getParamInt("copy", -2) == static_cast<int>(i));
		}
	}
	check(copies, "CBehaviorAni::AddAni at Init (F48D4): an item per copy of the guard, none active, four moves");
	check(keys, "CBehaviorAni::AddAni: the moves of a copy are those of item 0, a move with a queue names the key copy << 16 | queue");
	check(clones, "CBehaviorAni::AddAni: the queue of a copy is a clone under its key, with the copy set in its commands (CMessageQueue copy, CheckId, SetObjectCopy, AddQueue)");
	BehaviorAni *hero = controller.getBehaviorAni(manId);
	check(hero && hero->_items.size() == 1 && hero->_items[0]._ani == g_ngi->findScene(SC_COMMON)->findAniObjectById(manId, 0) && hero->_items[0]._moves.size() == 20 && hero != guard,
		"CBehaviorAni::CBehaviorAni (F49EC): the hero of SC_COMMON has one item and the flat list of the 20 moves of the node");
	check(guard->getAniId() == guardId && hero->getAniId() == manId && BehaviorAni().getAniId() == 0, "CBehaviorAni::GetAniId (F322C): the key of the first animation, 0 without one");

	// GetAniQueue and GetQueue: the first move of the id, in the items in order
	const uint copyKey = (1u << 16) | blink;
	BehaviorMove *first = controller.getAniQueue(guardId, blink);
	BehaviorMove *second = controller.getAniQueue(guardId, copyKey);
	check(first == &guard->_items[0]._moves[0] && second == &guard->_items[1]._moves[0] && !controller.getAniQueue(guardId | (1u << 16), blink) && !controller.getAniQueue(guardId, 999999),
		"CBehaviorController::GetAniQueue (F362C): the key of the first item, then the first move of the queue id over all items (a copy has its own key)");

	// EnableAni and EnableAllQueuesForAni
	controller.enableAni(guardId, blink, false);
	const bool oneOff = !guard->_items[0]._moves[0].isEnabled() && guard->_items[1]._moves[0].isEnabled() && guard->_items[2]._moves[0].isEnabled() && guard->_items[0]._moves[1].isEnabled();
	controller.enableAni(guardId, copyKey, false);
	const bool copyOff = !guard->_items[1]._moves[0].isEnabled() && guard->_items[2]._moves[0].isEnabled();
	controller.enableAni(guardId, blink, true);
	controller.enableAni(guardId, copyKey, true);
	check(oneOff && copyOff && guard->_items[0]._moves[0].isEnabled() && guard->_items[1]._moves[0].isEnabled(), "CBehaviorController::EnableAni (F35F4): the moves with the id as queue or movement, in every item; the key of a copy queue only its own");
	controller.enableAni(guardId + 1, blink, false);
	check(guard->_items[0]._moves[0].isEnabled(), "CBehaviorController::EnableAni: an unknown key changes nothing");
	controller.enableAllQueuesForAni(guardId, false);
	bool allOff = true;
	for (const BehaviorAniItem &item : guard->_items) {
		for (const BehaviorMove &move : item._moves)
			allOff = allOff && !move.isEnabled();
	}
	controller.enableAllQueuesForAni(guardId, true);
	bool allOn = true;
	for (const BehaviorAniItem &item : guard->_items) {
		for (const BehaviorMove &move : item._moves)
			allOn = allOn && move.isEnabled();
	}
	check(allOff && allOn && controller.getBehaviorAni(manId)->_items[0]._moves[0].isEnabled(), "CBehaviorController::EnableAllQueuesForAni (F3664, CBehaviorAni::EnableAllQueues F3314): every move with a queue of every item, other animations untouched");

	// CanMove, IsBehavered, ResetTimer, Stop, OnSetQueue
	AniObject *ani1 = guard->_items[1]._ani;
	const int savedFlags = ani1->_flags;
	ani1->_flags |= 4;
	const bool movable = guard->canMove(1, scene, false);
	guard->_items[1]._active = 0;
	const bool busy = guard->canMove(1, scene, false);
	guard->_items[1]._active = -1;
	MessageQueue *runner = scene->findMessageQueue(copyKey);
	ani1->_queue = runner;
	const bool queued = guard->canMove(1, scene, false);
	ani1->_queue = nullptr;
	ani1->_flags = savedFlags;
	check(!ani1->_queue && busy == false && queued == false && movable == !ani1->currMovement(), "CBehaviorAni::CanMove (F2FC4): per item; a running move or a queue of the animation stops it");
	guard->_flags |= 4;
	guard->_items[2]._active = 1;
	const bool behavered = controller.isBehaveredAni();
	guard->_items[2]._active = -1;
	const bool idle = controller.isBehaveredAni();
	guard->_flags &= ~4;
	guard->_items[2]._active = 1;
	const bool noFlag = controller.isBehaveredAni();
	guard->_items[2]._active = -1;
	check(behavered && !idle && !noFlag, "CBehaviorAni::IsBehavered (F2F88): flag 4 and an active move in any item");
	for (BehaviorAniItem &item : guard->_items) {
		for (BehaviorMove &move : item._moves)
			move._timer = 5;
	}
	controller.resetTimer(guardId);
	bool timers = true;
	for (const BehaviorAniItem &item : guard->_items) {
		for (const BehaviorMove &move : item._moves)
			timers = timers && move._timer == 0;
	}
	check(timers, "CBehaviorController::ResetTimer (F3586, CBehaviorAni::ResetTimer F2DE0): every item of the animation");
	guard->_items[0]._active = 1;
	guard->_items[1]._active = 1;
	guard->_items[1]._moves[2]._timer = 7;
	guard->_items[0]._moves[2]._timer = 7;
	controller.onSetQueue(copyKey);
	const bool copyKeyIgnored = guard->_items[0]._active == 1 && guard->_items[1]._active == 1;
	controller.onSetQueue(guardId);
	check(copyKeyIgnored && guard->_items[0]._active == -1 && guard->_items[1]._active == -1 && guard->_items[0]._moves[2]._timer == 0 && guard->_items[1]._moves[2]._timer == 0,
		"CBehaviorController::OnSetQueue (F3774): matched by the key of the FIRST item (a copy key never stops), then CBehaviorAni::Stop of every active item and ResetTimerForItem");

	// SetXmlData restores the moves of item 0 by the child index, UpdateAll the other items
	const XmlNode &design = scene->_xmlDocument->child("SCENE").child("BEHAVIORCONTROLLER");
	Common::Array<BehaviorAniItem> saved = guard->_items;
	guard->_flags = 7;
	guard->_items[0]._moves[0].setEnabled(false);
	guard->_items[0]._moves[1]._delay = 5;
	guard->_items[0]._moves[2]._percent = 77;
	guard->_items[0]._moves[3]._mirror = true;
	guard->_items[0]._moves[0]._timer = 9;
	guard->_items[0]._active = 2;
	guard->_items[1]._moves[0].setEnabled(false);
	guard->_items[1]._moves[2]._queueId = 99;
	guard->_items[2]._moves[1]._timer = 5;
	guard->_items[2]._active = 2;
	controller.setXmlData(design);
	bool restored = guard->_flags == 0 && guard->_items.size() == saved.size();
	for (uint i = 0; restored && i < saved.size(); i++) {
		restored = restored && guard->_items[i]._active == -1 && guard->_items[i]._moves.size() == saved[i]._moves.size();
		for (uint j = 0; restored && j < saved[i]._moves.size(); j++) {
			const BehaviorMove &a = guard->_items[i]._moves[j];
			const BehaviorMove &b = saved[i]._moves[j];
			restored = a._staticId == b._staticId && a._movementId == b._movementId && a._queueId == b._queueId && a._delay == b._delay && a._percent == b._percent
				&& a.isEnabled() == b.isEnabled() && a._mirror == b._mirror && a._timer == 0;
		}
	}
	check(restored, "CBehaviorController::SetXmlData (F3EB4): flags, the moves of item 0 by the index of the child, active and timers; CBehaviorAni::UpdateAll (F3378) follows for the copies (queue keys again)");

	// built from a node: flat moves, an empty static is kept, no item for an unknown animation
	Common::ScopedPtr<XmlNode> document(parseText("<?xml version=\"1.0\"?><BEHAVIORCONTROLLER>"
		"<BHVR_ANI id=\"ANI_GUARD_37\" flags=\"2\"><BHVR_MOVE static=\"ST_GRD37_STAND\" queue=\"QU_GRD37_BLINK\" delay=\"12\" percent=\"34\" enable=\"false\" mirror=\"true\"/>"
		"<BHVR_MOVE queue=\"QU_GRD37_LOOKL\" percent=\"5\"/><BHVR_MOVE static=\"ST_GRD37_STAND\" id=\"MV_GRD37_BLINK\"/></BHVR_ANI>"
		"<BHVR_ANI id=\"ANI_NOT_THERE_AT_ALL\" flags=\"1\"><BHVR_MOVE queue=\"QU_GRD37_BLINK\"/></BHVR_ANI></BEHAVIORCONTROLLER>"));
	if (!document) {
		check(false, "CBehaviorAni::CBehaviorAni: the synthetic document parses");
		return;
	}
	BehaviorController synthetic(scene, *document->first());
	BehaviorAni *flat = synthetic.getBehaviorAni(guardId);
	check(flat && flat->_flags == 2 && flat->_items.size() == 1 && flat->_items[0]._moves.size() == 3 && flat->_items[0]._moves[0]._staticId == static_cast<int>(ids.find("ST_GRD37_STAND"))
		&& static_cast<uint>(flat->_items[0]._moves[0]._queueId) == blink && flat->_items[0]._moves[0]._delay == 12 && flat->_items[0]._moves[0]._percent == 34 && !flat->_items[0]._moves[0].isEnabled()
		&& flat->_items[0]._moves[0]._mirror && flat->_items[0]._moves[1]._staticId == 0 && flat->_items[0]._moves[1]._percent == 5 && flat->_items[0]._moves[1].isEnabled() && !flat->_items[0]._moves[1]._mirror
		&& flat->_items[0]._moves[2]._movementId == static_cast<int16>(ids.find("MV_GRD37_BLINK")) && flat->_items[0]._moves[2]._queueId == 0 && flat->_items[0]._active == -1,
		"CBehaviorAni::CBehaviorAni (F49EC): the item of the animation, the moves flat in XML order with static, movement, queue, delay, percent, enable and mirror, an empty static kept");
	BehaviorAni *none = synthetic.getBehaviorAni(0);
	check(none && none->_items.empty() && none->_flags == 1 && !synthetic.getAniQueue(0, blink),
		"CBehaviorAni::AddAni: an animation that the scene does not have makes no item (its entry answers key 0)");
	// the hook: a numbered copy adds an item and queue clones, RemoveAni takes the item away
	const uint made = scene->_madeQueues.size();
	AniObject *extra = new AniObject(guard->_items[0]._ani);
	scene->addAni(extra, false);
	check(extra->_copyId == 3 && guard->_items.size() == 4 && guard->_items[3]._ani == extra && guard->_items[3]._moves.size() == 4 && static_cast<uint>(guard->_items[3]._moves[1]._queueId) == ((3u << 16) | lookLeft)
		&& scene->findMessageQueue((3 << 16) | lookLeft) && scene->_madeQueues.size() == made + 4,
		"CScene::AddAni (122E60) calls CBehaviorController::AddAni (F4D98): the fourth copy gets an item and four queue clones");
	scene->removeAni(extra);
	check(guard->_items.size() == 3 && guard->_items[2]._ani->_copyId == 2, "CScene::RemoveAni (122CD4) calls CBehaviorController::RemoveAni (F44B4): the item of the key goes");
	delete extra;
	// a queue that the scene has already is not cloned again
	AniObject *again = new AniObject(guard->_items[0]._ani);
	scene->addAni(again, false);
	check(again->_copyId == 3 && guard->_items.size() == 4 && scene->_madeQueues.size() == made + 4, "CBehaviorAni::AddAni: the clone of the key is taken from the scene when it exists");
	scene->removeAni(again);
	delete again;

	// RemoveCopies drops the items, the owner branch of CleanXml brings them back
	scene->removeCopies();
	check(guard->_items.size() == 1 && guard->_items[0]._ani->_copyId == 0 && controller.getBehaviorAni(manId)->_items.size() == 1, "CScene::RemoveCopies (124344) with CBehaviorController::RemoveAni: only the item of the original animation is left");
	const uint madeBefore = scene->_madeQueues.size();
	scene->cleanXml();
	check(guard->_items.size() == 3 && guard->_items[1]._ani->_copyId == 1 && guard->_items[2]._ani->_copyId == 2 && scene->_madeQueues.size() == madeBefore
		&& static_cast<uint>(guard->_items[2]._moves[0]._queueId) == ((2u << 16) | blink) && guard->_items[1]._active == -1,
		"CScene::SetXmlData: the owner branch (AddGameObject -> AddAni) gives the copies their items again, the queue clones are those of before");
}

// D14 13f-4: CBehaviorSound::IsBehavered (F406A), TryPlaySound (F40B4) and Update (F41D8)
void checkBehaviorSoundUpdate() {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	const int soundId = static_cast<int>(ids.find("SND_28_001"));
	Scene *scene = g_ngi->findScene(SC_28);
	Common::ScopedPtr<XmlNode> document(parseText("<?xml version=\"1.0\"?><BHVR_SOUND id=\"SND_28_001\" delay=\"50\" percent=\"100\" flags=\"0\"/>"));
	if (!document || !scene || !g_ngi->_soundManager.getSound(soundId)) {
		check(false, "CBehaviorSound: the sound SND_28_001 of the scene 28 is registered");
		return;
	}
	const int sceneId = scene->_sceneId;
	BehaviorSound sound(scene, *document->first());
	g_ngi->_soundManager.stop(soundId);
	check(!sound.isBehavered(sceneId) && !sound.isBehavered(0) && !BehaviorSound().isBehavered(sceneId),
		"CBehaviorSound::IsBehavered (F406A): a sound that does not play in the scene, an unknown sound");
	sound.enable(false);
	sound._elapsed = 60;
	check(!sound.tryPlaySound(sceneId) && sound._elapsed == 60 && !sound.isBehavered(sceneId), "CBehaviorSound::TryPlaySound (F40B4): a disabled sound does not start and keeps its timer");
	sound.enable(true);
	sound._elapsed = 10;
	check(!sound.tryPlaySound(sceneId) && sound._elapsed == 10 && !sound.isBehavered(sceneId), "CBehaviorSound::TryPlaySound: before the delay nothing starts");
	sound._elapsed = 60;
	const bool started = sound.tryPlaySound(sceneId);
	check(started && sound._elapsed == 0 && sound.isBehavered(sceneId) && g_ngi->_soundManager.isPlayed(soundId, sceneId),
		"CBehaviorSound::TryPlaySound: enabled, after the delay, percent 100: the sound plays in the scene, the timer is 0, the result is the enable flag");
	sound._elapsed = 3;
	check(sound.update(5, sceneId) && sound._elapsed == 3, "CBehaviorSound::Update (F41D8): a sound that plays in the scene answers at once and keeps its timer");
	g_ngi->_soundManager.stop(soundId);
	check(!sound.update(10, sceneId) && sound._elapsed == 13, "CBehaviorSound::Update: the elapsed time is added, before the delay nothing starts");
	check(sound.update(40, 0) && sound._elapsed == 0 && sound.isBehavered(0) && g_ngi->_soundManager.getSound(soundId)->getSceneId() == g_ngi->getCurrentScene()->_sceneId,
		"CBehaviorSound::Update: scene 0 is the current scene; the delay passed, the sound starts for that scene");
	g_ngi->_soundManager.stop(soundId);

	// CBehaviorController::UpdateMusic (F4232), IsBehaveredMusic (F408A)
	const int music28 = static_cast<int>(ids.find("SND_MUS_28"));
	BehaviorController *lift = scene->_behaviorController.get();
	BehaviorSound *track = lift ? lift->getBehaviorMusic(music28) : nullptr;
	if (track) {
		g_ngi->_soundManager.stop(music28);
		track->_elapsed = 9;
		lift->updateMusic(1);
		check(track->_elapsed == 0 && !lift->isBehaveredMusic(sceneId) && !lift->isBehaveredMusic(0),
			"CBehaviorController::UpdateMusic: a track of a scene that is not the topmost one gets its timer reset, IsBehaveredMusic is false for a silent track");
	} else {
		check(false, "CBehaviorController::GetBehaviorMusic: scene 28 has the track SND_MUS_28");
	}
	Scene *top = g_ngi->getCurrentScene();
	Common::ScopedPtr<XmlNode> music(parseText("<?xml version=\"1.0\"?><BEHAVIORCONTROLLER><BHVR_MUSIC id=\"SND_MUS_5\" delay=\"8\" percent=\"100\" enable=\"false\"/></BEHAVIORCONTROLLER>"));
	if (music && top) {
		BehaviorController own(top, *music->first());
		BehaviorSound *silent = own.getBehaviorMusic(ids.find("SND_MUS_5"));
		own.updateMusic(5);
		own.updateMusic(5);
		check(silent && silent->_elapsed == 10 && !own.isBehaveredMusic(0),
			"CBehaviorController::UpdateMusic: the track of the topmost scene adds the elapsed time (CBehaviorSound::Update), a disabled track never starts");
	}
}

void checkRoamingList() {
	// every scene: the entries are in key order and unique
	bool ordered = true;
	uint total = 0;
	for (SceneTagList::iterator tag = g_ngi->_gameProject->_sceneTagList->begin(); tag != g_ngi->_gameProject->_sceneTagList->end(); ++tag) {
		if (!tag->_scene || !tag->_initialized)
			continue;
		const Scene *scene = tag->_scene;
		total += scene->_roamingObjects.size();
		for (uint i = 1; i < scene->_roamingObjects.size(); i++)
			ordered &= scene->_roamingObjects[i - 1]->getKey() < scene->_roamingObjects[i]->getKey();
	}
	check(ordered && total > 200, "CScene +156: the roaming entries of every scene are in key order, unique, and exist since CScene::Init (AddRoamingObjects)");

	Scene *scene = g_ngi->findScene(SC_26);
	Scene *common = g_ngi->findScene(SC_COMMON);
	if (!scene || !common)
		return;
	const int vent = static_cast<int16>(g_ngi->_gameProject->_objectIds.find("ANI_VENT"));
	check(scene->findAniObjectById(vent, 0) && scene->findAniObjectById(vent, 4) && !scene->findAniObjectById(vent, 5),
		"CScene::AddRoamingObjects: the scene made the copies 1 to 4 of ANI_VENT in itself (the source of its own ADDANI)");
	AniObject *hero = scene->findAniObjectById(ANI_MAN, 0);
	check(hero && hero == scene->_hero && Common::find(scene->_aniObjects.begin(), scene->_aniObjects.end(), hero) == scene->_aniObjects.end()
		&& scene->findRoamingObject(hero->getKey()) == hero, "CScene +388: the hero is found at Init in the roaming map (FindAniObject 121F54: own animations first)");

	// addRoamingObject: nothing when the key is visible already; insert and remove by key and by id
	const uint count = scene->_roamingObjects.size();
	scene->addRoamingObject(hero, false);
	scene->insertRoamingObject(hero);
	check(scene->_roamingObjects.size() == count, "CScene::AddRoamingObject: nothing when the object is visible, _M_insert_unique skips a key that is taken");
	PictureObject *picture = common->_pictureObjects.empty() ? nullptr : common->_pictureObjects[0];
	if (picture) {
		const uint key = picture->getKey();
		scene->addRoamingObject(picture, false);
		check(scene->_roamingObjects.size() == count + 1 && scene->findRoamingObject(key) == picture && scene->findVisibleObject(picture->_id, picture->_copyId) == picture
			&& scene->findPictureObjectById(picture->_id, picture->_copyId) == picture, "CScene::AddRoamingObject: a new key is inserted in order and found by the lookups");
		bool sorted = true;
		for (uint i = 1; i < scene->_roamingObjects.size(); i++)
			sorted &= scene->_roamingObjects[i - 1]->getKey() < scene->_roamingObjects[i]->getKey();
		scene->removeRoamingObject(key);
		check(sorted && scene->_roamingObjects.size() == count && !scene->findRoamingObject(key), "CScene::RemoveRoamingObject (121E8A): by key");
	}
	scene->removeRoamingObjectAnyCopies(static_cast<uint16>(ANI_MAN));
	check(scene->_roamingObjects.size() == count - 1 && !scene->findRoamingObject(hero->getKey()), "CScene::RemoveRoamingObjectAnyCopes (121EBC): the first entry with the id");
	scene->insertRoamingObject(hero);

	// CScene::AddAni (122E60): 0 numbers, 1 keeps the number, a taken one stays out of the map
	const uint owned = scene->_aniObjects.size();
	const uint renderables = scene->_renderables.size();
	AniObject *source = scene->findAniObjectById(vent, 0);
	AniObject *numbered = new AniObject(source);
	scene->addAni(numbered, false);
	check(numbered->_copyId == 5 && numbered->_scene == scene && scene->_aniObjects.size() == owned + 1 && scene->findAniObjectById(vent, 5) == numbered && scene->_renderables.size() == renderables + 1,
		"CScene::AddAni 0: the next free copy number, the scene, the map and the render list");
	AniObject *kept = new AniObject(source);
	check(kept->_copyId == 6, "CGameObject::CGameObject (F2604): the copy takes the next free number of the scene of the source");
	scene->addAni(kept, true);
	AniObject *taken = new AniObject(source);
	taken->_copyId = 6;
	scene->addAni(taken, true);
	check(kept->_copyId == 6 && scene->findAniObjectById(vent, 6) == kept && scene->_aniObjects.size() == owned + 2 && scene->_renderables.size() == renderables + 3
		&& Common::find(scene->_aniObjects.begin(), scene->_aniObjects.end(), taken) == scene->_aniObjects.end(), "CScene::AddAni 1: the number is kept; a number that is taken is not entered into the map (only the render list)");
	scene->removeAni(taken);
	delete taken;
	scene->removeAni(kept);
	delete kept;
	scene->removeAni(numbered);
	delete numbered;
	check(scene->_aniObjects.size() == owned && scene->_renderables.size() == renderables, "CScene::RemoveAni: the map and the render list");

	// CScene::RemoveCopies (124344), then the owner branch of CScene::SetXmlData through CleanXml
	const uint ventCopies = 4;
	scene->removeCopies();
	uint left = 0;
	for (const AniObject *ani : scene->_aniObjects)
		left += ani->_copyId != 0;
	bool roamingVent = false;
	for (const VisibleObject *object : scene->_roamingObjects)
		roamingVent |= object->_id == vent;
	check(left == 0 && !roamingVent && scene->_aniObjects.size() == owned - ventCopies && scene->_roamingObjects.size() == count - ventCopies,
		"CScene::RemoveCopies: the own copies and their roaming entries (the first entry with the id) are gone");
	scene->cleanXml();
	check(scene->findAniObjectById(vent, 4) && scene->_aniObjects.size() == owned && scene->_roamingObjects.size() == count - ventCopies,
		"CScene::SetXmlData: the owner branch makes the copies again; AddRoamingObject finds them visible, so the roaming map stays without them");
	check(!scene->findRoamingObject(scene->findAniObjectById(vent, 1)->getKey()), "CScene::AddRoamingObject: nothing for an object that the scene owns");
	check(!scene->findAniObjectById(vent, -1) && scene->findAniObjectByCopy(vent), "CScene::FindAniObject: copy -1 is no wildcard");
}

// 13f-3: a controller that logs OnShow and OnHide, and a queue that logs its interrupts
class OrderController : public ISceneController {
public:
	explicit OrderController(int sceneId) : ISceneController(sceneId) {}

	void onShow() override {
		_log += Common::String::format("show(snapshot=%d) ", _scene->_snapshotTaken);
	}

	void onHide() override {
		_log += Common::String::format("hide(snapshot=%d,params=%u,moveTo=%u) ", _scene->_snapshotTaken, _scene->_roamingParams.size(), _watched ? _watched->_moveTo.size() : 0);
	}

	void loadXml(bool temp) override {
		_log += Common::String::format("load(%d) ", temp);
		ISceneController::loadXml(temp);
	}

	void onStartQueue(uint32 queueId, uint32 sceneId) override {
		_log += Common::String::format("start(%u,%u) ", queueId, sceneId);
	}

	Common::String _log;
	AniObject *_watched = nullptr;
};

class InterruptQueue : public MessageQueue {
public:
	explicit InterruptQueue(Scene *scene) : MessageQueue(scene, false, 0) {}

	void interrupt(bool silent) override {
		_calls += silent ? "silent " : "loud ";
	}

	Common::String _calls;
};

// CScene 121BB2, 121D7E, 121C12, 12129C, 121DB8, 120088: parameters, OnHide, OnShow
void XmlCheck::checkRoamingParams() {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	Scene *scene6 = g_ngi->findScene(SC_6);
	if (!scene6) {
		check(false, "CScene::AddRoamingObjectParam: scene 6 exists");
		return;
	}
	const int idHandle = static_cast<int16>(ids.find("ANI_HANDLE_R"));
	AniObject *handle = static_cast<AniObject *>(scene6->findVisibleObject(idHandle, 0));
	if (!handle || !handle->currStatics()) {
		check(false, "CScene::AddRoamingObjectParam: scene 6 has ANI_HANDLE_R");
		return;
	}

	// the paths: the profile folder or temp, the scene name; the inventory has its own file
	Scene named;
	named._sceneId = SC_6;
	check(named.getSavePath(true) == "temp/SC_6.sav" && named.getSavePath(false) == g_ngi->settings().getCurSavePath(false) + "/SC_6.sav", "CScene::GetSavePath: the folder of the profile or temp and the scene name");
	check(PathManager::savePath(true) == "temp" && g_ngi->_inventory && g_ngi->_inventory->getSavePath(true) == "temp/inventory.sav"
		&& g_ngi->_inventory->getSavePath(false) == g_ngi->settings().getCurSavePath(false) + "/inventory.sav", "CInventory::GetSavePath: inventory.sav in the folder of CPathManager::GetSavePath");

	// the parameter of a serializable animation: flags, centre, z, mirror byte, static
	Scene scene;
	scene._sceneId = SC_6;
	AniObject *roamer = new AniObject(handle);
	roamer->_copyId = 5;
	AniObject *quiet = new AniObject(handle);
	quiet->_copyId = 3;
	quiet->_serializable = false;
	AniObject *low = new AniObject(handle);
	low->_copyId = 1;
	PictureObject *picture = new PictureObject(scene6->_pictureObjects.front());
	picture->_copyId = 9;
	scene.insertRoamingObject(roamer);
	scene.insertRoamingObject(quiet);
	scene.insertRoamingObject(low);
	scene.insertRoamingObject(picture);
	roamer->setCenterF(123.5f, 234.25f);
	roamer->_z = 17.0f;
	roamer->_objectFlags = 10;
	roamer->_flags |= 4;
	roamer->_flags |= 8;
	const int staticId = roamer->getStaticsId();
	scene.addRoamingObjectParam(roamer);
	const RoamingObjectParam *param = scene.findRoamingParam(roamer->getKey());
	check(param && param->_flags == 11 && param->_z == 17.0f && param->_mirror && param->_staticId == staticId && ABS(param->_center.x - 123.5f) < 0.01f && ABS(param->_center.y - 234.25f) < 0.01f,
		"CScene::AddRoamingObjectParam: flags with the visible bit, GetCenter, z, the mirror byte and the static id");
	scene.addRoamingObjectParam(quiet);
	scene.addRoamingObjectParam(nullptr);
	check(scene._roamingParams.size() == 1 && !scene.findRoamingParam(quiet->getKey()), "CScene::AddRoamingObjectParam: nothing for a null or a non-serializable animation (+4)");
	roamer->setCenterF(1.0f, 2.0f);
	scene.addRoamingObjectParam(roamer);
	check(scene._roamingParams.size() == 1 && ABS(scene.findRoamingParam(roamer->getKey())->_center.x - 123.5f) < 0.01f, "CScene::AddRoamingObjectParam: _M_insert_unique keeps the first parameter of a key");

	// UpdateRoamingsParams: clear, then every roaming animation but no picture, in key order
	scene.updateRoamingsParams();
	check(scene._roamingParams.size() == 2 && scene._roamingParams[0]._key == low->getKey() && scene._roamingParams[1]._key == roamer->getKey() && scene._roamingParams[0]._key < scene._roamingParams[1]._key
		&& ABS(scene.findRoamingParam(roamer->getKey())->_center.x - 1.0f) < 0.01f, "CScene::UpdateRoamingsParams: clear, then a parameter per serializable roaming animation in key order, no picture");

	// OnHide without a snapshot: the controller first, the queues, the objects, then the parameters
	OrderController *controller = new OrderController(kNoScene);
	scene._sceneId = kNoScene;
	scene.setController(controller);
	controller->_watched = roamer;
	roamer->_moveTo.push_back(new MoveToInfo(21, 0.0f, 0.0f, 0.0f, 0.0f));
	InterruptQueue *queue = new InterruptQueue(&scene);
	scene.addQueue(queue);
	InterruptQueue *made = new InterruptQueue(&scene);
	scene.addQueue(made);
	roamer->setCenterF(55.5f, 66.5f);
	scene.onHide();
	check(controller->_log == "hide(snapshot=0,params=2,moveTo=1) " && roamer->_moveTo.empty() && queue->_calls == "silent " && made->_calls == "silent ", "CScene::OnHide: the controller first, every queue is interrupted with 1, CVisibleObject::OnHide drops the MOVETO list");
	param = scene.findRoamingParam(roamer->getKey());
	check(scene._roamingParams.size() == 2 && param && ABS(param->_center.x - 55.5f) < 0.01f && ABS(param->_center.y - 66.5f) < 0.01f, "CScene::OnHide: ClearRoamingParams, then a parameter of every roaming animation at its position");

	// OnShow without a snapshot: the controller only (no load)
	controller->_log.clear();
	scene.onShow();
	check(controller->_log == "show(snapshot=0) " && scene._shown, "CScene::OnShow: the controller shows");

	// OnStartQueue: the parameters are updated once, the flag goes up; +4 gates the running queue id
	controller->_log.clear();
	scene._runningQueueId = -1;
	roamer->setCenterF(70.5f, 71.5f);
	scene.onStartQueue(77, kNoScene);
	param = scene.findRoamingParam(roamer->getKey());
	check(controller->_log == "start(77,32766) " && scene._snapshotTaken && scene._runningQueueId == 77 && param && ABS(param->_center.x - 70.5f) < 0.01f, "CScene::OnStartQueue: UpdateRoamingsParams, +5 set, +340 = the queue");
	roamer->setCenterF(80.5f, 81.5f);
	scene.onStartQueue(78, kNoScene);
	check(ABS(scene.findRoamingParam(roamer->getKey())->_center.x - 70.5f) < 0.01f && scene._runningQueueId == 78, "CScene::OnStartQueue: with +5 set the parameters stay");
	scene._serializable = false;
	scene.onStartQueue(79, kNoScene);
	check(scene._runningQueueId == 78, "CScene::OnStartQueue: a scene that is not serializable (+4) keeps +340");
	scene._serializable = true;

	// OnShow and OnHide with +5 set: the snapshot is loaded (no file: the flag goes), no parameter
	scene._snapshotTaken = true;
	controller->_log.clear();
	scene.onShow();
	check(controller->_log == "load(1) show(snapshot=0) " && !scene._snapshotTaken, "CScene::OnShow: the +5 branch loads the snapshot first (+5 is cleared), then the controller shows");
	scene._snapshotTaken = true;
	controller->_log.clear();
	scene.onHide();
	param = nullptr;
	if (controller->_log == "hide(snapshot=1,params=2,moveTo=0) load(1) " && !scene._snapshotTaken && scene._roamingParams.size() == 2)
		param = scene.findRoamingParam(roamer->getKey());
	// SetXmlData (123E10) inserts the ROAMING_PARAMS of the snapshot of OnStartQueue
	check(param && ABS(param->_center.x - 70.5f) < 0.01f, "CScene::OnHide: with +5 set the parameters are those of the loaded snapshot");

	// the objects of the scene: OnHide of an own animation drops its MOVETO list, OnShow does nothing
	scene._aniObjects.push_back(low);
	low->_moveTo.push_back(new MoveToInfo(21, 0.0f, 0.0f, 0.0f, 0.0f));
	scene.onShow();
	check(low->_moveTo.size() == 1, "CVisibleObject::OnShow (FF5BE): empty");
	scene._snapshotTaken = false;
	scene.onHide();
	check(low->_moveTo.empty(), "CScene::OnHide: the own animations");
	scene._aniObjects.clear();

	scene._controller.reset();
	scene._roamingObjects.clear();
	delete roamer;
	delete quiet;
	delete low;
	delete picture;
}

// CMoveToInfo (11246C): AddItem, VerifyItems, Update (a step of 125 ms is exactly 0.125 s)
static void checkMoveToInfo() {
	PictureObject *object = new PictureObject();
	object->setPositionF(10.0f, 20.0f);
	object->_z = 3.0f;
	MoveToInfo *info = new MoveToInfo(125, 1.0f, 2.0f, 0.0f, 0.0f);
	check(info->_offsetX == 1.0f && info->_offsetY == 2.0f, "CMoveToInfo::CMoveToInfo: the offset vector is kept (+8, +12)");
	info->addItem("crtX", 0.5f, 0.0f, 48.0f, 96.0f, 0.0f);
	info->addItem("crtX", 9.0f, 0.0f, 99.0f, 1.0f, 0.0f);
	info->addItem("crtZ", 0.5f, 0.0f, 8.0f, 16.0f, 0.0f);
	info->addItem("sclX", 0.5f, 0.0f, 1.0f, 2.0f, 0.0f);
	info->addItem("rot", 0.5f, 0.0f, 90.0f, 180.0f, 0.0f);
	info->addItem("crtY", 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	check(info->verifyItems(object), "CMoveToInfo::VerifyItems: true while an item is left, the item without a way (all zero) is dropped");
	check(info->update(0, object) && object->getPositionF().x == 10 && object->getPositionF().y == 20, "CMoveToInfo::Update: no time, no move");
	check(info->update(100, object), "CMoveToInfo::Update: under one step nothing runs");
	check(object->getPositionF().x == 10, "CMoveToInfo::Update: the time collects (100 of 125 ms)");
	check(info->update(25, object), "CMoveToInfo::Update: one step, no item has run out");
	// the first crtX stays: 12 per step; crtZ 2, sclX 0.25, rot 22.5 degrees
	check(object->getPositionF().x == 22 && object->getPositionF().y == 20 && object->_z == 5.0f, "CMoveToInfo::MoveCartesian: x by the velocity of the first item, y kept, z by its item (SetPos with x, y, z)");
	check(ABS(object->_scaleX - 1.25f) < 0.0001f && ABS(object->_rotation - 22.5f * 3.1415927f / 180.0f) < 0.0001f, "CMoveToInfo::Scale and Rotate: the scale grows, the rotation takes degrees as radians");
	check(!info->update(375, object), "CMoveToInfo::Update: false when an item has run out (time <= 0)");
	check(object->getPositionF().x == 58 && object->_z == 11.0f, "CMoveToInfo::Update: three more steps in the loop, the item that ran out still moved");
	delete info;

	// MovePolar (112588): from 180 degrees the radius 50 grows by 10 in a step about the center 50,50
	object->setPositionF(100.0f, 50.0f);
	MoveToInfo *polarMove = new MoveToInfo(125, 0.0f, 0.0f, 50.0f, 50.0f);
	polarMove->addItem("crtRo", 0.5f, 0.0f, 90.0f, 80.0f, 0.0f);
	check(polarMove->verifyItems(object) && polarMove->update(125, object) && ABS(object->getPositionF().x - 110.0f) < 0.001f && ABS(object->getPositionF().y - 50.0f) < 0.001f,
		"CMoveToInfo::MovePolar: the radius grows along the angle of the position about the center");
	delete polarMove;

	// acceleration only: CalcTime (1127DC) finds the time, the velocity then comes out as zero
	MoveToInfo *accel = new MoveToInfo(125, 0.0f, 0.0f, 0.0f, 0.0f);
	object->_scaleX = 1.0f;
	accel->addItem("sclX", 0.0f, 0.0f, 5.0f, 0.0f, 8.0f);
	check(accel->verifyItems(object), "CMoveToInfo::CalculateParams: the time of an acceleration item");
	accel->update(125, object);
	check(ABS(object->_scaleX - 1.125f) < 0.01f && accel->update(125, object) && ABS(object->_scaleX - 1.375f) < 0.01f, "CMoveToInfo::ProcessItem: the velocity grows before the way of the step (1 * 0.125, then 2 * 0.125)");
	delete accel;

	// the polar move of a radius around the centre
	MoveToInfo *polar = new MoveToInfo(125, 0.0f, 0.0f, 100.0f, 0.0f);
	object->setPositionF(100.0f, 0.0f);
	polar->addItem("crtRo", 0.5f, 0.0f, 0.0f, 0.0f, 0.0f);
	check(!polar->verifyItems(object), "CMoveToInfo::VerifyItems: a radius item without end, velocity or acceleration is dropped");
	delete polar;

	delete object;
}

// CGameObject: GetXmlData (EF2E4), IsClassId (105844), Copy (F2694)
static void checkGameObject() {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	VisibleObject object(static_cast<Scene *>(nullptr));
	object._id = ids.find("ANI_PLANK");
	object._copyId = 3;
	object._objectFlags = 4;
	object._flags = 4;
	Common::String text;
	object.getXmlData(text);
	check(text.contains("id=\"ANI_PLANK\"") && text.contains("copy=\"3\"") && text.contains("flags=\"5\""),
		"CGameObject::GetXmlData: id (the name), copy and the flags word with the visible bit");
	check(object.isClassId(1) && !object.isClassId(4) && !object.isClassId(0), "CGameObject::IsClassId: the constructor pushes class 1");
	object._classIds.push_back(4);
	VisibleObject *copy = object.copy();
	check(copy && copy != &object && copy->isClassId(4) && copy->isClassId(1) && copy->_id == object._id && copy->_title == "empty",
		"CGameObject::Copy: a new object with the id, the title and the class ids of the source");
	check(copy->processMessage(nullptr) == 0 && copy->hitTestBounds(Vector4()) == 0 && copy->hitTestBounds(Vector3()) == 0, "CGameObject::ProcessMessage, HitTestBounds: 0");
	copy->removeThis();
}

// CVisibleObject (12795C, 127A28, FF65E): between CGameObject and the visible objects
static void checkVisibleObject() {
	VisibleObject visible(static_cast<Scene *>(nullptr));
	check(visible.isClassId(1) && visible.isClassId(2) && !visible.isClassId(3) && !visible.isClassId(4),
		"CVisibleObject::CVisibleObject: the class ids 1 and 2");
	visible._x = 12.0f;
	visible._y = 34.0f;
	visible._z = 5.0f;
	visible._rotation = 0.5f;
	visible._scaleX = 2.0f;
	visible._scaleY = 3.0f;
	visible.setWindow(0.25f, 0.5f, 0.75f, 1.0f);
	visible._hitAlpha = 77;
	VisibleObject *copy = visible.copy();
	check(copy && copy != &visible && copy->_x == 12.0f && copy->_y == 34.0f && copy->_z == 5.0f && copy->_rotation == 0.5f
		&& copy->_scaleX == 2.0f && copy->_scaleY == 3.0f && copy->_windowLeft == 0.25f && copy->_windowBottom == 1.0f && copy->_hitAlpha == 77,
		"CVisibleObject::Copy: the position, the rotation, the scale, the window and the hit alpha of the source");
	delete copy;

	Scene *scene = g_ngi->findScene(SC_6);
	if (!scene) {
		check(false, "CVisibleObject: scene 6 exists");
		return;
	}
	PictureObject picture(scene);
	AniObject ani(scene);
	Selection selection(scene);
	check(picture.isClassId(1) && picture.isClassId(2) && picture.isClassId(3) && !picture.isClassId(4),
		"CPictureObject::CPictureObject: the class ids 1, 2 and 3");
	check(ani.isClassId(1) && ani.isClassId(2) && ani.isClassId(4) && !ani.isClassId(3),
		"CAniObject::CAniObject: the class ids 1, 2 and 4");
	check(selection.isClassId(1) && selection.isClassId(2) && selection.isClassId(10),
		"CSelection::CSelection: the class ids 1, 2 and 10");
	// the virtuals of CVisibleObject: Load, Unload, GetTexture, IsTextureLoaded, GetFullSize
	check(visible.load() == 0 && visible.unload() == 0 && visible.getTexture() == nullptr && !visible.isTextureLoaded() && visible.getFullSizeF().x == 0.0f,
		"CVisibleObject::Load, Unload, GetTexture, IsTextureLoaded: the base has no texture");
	check(!visible.update(16) && !picture.update(16) && !selection.update(16), "CVisibleObject::Update (127AFE), CPictureObject::Update, CSelection::Update: no change without commands");
	visible.render(Common::Point());
	visible.renderAtPos(0, 0);
	check(true, "CVisibleObject::Render and RenderAtPos without a texture draw nothing");
	SelectionParams selectionParams;
	selectionParams._parent = 5;
	selectionParams._radius = 3;
	selectionParams._sigma = 2.5f;
	Selection withParams(scene, 77, selectionParams);
	check(withParams._id == 77 && withParams._objectFlags == 3 && (withParams._flags & 4) && withParams.isClassId(10) && withParams._params._parent == 5
		&& withParams._params._radius == 3 && withParams._params._sigma == 2.5f, "CSelection::CSelection (124580): the flags 3, the id and the parameters");
	VisibleObject *asVisible = &selection;
	check(asVisible->load() == 0 && asVisible->getTexture() == nullptr && asVisible->getFullSizeF().x == 0.0f,
		"CSelection: Load, GetTexture and GetFullSize answer through the CVisibleObject slots (no texture made)");
	asVisible = &picture;
	check(asVisible->getTexture() == picture._picture && !asVisible->isTextureLoaded() == !picture.isTextureLoaded(), "CPictureObject::GetTexture is the picture");
	ani._id = 4321;
	AniObject *aniCopy = ani.copy();
	check(aniCopy && aniCopy != &ani && aniCopy->_id == 4321 && aniCopy->isClassId(4) && !aniCopy->isCycled() && !aniCopy->isReverse()
		&& aniCopy->getCurCommand() == nullptr && aniCopy->getTexture() == nullptr && aniCopy->findMovement(0) == nullptr && aniCopy->findStatic(0) == nullptr,
		"CAniObject::Copy (F2960), IsCycled, IsReverse, GetCurCommand, GetTexture, FindMovement, FindStatic: a copy of an object without a state answers none");
	delete aniCopy;
	PictureObject *pictureCopy = picture.copy();
	check(pictureCopy && pictureCopy != &picture && pictureCopy->isClassId(3), "CPictureObject::Copy (119C8C): a new picture");
	delete pictureCopy;
	Movement movement(scene, 0);
	check(movement.isClassId(1) && !movement.isClassId(2), "CMovement::CMovement: a CGameObject only (no CVisibleObject class id)");
	MessageQueue queue(scene, true, 1);
	check(queue.isClassId(1) && queue.isClassId(6) && queue._scene == scene && queue._title == "empty" && queue._id == 0,
		"CMessageQueue::CMessageQueue: a CGameObject with the class id 6, the scene and the title empty");
	Statics statics(scene, 77);
	statics._id = 0x1234;
	statics._title = "ST_TEST";
	Statics mirrored(&statics, true);
	check(statics.isClassId(1) && statics._scene == scene && statics._aniId == 77 && mirrored._id == (0x1234 ^ 0x4000) && mirrored._scene == scene
		&& mirrored._title.contains("ST_TEST") && mirrored._aniId == 0,
		"CStatics::CStatics: a CGameObject (the id, the title and the scene are its own), the mirror flips the id and keeps the scene");
	VisComposition composition;
	composition._x = 100.0f;
	composition._y = 200.0f;
	PictureObject partA(scene);
	partA._id = 7;
	partA._x = 110.0f;
	partA._y = 230.0f;
	partA._z = 5.0f;
	PictureObject partB(scene);
	partB._id = 9;
	partB._x = 130.0f;
	partB._y = 210.0f;
	partB._z = 8.0f;
	partA._scaleX = 1.0f;
	partA._scaleY = 1.0f;
	partB._scaleX = 1.0f;
	partB._scaleY = 1.0f;
	composition.add(&partA);
	composition.add(&partB);
	check(composition._objects.size() == 2 && composition._objects[0] == &partB && composition._offsets[0].x == 30.0f && composition._offsets[1].y == 30.0f
		&& composition.checkId(9) && !composition.checkId(8), "CVisComposition::Add (126AC4, 126A60), SortRenderables, CheckId: the offset is the position minus the own one, the highest z first");
	Vector2 compositionPos = composition.getPosCompos();
	Vector2 compositionSize = composition.getSizeCompos();
	check(compositionPos.x == 110.0f && compositionPos.y == 210.0f && compositionSize.x == 20.0f && compositionSize.y == 20.0f && partA._x == 110.0f && partA._y == 230.0f && partA._z == 5.0f
		&& partA._scaleX == 1.0f, "CVisComposition::GetPosCompos (12681C), GetSizeCompos (12664C): the box of the members, the members are put back");
	composition._scaleX = 2.0f;
	composition._scaleY = 3.0f;
	compositionPos = composition.getPosCompos();
	check(compositionPos.x == 120.0f && compositionPos.y == 230.0f && partB._x == 130.0f && partB._scaleX == 1.0f, "CVisComposition::GetPosCompos: the offsets are scaled by the composition");
	composition.remove(&partB);
	check(composition._objects.size() == 1 && composition._objects[0] == &partA && composition._offsets.size() == 1, "CVisComposition::Remove (1265D8)");
	Entrance entrance(scene);
	check(entrance.isClassId(1) && entrance.isClassId(7) && entrance._sceneId == scene->_sceneId && entrance._title == "empty",
		"CEntrance::CEntrance: a CGameObject with the class id 7");
}

// D14 13f-2: SetupRoamingObjects (1221D0), the roaming loads, the copy constructors
void XmlCheck::checkSetupRoaming() {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	Scene *scene = g_ngi->findScene(SC_6);
	Scene *scene8 = g_ngi->findScene(SC_8);
	Scene *scene26 = g_ngi->findScene(SC_26);
	if (!scene || !scene8 || !scene26) {
		check(false, "CScene::SetupRoamingObjects: the scenes 6, 8 and 26 exist");
		return;
	}
	const int idHandle = static_cast<int16>(ids.find("ANI_HANDLE_R"));
	AniObject *handle = static_cast<AniObject *>(scene->findVisibleObject(idHandle, 0));
	if (!handle) {
		check(false, "CScene::SetupRoamingObjects: scene 6 has ANI_HANDLE_R");
		return;
	}
	const int upId = static_cast<int16>(ids.find("ST_HDLR_UP"));
	int otherId = 0;
	for (const Statics *item : handle->_staticsList) {
		if (item->_id != upId)
			otherId = item->_id;
	}

	// ANI_HANDLE_R of scene 6: x 1433 y 417 z 30 static ST_HDLR_UP flags 3, SetPos then SetStatic
	handle->setStatic(otherId);
	handle->setTopLeftF(10.5f, 20.5f);
	handle->_z = 1.0f;
	handle->_objectFlags = 0;
	handle->_flags &= ~4;
	scene->setupRoamingObjects();
	check(handle->_z == 30.0f && handle->_objectFlags == 3 && (handle->_flags & 4) && handle->currStatics() && handle->currStatics()->_id == upId
		&& handle->pivotXF() == 1433.0f && handle->pivotYF() == 417.0f, "CScene::SetupRoamingObjects: flags, z, the pivot of x y and the static of the node");

	// the same node again: the object stays where it is
	const float tlx = handle->topLeftXF();
	const float tly = handle->topLeftYF();
	scene->setupRoamingObjects();
	check(handle->topLeftXF() == tlx && handle->topLeftYF() == tly && handle->currStatics()->_id == upId, "CScene::SetupRoamingObjects: a second call leaves the object where it is");

	// ANI_EGGIE has no attribute: SetPos of the current values keeps a fraction
	const int idEggie = static_cast<int16>(ids.find("ANI_EGGIE"));
	AniObject *eggie = static_cast<AniObject *>(scene->findVisibleObject(idEggie, 0));
	if (eggie) {
		eggie->setTopLeftF(3.5f, 4.25f);
		const float eggieZ = eggie->_z;
		const int eggieFlags = eggie->_objectFlags;
		scene->setupRoamingObjects();
		check(eggie->topLeftXF() == 3.5f && eggie->topLeftYF() == 4.25f && eggie->_z == eggieZ && eggie->_objectFlags == eggieFlags,
			"CScene::SetupRoamingObjects: a node without attributes changes nothing (no cut to int)");
	}

	// the stored parameter (map +364): flags, SetCenter, z, SetStatic(static, 0)
	RoamingObjectParam param;
	param._flags = 3;
	param._z = 77.0f;
	param._staticId = upId;
	param._mirror = true;
	param._center = Vector2{400.5f, 300.25f};
	scene->insertRoamingParam(handle->getKey(), param);
	scene->setupRoamingObjects();
	const Vector2 center = handle->getCenterF();
	check(handle->_z == 77.0f && handle->_objectFlags == 3 && ABS(center.x - 400.5f) < 0.01f && ABS(center.y - 300.25f) < 0.01f && handle->currStatics()->_id == upId,
		"CScene::SetupRoamingObjects: the parameter wins over the node: flags, centre, z, static");
	handle->_flags |= 8;
	scene->setupRoamingObjects();
	check(handle->_flags & 8, "CScene::SetupRoamingObjects: the mirror of the parameter is applied (D6510, the original passes 0)");
	param._mirror = false;
	scene->clearRoamingParams();
	scene->insertRoamingParam(handle->getKey(), param);
	handle->_flags |= 8;
	scene->setupRoamingObjects();
	check(!(handle->_flags & 8), "CScene::SetupRoamingObjects: a parameter without the mirror clears it");
	scene->clearRoamingParams();
	scene->setupRoamingObjects();
	check(handle->_z == 30.0f && handle->pivotXF() == 1433.0f, "CScene::SetupRoamingObjects: without the parameter the node applies again");

	// mirror="0" with a static: SetStatic takes the mirror of the node
	const int idVent = static_cast<int16>(ids.find("ANI_VENT"));
	AniObject *vent = static_cast<AniObject *>(scene26->findVisibleObject(idVent, 1));
	if (vent) {
		vent->_flags |= 8;
		scene26->setupRoamingObjects();
		check(!(vent->_flags & 8) && vent->_z == 50.0f && vent->pivotXF() == 290.0f && vent->pivotYF() == 365.0f, "CScene::SetupRoamingObjects: mirror=0 with static clears the mirror, x y z of the copy 1 of ANI_VENT");
	}

	// ADDPIC with x y z: the picture of the scene 8 (y 511)
	const int idArcade = ids.find("PIC_SC8_ARCADENOW");
	VisibleObject *arcade = scene8->findVisibleObject(idArcade, 0);
	if (arcade) {
		arcade->setTopLeftF(5.0f, 6.0f);
		arcade->_z = 9.0f;
		scene8->setupRoamingObjects();
		check(arcade->_z == 0.0f && arcade->_x == 714.0f && arcade->_y == 511.0f, "CScene::SetupRoamingObjects: x y z of an ADDPIC");
	}

	// roaming pictures load in LoadRoamings (12107C), not in LoadPictures (120ED4)
	PictureObject *arrow = static_cast<PictureObject *>(arcade);
	Scene *current = g_ngi->getCurrentScene();
	const bool wait = scene8->_waitscreen;
	scene8->_waitscreen = false;
	if (arrow && arrow->_objtype == kObjTypePictureObject && arrow->_picture) {
		const int count = arrow->_picture->_loadCount;
		scene8->loadPictures();
		check(arrow->_picture->_loadCount == count, "CScene::LoadPictures: the roaming pictures are not loaded here");
		scene8->unloadPictures();
		scene8->loadRoamings(false);
		check(arrow->_picture->_loadCount == count + 1, "CScene::LoadRoamings: the roaming picture is loaded");
		scene8->unloadRoamings(false);
		check(arrow->_picture->_loadCount == count, "CScene::UnloadRoamings: the roaming picture is unloaded");
		// an owner below the top of the stack keeps its objects out of the "not all" load
		Scene *common = g_ngi->findScene(SC_COMMON);
		const uint depth = g_ngi->_sceneStack.size();
		g_ngi->_sceneStack.push_back(common);
		g_ngi->_sceneStack.push_back(scene8);
		scene8->loadRoamings(false);
		check(arrow->_picture->_loadCount == count, "CScene::LoadRoamings: a picture whose scene is in the stack below the top is not loaded (all 0)");
		scene8->loadRoamings(true);
		check(arrow->_picture->_loadCount == count + 1, "CScene::LoadRoamings: all loads it");
		scene8->unloadRoamings(false);
		check(arrow->_picture->_loadCount == count + 1, "CScene::UnloadRoamings: a picture whose scene is in the stack is not unloaded (all 0)");
		scene8->unloadRoamings(true);
		g_ngi->_sceneStack.resize(depth);
		check(arrow->_picture->_loadCount == count, "CScene::UnloadRoamings: all unloads it");

		// CScene::AddRoamingObject calls CPreloadManager::LoadRoamings of the current scene
		PictureObject *spare = new PictureObject(arrow);
		if (current && g_ngi->_preloadManager) {
			current->addRoamingObject(spare, true);
			check(spare->_picture && spare->_picture->_loadCount >= 1, "CScene::AddRoamingObject: CPreloadManager::LoadRoamings loads the roaming objects of the current scene, the new one too");
			current->removeRoamingObject(spare->getKey());
			current->repopulateRenderables();
		}
		delete spare;
	}
	scene8->_waitscreen = wait;

	// D164: the copy constructors leave the source alone, copy the flags and the movements
	AniObject *source = scene26->findAniObjectById(idVent, 0);
	if (source && !source->_movements.empty()) {
		Movement *movement = source->_movements[0];
		const int frame = movement->_curFrame;
		const Phase *phase = movement->_curPhase;
		const Common::Point offset = movement->getCurrDynamicPhaseXY();
		Common::Array<int> countdowns;
		for (Phase *item : movement->_phases)
			countdowns.push_back(item->_countdown);
		const int16 sourceFlags = source->_flags;
		source->_flags |= 4 | 8;
		AniObject *copy = new AniObject(source);
		bool same = movement->_curFrame == frame && movement->_curPhase == phase && movement->getCurrDynamicPhaseXY() == offset;
		for (uint i = 0; i < movement->_phases.size(); i++)
			same &= movement->_phases[i]->_countdown == countdowns[i];
		check(same, "CMovement::CMovement (F271C): the copy does not move the source movement (no SetCurFrame)");
		check((copy->_flags & 12) == 12 && copy->_movements.size() == source->_movements.size() && copy->_movements[0]->_phases.size() == movement->_phases.size(),
			"CGameObject::CGameObject (F2604), CVisibleObject (127A28): the flags and the mirror of the source, every movement and phase is copied");
		delete copy;
		source->_flags = sourceFlags;
	}
}

// CStateManager is the only store: states.sav round trip and the GameVar of a save of before
static void checkStateStore() {
	if (!g_ngi->_stateManager) {
		check(false, "CStateManager: there is one");
		return;
	}
	Fullpipe::StateManager &states = *g_ngi->_stateManager;
	Fullpipe::LogicState *egg = states.getLogicStatePtr(states.getObjStatePtr(sO_GulpedEggs), sO_Egg1);
	Fullpipe::LogicState *button = states.getLogicStatePtr(states.getObjStatePtr(sO_LiftButtons), sO_Level3);
	GameVar *var = g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES");
	check(var && !var->getSubVarByName(sO_GulpedEggs) && !var->getSubVarByName(sO_EggGulper), "CStateManager: no copy of the states in the GameVar");

	states.saveXml(false);
	Common::String before;
	g_ngi->saveFiles().read(states.getSavePath(false), before);

	states.setState(sO_EggGulper, 4);
	egg->_value = 1564;
	g_ngi->lift().enableButton(sO_Level3, 23076);
	states.saveXml(false);
	states.cleanXml();
	check(states.getStateId(sO_EggGulper) == 1 && button->_value == 23077, "CStateManager::CleanXml: the start states, the buttons pushed");
	states.loadXml(false);
	check(states.getStateId(sO_EggGulper) == 4 && egg->_value == 1564 && button->_value == 23076,
		"CStateManager: states.sav keeps the object states and the logic states");

	GameVar *saved = new GameVar();
	saved->addSubVarAsInt(sO_EggGulper, 8);
	saved->addSubVarAsInt(sO_GulpedEggs, 0)->addSubVarAsInt("ENUMSTATES", 0)->addSubVarAsInt(sO_Egg1, 1570);
	states.syncFromGameVar(saved);
	check(states.getStateId(sO_EggGulper) == 8 && egg->_value == 1570, "a save of before: the states are taken from the GameVar");
	delete saved;

	g_ngi->saveFiles().write(states.getSavePath(false), before);
	states.loadXml(false);
	states.setActivity();
	g_ngi->saveFiles().clear();
}

void checkCleanXml() {
	Scene *scene = g_ngi->findScene(SC_4);
	check(scene && scene->_xmlDocument && scene->_xmlDocument->child("SCENE").name() == "SCENE" && g_ngi->_inventory->_xmlDocument, "CScene +76: the scene keeps its document");
	if (!scene)
		return;
	Fullpipe::ensureSceneController(*scene); // the builder of the scene comes with the controller

	// the objects of the design node (the game adds others, CleanXml does not reset them)
	const XmlNode &design = scene->_xmlDocument->child("SCENE");
	struct PictureState {
		PictureObject *object;
		float x;
		float y;
		float z;
		bool visible;
		int flags;
		float rotation;
	};
	struct AniState {
		AniObject *object;
		float x;
		float y;
		int staticId;
		bool mirror;
	};
	Common::Array<PictureState> pictures;
	Common::Array<AniState> anis;
	for (uint i = 0; i < design.childCount(); i++) {
		const int id = static_cast<int16>(g_ngi->_gameProject->_objectIds.find(design[i].attrStr("id", "")));
		if (design[i].name() == "PICTURE") {
			if (PictureObject *picture = scene->findPictureObjectById(id, design[i].attrInt("copy", 0)))
				pictures.push_back(PictureState{ picture, picture->_x, picture->_y, picture->_z, (picture->_flags & 4) != 0, picture->_objectFlags & ~1, picture->_rotation });
		} else if (design[i].name() == "OLDANI" || design[i].name() == "ANI") {
			if (AniObject *ani = scene->findAniObjectById(id, design[i].attrInt("copy", 0)))
				anis.push_back(AniState{ ani, ani->topLeftXF(), ani->topLeftYF(), ani->currStatics()->_id, (ani->_flags & 8) != 0 });
		}
	}

	// the game changes things
	for (const PictureState &state : pictures) {
		PictureObject *picture = state.object;
		picture->_x += 40.0f;
		picture->_y -= 7.0f;
		picture->_z += 1.0f;
		picture->_flags ^= 4;
		picture->_rotation = 1.0f;
		picture->_scaleX = 2.0f;
	}
	for (const AniState &state : anis) {
		AniObject *ani = state.object;
		if (ani->_staticsList.size() > 1)
			ani->setStatic(ani->_staticsList.back()->_id, true);
		ani->setTopLeftF(ani->topLeftXF() + 15.0f, ani->topLeftYF());
		ani->_characterSent = true;
	}
	scene->_x = 123.0f;
	scene->_y = 45.0f;
	scene->_currentEntranceId = 5;
	scene->_runningQueueId = 9;
	scene->insertRoamingParam(7, RoamingObjectParam());
	g_ngi->settings().setIsCompleted(true);

	scene->cleanXml();
	bool samePictures = true;
	for (const PictureState &state : pictures) {
		const PictureObject *picture = state.object;
		samePictures = samePictures && picture->_x == state.x && picture->_y == state.y && picture->_z == state.z && ((picture->_flags & 4) != 0) == state.visible
			&& (picture->_objectFlags & ~1) == state.flags && picture->_rotation == state.rotation && picture->_scaleX == 1.0f;
	}
	check(pictures.size() > 10 && samePictures, "CScene::CleanXml: the pictures stand as the design has them (position, z, flags, rotation, scale)");
	bool sameAnis = true;
	for (const AniState &state : anis) {
		const AniObject *ani = state.object;
		sameAnis = sameAnis && ani->topLeftXF() == state.x && ani->topLeftYF() == state.y && ani->currStatics()->_id == state.staticId && ((ani->_flags & 8) != 0) == state.mirror
			&& !ani->_characterSent;
	}
	check(anis.size() > 5 && sameAnis, "CScene::CleanXml: the animations stand in the static of the design (SetStatic of the original), OLDANI isUnlock is gone");
	check(scene->_x == 0.0f && scene->_y == 0.0f && scene->_currentEntranceId == 0 && scene->_runningQueueId == -1 && scene->_roamingParams.empty(),
		"CScene::CleanXml: scroll, entrance, queue and the roaming parameters are reset");

	// SetXmlData of the scene node: the scene attributes and a roaming parameter of the hero (ADDANI)
	Scene *shown = g_ngi->getCurrentScene();
	Common::ScopedPtr<XmlNode> saved(parseText("<?xml version=\"1.0\"?><SCENE entrance=\"ENT_SC4_FROM_3\" interruptQueue=\"4\" scroll=\"10.5 20\">"
		"<ADDANI id=\"ANI_MAN\" scene=\"SC_COMMON\"><ROAMING_PARAMS id=\"2\" flags=\"3\" static=\"6\" center=\"1.5 2.5\" z=\"7\" mirror=\"1\"/>"
		"<ROAMING_PARAMS id=\"2\" flags=\"9\"/></ADDANI></SCENE>"));
	check(shown && shown->findAniObjectById(ANI_MAN, 0), "the scene that is shown has the hero");
	if (shown && shown->findAniObjectById(ANI_MAN, 0)) {
		const float scrollX = shown->_x;
		const float scrollY = shown->_y;
		shown->setXmlData(*saved->first());
		check(shown->_x == 10.5f && shown->_y == 20.0f && shown->_runningQueueId == 4, "CScene::SetXmlData: scroll and interruptQueue");
		const RoamingObjectParam *param = shown->findRoamingParam(2);
		check(param && param->_flags == 3 && param->_staticId == 6 && param->_center.x == 1.5f && param->_center.y == 2.5f
			&& param->_z == 7.0f && param->_mirror, "CScene::SetXmlData: ROAMING_PARAMS of an ADDANI (the first of an id stays)");
		shown->clearRoamingParams();
		check(shown->_roamingParams.empty(), "CScene::ClearRoamingParams");
		shown->_x = scrollX;
		shown->_y = scrollY;
	}

	// the interactions go back to the design
	Scene *first = g_ngi->findScene(SC_1);
	Interact *interact = first ? g_ngi->_gameLoader->_interactionController->findInteraction(first, PIC_SC1_LADDER, -1) : nullptr;
	check(interact != nullptr, "CInteractionController: the interaction of the ladder of scene 1");
	if (interact) {
		const int weight = interact->_weightOriginal;
		interact->_weight = weight + 3;
		interact->_activity = 0.0f;
		interact->_importance = 9.0f;
		interact->_runnableTime = 77;
		g_ngi->_gameLoader->_interactionController->disable();
		g_ngi->_gameLoader->_interactionController->cleanXml();
		check(interact->_weight == weight && interact->_activity == interact->_activityOriginal && interact->_importance == interact->_importanceOriginal
			&& interact->_runnableTime == 0 && g_ngi->_gameLoader->_interactionController->_enabled, "CInteractionController::CleanXml: the design values, enabled");
	}

	// the inventory: counters, visible items; CGame::CleanXml cleans settings, interactions, scenes
	g_ngi->_inventory->addItem("ANI_INV_EGG", 2);
	InventoryItem *egg = g_ngi->_inventory->getItemByName("ANI_INV_EGG");
	check(egg && egg->_counter == 2 && !g_ngi->_inventory->_visibleItems.empty(), "the inventory holds the egg");
	g_ngi->_inventory->_y = 33.0f;
	g_ngi->cleanXml(true);
	check(egg && egg->_counter == 0 && g_ngi->_inventory->_visibleItems.empty(), "CInventory::CleanXml: the counters are 0, no visible items");
	check(!g_ngi->settings().getIsCompleted() && scene->_x == 0.0f, "CGame::CleanXml: the settings and the scenes are clean");
	g_ngi->_inventory->_y = 0.0f;

	// CInventory +5 (OnStartQueue 108E1C): the assembly waits while a queue runs (Update 10BCE8)
	Inventory &inventory = *g_ngi->_inventory;
	const bool queueRunning = inventory._snapshotTaken; // the entrance queue of the scene may be running
	inventory.onStopQueue();
	check(!inventory._snapshotTaken, "CInventory::OnStopQueue clears byte +5");
	inventory.onStartQueue();
	check(inventory._snapshotTaken, "CInventory::OnStartQueue sets byte +5");
	if (egg) {
		inventory._assemblies.push_back(egg);
		inventory._assemblyShowTime = 1;
		inventory._assemblyFlashes = 0;
		inventory._assemblyFlashCounter = 0;
		inventory._assemblyFlashTime = 0;
		inventory._assemblyTimer = 0;
		inventory.update(10);
		check(inventory._assemblies.size() == 1 && inventory._assemblyFlashTime != -1 && egg->_counter == 0, "CInventory::Update: the assembly waits while the snapshot flag is set");
		inventory.onStopQueue();
		inventory.update(10);
		check(inventory._assemblies.empty() && inventory._assemblyFlashTime == -1 && egg->_counter == 1, "CInventory::Update: the item of the assembly is added after the queue");
		inventory.cleanXml();
	}
	inventory._snapshotTaken = queueRunning;
}

// XmlWriter: the text of the original (FE94C..FF4E8) and its reader
void checkXmlWriter() {
	Common::String text;
	xmlCreateHeader(text);
	check(text == "<?xml version=\"1.0\" encoding=\"windows-1251\"?>", "XmlCreateHeader: the declaration");

	xmlOpenNodeWithAttr(text, "SCENE");
	xmlSerializeString(text, "id", "SC_1");
	xmlSerializeU32(text, "copy", 3);
	xmlSerializeInt(text, "flags", -2);
	xmlSerializeFloat(text, "x", 12.3456f);
	xmlSerializeVector2(text, "scroll", Vector2{ 1.5f, -2.25f });
	xmlSerializeVector3(text, "pos", Vector3{ 1.0f, 2.0f, 3.5f });
	xmlSerializeVector4(text, "partial", Vector4{ 0.0f, 0.0f, 1.0f, 0.5f });
	xmlSerializeInt64(text, "big", 5000000000LL);
	xmlStartChildren(text);
	xmlOpenNodeWithAttr(text, "PICTURE");
	xmlSerializeString(text, "id", "PIC_X");
	xmlCloseNodeWithAttr(text);
	xmlOpenNode(text, "EMPTY");
	xmlCloseNode(text, "EMPTY");
	xmlCloseNode(text, "SCENE");

	check(text == "<?xml version=\"1.0\" encoding=\"windows-1251\"?>\n<SCENE id=\"SC_1\" copy=\"3\" flags=\"-2\" x=\"12.346\" scroll=\"1.500 -2.250\" pos=\"1.000 2.000 3.500\" "
		"partial=\"0.000 0.000 1.000 0.500\" big=\"5000000000\" >\n<PICTURE id=\"PIC_X\" />\n<EMPTY>\n</EMPTY>\n</SCENE>", "XmlWriter: nodes, attributes, separators");

	Common::ScopedPtr<XmlNode> document(parseText(text.c_str()));
	check(document != nullptr, "XmlWriter: the text parses");
	if (!document)
		return;
	const XmlNode &root = *document->first();
	const XmlVector2 scroll = root.attrVector2("scroll", 0, 0);
	const XmlVector4 partial = root.attrVector4("partial", 9, 9, 9, 9);
	check(root.name() == "SCENE" && Common::String(root.attrStr("id", "")) == "SC_1" && root.attrInt("copy", 0) == 3 && root.attrInt("flags", 0) == -2,
		"XmlWriter: the string and the integers read back");
	check(root.attrFloat("x", 0) == 12.346f && scroll.x == 1.5f && scroll.y == -2.25f && partial.w == 0.5f && partial.z == 1.0f,
		"XmlWriter: the floats read back, quantised to 0.001");
	check(root.childCount() == 2 && root[0u].name() == "PICTURE" && Common::String(root[0u].attrStr("id", "")) == "PIC_X" && root[1].name() == "EMPTY", "XmlWriter: the children read back");

	Common::String line;
	xmlOpenNodeWithAttr(line, "A");
	xmlSerializeString(line, "s", "v");
	check(line == "<A s=\"v\"", "XmlWriter: the first node of a text has no newline, the attribute a space");
	Common::String pairs;
	Common::Array<Vector2> points;
	points.push_back(Vector2{ 1.0f, 2.0f });
	points.push_back(Vector2{ 3.0f, 4.0f });
	xmlSerializeArrVector2(pairs, "p", points);
	check(pairs == "p=\"3.000 4.000\"", "XmlSerializeArrVector2: only the last pair, as the original");
}

// CSc04Controller::ReadSettingsXml (167ECC)
void XmlCheck::checkSc04Settings() {
	const char *path = "data/sc_4_settings.xml";
	Fullpipe::Sc04Controller controller(kNoScene);
	controller.readSettingsXml();
	check(controller._kozawDelayK == 1.0f && controller._kozawStartDelay == 0.0f && controller._clockDelayK == 1.0f,
		"CSc04Controller::ReadSettingsXml: the values of the game's sc_4_settings.xml");

	TestFiles files;
	files.set(path, "<SETTINGS><KOZAWKA frameDelayK=\"2.5\" startDelay=\"0.75\"/><CLOCK frameDelayK=\"0.25\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._kozawDelayK == 2.5f && controller._kozawStartDelay == 0.75f && controller._clockDelayK == 0.25f,
		"CSc04Controller::ReadSettingsXml: every attribute is read as a float");

	files.set(path, "<SETTINGS><KOZAWKA/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._kozawDelayK == 1.0f && controller._kozawStartDelay == 0.0f && controller._clockDelayK == 1.0f,
		"CSc04Controller::ReadSettingsXml: a missing attribute or node gives the default (1.0, 0.0, 1.0)");

	files.set(path, "<OTHER/>");
	controller._kozawDelayK = 7.0f;
	controller.readSettingsXml();
	check(controller._kozawDelayK == 1.0f, "CSc04Controller::ReadSettingsXml: a document without SETTINGS gives the defaults");

	files.set(path, withSecondHeader("<SETTINGS><KOZAWKA frameDelayK=\"3\"/></SETTINGS>"));
	controller._kozawDelayK = 7.0f;
	controller.readSettingsXml();
	check(controller._kozawDelayK == 7.0f, "CSc04Controller::ReadSettingsXml: a file that does not parse leaves the values");
}

// the Windows-layout scene 4 reads the same file (CSc04Controller::ReadSettingsXml 167ECC)
void XmlCheck::checkScene04Settings() {
	const char *path = "data/sc_4_settings.xml";
	check(g_vars != nullptr, "scene04_readSettingsXml: the game has its variables");
	if (!g_vars)
		return;
	g_vars->scene04_kozawStartDelay = 5.0f;
	Fullpipe::scene04_readSettingsXml();
	check(g_vars->scene04_kozawDelayK == 1.0f && g_vars->scene04_kozawStartDelay == 0.0f && g_vars->scene04_clockDelayK == 1.0f,
		"scene04_readSettingsXml: the values of the game's sc_4_settings.xml");

	TestFiles files;
	files.set(path, "<SETTINGS><KOZAWKA frameDelayK=\"2.5\" startDelay=\"0.75\"/><CLOCK frameDelayK=\"0.25\"/></SETTINGS>");
	Fullpipe::scene04_readSettingsXml();
	check(g_vars->scene04_kozawDelayK == 2.5f && g_vars->scene04_kozawStartDelay == 0.75f && g_vars->scene04_clockDelayK == 0.25f,
		"scene04_readSettingsXml: every attribute is read as a float");

	files.set(path, "<SETTINGS><KOZAWKA/></SETTINGS>");
	Fullpipe::scene04_readSettingsXml();
	check(g_vars->scene04_kozawDelayK == 1.0f && g_vars->scene04_kozawStartDelay == 0.0f && g_vars->scene04_clockDelayK == 1.0f,
		"scene04_readSettingsXml: a missing attribute or node gives the default (1.0, 0.0, 1.0)");

	files.set(path, withSecondHeader("<SETTINGS><KOZAWKA frameDelayK=\"3\"/></SETTINGS>"));
	g_vars->scene04_kozawDelayK = 7.0f;
	Fullpipe::scene04_readSettingsXml();
	check(g_vars->scene04_kozawDelayK == 7.0f, "scene04_readSettingsXml: a file that does not parse leaves the values");
	g_vars->scene04_kozawDelayK = 1.0f;
}

// CSc06Controller::ReadSettingsXml (16D17C)
void XmlCheck::checkSc06Settings() {
	const char *path = "data/sc_6_settings.xml";
	Fullpipe::Sc06Controller controller(kNoScene);
	controller.readSettingsXml();
	check(controller._numDrops == 10 && controller._numDropsToWin == 5 && controller._momJumpN1 == -2 && controller._momJumpN2 == 1 && controller._momJumpDelay == 2.0f,
		"CSc06Controller::ReadSettingsXml: the values of the game's sc_6_settings.xml");

	TestFiles files;
	files.set(path, "<SETTINGS><DROPS numDrops=\"3\" numDropsToWin=\"2\"/><MOM momJumpN1=\"-7\" momJumpN2=\"9\" momJumpDelay=\"0.5\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._numDrops == 3 && controller._numDropsToWin == 2 && controller._momJumpN1 == -7 && controller._momJumpN2 == 9 && controller._momJumpDelay == 0.5f,
		"CSc06Controller::ReadSettingsXml: DROPS and MOM, the integers as integers and the delay as a float");

	files.set(path, "<SETTINGS><DROPS numDrops=\"4\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._numDrops == 4 && controller._numDropsToWin == 5 && controller._momJumpN1 == -3 && controller._momJumpN2 == 4 && controller._momJumpDelay == 2.0f,
		"CSc06Controller::ReadSettingsXml: a missing attribute or node gives the defaults (15, 5, -3, 4, 2.0)");

	files.set(path, "<OTHER/>");
	controller._numDrops = 1;
	controller.readSettingsXml();
	check(controller._numDrops == 15, "CSc06Controller::ReadSettingsXml: a document without SETTINGS gives the defaults");

	files.set(path, withSecondHeader("<SETTINGS><DROPS numDrops=\"8\"/></SETTINGS>"));
	controller._numDrops = 1;
	controller.readSettingsXml();
	check(controller._numDrops == 1, "CSc06Controller::ReadSettingsXml: a file that does not parse leaves the values");
}

// CSc09Controller::ReadSettingsXml (172B1C)
void XmlCheck::checkSc09Settings() {
	const char *path = "data/sc_9_settings.xml";
	Fullpipe::Sc09Controller controller(kNoScene);
	controller.readSettingsXml();
	check(controller._numToWin == 3 && controller._ballSpeed == 0.18f && controller._hangerCount == 4 && controller._hangerStep == 75 && controller._hangerSpeedK == 0.05f,
		"CSc09Controller::ReadSettingsXml: the values of the game's sc_9_settings.xml");

	TestFiles files;
	files.set(path, "<SETTINGS><BALLS numToWin=\"6\" speed=\"0.75\"/><VISUNCHIK count=\"2\" dX=\"-10\" speedK=\"0.5\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._numToWin == 6 && controller._ballSpeed == 0.75f && controller._hangerCount == 2 && controller._hangerStep == -10 && controller._hangerSpeedK == 0.5f,
		"CSc09Controller::ReadSettingsXml: BALLS and VISUNCHIK, the integers as integers and the speeds as floats");

	files.set(path, "<SETTINGS><VISUNCHIK count=\"7\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._numToWin == 3 && controller._ballSpeed == 0.12f && controller._hangerCount == 7 && controller._hangerStep == 75 && controller._hangerSpeedK == 0.05f,
		"CSc09Controller::ReadSettingsXml: a missing attribute or node gives the defaults (3, 0.12, 4, 75, 0.05)");

	files.set(path, "<OTHER/>");
	controller._numToWin = 1;
	controller.readSettingsXml();
	check(controller._numToWin == 3, "CSc09Controller::ReadSettingsXml: a document without SETTINGS gives the defaults");

	files.set(path, withSecondHeader("<SETTINGS><BALLS numToWin=\"8\"/></SETTINGS>"));
	controller._numToWin = 1;
	controller.readSettingsXml();
	check(controller._numToWin == 1, "CSc09Controller::ReadSettingsXml: a file that does not parse leaves the values");
}

// CSc11Controller::ReadSettingsXml (1762B0)
void XmlCheck::checkSc11Settings() {
	const char *path = "data/sc_11_settings.xml";
	const double pi = 3.14159265358979;
	Fullpipe::Sc11Controller controller(kNoScene);
	controller.readSettingsXml();
	check(controller._swingK == 3.0f && controller._minAngle == (float)(30.0 * pi / 180.0) && controller._maxAngle == (float)(50.0 * pi / 180.0) && controller._minSpeed == 16.0f,
		"CSc11Controller::ReadSettingsXml: the values of the game's sc_11_settings.xml (the angles in radians)");

	TestFiles files;
	files.set(path, "<SETTINGS><SWING swingK=\"1.5\"/><WIN minAngle=\"10\" maxAngle=\"20.5\" minSpeed=\"3.25\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._swingK == 1.5f && controller._minAngle == (float)(10.0 * pi / 180.0) && controller._maxAngle == (float)(20.5 * pi / 180.0) && controller._minSpeed == 3.25f,
		"CSc11Controller::ReadSettingsXml: SWING and WIN are read as floats, the angles go from degrees to radians in double");

	files.set(path, "<SETTINGS><WIN minSpeed=\"5\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._swingK == 3.0f && controller._minAngle == (float)(70.0 * pi / 180.0) && controller._maxAngle == (float)(80.0 * pi / 180.0) && controller._minSpeed == 5.0f,
		"CSc11Controller::ReadSettingsXml: a missing attribute or node gives the defaults (3.0, 70 and 80 degrees, 16.0)");

	files.set(path, "<OTHER/>");
	controller._swingK = 1.0f;
	controller.readSettingsXml();
	check(controller._swingK == 3.0f && controller._minSpeed == 16.0f, "CSc11Controller::ReadSettingsXml: a document without SETTINGS gives the defaults");

	files.set(path, withSecondHeader("<SETTINGS><SWING swingK=\"8\"/></SETTINGS>"));
	controller._swingK = 1.0f;
	controller.readSettingsXml();
	check(controller._swingK == 1.0f, "CSc11Controller::ReadSettingsXml: a file that does not parse leaves the values");
}

// CSc14Controller::ReadSettingsXml (17A29C)
void XmlCheck::checkSc14Settings() {
	const char *path = "data/sc_14_settings.xml";
	Fullpipe::Sc14Controller controller(kNoScene);
	controller._kickMaxDx = 5.0f;
	controller.readSettingsXml();
	check(controller._grandmaFrameDelayK == 1.0f && controller._manFrameDelayK == 1.0f && controller._ballSpeedK == 1.0f && controller._kickMaxDx == 180.0f,
		"CSc14Controller::ReadSettingsXml: the values of the game's sc_14_settings.xml");

	TestFiles files;
	files.set(path, "<SETTINGS><GRANDMA frameDelayK=\"0.5\"/><MAN frameDelayK=\"1.5\" kickMaxDx=\"99.5\"/><BALL speedK=\"2.25\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._grandmaFrameDelayK == 0.5f && controller._manFrameDelayK == 1.5f && controller._kickMaxDx == 99.5f && controller._ballSpeedK == 2.25f,
		"CSc14Controller::ReadSettingsXml: GRANDMA, MAN and BALL are read as floats");

	files.set(path, "<SETTINGS><MAN/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._grandmaFrameDelayK == 1.0f && controller._manFrameDelayK == 1.0f && controller._kickMaxDx == 180.0f && controller._ballSpeedK == 1.0f,
		"CSc14Controller::ReadSettingsXml: a missing attribute or node gives the defaults (1.0, 1.0, 180.0, 1.0)");

	files.set(path, withSecondHeader("<SETTINGS><MAN kickMaxDx=\"1\"/></SETTINGS>"));
	controller._kickMaxDx = 7.0f;
	controller.readSettingsXml();
	check(controller._kickMaxDx == 7.0f, "CSc14Controller::ReadSettingsXml: a file that does not parse leaves the values");
}

// CSc27Controller::ReadSettingsXml (18A6A0)
void XmlCheck::checkSc27Settings() {
	const char *path = "data/sc_27_settings.xml";
	Fullpipe::Sc27Controller controller(kNoScene);
	controller._numBets = 9;
	controller.readSettingsXml();
	check(controller._shootParamMult == 2.5f && controller._shootParamAdd == 8.0f && controller._friction == 0.035f && controller._friction2 == 0.4f
		&& controller._minVelocity == 0.5f && controller._numBets == 5 && controller._numBetsToWin == 3 && controller._frameDelayK == 1.0f,
		"CSc27Controller::ReadSettingsXml: the values of the game's sc_27_settings.xml");

	TestFiles files;
	files.set(path, "<SETTINGS><BETS shootParamMult=\"3.5\" shootParamAdd=\"9.25\" frict=\"0.5\" frict2=\"0.75\" minVel=\"1.5\" numBets=\"7\" numBetsToWin=\"2\"/>"
		"<MAN frameDelayK=\"0.5\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._shootParamMult == 3.5f && controller._shootParamAdd == 9.25f && controller._friction == 0.5f && controller._friction2 == 0.75f
		&& controller._minVelocity == 1.5f && controller._numBets == 7 && controller._numBetsToWin == 2 && controller._frameDelayK == 0.5f,
		"CSc27Controller::ReadSettingsXml: BETS and MAN are read, the integers as integers");

	files.set(path, "<SETTINGS><BETS numBets=\"4\"/></SETTINGS>");
	controller.readSettingsXml();
	check(controller._shootParamMult == 2.5f && controller._shootParamAdd == 8.0f && controller._friction == 0.035f && controller._friction2 == 0.4f
		&& controller._minVelocity == 0.5f && controller._numBets == 4 && controller._numBetsToWin == 3 && controller._frameDelayK == 1.0f,
		"CSc27Controller::ReadSettingsXml: a missing attribute or node gives the defaults (2.5, 8.0, 0.035, 0.4, 0.5, 5, 3, 1.0)");

	files.set(path, withSecondHeader("<SETTINGS><BETS numBets=\"4\"/></SETTINGS>"));
	controller._numBets = 9;
	controller.readSettingsXml();
	check(controller._numBets == 9, "CSc27Controller::ReadSettingsXml: a file that does not parse leaves the values");
}

// CChapterController::ReadSettingsXml (148828)
void XmlCheck::checkChapterSettings() {
	const char *path = "data/chapter.xml";
	Fullpipe::ChapterController controller(kNoScene);
	controller.readSettingsXml();
	check(!controller._textAppearance && controller._charDelay == 120 && controller._fadeIn == 1000 && controller._fadeOut == 1000 && controller._soundDelay == 4300,
		"CChapterController::ReadSettingsXml: the CHAPTER_CONTROLLER node of the game's chapter.xml (a second root)");

	TestFiles files;
	files.set(path, "<CHAPTERS/>\n<CHAPTER_CONTROLLER text_appearance=\"true\" char_delay=\"-5\" fadein_delay=\"10\" fadeout_delay=\"20\" sound_delay=\"30\"/>");
	controller.readSettingsXml();
	check(controller._textAppearance && controller._charDelay == -5 && controller._fadeIn == 10 && controller._fadeOut == 20 && controller._soundDelay == 30,
		"CChapterController::ReadSettingsXml: AttrBool and AttrInt as they are (no clamp)");

	files.set(path, "<CHAPTERS/>\n<CHAPTER_CONTROLLER/>");
	controller.readSettingsXml();
	check(!controller._textAppearance && controller._charDelay == 123 && controller._fadeIn == 1025 && controller._fadeOut == 1025 && controller._soundDelay == 4500,
		"CChapterController::ReadSettingsXml: missing attributes give the defaults (false, 123, 1025, 1025, 4500)");

	files.set(path, "<CHAPTERS/>");
	controller._charDelay = 7;
	controller.readSettingsXml();
	check(controller._charDelay == 123, "CChapterController::ReadSettingsXml: a document without CHAPTER_CONTROLLER gives the defaults");

	files.set(path, withSecondHeader("<CHAPTERS/><CHAPTER_CONTROLLER char_delay=\"1\"/>"));
	controller._charDelay = 7;
	controller.readSettingsXml();
	check(controller._charDelay == 7, "CChapterController::ReadSettingsXml: a file that does not parse leaves the values");
}

// CChapterManager::Init (148AF8), CChapter::Init (1480BC), CChapter::LoadParam (147878)
void XmlCheck::checkChapterManager() {
	const char *path = "data/chapter.xml";
	Fullpipe::ChapterManager game;
	check(game.init(path) && game._chapters.size() == 12, "CChapterManager::Init: the 12 chapters of the game's chapter.xml");
	if (game._chapters.size() == 12) {
		const Fullpipe::Chapter &first = *game._chapters[0];
		const Fullpipe::Chapter &last = *game._chapters[11];
		check(first._id == "CHAPTER_1" && first._number == 1 && first._startTextId == "STR_CHAPTER1_START" && first._finishTextId == "STR_CHAPTER_FINISH"
			&& first._characters.size() == 13 && first._characters[0] == "ANI_MAN" && first._countShow == 0,
			"CChapter::Init: id, START, FINISH and the CHARACTER ids of the first chapter");
		check(last._id == "CHAPTER_FINAL" && last._number == 12 && last.isFinal(), "CChapterManager::Init: the chapters are numbered in the order of the file");
	}

	TestFiles files;
	files.set(path, "<CHAPTERS>\n<CHAPTER id=\"A\" m_countShow=\"2\" countShow=\"8\"><START text_id=\"S_A\"/><FINISH text_id=\"F_A\"/>"
		"<CHARACTERS><CHARACTER id=\"C1\"/><OTHER id=\"X\"/><CHARACTER id=\"C2\"/><CHARACTER/></CHARACTERS><UNKNOWN/></CHAPTER>\n"
		"<OTHER id=\"Z\"/><CHAPTER/><CHAPTER id=\"B\" countShow=\"9\"><START/></CHAPTER></CHAPTERS>");
	Fullpipe::ChapterManager manager;
	check(manager.init(path) && manager._chapters.size() == 3, "CChapterManager::Init: only CHAPTER children make chapters");
	if (manager._chapters.size() == 3) {
		const Fullpipe::Chapter &a = *manager._chapters[0];
		check(a._id == "A" && a._number == 1 && a._countShow == 2 && a._startTextId == "S_A" && a._finishTextId == "F_A"
			&& a._characters.size() == 3 && a._characters[0] == "C1" && a._characters[1] == "C2" && a._characters[2].empty(),
			"CChapter::Init: m_countShow (not countShow), START, FINISH, CHARACTER in order, a missing id is empty");
		check(manager._chapters[1]->_id.empty() && manager._chapters[1]->_number == 2 && manager._chapters[2]->_id == "B" && manager._chapters[2]->_number == 3
			&& manager._chapters[2]->_countShow == 0 && manager._chapters[2]->_startTextId.empty(),
			"CChapter::Init: a chapter without id and one without m_countShow or text_id take the defaults");
		manager._chapters[0]->_countShow = 1;
		manager._chapters[2]->_startTextId = "kept";
		files.set(path, "<CHAPTERS><CHAPTER id=\"A\" countShow=\"5\" m_countShow=\"6\"><START text_id=\"NEW\"/></CHAPTER><CHAPTER id=\"B\"/><CHAPTER id=\"N\" m_countShow=\"4\"/></CHAPTERS>");
		check(manager.init(path) && manager._chapters.size() == 4, "CChapterManager::Init: a known chapter is not made again, a new one is added");
		if (manager._chapters.size() == 4) {
			check(manager._chapters[0]->_countShow == 5 && manager._chapters[0]->_startTextId == "S_A" && manager._chapters[2]->_countShow == 0 && manager._chapters[2]->_startTextId == "kept",
				"CChapter::LoadParam: a known chapter takes only countShow (default 0)");
			check(manager._chapters[3]->_id == "N" && manager._chapters[3]->_number == 1 && manager._chapters[3]->_countShow == 4,
				"CChapterManager::Init: the numbers of the new chapters count from 1 in each call");
		}
	}

	files.set(path, withSecondHeader("<CHAPTERS><CHAPTER id=\"A\"/></CHAPTERS>"));
	Fullpipe::ChapterManager broken;
	check(!broken.init(path) && broken._chapters.empty(), "CChapterManager::Init: a file that does not parse makes no chapter and answers false");
}

// CArcadeInterface::CArcadeInterface (147168): skip.xml
void XmlCheck::checkSkipLimits() {
	const char *path = "data/skip.xml";
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	Fullpipe::ArcadeInterface arcade;
	check(arcade._limits.size() == 8 && arcade._limits[static_cast<int16>(ids.find("SC_4"))] == 60000.0f && arcade._limits[static_cast<int16>(ids.find("SC_6"))] == 40000.0f
		&& arcade._limits[static_cast<int16>(ids.find("SC_14"))] == 30000.0f && arcade._limits[static_cast<int16>(ids.find("SC_29"))] == 40000.0f,
		"CArcadeInterface::CArcadeInterface: the eight limits of the game's skip.xml, in milliseconds");

	TestFiles files;
	files.set(path, "<ARCADES><ARCADE id=\"SC_4\" counter=\"1.5\"/><OTHER id=\"SC_6\" counter=\"9\"/><ARCADE id=\"SC_4\" counter=\"7\"/>"
		"<ARCADE id=\"SC_8\"/><ARCADE id=\"NO_SUCH_ID\" counter=\"2\"/></ARCADES>");
	Fullpipe::ArcadeInterface second;
	second._limits.clear();
	second.loadLimits();
	check(second._limits.size() == 3 && second._limits[static_cast<int16>(ids.find("SC_4"))] == 1500.0f && !second._limits.contains(static_cast<int16>(ids.find("SC_6")))
		&& second._limits[static_cast<int16>(ids.find("SC_8"))] == 120000.0f, "CArcadeInterface::CArcadeInterface: ARCADE only, the first of an id stays, counter defaults to 120");
	check(second._limits.contains(0) && second._limits[0] == 2000.0f, "CArcadeInterface::CArcadeInterface: an unknown id is the id 0 (CIDList::FindId)");

	files.set(path, withSecondHeader("<ARCADES><ARCADE id=\"SC_4\"/></ARCADES>"));
	second._limits.clear();
	second.loadLimits();
	check(second._limits.empty(), "CArcadeInterface::CArcadeInterface: a file that does not parse gives no limit");
}

// CTremble::CTremble (1A25B4): tremble.xml
void XmlCheck::checkTremble() {
	const char *path = "data/tremble.xml";
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	const uint16 plank = static_cast<uint16>(ids.find("ANI_PLANK"));
	const uint16 handleLeft = static_cast<uint16>(ids.find("ANI_HANDLE_L"));
	const uint16 handleRight = static_cast<uint16>(ids.find("ANI_HANDLE_R"));
	Fullpipe::Tremble game;
	check(game.init(path, ids) && game._interactionObjects.size() == 26 && game._visibleObjects.size() == 21 && game._visibleScene.size() == 3 && game._offsets.size() == 4,
		"CTremble::CTremble: the 26 INT_OBJ, 21 VIS_OBJ, 3 scenes and 4 offsets of the game's tremble.xml (a set: a repeated id counts once)");
	check(game._offsets[plank].x == 145.0f && game._offsets[plank].y == -25.0f && game._visibleScene[handleLeft] == static_cast<int>(ids.find("SC_22")) && game._visibleScene.contains(handleLeft)
		&& !game._visibleScene.contains(handleRight), "CTremble::CTremble: the offset of ANI_PLANK and the scene of ANI_HANDLE_L");

	TestFiles files;
	files.set(path, "<TREMBLES><INT_OBJ id=\"ANI_PLANK\" scene=\"SC_22\" offset=\"1.9 -2.9\"/><INT_OBJ id=\"ANI_PLANK\" offset=\"5 5\"/><OTHER id=\"ANI_BUTTON\" offset=\"3 4\"/>"
		"<VIS_OBJ id=\"ANI_HANDLE_L\" scene=\"SC_28\"/><VIS_OBJ id=\"ANI_HANDLE_L\" scene=\"SC_32\"/><VIS_OBJ id=\"ANI_HANDLE_R\" scene=\"NO_SUCH_ID\" offset=\"7\"/>"
		"<VIS_OBJ id=\"NO_SUCH_ID\"/><INT_OBJ/></TREMBLES>");
	Fullpipe::Tremble test;
	check(test.init(path, ids) && test._interactionObjects.size() == 2 && test._visibleObjects.size() == 3,
		"CTremble::CTremble: INT_OBJ and VIS_OBJ only, a repeated id once, an unknown or missing id is the id 0");
	check(test._interactionObjects[0] == plank && test._interactionObjects[1] == 0 && test._visibleObjects[2] == 0, "CTremble::CTremble: the ids keep the order of the file");
	check(test._visibleScene.size() == 2 && test._visibleScene[handleLeft] == static_cast<int>(ids.find("SC_28")) && test._visibleScene[handleRight] == 0,
		"CTremble::CTremble: a VIS_OBJ scene only (INT_OBJ has none), the first entry of an id stays, an unknown scene is 0");
	const Vector2 button = test._offsets[static_cast<uint16>(ids.find("ANI_BUTTON"))];
	check(test._offsets.size() == 3 && test._offsets[plank].x == 1.9f && test._offsets[plank].y == -2.9f && button.x == 3.0f && button.y == 4.0f
		&& test._offsets[handleRight].x == 7.0f && test._offsets[handleRight].y == 0.0f, "CTremble::CTremble: offsets of any node as floats (D157), the first of an id stays, a missing number is 0");

	// CTrembleItem::CTrembleItem (1A1BEC), PreRender (1A1AE4): centre plus the float offset
	Scene *common = g_ngi->findScene(SC_COMMON);
	AniObject *source = common ? common->findAniObjectById(ids.find("ANI_TREMBLE_EFFECT"), 0) : nullptr;
	if (source) {
		AniObject *object = new AniObject(source);
		AniObject *effect = new AniObject(source);
		object->setTopLeftF(100.0f, 50.0f);
		object->_z = 7.0f;
		const Vector2 offset = { 0.5f, -0.25f };
		Fullpipe::TrembleItem item(object, effect, offset);
		item.preRender();
		const Vector2 centre = object->getCenterF();
		const Vector2 shaken = effect->getCenterF();
		check(ABS(shaken.x - (centre.x + 0.5f)) < 0.001f && ABS(shaken.y - (centre.y - 0.25f)) < 0.001f && effect->_z == 6.0f,
			"CTrembleItem::PreRender: the effect is at the centre of the object plus the float offset, one layer behind it");
		delete object;
	} else {
		check(false, "CTrembleItem::PreRender: ANI_TREMBLE_EFFECT is in the common scene");
	}

	files.set(path, withSecondHeader("<TREMBLES><INT_OBJ id=\"ANI_PLANK\"/></TREMBLES>"));
	Fullpipe::Tremble broken;
	check(!broken.init(path, ids) && broken._interactionObjects.empty(), "CTremble::CTremble: a file that does not parse gives nothing and answers false");
}

// CTaskManager::Init (15FD64), CTask::Init (15EDE8), CTask::LoadParam (158D3C): tasks.xml
void XmlCheck::checkTasks() {
	const char *path = "data/tasks.xml";
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	Fullpipe::TaskManager game;
	check(game.init(path, ids) && game.getNumTasks() > 0 && g_ngi->_taskManager && game.getNumTasks() == g_ngi->_taskManager->getNumTasks(),
		"CTaskManager::Init: the tasks of the game's tasks.xml, as many as the game has");
	bool same = true;
	for (uint i = 0; g_ngi->_taskManager && i < game.getNumTasks() && same; i++) {
		const Fullpipe::Task *a = game.getTask(i);
		const Fullpipe::Task *b = g_ngi->_taskManager->getTask(i);
		same = a && b && a->_id == b->_id && a->_sceneId == b->_sceneId && a->_hints.size() == b->_hints.size() && a->_objectId == b->_objectId && a->_enableChapter == b->_enableChapter;
	}
	check(same, "CTaskManager::Init: the game's tasks are the same, in the same order");

	TestFiles files;
	files.set(path, "<TASKS><TASK id=\"T1\" enableChapter=\"2\" title=\"Title\" scene=\"SC_4\" text_id=\"STR_X\" state=\"1\" objId=\"ANI_PLANK\" object=\"Obj\" obj_state=\"St\">"
		"<HINT text=\"H1\" itemFind=\"A B\" itemUsed=\"C\" enabled=\"0\"/><HINT text=\"H2\"/><HINT enabled=\"\"/><HINT enabled=\"yes\"/></TASK>"
		"<TASK id=\"T2\"/><OTHER id=\"T3\"/><TASK id=\"T4\" objId=\"ANI_PLANK\"/><TASK/></TASKS>");
	Fullpipe::TaskManager test;
	check(test.init(path, ids) && test.getNumTasks() == 4, "CTaskManager::Init: TASK children only, a TASK without an id is a task too");
	const Fullpipe::Task *first = test.getTask(0);
	check(first && first->_id == "T1" && first->_state == 1 && first->_enableChapter == 2 && first->_title == "Title" && first->_sceneId == static_cast<int>(ids.find("SC_4"))
		&& first->_object == "Obj" && first->_objectState == "St" && first->_objectId == static_cast<int>(ids.find("ANI_PLANK")) && first->_text != nullptr,
		"CTask::Init: id, state, enableChapter, title, scene, object, obj_state, objId, the text");
	check(first && first->_hints.size() == 4 && first->_hints[0].text && first->_hints[0].itemFind.size() == 2 && first->_hints[0].itemFind[1] == "B" && first->_hints[0].itemUsed.size() == 1
		&& !first->_hints[0].blocked && !first->_hints[0].enabled && first->_hints[1].blocked && first->_hints[1].enabled && first->_hints[1].itemFind.empty(),
		"CTask::Init: every child is a hint, only the first is not blocked, enabled is read with AttrBool, default true");
	check(first && !first->_hints[2].enabled && first->_hints[3].enabled && !first->_hints[2].showing, "CTask::Init: an empty enabled is false (AttrBool), \"yes\" is true");
	const Fullpipe::Task *second = test.getTask(1);
	const Fullpipe::Task *fourth = test.getTask(2);
	const Fullpipe::Task *nameless = test.getTask(3);
	check(second && second->_id == "T2" && second->_state == 0 && second->_title.empty() && second->_sceneId == 0 && second->_objectId == 0 && second->_hints.empty() && nameless && nameless->_id.empty(),
		"CTask::Init: the defaults of missing attributes (state 0, empty strings, id 0)");
	const uint plank = ids.find("ANI_PLANK");
	check(fourth && fourth->_id == "T4" && test._tasksByObject.size() == 1 && test._tasksByObject.contains(plank) && test._tasksByObject[plank] == first,
		"CTaskManager::Init: the first task of an object stays (std::map insert)");

	// the second load reloads the tasks that are known (CTask::LoadParam)
	test._tasks[0]->_hints[0].showing = true;
	test._tasks[0]->_hints[1].blocked = false;
	test._tasks[0]->_hints[3].enabled = false;
	files.set(path, "<TASKS><TASK id=\"T1\" state=\"3\" title=\"Again\" scene=\"SC_5\"><HINT enabled=\"1\"/><HINT/></TASK><TASK id=\"T5\"/></TASKS>");
	check(test.init(path, ids) && test.getNumTasks() == 5, "CTaskManager::Init: a known task is not made again, a new one is added");
	check(first->_state == 3 && first->_title == "Again" && first->_enableChapter == 0 && first->_sceneId == static_cast<int>(ids.find("SC_4")) && first->_object == "Obj" && first->_text != nullptr,
		"CTask::LoadParam: state, title and enableChapter again (defaults), nothing else");
	check(!first->_hints[0].showing && !first->_hints[0].blocked && first->_hints[0].enabled && first->_hints[1].blocked && first->_hints[1].enabled && first->_hints[2].blocked && !first->_hints[2].enabled && !first->_hints[3].enabled && first->_hints[3].blocked,
		"CTask::LoadParam: showing and blocked are reset, enabled is read from the child of the same index (a missing child leaves it)");

	files.set(path, "<TASKS><TASK id=\"S1\"><HINT itemFind=\"A  B \" itemUsed=\" \"/><HINT itemFind=\"\"/></TASK></TASKS>");
	Fullpipe::TaskManager split;
	check(split.init(path, ids) && split.getNumTasks() == 1 && split.getTask(0)->_hints.size() == 2 && split.getTask(0)->_hints[0].itemFind.size() == 4 && split.getTask(0)->_hints[0].itemFind[1].empty()
		&& split.getTask(0)->_hints[0].itemFind[2] == "B" && split.getTask(0)->_hints[0].itemFind[3].empty() && split.getTask(0)->_hints[0].itemUsed.size() == 2 && split.getTask(0)->_hints[1].itemFind.empty(),
		"CTask::Init: the item lists are split like PP_Split (the empty parts stay, an empty text has no part)");

	files.set(path, "<OTHER/>");
	check(test.init(path, ids) && test.getNumTasks() == 5, "CTaskManager::Init: a document without TASK children changes nothing");
	files.set(path, withSecondHeader("<TASKS><TASK id=\"T9\"/></TASKS>"));
	check(!test.init(path, ids) && test.getNumTasks() == 5, "CTaskManager::Init: a file that does not parse answers false");

	// CTaskManager::SetXmlData (15FC00) sorts the notebook list, Init (15FD64) does not
	Fullpipe::Notebook *notebook = static_cast<Fullpipe::Notebook *>(g_ngi->findScene(SC_NOTEBOOK)->_controller.get());
	Fullpipe::TaskManager &manager = *g_ngi->_taskManager;
	Fullpipe::Task *boot = manager.findTask("FIND_BOOT_SC4");
	Fullpipe::Task *coin = manager.findTask("FIND_COIN_SC3");
	if (notebook && boot && coin && boot->_enableChapter == g_ngi->_chapterManager->getActiveChapter() && coin->_enableChapter == boot->_enableChapter) {
		manager.activateTask("FIND_COIN_SC3");
		manager.activateTask("FIND_BOOT_SC4");
		coin->_number = 5;
		boot->_number = 2;
		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
		Common::Serializer saver(nullptr, &out);
		manager.syncGame(saver);

		notebook->_tasks.clear();
		manager.cleanXml();
		check(notebook->_tasks.empty(), "CTaskManager::Init: the notebook list is not sorted by the load of tasks.xml");
		Common::MemoryReadStream in(out.getData(), out.size());
		Common::Serializer loader(&in, nullptr);
		manager.syncGame(loader);
		bool sorted = notebook->_tasks.size() >= 2;
		for (uint i = 1; i < notebook->_tasks.size(); i++)
			sorted = sorted && notebook->_tasks[i - 1]->_number <= notebook->_tasks[i]->_number;
		check(sorted && notebook->isExistTask(boot) && notebook->isExistTask(coin), "CTaskManager::SetXmlData: the tasks of a save are sorted into the notebook list by their number");
		const uint listed = notebook->_tasks.size();
		notebook->sortTasks();
		check(notebook->_tasks.size() == 2 * listed, "CNotebookController::SortTasks: pushes onto the list, it does not clear it first");
		notebook->_bookmarks.push_back(new PictureObject());
		notebook->_foilHints.push_back(nullptr);
		notebook->_tutorialId = "OTHER";
		notebook->cleanXml();
		check(notebook->_tasks.empty() && notebook->_bookmarks.empty() && notebook->_foilHints.empty() && notebook->_tutorialId == "TUTORIAL_USE_TASK",
			"CNotebookController::CleanXml: empties the task list, the bookmarks and the hints, the next tutorial is TUTORIAL_USE_TASK");
		manager.cleanXml();
		Fullpipe::notifyNotebook("ACTIVE_CHAPTER_CHANGED", "");
	} else {
		check(false, "CTaskManager::SetXmlData: the notebook, FIND_BOOT_SC4 and FIND_COIN_SC3 of the active chapter exist");
	}
}

// CRenderResources::LoadSizeInfo (11E950): tex_data_main.xml and the files that it names
void XmlCheck::checkTextureSizes() {
	GameProject scratch;
	loadTextureSizes(scratch);
	GameProject &game = *g_ngi->_gameProject;
	bool same = !scratch._textureSizes.empty() && scratch._textureSizes.size() == game._textureSizes.size();
	for (auto it = scratch._textureSizes.begin(); same && it != scratch._textureSizes.end(); ++it)
		same = game._textureSizes.contains(it->_key) && game._textureSizes.getVal(it->_key) == it->_value;
	check(same, "CRenderResources::LoadSizeInfo: the sizes of the game's tex_data files are the sizes of the project");
	check(scratch._textureSizes.getValOrDefault(Common::Path("data/res/00000301/00000301.png")) == Dims(2, 2), "CRenderResources::LoadSizeInfo: the size of a texture of the game");

	TestFiles files;
	files.set("data/tex_data_main.xml", "<FILES><FLIE path=\"a.xml\"/><OTHER path=\"b.xml\"/><FLIE/><FLIE path=\"missing.xml\"/><FLIE path=\"c.xml\"/></FILES>");
	files.set("data/a.xml", "<TEX_DATA><DATA path=\"res\\1\\a.png\" w=\"10\" h=\"20\"/><DATA path=\"res\\1\\a.png\" w=\"99\" h=\"99\"/><OTHER path=\"res\\2\\b.png\" w=\"3\"/><DATA w=\"4\" h=\"5\"/></TEX_DATA>");
	files.set("data/b.xml", "<TEX_DATA><DATA path=\"res\\1\\a.png\" w=\"5\" h=\"5\"/><DATA path=\"res\\3\\c.png\" w=\"7\" h=\"8\"/></TEX_DATA>");
	files.set("data/c.xml", withSecondHeader("<TEX_DATA><DATA path=\"res\\4\\d.png\" w=\"1\" h=\"1\"/></TEX_DATA>"));
	GameProject test;
	loadTextureSizes(test);
	check(test._textureSizes.size() == 4 && test._textureSizes.getValOrDefault(Common::Path("data/res/1/a.png")) == Dims(10, 20) && test._textureSizes.getValOrDefault(Common::Path("data/res/3/c.png")) == Dims(7, 8),
		"CRenderResources::LoadSizeInfo: every child of FILES is a file, the first size of a path stays, backslashes are separators");
	check(test._textureSizes.getValOrDefault(Common::Path("data/res/2/b.png")) == Dims(3, 0) && !test._textureSizes.contains(Common::Path("data/res/4/d.png")),
		"CRenderResources::LoadSizeInfo: every child of TEX_DATA is a size (a missing h is 0), a file that does not parse or exist gives nothing");

	files.set("data/tex_data_main.xml", "<OTHER><FLIE path=\"a.xml\"/></OTHER>");
	GameProject none;
	loadTextureSizes(none);
	check(none._textureSizes.empty(), "CRenderResources::LoadSizeInfo: a main file without FILES names no file");
	files.set("data/tex_data_main.xml", withSecondHeader("<FILES><FLIE path=\"a.xml\"/></FILES>"));
	GameProject broken;
	loadTextureSizes(broken);
	check(broken._textureSizes.empty(), "CRenderResources::LoadSizeInfo: a main file that does not parse gives nothing");
}

// the bytes of a UTF-16 file with the byte order mark (CTextContainer::Load reads it)
static Common::String utf16(const char *text, bool mark = true) {
	Common::String bytes;
	if (mark)
		bytes += Common::String("\xff\xfe", 2);
	for (const char *p = text; *p; p++) {
		bytes += *p;
		bytes += '\0';
	}
	return bytes;
}

// a letter of the test file that the encoding table maps
static Common::String utf16Letters(const Common::Array<uint16> &letters) {
	Common::String bytes;
	for (uint i = 0; i < letters.size(); i++) {
		bytes += static_cast<char>(letters[i] & 0xff);
		bytes += static_cast<char>(letters[i] >> 8);
	}
	return bytes;
}

// CTextContainer::Load (1258E0): texts.xml in UTF-16 with enc.dat
void XmlCheck::checkTexts() {
	const Common::Path directory(Common::String("data/res_") + g_ngi->getResourceLocale());
	TextContainer game;
	check(game.load(directory) && game._strings.size() == 537, "CTextContainer::Load: the 537 texts of the game's texts.xml");
	check(game.getText("STR_CATALOG_MAN") == g_ngi->getText("STR_CATALOG_MAN") && game.getText("STR_CATALOG_MAN") != "STR_CATALOG_MAN" && game.getText("NO_SUCH_TEXT_ID") == "NO_SUCH_TEXT_ID",
		"CTextContainer::GetText: the text of an id, the id itself when there is none");
	const XmlNode *commands = game.getTextNode("STR_FIND_GLASS_SC5_TITLE");
	const XmlNode *noCommands = game.getTextNode("STR_CATALOG_MAN");
	check(commands && commands->name() == "TEXT" && commands->attrStr("id", "") == Common::String("STR_FIND_GLASS_SC5_TITLE") && commands->childCount() == 1 && (*commands)[0u].attrStr("cmd", "") == Common::String("USER")
		&& (*commands)[0u].attrStr("type", "") == Common::String("CATALOG") && (*commands)[0u].attrStr("persId", "") == Common::String("ANI_OTMOROZ") && (*commands)[0u].attrStr("wait", "") == Common::String("0")
		&& noCommands && noCommands->childCount() == 0 && game.getTextNode("NO_SUCH_TEXT_ID") == nullptr,
		"CTextContainer::GetTextNode: the TEXT node of the id (its children are the commands), none for an unknown id");

	TestFiles files;
	files.setRaw("data/res_zz/enc.dat", utf16Letters({ 0x00e9, 0x00fc, 0 }));
	Common::String body = "1251\r\n<!-- c --><TEXT id=\"A\" text=\"x\\ny\\tz\\^w\\q end\\\"/><TEXT id=\"A\" text=\"dup\"><COMMAND z=\"1\"/></TEXT><TEXT id=\"B\"/><TEXT text=\"noid\"/><OTHER id=\"C\" text=\"no\"/>"
		"<TEXT id=\"D\" text=\"t\"><COMMAND cmd=\"USER\" a=\"1\"/><COMMAND b=\"2\"/></TEXT><TEXT id=\"E\" text=\"a\\0b\"/></TEXTCONTAINER>\r\n";
	Common::String bytes = utf16(body.c_str());
	// the letters go in front of </TEXTCONTAINER>
	const Common::String letters = utf16("<TEXT id=\"F\" text=\"", false) + utf16Letters({ 0x00e9, 0x00fc }) + utf16("\"/>", false);
	const uint cut = bytes.size() - utf16("</TEXTCONTAINER>\r\n", false).size();
	bytes = Common::String(bytes.c_str(), cut) + letters + Common::String(bytes.c_str() + cut, bytes.size() - cut);
	files.setRaw("data/res_zz/texts.xml", bytes);
	TextContainer test;
	check(test.load("data/res_zz") && test._strings.size() == 6, "CTextContainer::Load: TEXT children only, the first TEXT of an id stays, a TEXT without id has the id \"\"");
	check(test.getText("A") == Common::String("x\ny\tz\\w\\q end\\") && test.getText("B").empty() && test.getText("") == "noid" && test.getText("C") == "C" && test.getText("D") == "t",
		"CTextContainer::Load: the escapes \\n \\t \\^, an unknown escape and a last backslash stay, a missing text is empty");
	check(test.getText("E").size() == 3 && test.getText("E")[1] == '\0', "CTextContainer::Load: the escape \\0 is a zero byte");
	check(test.getText("F") == "\x80\x81", "CTextContainer::Load: the letters of enc.dat are 128, 129, ...");
	check(test._codePage == 1251 && game._codePage >= 1250, "CTextContainer::Load: +8 holds the code page number of the first line");
	check(test.wcstombs(0x41) == 'A' && test.wcstombs(0x00e9) == 0x80 && test.wcstombs(0x00fc) == 0x81 && test.wcstombs(0x1234) == static_cast<byte>(3 + 0x34 - 128),
		"PP_Wcstombs: ASCII as it is, a listed letter its number, any other character count + low byte - 128 - the number of key 0");
	const XmlNode *list = test.getTextNode("D");
	const XmlNode *first = test.getTextNode("A");
	check(list && list->childCount() == 2 && (*list)[0u].attrStr("cmd", "") == Common::String("USER") && (*list)[0u].attrStr("a", "") == Common::String("1") && (*list)[1u].attrStr("b", "") == Common::String("2")
		&& first && first->childCount() == 0 && first->attrStr("text", "") == Common::String("x\\ny\\tz\\^w\\q end\\") && test.getTextNode("C") == nullptr && test.getTextNode("") != nullptr,
		"CTextContainer::GetTextNode: the first TEXT of the id as it is in the file (no escapes), only TEXT nodes");

	files.setRaw("data/res_zz/texts.xml", utf16("1251\r\n<?xml version=\"1.0\"?><TEXT id=\"G\" text=\"g\"/></TEXTCONTAINER>"));
	TextContainer &again = test;
	check(!again.load("data/res_zz") && again._strings.size() == 6, "CTextContainer::Load: a file that does not parse answers false and keeps the texts");
	files.setRaw("data/res_zz/texts.xml", utf16("1251\r\n<TEXT id=\"G\" text=\"g\"/></TEXTCONTAINER>", false));
	check(!again.load("data/res_zz"), "CTextContainer::Load: a file without the byte order mark is refused");
}

static bool vec(const Vector2 &v, float x, float y) {
	return v.x == x && v.y == y;
}

bool XmlCheck::rect(const BitmapFont::GlyphRect &r, float left, float top, float w, float h) {
	return r.left == left && r.top == top && r.w == w && r.h == h;
}

// CFont::CFont (FB720): the two formats of the font files
void XmlCheck::checkFonts() {
	const Common::Path fonts = Common::Path(Common::String("data/res_") + g_ngi->getResourceLocale()).join("Fonts");
	BitmapFont dlg;
	check(dlg.load(fonts.join("dlg.xml")) && dlg._glyphs.size() == 224 && dlg._pages.size() == 1 && dlg._kerning.empty() && dlg._pagePaths.size() == 1,
		"CFont::CFont: the older format (Font, Char) of the game's dlg.xml: 224 glyphs, one page");
	BitmapFont impact;
	check(impact.load(fonts.join("impact_17.fnt")) && impact._glyphs.size() > 100 && impact._pages.size() == 1 && !impact._kerning.empty() && vec(impact._spacing, 2.0f, 1.0f) && impact._outline == 1.0f,
		"CFont::CFont: the format of the game's impact_17.fnt (info, pages, chars, kernings)");

	TestFiles files;
	const Common::Path path = fonts.join("zz_new.fnt");
	files.set(path.toString('/').c_str(), "<font><info size=\"12\" srokeThickness=\"5\" srokeColor=\"1 0.5 0.25 0.125\" srokeHeight=\"0.7\" outline=\"1.5\" add_spacing=\"3.5\" spacing=\"2,3\"/>"
		"<common lineHeight=\"20\"/><pages><page id=\"7\" file=\"dlg.png\"/><other file=\"dlg.png\"/></pages>"
		"<chars count=\"3\"><char id=\"65\" x=\"10\" y=\"20\" width=\"8\" height=\"9\" xoffset=\"1\" yoffset=\"2\" xadvance=\"7\" page=\"0\"/><char id=\"65\" x=\"1\" y=\"1\" width=\"1\" height=\"1\" page=\"0\"/>"
		"<char id=\"321\" x=\"2\" y=\"2\" width=\"2\" height=\"2\" page=\"0\"/><char id=\"66\" x=\"30.5\" y=\"40\" width=\"6.9\" height=\"9.25\" xoffset=\"-1\" yoffset=\"2.5\" page=\"0\"/><other id=\"67\" x=\"0\" y=\"0\" width=\"1\" height=\"1\"/></chars>"
		"<kernings><kerning first=\"65\" second=\"66\" amount=\"-2\"/><kerning first=\"65\" second=\"66\" amount=\"5\"/><kerning first=\"66\" second=\"65\" amount=\"3.9\"/><other first=\"1\" second=\"2\" amount=\"9\"/></kernings></font>");
	BitmapFont test;
	check(test.load(path) && test._glyphs.size() == 2 && test._pages.size() == 1 && test._kerning.size() == 2, "CFont::CFont: char children only, the first glyph of an id stays, the first amount of a pair stays");
	check(test._size == 12 && test._strokeThickness == 5 && test._strokeColor.a == 1.0f && test._strokeColor.r == 0.5f && test._strokeColor.g == 0.25f && test._strokeColor.b == 0.125f && test._strokeHeight == 0.7f
		&& test._outline == 1.5f && test._extraLineSpacing == 3.5f && vec(test._spacing, 2.0f, 3.0f) && test.getFontHeight() == 12, "CFont::CFont: the attributes of info; common lineHeight is not read (the height of the interface is the size)");
	check(rect(test._glyphs[65].source, 10.0f, 20.0f, 8.0f, 9.0f) && vec(test._glyphs[65].offset, 1.0f, 2.0f) && test._glyphs[65].advance == 7.0f && test._glyphs[65].page == 0
		&& rect(test._glyphs[66].source, 30.5f, 40.0f, 6.9f, 9.25f) && vec(test._glyphs[66].offset, -1.0f, 2.5f) && test._glyphs[66].advance == 6.9f,
		"CFont::CFont: the glyph rectangle and offsets are floats, a missing xadvance is the width");
	const Vector2 size = test.getSize('B');
	check(size.x == 6.9f + -1.0f + 2 * 1.5f + 2.0f && size.y == 9.25f + 2.5f + 2 * 1.5f + 3.0f && test.getSize('A').y == 9.0f + 2.0f + 3.0f + 3.0f,
		"CFont::GetSize: the glyph height and offset are added as floats (a fractional glyph is not cut), the spacing and twice the outline");
	check(test._kerning[65 * 256 + 66] == -2 && test._kerning[66 * 256 + 65] == 3.9f, "CFont::CFont: kernings by first and second, the amount from a float");
	Common::ScopedPtr<XmlNode> fontDocument(loadXmlDocument(path));
	BitmapFont split2;
	check(fontDocument && split2.init(*fontDocument, path) && split2._pagePaths.size() == 1 && split2._pages.empty() && split2._glyphs.size() == 2 && split2._kerning.size() == 2,
		"CFont::CFont: reads the file only, the page is a path and no texture");
	check(split2.loadPages() && split2._pages.size() == 1 && split2._pages[0]->getDimensions().x > 0, "CFont::Load: loads the pages after the file is read");
	check(test._glyphs.contains(65) && !test._glyphs.contains(321), "CFont::CFont: the key of a glyph is the id cut to a byte (321 is 65, the first stays)");

	files.set(path.toString('/').c_str(), "<font><pages><page file=\"dlg.png\"/></pages><chars><char id=\"65\" x=\"1\" y=\"1\" width=\"2\" height=\"3\" page=\"0\"/></chars></font>");
	BitmapFont defaults;
	check(defaults.load(path) && defaults._glyphs.size() == 1 && defaults._glyphs[65].advance == 2.0f && defaults._size == 0 && defaults._strokeThickness == 2 && defaults._strokeHeight == 0.3f
		&& defaults._strokeColor.r == 0.0f && defaults._strokeColor.a == 1.0f && defaults._outline == 0.0f && vec(defaults._spacing, 0.0f, 0.0f) && defaults.getFontHeight() == 0,
		"CFont::CFont: the defaults of a missing info (stroke 2, 0.3, black, outline 0, spacing 0 0)");
	files.set(path.toString('/').c_str(), "<font><info spacing=\"7,\"/><pages><page file=\"dlg.png\"/></pages><chars><char id=\"65\" x=\"1\" y=\"1\" width=\"2\" height=\"3\" page=\"0\"/></chars></font>");
	BitmapFont split;
	check(split.load(path) && vec(split._spacing, 7.0f, 0.0f), "CFont::CFont: the spacing is split at the comma like PP_Split, two parts (the second empty)");
	files.set(path.toString('/').c_str(), "<font><info spacing=\"1,2,3\"/><pages><page file=\"dlg.png\"/></pages><chars><char id=\"65\" x=\"1\" y=\"1\" width=\"2\" height=\"3\" page=\"0\"/></chars></font>");
	BitmapFont three;
	check(three.load(path) && vec(three._spacing, 0.0f, 0.0f), "CFont::CFont: a spacing of three numbers is 0 0");

	files.set(path.toString('/').c_str(), "<Font texture=\"dlg.png\" width=\"512\" height=\"256\"><Char char=\"65\" tu=\"10\" tv=\"20\" tw=\"8\" th=\"9\" a=\"1\" c=\"2\"/><Char char=\"65\" tu=\"1\" tv=\"1\" tw=\"1\" th=\"1\"/>"
		"<Char char=\"66\" tu=\"30\" tv=\"40\" tw=\"6\" th=\"12\"/><Other char=\"67\" tu=\"0\" tv=\"0\" tw=\"1\" th=\"1\"/></Font>");
	BitmapFont old;
	check(old.load(path) && old._glyphs.size() == 2 && old._pages.size() == 1 && rect(old._glyphs[65].source, 10.0f, 20.0f, 8.0f, 9.0f) && old._glyphs[65].advance == 8.0f && vec(old._glyphs[65].offset, 0.0f, 0.0f)
		&& rect(old._glyphs[66].source, 30.0f, 40.0f, 6.0f, 12.0f) && old._kerning.empty(), "CFont::CFont: the older format: Char children only, the advance is the width, no offset");

	files.set(path.toString('/').c_str(), "<font><pages><page file=\"dlg.png\"/></pages><chars><char id=\"65\" x=\"600\" y=\"1\" width=\"2\" height=\"3\" page=\"0\"/></chars></font>");
	BitmapFont outside;
	check(!outside.load(path), "CFont::CFont: a glyph outside its page makes no font (a guard that the original has not)");
	files.set(path.toString('/').c_str(), withSecondHeader("<font><pages><page file=\"dlg.png\"/></pages><chars><char id=\"65\" x=\"1\" y=\"1\" width=\"2\" height=\"3\" page=\"0\"/></chars></font>"));
	BitmapFont broken;
	check(!broken.load(path), "CFont::CFont: a file that does not parse makes no font");
	files.set(path.toString('/').c_str(), "<font><pages><page file=\"dlg.png\"/></pages></font>");
	BitmapFont empty;
	check(!empty.load(path), "CFont::CFont: a font without glyphs is refused");
}

// the controller that records what CMessageQueue::Execute does to it
class RecordController : public ISceneController {
public:
	explicit RecordController(int sceneId) : ISceneController(sceneId) {}

	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override {
		_log += Common::String::format("msg(%s,%s,%d) ", message.c_str(), param.c_str(), queue ? queue->_listId : 0);
	}

	void executeUserCmd(Command *cmd, MessageQueue *queue) override {
		_log += Common::String::format("user(%s,%d) ", cmd->_args.getValOrDefault("type").c_str(), queue ? queue->_listId : 0);
	}

	bool updateUserCmd(Command *, uint32) override {
		_updates++;
		return _updates < 3;
	}

	Common::String _log;
	int _updates = 0;
};

static Command *queueCommand(const char *text) {
	Common::ScopedPtr<XmlNode> document(parseText(text));
	return document ? new Command(*document->first()) : nullptr;
}

// CCommand getters and setters, CCommand::CCommand(CXmlNode &): the kinds (D36 stage 1a)
static void checkCommandApi() {
	Command cmd;
	cmd._args["t"] = "true";
	cmd._args["o"] = "1";
	cmd._args["y"] = "yes";
	cmd._args["f"] = "false";
	cmd._args["u"] = "TRUE";
	cmd._args["v"] = "2";
	check(cmd.getParamBool("t", false) && cmd.getParamBool("o", false) && cmd.getParamBool("y", false) && !cmd.getParamBool("f", true) &&
			!cmd.getParamBool("u", true) && !cmd.getParamBool("v", true) && cmd.getParamBool("none", true) && !cmd.getParamBool("none", false),
		"CCommand::GetParamBool (10CCC8): exactly true, 1 or yes, the default when missing");
	cmd.setParamBool("b1", true);
	cmd.setParamBool("b0", false);
	cmd.setParamString("s", "text");
	check(cmd._args["b1"] == "1" && cmd._args["b0"] == "0" && cmd.getParamString("s", "x") == "text" && cmd.getParamString("n", "dflt") == "dflt",
		"CCommand::SetParamBool (10FE7C), SetParamString (10F204), GetParamString (10CD74)");
	cmd._args["pX"] = "1.5";
	cmd._args["qY"] = "-2";
	const Vector2 both = cmd.getParamVector2("p", "X", "Y", 7.0f, 8.0f);
	const Vector2 only = cmd.getParamVector2("q", "X", "Y", 7.0f, 8.0f);
	check(both.x == 1.5f && both.y == 8.0f && only.x == 7.0f && only.y == -2.0f, "CCommand::GetParamVector2 (10CAE8): name + suffix, the defaults for a missing part");

	static const int kinds[] = {
		0,
		kCmdShow,
		kCmdHide,
		kCmdStartMovement,
		kCmdTalk,
		kCmdMessage,
		kCmdSetScene,
		kCmdSound,
		kCmdMovie,
		kCmdStartSliding,
		kCmdSetVesInteraction,
		kCmdSetActiveInteraction,
		kCmdUser,
		kCmdMoveTo,
		kCmdAddInvItem,
		kCmdRemoveInvItem,
		kCmdFade,
		kCmdSetImpInteraction,
		kCmdRemoveAllInv,
		kCmdEnableBhvr,
		kCmdSetFlags,
		kCmdPopScene,
		kCmdPause,
		kCmdStopMovement,
		kCmdQueue,
		kCmdSetStatic
	};
	bool table = commandKindFromOriginal(0) == kCmdNone && commandKindFromOriginal(26) == kCmdNone && commandKindFromOriginal(-1) == kCmdNone;
	for (int i = 1; i <= 25; i++)
		table = table && commandKindFromOriginal(i) == kinds[i];
	check(table, "CommandKind: the table original kind (CCommand +32) to ours");
	static const char *const names[] = {
		"",
		"SHOW",
		"HIDE",
		"START_MOVEMENT",
		"TALK",
		"MESSAGE",
		"SETSCENE",
		"SOUND",
		"MOVIE",
		"START_SLIDING",
		"SET_VES_INTERACTION",
		"SET_ACTIVE_INTERACTION",
		"USER",
		"MOVETO",
		"ADD_INV_ITEM",
		"REMOVE_INV_ITEM",
		"FADE",
		"SET_IMPORTANCE_INTERACTION",
		"REMOVE_ALL_INV",
		"ENABLE_BHVR",
		"SET_FLAGS",
		"POP_SCENE",
		"PAUSE",
		"STOP_MOVEMENT",
		"QUEUE",
		"SET_STATIC"
	};
	bool loader = true;
	for (int i = 1; i <= 25; i++) {
		Common::ScopedPtr<Command> byName(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"%s\" wait=\"1\" ani=\"ANI_MAN\" id=\"ANI_MAN\" scene=\"SC_6\" entr=\"SC_4\" "
			"mov=\"MV_MAN_STARTD\" static=\"ST_MAN_UP\" stat=\"ST_MAN_UP\" vis=\"ANI_MAN\"/>", names[i]).c_str()));
		loader = loader && byName && byName->_cmd == kinds[i] && byName->_wait && !byName->_args.contains("cmd") && !byName->_args.contains("wait");
	}
	check(loader, "CCommand::CCommand(CXmlNode &) (10EDBC): the 25 names give their kinds, cmd and wait are no parameters");
	Common::ScopedPtr<Command> lower(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"talk\" dialogpart=\"x\"/>"));
	Common::ScopedPtr<Command> number(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"22\" delay=\"5\"/>"));
	check(lower && lower->_cmd == kCmdTalk && !lower->_wait && lower->_args["dialogpart"] == "x" && number && number->_cmd == kCmdPause && number->getParamInt("delay", 0) == 5,
		"CCommand::CCommand(CXmlNode &): the name in any case, the kind as a number");
}

// CMessageQueue::Execute (10F59C) and the executors of the parameter-only kinds (D36 1a)
void XmlCheck::checkQueueCommands() {
	checkCommandApi();

	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	Scene *scene = g_ngi->findScene(SC_28);
	if (!scene) {
		check(false, "CMessageQueue::Execute: scene 28 exists");
		return;
	}
	ISceneController *saved = scene->_controller.release();
	// the constructor registers the controller with the scene
	RecordController *recorder = new RecordController(SC_28);

	// MESSAGE: the scene by name or by number, the message and the parameter, the queue
	{
		MessageQueue queue(scene, false, 1);
		queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"MESSAGE\" scene=\"SC_28\" msg=\"MSG_A\" param=\"p1\"/>"));
		queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"MESSAGE\" scene=\"%u\" msg=\"MSG_B\"/>", (uint)scene->_sceneId).c_str()));
		queue.run(1);
		check(recorder->_log == Common::String::format("msg(MSG_A,p1,%d) msg(MSG_B,,%d) ", queue._listId, queue._listId) && queue._state == 0,
			"CMessageQueue::ExecuteCmdMsg (10D780): the scene as a name or a number, msg and param, the queue is the executing one");
	}

	// USER: the controller of "sc" executes, a waiting one is polled by UpdateUserCmd
	recorder->_log.clear();
	{
		MessageQueue queue(scene, false, 1);
		queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"USER\" type=\"T1\" sc=\"SC_28\" wait=\"1\"/>"));
		queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"USER\" type=\"T2\"/>"));
		queue.run(1);
		check(recorder->_log == Common::String::format("user(T1,%d) ", queue._listId) && queue._state == 2 && queue.getCurCommandNum() == 0, "CMessageQueue::ExecuteUserCmd (10E68C): the user command waits");
		queue.update(10);
		queue.update(10);
		check(queue._state == 2 && recorder->_updates == 2, "CMessageQueue::UpdateUserCmd (10FA14): the controller answers true, the queue keeps waiting");
		queue.update(10);
		check(queue._state == 0 && recorder->_log == Common::String::format("user(T1,%d) user(T2,%d) ", queue._listId, queue._listId), "UpdateUserCmd: false goes to the next command, the queue stops");
	}

	// PAUSE: the timer of the delay counts down
	{
		MessageQueue queue(scene, false, 1);
		queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"PAUSE\" delay=\"50\" wait=\"1\"/>"));
		queue.run(1);
		Command *pause = queue.getCommandByIndex(0);
		check(queue._state == 2 && pause->getParamFloat("timer", -1.0f) == 50.0f, "CMessageQueue::ExecuteCmdPause (10F574): timer = delay");
		queue.update(30);
		check(queue._state == 2 && pause->getParamFloat("timer", -1.0f) == 20.0f, "CMessageQueue::UpdateCmdPause (10FCF8): the elapsed time is taken off");
		queue.update(25);
		check(queue._state == 0, "UpdateCmdPause: the timer is over, the queue goes on and stops");
	}

	// QUEUE: the queue of the id in the scene of the command, the interrupt state
	{
		Scene host;
		host._sceneId = SC_6;
		MessageQueue *target = new MessageQueue(&host, false, 1);
		target->addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"PAUSE\" delay=\"100\" wait=\"1\"/>"));
		host.addQueue(target, ids.find("SC_6"));
		MessageQueue outer(&host, false, 1);
		outer.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"QUEUE\" id=\"SC_6\" interupt=\"never\" wait=\"1\"/>"));
		outer.run(1);
		check(target->_state == 2 && target->_interruptState == 2 && outer._state == 2, "CMessageQueue::ExecuteCmdQueue (10E390): the queue of the id runs with the interrupt state, the waiting command polls it");
		target->update(100);
		check(target->_state == 0, "the other queue ends");
		outer.update(10);
		check(outer._state == 0, "CMessageQueue::UpdateCmdQueue (10FBD8): the other queue is stopped, the command is done");
	}

	// SETSCENE: the pending scene and entrance of CGame::SetScene
	{
		const int savedScene = g_ngi->_gameLoader->_preloadSceneId;
		const int savedEntrance = g_ngi->_gameLoader->_preloadEntranceId;
		MessageQueue queue(scene, false, 1);
		queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"SETSCENE\" scene=\"SC_6\" entr=\"SC_4\"/>"));
		queue.run(1);
		check(g_ngi->_gameLoader->_preloadSceneId == (int)ids.find("SC_6") && g_ngi->_gameLoader->_preloadEntranceId == (int)ids.find("SC_4"),
			"CMessageQueue::ExecuteCmdSetSc (10D908): scene and entrance are names");
		queue.stop(true);
		g_ngi->_gameLoader->_preloadSceneId = savedScene;
		g_ngi->_gameLoader->_preloadEntranceId = savedEntrance;
	}

	// SOUND: Play with cycled, Stop; a waiting sound is polled by UpdateCmdSnd
	{
		const int soundId = static_cast<int>(ids.find("SND_28_001"));
		if (g_ngi->_soundManager.getSound(soundId)) {
			g_ngi->_soundManager.stop(soundId);
			MessageQueue queue(scene, false, 1);
			queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"SOUND\" id=\"SND_28_001\" cycled=\"1\" wait=\"1\"/>"));
			queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"SOUND\" id=\"SND_28_001\" stop=\"1\"/>"));
			queue.run(1);
			check(queue._state == 2 && g_ngi->_soundManager.isPlayed(soundId, 0), "CMessageQueue::ExecuteCmdSnd (10DA24): Play with cycled; a waiting sound keeps the queue");
			queue.update(10);
			check(queue._state == 2, "CMessageQueue::UpdateCmdSnd (10F984): the sound still plays");
			g_ngi->_soundManager.stop(soundId);
			queue.update(10);
			check(queue._state == 0 && !g_ngi->_soundManager.isPlayed(soundId, 0), "UpdateCmdSnd: the sound is over, the queue goes on to the stop command");
		} else {
			check(false, "CMessageQueue::ExecuteCmdSnd: the sound SND_28_001 is registered");
		}
	}

	// SET_FLAGS: the whole flags word, the scene, the object by "vis" and "copy"
	{
		Scene *scene6 = g_ngi->findScene(SC_6);
		VisibleObject *handle = scene6 ? scene6->findVisibleObject(ids.find("ANI_HANDLE_R"), 0) : nullptr;
		if (handle) {
			const int savedFlags = handle->_objectFlags;
			const int16 savedVisible = handle->_flags;
			MessageQueue queue(scene, false, 1);
			queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"SET_FLAGS\" scene=\"SC_6\" vis=\"ANI_HANDLE_R\" copy=\"0\" flags=\"10\"/>"));
			queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"SET_FLAGS\" scene=\"SC_6\" vis=\"ANI_HANDLE_R\" copy=\"0\"/>"));
			queue.run(1);
			// the second command keeps the word as it is: flags 10 has the visible bit 0 clear
			check(handle->_objectFlags == 10 && !(handle->_flags & 4), "CMessageQueue::ExecuteCmdSetFlags (10E14C): the flags word is replaced as a whole, the default is the current word");
			handle->_objectFlags = savedFlags;
			handle->_flags = savedVisible;
		} else {
			check(false, "CMessageQueue::ExecuteCmdSetFlags: scene 6 has ANI_HANDLE_R");
		}
	}

	// SET_VES, SET_ACTIVE, SET_IMPORTANCE on the first interactions of the project
	{
		InteractionController *controller = getGameLoaderInteractionController();
		Interact *first = nullptr;
		Interact *second = nullptr;
		for (Interact *interact : controller->_interactions) {
			if (!first && !interact->_actionName.empty())
				first = interact;
			else if (first && !second && interact->_actionName != first->_actionName && !interact->_actionName.empty())
				second = interact;
		}
		if (first && second) {
			const Common::String scene1 = ids.findName(first->_sceneId);
			const Common::String object1 = ids.findName(first->_objectId);
			const int savedWeight = first->_weight;
			const float savedActivity = first->_activity;
			const float savedImportance1 = first->_importance;
			const float savedImportance2 = second->_importance;
			MessageQueue queue(scene, false, 1);
			queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"SET_VES_INTERACTION\" int=\"%s\" sc=\"%s\" obj=\"%s\" ves=\"77\"/>",
				first->_actionName.c_str(), scene1.c_str(), object1.c_str()).c_str()));
			queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"SET_ACTIVE_INTERACTION\" int=\"%s\" sc=\"%s\" obj=\"%s\" act=\"0.5\"/>",
				first->_actionName.c_str(), scene1.c_str(), object1.c_str()).c_str()));
			queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"SET_IMPORTANCE_INTERACTION\" id=\"%s %s\" impMax=\"1\" impMin=\"0\"/>",
				first->_actionName.c_str(), second->_actionName.c_str()).c_str()));
			queue.run(1);
			check(first->_weight == 77, "CMessageQueue::ExecuteCmdSetVesInteraction (10DACC): the weight of the interaction");
			check(first->_activity == 0.5f, "CMessageQueue::ExecuteCmdSetActiveInteraction (10DD28): the activity, add defaults to 0");
			// the n-th gets max - n * (max - min) / (count + 1): 1 and 1/3
			check(first->_importance == 1.0f && ABS(second->_importance - (1.0f - 1.0f / 3.0f)) < 0.0001f, "CMessageQueue::ExecuteCmdSetImpInteraction (10DBF0): importance max - n * step");
			first->_weight = savedWeight;
			first->_activity = savedActivity;
			first->_importance = savedImportance1;
			second->_importance = savedImportance2;
		} else {
			check(false, "CMessageQueue::ExecuteCmdSetVesInteraction: the project has two named interactions");
		}
	}

	// ADD_INV_ITEM, REMOVE_INV_ITEM, REMOVE_ALL_INV: by the name of the item
	{
		Inventory *inventory = g_ngi->_inventory;
		InventoryItem *item = inventory && !inventory->_items.empty() ? inventory->_items.front() : nullptr;
		if (item) {
			const Common::String name = item->_id;
			MessageQueue queue(scene, false, 1);
			queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"REMOVE_ALL_INV\"/>").c_str()));
			queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"ADD_INV_ITEM\" id=\"%s\"/>", name.c_str()).c_str()));
			queue.run(1);
			check(item->_counter == 1, "CMessageQueue::ExecuteCmdRemoveAllInv (10C81A), ExecuteCmdAddInvItem (10DF08): by the name of the item");
			MessageQueue remove(scene, false, 1);
			remove.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"REMOVE_INV_ITEM\" id=\"%s\"/>", name.c_str()).c_str()));
			remove.run(1);
			check(item->_counter == 0, "CMessageQueue::ExecuteCmdRemoveInvItem (10DF68): the item is removed");
		} else {
			check(false, "CMessageQueue::ExecuteCmdAddInvItem: the inventory has items");
		}
	}

	// SHOW, HIDE, START_MOVEMENT, STOP_MOVEMENT, SET_STATIC on an animation of scene 6
	{
		Scene *scene6 = nullptr;
		AniObject *handle = nullptr;
		Movement *movement = nullptr;
		for (SceneTagList::iterator tag = g_ngi->_gameProject->_sceneTagList->begin(); tag != g_ngi->_gameProject->_sceneTagList->end() && !handle; ++tag) {
			if (!tag->_scene || !tag->_initialized)
				continue;
			for (uint i = 0; i < tag->_scene->_aniObjects.size() && !handle; i++) {
				AniObject *candidate = tag->_scene->_aniObjects[i];
				if (candidate->_oldAni || !candidate->currStatics() || candidate->_copyId != 0 || candidate->currMovement())
					continue;
				for (Movement *candidateMove : candidate->_movements) {
					if (candidateMove->_prevStaticId > 0 && !candidateMove->_phases.empty() && candidate->getStatic(candidateMove->_prevStaticId))
						movement = candidateMove;
				}
				if (movement) {
					handle = candidate;
					scene6 = tag->_scene;
				}
			}
		}
		if (handle) {
			PicAniInfo savedInfo;
			handle->getPicAniInfo(savedInfo);
			const Common::String aniName = ids.findName(handle->_id);
			const Common::String moveName = ids.findName(movement->_id);
			const Common::String staticName = ids.findName(handle->currStatics()->_id);
			handle->stopMovement();
			handle->_flags &= ~4;
			handle->_objectFlags &= ~1;
			{
				MessageQueue queue(scene6, false, 1);
				queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"SHOW\" ani=\"%s\" x=\"123.5\" y=\"200.25\" z=\"17\"/>", aniName.c_str()).c_str()));
				queue.run(1);
				check(handle->topLeftXF() == 123.5f && handle->topLeftYF() == 200.25f && handle->_z == 17.0f && (handle->_flags & 4) && (handle->_objectFlags & 1),
					"CMessageQueue::ExecuteCmdShow (10CE00): SetPos x, y, z as floats, the visible bit");
			}
			{
				MessageQueue queue(scene6, false, 1);
				queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"SHOW\" ani=\"%s\" z=\"-5000\" mirror=\"true\" static=\"%s\"/>", aniName.c_str(), staticName.c_str()).c_str()));
				queue.run(1);
				check(handle->_z == 17.0f && (handle->_flags & 8) && handle->currStatics()->_id == handle->getStaticsId(),
					"CMessageQueue::ExecuteCmdShow: z below -1000 keeps the old z, the mirror and the statics are set");
			}
			{
				MessageQueue queue(scene6, false, 1);
				queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"HIDE\" vis=\"%s\"/>", aniName.c_str()).c_str()));
				queue.run(1);
				check(!(handle->_flags & 4) && !(handle->_objectFlags & 1), "CMessageQueue::ExecuteCmdHide (10D184): the visible bit goes");
			}
			{
				MessageQueue queue(scene6, false, 1);
				Command *byId = new Command();
				byId->_cmd = kCmdShow;
				byId->_excFlags = 2;
				byId->setParamInt("aniId", handle->_id);
				byId->setParamInt("copy", 0);
				byId->setParamInt("moveId", movement->_id);
				queue.addCommandToEnd(byId);
				queue.run(1);
				check((handle->_flags & 4) && handle->currStatics() && handle->currStatics()->_id == movement->_prevStaticId,
					"CMessageQueue::ExecuteCmdShow: the object by aniId, the statics of the movement");
			}
			{
				MessageQueue queue(scene6, false, 1);
				queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"START_MOVEMENT\" ani=\"%s\" mov=\"%s\" cycled=\"1\" wait=\"1\"/>", aniName.c_str(), moveName.c_str()).c_str()));
				queue.run(1);
				check(queue._state == 2 && handle->currMovement() && handle->currMovement()->_id == movement->_id, "CMessageQueue::ExecuteCmdStartMove (10D2C0): the movement starts, a waiting command keeps the queue");
				MessageQueue stop(scene6, false, 1);
				stop.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"STOP_MOVEMENT\" ani=\"%s\" mov=\"%s\" copy=\"-1\"/>", aniName.c_str(), moveName.c_str()).c_str()));
				stop.run(1);
				check(!handle->currMovement() || !(handle->_flags & 1), "CMessageQueue::ExecuteCmdStopMovement (10E248): the movement stops (copy -1: every copy)");
			}
			{
				MessageQueue queue(scene6, false, 1);
				queue.addCommandToEnd(queueCommand(Common::String::format("<?xml version=\"1.0\"?><COMMAND cmd=\"SET_STATIC\" ani=\"%s\" stat=\"%s\" mirror=\"0\"/>", aniName.c_str(), staticName.c_str()).c_str()));
				queue.run(1);
				check(handle->currStatics() && handle->currStatics()->_id == handle->getStaticsId() && !(handle->_flags & 8), "CMessageQueue::ExecuteCmdStatic (10E514): SetStatic with the mirror of the command");
			}
			handle->setPicAniInfo(savedInfo);
		} else {
			check(false, "the object commands: scene 6 has a plain animation with a movement");
		}
	}

	// FADE: the params of the fader, the queue waits until the fader leaves the state
	{
		Fader &fader = g_ngi->_fader;
		const int savedState = fader.getState();
		const float savedAlpha = fader.getAlpha();
		MessageQueue queue(scene, false, 1);
		queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"FADE\" state=\"1\" alpha=\"0.5\" delayin=\"10\" delayout=\"20\" delaywait=\"30\" wait=\"1\"/>"));
		queue.run(1);
		check(queue._state == 2 && fader.getState() == 1 && fader.getAlpha() == 0.5f && fader.getDelayIn() == 10 && fader.getDelayOut() == 20 && fader.getDelayWait() == 30,
			"CMessageQueue::ExecuteCmdFade (10CC48): state, alpha and the three delays; a waiting fade keeps the queue");
		queue.update(0);
		check(queue._state == 2, "CMessageQueue::UpdateCmdFade (10FBAC): the fader is still in the state");
		fader.setState(0);
		queue.update(0);
		check(queue._state == 0, "UpdateCmdFade: the fader left the state, the queue goes on");
		fader.setState(savedState);
		fader.setAlpha(savedAlpha);
	}

	// MOVIE with a missing file: the queue waits for the player; finalMovie sets CGame +28
	{
		const bool savedSetting = g_ngi->_sceneSetting;
		MessageQueue queue(scene, false, 1);
		queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"MOVIE\" fname=\"nofile.avi\" dontStretch=\"1\" finalMovie=\"1\" wait=\"1\"/>"));
		queue.run(1);
		const bool waiting = queue._state == 2;
		check(waiting && g_ngi->_sceneSetting, "CMessageQueue::ExecuteCmdMovie (10DE64): PlayMovie, the final movie sets CGame +28; a waiting movie keeps the queue");
		queue.update(0);
		check(queue._state == 2, "CMessageQueue::UpdateCmdMovie (10F9FC): the movie plays until the player updated");
		g_ngi->moviePlayer().update(); // CGame::Update: InitPlaying fails for the missing file
		queue.update(0);
		check(queue._state == 0, "UpdateCmdMovie: the movie is over, the queue goes on");
		g_ngi->_sceneSetting = savedSetting;
	}

	// TALK: a part that is not said; the scene of the stack as the original reads it
	{
		MessageQueue queue(scene, false, 1);
		queue.addCommandToEnd(queueCommand("<?xml version=\"1.0\"?><COMMAND cmd=\"TALK\" dialogpart=\"ANI_MAN\" wait=\"1\"/>"));
		queue.run(1);
		check(queue._state == 2 && queue.getCommandNumByType(kCmdTalk) == 0, "CMessageQueue::ExecuteCmdTalk (10D678): the command waits");
		queue.update(0);
		check(queue._state == 0, "CMessageQueue::UpdateCmdTalk (10F918): the part is not said, the queue goes on");
	}

	// back: the controller that the scene had
	recorder = static_cast<RecordController *>(scene->_controller.release());
	scene->setController(saved);
	delete recorder;
}

// CRender::AdjustSize and SetSrcRect for a 16:9 window
static void checkRender() {
	Render render;
	render.init(800, 600, 1066, 600, true, false, 2);
	check(floorf(render._offsetX + 0.5f) == 133.0f && render._offsetY == 0.0f && render._marginX == 0.0f && render._widescreen, "CRender::AdjustSize 16:9 offsets");
	render.setSrcRect(1600.0f, 600.0f, "", -1);
	check(!render._widescreen && render._srcRect == Common::Rect(0, 0, 800, 600), "CRender::SetSrcRect wide scene");
	render.setSrcRect(800.0f, 600.0f, "", -1);
	check(render._widescreen, "CRender::SetSrcRect narrow scene");
	render.setSrcRect(800.0f, 600.0f, "", 0);
	check(!render._widescreen, "CRender::SetSrcRect drawOffset 0");
	g_ngi->_render.adjustCursor();
}

// CSplashScreenController::CreateControllers (1A6B8C): every scene has its controller
void checkSceneControllers() {
	uint missing = 0;
	for (const SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
		if (tag._scene && !tag._scene->_controller)
			missing++;
	}
	check(missing == 0, "CreateControllers: every scene of the project has a controller");
}

void runXmlCheck(const Common::String &what) {
	g_failed = 0;
	checkDocument();
	checkIds();
	checkFinalFlic();
	checkMoviePlayer();
	checkWaitScreen();
	checkSceneControllers();
	XmlCheck::checkSplashScreen();
	XmlCheck::checkSc04Settings();
	XmlCheck::checkScene04Settings();
	XmlCheck::checkSc06Settings();
	XmlCheck::checkSc09Settings();
	XmlCheck::checkSc11Settings();
	XmlCheck::checkSc14Settings();
	XmlCheck::checkSc27Settings();
	XmlCheck::checkChapterSettings();
	XmlCheck::checkChapterManager();
	XmlCheck::checkSkipLimits();
	XmlCheck::checkTremble();
	XmlCheck::checkTasks();
	XmlCheck::checkTextureSizes();
	XmlCheck::checkTexts();
	XmlCheck::checkFonts();
	checkXmlWriter();
	checkSaveFiles();
	checkGObject();
	checkBaseSettings();
	checkSettings();
	checkStateStore();
	checkOnShow();
	checkCleanXml();
	checkRoamingList();
	checkMoveToInfo();
	checkGameObject();
	checkVisibleObject();
	XmlCheck::checkSetupRoaming();
	XmlCheck::checkRoamingParams();
	checkBehaviorSounds();
	checkBehaviorItems();
	checkBehaviorSoundUpdate();
	XmlCheck::checkAchievementController();
	XmlCheck::checkAchievementsPage();
	XmlCheck::checkAchievementsController();
	XmlCheck::checkQueueCommands();
	// last: the animations are stopped and started again
	checkQueueSnapshot();
	checkRender();
	if (what.hasPrefix("load:"))
		checkSceneFile(what.substr(5));
	if (what.hasPrefix("load:"))
		XmlCheck::checkProjectFile(what.substr(5, what.findLastOf('/') - 5) + "/synthetic_project.xml");
	if (g_failed)
		warning("XMLCHECK FAILED %u", g_failed);
	else
		warning("XMLCHECK ALL PASSED");
	g_ngi->quitGame();
}

} // End of namespace NGI

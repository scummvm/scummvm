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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/memstream.h"
#include "common/savefile.h"
#include "common/system.h"

#include "graphics/primitives.h"

#include "image/png.h"

#include "engines/nancy/cursor.h"
#include "engines/nancy/enginedata.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/input.h"
#include "engines/nancy/nancy.h"
#include "engines/nancy/puzzledata.h"
#include "engines/nancy/sound.h"

#include "engines/nancy/script/api.h"
#include "engines/nancy/script/graphnode.h"
#include "engines/nancy/script/luabind.h"
#include "engines/nancy/script/luastate.h"
#include "engines/nancy/script/record.h"
#include "engines/nancy/script/records.h"
#include "engines/nancy/script/scenecontext.h"
#include "engines/nancy/script/types.h"

#include "engines/nancy/state/scene.h"

#include "engines/nancy/ui/ndui/button.h"
#include "engines/nancy/ui/ndui/common.h"
#include "engines/nancy/ui/ndui/manager.h"

#ifdef ENABLE_NANCY_V5
#include "engines/nancy/script/v5/gamefunctions.h"
#endif

namespace Nancy {
namespace Script {

// Flags.<name>

// The label of a flag, or -1 when there is none of that name
static int16 findFlag(const Common::String &name) {
	const EVNT *flags = GetEngineData(EVNT);
	if (flags) {
		for (uint i = 0; i < flags->eventFlagNames.size(); ++i) {
			if (flags->eventFlagNames[i].equalsIgnoreCase(name)) {
				return (int16)(EVNT::kFirstEventFlag + i);
			}
		}
	}

	return -1;
}

bool setFlagByName(const Common::String &name, bool value) {
	const int16 label = findFlag(name);
	if (label < 0) {
		return false;
	}

	NancySceneState.setEventFlag(label, value ? g_nancy->_true : g_nancy->_false);
	return true;
}

bool getFlagByName(const Common::String &name, bool &value) {
	const int16 label = findFlag(name);
	if (label < 0) {
		return false;
	}

	// The scripts check Bonus_FL for the content of the Bonus Editions, and set
	// it to false when a new game starts. Nancy22 names it Bonus_Content_FL.
	// From Nancy23 on, a new game also copies it to the flag of the cellphone
	// games, so these are on in games saved before the option was turned on.
	const bool isBonusFlag = name.equalsIgnoreCase("Bonus_FL") || name.equalsIgnoreCase("Bonus_Content_FL") || name.equalsIgnoreCase("Cellphone_Enable_Games_FL");
	if (isBonusFlag && ConfMan.getBool("bonus_edition")) {
		value = true;
		return true;
	}

	value = NancySceneState.getEventFlag(label, g_nancy->_true);
	return true;
}

static int flagsIndex(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);

	bool value = false;
	if (!getFlagByName(name, value)) {
		return luaL_error(L, "Flag \"%s\" referenced but does not exist.", name);
	}

	lua_pushboolean(L, value);
	return 1;
}

static int flagsNewIndex(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);

	if (!setFlagByName(name, lua_toboolean(L, 3) != 0)) {
		return luaL_error(L, "Attempted to set flag \"%s\" but it does not exist.", name);
	}

	return 0;
}

static const luaL_Reg kFlagsFunctions[] = {
	{ "__index", flagsIndex },
	{ "__newindex", flagsNewIndex },
	{ nullptr, nullptr }
};

// VarTable.<name>, the whole numbers scripts keep by name, and from Nancy1New
// on StrTable.<name>, the texts. Nancy1New names them all in its boot scripts.

static void checkTableName(lua_State *L, bool isText, const char *name) {
	if (g_nancy->getGameType() < kGameTypeNancy1New) {
		return;
	}

	const ScriptBootData *boot = GetEngineData(ScriptBootData);
	const ScriptBootData::NameSet &names = isText ? boot->textNames : boot->valueNames;
	if (!names.contains(name)) {
		luaL_error(L, "%s does not have variable %s", isText ? "StrTable" : "VarTable", name);
	}
}

static int varTableIndex(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);
	checkTableName(L, false, name);

	ScriptValueData *values = (ScriptValueData *)NancySceneState.getPuzzleData(ScriptValueData::getTag());
	lua_pushnumber(L, values->values.getValOrDefault(name, 0));
	return 1;
}

static int varTableNewIndex(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);
	const int32 value = (int32)luaL_checknumber(L, 3);
	checkTableName(L, false, name);

	ScriptValueData *values = (ScriptValueData *)NancySceneState.getPuzzleData(ScriptValueData::getTag());
	values->values.setVal(name, value);
	return 0;
}

static const luaL_Reg kVarTableFunctions[] = {
	{ "__index", varTableIndex },
	{ "__newindex", varTableNewIndex },
	{ nullptr, nullptr }
};

static int strTableIndex(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);
	checkTableName(L, true, name);

	ScriptTextData *texts = (ScriptTextData *)NancySceneState.getPuzzleData(ScriptTextData::getTag());
	lua_pushstring(L, texts->texts.getValOrDefault(name).c_str());
	return 1;
}

static int strTableNewIndex(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);
	const char *text = luaL_checkstring(L, 3);
	checkTableName(L, true, name);

	ScriptTextData *texts = (ScriptTextData *)NancySceneState.getPuzzleData(ScriptTextData::getTag());
	texts->texts.setVal(name, text);
	return 0;
}

static const luaL_Reg kStrTableFunctions[] = {
	{ "__index", strTableIndex },
	{ "__newindex", strTableNewIndex },
	{ nullptr, nullptr }
};

// Z, which makes the numbers records are ordered by. Higher is closer to the player;
// both functions can take the number to count from in place of the middle.

static int zCloser(lua_State *L) {
	const double amount = luaL_checknumber(L, 2);
	const double from = lua_gettop(L) >= 3 ? luaL_checknumber(L, 3) : 0.0;
	lua_pushnumber(L, from + amount);
	return 1;
}

static int zFarther(lua_State *L) {
	const double amount = luaL_checknumber(L, 2);
	const double from = lua_gettop(L) >= 3 ? luaL_checknumber(L, 3) : 0.0;
	lua_pushnumber(L, from - amount);
	return 1;
}

static const luaL_Reg kZFunctions[] = {
	{ "__index", indexFunctions },
	{ "Closer", zCloser },
	{ "Farther", zFarther },
	{ nullptr, nullptr }
};

// Cursor.<name>, and the variants of a cursor: Cursor.<name>.hot

static const char *const kCursorIndexType = "ND.CursorIndex";

struct CursorIndex {
	uint type;
	bool isHot;
};

bool testCursor(lua_State *L, int index, uint &cursorType, bool &isHot) {
	const CursorIndex *cursor = (const CursorIndex *)testUserData(L, index, kCursorIndexType);
	if (!cursor) {
		return false;
	}

	cursorType = cursor->type;
	isHot = cursor->isHot;
	return true;
}

void pushCursor(lua_State *L, uint cursorType, bool isHot) {
	CursorIndex cursor;
	cursor.type = cursorType;
	cursor.isHot = isHot;
	pushValue(L, kCursorIndexType, cursor);
}

// What "Cursor.currentInv" is while no item is held
static const uint kNoCursorType = 0xFFFFFFFF;

// Cursor.<name>: one of the cursors of the game or of an item, or what the
// mouse is up to
static int cursorIndex(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);

	if (strcmp(name, "MoveTo") == 0) {
		return indexFunctions(L);
	}

	const int type = g_nancy->_cursor->getCursorTypeByName(name);
	if (type >= 0) {
		pushCursor(L, type, false);
		return 1;
	}

	const INVD *inventory = GetEngineData(INVD);
	if (inventory) {
		for (const INVD::Item &item : inventory->items) {
			if (item.name.equalsIgnoreCase(name)) {
				pushCursor(L, g_nancy->_cursor->getItemCursorType(item.id), false);
				return 1;
			}
		}
	}

	const Common::String key = name;
	if (key == "currentInv") {
		// The cursor of the item that is being held
		const int16 heldItem = NancySceneState.getHeldItem();
		pushCursor(L, heldItem >= 0 ? g_nancy->_cursor->getItemCursorType(heldItem) : kNoCursorType, false);
		return 1;
	}

	if (key == "activePoint") {
		// Where the mouse is in the viewport, while it is in there
		Common::Point32 point;
		if (!SceneContext::getViewportMouse(g_nancy->_input->getInput(), point)) {
			point = Common::Point32(-1, -1);
		}

		pushPoint(L, point);
		return 1;
	}

	if (key == "activeUIPoint") {
		// Where the mouse is on the screen
		pushPoint(L, Common::Point32(g_nancy->_input->getInput().mousePos));
		return 1;
	}

	if (key == "inViewport") {
		Common::Point32 point;
		lua_pushboolean(L, SceneContext::getViewportMouse(g_nancy->_input->getInput(), point));
		return 1;
	}

	return luaL_error(L, "Tried to change the cursor to %s, which is not valid.", name);
}

static int cursorEquals(lua_State *L) {
	const CursorIndex &a = *(const CursorIndex *)checkUserData(L, 1, kCursorIndexType);
	const CursorIndex &b = *(const CursorIndex *)checkUserData(L, 2, kCursorIndexType);
	lua_pushboolean(L, a.type == b.type && a.isHot == b.isHot);
	return 1;
}

static int cursorVariantIndex(lua_State *L) {
	CursorIndex cursor = *(const CursorIndex *)checkUserData(L, 1, kCursorIndexType);
	const Common::String key = luaL_checkstring(L, 2);

	if (key.equalsIgnoreCase("Hot")) {
		cursor.isHot = true;
	} else if (key.equalsIgnoreCase("Regular")) {
		cursor.isHot = false;
	} else {
		lua_pushnil(L);
		return 1;
	}

	pushValue(L, kCursorIndexType, cursor);
	return 1;
}

// Nancy20: "Cursor.currentInv = nil" puts the item that is held back into the
// inventory. Items are only ever put into the hand by Player:AddInventoryItem().
static int cursorNewIndex(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);
	if (strcmp(name, "currentInv") != 0) {
		return luaL_error(L, "Cursor does not have field %s", name);
	}

	if (!lua_isnil(L, 3)) {
		return luaL_error(L, "Inventory cursor is only settable to nil. Use Player:AddInventoryItem(...) to put in hand.");
	}

	NancySceneState.setNoHeldItem();
	return 0;
}

// Cursor:MoveTo(point), Nancy21: puts the mouse at a place in the viewport
static int cursorMoveTo(lua_State *L) {
	Common::Point32 point;
	if (!readPoint(L, 2, point)) {
		return luaL_argerror(L, 2, "expected a point");
	}

	const Common::Rect screen = NancySceneState.getViewport().convertViewportToScreen(Common::Rect(point.x, point.y, point.x + 1, point.y + 1));
	g_nancy->_cursor->warpCursor(Common::Point(screen.left, screen.top));
	return 0;
}

static const luaL_Reg kCursorFunctions[] = {
	{ "__index", cursorIndex },
	{ "__newindex", cursorNewIndex },
	{ "MoveTo", cursorMoveTo },
	{ nullptr, nullptr }
};

static const luaL_Reg kCursorIndexFunctions[] = {
	{ "__index", cursorVariantIndex },
	{ "__eq", cursorEquals },
	{ nullptr, nullptr }
};

// Key.<name>

static const char *const kKeyType = "ND.Key";

struct KeyName {
	const char *name;
	Common::KeyCode key;
};

static const KeyName kKeyNames[] = {
	{ "SPACE", Common::KEYCODE_SPACE },
	{ "END", Common::KEYCODE_END },
	{ "HOME", Common::KEYCODE_HOME },
	{ "PGUP", Common::KEYCODE_PAGEUP },
	{ "PGDOWN", Common::KEYCODE_PAGEDOWN },
	{ "LEFT", Common::KEYCODE_LEFT },
	{ "UP", Common::KEYCODE_UP },
	{ "RIGHT", Common::KEYCODE_RIGHT },
	{ "DOWN", Common::KEYCODE_DOWN },
	{ "INSERT", Common::KEYCODE_INSERT },
	{ "DELETE", Common::KEYCODE_DELETE },
	{ "ESC", Common::KEYCODE_ESCAPE },
	{ "ESCAPE", Common::KEYCODE_ESCAPE },
	{ "RETURN", Common::KEYCODE_RETURN },
	{ "TAB", Common::KEYCODE_TAB },
	{ "CONTROL", Common::KEYCODE_LCTRL },
	{ "CTRL", Common::KEYCODE_LCTRL },
	{ "SHIFT", Common::KEYCODE_LSHIFT },
	{ "BACKSPACE", Common::KEYCODE_BACKSPACE },	// Nancy20
	{ "BACKTICK", Common::KEYCODE_BACKQUOTE },	// Nancy30
	{ "NUMPAD0", Common::KEYCODE_KP0 },
	{ "NUMPAD1", Common::KEYCODE_KP1 },
	{ "NUMPAD2", Common::KEYCODE_KP2 },
	{ "NUMPAD3", Common::KEYCODE_KP3 },
	{ "NUMPAD4", Common::KEYCODE_KP4 },
	{ "NUMPAD5", Common::KEYCODE_KP5 },
	{ "NUMPAD6", Common::KEYCODE_KP6 },
	{ "NUMPAD7", Common::KEYCODE_KP7 },
	{ "NUMPAD8", Common::KEYCODE_KP8 },
	{ "NUMPAD9", Common::KEYCODE_KP9 }
};

void pushKey(lua_State *L, Common::KeyCode key) {
	pushValue(L, kKeyType, (int)key);
}

// Key events pass the named keys as keys, and any other key as a string holding
// the character of its Windows key code: an uppercase letter or a digit. Scripts
// compare with both, e.g. key == "1" or key == Key.numpad1.
void pushKeyEvent(lua_State *L, Common::KeyCode key) {
	for (const KeyName &name : kKeyNames) {
		if (name.key == key) {
			pushKey(L, key);
			return;
		}
	}

	if (Common::isAlnum(key)) {
		const char text[] = { (char)toupper(key), '\0' };
		lua_pushstring(L, text);
		return;
	}

	// The Windows key codes of the other keys aren't known here
	pushKey(L, key);
}

Common::KeyCode checkKey(lua_State *L, int index) {
	return (Common::KeyCode)*(const int *)checkUserData(L, index, kKeyType);
}

static int keyIndex(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);

	for (const KeyName &key : kKeyNames) {
		if (scumm_stricmp(key.name, name) == 0) {
			pushKey(L, key.key);
			return 1;
		}
	}

	lua_pushnil(L);
	return 1;
}

static int keyEquals(lua_State *L) {
	lua_pushboolean(L, checkKey(L, 1) == checkKey(L, 2));
	return 1;
}

static const luaL_Reg kKeyHelperFunctions[] = {
	{ "__index", keyIndex },
	{ nullptr, nullptr }
};

static const luaL_Reg kKeyFunctions[] = {
	{ "__eq", keyEquals },
	{ nullptr, nullptr }
};

// Game

// The two levels the game can be played at
static const uint kDifficultyJunior = 0;
static const uint kDifficultySenior = 2;

// Game:ShowLink(key[, isDirect]), Nancy25: opens the URL in the autotext entry
// for the key in a web browser. Returns whether it was opened. Nancy30 takes
// the key as the URL itself when isDirect is set.
static int gameShowLink(lua_State *L) {
	const char *key = luaL_checkstring(L, 2);

	Common::String url;
	if (lua_gettop(L) > 2 && lua_toboolean(L, 3)) {
		url = key;
	} else if (!findText(key, url)) {
		return luaL_error(L, "Autotext '%s' not found", key);
	}

	lua_pushboolean(L, g_system->hasFeature(OSystem::kFeatureOpenUrl) && g_system->openUrl(url));
	return 1;
}

static int gameIndex(lua_State *L) {
	const Common::String key = luaL_checkstring(L, 2);

	if (key == "ShowLink") {
		lua_pushcfunction(L, gameShowLink);
		return 1;
	}

	// Nancy25: replaces Streams.environment, the environment of the main
	// stream's scene
	if (key == "environment") {
		lua_pushstring(L, NancySceneState.getStreams().getEnvironment().c_str());
		return 1;
	}

	if (key == "difficulty") {
		lua_pushstring(L, NancySceneState.getDifficulty() == kDifficultySenior ? "senior" : "junior");
		return 1;
	}

	// How long the game has been played, as { days, hours, minutes, seconds,
	// totalSeconds }; the seconds have fractions
	if (key == "time") {
		const Time &time = NancySceneState._timers.lastTotalTime;
		lua_createtable(L, 0, 5);
		lua_pushinteger(L, time.getDays());
		lua_setfield(L, -2, "days");
		lua_pushinteger(L, time.getHours());
		lua_setfield(L, -2, "hours");
		lua_pushinteger(L, time.getMinutes());
		lua_setfield(L, -2, "minutes");
		lua_pushnumber(L, (time.getTotalMilliseconds() % 60000) / 1000.0);
		lua_setfield(L, -2, "seconds");
		lua_pushnumber(L, time.getTotalMilliseconds() / 1000.0);
		lua_setfield(L, -2, "totalSeconds");
		return 1;
	}

	// Nancy23: whether the clock of the cell phone shows 12 or 24 hours. The
	// original takes it from ClockFormat in its INI file, which is 12 by default.
	if (key == "hourFormat") {
		lua_pushinteger(L, 12);
		return 1;
	}

	// Nancy22: the name of the saved game that is being loaded, or nil
	if (key == "loadName") {
		const Common::String &name = NancySceneState.getLoadName();
		if (name.empty()) {
			lua_pushnil(L);
		} else {
			lua_pushstring(L, name.c_str());
		}

		return 1;
	}

	// Nancy22: a cheat of the original, toggled with F in its cheat mode, with
	// which a click skips the current line of a conversation. Always off here,
	// since Esc already skips what the characters are saying.
	if (key == "fastConvo") {
		lua_pushboolean(L, false);
		return 1;
	}

	// Nancy20: whether the cheat mode of the original is on, which scripts use
	// for views made for debugging. The console command cheat_mode sets it.
	if (key == "cheatMode") {
		lua_pushboolean(L, NancySceneState.isCheatMode());
		return 1;
	}

	lua_pushnil(L);
	return 1;
}

static int gameNewIndex(lua_State *L) {
	const Common::String key = luaL_checkstring(L, 2);

	if (key != "difficulty") {
		return luaL_error(L, "Game does not have field %s", key.c_str());
	}

	const Common::String value = luaL_checkstring(L, 3);
	if (value == "senior") {
		NancySceneState.setDifficulty(kDifficultySenior);
	} else if (value == "junior") {
		NancySceneState.setDifficulty(kDifficultyJunior);
	} else {
		return luaL_error(L, "difficulty must be set to \"senior\" or \"junior\"");
	}

	return 0;
}

static const luaL_Reg kGameFunctions[] = {
	{ "__index", gameIndex },
	{ "__newindex", gameNewIndex },
	{ nullptr, nullptr }
};

// Draw, for the "Render" functions of the records

static Graphics::ManagedSurface *checkDrawTarget(lua_State *L) {
	Graphics::ManagedSurface *target = getDrawTarget();
	if (!target) {
		luaL_error(L, "Draw can only be used while a record is rendering");
	}

	return target;
}

// The original draws its shapes onto the screen with alpha blending, so shapes
// that overlap add up. Here they go onto a transparent picture that is drawn
// over the screen later, which has to come out the same: a pixel is drawn over
// what the picture has there, and covers as much of it as its alpha says.
// The strings of the backing puzzle in Nancy23 are lines drawn over each other
// in fainter and fainter colors, which wiped out the line below them.
static void blendPixel(Graphics::ManagedSurface &target, int x, int y, uint32 argb) {
	if (x < 0 || y < 0 || x >= target.w || y >= target.h) {
		return;
	}

	const uint srcAlpha = argb >> 24;
	if (srcAlpha == 0) {
		return;
	}

	if (srcAlpha == 255) {
		target.setPixel(x, y, target.format.ARGBToColor(255, (argb >> 16) & 0xFF, (argb >> 8) & 0xFF, argb & 0xFF));
		return;
	}

	uint8 dstAlpha, dstR, dstG, dstB;
	target.format.colorToARGB(target.getPixel(x, y), dstAlpha, dstR, dstG, dstB);

	// How much of the pixel below still shows
	const uint below = dstAlpha * (255 - srcAlpha) / 255;
	const uint alpha = srcAlpha + below;
	const uint r = (((argb >> 16) & 0xFF) * srcAlpha + dstR * below) / alpha;
	const uint g = (((argb >> 8) & 0xFF) * srcAlpha + dstG * below) / alpha;
	const uint b = ((argb & 0xFF) * srcAlpha + dstB * below) / alpha;
	target.setPixel(x, y, target.format.ARGBToColor(alpha, r, g, b));
}

// Lines are drawn a pixel at a time, so that each one gets blended
class BlendedLines : public Graphics::Primitives {
public:
	BlendedLines(Graphics::ManagedSurface &target) : _target(target) {}

	void drawPoint(int x, int y, uint32 color, void *data) override {
		blendPixel(_target, x, y, color);
	}

private:
	Graphics::ManagedSurface &_target;
};

// A place given as a point, a vector or a table with x and y
static void checkDrawPlace(lua_State *L, int index, double &x, double &y) {
	index = absoluteIndex(L, index);
	if (lua_type(L, index) != LUA_TUSERDATA && lua_type(L, index) != LUA_TTABLE) {
		luaL_argerror(L, index, "Parameter must be a Point, a Vector or a table with x and y fields");
	}

	lua_getfield(L, index, "x");
	lua_getfield(L, index, "y");
	if (!lua_isnumber(L, -2) || !lua_isnumber(L, -1)) {
		luaL_argerror(L, index, "Parameter must be a Point, a Vector or a table with x and y fields");
	}

	x = lua_tonumber(L, -2);
	y = lua_tonumber(L, -1);
	lua_pop(L, 2);
}

// Draw:Rect(rect, color)
static int drawRect(lua_State *L) {
	const ScriptRect &rect = checkRect(L, 2);
	const uint32 color = checkColor(L, 3);
	Graphics::ManagedSurface *target = checkDrawTarget(L);

	Common::Rect area = rect.toRect();
	area.clip(Common::Rect(target->w, target->h));
	for (int y = area.top; y < area.bottom; ++y) {
		for (int x = area.left; x < area.right; ++x) {
			blendPixel(*target, x, y, color);
		}
	}

	return 0;
}

// Draw:Line(from, to, color), Nancy20
static int drawLine(lua_State *L) {
	double x0, y0, x1, y1;
	checkDrawPlace(L, 2, x0, y0);
	checkDrawPlace(L, 3, x1, y1);
	const uint32 color = checkColor(L, 4);
	Graphics::ManagedSurface *target = checkDrawTarget(L);

	BlendedLines(*target).drawLine((int)x0, (int)y0, (int)x1, (int)y1, color, nullptr);
	return 0;
}

// Draw:Tri(a, b, c, color[, colorB[, colorC]]), Nancy19: a filled triangle.
// From Nancy20 on, each corner can have a color of its own, and the color goes
// from one corner to the others. The corners given no color take the first one.
static int drawTri(lua_State *L) {
	double x[3], y[3];
	for (int i = 0; i < 3; ++i) {
		checkDrawPlace(L, i + 2, x[i], y[i]);
	}

	uint32 colors[3];
	colors[0] = checkColor(L, 5);
	colors[1] = lua_isnoneornil(L, 6) ? colors[0] : checkColor(L, 6);
	colors[2] = lua_isnoneornil(L, 7) ? colors[0] : checkColor(L, 7);
	Graphics::ManagedSurface *target = checkDrawTarget(L);

	const double area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
	if (area == 0.0) {
		return 0;
	}

	const int minX = MAX<int>(0, (int)floor(MIN(x[0], MIN(x[1], x[2]))));
	const int maxX = MIN<int>(target->w - 1, (int)ceil(MAX(x[0], MAX(x[1], x[2]))));
	const int minY = MAX<int>(0, (int)floor(MIN(y[0], MIN(y[1], y[2]))));
	const int maxY = MIN<int>(target->h - 1, (int)ceil(MAX(y[0], MAX(y[1], y[2]))));

	for (int py = minY; py <= maxY; ++py) {
		for (int px = minX; px <= maxX; ++px) {
			// How much of each corner the middle of the pixel has
			const double cx = px + 0.5;
			const double cy = py + 0.5;
			const double w0 = ((x[1] - cx) * (y[2] - cy) - (x[2] - cx) * (y[1] - cy)) / area;
			const double w1 = ((x[2] - cx) * (y[0] - cy) - (x[0] - cx) * (y[2] - cy)) / area;
			const double w2 = 1.0 - w0 - w1;
			if (w0 < 0.0 || w1 < 0.0 || w2 < 0.0) {
				continue;
			}

			uint32 argb = 0;
			for (int shift = 0; shift < 32; shift += 8) {
				const double channel = w0 * ((colors[0] >> shift) & 0xFF) + w1 * ((colors[1] >> shift) & 0xFF) + w2 * ((colors[2] >> shift) & 0xFF);
				argb |= (uint32)CLIP<int>((int)(channel + 0.5), 0, 255) << shift;
			}

			blendPixel(*target, px, py, argb);
		}
	}

	return 0;
}

// Draw:Circle(circle, color), Nancy20, where the circle is a table with a
// center and a radius. Only the outline is drawn, as a polygon of 19 sides.
static int drawCircle(lua_State *L) {
	static const int kNumPoints = 20;

	luaL_checktype(L, 2, LUA_TTABLE);
	lua_getfield(L, 2, "center");
	lua_getfield(L, 2, "radius");
	if (lua_isnil(L, -2) || !lua_isnumber(L, -1)) {
		return luaL_argerror(L, 2, "Parameter is not a circle (table with center and radius fields)");
	}

	double centerX, centerY;
	checkDrawPlace(L, -2, centerX, centerY);
	const double radius = lua_tonumber(L, -1);
	lua_pop(L, 2);

	const uint32 color = checkColor(L, 3);
	Graphics::ManagedSurface *target = checkDrawTarget(L);
	BlendedLines lines(*target);

	int lastX = 0;
	int lastY = 0;
	for (int i = 0; i < kNumPoints; ++i) {
		const double angle = i / (double)(kNumPoints - 1) * 2.0 * M_PI;
		const int x = (int)(cos(angle) * radius + centerX);
		const int y = (int)(sin(angle) * radius + centerY);
		if (i > 0) {
			lines.drawLine(lastX, lastY, x, y, color, nullptr);
		}

		lastX = x;
		lastY = y;
	}

	return 0;
}

static const luaL_Reg kDrawFunctions[] = {
	{ "__index", indexFunctions },
	{ "Rect", drawRect },
	{ "Line", drawLine },
	{ "Tri", drawTri },
	{ "Circle", drawCircle },
	{ "OVL", drawOverlay },
	{ nullptr, nullptr }
};

#ifdef ENABLE_NANCY_V5
bool pushRecordDrawFunction(lua_State *L, const Common::String &name) {
	// Nancy26's Overrides draw by themselves: this:DrawRect(rect, color)
	if (!name.hasPrefix("Draw")) {
		return false;
	}

	const Common::String shape = name.substr(4);
	for (const luaL_Reg *function = kDrawFunctions; function->name; ++function) {
		if (shape == function->name && shape != "OVL") {
			lua_pushcfunction(L, function->func);
			return true;
		}
	}

	return false;
}
#endif

// Save and Load, which keep what a script hands them in the saved game

enum SavedValueTag {
	kSavedNil		= 0,
	kSavedFalse		= 1,
	kSavedTrue		= 2,
	kSavedNumber	= 3,
	kSavedString	= 4,
	kSavedTable		= 5,
	kSavedRect		= 6
};

static void writeSavedUint32(Common::Array<byte> &out, uint32 value) {
	for (int i = 0; i < 4; ++i) {
		out.push_back((byte)(value >> (8 * i)));
	}
}

static void writeSavedNumber(Common::Array<byte> &out, double number) {
	uint64 bits;
	memcpy(&bits, &number, sizeof(bits));

	out.push_back(kSavedNumber);
	writeSavedUint32(out, (uint32)bits);
	writeSavedUint32(out, (uint32)(bits >> 32));
}

// Packs the value at a stack index. Returns false for what can't be kept.
static bool writeSavedValue(lua_State *L, int index, Common::Array<byte> &out, int depth) {
	index = absoluteIndex(L, index);

	switch (lua_type(L, index)) {
	case LUA_TNIL:
		out.push_back(kSavedNil);
		return true;
	case LUA_TBOOLEAN:
		out.push_back(lua_toboolean(L, index) ? kSavedTrue : kSavedFalse);
		return true;
	case LUA_TNUMBER:
		writeSavedNumber(out, lua_tonumber(L, index));
		return true;
	case LUA_TSTRING: {
		size_t length;
		const char *text = lua_tolstring(L, index, &length);

		out.push_back(kSavedString);
		writeSavedUint32(out, (uint32)length);
		for (size_t i = 0; i < length; ++i) {
			out.push_back((byte)text[i]);
		}

		return true;
	}
	case LUA_TTABLE: {
		// Tables that hold themselves would never end
		if (depth > 16) {
			return false;
		}

		Common::Array<byte> pairs;
		uint32 numPairs = 0;
		bool isValid = true;

		lua_pushnil(L);
		while (lua_next(L, index)) {
			// Copies the key, so reading a number as a string can't confuse lua_next
			lua_pushvalue(L, -2);
			isValid = isValid && writeSavedValue(L, -1, pairs, depth + 1) && writeSavedValue(L, -2, pairs, depth + 1);
			lua_pop(L, 2);
			++numPairs;
		}

		if (!isValid) {
			return false;
		}

		out.push_back(kSavedTable);
		writeSavedUint32(out, numPairs);
		out.push_back(pairs);
		return true;
	}
	case LUA_TUSERDATA: {
		// Up to Nancy25 vectors are tables of their components, which get kept
		// as such: Nancy25's StackingWin_SC reads them back with [1] and [2].
		// The vector objects of Nancy26 are kept the same way.
		ScriptVector vector;
		if (testVector(L, index, vector)) {
			out.push_back(kSavedTable);
			writeSavedUint32(out, (uint32)vector.size);
			for (int i = 0; i < vector.size; ++i) {
				writeSavedNumber(out, i + 1);
				writeSavedNumber(out, vector.v[i]);
			}

			return true;
		}

		// Of the other objects only rects can be kept, e.g. the parts of the
		// screen Nancy23's photo manager gets handed
		const ScriptRect *rect = testRect(L, index);
		if (!rect) {
			return false;
		}

		out.push_back(kSavedRect);
		writeSavedUint32(out, (uint32)rect->left);
		writeSavedUint32(out, (uint32)rect->top);
		writeSavedUint32(out, (uint32)rect->right);
		writeSavedUint32(out, (uint32)rect->bottom);
		return true;
	}
	default:
		return false;
	}
}

static uint32 readSavedUint32(const Common::Array<byte> &in, uint &pos) {
	uint32 value = 0;
	for (int i = 0; i < 4 && pos < in.size(); ++i) {
		value |= (uint32)in[pos++] << (8 * i);
	}

	return value;
}

// Pushes the value packed at a position
static void readSavedValue(lua_State *L, const Common::Array<byte> &in, uint &pos) {
	const byte tag = pos < in.size() ? in[pos++] : (byte)kSavedNil;

	switch (tag) {
	case kSavedFalse:
		lua_pushboolean(L, false);
		break;
	case kSavedTrue:
		lua_pushboolean(L, true);
		break;
	case kSavedNumber: {
		uint64 bits = readSavedUint32(in, pos);
		bits |= (uint64)readSavedUint32(in, pos) << 32;

		double number;
		memcpy(&number, &bits, sizeof(number));
		lua_pushnumber(L, number);
		break;
	}
	case kSavedString: {
		const uint32 length = MIN<uint32>(readSavedUint32(in, pos), in.size() - pos);
		lua_pushlstring(L, (const char *)in.data() + pos, length);
		pos += length;
		break;
	}
	case kSavedTable: {
		const uint32 numPairs = readSavedUint32(in, pos);
		lua_newtable(L);
		luaL_checkstack(L, 4, "saved data is nested too deeply");

		for (uint32 i = 0; i < numPairs && pos < in.size(); ++i) {
			readSavedValue(L, in, pos);
			readSavedValue(L, in, pos);
			if (lua_isnil(L, -2)) {
				lua_pop(L, 2);
			} else {
				lua_rawset(L, -3);
			}
		}

		break;
	}
	case kSavedRect: {
		ScriptRect rect;
		rect.left = (int32)readSavedUint32(in, pos);
		rect.top = (int32)readSavedUint32(in, pos);
		rect.right = (int32)readSavedUint32(in, pos);
		rect.bottom = (int32)readSavedUint32(in, pos);
		pushRect(L, rect);
		break;
	}
	default:
		lua_pushnil(L);
		break;
	}
}

// Save:Data(name, value). A value left out counts as nil: Nancy24's
// SoundSystem_SC forgets to pass one.
static int saveData(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);
	lua_settop(L, 3);

	ScriptSavedData *saved = (ScriptSavedData *)NancySceneState.getPuzzleData(ScriptSavedData::getTag());

	// Saving nil removes the value: Dossier1 looks for a player's name that way.
	// It also deletes a picture the camera took by that name, as the original
	// keeps both in one store: Nancy23's photo manager deletes the pictures it
	// no longer needs this way, and checks that they are gone.
	if (lua_isnil(L, 3)) {
		saved->values.erase(name);
		((ScriptPictureData *)NancySceneState.getPuzzleData(ScriptPictureData::getTag()))->pictures.erase(name);
		return 0;
	}

	Common::Array<byte> packed;
	if (!writeSavedValue(L, 3, packed, 0)) {
		return luaL_error(L, "Save:Data can only save tables, numbers, booleans, strings and nils");
	}

	saved->values.setVal(name, packed);
	return 0;
}

// Load:Data(name), which gives nil for a name nothing was saved under
static int loadData(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);

	ScriptSavedData *saved = (ScriptSavedData *)NancySceneState.getPuzzleData(ScriptSavedData::getTag());
	if (!saved->values.contains(name)) {
		lua_pushnil(L);
		return 1;
	}

	uint pos = 0;
	readSavedValue(L, saved->values[name], pos);
	return 1;
}

// The file of the attic, read the first time the scripts ask for it and
// written whenever they put something in it. Only Resorting to Danger needs
// its attic to outlast the game; Nancy21 and Nancy22 don't keep anything there.
static bool isAtticKept() {
	return g_nancy->getGameType() == kGameTypeNancyDossier2;
}

static Common::String getAtticFileName() {
	return ConfMan.getActiveDomainName() + ".attic";
}

static void loadAtticFile() {
	if (g_nancy->_isScriptAtticLoaded || !isAtticKept()) {
		return;
	}

	g_nancy->_isScriptAtticLoaded = true;
	Common::InSaveFile *in = g_system->getSavefileManager()->openForLoading(getAtticFileName());
	if (!in) {
		return;
	}

	const uint32 numValues = in->readUint32LE();
	for (uint32 i = 0; i < numValues && !in->eos() && !in->err(); ++i) {
		const Common::String name = in->readString(0, in->readUint32LE());
		Common::Array<byte> &value = g_nancy->_scriptAttic[name];
		value.resize(in->readUint32LE());
		in->read(value.data(), value.size());
	}

	delete in;
}

static void saveAtticFile() {
	if (!isAtticKept()) {
		return;
	}

	Common::OutSaveFile *out = g_system->getSavefileManager()->openForSaving(getAtticFileName(), false);
	if (!out) {
		warning("Could not save the attic");
		return;
	}

	out->writeUint32LE(g_nancy->_scriptAttic.size());
	for (const auto &value : g_nancy->_scriptAttic) {
		out->writeUint32LE(value._key.size());
		out->writeString(value._key);
		out->writeUint32LE(value._value.size());
		out->write(value._value.data(), value._value.size());
	}

	out->finalize();
	delete out;
}

// Save:Attic(name, value) and Load:Attic(name), Nancy21: values that are kept
// apart from the saved games. The scripts of Nancy22 use them for playtest
// statistics that the game logs only when a debug flag is set, and Resorting to
// Danger for its profiles and the high scores of its arcade. A nil takes a
// value out.
static int saveAttic(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);
	luaL_checkany(L, 3);

	Common::Array<byte> packed;
	if (!writeSavedValue(L, 3, packed, 0)) {
		return luaL_error(L, "Save:Attic can only save tables, numbers, booleans, strings and nils");
	}

	loadAtticFile();
	if (lua_isnil(L, 3)) {
		g_nancy->_scriptAttic.erase(name);
	} else {
		g_nancy->_scriptAttic.setVal(name, packed);
	}

	saveAtticFile();
	return 0;
}

static int loadAttic(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);
	loadAtticFile();
	if (!g_nancy->_scriptAttic.contains(name)) {
		lua_pushnil(L);
		return 1;
	}

	uint pos = 0;
	readSavedValue(L, g_nancy->_scriptAttic[name], pos);
	return 1;
}

// Save:GetScreenshotNames(), Nancy22: the names of the pictures the camera of
// the cell phone took
static int saveGetScreenshotNames(lua_State *L) {
	const ScriptPictureData *pictures = (const ScriptPictureData *)NancySceneState.getPuzzleData(ScriptPictureData::getTag());

	lua_createtable(L, pictures->pictures.size(), 0);
	int index = 1;
	for (const auto &picture : pictures->pictures) {
		lua_pushstring(L, picture._key.c_str());
		lua_rawseti(L, -2, index++);
	}

	return 1;
}

// The name of a saved game for the functions of Resorting to Danger, which is
// the key of an autotext entry unless the argument after it says otherwise. A
// name that can't be a file name is an error.
static Common::String checkSaveName(lua_State *L, int index, const char *functionName) {
	Common::String name = luaL_checkstring(L, index);
	if (lua_gettop(L) <= index || lua_toboolean(L, index + 1)) {
		Common::String text;
		if (!findText(name, text)) {
			luaL_error(L, "%s game autotext reference '%s' does not exist", functionName, name.c_str());
		}

		name = text;
	}

	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	if (!ui || !ui->isValidSaveName(name)) {
		luaL_error(L, "%s game file name '%s' is an invalid name", functionName, name.c_str());
	}

	return name;
}

// Save:Game(key[, isKey]), which saves the game under the autotext of the key.
// The second chances load it by the same key, through Message:Send: Nancy19
// scene 3192. Resorting to Danger saves the profile of the player under its own
// name, with isKey false.
static int saveGame(lua_State *L) {
	const Common::String name = checkSaveName(L, 2, "Save");

	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	if (ui) {
		ui->requestSave(name);
	}

	return 0;
}

// Save:Screenshot(rect[, name]), Nancy21: keeps a picture of a part of the
// viewport with the game, for the camera of the cell phone. Overlays show it
// from the "LOADSAVE" tree. Gives the name of the picture, or an empty one when
// it couldn't be taken. Nancy26 takes Save:Screenshot(rect[, width, height])
// instead, and shrinks the picture to that size: the save screen shows the
// whole scene in a small picture.
static int saveScreenshot(lua_State *L) {
	const ScriptRect &rect = checkRect(L, 2);
	const bool takesSize = g_nancy->getGameType() >= kGameTypeNancy26;
	const int width = takesSize ? (int)luaL_optinteger(L, 3, 0) : 0;
	const int height = takesSize ? (int)luaL_optinteger(L, 4, 0) : 0;

	// Nancy22 names the pictures it takes "<time>_SSPIC"
	const char *suffix = g_nancy->getGameType() >= kGameTypeNancy22 ? "_SSPIC" : "_OVL";
	const Common::String name = (!takesSize && lua_gettop(L) > 2) ? Common::String(luaL_checkstring(L, 3)) : Common::String::format("%u%s", g_system->getMillis(), suffix);

	// The viewport as it was drawn last, before it got scaled onto the screen,
	// or from Nancy26 on, as far as it is drawn when a Render function takes it
	Graphics::ManagedSurface image;
	g_nancy->_graphics->getDrawnGameImage(image);
	Common::Rect area = NancySceneState.getViewport().convertViewportToScreen(rect.toRect());
	area.clip(Common::Rect(image.w, image.h));

	bool isTaken = false;
	if (!area.isEmpty()) {
		const Graphics::Surface part = image.rawSurface().getSubArea(area);
		Graphics::Surface *picture = nullptr;
		if (width > 0 && height > 0 && (width != area.width() || height != area.height())) {
			Graphics::Surface *scaled = part.scale(width, height, true);
			picture = scaled->convertTo(Graphics::PixelFormat::createFormatRGB24());
			scaled->free();
			delete scaled;
		} else {
			picture = part.convertTo(Graphics::PixelFormat::createFormatRGB24());
		}

		Common::MemoryWriteStreamDynamic png(DisposeAfterUse::YES);
		if (Image::writePNG(png, *picture)) {
			ScriptPictureData *pictures = (ScriptPictureData *)NancySceneState.getPuzzleData(ScriptPictureData::getTag());
			Common::Array<byte> &data = pictures->pictures[name];
			data.resize((uint)png.size());
			memcpy(data.data(), png.getData(), png.size());
			isTaken = true;
		}

		picture->free();
		delete picture;
	}

	lua_pushstring(L, isTaken ? name.c_str() : "");
	return 1;
}

// Save:Exists(name), Lights, Camera, Curses: whether there is a saved game of
// that name, in any case. The game keeps a profile of each player that way.
static int saveExists(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);

	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	lua_pushboolean(L, ui && ui->hasSave(name));
	return 1;
}

// Save:CanSave(), Resorting to Danger: whether the scripts allow saving now
static int saveCanSave(lua_State *L) {
	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	lua_pushboolean(L, ui && ui->isSavingAllowed());
	return 1;
}

// Save:CheckSaveName(name), Resorting to Danger: whether a game can be saved
// under that name
static int saveCheckSaveName(lua_State *L) {
	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	lua_pushboolean(L, ui && ui->isValidSaveName(luaL_checkstring(L, 2)));
	return 1;
}

// Save:CheckSaveExists(name[, isKey]), Resorting to Danger
static int saveCheckSaveExists(lua_State *L) {
	const Common::String name = checkSaveName(L, 2, "CheckSaveExists");
	lua_pushboolean(L, NancySceneState.getNDUI()->hasSave(name));
	return 1;
}

// Save:DeleteGame(name[, isKey]), Resorting to Danger: whether it was deleted
static int saveDeleteGame(lua_State *L) {
	const Common::String name = checkSaveName(L, 2, "Delete");
	lua_pushboolean(L, NancySceneState.getNDUI()->deleteSave(name));
	return 1;
}

// Save:RenameGame(oldName, newName[, isKey]), Resorting to Danger: whether it
// was renamed
static int saveRenameGame(lua_State *L) {
	Common::String names[2];
	for (int i = 0; i < 2; ++i) {
		const char *name = luaL_checkstring(L, 2 + i);
		names[i] = name;
		if ((lua_gettop(L) <= 3 || lua_toboolean(L, 4)) && !findText(name, names[i])) {
			return luaL_error(L, "Rename game autotext reference '%s' does not exist", name);
		}
	}

	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	for (int i = 0; i < 2; ++i) {
		if (!ui || !ui->isValidSaveName(names[i])) {
			return luaL_error(L, "Rename game file name '%s' is an invalid name", names[i].c_str());
		}
	}

	lua_pushboolean(L, ui->renameSave(names[0], names[1]));
	return 1;
}

// Save:SetAutosaveName(name[, isKey]), Resorting to Danger: the saved game that
// the scenes keep saving to, which is the profile being played
static int saveSetAutosaveName(lua_State *L) {
	const Common::String name = checkSaveName(L, 2, "Autosave");
	NancySceneState.getNDUI()->setAutosaveName(name);
	return 0;
}

static const luaL_Reg kSaveFunctions[] = {
	{ "__index", indexFunctions },
	{ "Data", saveData },
	{ "Attic", saveAttic },
	{ "Game", saveGame },
	{ "Exists", saveExists },
	{ "Screenshot", saveScreenshot },
	{ "GetScreenshotNames", saveGetScreenshotNames },
	{ "CanSave", saveCanSave },
	{ "CheckSaveName", saveCheckSaveName },
	{ "CheckSaveExists", saveCheckSaveExists },
	{ "DeleteGame", saveDeleteGame },
	{ "RenameGame", saveRenameGame },
	{ "SetAutosaveName", saveSetAutosaveName },
	{ nullptr, nullptr }
};

static const luaL_Reg kLoadFunctions[] = {
	{ "__index", indexFunctions },
	{ "Data", loadData },
	{ "Attic", loadAttic },
	{ nullptr, nullptr }
};

// SoundChannel.<name> and Sound

static const char *const kSoundChannelType = "ND.SoundChannel";

enum SoundChannelID {
	kNumSoundChannels		= 30,
	kNancy29NumSoundChannels	= 32,

	// These stand for every channel of a kind
	kChannelAll				= 0x21,
	kChannelAllMusic		= 0x22,
	kChannelAllFX			= 0x23,
	kChannelAllAmbient		= 0x24,
	kChannelAllVoice		= 0x25,
	kChannelAllGlobal		= 0x26,		// Nancy22
	kChannelAllExceptTheme	= 0xFFFE	// Nancy21; -2 in the original
};

struct SoundChannelName {
	const char *name;
	uint16 channel;
};

static const SoundChannelName kSoundChannelNames[] = {
	{ "Theme", 0 }, { "Music1", 1 }, { "Music2", 2 }, { "Music3", 3 }, { "UIMusic", 4 }, { "EngineMusic", 5 },
	{ "Ambient1", 6 }, { "Ambient2", 7 }, { "Ambient3", 8 }, { "Ambient4", 9 },
	{ "Ambient5", 10 }, { "Ambient6", 11 }, { "Ambient7", 12 }, { "Ambient8", 13 },
	{ "FX1", 14 }, { "FX2", 15 }, { "FX3", 16 }, { "FX4", 17 }, { "FX5", 18 }, { "FX6", 19 }, { "FX7", 20 }, { "FX8", 21 },
	{ "UIFX", 22 }, { "EngineFX", 23 },
	{ "NPCVoice", 24 }, { "PlayerVoice", 25 }, { "Voice1", 26 }, { "Voice2", 27 }, { "UIVoice", 28 }, { "EngineVoice", 29 },
	{ "All", kChannelAll }, { "AllMusic", kChannelAllMusic }, { "AllFX", kChannelAllFX },
	{ "AllAmbient", kChannelAllAmbient }, { "AllVoice", kChannelAllVoice }
};

// Nancy22 has five channels for the sounds that go on from scene to scene, and
// no more music or voice channels with numbers
static const SoundChannelName kNancy22SoundChannelNames[] = {
	{ "Theme", 0 }, { "UIMusic", 1 }, { "EngineMusic", 2 },
	{ "Global1", 3 }, { "Global2", 4 }, { "Global3", 5 }, { "Global4", 6 }, { "Global5", 7 },
	{ "Ambient1", 8 }, { "Ambient2", 9 }, { "Ambient3", 10 }, { "Ambient4", 11 },
	{ "Ambient5", 12 }, { "Ambient6", 13 }, { "Ambient7", 14 }, { "Ambient8", 15 },
	{ "FX1", 16 }, { "FX2", 17 }, { "FX3", 18 }, { "FX4", 19 }, { "FX5", 20 }, { "FX6", 21 }, { "FX7", 22 }, { "FX8", 23 },
	{ "UIFX", 24 }, { "EngineFX", 25 },
	{ "NPCVoice", 26 }, { "PlayerVoice", 27 }, { "UIVoice", 28 }, { "EngineVoice", 29 },
	{ "All", kChannelAll }, { "AllExceptTheme", kChannelAllExceptTheme }, { "AllMusic", kChannelAllMusic },
	{ "AllFX", kChannelAllFX }, { "AllAmbient", kChannelAllAmbient }, { "AllVoice", kChannelAllVoice },
	{ "AllGlobal", kChannelAllGlobal }
};

// Nancy24 has three Global channels instead of five, and channels of its own
// for the sounds of the inventory and the phone
static const SoundChannelName kNancy24SoundChannelNames[] = {
	{ "Theme", 0 }, { "UIMusic", 1 }, { "EngineMusic", 2 },
	{ "Global1", 3 }, { "Global2", 4 }, { "Global3", 5 },
	{ "Ambient1", 6 }, { "Ambient2", 7 }, { "Ambient3", 8 }, { "Ambient4", 9 },
	{ "Ambient5", 10 }, { "Ambient6", 11 }, { "Ambient7", 12 }, { "Ambient8", 13 },
	{ "FX1", 14 }, { "FX2", 15 }, { "FX3", 16 }, { "FX4", 17 }, { "FX5", 18 }, { "FX6", 19 }, { "FX7", 20 }, { "FX8", 21 },
	{ "InvFX", 22 }, { "PhoneFX", 23 }, { "UIFX", 24 }, { "EngineFX", 25 },
	{ "NPCVoice", 26 }, { "PlayerVoice", 27 }, { "UIVoice", 28 }, { "EngineVoice", 29 },
	{ "All", kChannelAll }, { "AllExceptTheme", kChannelAllExceptTheme }, { "AllMusic", kChannelAllMusic },
	{ "AllFX", kChannelAllFX }, { "AllAmbient", kChannelAllAmbient }, { "AllVoice", kChannelAllVoice },
	{ "AllGlobal", kChannelAllGlobal }
};

// Nancy27 has no global channels, and has three more phone channels
static const SoundChannelName kNancy27SoundChannelNames[] = {
	{ "Theme", 0 }, { "UIMusic", 1 }, { "EngineMusic", 2 },
	{ "Ambient1", 3 }, { "Ambient2", 4 }, { "Ambient3", 5 }, { "Ambient4", 6 },
	{ "Ambient5", 7 }, { "Ambient6", 8 }, { "Ambient7", 9 }, { "Ambient8", 10 },
	{ "FX1", 11 }, { "FX2", 12 }, { "FX3", 13 }, { "FX4", 14 }, { "FX5", 15 }, { "FX6", 16 }, { "FX7", 17 }, { "FX8", 18 },
	{ "InvFX", 19 }, { "PhoneFX", 20 }, { "PhoneFX2", 21 }, { "PhoneFX3", 22 }, { "PhoneFX4", 23 }, { "UIFX", 24 }, { "EngineFX", 25 },
	{ "NPCVoice", 26 }, { "PlayerVoice", 27 }, { "UIVoice", 28 }, { "EngineVoice", 29 },
	{ "All", kChannelAll }, { "AllExceptTheme", kChannelAllExceptTheme }, { "AllMusic", kChannelAllMusic },
	{ "AllFX", kChannelAllFX }, { "AllAmbient", kChannelAllAmbient }, { "AllVoice", kChannelAllVoice }
};

// Nancy29 adds a channel for music, the medley, which AllExceptTheme leaves
// alone as well, and a ninth one for effects
static const SoundChannelName kNancy29SoundChannelNames[] = {
	{ "Theme", 0 }, { "Medley", 1 }, { "UIMusic", 2 }, { "EngineMusic", 3 },
	{ "Ambient1", 4 }, { "Ambient2", 5 }, { "Ambient3", 6 }, { "Ambient4", 7 },
	{ "Ambient5", 8 }, { "Ambient6", 9 }, { "Ambient7", 10 }, { "Ambient8", 11 },
	{ "FX1", 12 }, { "FX2", 13 }, { "FX3", 14 }, { "FX4", 15 }, { "FX5", 16 }, { "FX6", 17 }, { "FX7", 18 }, { "FX8", 19 }, { "FX9", 20 },
	{ "InvFX", 21 }, { "PhoneFX", 22 }, { "PhoneFX2", 23 }, { "PhoneFX3", 24 }, { "PhoneFX4", 25 }, { "UIFX", 26 }, { "EngineFX", 27 },
	{ "NPCVoice", 28 }, { "PlayerVoice", 29 }, { "UIVoice", 30 }, { "EngineVoice", 31 },
	{ "All", kChannelAll }, { "AllExceptTheme", kChannelAllExceptTheme }, { "AllMusic", kChannelAllMusic },
	{ "AllFX", kChannelAllFX }, { "AllAmbient", kChannelAllAmbient }, { "AllVoice", kChannelAllVoice }
};

// Where the channels of each kind begin, and the end of the last kind
struct SoundChannelLayout {
	uint16 firstAfterTheme;	// the first one AllExceptTheme stands for
	uint16 firstMusic;
	uint16 firstGlobal;
	uint16 firstAmbient;
	uint16 firstFX;
	uint16 firstVoice;
	uint16 end;
};

static const SoundChannelLayout kSoundChannelLayout = { 1, 0, 6, 6, 14, 24, kNumSoundChannels };
static const SoundChannelLayout kNancy22SoundChannelLayout = { 1, 0, 3, 8, 16, 26, kNumSoundChannels };
static const SoundChannelLayout kNancy24SoundChannelLayout = { 1, 0, 3, 6, 14, 26, kNumSoundChannels };
static const SoundChannelLayout kNancy27SoundChannelLayout = { 1, 0, 3, 3, 11, 26, kNumSoundChannels };
static const SoundChannelLayout kNancy29SoundChannelLayout = { 2, 0, 4, 4, 12, 28, kNancy29NumSoundChannels };

static const SoundChannelLayout &getSoundChannelLayout() {
	if (g_nancy->getGameType() <= kGameTypeNancy21) {
		return kSoundChannelLayout;
	} else if (g_nancy->getGameType() <= kGameTypeNancy23) {
		return kNancy22SoundChannelLayout;
	} else if (g_nancy->getGameType() <= kGameTypeNancy26) {
		return kNancy24SoundChannelLayout;
	} else if (g_nancy->getGameType() <= kGameTypeNancy28) {
		return kNancy27SoundChannelLayout;
	}

	return kNancy29SoundChannelLayout;
}

void pushSoundChannel(lua_State *L, uint16 channel) {
	pushValue(L, kSoundChannelType, channel);
}

static bool findSoundChannel(const char *name, uint16 &result);

// Nancy26 also names channels with strings ("UIFX")
uint16 checkSoundChannel(lua_State *L, int index) {
	uint16 channel = 0;
	if (lua_type(L, index) == LUA_TSTRING && findSoundChannel(lua_tostring(L, index), channel)) {
		return channel;
	}

	return *(const uint16 *)checkUserData(L, index, kSoundChannelType);
}

bool isVoiceChannel(uint16 channel) {
	const SoundChannelLayout &layout = getSoundChannelLayout();
	return channel >= layout.firstVoice && channel < layout.end;
}

bool isVoicePlaying() {
	const SoundChannelLayout &layout = getSoundChannelLayout();
	for (uint16 channel = layout.firstVoice; channel < layout.end; ++channel) {
		if (g_nancy->_sound->isSoundPlaying(channel)) {
			return true;
		}
	}

	return false;
}

static bool findSoundChannel(const char *name, uint16 &result) {
	if (g_nancy->getGameType() >= kGameTypeNancy29) {
		for (const SoundChannelName &channel : kNancy29SoundChannelNames) {
			if (scumm_stricmp(channel.name, name) == 0) {
				result = channel.channel;
				return true;
			}
		}
	} else if (g_nancy->getGameType() >= kGameTypeNancy27) {
		for (const SoundChannelName &channel : kNancy27SoundChannelNames) {
			if (scumm_stricmp(channel.name, name) == 0) {
				result = channel.channel;
				return true;
			}
		}
	} else if (g_nancy->getGameType() >= kGameTypeNancy24) {
		for (const SoundChannelName &channel : kNancy24SoundChannelNames) {
			if (scumm_stricmp(channel.name, name) == 0) {
				result = channel.channel;
				return true;
			}
		}
	} else if (g_nancy->getGameType() >= kGameTypeNancy22) {
		for (const SoundChannelName &channel : kNancy22SoundChannelNames) {
			if (scumm_stricmp(channel.name, name) == 0) {
				result = channel.channel;
				return true;
			}
		}
	} else {
		for (const SoundChannelName &channel : kSoundChannelNames) {
			if (scumm_stricmp(channel.name, name) == 0) {
				result = channel.channel;
				return true;
			}
		}

		if (g_nancy->getGameType() >= kGameTypeNancy21 && scumm_stricmp(name, "AllExceptTheme") == 0) {
			result = kChannelAllExceptTheme;
			return true;
		}
	}

	return false;
}

static int soundChannelIndex(lua_State *L) {
	uint16 channel = 0;
	if (findSoundChannel(luaL_checkstring(L, 2), channel)) {
		pushSoundChannel(L, channel);
	} else {
		lua_pushnil(L);
	}

	return 1;
}

// The channels a channel object stands for
static void getChannelRange(uint16 channel, uint16 &first, uint16 &last) {
	const SoundChannelLayout &layout = getSoundChannelLayout();

	switch (channel) {
	case kChannelAll:
		first = 0;
		last = layout.end - 1;
		break;
	case kChannelAllExceptTheme:
		first = layout.firstAfterTheme;
		last = layout.end - 1;
		break;
	case kChannelAllMusic:
		first = layout.firstMusic;
		last = layout.firstGlobal - 1;
		break;
	case kChannelAllGlobal:
		first = layout.firstGlobal;
		last = layout.firstAmbient - 1;
		break;
	case kChannelAllAmbient:
		first = layout.firstAmbient;
		last = layout.firstFX - 1;
		break;
	case kChannelAllFX:
		first = layout.firstFX;
		last = layout.firstVoice - 1;
		break;
	case kChannelAllVoice:
		first = layout.firstVoice;
		last = layout.end - 1;
		break;
	default:
		first = last = channel;
		break;
	}
}

// Sound:Stop(channel)
static int soundStop(lua_State *L) {
	uint16 first, last;
	getChannelRange(checkSoundChannel(L, 2), first, last);

	for (uint16 channel = first; channel <= last; ++channel) {
		g_nancy->_sound->stopSound(channel);
	}

	return 0;
}

// Sound:SetVolume(channel, volume), with the volume going from 0 to 1
static int soundSetVolume(lua_State *L) {
	uint16 first, last;
	getChannelRange(checkSoundChannel(L, 2), first, last);
	const uint16 volume = (uint16)CLIP<int>((int)(luaL_checknumber(L, 3) * 100.0), 0, 100);

	for (uint16 channel = first; channel <= last; ++channel) {
		g_nancy->_sound->setVolume(channel, volume);
	}

	return 0;
}

// Sound:GetVolume(channel), from 0 to 1. It has to be a single channel.
static int soundGetVolume(lua_State *L) {
	const uint16 channel = checkSoundChannel(L, 2);
	uint16 first, last;
	getChannelRange(channel, first, last);
	if (first != last) {
		return luaL_error(L, "Passed in Channel Group to GetVolume.");
	}

	lua_pushnumber(L, g_nancy->_sound->getRequestedVolume(channel) / 100.0);
	return 1;
}

// Sound:IsPlaying(channel), which is true for a group when any of its channels plays
static int soundIsPlaying(lua_State *L) {
	uint16 first, last;
	getChannelRange(checkSoundChannel(L, 2), first, last);

	bool isPlaying = false;
	for (uint16 channel = first; channel <= last && !isPlaying; ++channel) {
		isPlaying = g_nancy->_sound->isSoundPlaying(channel);
	}

	lua_pushboolean(L, isPlaying);
	return 1;
}

static const luaL_Reg kSoundChannelHelperFunctions[] = {
	{ "__index", soundChannelIndex },
	{ nullptr, nullptr }
};

static const luaL_Reg kSoundChannelFunctions[] = {
	{ nullptr, nullptr }
};

// Sound:Duration(file), Nancy24: how many seconds a sound file plays, or 0 for
// one that doesn't exist
static int soundDuration(lua_State *L) {
	const Audio::Timestamp length = g_nancy->_sound->getFileLength(luaL_checkstring(L, 2));
	lua_pushnumber(L, (double)length.totalNumberOfFrames() / length.framerate());
	return 1;
}

static const luaL_Reg kSoundFunctions[] = {
	{ "__index", indexFunctions },
	{ "Stop", soundStop },
	{ "SetVolume", soundSetVolume },
	{ "GetVolume", soundGetVolume },
	{ "IsPlaying", soundIsPlaying },
	{ "Duration", soundDuration },
	{ nullptr, nullptr }
};

// Scene, which is the scene the script belongs to

static SceneContext *checkContext(lua_State *L) {
	SceneContext *context = LuaState::getContext(L);
	if (!context) {
		luaL_error(L, "The Scene object can only be used by the script of a scene");
	}

	return context;
}

static int sceneIndex(lua_State *L) {
	SceneContext *context = checkContext(L);
	const Common::String key = luaL_checkstring(L, 2);

	if (key == "name") {
		lua_pushstring(L, context->getSceneName().c_str());
	} else if (key == "time") {
		lua_pushnumber(L, context->getTime());
	} else if (key == "elapsedTime") {
		lua_pushnumber(L, context->getElapsedTime());
	} else if (key == "frame") {
		lua_pushinteger(L, context->getFrame());
	} else if (key == "streamName") {
		lua_pushstring(L, context->getStreamName().c_str());
	} else if (key == "isGCThrottled") {
		lua_pushboolean(L, context->isGCThrottled());
	} else {
		return indexFunctions(L);
	}

	return 1;
}

// The parts of a scene a script can take over
static const char *const kSceneFunctionNames[] = {
	"RunOnce", "Run", "RenderAttachment", "ReceiveMessage", "OnSave"
};

static int sceneNewIndex(lua_State *L) {
	SceneContext *context = checkContext(L);
	const char *key = luaL_checkstring(L, 2);

	// Nancy31
	if (strcmp(key, "isGCThrottled") == 0) {
		context->setGCThrottled(lua_toboolean(L, 3) != 0);
		return 0;
	}

	if (!lua_isfunction(L, 3)) {
		return luaL_error(L, "Can only set functions to the Scene object");
	}

	for (const char *name : kSceneFunctionNames) {
		if (strcmp(name, key) == 0) {
			lua_pushvalue(L, 3);
			context->setSceneFunction(name);
			return 0;
		}
	}

	return luaL_error(L, "Field %s is not overridable from script", key);
}

// Scene:Include(script)
static int sceneInclude(lua_State *L) {
	SceneContext *context = checkContext(L);
	const char *name = luaL_checkstring(L, 2);

#ifdef ENABLE_NANCY_V5
	if (g_nancy->getGameType() >= kGameTypeNancy26 && includeScummVMSaveLoad(L, name)) {
		return 0;
	}
#endif

	// A scene can't include itself
	if (!context->getSceneName().equalsIgnoreCase(name)) {
		context->include(name);
	}

	return 0;
}

// Scene:ChangeScene(stream, scene), which goes to the first frame of the scene
// Nancy26 also takes Scene:ChangeScene(scene), (scene, frame) and
// (stream, scene, frame); no stream stands for the one of the scene
static int sceneChangeScene(lua_State *L) {
	SceneContext *context = checkContext(L);
	const int top = lua_gettop(L);

	Common::String streamName;
	Common::String sceneName;
	int frame = 0;

	if (top == 2 && g_nancy->getGameType() >= kGameTypeNancy26) {
		sceneName = luaL_checkstring(L, 2);
	} else if (top == 3 && lua_type(L, 3) == LUA_TNUMBER) {
		sceneName = luaL_checkstring(L, 2);
		frame = luaL_checkint(L, 3);
	} else {
		streamName = luaL_checkstring(L, 2);
		sceneName = luaL_checkstring(L, 3);
		if (top >= 4) {
			frame = luaL_checkint(L, 4);
		}
	}

	context->changeScene(streamName, sceneName, (uint16)frame);
	lua_pushboolean(L, true);
	return 1;
}

// How long a stream lives: "manual" (until it ends itself), "withScene" or "withStream"
static bool readStreamLifetime(const Common::String &lifetime, State::StreamFlags &flags) {
	if (lifetime == "manual") {
		flags.lifetime = State::StreamFlags::kIndependent;
	} else if (lifetime == "withScene") {
		flags.lifetime = State::StreamFlags::kEndsWithParentScene;
	} else if (lifetime == "withStream") {
		flags.lifetime = State::StreamFlags::kEndsWithParent;
	} else {
		return false;
	}

	return true;
}

// A stream that keeps the input goes in front of the frontmost stream. Nancy19
// to Nancy20 keep the streams in an order of their own, where it goes a step in
// front and any other one goes with the main stream, and draw each place there
// as a layer, e.g. the journal of Lights, Camera, Curses over the scene behind
// it. From Resorting to Danger on, it goes 10 in front, which is more than the
// z of a record spans there, e.g. the scrapbook of Nancy25, and any other
// stream shares the z of the stream that began it.
static int32 getCapturingStreamZOffset() {
	const State::SceneStreamManager &streams = NancySceneState.getStreams();
	return streams.getFrontZOffset() + 10 - streams.getRunningZOffset();
}

// Scene:BeginStream(name, scene, frame, lifetime, capturesInput, runsFirst), or
// from Nancy21 on, Scene:BeginStream({stream, scene, frame, ends, captureInput})
static int sceneBeginStream(lua_State *L) {
	checkContext(L);

	Common::String name;
	Common::String sceneName;
	int frame = 0;
	State::StreamFlags flags;

	if (lua_istable(L, 2)) {
		if (!readField(L, 2, "stream", name)) {
			return luaL_argerror(L, 2, "Table must have 'stream' field");
		}

		if (!readField(L, 2, "scene", sceneName)) {
			return luaL_argerror(L, 2, "Table must have 'scene' field");
		}

		readField(L, 2, "frame", frame);

		Common::String lifetime = "manual";
		readField(L, 2, "ends", lifetime);
		if (!readStreamLifetime(lifetime, flags)) {
			return luaL_argerror(L, 2, "ends field must be \"manual\", \"withScene\" or \"withStream\"");
		}

		// TODO: "isUI", which Dossier2 sets for its InventoryStream and
		// CreditsStream. The original puts such a stream under the UI instead
		// of the viewport, with z counted from 100.
		readField(L, 2, "captureInput", flags.capturesInput);
		readField(L, 2, "restartParent", flags.restartsParent);

		if (g_nancy->getGameType() >= kGameTypeNancy26) {
			// Nancy26 places streams by a z of their own
#ifdef ENABLE_NANCY_V5
			readField(L, 2, "z", flags.z);
			readField(L, 2, "inVP", flags.isInViewport);
			readField(L, 2, "save", flags.isSaved);
			if (flags.capturesInput) {
				flags.z = NancySceneState.getStreams().getCapturingZ(flags.z, flags.isInViewport);
			}
#endif
		} else if (flags.capturesInput) {
			flags.zOffset = getCapturingStreamZOffset();
		}
	} else {
		name = luaL_checkstring(L, 2);
		sceneName = luaL_checkstring(L, 3);
		frame = luaL_checkint(L, 4);

		if (!readStreamLifetime(luaL_checkstring(L, 5), flags)) {
			return luaL_argerror(L, 5, "parameter must be \"manual\", \"withScene\" or \"withStream\"");
		}

		luaL_checktype(L, 6, LUA_TBOOLEAN);
		luaL_checktype(L, 7, LUA_TBOOLEAN);
		flags.capturesInput = lua_toboolean(L, 6) != 0;
		flags.runsFirst = lua_toboolean(L, 7) != 0;

		if (flags.capturesInput && g_nancy->getGameType() < kGameTypeNancy26) {
			flags.zOffset = getCapturingStreamZOffset();
		}
	}

	State::SceneStreamManager &streams = NancySceneState.getStreams();
	const bool isNew = !streams.isRunning(name);
	streams.begin(name, sceneName, (uint16)frame, flags);

	// Nancy19 to Nancy25 load the scene of the new stream right away, as the
	// scripts send messages to it next. Nancy20 scene 2299 shows the view of
	// its astrolabe that way.
	if (isNew && g_nancy->getGameType() < kGameTypeNancy26) {
		streams.loadNow(name);
	}

	lua_pushboolean(L, isNew);
	return 1;
}

// Scene:GraphNode(), Nancy21: a new node to group records of the scene under
static int sceneGraphNode(lua_State *L) {
	checkContext(L)->createGraphNode()->push(L);
	return 1;
}

// Scene:TransferChild(child), Nancy21: takes a record or a node out of the node
// it was put under
static int sceneTransferChild(lua_State *L) {
	checkContext(L);

	GraphNode *node = testGraphNode(L, 2);
	if (node) {
		node->setParent(nullptr);
	} else {
		checkRecord(L, 2)->setParentNode(nullptr);
	}

	return 0;
}

// Scene:Attach(record), Nancy22: puts a record back under the scene, out of
// the Transformer record it was attached to
static int sceneAttach(lua_State *L) {
	checkContext(L);
	checkRecord(L, 2)->setParentNode(nullptr);
	return 0;
}

// Scene:EndStream(name)
static int sceneEndStream(lua_State *L) {
	checkContext(L);
	const char *name = luaL_checkstring(L, 2);

	State::SceneStreamManager &streams = NancySceneState.getStreams();
	const bool wasRunning = streams.isRunning(name);
	streams.end(name);

	lua_pushboolean(L, wasRunning);
	return 1;
}

// Scene:PauseStream(name) and Scene:ResumeStream(name), Lights, Camera, Curses.
// No name, or the one of the stream of the script, is that stream. Returns
// whether there is such a stream.
static int requestStreamPause(lua_State *L, bool isPaused) {
	SceneContext *context = checkContext(L);
	const Common::String name = luaL_optstring(L, 2, "");

	SceneContext *scene = context;
	if (!name.empty() && !name.equalsIgnoreCase(context->getStreamName())) {
		if (name.equalsIgnoreCase(State::SceneStreamManager::getMainStreamName())) {
			scene = NancySceneState.getScriptScene();
		} else {
			State::SceneStream *stream = NancySceneState.getStreams().find(name);
			scene = stream ? stream->getScriptScene() : nullptr;
		}
	}

	if (scene) {
		scene->requestStreamPause(isPaused);
	}

	lua_pushboolean(L, scene != nullptr);
	return 1;
}

static int scenePauseStream(lua_State *L) {
	return requestStreamPause(L, true);
}

static int sceneResumeStream(lua_State *L) {
	return requestStreamPause(L, false);
}

// What "for key, ar in Scene:ARs(direction)" calls for every round: gives the
// next record, and its place in the order asked for
static int sceneNextRecord(lua_State *L) {
	SceneContext *context = checkContext(L);
	const bool isForward = lua_toboolean(L, lua_upvalueindex(1)) != 0;
	const uint numDone = (uint)lua_tointeger(L, lua_upvalueindex(2));

	const Common::Array<Record *> &records = context->getRecords();
	if (numDone >= records.size()) {
		return 0;
	}

	lua_pushinteger(L, numDone + 1);
	lua_replace(L, lua_upvalueindex(2));

	lua_pushinteger(L, numDone + 1);
	records[isForward ? numDone : records.size() - 1 - numDone]->push();
	return 2;
}

// Scene:ARs(direction), which goes over the records of the scene, in the order
// they were made in ("forward") or the other way around ("backward")
static int sceneRecords(lua_State *L) {
	checkContext(L);
	const Common::String direction = luaL_checkstring(L, 2);

	if (direction != "forward" && direction != "backward") {
		return luaL_error(L, "Iteration direction (must be forward or backward) is %s", direction.c_str());
	}

	lua_pushboolean(L, direction == "forward");
	lua_pushinteger(L, 0);
	lua_pushcclosure(L, sceneNextRecord, 2);
	return 1;
}

// Streams

// Streams.environment is the environment of the main stream's scene
static int streamsIndex(lua_State *L) {
	const Common::String key = luaL_checkstring(L, 2);

	if (key == "environment") {
		lua_pushstring(L, NancySceneState.getStreams().getEnvironment().c_str());
		return 1;
	}

	return indexFunctions(L);
}

// Streams:GetScene(stream), which gives no name for a stream that isn't running
static int streamsGetScene(lua_State *L) {
	const Common::String streamName = luaL_checkstring(L, 2);
	lua_pushstring(L, NancySceneState.getStreams().getSceneName(streamName).c_str());
	return 1;
}

// Streams:GetTime(stream), Nancy23: how long the scene of the stream has been
// running, or -1 when there is none
static int streamsGetTime(lua_State *L) {
	lua_pushnumber(L, NancySceneState.getStreams().getSceneTime(luaL_checkstring(L, 2)));
	return 1;
}

// Streams:GetFrame(stream), Nancy24: the frame of the scene of the stream, or
// -1 when there is none
static int streamsGetFrame(lua_State *L) {
	lua_pushinteger(L, NancySceneState.getStreams().getSceneFrame(luaL_checkstring(L, 2)));
	return 1;
}

// Streams:GetStreams(withUI), Nancy21: the names of the running streams, the
// main stream among them. The one of the UI is only in there when asked for.
static int streamsGetStreams(lua_State *L) {
	// Nancy26 lists them all
	const bool withUI = lua_toboolean(L, 2) != 0 || g_nancy->getGameType() >= kGameTypeNancy26;

	Common::Array<Common::String> names;
	NancySceneState.getStreams().getStreamNames(names, withUI);

	lua_createtable(L, names.size(), 0);
	for (uint i = 0; i < names.size(); ++i) {
		lua_pushstring(L, names[i].c_str());
		lua_rawseti(L, -2, i + 1);
	}

	return 1;
}

// Streams:GetZ(stream), Nancy21
static int streamsGetZ(lua_State *L) {
	lua_pushnumber(L, NancySceneState.getStreams().getZ(luaL_checkstring(L, 2)));
	return 1;
}

// Streams:GetTransform(stream) and Streams:SetTransform(stream, matrix), Nancy21
static int streamsGetTransform(lua_State *L) {
	const ScriptMatrix *transform = NancySceneState.getStreams().getTransform(luaL_checkstring(L, 2));
	pushMatrix(L, transform ? *transform : ScriptMatrix());
	return 1;
}

static int streamsSetTransform(lua_State *L) {
	const char *streamName = luaL_checkstring(L, 2);
	NancySceneState.getStreams().setTransform(streamName, checkMatrix(L, 3));
	return 0;
}

static const luaL_Reg kStreamsFunctions[] = {
	{ "__index", streamsIndex },
	{ "GetScene", streamsGetScene },
	{ "GetTime", streamsGetTime },
	{ "GetFrame", streamsGetFrame },
	{ "GetStreams", streamsGetStreams },
	{ "GetZ", streamsGetZ },
	{ "GetTransform", streamsGetTransform },
	{ "SetTransform", streamsSetTransform },
	{ nullptr, nullptr }
};

static const luaL_Reg kSceneFunctions[] = {
	{ "__index", sceneIndex },
	{ "__newindex", sceneNewIndex },
	{ "ARs", sceneRecords },
	{ "Include", sceneInclude },
	{ "BeginStream", sceneBeginStream },
	{ "EndStream", sceneEndStream },
	{ "PauseStream", scenePauseStream },
	{ "ResumeStream", sceneResumeStream },
	{ "ChangeScene", sceneChangeScene },
	{ "GraphNode", sceneGraphNode },
	{ "TransferChild", sceneTransferChild },
	// Available since Nancy19, but used by game scripts from Nancy22 onwards
	{ "Change", sceneChangeScene },
	{ "Attach", sceneAttach },
	// Nancy25 moved the Streams functions here, with "Stream" in their names
	{ "GetStreamScene", streamsGetScene },
	{ "GetStreamTime", streamsGetTime },
	{ "GetStreamFrame", streamsGetFrame },
	{ "GetStreams", streamsGetStreams },
	{ "GetStreamZ", streamsGetZ },
	{ "GetStreamTransform", streamsGetTransform },
	{ "SetStreamTransform", streamsSetTransform },
	{ nullptr, nullptr }
};

// Hands a message to the scene or the record it is for, or else to the UI.
// Returns whether any of them took it.
static bool deliverMessage(lua_State *L, const char *actionName, UI::NDUI::Action &action) {
	// The targets that answer do so to the control whose event is being handled
	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	if (ui) {
		action.sender = ui->getEventSender();
	}

	// The scripts of a scene send in its name, and the ones of the UI in the
	// name of that control
	Message message;
	message.action = actionName;
	message.target = action.target;
	message.text = action.text;
	message.value = action.value;

	SceneContext *context = LuaState::getContext(L);
	if (context && !context->getStreamName().equalsIgnoreCase(State::SceneStreamManager::getUIStreamName())) {
		message.sender = context->getSceneName();
	} else {
		message.sender = action.sender;
	}

	// A scene whose script is running for the first time doesn't belong to its
	// stream yet, but its records get messages too: Nancy23's ManagerMain_SC
	// makes the managers, then includes scripts that call on them
	bool wasTaken = false;
	bool hasReceiver = context && context->isLoading() && context->receiveMessage(message, wasTaken);
	if (!wasTaken) {
		hasReceiver |= NancySceneState.receiveMessage(message, wasTaken);
	}

	if (!hasReceiver && ui) {
		// Scripts go by whether the UI took it: the dialog that dims the screen
		// stops disabling panels at the first one that didn't
		wasTaken = ui->takeAction(action);
	}

	return wasTaken;
}

// Player, who is the character being played unless a function is told otherwise

// The number of a character, or -1 when there is none of that name
static int findCharacter(const char *name) {
	const PCUI *players = GetEngineData(PCUI);
	if (players) {
		for (uint i = 0; i < players->characters.size(); ++i) {
			if (players->characters[i].name.equalsIgnoreCase(name)) {
				return i;
			}
		}
	}

	return -1;
}

// The character named by an optional argument. An empty name also means the
// one being played: Nancy19 scene 2622 passes "".
static uint checkCharacter(lua_State *L, int index) {
	if (lua_gettop(L) < index) {
		return g_nancy->getPlayerCharacter();
	}

	const char *name = luaL_checkstring(L, index);
	if (!*name) {
		return g_nancy->getPlayerCharacter();
	}

	const int character = findCharacter(name);
	if (character < 0) {
		luaL_error(L, "Invalid player %s", name);
	}

	return character;
}

// Player:Switch(character), which hands the game over to another character.
// Nothing happens when they are the one being played, or when there is no such
// character.
static int playerSwitch(lua_State *L) {
	const int character = findCharacter(luaL_checkstring(L, 2));
	if (character >= 0) {
		NancySceneState.changePlayerCharacter(character);
	}

	return 0;
}

// Player:HasInventoryItem(item[, character])
static int playerHasInventoryItem(lua_State *L) {
	const int16 itemID = checkInventoryItem(L, 2);
	const uint character = checkCharacter(L, 3);

	lua_pushboolean(L, NancySceneState.hasCharacterItem(character, itemID) == g_nancy->_true);
	return 1;
}

// Player:AddInventoryItem(item, intoHand[, character])
static int playerAddInventoryItem(lua_State *L) {
	const int16 itemID = checkInventoryItem(L, 2);
	luaL_checktype(L, 3, LUA_TBOOLEAN);
	const bool intoHand = lua_toboolean(L, 3) != 0;
	const uint character = checkCharacter(L, 4);

	NancySceneState.giveItemToCharacter(character, itemID, intoHand, false);
	return 0;
}

// Player:RemoveInventoryItem(item[, character])
static int playerRemoveInventoryItem(lua_State *L) {
	const int16 itemID = checkInventoryItem(L, 2);
	const uint character = checkCharacter(L, 3);

	if (character == g_nancy->getPlayerCharacter()) {
		NancySceneState.getStreams().dropViewedItem(itemID);
	}

	NancySceneState.removeItemFromCharacterInventory(character, itemID);
	return 0;
}

// The items of a character, in the order the inventory shows them
static Common::Array<int16> getCharacterItems(uint character) {
	if (character == g_nancy->getPlayerCharacter()) {
		return NancySceneState.getInventoryOrder();
	}

	const PlayerCharacterData *playerChar = (const PlayerCharacterData *)NancySceneState.getPuzzleData(PlayerCharacterData::getTag());
	if (!playerChar || character >= playerChar->inventories.size() || !playerChar->inventories[character].isValid) {
		return Common::Array<int16>();
	}

	return playerChar->inventories[character].order;
}

// Player:ClearInventory([character]), Resorting to Danger: takes away every item
static int playerClearInventory(lua_State *L) {
	const uint character = checkCharacter(L, 2);

	const INVD *inventory = GetEngineData(INVD);
	if (inventory) {
		for (const INVD::Item &item : inventory->items) {
			if (NancySceneState.hasCharacterItem(character, item.id) == g_nancy->_true) {
				NancySceneState.removeItemFromCharacterInventory(character, item.id);
			}
		}
	}

	return 0;
}

// Player:GetInventoryIndex(item[, character]), Resorting to Danger: where the
// item is in the inventory, counted from 1, or 0 when it isn't there
static int playerGetInventoryIndex(lua_State *L) {
	const int16 itemID = checkInventoryItem(L, 2);
	const Common::Array<int16> items = getCharacterItems(checkCharacter(L, 3));

	int index = 0;
	for (uint i = 0; i < items.size(); ++i) {
		if (items[i] == itemID) {
			index = i + 1;
			break;
		}
	}

	lua_pushinteger(L, index);
	return 1;
}

// Player:GetInventorySize([character]), Resorting to Danger: how many items there are
static int playerGetInventorySize(lua_State *L) {
	lua_pushinteger(L, getCharacterItems(checkCharacter(L, 2)).size());
	return 1;
}

// The journal and the task list are filled by scripts, which hand out an entry
// when its conditions hold. Every entry is handed out once per character; the UI
// only shows the ones of the character being played.

static ScriptJournalData *getJournalData(uint character) {
	if (character >= kMaxPlayerCharacters) {
		return nullptr;
	}

	return (ScriptJournalData *)NancySceneState.getPuzzleData(ScriptJournalData::getTag());
}

// Player:AddJournalEntry(heading, text[, character])
static int playerAddJournalEntry(lua_State *L) {
	const Common::String heading = luaL_checkstring(L, 2);
	const Common::String text = luaL_checkstring(L, 3);
	const uint character = checkCharacter(L, 4);

	ScriptJournalData *data = getJournalData(character);
	if (!data) {
		return 0;
	}

	for (const ScriptJournalData::JournalEntry &entry : data->journalEntries[character]) {
		if (entry.heading.equalsIgnoreCase(heading) && entry.text.equalsIgnoreCase(text)) {
			return 0;
		}
	}

	ScriptJournalData::JournalEntry entry;
	entry.heading = heading;
	entry.text = text;
	data->journalEntries[character].push_back(entry);

	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	if (ui && character == g_nancy->getPlayerCharacter()) {
		ui->addJournalEntry(heading, text);
	}

	return 0;
}

static void setTaskCompletion(lua_State *L, int index, uint character, const Common::String &text) {
	SceneContext *context = LuaState::getContext(L);
	if (!context) {
		return;
	}

	Common::Array<State::Scene::TaskCompletion> &completions = NancySceneState.getTaskCompletions();
	for (uint i = 0; i < completions.size(); ++i) {
		const State::Scene::TaskCompletion &completion = completions[i];
		if (completion.character == character && completion.text.equalsIgnoreCase(text)) {
			luaL_unref(completion.context->getLua(), LUA_REGISTRYINDEX, completion.ref);
			completions.remove_at(i);
			break;
		}
	}

	State::Scene::TaskCompletion completion;
	completion.context = context;
	completion.character = character;
	completion.text = text;
	lua_pushvalue(L, index);
	completion.ref = luaL_ref(L, LUA_REGISTRYINDEX);
	completions.push_back(completion);
}

bool isTaskComplete(const Common::String &text) {
	const uint character = g_nancy->getPlayerCharacter();
	for (const State::Scene::TaskCompletion &completion : NancySceneState.getTaskCompletions()) {
		if (completion.character != character || !completion.text.equalsIgnoreCase(text)) {
			continue;
		}

		lua_State *L = completion.context->getLua();
		lua_rawgeti(L, LUA_REGISTRYINDEX, completion.ref);
		if (!LuaState::call(L, 0, 1, "Error in the completion function of a task")) {
			return false;
		}

		const bool isComplete = lua_toboolean(L, -1) != 0;
		lua_pop(L, 1);
		return isComplete;
	}

	return true;
}

void forgetTaskCompletions(SceneContext *context) {
	Common::Array<State::Scene::TaskCompletion> &completions = NancySceneState.getTaskCompletions();
	for (uint i = 0; i < completions.size();) {
		if (completions[i].context == context) {
			completions.remove_at(i);
		} else {
			++i;
		}
	}
}

// Player:AddTask(text, flag[, character]): the task can be checked off once the
// flag is set. Nancy24 gives a function that says whether it is done instead.
static int playerAddTask(lua_State *L) {
	const Common::String text = luaL_checkstring(L, 2);
	const uint character = checkCharacter(L, 4);

	Common::String flagName;
	if (lua_isfunction(L, 3)) {
		setTaskCompletion(L, 3, character, text);
	} else {
		flagName = luaL_checkstring(L, 3);
	}

	ScriptJournalData *data = getJournalData(character);
	if (!data) {
		return 0;
	}

	for (const ScriptJournalData::Task &task : data->tasks[character]) {
		if (task.text.equalsIgnoreCase(text)) {
			return 0;
		}
	}

	ScriptJournalData::Task task;
	task.text = text;
	task.flagName = flagName;
	data->tasks[character].push_back(task);

	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	if (ui && character == g_nancy->getPlayerCharacter()) {
		ui->addTasklistEntry(text, findFlag(flagName));
	}

	return 0;
}

// Player:LoadTaskFlag(text, flag[, character]): gives a task that has none its flag
static int playerLoadTaskFlag(lua_State *L) {
	const Common::String text = luaL_checkstring(L, 2);
	const Common::String flagName = luaL_checkstring(L, 3);
	const uint character = checkCharacter(L, 4);

	ScriptJournalData *data = getJournalData(character);
	if (!data) {
		return 0;
	}

	for (ScriptJournalData::Task &task : data->tasks[character]) {
		if (task.text.equalsIgnoreCase(text) && task.flagName.empty()) {
			task.flagName = flagName;
		}
	}

	return 0;
}

// Player:LoadTaskCompletion(text, function[, character]), Nancy24: gives a task
// the function that says whether it is done, as the task list does once it
// gets loaded. A task that was checked off but isn't done anymore gets unchecked.
static int playerLoadTaskCompletion(lua_State *L) {
	const Common::String text = luaL_checkstring(L, 2);
	if (!lua_isfunction(L, 3)) {
		return luaL_argerror(L, 3, "Completion argument must be a function");
	}

	lua_settop(L, 3);
	const uint character = checkCharacter(L, 4);
	setTaskCompletion(L, 3, character, text);

	TasklistData *tasklistData = (TasklistData *)NancySceneState.getPuzzleData(TasklistData::getTag());
	if (!tasklistData || character != g_nancy->getPlayerCharacter()) {
		return 0;
	}

	for (uint i = 0; i < tasklistData->checkedEntries.size(); ++i) {
		if (tasklistData->checkedEntries[i].equalsIgnoreCase(text)) {
			if (!isTaskComplete(text)) {
				tasklistData->checkedEntries.remove_at(i);

				UI::NDUI::Manager *ui = NancySceneState.getNDUI();
				if (ui) {
					ui->takeAction(UI::NDUI::kActionSetValue, text, 0.0);
				}
			}

			break;
		}
	}

	return 0;
}

void showPlayerEntries() {
	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	const uint character = g_nancy->getPlayerCharacter();
	ScriptJournalData *data = getJournalData(character);
	if (!ui || !data) {
		return;
	}

	for (const ScriptJournalData::JournalEntry &entry : data->journalEntries[character]) {
		ui->addJournalEntry(entry.heading, entry.text);
	}

	for (const ScriptJournalData::Task &task : data->tasks[character]) {
		ui->addTasklistEntry(task.text, findFlag(task.flagName));
	}
}

void hidePlayerEntries(uint character) {
	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	ScriptJournalData *data = getJournalData(character);
	if (!ui || !data) {
		return;
	}

	for (const ScriptJournalData::JournalEntry &entry : data->journalEntries[character]) {
		ui->removeJournalEntry(entry.text);
	}

	for (const ScriptJournalData::Task &task : data->tasks[character]) {
		ui->removeTasklistEntry(task.text);
	}
}

// Player.time is the clock of the game, as {days, hours, minutes}. Player.name
// is the character being played.
static int playerIndex(lua_State *L) {
	const Common::String key = luaL_checkstring(L, 2);

	if (key == "time") {
		const Time time = NancySceneState.getPlayerTime();
		lua_createtable(L, 0, 3);
		lua_pushinteger(L, time.getDays());
		lua_setfield(L, -2, "days");
		lua_pushinteger(L, time.getHours());
		lua_setfield(L, -2, "hours");
		lua_pushinteger(L, time.getMinutes());
		lua_setfield(L, -2, "minutes");
		return 1;
	}

	if (key == "name") {
		const PCUI *players = GetEngineData(PCUI);
		const uint character = g_nancy->getPlayerCharacter();
		lua_pushstring(L, players && character < players->characters.size() ? players->characters[character].name.c_str() : "");
		return 1;
	}

	// Nancy22: the stream of the item that is being looked at, or ""
	if (key == "curViewableStream") {
		Common::String streamName;
		const INVD *items = GetEngineData(INVD);
		if (items) {
			for (const INVD::Item &item : items->items) {
				if (item.kind == UI::NDUI::InvButton::kItemView &&
						NancySceneState.getStreams().isRunning(UI::NDUI::InvButton::getStreamName(item.name))) {
					streamName = UI::NDUI::InvButton::getStreamName(item.name);
					break;
				}
			}
		}

		lua_pushstring(L, streamName.c_str());
		return 1;
	}

	return indexFunctions(L);
}

static int playerNewIndex(lua_State *L) {
	const Common::String key = luaL_checkstring(L, 2);
	if (key != "time") {
		return luaL_error(L, "Player does not have field %s", key.c_str());
	}

	luaL_checktype(L, 3, LUA_TTABLE);

	static const char *const kFieldNames[] = { "days", "hours", "minutes" };
	int values[3] = { 0, 0, 0 };
	for (uint i = 0; i < 3; ++i) {
		if (!readField(L, 3, kFieldNames[i], values[i])) {
			return luaL_error(L, "Player.time must have a field '%s'", kFieldNames[i]);
		}
	}

	NancySceneState.setPlayerClock((uint32)values[0] * 86400000 + (uint32)values[1] * 3600000 + (uint32)values[2] * 60000);
	return 0;
}

// The phone book and the text messages of the cell phone are kept by a record of
// the scripts, which goes by the name "PhoneManager"
static const char *const kPhoneManagerName = "PhoneManager";

// Player:AddCellPhoneNumber(contact[, character])
static int playerAddCellPhoneNumber(lua_State *L) {
	UI::NDUI::Action action;
	action.type = UI::NDUI::kActionSetText;
	action.target = kPhoneManagerName;
	action.text = luaL_checkstring(L, 2);
	deliverMessage(L, "setText", action);
	return 0;
}

// Player:SendCellPhoneText(message[, character]), where the message is a number
static int playerSendCellPhoneText(lua_State *L) {
	UI::NDUI::Action action;
	action.type = UI::NDUI::kActionSetValue;
	action.target = kPhoneManagerName;
	action.hasValue = true;
	action.value = luaL_checkinteger(L, 2);
	deliverMessage(L, "setValue", action);
	return 0;
}

static const luaL_Reg kPlayerFunctions[] = {
	{ "__index", playerIndex },
	{ "__newindex", playerNewIndex },
	{ "AddCellPhoneNumber", playerAddCellPhoneNumber },
	{ "SendCellPhoneText", playerSendCellPhoneText },
	{ "Switch", playerSwitch },
	{ "HasInventoryItem", playerHasInventoryItem },
	{ "AddInventoryItem", playerAddInventoryItem },
	{ "RemoveInventoryItem", playerRemoveInventoryItem },
	{ "ClearInventory", playerClearInventory },
	{ "GetInventoryIndex", playerGetInventoryIndex },
	{ "GetInventorySize", playerGetInventorySize },
	{ "AddJournalEntry", playerAddJournalEntry },
	{ "AddTask", playerAddTask },
	{ "LoadTaskFlag", playerLoadTaskFlag },
	{ "LoadTaskCompletion", playerLoadTaskCompletion },
	{ nullptr, nullptr }
};

bool findText(const Common::String &key, Common::String &text) {
	static const char *const kTableNames[] = { "AUTOTEXT", "CONVO" };

	// Nancy25 has an autotext entry for the empty key, which means no text
	if (key.empty()) {
		return false;
	}

	for (const char *tableName : kTableNames) {
		const CVTX *table = (const CVTX *)g_nancy->getEngineData(tableName);
		if (table && table->texts.contains(key)) {
			text = table->texts[key];
			return true;
		}
	}

	return false;
}

// Message, which has the UI do something to one of its panels or controls

struct MessageActionName {
	const char *name;
	int32 type;
};

static const MessageActionName kMessageActionNames[] = {
	{ "none", UI::NDUI::kActionNone },
	{ "show", UI::NDUI::kActionShow },
	{ "hide", UI::NDUI::kActionHide },
	{ "toggleHidden", UI::NDUI::kActionToggle },
	{ "enable", UI::NDUI::kActionEnable },
	{ "disable", UI::NDUI::kActionDisable },
	{ "toggleDisabled", UI::NDUI::kActionToggleEnabled },
	{ "addText", UI::NDUI::kActionAddText },
	{ "setText", UI::NDUI::kActionSetText },
	{ "setValue", UI::NDUI::kActionSetValue },
	{ "setImage", UI::NDUI::kActionSetImage },
	{ "expand", UI::NDUI::kActionExpand },
	{ "collapse", UI::NDUI::kActionCollapse },
	{ "toggleCollapsed", UI::NDUI::kActionToggleCollapsed },
	{ "getValue", UI::NDUI::kActionQuery },
	{ "getText", UI::NDUI::kActionGetText },
	{ "showItem", UI::NDUI::kActionShowItem },
	{ "hideItem", UI::NDUI::kActionHideItem },
	{ "cycleFocus", UI::NDUI::kActionCycleFocus },
	{ "beginFlash", UI::NDUI::kActionBeginFlash },
	{ "endFlash", UI::NDUI::kActionEndFlash },
	{ "setLocation", UI::NDUI::kActionSetLocation }
};

// Message:Send(action, target[, value[, text[, isTextKey]]])
// The target is a scene, a record that was given a name for it, or a part of
// the UI. Returns whether a scene or a record took the message.
// The text is the key of an autotext entry, unless it says otherwise.
static int messageSend(lua_State *L) {
	const char *actionName = luaL_checkstring(L, 2);
	const char *target = luaL_checkstring(L, 3);

	const MessageActionName *named = nullptr;
	for (const MessageActionName &action : kMessageActionNames) {
		if (scumm_stricmp(action.name, actionName) == 0) {
			named = &action;
		}
	}

	if (!named) {
		return luaL_error(L, "Action type '%s' invalid", actionName);
	}

	UI::NDUI::Action action;
	action.type = named->type;
	action.target = target;
	action.hasValue = true;

	const int numArgs = lua_gettop(L);
	if (numArgs > 3) {
		action.value = luaL_checknumber(L, 4);
	}

	if (numArgs > 4) {
		action.text = luaL_checkstring(L, 5);
	}

	const bool isTextKey = numArgs > 5 ? lua_toboolean(L, 6) : true;
	if (isTextKey && !action.text.empty()) {
		const Common::String key = action.text;
		if (!findText(key, action.text)) {
			return luaL_error(L, "Autotext reference '%s' invalid", key.c_str());
		}
	}

	lua_pushboolean(L, deliverMessage(L, named->name, action));
	return 1;
}

// Message:EncodeRect(rect), the value "setImage" takes a source rect as
static int messageEncodeRect(lua_State *L) {
	const ScriptRect &rect = checkRect(L, 2);
	lua_pushnumber(L, UI::NDUI::encodeRect(rect.left, rect.top, rect.right, rect.bottom));
	return 1;
}

// Message:DecodeRect(value), Lights, Camera, Curses: the rect EncodeRect
// made the value out of
static int messageDecodeRect(lua_State *L) {
	pushRect(L, ScriptRect(UI::NDUI::decodeRect(luaL_checknumber(L, 2))));
	return 1;
}

static const luaL_Reg kMessageFunctions[] = {
	{ "__index", indexFunctions },
	{ "Send", messageSend },
	{ "EncodeRect", messageEncodeRect },
	{ "DecodeRect", messageDecodeRect },
	{ nullptr, nullptr }
};

// Viewport

static int viewportIndex(lua_State *L) {
	const Common::String key = luaL_checkstring(L, 2);

	if (key == "size") {
		const VIEW *viewport = GetEngineData(VIEW);
		assert(viewport);
		const ScriptBootData *boot = (const ScriptBootData *)g_nancy->getEngineData("ScriptBootData");
		const int uiHeight = boot ? boot->viewportUIHeight : 0;
		pushRect(L, ScriptRect(0, 0, viewport->screenPosition.width(), viewport->screenPosition.height() - uiHeight));
		return 1;
	} else if (key == "location") {
		// Where the viewport is on the screen
		const VIEW *viewport = GetEngineData(VIEW);
		assert(viewport);
		pushRect(L, ScriptRect(viewport->screenPosition));
		return 1;
	}

	lua_pushnil(L);
	return 1;
}

static const luaL_Reg kViewportFunctions[] = {
	{ "__index", viewportIndex },
	{ nullptr, nullptr }
};

// Log:Write(text), or from Nancy26 on, Log:Write(location, text)
static int logWrite(lua_State *L) {
	if (lua_gettop(L) >= 3) {
		debugC(1, kDebugScene, "Script: %s: %s", luaL_checkstring(L, 2), luaL_checkstring(L, 3));
	} else {
		debugC(1, kDebugScene, "Script: %s", luaL_checkstring(L, 2));
	}

	return 0;
}

// Log:Assert(condition, text) writes down the text when the condition doesn't hold
static int logAssert(lua_State *L) {
	if (!lua_toboolean(L, 2)) {
		luaL_where(L, 1);
		debugC(1, kDebugScene, "Script assertion failed: %s%s", lua_tostring(L, -1), luaL_optstring(L, 3, ""));
		lua_pop(L, 1);
	}

	return 0;
}

// Formats the parameters from index 2 on with string.format, and leaves the
// text, or the error when formatting failed, on the stack
static bool formatLogText(lua_State *L) {
	const int top = lua_gettop(L);
	lua_getglobal(L, "string");
	lua_getfield(L, -1, "format");
	lua_remove(L, -2);
	for (int i = 2; i <= top; ++i) {
		lua_pushvalue(L, i);
	}

	return lua_pcall(L, top - 1, 1, 0) == 0;
}

// Log:Format(format, ...), Nancy31: writes down the text string.format makes
static int logFormat(lua_State *L) {
	if (!formatLogText(L)) {
		debugC(1, kDebugScene, "Script warning: Log:Format: Failed string format: %s", lua_tostring(L, -1));
		return 0;
	}

	luaL_where(L, 1);
	debugC(1, kDebugScene, "Script: %s%s", lua_tostring(L, -1), lua_tostring(L, -2));
	return 0;
}

// Log:Stack(format, ...), Nancy31: writes down the formatted text with the
// stack traceback of the script that called it
static int logStack(lua_State *L) {
	if (!formatLogText(L)) {
		debugC(1, kDebugScene, "Script warning: Log:Stack: Failed string format: %s", lua_tostring(L, -1));
		return 0;
	}

	const int textIndex = lua_gettop(L);
	lua_getglobal(L, "debug");
	if (lua_istable(L, -1)) {
		lua_getfield(L, -1, "traceback");
		lua_remove(L, -2);
		lua_pushvalue(L, textIndex);
		lua_pushinteger(L, 2);
		if (lua_pcall(L, 2, 1, 0) != 0) {
			debugC(1, kDebugScene, "Script warning: Log:Stack: Failed debug traceback: %s", lua_tostring(L, -1));
			return 0;
		}
	}

	debugC(1, kDebugScene, "Script: %s", lua_isstring(L, -1) ? lua_tostring(L, -1) : lua_tostring(L, textIndex));
	return 0;
}

// Log:Watch(function) and Log:Clear() are for the debug console of the original,
// which isn't there
static int logWatch(lua_State *L) {
	luaL_checktype(L, 2, LUA_TFUNCTION);
	return 0;
}

static int logClear(lua_State *L) {
	return 0;
}

// Log:ShowWarning(text), Nancy22: a warning the original shows in its debug output
static int logShowWarning(lua_State *L) {
	debugC(1, kDebugScene, "Script warning: %s", luaL_checkstring(L, 2));
	return 0;
}

// Log:AddManager(name, function), Nancy22: a function that describes a manager,
// which the original shows in its cheat dialog, and list_managers prints here
static int logAddManager(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);
	SceneContext *context = LuaState::getContext(L);
	if (!context) {
		return luaL_error(L, "Tried to add a manager from a non-scene Lua environment");
	}

	luaL_checktype(L, 3, LUA_TFUNCTION);
	lua_settop(L, 3);
	if (!context->addManager(name)) {
		return luaL_error(L, "Manager name %s already taken", name);
	}

	return 0;
}

static const luaL_Reg kLogFunctions[] = {
	{ "__index", indexFunctions },
	{ "Write", logWrite },
	{ "WriteNaked", logWrite },	// Resorting to Danger: without the time in front
	{ "Assert", logAssert },
	{ "Watch", logWatch },
	{ "Clear", logClear },
	{ "ShowWarning", logShowWarning },
	{ "AddManager", logAddManager },
	{ "Format", logFormat },
	{ "Stack", logStack },
	{ nullptr, nullptr }
};

// UI, Nancy19: makes and takes away the controls of the panels. The scripts of
// a panel make the controls that come from a template themselves. Only the
// scripts of Nancy22 use it, e.g. for the responses of the conversations.

// UI:CreateObject(panel, name, template[, loadName[, ...]]), which gives whether
// the control was made
static int uiCreateObject(lua_State *L) {
	const char *parentName = luaL_checkstring(L, 2);
	const char *name = luaL_checkstring(L, 3);
	const char *templateName = luaL_checkstring(L, 4);

	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	lua_pushboolean(L, ui && ui->createObject(name, templateName, parentName));
	return 1;
}

// UI:DestroyObject(name)
static int uiDestroyObject(lua_State *L) {
	const char *name = luaL_checkstring(L, 2);

	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	lua_pushboolean(L, ui && ui->destroyObject(name));
	return 1;
}

static const luaL_Reg kUIFunctions[] = {
	{ "__index", indexFunctions },
	{ "CreateObject", uiCreateObject },
	{ "DestroyObject", uiDestroyObject },
	{ nullptr, nullptr }
};

// Autotext, for the captions

// Autotext:RemoveCC(anything) takes down the caption that shows. The original
// only checks which caption it is when no parameter is given, which no script does.
static int autotextRemoveCC(lua_State *L) {
	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	if (ui) {
		ui->setCaption(Common::String());
	}

	lua_pushboolean(L, true);
	return 1;
}

// Autotext.<key> is the text of that key, or nil when there is none
static int autotextIndex(lua_State *L) {
	indexFunctions(L);
	if (!lua_isnil(L, -1) || lua_type(L, 2) != LUA_TSTRING) {
		return 1;
	}

	lua_pop(L, 1);

	Common::String text;
	if (findText(lua_tostring(L, 2), text)) {
		lua_pushstring(L, text.c_str());
	} else {
		lua_pushnil(L);
	}

	return 1;
}

// Autotext:ShowCC(key[, show]) puts up the text of a key as the caption, and gives
// a number for it that goes up with every caption; -1 when there is no such text.
// Only Nancy22 calls it, always with show set.
static int autotextShowCC(lua_State *L) {
	static int numShown = 0;

	const char *key = luaL_checkstring(L, 2);
	Common::String text;
	if (!findText(key, text)) {
		lua_pushinteger(L, -1);
		return 1;
	}

	UI::NDUI::Manager *ui = NancySceneState.getNDUI();
	if (ui) {
		ui->setCaption(text);
	}

	lua_pushinteger(L, ++numShown);
	return 1;
}

// Autotext:SafeGet(key), Nancy31: the text of a key, or a note that it is missing
static int autotextSafeGet(lua_State *L) {
	const char *key = luaL_checkstring(L, 2);
	Common::String text;
	if (!findText(key, text)) {
		text = Common::String::format("Missing autotext: '%s'", key);
	}

	lua_pushstring(L, text.c_str());
	return 1;
}

static const luaL_Reg kAutotextFunctions[] = {
	{ "__index", autotextIndex },
	{ "SafeGet", autotextSafeGet },
	{ "ShowCC", autotextShowCC },
	{ "RemoveCC", autotextRemoveCC },
	{ nullptr, nullptr }
};

// TODO: The Generics and UIMgr objects, and Log:WriteAll
void registerGameAPI(lua_State *L) {
	registerGlobal(L, "Flags", "ND.Flags", kFlagsFunctions);
	registerGlobal(L, "VarTable", "ND.VarTable", kVarTableFunctions);
	if (g_nancy->getGameType() >= kGameTypeNancy1New) {
		registerGlobal(L, "StrTable", "ND.StrTable", kStrTableFunctions);
	}

	registerGlobal(L, "Z", "ND.ZHelper", kZFunctions);
	luaL_getmetatable(L, "ND.ZHelper");
	lua_pushnumber(L, 0.0);
	lua_setfield(L, -2, "middle");
	if (g_nancy->getGameType() >= kGameTypeNancy21) {
		// The range z gets kept in
		lua_pushnumber(L, -1.0);
		lua_setfield(L, -2, "min");
		lua_pushnumber(L, 8.9);
		lua_setfield(L, -2, "max");
	}
	lua_pop(L, 1);

	registerType(L, kCursorIndexType, kCursorIndexFunctions);
	registerGlobal(L, "Cursor", "ND.Cursor", kCursorFunctions);

	registerType(L, kSoundChannelType, kSoundChannelFunctions);
	registerGlobal(L, "SoundChannel", "ND.SoundHelper", kSoundChannelHelperFunctions);
	registerGlobal(L, "Sound", "ND.Sound", kSoundFunctions);

	registerGlobal(L, "Scene", "ND.Scene", kSceneFunctions);
	registerGlobal(L, "Autotext", "ND.Autotext", kAutotextFunctions);
	// What starts a new line in a text
	luaL_getmetatable(L, "ND.Autotext");
	lua_pushstring(L, "<n>");
	lua_setfield(L, -2, "newline");
	lua_pop(L, 1);
	// Nancy25 has no Streams object, its functions are in Scene and Game
	if (g_nancy->getGameType() < kGameTypeNancy25) {
		registerGlobal(L, "Streams", "ND.Streams", kStreamsFunctions);
		luaL_getmetatable(L, "ND.Streams");
		lua_pushstring(L, State::SceneStreamManager::getMainStreamName());
		lua_setfield(L, -2, "mainName");
		lua_pop(L, 1);
	}

	registerGlobal(L, "Player", "ND.CurPlayer", kPlayerFunctions);
	registerGlobal(L, "Message", "ND.Message", kMessageFunctions);
	registerGlobal(L, "Viewport", "ND.Viewport", kViewportFunctions);

	registerType(L, kKeyType, kKeyFunctions);
	registerGlobal(L, "Key", "ND.KeyHelper", kKeyHelperFunctions);

	registerGlobal(L, "Game", "ND.Game", kGameFunctions);
	registerGlobal(L, "Draw", "ND.Draw", kDrawFunctions);
	registerGlobal(L, "Save", "ND.Save", kSaveFunctions);
	registerGlobal(L, "Load", "ND.Load", kLoadFunctions);
	registerGlobal(L, "Log", "ND.Log", kLogFunctions);
	registerGlobal(L, "UI", "ND.UIMgr", kUIFunctions);
}

} // End of namespace Script
} // End of namespace Nancy

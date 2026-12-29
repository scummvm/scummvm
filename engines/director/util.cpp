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

#include "common/events.h"
#include "common/file.h"
#include "common/keyboard.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/punycode.h"
#include "common/str-array.h"
#include "common/system.h"
#include "common/tokenizer.h"
#include "common/util.h"
#include "common/xpfloat.h"
#include "common/compression/deflate.h"

#include "director/types.h"
#include "graphics/macgui/macmenu.h"
#include "graphics/macgui/macwindowmanager.h"
#include "image/pict.h"
#include "gui/filebrowser-dialog.h"
#include "gui/message.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/movie.h"
#include "director/lingo/lingo.h"

namespace Director {

static const struct MacKeyCodeMapping {
	Common::KeyCode scummvm;
	int mac;
} MackeyCodeMappings[] = {
	{ Common::KEYCODE_ESCAPE,		53 },
	{ Common::KEYCODE_F1,			122 },
	{ Common::KEYCODE_F2,			120 },
	{ Common::KEYCODE_F3,			99 },
	{ Common::KEYCODE_F4,			118 },
	{ Common::KEYCODE_F5,			96 },
	{ Common::KEYCODE_F6,			97 },
	{ Common::KEYCODE_F7,			98 },
	{ Common::KEYCODE_F8,			100 },
	{ Common::KEYCODE_F9,			101 },
	{ Common::KEYCODE_F10,			109 },
	{ Common::KEYCODE_F11,			103 },
	{ Common::KEYCODE_F12,			111 },
	{ Common::KEYCODE_F13,			105 }, // mirrored by print
	{ Common::KEYCODE_F14,			107 }, // mirrored by scroll lock
	{ Common::KEYCODE_F15,			113 }, // mirrored by pause

	{ Common::KEYCODE_BACKQUOTE,	10 },
	{ Common::KEYCODE_1,			18 },
	{ Common::KEYCODE_2,			19 },
	{ Common::KEYCODE_3,			20 },
	{ Common::KEYCODE_4,			21 },
	{ Common::KEYCODE_5,			23 },
	{ Common::KEYCODE_6,			22 },
	{ Common::KEYCODE_7,			26 },
	{ Common::KEYCODE_8,			28 },
	{ Common::KEYCODE_9,			25 },
	{ Common::KEYCODE_0,			29 },
	{ Common::KEYCODE_MINUS,		27 },
	{ Common::KEYCODE_EQUALS,		24 },
	{ Common::KEYCODE_BACKSPACE,	51 },

	{ Common::KEYCODE_TAB,			48 },
	{ Common::KEYCODE_q,			12 },
	{ Common::KEYCODE_w,			13 },
	{ Common::KEYCODE_e,			14 },
	{ Common::KEYCODE_r,			15 },
	{ Common::KEYCODE_t,			17 },
	{ Common::KEYCODE_y,			16 },
	{ Common::KEYCODE_u,			32 },
	{ Common::KEYCODE_i,			34 },
	{ Common::KEYCODE_o,			31 },
	{ Common::KEYCODE_p,			35 },
	{ Common::KEYCODE_LEFTBRACKET,	33 },
	{ Common::KEYCODE_RIGHTBRACKET,	30 },
	{ Common::KEYCODE_BACKSLASH,	42 },

	{ Common::KEYCODE_CAPSLOCK,		57 },
	{ Common::KEYCODE_a,			0 },
	{ Common::KEYCODE_s,			1 },
	{ Common::KEYCODE_d,			2 },
	{ Common::KEYCODE_f,			3 },
	{ Common::KEYCODE_g,			5 },
	{ Common::KEYCODE_h,			4 },
	{ Common::KEYCODE_j,			38 },
	{ Common::KEYCODE_k,			40 },
	{ Common::KEYCODE_l,			37 },
	{ Common::KEYCODE_SEMICOLON,	41 },
	{ Common::KEYCODE_QUOTE,		39 },
	{ Common::KEYCODE_RETURN,		36 },

	{ Common::KEYCODE_LSHIFT,		56 },
	{ Common::KEYCODE_z,			6 },
	{ Common::KEYCODE_x,			7 },
	{ Common::KEYCODE_c,			8 },
	{ Common::KEYCODE_v,			9 },
	{ Common::KEYCODE_b,			11 },
	{ Common::KEYCODE_n,			45 },
	{ Common::KEYCODE_m,			46 },
	{ Common::KEYCODE_COMMA,		43 },
	{ Common::KEYCODE_PERIOD,		47 },
	{ Common::KEYCODE_SLASH,		44 },
	{ Common::KEYCODE_RSHIFT,		56 },

	{ Common::KEYCODE_LCTRL,		59 }, // control
	{ Common::KEYCODE_LALT,			58 }, // option
	{ Common::KEYCODE_LSUPER,		55 }, // command
	{ Common::KEYCODE_SPACE,		49 },
	{ Common::KEYCODE_RSUPER,		55 }, // command
	{ Common::KEYCODE_RALT,			58 }, // option
	{ Common::KEYCODE_RCTRL,		59 }, // control

	{ Common::KEYCODE_LEFT,			123 },
	{ Common::KEYCODE_RIGHT,		124 },
	{ Common::KEYCODE_DOWN,			125 },
	{ Common::KEYCODE_UP,			126 },

	{ Common::KEYCODE_NUMLOCK,		71 },
	{ Common::KEYCODE_KP_EQUALS,	81 },
	{ Common::KEYCODE_KP_DIVIDE,	75 },
	{ Common::KEYCODE_KP_MULTIPLY,	67 },

	{ Common::KEYCODE_KP7,			89 },
	{ Common::KEYCODE_KP8,			91 },
	{ Common::KEYCODE_KP9,			92 },
	{ Common::KEYCODE_KP_MINUS,		78 },

	{ Common::KEYCODE_KP4,			86 },
	{ Common::KEYCODE_KP5,			87 },
	{ Common::KEYCODE_KP6,			88 },
	{ Common::KEYCODE_KP_PLUS,		69 },

	{ Common::KEYCODE_KP1,			83 },
	{ Common::KEYCODE_KP2,			84 },
	{ Common::KEYCODE_KP3,			85 },

	{ Common::KEYCODE_KP0,			82 },
	{ Common::KEYCODE_KP_PERIOD,	65 },
	{ Common::KEYCODE_KP_ENTER,		76 },

	{ Common::KEYCODE_MENU,			50 }, // international
	{ Common::KEYCODE_PRINT,		105 }, // mirrored by F13
	{ Common::KEYCODE_SCROLLOCK,	107 }, // mirrored by F14
	{ Common::KEYCODE_PAUSE,		113 }, // mirrored by F15
	{ Common::KEYCODE_INSERT,		114 },
	{ Common::KEYCODE_HOME,			115 },
	{ Common::KEYCODE_PAGEUP,		116 },
	{ Common::KEYCODE_DELETE,		117 },
	{ Common::KEYCODE_END,			119 },
	{ Common::KEYCODE_PAGEDOWN,		121 },

	{ Common::KEYCODE_INVALID,		0 }
};

static const struct WinKeyCodeMapping {
	Common::KeyCode scummvm;
	int win;
} WinkeyCodeMappings[] = {
	{ Common::KEYCODE_BACKSPACE,	0x08 },
	{ Common::KEYCODE_TAB,			0x09 },
	{ Common::KEYCODE_CAPSLOCK,		0x14 },

	{ Common::KEYCODE_SPACE,		0x20 },
	{ Common::KEYCODE_MENU,			0x12 },
	{ Common::KEYCODE_CANCEL, 		0x03 },
	{ Common::KEYCODE_RETURN,		0x0D },
	{ Common::KEYCODE_PAUSE,		0x13 },
	{ Common::KEYCODE_CAPSLOCK,		0x14 },
	{ Common::KEYCODE_PRINT,		0x2A },

	{ Common::KEYCODE_0,			0x30 },
	{ Common::KEYCODE_1,			0x31 },
	{ Common::KEYCODE_2,			0x32 },
	{ Common::KEYCODE_3,			0x33 },
	{ Common::KEYCODE_4,			0x34 },
	{ Common::KEYCODE_5,			0x35 },
	{ Common::KEYCODE_6,			0x36 },
	{ Common::KEYCODE_7,			0x37 },
	{ Common::KEYCODE_8,			0x38 },
	{ Common::KEYCODE_9,			0x39 },

	{ Common::KEYCODE_a,			0x41 },
	{ Common::KEYCODE_b,			0x42 },
	{ Common::KEYCODE_c,			0x43 },
	{ Common::KEYCODE_d,			0x44 },
	{ Common::KEYCODE_e,			0x45 },
	{ Common::KEYCODE_f,			0x46 },
	{ Common::KEYCODE_g,			0x47 },
	{ Common::KEYCODE_h,			0x48 },
	{ Common::KEYCODE_i,			0x49 },
	{ Common::KEYCODE_j,			0x4A },
	{ Common::KEYCODE_k,			0x4B },
	{ Common::KEYCODE_l,			0x4C },
	{ Common::KEYCODE_m,			0x4D },
	{ Common::KEYCODE_n,			0x4E },
	{ Common::KEYCODE_o,			0x4F },
	{ Common::KEYCODE_p,			0x50 },
	{ Common::KEYCODE_q,			0x51 },
	{ Common::KEYCODE_r,			0x52 },
	{ Common::KEYCODE_s,			0x53 },
	{ Common::KEYCODE_t,			0x54 },
	{ Common::KEYCODE_u,			0x55 },
	{ Common::KEYCODE_v,			0x56 },
	{ Common::KEYCODE_w,			0x57 },
	{ Common::KEYCODE_x,			0x58 },
	{ Common::KEYCODE_y,			0x59 },
	{ Common::KEYCODE_z,			0x5A },

	{ Common::KEYCODE_KP0,			0x60 },
	{ Common::KEYCODE_KP1,			0x61 },
	{ Common::KEYCODE_KP2,			0x62 },
	{ Common::KEYCODE_KP3,			0x63 },
	{ Common::KEYCODE_KP4,			0x64 },
	{ Common::KEYCODE_KP5,			0x65 },
	{ Common::KEYCODE_KP6,			0x66 },
	{ Common::KEYCODE_KP7,			0x67 },
	{ Common::KEYCODE_KP8,			0x68 },
	{ Common::KEYCODE_KP9,			0x69 },

	{ Common::KEYCODE_KP_PLUS,		0x6B },
	{ Common::KEYCODE_KP_MULTIPLY,	0x6A },
	{ Common::KEYCODE_KP_DIVIDE,	0x6F },
	{ Common::KEYCODE_KP_MINUS,		0x6D },

	{ Common::KEYCODE_F1,			0x70 },
	{ Common::KEYCODE_F2,			0x71 },
	{ Common::KEYCODE_F3,			0x72 },
	{ Common::KEYCODE_F4,			0x73 },
	{ Common::KEYCODE_F5,			0x74 },
	{ Common::KEYCODE_F6,			0x75 },
	{ Common::KEYCODE_F7,			0x76 },
	{ Common::KEYCODE_F8,			0x77 },
	{ Common::KEYCODE_F9,			0x78 },
	{ Common::KEYCODE_F10,			0x79 },
	{ Common::KEYCODE_F11,			0x7A },
	{ Common::KEYCODE_F12,			0x7B },
	{ Common::KEYCODE_F13,			0x7C },
	{ Common::KEYCODE_F14,			0x7D },
	{ Common::KEYCODE_F15,			0x7E },
	{ Common::KEYCODE_F16,			0x7F },
	{ Common::KEYCODE_F17,			0x80 },
	{ Common::KEYCODE_F18,			0x81 },

	{ Common::KEYCODE_LEFT,			0x25 },
	{ Common::KEYCODE_RIGHT,		0x27 },
	{ Common::KEYCODE_DOWN,			0x28 },
	{ Common::KEYCODE_UP,			0x26 },

	{ Common::KEYCODE_NUMLOCK,		0x90 },
	{ Common::KEYCODE_SCROLLOCK,	0x91 },
	{ Common::KEYCODE_SLEEP,		0x5F },
	{ Common::KEYCODE_INSERT,		0x2D },
	{ Common::KEYCODE_HELP,			0x2F },
	{ Common::KEYCODE_SELECT, 		0x29 },
	{ Common::KEYCODE_HOME,			0x24 },
	{ Common::KEYCODE_PRINT,		0x2A },
	{ Common::KEYCODE_ESCAPE, 		0x18 },
	{ Common::KEYCODE_PAGEUP,		0x21 },
	{ Common::KEYCODE_DELETE,		0x2E },
	{ Common::KEYCODE_END,			0x23 },
	{ Common::KEYCODE_PAGEDOWN,		0x22 },

	{ Common::KEYCODE_INVALID,		0 }
};

static const WinKeyCodeMapping moreWinKeyCodes[] = {
	{ Common::KEYCODE_LSHIFT,		0x10 },
	{ Common::KEYCODE_RSHIFT,		0x10 },
	{ Common::KEYCODE_LCTRL,		0x11 },
	{ Common::KEYCODE_RCTRL,		0x11 },
	{ Common::KEYCODE_LALT,			0x12 },
	{ Common::KEYCODE_RALT,			0x12 },
	{ Common::KEYCODE_ESCAPE,		0x1B },
	{ Common::KEYCODE_KP_ENTER,		0x0D },
	{ Common::KEYCODE_PRINT,		0x2C },
	{ Common::KEYCODE_LSUPER,		0x5B },
	{ Common::KEYCODE_RSUPER,		0x5C },
	{ Common::KEYCODE_KP_PERIOD,	0x6E },
	{ Common::KEYCODE_LSHIFT,		0xA0 },
	{ Common::KEYCODE_RSHIFT,		0xA1 },
	{ Common::KEYCODE_LCTRL,		0xA2 },
	{ Common::KEYCODE_RCTRL,		0xA3 },
	{ Common::KEYCODE_LALT,			0xA4 },
	{ Common::KEYCODE_RALT,			0xA5 },
	{ Common::KEYCODE_SEMICOLON,	0xBA },
	{ Common::KEYCODE_EQUALS,		0xBB },
	{ Common::KEYCODE_COMMA,		0xBC },
	{ Common::KEYCODE_MINUS,		0xBD },
	{ Common::KEYCODE_PERIOD,		0xBE },
	{ Common::KEYCODE_SLASH,		0xBF },
	{ Common::KEYCODE_BACKQUOTE,	0xC0 },
	{ Common::KEYCODE_LEFTBRACKET,	0xDB },
	{ Common::KEYCODE_BACKSLASH,	0xDC },
	{ Common::KEYCODE_RIGHTBRACKET,	0xDD },
	{ Common::KEYCODE_QUOTE,		0xDE },

	{ Common::KEYCODE_INVALID,		0 }
};

static Common::Array<Common::KeyCode> getKeysOfWindows(int vkCode) {
	Common::Array<Common::KeyCode> keys;
	for (const WinKeyCodeMapping *k = moreWinKeyCodes; k->win; k++)
		if (k->win == vkCode)
			keys.push_back(k->scummvm);
	for (const WinKeyCodeMapping *k = WinkeyCodeMappings; k->win; k++)
		if (k->win == vkCode)
			keys.push_back(k->scummvm);

	return keys;
}

bool isWindowsKeyDown(int vkCode) {
	const uint buttons = g_system->getEventManager()->getButtonState();
	if (vkCode == 1 || vkCode == 2)
		return buttons & (vkCode == 1 ? Common::EventManager::LBUTTON : Common::EventManager::RBUTTON);
	for (auto &key : getKeysOfWindows(vkCode))
		if (g_director->_pressedKeys.contains(key))
			return true;
	return false;
}

void injectWindowsKey(int vkCode, bool down) {
	const Common::Array<Common::KeyCode> keys = getKeysOfWindows(vkCode);
	if (keys.empty()) {
		warning("injectWindowsKey: Unknown key %d", vkCode);
		return;
	}

	Common::Event event;
	event.type = down ? Common::EVENT_KEYDOWN : Common::EVENT_KEYUP;
	event.kbd.keycode = keys[0];
	event.kbd.ascii = keys[0] < 0x80 ? keys[0] : 0;
	g_director->_injectedEvents.push_back(event);
}

void injectMouse(Common::EventType type) {
	Common::Event event;
	event.type = type;
	event.mouse = g_system->getEventManager()->getMousePos();
	g_director->_injectedEvents.push_back(event);
}

bool getDisplayMode(uint number, int &width, int &height, int &depth) {
	static const int sizes[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 720 }, { 1280, 960 },
		{ 1280, 1024 }, { 1600, 1200 }, { 1920, 1080 } };
	static const int depths[] = { 8, 16, 32 };
	if (number >= ARRAYSIZE(sizes) * ARRAYSIZE(depths))
		return false;

	width = sizes[number / ARRAYSIZE(depths)][0];
	height = sizes[number / ARRAYSIZE(depths)][1];
	depth = depths[number % ARRAYSIZE(depths)];
	return true;
}

uint showMessageBox(const Common::String &message, const Common::StringArray &buttons) {
	Common::U32StringArray others;
	for (uint i = 1; i < buttons.size(); i++)
		others.push_back(buttons[i].decode());

	Movie *movie = g_director->getCurrentMovie();
	movie->_inGuiMessageBox = true;
	g_director->_wm->clearHandlingWidgets();
	GUI::MessageDialog dialog(message.decode(), buttons[0].decode(), others);
	const uint clicked = dialog.runModal() - GUI::kMessageAlt + 1;
	movie->_inGuiMessageBox = false;

	return clicked < buttons.size() ? clicked : 0;
}

void DirectorEngine::loadKeyCodes() {
	if ((g_director->getPlatform() == Common::kPlatformWindows) && (g_director->getVersion() < 400)) {
		// Allegedly this keykode list applies for the Windows version of D3.
		// D4 and D5 for Windows are both confirmed to use the Mac keycode table.
		for (const WinKeyCodeMapping *k = WinkeyCodeMappings; k->scummvm != Common::KEYCODE_INVALID; k++)
			_KeyCodes[k->scummvm] = k->win;
	} else {
		for (const MacKeyCodeMapping *k = MackeyCodeMappings; k->scummvm != Common::KEYCODE_INVALID; k++)
			_KeyCodes[k->scummvm] = k->mac;
	}
}

void DirectorEngine::setMachineType(int machineType) {
    _machineType = machineType;

    switch (machineType) {
    case 1: // Macintosh 512Ke
    case 2: // Macintosh Plus
    case 3: // Macintosh SE
    case 4: // Macintosh II
    case 5: // Macintosh IIx
    case 6: // Macintosh IIcx
    case 7: // Macintosh SE/30
    case 8: // Macintosh Portable
    case 9: // Macintosh IIci
        _wmWidth = 512;
        _wmHeight = 384;
        _colorDepth = 8;
        break;
    case 11: // Macintosh IIfx
        _wmWidth = 1152;
        _wmHeight = 870;
        _colorDepth = 1;
        break;
    case 15: // Macintosh Classic
    case 16: // Macintosh IIsi
    case 17: // Macintosh LC
    case 20: // Macintosh Quadra 700
    case 21: // Classic II
    case 22: // PowerBook 100
    case 23: // PowerBook 140
    case 27: // Macintosh LCIII
    case 28: // Macintosh Centris 650
    case 30: // PowerBook Duo 230
    case 31: // PowerBook 180
    case 32: // PowerBook 160
    case 33: // Macintosh Quadra 800
    case 35: // Macintosh LC II
    case 42: // Macintosh IIvi
    case 46: // Macintosh IIvx
    case 47: // Macintosh Color Classic
    case 48: // PowerBook 165c
    case 50: // Macintosh Centris 610
    case 52: // PowerBook 145
        _wmWidth = 640;
        _wmHeight = 480;
        _colorDepth = 8;
        break;
    case 45: // Power Macintosh 7100/70
    case 53: // PowerComputing 8100/100
        _wmWidth = 832;
        _wmHeight = 624;
        _colorDepth = 8;
        break;
    case 70: // PowerBook 540C
        _wmWidth = 640;
        _wmHeight = 480;
        _colorDepth = 16;
        break;
    case 73: // Power Macintosh 6100/60
        _wmWidth = 832;
        _wmHeight = 624;
        _colorDepth = 16;
        break;
    case 18: // Macintosh Quadra 900
    case 24: // Macintosh Quadra 950
    case 76: // Macintosh Quadra 840av
        _wmWidth = 832;
        _wmHeight = 624;
        _colorDepth = 32;
        break;
    case 19: // PowerBook 170
    case 25: // PowerBook Duo 210
        _wmWidth = 640;
        _wmHeight = 400;
        _colorDepth = 4;
        break;
    case 256: // IBM PC-type machine
    default:
        _wmWidth = 640;
        _wmHeight = 480;
        _colorDepth = 8;
        break;
    }
}

int castNumToNum(const char *str) {
	if (strlen(str) != 3)
		return -1;

	if (tolower(str[0]) >= 'a' && tolower(str[0]) <= 'h' &&
		str[1] >= '1' && str[1] <= '8' &&
		str[2] >= '1' && str[2] <= '8') {

		return (tolower(str[0]) - 'a') * 64 + (str[1] - '1') * 8 + (str[2] - '1') + 1;
	}

	return -1;
}

char *numToCastNum(int num) {
	static char res[4];

	res[0] = res[1] = res[2] = '?';
	res[3] = '\0';
	num--;

	if (num >= 0 && num < 512) {
		int c = num / 64;
		res[0] = 'A' + c;
		num -= 64 * c;

		c =  num / 8;
		res[1] = '1' + c;
		num -= 8 * c;

		res[2] = '1' + num;
	}

	return res;
}

Common::String CastMemberID::asString() const {
	Common::String res = Common::String::format("member %d", member);

	if (g_director->getVersion() < 400 || g_director->getCurrentMovie()->_allowOutdatedLingo)
		res += "(" + Common::String(numToCastNum(member)) + ")";
	else if (g_director->getVersion() >= 500)
		res += Common::String::format(" of castLib %d", castLib);

	return res;
}

const int recLevel = 0;
const char *const tabs[] = {	"",
						"  ",
						"    ",
						"      ",
						"        ",
						"          ",
						"            ",
						"              ",
						"                ",
						"                  ",
						"                    ",
};

const char *recIndent() {
	if (recLevel >= ARRAYSIZE(tabs)) {
		warning("recIndent() too deep: %d", recLevel);
		return tabs[0];
	}

	return tabs[recLevel];
}

bool isAbsolutePath(const Common::String &path) {
	// Starts with Mac directory notation for the game root
	if (path.hasPrefix(Common::String("@:")) ||
		path.hasPrefix(Common::String("@\\")) ||
		path.hasPrefix(Common::String("@/"))) {
		return true;
	}
	// Starts with a Windows drive letter
	if (path.size() >= 3
			&& Common::isAlpha(path[0])
			&& path[1] == ':'
			&& path[2] == '\\')
		return true;
	return false;
}

bool isPathWithRelativeMarkers(const Common::String &path) {
	if (path.contains("::"))
		return true;
	if (path.hasPrefix(".\\") || path.hasSuffix("\\.") || path.contains("\\.\\"))
		return true;
	if (path.hasPrefix("..\\") || path.hasSuffix("\\..") || path.contains("\\..\\"))
		return true;
	return false;
}


Common::String rectifyRelativePath(const Common::String &path, const Common::Path &base) {
	Common::StringArray components = base.splitComponents();
	uint32 idx = 0;

	// If a path is provided that begins with @, it will be relative to the top level, not the base.
	if ((path.size() > 0) && (path[0] == '@')) {
		idx++;
		components.clear();
	}

	while (idx < path.size()) {
		uint32 start = idx;
		while (idx < path.size() && path[idx] != ':' && path[idx] != '\\')
			idx++;
		Common::String comp = path.substr(start, idx - start);
		if (comp.equals("..") && !components.empty()) {
			components.pop_back();
		} else if (!comp.empty() && !comp.equals(".")) {
			components.push_back(comp);
		}
		if (idx >= path.size())
			break;

		if (path[idx] == ':') {
			idx += 1;
			while (idx < path.size() && path[idx] == ':') {
				if (!components.empty())
					components.pop_back();
				idx += 1;
			}
			continue;
		}

		if (path[idx] == '\\') {
			idx += 1;
			continue;
		}
	}
	Common::String result = "@:" + Common::Path::joinComponents(components).toString(g_director->_dirSeparator);
	debugC(1, kDebugPaths, "rectifyRelativePath(): '%s' + '%s' => '%s'", base.toString(g_director->_dirSeparator).c_str(), path.c_str(), result.c_str());
	warning("rectifyRelativePath(): '%s' + '%s' => '%s'", base.toString(g_director->_dirSeparator).c_str(), path.c_str(), result.c_str());
	return result;
}


Common::Path toSafePath(const Common::String &path) {
	// Encode a Director raw path as a platform-independent path.
	// This needs special care, as Mac filenames allow using '/' in them!
	// - Scrub the pathname to be relative with the correct dir separator
	// - Split it into tokens
	// - Encode each token with punycode_encodefilename
	// - Join the tokens back together with the default dir separator
	Common::StringTokenizer pathList(convertPath(path), Common::String(g_director->_dirSeparator));
	Common::Path result;
	while (!pathList.empty()) {
		Common::String token = pathList.nextToken();
		token = Common::punycode_encodefilename(token);
		if (!result.empty())
			result.appendInPlace(Common::String(g_director->_dirSeparator), g_director->_dirSeparator);
		result.appendInPlace(token);
	}
	return result;
}

Common::String convertPath(const Common::String &path) {
	if (path.empty())
		return path;

	if (!path.contains(':') && !path.contains('\\') && !path.contains('@')
			&& (g_director->getVersion() >= 500 && !path.contains('/'))) {
		return path;
	}

	Common::String res;
	uint32 idx = 0;

	if (path.hasPrefix("::")) { // Parent directory
		idx = 2;
	} else if (path.hasPrefix(Common::String("@:")) ||
				path.hasPrefix(Common::String("@\\")) ||
				path.hasPrefix(Common::String("@/"))) { // Root of the game
		idx = 2;
	} else if (path.size() >= 3
					&& Common::isAlpha(path[0])
					&& path[1] == ':'
					&& path[2] == '\\') { // Windows drive letter
		idx = 3;
	} else if (path[0] == ':') {
		idx = 1;
	}

	while (idx < path.size()) {
		if (path[idx] == ':' || path[idx] == '\\' || (g_director->getVersion() >= 500 && path[idx] == '/'))
			res += g_director->_dirSeparator;
		else
			res += path[idx];

		idx++;
	}

	return res;
}

Common::String unixToMacPath(const Common::String &path) {
	Common::String res;
	for (uint32 idx = 0; idx < path.size(); idx++) {
		if (path[idx] == ':')
			res += '/';
		else if (path[idx] == '/')
			res += ':';
		else
			res += path[idx];
	}
	return res;
}

Common::String getPath(const Common::String &path, const Common::String &cwd) {
	const char *s;
	if ((s = strrchr(path.c_str(), g_director->_dirSeparator))) {
		return Common::String(path.c_str(), s + 1);
	}

	return cwd; // The path is not altered
}

Common::String convert83Path(const Common::String &path) {
	Common::String addedexts;
	Common::String convPath;

	const char *ptr = path.c_str();
	Common::String component;

	while (*ptr) {
		if (*ptr == g_director->_dirSeparator) {
			if (component.equals(".")) {
				convPath += component;
			} else {
				convPath += convertMacFilename(component.c_str());
			}

			component.clear();
			convPath += g_director->_dirSeparator;
		} else {
			component += *ptr;
		}

		ptr++;
	}

	if (hasExtension(component)) {
		Common::String nameWithoutExt = component.substr(0, component.size() - 4);
		Common::String ext = component.substr(component.size() - 4);
		convPath += convertMacFilename(nameWithoutExt.c_str()) + ext;
	} else {
		convPath += convertMacFilename(component.c_str());
	}

	return convPath;
}

Common::Path resolveFSPath(const Common::String &path, const Common::Path &base, bool directory) {
	// Path is the raw input from Director. Scrub it to be a clean relative path.
	Common::String converted = convertPath(path);
	debugC(2, kDebugPaths, "  convertPath(): '%s' => '%s'", path.c_str(), converted.c_str());

	// Absolute path to the game directory
	Common::Path gamePath = Common::Path(g_director->getGameDataDir()->getPath());
	// Absolute path to the game directory + the base search path
	Common::Path testPath = gamePath;
	if (!base.empty()) {
		testPath.appendInPlace(Common::String(g_director->_dirSeparator), g_director->_dirSeparator);
		testPath.appendInPlace(base);
	}
	// FSNode for the current walk location in the filesystem
	Common::FSNode filesystem(testPath);

	// Split this into a component list for iteration.
	Common::StringTokenizer directory_list(converted, Common::String(g_director->_dirSeparator));
	// newPath is our final result; construct this based on successful filesystem tests
	Common::Path newPath = Common::Path(base);
	if (!base.empty())
		newPath.appendInPlace(Common::String(g_director->_dirSeparator), g_director->_dirSeparator);

	Common::FSList fslist;
	bool exists = false;
	while (!directory_list.empty()) {
		Common::String token = punycode_decodefilename(directory_list.nextToken());
		fslist.clear();
		Common::FSNode::ListMode mode = Common::FSNode::kListDirectoriesOnly;
		if (directory_list.empty() && !directory) {
			mode = Common::FSNode::kListAll;
		}
		bool hasChildren = filesystem.getChildren(fslist, mode);
		if (!hasChildren)
			continue;

		exists = false;
		for (auto &i : fslist) {
			// for each element in the path, choose the first FSNode
			// with a case-insensitive matching name
			Common::String decodedName = i.getName();
			if (decodedName.equalsIgnoreCase(token)) {
				// If this the final path component, check if we're allowed to match with a directory
				if (directory_list.empty() && (directory != i.isDirectory())) {
					continue;
				}

				exists = true;
				newPath.appendInPlace(i.getRealName());
				if (!directory_list.empty() && !newPath.empty())
					newPath.appendInPlace(Common::String(g_director->_dirSeparator), g_director->_dirSeparator);

				filesystem = i;
				break;
			}
		}
		if (!exists) {
			break;
		}
	}

	if (exists) {
		debugCN(1, kDebugPaths, "%s", recIndent());
		debugC(1, kDebugPaths, "resolveFSPath(): Found filesystem match for %s -> %s", path.c_str(), newPath.toString().c_str());
		return newPath;
	}

	return Common::Path();
}

Common::Path resolvePathInner(const Common::String &path, const Common::Path &base, bool directory) {
	Common::Path result = resolveFSPath(path, base, directory);
	if (!result.empty()) {
		return result;
	}

	// No filesystem match, check caches
	Common::Path newPath = base;
	if (!newPath.empty())
		newPath.appendInPlace(Common::String(g_director->_dirSeparator), g_director->_dirSeparator);
	newPath.appendInPlace(toSafePath(path));
	if (!directory) {
		// Check SearchMan
		if (SearchMan.hasFile(newPath)) {
			debugCN(1, kDebugPaths, "%s", recIndent());
			debugC(1, kDebugPaths, "resolvePathInner(): Found SearchMan match for %s -> %s", path.c_str(), newPath.toString().c_str());
			return newPath;
		}
		// Check MacResArchive
		if (Common::MacResManager::exists(newPath)) {
			debugCN(1, kDebugPaths, "%s", recIndent());
			debugC(1, kDebugPaths, "resolvePathInner(): Found MacResManager match for %s -> %s", path.c_str(), newPath.toString().c_str());
			return newPath;
		}
	} else {
		// Iterate through every SearchMan file to check for directory matches
		Common::StringArray srcComponents = newPath.splitComponents();
		Common::ArchiveMemberList list;
		SearchMan.listMembers(list);
		for (auto &it : list) {
			Common::Path test(it->getPathInArchive());
			Common::Path testParent = test.getParent();
			Common::StringArray destComponents = testParent.splitComponents();
			if (destComponents[destComponents.size() - 1].empty()) {
				destComponents.pop_back();
				testParent = Common::Path::joinComponents(destComponents);
			}
			if (srcComponents.size() != destComponents.size()) {
				continue;
			}
			bool match = true;
			for (size_t i = 0; i < srcComponents.size(); i++) {
				Common::String component = Common::punycode_decodefilename(destComponents[i]);
				if (!component.equalsIgnoreCase(srcComponents[i])) {
					match = false;
					break;
				}
			}
			if (match) {
				debugCN(1, kDebugPaths, "%s", recIndent());
				debugC(1, kDebugPaths, "resolvePathInner(): Found SearchMan match for %s -> %s", path.c_str(), testParent.toString().c_str());
				return testParent;
			}

		}
	}

	debugCN(1, kDebugPaths, "%s", recIndent());
	debugC(1, kDebugPaths, "resolvePathInner(): No match found for %s", path.c_str());
	return Common::Path();
}

Common::Path resolvePath(const Common::String &path, const Common::Path &base, bool directory, const char **exts) {
	Common::Path result = resolvePathInner(path, base, directory);
	if (result.empty() && !directory && exts) {
		Common::String fileBase = path;
		if (hasExtension(fileBase))
			fileBase = fileBase.substr(0, fileBase.size() - 4);
		for (int i = 0; exts[i]; i++) {
			Common::String fileExt = fileBase + exts[i];
			result = resolvePathInner(fileExt, base, directory);
			if (!result.empty())
				break;
		}
	}
	return result;
}

Common::Path resolvePartialPath(const Common::String &path, const Common::Path &base, bool directory, const char **exts) {
	Common::String converted = convertPath(path);
	debugC(2, kDebugPaths, "  convertPath(): '%s' => '%s'", path.c_str(), converted.c_str());
	Common::Path result;

	Common::StringArray baseTokens = base.splitComponents();
	bool basesLeft = true;
	while (basesLeft) {
		Common::Path testBase = Common::Path::joinComponents(baseTokens);

		// Try removing leading components of the target path
		Common::StringArray tokens = Common::StringTokenizer(converted, Common::String(g_director->_dirSeparator)).split();

		while (tokens.size()) {
			Common::String subpath;
			for (uint i = 0; i < tokens.size(); i++) {
				subpath += tokens[i];
				if (i < tokens.size() - 1) {
					subpath += g_director->_dirSeparator;
				}
			}
			result = resolvePath(subpath, testBase, directory, exts);
			if (!result.empty()) {
				break;
			}
			tokens.remove_at(0);
		}
		if (!result.empty())
			break;
		if (!baseTokens.size()) {
			basesLeft = false;
		} else {
			baseTokens.pop_back();
		}
	}
	return result;
}

Common::Path resolvePathWithFuzz(const Common::String &path, const Common::Path &base, bool directory, const char **exts) {
	Common::Path result = resolvePath(path, base, directory, exts);
	if (result.empty()) {
		// Try again with all non-FAT compatible characters stripped
		Common::String newPath = stripMacPath(path.c_str());
		if (newPath != path)
			result = resolvePath(newPath, base, directory, exts);
	}
	if (result.empty()) {
		// Try again with the path horribly disfigured to fit into 8.3 DOS filenames
		Common::String newPath = convert83Path(path);
		if (newPath != path)
			result = resolvePath(newPath, base, directory, exts);
	}
	return result;
}

Common::Path resolvePartialPathWithFuzz(const Common::String &path, const Common::Path &base, bool directory, const char **exts) {
	Common::Path result = resolvePartialPath(path, base, directory, exts);
	if (result.empty()) {
		// Try again with all non-FAT compatible characters stripped
		Common::String newPath = stripMacPath(path.c_str());
		if (newPath != path)
			result = resolvePartialPath(newPath, base, directory, exts);
	}
	if (result.empty()) {
		// Try again with the path horribly disfigured to fit into 8.3 DOS filenames
		Common::String newPath = convert83Path(path);
		if (newPath != path)
			result = resolvePartialPath(newPath, base, directory, exts);
	}
	return result;
}

Common::Path findAbsolutePath(const Common::String &path, bool directory, const char **exts) {
	Common::Path result, base;
	if (isAbsolutePath(path)) {
		debugCN(1, kDebugPaths, "%s", recIndent());
		debugC(1, kDebugPaths, "findAbsolutePath(): searching absolute path");
		result = resolvePathWithFuzz(path, base, directory, exts);
		if (!result.empty()) {
			debugCN(1, kDebugPaths, "%s", recIndent());
			debugC(1, kDebugPaths, "findAbsolutePath(): resolved \"%s\" -> \"%s\"", path.c_str(), result.toString().c_str());
		}
	}
	return result;
}

Common::StringArray listFolder(const Common::String &folder, Common::FSNode::ListMode mode) {
	Common::Path path = findAbsolutePath(folder, true);
	// for directory, we either return the correct path, which we can access recursively.
	// or we get a wrong path, which will lead us to a non-exist file node

	Common::StringArray directory_list = path.splitComponents();
	Common::FSNode d = Common::FSNode(*g_director->getGameDataDir());
	for (auto &it : directory_list) {
		d = d.getChild(it);
		if (!d.exists())
			break;
	}

	Common::StringArray fileNameList;

	// Update the game quirks archive in case our save state has changed.
	// This is necessary because we may save a game and then try to open a game in the same session.
	g_director->gameQuirks(g_director->getGameId(), g_director->getPlatform());

	// First, mix in any files injected from the quirks
	Common::Archive *cache = SearchMan.getArchive(kQuirksCacheArchive);
	if (cache && mode != Common::FSNode::kListDirectoriesOnly) {
		Common::ArchiveMemberList files;

		cache->listMatchingMembers(files, path.append(path.empty() ? "*" : "/*", '/'), true);

		for (auto &fi : files) {
			fileNameList.push_back(Common::lastPathComponent(fi->getName(), '/'));
		}
	}

	Common::Archive *saved = SearchMan.getArchive(kSavedFilesArchive);
	if (saved && mode != Common::FSNode::kListDirectoriesOnly) {
		Common::ArchiveMemberList files;

		saved->listMatchingMembers(files, path.append(path.empty() ? "*" : "/*", '/'), true);

		for (auto &fi : files) {
			fileNameList.push_back(Common::lastPathComponent(fi->getName(), '/'));
		}
	}

	// Next, mix in files from the game filesystem (if they exist)
	if (d.exists()) {
		Common::FSList f;
		if (!d.getChildren(f, mode)) {
			warning("Cannot access directory %s", path.toString(Common::Path::kNativeSeparator).c_str());
		} else {
			for (uint i = 0; i < f.size(); i++)
				fileNameList.push_back(f[i].getName());
		}
	}

	// Sort files alphabetically
	Common::sort(fileNameList.begin(), fileNameList.end());

	for (uint i = 1; i < fileNameList.size();) {
		if (fileNameList[i].equalsIgnoreCase(fileNameList[i - 1]))
			fileNameList.remove_at(i);
		else
			i++;
	}

	return fileNameList;
}

Common::Path findPath(const Common::Path &path, bool currentFolder, bool searchPaths, bool directory, const char **exts) {
	return findPath(path.toString(g_director->_dirSeparator), currentFolder, searchPaths, directory, exts);
}

Common::Path findPath(const Common::String &path, bool currentFolder, bool searchPaths, bool directory, const char **exts, Common::String currentPath_) {
	Common::Path result, base;
	debugCN(1, kDebugPaths, "%s", recIndent());
	debugC(1, kDebugPaths, "findPath(): beginning search for \"%s\"", path.c_str());

	Common::String currentPath = currentPath_.empty() ? g_director->getCurrentPath() : currentPath_;
	Common::Path current = resolvePath(currentPath, base, true, exts);

	Common::String testPath = path;
	// If the path contains relative elements, rectify it with respect to the current folder
	if (isPathWithRelativeMarkers(testPath)) {
		testPath = rectifyRelativePath(testPath, current);
	}

	// For an absolute path, first check it relative to the filesystem
	result = findAbsolutePath(testPath, directory, exts);
	if (!result.empty()) {
		return result;
	}

	if (currentFolder) {
		debugCN(1, kDebugPaths, "%s", recIndent());
		debugC(1, kDebugPaths, "findPath(): searching current folder %s", current.toString().c_str());
		base = current;
		result = resolvePartialPathWithFuzz(testPath, base, directory, exts);
		if (!result.empty()) {
			debugCN(1, kDebugPaths, "%s", recIndent());
			debugC(1, kDebugPaths, "findPath(): resolved \"%s\" -> \"%s\"", testPath.c_str(), result.toString().c_str());
			return result;
		}
	}

	// Fall back to checking the game root path
	debugCN(1, kDebugPaths, "%s", recIndent());
	debugC(1, kDebugPaths, "findPath(): searching game root path");
	base = Common::Path();
	result = resolvePartialPathWithFuzz(testPath, base, directory, exts);
	if (!result.empty()) {
		debugCN(1, kDebugPaths, "%s", recIndent());
		debugC(1, kDebugPaths, "findPath(): resolved \"%s\" -> \"%s\"", testPath.c_str(), result.toString().c_str());
		return result;
	}

	// Check each of the search paths in sequence
	if (searchPaths) {
		Common::Array<Common::String> searchPathList;
		Datum searchPath = g_director->getLingo()->_searchPath;
		if (searchPath.type == ARRAY) {
			for (auto &it : searchPath.u.farr->arr) {
				searchPathList.push_back(it.asString());
			}
		}
		for (auto &it : g_director->_extraSearchPath) {
			searchPathList.push_back(it);
		}
		for (auto &searchIn : searchPathList) {
			base = Common::Path();
			base = resolvePathWithFuzz(searchIn, base, true, exts);

			// On the Mac the path begins with the name of the volume, which is the game directory for us
			const size_t volumeEnd = searchIn.findFirstOf(':');
			if (base.empty() && g_director->_dirSeparator == ':' && volumeEnd != Common::String::npos && volumeEnd > 0)
				base = resolvePathWithFuzz(searchIn.substr(volumeEnd + 1), base, true, exts);

			if (base.empty()) {
				debugCN(1, kDebugPaths, "%s", recIndent());
				debugC(1, kDebugPaths, "findPath(): couldn't resolve search path folder %s, skipping", searchIn.c_str());
				continue;
			}
			debugCN(1, kDebugPaths, "%s", recIndent());
			debugC(1, kDebugPaths, "findPath(): searching search path folder %s", searchIn.c_str());
			result = resolvePartialPathWithFuzz(testPath, base, directory, exts);
			if (!result.empty()) {
				debugCN(1, kDebugPaths, "%s", recIndent());
				debugC(1, kDebugPaths, "findPath(): resolved \"%s\" -> \"%s\"", testPath.c_str(), result.toString().c_str());
				return result;
			}
		}
	}

	// Return empty path
	debugC(1, kDebugPaths, "findPath(): failed to resolve \"%s\"", path.c_str());
	return Common::Path();
}

Common::Path findMoviePath(const Common::String &path, bool currentFolder, bool searchPaths, Common::String currentPath) {
	const char *extsD3[] = { ".MMM", nullptr };
	const char *extsD4[] = { ".DIR", ".DXR", ".EXE", nullptr };
	const char *extsD5[] = { ".DIR", ".DXR", ".CST", ".CXT", ".EXE", nullptr };
	const char *extsD6[] = { ".DIR", ".DXR", ".CST", ".CXT", ".EXE", ".DCR", ".DCT", ".CCT", nullptr };

	const char **exts = nullptr;
	if (g_director->getVersion() < 400) {
		exts = extsD3;
	} else if (g_director->getVersion() >= 400 && g_director->getVersion() < 500) {
		exts = extsD4;
	} else if (g_director->getVersion() >= 500 && g_director->getVersion() < 600) {
		exts = extsD5;
	} else {
		exts = extsD6;
	}

	Common::Path result = findPath(path, currentFolder, searchPaths, false, exts, currentPath);
	return result;
}

Common::Path findXLibPath(const Common::String &path, bool currentFolder, bool searchPaths) {
	const char *extsD3[] = { ".DLL", nullptr };
	const char *extsD5[] = { ".DLL", ".X16", ".X32", nullptr };

	const char **exts = nullptr;
	if (g_director->getVersion() < 500) {
		exts = extsD3;
	} else {
		exts = extsD5;
	}

	Common::Path result = findPath(path, currentFolder, searchPaths, false, exts);
	return result;
}

Common::Path findAudioPath(const Common::String &path, bool currentFolder, bool searchPaths) {
	const char *exts[] = { ".AIF", ".WAV", nullptr };

	Common::Path result = findPath(path, currentFolder, searchPaths, false, exts);
	return result;
}

Common::String getFileNameFromModal(bool save, const Common::String &suggested, const Common::String &title, const char *ext) {
	Common::String prefix = savePrefix();
	Common::String mask = prefix + "*";
	if (ext) {
		mask += ".";
		mask += ext;

		/*
		 The file browser dialog and the save system forces a .txt file extension.
		 To support other file extensions we need to add .txt to the end if the file extension is different.
		*/
		if (strncmp(ext, "txt", 3) != 0) {
			mask += ".txt";
		}
	}
	GUI::FileBrowserDialog browser(title.c_str(), "txt", save ? GUI::kFBModeSave : GUI::kFBModeLoad, mask.c_str(), suggested.c_str());
	if (browser.runModal() <= 0) {
		return Common::String();
	}
	Common::String result = browser.getResult();
	if (!result.empty() && !result.hasPrefixIgnoreCase(prefix))
		result = prefix + result;
	return result;
}

Common::String savePrefix() {
	return g_director->getTargetName() + '-';
}

// The name of a file without its folders, for the saved games. It must not get out of their folder on any system.
Common::String getSavedFileName(const Common::String &path) {
	Common::String name = lastPathComponent(path, g_director->_dirSeparator);

	// Windows takes slashes too, and drives can come without a separator
	if (g_director->_dirSeparator == '\\')
		name = lastPathComponent(lastPathComponent(name, '/'), ':');
	for (uint i = 0; i < name.size(); i++)
		if (name[i] == '/' || name[i] == '\\' || name[i] == ':')
			name.setChar('_', i);

	return name == "." || name == ".." ? Common::String() : name;
}

bool hasExtension(Common::String filename) {
	uint len = filename.size();
	return len >= 4 && filename[len - 4] == '.'
					&& Common::isAlpha(filename[len - 3])
					&& Common::isAlpha(filename[len - 2])
					&& Common::isAlpha(filename[len - 1]);
}

Common::String getFileName(Common::String path) {
	while (path.contains(g_director->_dirSeparator)) {
		int pos = path.find(g_director->_dirSeparator);
		path = Common::String(&path.c_str()[pos + 1]);
	}
	return path;
}

//////////////////
////// Mac --> Windows filename conversion
//////////////////
static bool myIsVowel(byte c) {
	return c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U';
}

static bool myIsAlpha(byte c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static bool myIsDigit(byte c) {
	return c >= '0' && c <= '9';
}

static bool myIsAlnum(byte c) {
	return myIsAlpha(c) || myIsDigit(c);
}

static bool myIsSpace(byte c) {
	return c == ' ';
}

static bool myIsFATChar(byte c) {
	return (c >= ' ' && c <= '!') || (c >= '#' && c == ')') || (c >= '-' && c <= '.') ||
			(c >= '?' && c <= '@') || (c >= '^' && c <= '`') || c == '{' || (c >= '}' && c <= '~');
}

Common::String stripMacPath(const char *name) {
	Common::String res;

	int origlen = strlen(name);

	// Remove trailing spaces
	const char *end = &name[origlen - 1];
	while (myIsSpace(*end))
		end--;
	const char *ptr = name;

	while (ptr <= end) {
		if (myIsAlnum(*ptr) || myIsFATChar(*ptr) || *ptr == g_director->_dirSeparator) {
			res += *ptr;
		}
		ptr++;
	}

	return res;
}

Common::String convertMacFilename(const char *name) {
	Common::String res;

	int origlen = strlen(name);

	if (g_director->getVersion() < 400) {
		// Remove trailing spaces
		const char *ptr = &name[origlen - 1];
		while (myIsSpace(*ptr))
			ptr--;

		int numDigits = 0;
		char digits[10];

		// Count trailing digits, but leave front letter
		while (myIsDigit(*ptr) && (numDigits < (8 - 1)))
			digits[++numDigits] = *ptr--;

		// Count file name without vowels, spaces and digits in-between
		ptr = name;
		int cnt = 0;
		while (cnt < (8 - numDigits) && ptr < &name[origlen]) {
			char c = toupper(*ptr++);

			if ((myIsVowel(c) && (cnt != 0)) || myIsSpace(c) || myIsDigit(c))
				continue;

			if ((c != '_') && !myIsAlnum(c))
				continue;

			cnt++;
		}

		// Make sure all trailing digits fit
		int numVowels = 8 - (numDigits + cnt);
		ptr = name;

		// Put enough characters from beginning
		for (cnt = 0; cnt < (8 - numDigits) && ptr < &name[origlen];) {
			char c = toupper(*ptr++);

			if (myIsVowel(c) && (cnt != 0)) {
				if (numVowels > 0)
					numVowels--;
				else
					continue;
			}

			if (myIsSpace(c) || myIsDigit(c) || ((c != '_') && !myIsAlnum(c)))
				continue;

			res += c;

			cnt++;
		}

		// Now attach all digits
		while (numDigits)
			res += digits[numDigits--];
	} else {
		const char *ptr = name;
		for (int cnt = 0; cnt < 8 && ptr < &name[origlen];) {
			char c = toupper(*ptr++);

			if (myIsSpace(c) || (!myIsAlnum(c) && !myIsFATChar(c)))
				continue;

			res += c;

			cnt++;
		}

		// If the result filename ends with '.', remove it
		if (res.hasSuffix("."))
			res = res.substr(0, res.size() - 1);
	}

	return res;
}

Common::Path dumpScriptName(const char *prefix, int type, int id, const char *ext) {
	Common::String typeName;

	switch (type) {
	case kNoneScript:
		typeName = "UnknownScript";
		break;
	case kMovieScript:
		typeName = "MovieScript";
		break;
	case kCastScript:
		typeName = "CastScript";
		break;
	case kEventScript:
		typeName = "EventScript";
		break;
	case kScoreScript:
		if (g_director->getVersion() >= 600)
			typeName = "BehaviorScript";
		else
			typeName = "ScoreScript";
		break;
	case kParentScript:
		typeName = "ParentScript";
		break;
	default:
		error("dumpScriptName(): Incorrect call (type %d)", type);
		break;
	}

	return Common::Path(Common::String::format("./dumps/%s-%s-%d.%s", prefix, typeName.c_str(), id, ext), '/');
}

Common::Path dumpFactoryName(const char *prefix, const char *name, const char *ext) {
	return Common::Path(Common::String::format("./dumps/%s-factory-%s.%s", prefix, name, ext), '/');
}

// Seconds between the classic Mac OS epoch and the Unix epoch.
static const uint32 kMacEpochOffset = 2082844800U;

uint32 macTimeSeed() {
	// Director seeds its RNG with the local wall-clock time in seconds since
	// the classic Mac OS epoch.
	TimeDate td;
	g_system->getTimeAndDate(td);

	return (uint32)(Common::DateTime::dateTimeToInt64(td) + kMacEpochOffset);
}

void RandomState::setSeed(uint32 seed, bool runInit) {
	if (runInit)
		init(32);

	// If we a GUI override, use that instead of the provided seed
	if (ConfMan.hasKey("random_seed")) {
		debugC(1, kDebugLingoExec, "Random seed is requested to be set to %d, but overridden by config to %d", seed, ConfMan.getInt("random_seed"));
		seed = ConfMan.getInt("random_seed");
	}

	_seed = seed || g_director->getVersion() < 700 ? seed : 1;
	_state = _seed;
}

int32 RandomState::getRandom(int32 range) {
	int32 res;

	if (_mask == 0)
		init(32);

	res = g_director->getVersion() < 700 ? getOldRandom() : perlin(genNextRandom() * 71);

	if (range > 0)
		res = ((res & 0x7fffffff) % range);

	return res;
}

static const uint32 masks[31] = {
	0x00000003, 0x00000006, 0x0000000c, 0x00000014, 0x00000030, 0x00000060, 0x000000b8, 0x00000110,
	0x00000240, 0x00000500, 0x00000ca0, 0x00001b00, 0x00003500, 0x00006000, 0x0000b400, 0x00012000,
	0x00020400, 0x00072000, 0x00090000, 0x00140000, 0x00300000, 0x00400000, 0x00d80000, 0x01200000,
	0x03880000, 0x07200000, 0x09000000, 0x14000000, 0x32800000, 0x48000000, 0xa3000000
};

void RandomState::init(int len) {
	if (len < 2 || len > 32) {
		len = 32;
		_len = (uint32)-1; // Since we cannot shift 32 bits
	} else {
		_len = (1 << len) - 1;
	}

	setSeed(macTimeSeed(), false);
	_mask = masks[len - 2];
}

int32 RandomState::genNextRandom() {
	if (_seed & 1)
		_seed = (_seed >> 1) ^ _mask;
	else
		_seed >>= 1;

	return _seed;
}

// Two numbers of the C library of that platform, before Director 4 of the Mac itself
int32 RandomState::getOldRandom() {
	if (g_director->getVersion() < 400) {
		uint32 result = 0;
		_state %= 0x7fffffff;
		for (int i = 0; i < 2; i++) {
			_state = (uint32)((uint64)MAX<uint32>(_state, 1) * 16807 % 0x7fffffff);
			result = result << 16 | (_state & 0xffff);
		}

		// Director 3 mixes the lower half with the ticks. Here the seed comes from the time
		return (int32)result;
	}

	const bool isMac = g_director->getPlatform() == Common::kPlatformMacintosh;
	int32 part[2];
	for (int i = 0; i < 2; i++) {
		_state = isMac ? _state * 1103515245 + 12345 : _state * 214013 + 2531011;
		part[i] = (_state >> 16) & 0x7fff;
	}

	if (isMac && g_director->getVersion() >= 500)
		return part[1] << 15 | part[0];

	return part[0] << 15 | part[1];
}

int32 RandomState::perlin(int32 val) {
	int32 res;

	val = ((val << 13) ^ val) - (val >> 21);

	res = (val * (val * val * 15731 + 789221) + 1376312589) & 0x7fffffff;
	res += val;
	res = ((res << 13) ^ res) - (res >> 21);

	return res;
}

uint32 readVarInt(Common::SeekableReadStream &stream) {
	// Shockwave variable-length integer
	uint32 val = 0;
	byte b;
	do {
		b = stream.readByte();
		val = (val << 7) | (b & 0x7f); // The 7 least significant bits are appended to the result
	} while (b >> 7); // If the most significant bit is 1, there's another byte after
	return val;
}

Common::SeekableReadStreamEndian *readZlibData(Common::SeekableReadStream &stream, uint32 len, uint32 *outLen, bool bigEndian) {
	unsigned long outLenUL = static_cast<unsigned long>(*outLen);

	byte *in = (byte *)malloc(len);
	byte *out = (byte *)malloc(*outLen);
	stream.read(in, len);

	if (!Common::inflateZlib(out, &outLenUL, in, len)) {
		free(in);
		free(out);
		return nullptr;
	}

	*outLen = static_cast<uint32>(outLenUL);
	free(in);
	return new Common::MemoryReadStreamEndian(out, *outLen, bigEndian, DisposeAfterUse::YES);
}

static const struct {
	const char *name;
	PaletteType type;
} paletteNames[] = {
	{ "systemMac", kClutSystemMac },
	{ "systemWinDir4", kClutSystemWin },
	{ "systemWin", kClutSystemWinD5 },
	{ "grayscale", kClutGrayscale },
	{ "metallic", kClutMetallic },
	{ "NTSC", kClutNTSC },
	{ "pastels", kClutPastels },
	{ "rainbow", kClutRainbow },
	{ "vivid", kClutVivid },
	{ "web216", kClutWeb216 },
	{ "vga", kClutVGA }
};

void getPaletteBySymbol(const Common::String &name, CastMemberID &id) {
	for (auto &it : paletteNames)
		if (name.equalsIgnoreCase(it.name))
			id = CastMemberID(it.type, -1);
}

Datum getPaletteRef(const CastMemberID &id) {
	if (id.castLib > 0)
		return Datum(id);

	Datum d;
	for (auto &it : paletteNames) {
		if (id == CastMemberID(it.type, -1)) {
			d = Datum(it.name);
			d.type = SYMBOL;
		}
	}

	return d;
}

uint16 humanVersion(uint16 ver) {
	if (ver >= kFileVer1200)
		return 1200;
	if (ver >= kFileVer1150)
		return 1150;
	if (ver >= kFileVer1100)
		return 1100;
	if (ver >= kFileVer1000)
		return 1000;
	if (ver >= kFileVer850)
		return 850;
	if (ver >= kFileVer800)
		return 800;
	if (ver >= kFileVer700)
		return 700;
	if (ver >= kFileVer600)
		return 600;
	if (ver >= kFileVer500)
		return 500;
	if (ver >= kFileVer404)
		return 404;
	if (ver >= kFileVer400)
		return 400;
	if (ver >= kFileVer310)
		return 310;
	if (ver >= kFileVer300)
		return 300;
	if (ver >= kFileVer200)
		return 200;
	return 100;
}

Common::Platform platformFromID(uint16 id) {
	switch (id) {
	case 1:
		return Common::kPlatformMacintosh;
	case 2:
		return Common::kPlatformWindows;
	default:
		warning("BUILDBOT: platformFromID: Unknown platform ID %d", id);
		break;
	}
	return Common::kPlatformUnknown;
}

void loadMenuIcon(Graphics::MacMenuItem *item) {
	item->icon.clear();

	for (auto &it : g_director->_allOpenResFiles) {
		Common::SharedPtr<Archive> archive = g_director->_allSeenResFiles.getValOrDefault(it);
		if (!archive || !archive->hasResource(MKTAG('I', 'C', 'O', 'N'), item->iconId))
			continue;

		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(archive->getResource(MKTAG('I', 'C', 'O', 'N'), item->iconId));
		for (int i = 0; i < 32; i++)
			item->icon.push_back(stream->readUint32BE());
		return;
	}

	warning("loadMenuIcon(): There is no icon %d", item->iconId);
}

bool isButtonSprite(SpriteType spriteType) {
	return spriteType == kButtonSprite || spriteType == kCheckboxSprite || spriteType == kRadioButtonSprite;
}

Common::CodePage getEncoding(Common::Platform platform, Common::Language language) {
	switch (language) {
	case Common::JA_JPN:
		return Common::kWindows932; // Shift JIS
	default:
		break;
	}
	// If there's no language override, but there is a Lingo
	// request for a double-byte interpreter, assume this means
	// the text cast members contain Shift-JIS.
	if (!g_lingo->_romanLingo)
		return Common::kWindows932; // Shift JIS

	return (platform == Common::kPlatformWindows)
				? Common::kWindows1252
				: Common::kMacRoman;
}

Common::CodePage detectFontEncoding(Common::Platform platform, uint16 fontId) {
	return getEncoding(platform, g_director->_wm->_fontMan->getFontLanguage(fontId));
}

// Half of a Japanese character, and codes without a character, are kept as this plus the code
static const uint32 kInvalidJapanese = 0xF0000;

static bool isJapaneseSystem() {
	return g_director->getLanguage() == Common::JA_JPN && g_director->getVersion() < 1100;
}

int charToNum(Common::u32char_type_t ch) {
	if (ch < 0x80 || g_director->getVersion() >= 1100)	// Same in all encodings, D11 and later use Unicode
		return ch;
	if (ch >= kInvalidJapanese && isJapaneseSystem())
		return ch - kInvalidJapanese;

	Common::String encodedCh = Common::U32String(ch).encode(g_director->getPlatformEncoding());
	int res = 0;
	while (encodedCh.size()) {
		res = (res << 8) | (byte)encodedCh.firstChar();
		encodedCh.deleteChar(0);
	}
	return res;
}

static bool isJapaneseLeadByte(byte b) {
	return (b >= 0x81 && b <= 0x9F) || (b >= 0xE0 && b <= 0xFC);
}

static Common::U32String decodeJapanese(const Common::String &bytes) {
	Common::U32String res;
	for (uint i = 0; i < bytes.size(); i++) {
		const byte lead = bytes[i], trail = i + 1 < bytes.size() ? bytes[i + 1] : 0;
		if (!isJapaneseLeadByte(lead)) {
			if (lead <= 0x80 || lead == 0xA0 || lead > 0xFC)
				res += (Common::u32char_type_t)(lead < 0x80 ? lead : kInvalidJapanese + lead);
			else
				res += Common::String(bytes[i]).decode(Common::kWindows932);

			continue;
		}

		const bool isPair = trail >= 0x40 && trail != 0x7F && trail <= 0xFC;
		const Common::U32String ch = isPair ? bytes.substr(i, 2).decode(Common::kWindows932) : Common::U32String();
		if (ch.size() == 1 && ch[0] != '?' && ch[0] != 0xFFFD)
			res += ch;
		else
			res += (Common::u32char_type_t)(kInvalidJapanese + (lead << 8) + (isPair ? trail : 0));
		if (isPair)
			i++;
	}

	return res;
}

Common::String numToChar(int num) {
	// Director uses only the lowest bits
	if (isJapaneseSystem()) {
		Common::String bytes((char)(num & 0xFF));
		if ((num >> 8) & 0xFF) {
			bytes = Common::String((char)((num >> 8) & 0xFF));
			if ((num & 0xFF) || !isJapaneseLeadByte(bytes[0]))
				bytes += (char)(num & 0xFF);
		}

		return decodeJapanese(bytes).encode(Common::kUtf8);
	}

	Common::u32char_type_t ch = num & 0xFFFF;
	if (g_director->getVersion() < 1100 && (num & 0xFF))
		ch = Common::String((char)(num & 0xFF)).decode(g_director->getPlatformEncoding()).lastChar();
	else if (g_director->getVersion() < 1100)
		ch = 0;
	return Common::U32String(ch).encode(Common::kUtf8);
}

Common::String joinStrings(const Common::String &s1, const Common::String &s2) {
	if (s2.empty() || s1.size() < 4 || !isJapaneseSystem())
		return s1 + s2;
	// Four bytes in UTF-8
	const Common::u32char_type_t last = s1.substr(s1.size() - 4).decode(Common::kUtf8).lastChar();
	if (last <= kInvalidJapanese || (last & 0xFF))
		return s1 + s2;

	Common::String bytes((char)((last >> 8) & 0xFF));
	const Common::U32String rest = s2.decode(Common::kUtf8);
	for (auto ch : rest) {
		const int code = charToNum(ch);
		if (code > 0xFF)
			bytes += (char)(code >> 8);
		if (code <= 0xFF || (code & 0xFF))
			bytes += (char)(code & 0xFF);
	}

	return s1.substr(0, s1.size() - 4) + decodeJapanese(bytes).encode(Common::kUtf8);
}

Common::String encodePathForDump(const Common::String &path) {
	return Common::Path(path, g_director->_dirSeparator).punycodeEncode().toString();
}

// What the first byte of a character of UTF-8 says
uint getUTF8Length(byte c) {
	return c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
}

// Whether a complete character starts there
bool isUTF8Char(const byte *data, uint size) {
	const uint length = getUTF8Length(data[0]);
	if (length > size || (data[0] >= 0x80 && length == 1))
		return false;
	for (uint i = 1; i < length; i++)
		if ((data[i] & 0xC0) != 0x80)
			return false;
	return true;
}

Common::String utf8ToPrintable(const Common::String &str) {
	return Common::toPrintable(Common::U32String(str));
}

Common::String decodePlatformEncoding(Common::String input) {
	return input.decode(g_director->getPlatformEncoding());
}

Common::String formatStringForDump(const Common::String &str) {
	Common::String format = str;
	for (int i = 0; i < (int)format.size(); i++) {
		if (format[i] == '\r')
			format.replace(i, 1, "\n");
	}
	return format;
}

/////////////////////////////////////////////////////////////
// String comparison order tables
//
// Director is using weird order of comparison for strings
// It is declared as case-insensitive, ignoring diacritics,
// but the reality is more complex.
//
// The tables below contain the actual weight of the letter in
// the given position

//
// Director 2.0-4.0 Mac, MacRoman encoding
//
// ................................
//   !"«»“”#$%&'‘’()*+,-./012345678
// 9:;<=>?@AÁÀÂÄÃÅaáàâäãåÆæBbCÇcçDd
// EÉÈÊËeéèêëFfﬁﬂGgHhIÍÌÎÏı.íìîïJjK
// kLlMmNÑnñOÓÒÔÖΩØoóòôöõøŒœPpQqRrS
// sßTtUÚÙÛÜuúùûüVvWwXxYyÿŸZz[\]^_`
// {|}~.†°¢£§•¶®©™´¨≠∞±≤≥¥µ∂∑∏π∫ªºΩ
// ¿¡¬√ƒ≈Δ…–—÷◊⁄¤‹›‡·‚„‰��¯˘˙˚¸˝˛.

const byte orderTableD2mac[256] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
	0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
	0x20, 0x22, 0x23, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36,
	0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46,
	0x47, 0x48, 0x58, 0x5a, 0x5e, 0x60, 0x6a, 0x6e, 0x70, 0x72, 0x7d, 0x7f, 0x81, 0x83, 0x85, 0x89,
	0x99, 0x9b, 0x9d, 0x9f, 0xa2, 0xa4, 0xae, 0xb0, 0xb2, 0xb4, 0xb8, 0xba, 0xbb, 0xbc, 0xbd, 0xbe,
	0xbf, 0x4f, 0x59, 0x5c, 0x5f, 0x65, 0x6b, 0x6f, 0x71, 0x77, 0x7e, 0x80, 0x82, 0x84, 0x87, 0x90,
	0x9a, 0x9c, 0x9e, 0xa0, 0xa3, 0xa9, 0xaf, 0xb1, 0xb3, 0xb5, 0xb9, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4,
	0x4c, 0x4e, 0x5b, 0x61, 0x86, 0x8d, 0xa8, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x5d, 0x66, 0x67,
	0x68, 0x69, 0x79, 0x7a, 0x7b, 0x7c, 0x88, 0x91, 0x92, 0x93, 0x94, 0x95, 0xaa, 0xab, 0xac, 0xad,
	0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xa1, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0x56, 0x8f,
	0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf, 0x57, 0x96,
	0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0x24, 0x25, 0xe7, 0x21, 0x4a, 0x4d, 0x8e, 0x97, 0x98,
	0xe8, 0xe9, 0x26, 0x27, 0x2d, 0x2e, 0xea, 0xeb, 0xb6, 0xb7, 0xec, 0xed, 0xee, 0xef, 0x6c, 0x6d,
	0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0x4b, 0x63, 0x49, 0x64, 0x62, 0x73, 0x75, 0x76, 0x74, 0x8a, 0x8c,
	0xf5, 0x8b, 0xa5, 0xa7, 0xa6, 0x77, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff,
};

//
// Director 4.0-5.0 Win, cp1252 encoding
//
// ................................
//   !"«»#$%&'‘’()*+,-./0123456789:
// ;<=>?@AÁÀÂÄÃÅÆaáàâäãåæBbCÇcçDÐdð
// EÉÈÊËeéèêëFfGgHhIÍÌÎÏiíìîïJjKkLl
// MmNÑnñOÓÒÔÖÕØŒoóòôöõøœPpQqRrSŠsš
// ßTtUÚÙÛÜuúùûüVvWwXxYÝŸyý.Zz[\]^_
// `{|}~.€�‚ƒ„…†‡ˆ‰‹�Ž��“”•–—˜™›�ž¡
// ¢£¤¥¦§¨©ª¬­®¯°±²³´µ¶·¸¹º¼½¾¿×Þþ÷

const byte orderTableD4win[256] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
	0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
	0x20, 0x22, 0x23, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34,
	0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44,
	0x45, 0x46, 0x56, 0x58, 0x5c, 0x60, 0x6a, 0x6c, 0x6e, 0x70, 0x7a, 0x7c, 0x7e, 0x80, 0x82, 0x86,
	0x96, 0x98, 0x9a, 0x9c, 0xa1, 0xa3, 0xad, 0xaf, 0xb1, 0xb3, 0xb9, 0xbb, 0xbc, 0xbd, 0xbe, 0xbf,
	0xc0, 0x4e, 0x57, 0x5a, 0x5e, 0x65, 0x6b, 0x6d, 0x6f, 0x75, 0x7b, 0x7d, 0x7f, 0x81, 0x84, 0x8e,
	0x97, 0x99, 0x9b, 0x9e, 0xa2, 0xa8, 0xae, 0xb0, 0xb2, 0xb6, 0xba, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5,
	0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf, 0x9d, 0xd0, 0x8d, 0xd1, 0xd2, 0xd3,
	0xd4, 0x2b, 0x2c, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0x9f, 0xdc, 0x95, 0xdd, 0xde, 0xb5,
	0x21, 0xdf, 0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0x24, 0xe9, 0xea, 0xeb, 0xec,
	0xed, 0xee, 0xef, 0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0x25, 0xf8, 0xf9, 0xfa, 0xfb,
	0x48, 0x47, 0x49, 0x4b, 0x4a, 0x4c, 0x4d, 0x59, 0x62, 0x61, 0x63, 0x64, 0x72, 0x71, 0x73, 0x74,
	0x5d, 0x83, 0x88, 0x87, 0x89, 0x8b, 0x8a, 0xfc, 0x8c, 0xa5, 0xa4, 0xa6, 0xa7, 0xb4, 0xfd, 0xa0,
	0x50, 0x4f, 0x51, 0x53, 0x52, 0x54, 0x55, 0x5b, 0x67, 0x66, 0x68, 0x69, 0x77, 0x76, 0x78, 0x79,
	0x5f, 0x85, 0x90, 0x8f, 0x91, 0x93, 0x92, 0xff, 0x94, 0xaa, 0xa9, 0xab, 0xac, 0xb7, 0xfe, 0xb8,
};


//
// Director 6.0 Win, cp1252 encoding
//
// ............................'-–
// —  .....!"#$%&()*,./:;?@[\]ˆ._`{
// |}~¡¦¨¯´¸¿˜‘’‚“”„‹›¢£¤¥€+<=>±«»×
// ÷§©¬®°µ¶·…†‡•‰�����0¼½¾1¹2²3³456
// 789aAªáÁàÀâÂäÄãÃåÅæÆbBcCçÇdDðÐeE
// éÉèÈêÊëËfFƒgGhHiIíÍìÌîÎïÏjJkKlLm
// MnNñÑoOºóÓòÒôÔöÖõÕøØœŒpPqQrRsSšŠ
// ßtTþÞ™uUúÚùÙûÛüÜvVwWxXyYýÝ.ŸzZžŽ

const byte orderTableD6win[256] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x09, 0x0a,
	0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a,
	0x26, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x21, 0x33, 0x34, 0x35, 0x58, 0x36, 0x22, 0x37, 0x38,
	0x73, 0x77, 0x79, 0x7b, 0x7d, 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x39, 0x3a, 0x59, 0x5a, 0x5b, 0x3b,
	0x3c, 0x84, 0x95, 0x97, 0x9b, 0x9f, 0xa9, 0xac, 0xae, 0xb0, 0xba, 0xbc, 0xbe, 0xc0, 0xc2, 0xc6,
	0xd7, 0xd9, 0xdb, 0xdd, 0xe2, 0xe7, 0xf1, 0xf3, 0xf5, 0xf7, 0xfd, 0x3d, 0x3e, 0x3f, 0x40, 0x42,
	0x43, 0x83, 0x94, 0x96, 0x9a, 0x9e, 0xa8, 0xab, 0xad, 0xaf, 0xb9, 0xbb, 0xbd, 0xbf, 0xc1, 0xc5,
	0xd6, 0xd8, 0xda, 0xdc, 0xe1, 0xe6, 0xf0, 0xf2, 0xf4, 0xf6, 0xfc, 0x44, 0x45, 0x46, 0x47, 0x1b,
	0x72, 0x1c, 0x52, 0xaa, 0x55, 0x70, 0x6d, 0x6e, 0x41, 0x71, 0xdf, 0x56, 0xd5, 0x1d, 0xff, 0x1e,
	0x1f, 0x50, 0x51, 0x53, 0x54, 0x6f, 0x24, 0x25, 0x4f, 0xe5, 0xde, 0x57, 0xd4, 0x20, 0xfe, 0xfb,
	0x27, 0x48, 0x61, 0x62, 0x63, 0x64, 0x49, 0x65, 0x4a, 0x66, 0x85, 0x5d, 0x67, 0x23, 0x68, 0x4b,
	0x69, 0x5c, 0x7a, 0x7c, 0x4c, 0x6a, 0x6b, 0x6c, 0x4d, 0x78, 0xc7, 0x5e, 0x74, 0x75, 0x76, 0x4e,
	0x89, 0x87, 0x8b, 0x8f, 0x8d, 0x91, 0x93, 0x99, 0xa3, 0xa1, 0xa5, 0xa7, 0xb4, 0xb2, 0xb6, 0xb8,
	0x9d, 0xc4, 0xcb, 0xc9, 0xcd, 0xd1, 0xcf, 0x5f, 0xd3, 0xeb, 0xe9, 0xed, 0xef, 0xf9, 0xe4, 0xe0,
	0x88, 0x86, 0x8a, 0x8e, 0x8c, 0x90, 0x92, 0x98, 0xa2, 0xa0, 0xa4, 0xa6, 0xb3, 0xb1, 0xb5, 0xb7,
	0x9c, 0xc3, 0xca, 0xc8, 0xcc, 0xd0, 0xce, 0x60, 0xd2, 0xea, 0xe8, 0xec, 0xee, 0xf8, 0xe3, 0xfa,
};

//
// Director 7.0 Win, cp1252 encoding
//
// ............................'-–
// —  .....!"#$%&()*,./:;?@[\]ˆ._`{
// |}~¡¦¨¯´¸¿˜‘’‚“”„‹›¢£¤¥€+<=>±«»×
// ÷§©¬®°µ¶·…†‡•‰�����0¼½¾1¹2²3³456
// 789aAªáÁàÀâÂäÄãÃåÅæÆbBcCçÇdDðÐeE
// éÉèÈêÊëËfFƒgGhHiIíÍìÌîÎïÏjJkKlLm
// MnNñÑoOºóÓòÒôÔöÖõÕøØœŒpPqQrRsSšŠ
// ßtTþÞ™uUúÚùÙûÛüÜvVwWxXyYýÝ.ŸzZžŽ

const byte orderTableD7win[256] = {
	0x00, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x23, 0x24, 0x25, 0x26, 0x27, 0x0a, 0x0b,
	0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b,
	0x21, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x1d, 0x2e, 0x2f, 0x30, 0x4d, 0x31, 0x1e, 0x32, 0x33,
	0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x34, 0x35, 0x4e, 0x4f, 0x50, 0x36,
	0x37, 0x6d, 0x6f, 0x71, 0x73, 0x75, 0x77, 0x79, 0x7b, 0x7d, 0x7f, 0x81, 0x83, 0x85, 0x87, 0x8a,
	0x8c, 0x8e, 0x90, 0x92, 0x94, 0x97, 0x99, 0x9b, 0x9d, 0x9f, 0xa1, 0x38, 0x39, 0x3a, 0x3b, 0x3c,
	0x3d, 0x6c, 0x6e, 0x70, 0x72, 0x74, 0x76, 0x78, 0x7a, 0x7c, 0x7e, 0x80, 0x82, 0x84, 0x86, 0x89,
	0x8b, 0x8d, 0x8f, 0x91, 0x93, 0x96, 0x98, 0x9a, 0x9c, 0x9e, 0xa0, 0x3e, 0x3f, 0x40, 0x41, 0x1c,
	0xb1, 0xab, 0x45, 0xaa, 0x48, 0x5c, 0x5d, 0x5e, 0x4c, 0x60, 0xcf, 0x49, 0xd5, 0xcb, 0xe1, 0xef,
	0xb0, 0x43, 0x44, 0x46, 0x47, 0x5f, 0x1f, 0x20, 0x61, 0x95, 0xce, 0x4a, 0xd4, 0xca, 0xe0, 0xee,
	0x22, 0xe5, 0xe4, 0xc7, 0x4b, 0xad, 0x42, 0x54, 0xb5, 0x55, 0xb7, 0x52, 0x56, 0x00, 0x57, 0xc5,
	0x58, 0x51, 0xc3, 0xc2, 0xac, 0x59, 0x5a, 0x5b, 0xb4, 0x88, 0xb6, 0x53, 0xc6, 0xbd, 0xbc, 0xc4,
	0xa3, 0xa5, 0xa7, 0xa9, 0xaf, 0xb3, 0xb9, 0xbb, 0xbf, 0xc1, 0xc9, 0xcd, 0xd1, 0xd3, 0xd7, 0xd9,
	0xdb, 0xdd, 0xdf, 0xe3, 0xe7, 0xe9, 0xeb, 0xed, 0xf1, 0xf3, 0xf5, 0xf7, 0xf9, 0xfb, 0xfd, 0xff,
	0xa2, 0xa4, 0xa6, 0xa8, 0xae, 0xb2, 0xb8, 0xba, 0xbe, 0xc0, 0xc8, 0xcc, 0xd0, 0xd2, 0xd6, 0xd8,
	0xda, 0xdc, 0xde, 0xe2, 0xe6, 0xe8, 0xea, 0xec, 0xf0, 0xf2, 0xf4, 0xf6, 0xf8, 0xfa, 0xfc, 0xfe,
};

//
// Director 8.5 Mac, MacRoman encoding
//
// ................................
//   !"«»“”#$%&'‘’()*+,-./012345678
// 9:;<=>?@AÁÀÂÄÃÅaáàâäãåÆæBbCÇcçDd
// EÉÈÊËeéèêëFfﬁﬂGgHhIÍÌÎÏı.íìîïJjK
// kLlMmNÑnñOÓÒÔÖΩØoóòôöõøŒœPpQqRrS
// sßTtUÚÙÛÜuúùûüVvWwXxYyÿŸZz[\]^_`
// {|}~.†°¢£§•¶®©™´¨≠∞±≤≥¥µ∂∑∏π∫ªºΩ
// ¿¡¬√ƒ≈Δ…–—÷◊⁄¤‹›‡·‚„‰��¯˘˙˚¸˝˛.

const byte orderTableD8mac[256] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
	0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
	0x20, 0x22, 0x23, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36,
	0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46,
	0x47, 0x48, 0x58, 0x5a, 0x5e, 0x60, 0x6a, 0x6e, 0x70, 0x72, 0x7d, 0x7f, 0x81, 0x83, 0x85, 0x89,
	0x99, 0x9b, 0x9d, 0x9f, 0xa2, 0xa4, 0xae, 0xb0, 0xb2, 0xb4, 0xb8, 0xba, 0xbb, 0xbc, 0xbd, 0xbe,
	0xbf, 0x4f, 0x59, 0x5c, 0x5f, 0x65, 0x6b, 0x6f, 0x71, 0x77, 0x7e, 0x80, 0x82, 0x84, 0x87, 0x90,
	0x9a, 0x9c, 0x9e, 0xa0, 0xa3, 0xa9, 0xaf, 0xb1, 0xb3, 0xb5, 0xb9, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4,
	0x4c, 0x4e, 0x5b, 0x61, 0x86, 0x8d, 0xa8, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x5d, 0x66, 0x67,
	0x68, 0x69, 0x79, 0x7a, 0x7b, 0x7c, 0x88, 0x91, 0x92, 0x93, 0x94, 0x95, 0xaa, 0xab, 0xac, 0xad,
	0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xa1, 0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0x56, 0x8f,
	0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf, 0x57, 0x96,
	0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0x24, 0x25, 0xe7, 0x21, 0x4a, 0x4d, 0x8e, 0x97, 0x98,
	0xe8, 0xe9, 0x26, 0x27, 0x2d, 0x2e, 0xea, 0xeb, 0xb6, 0xb7, 0xec, 0xed, 0xee, 0xef, 0x6c, 0x6d,
	0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0x4b, 0x63, 0x49, 0x64, 0x62, 0x73, 0x75, 0x76, 0x74, 0x8a, 0x8c,
	0xf5, 0x8b, 0xa5, 0xa7, 0xa6, 0x77, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff,
};


//
// Director 8.5-10 Win, cp1252 encoding
//
// ­............................'-–
// —  .....!"#$%&()*,./:;?@[\]ˆ._`{
// |}~¡¦¨¯´¸¿˜‘’‚“”„‹›¢£¤¥€+<=>±«»×
// ÷§©¬®°µ¶·…†‡•‰�����0¼½¾1¹2²3³456
// 789aAªáÁàÀâÂäÄãÃåÅæÆbBcCçÇdDðÐeE
// éÉèÈêÊëËfFƒgGhHiIíÍìÌîÎïÏjJkKlLm
// MnNñÑoOºóÓòÒôÔöÖõÕøØœŒpPqQrRsSšŠ
// ßtTþÞ™uUúÚùÙûÛüÜvVwWxXyYýÝ.ŸzZžŽ

const byte orderTableD8win[256] = {
	0x00, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x23, 0x24, 0x25, 0x26, 0x27, 0x0a, 0x0b,
	0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b,
	0x21, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x1d, 0x2e, 0x2f, 0x30, 0x58, 0x31, 0x1e, 0x32, 0x33,
	0x73, 0x77, 0x79, 0x7b, 0x7d, 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x34, 0x35, 0x59, 0x5a, 0x5b, 0x36,
	0x37, 0x84, 0x95, 0x97, 0x9b, 0x9f, 0xa9, 0xac, 0xae, 0xb0, 0xba, 0xbc, 0xbe, 0xc0, 0xc2, 0xc6,
	0xd7, 0xd9, 0xdb, 0xdd, 0xe2, 0xe7, 0xf1, 0xf3, 0xf5, 0xf7, 0xfd, 0x38, 0x39, 0x3a, 0x3b, 0x3d,
	0x3e, 0x83, 0x94, 0x96, 0x9a, 0x9e, 0xa8, 0xab, 0xad, 0xaf, 0xb9, 0xbb, 0xbd, 0xbf, 0xc1, 0xc5,
	0xd6, 0xd8, 0xda, 0xdc, 0xe1, 0xe6, 0xf0, 0xf2, 0xf4, 0xf6, 0xfc, 0x3f, 0x40, 0x41, 0x42, 0x1c,
	0x57, 0x6e, 0x4d, 0xaa, 0x50, 0x69, 0x6a, 0x6b, 0x3b, 0x6d, 0xdf, 0x51, 0xd5, 0x6f, 0xff, 0x70,
	0x71, 0x4b, 0x4c, 0x4e, 0x4f, 0x6c, 0x1f, 0x20, 0x4a, 0xe5, 0xde, 0x52, 0xd4, 0x72, 0xfe, 0xfb,
	0x22, 0x43, 0x53, 0x54, 0x55, 0x56, 0x44, 0x61, 0x45, 0x62, 0x85, 0x5d, 0x63, 0x00, 0x64, 0x46,
	0x65, 0x5c, 0x7a, 0x7c, 0x47, 0x66, 0x67, 0x68, 0x48, 0x78, 0xc7, 0x5e, 0x74, 0x75, 0x76, 0x49,
	0x89, 0x87, 0x8b, 0x8f, 0x8d, 0x91, 0x93, 0x99, 0xa3, 0xa1, 0xa5, 0xa7, 0xb4, 0xb2, 0xb6, 0xb8,
	0x9d, 0xc4, 0xcb, 0xc9, 0xcd, 0xd1, 0xcf, 0x5f, 0xd3, 0xeb, 0xe9, 0xed, 0xef, 0xf9, 0xe4, 0xe0,
	0x88, 0x86, 0x8a, 0x8e, 0x8c, 0x90, 0x92, 0x98, 0xa2, 0xa0, 0xa4, 0xa6, 0xb3, 0xb1, 0xb5, 0xb7,
	0x9c, 0xc3, 0xca, 0xc8, 0xcc, 0xd0, 0xce, 0x60, 0xd2, 0xea, 0xe8, 0xec, 0xee, 0xf8, 0xe3, 0xfa,
};

/////////////////////////////////////////////////////////////
// String comparison equality tables
//
// Director is using its way to compare if two characters are equal
// It is declared as case-insensitive but the reality is more complex.
//
// The tables below contain the first instance of the letter that is
// comparable in the given position.
//
// e.g. for D5 win character 159 and 255 are equal. Item 159 is equal to 159 and item
// 255 is equal to 159 as well.
//
// The tools to recreate these tables is available in the director tests repository
//	https://github.com/scummvm/director-tests/tree/master/stringequality

//
// Director 4 Win, cp1252 encoding
// D4 win: does lowercase comparison and discards diacritics.
//

const byte equalityTableD4win[256] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
	0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
	0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
	0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
	0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
	0x60, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
	0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x53, 0x8b, 0x4f, 0x8d, 0x8e, 0x8f,
	0x90, 0x27, 0x27, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x53, 0x9b, 0x4f, 0x9d, 0x9e, 0x59,
	0x20, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0x22, 0xac, 0xad, 0xae, 0xaf,
	0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0x22, 0xbc, 0xbd, 0xbe, 0xbf,
	0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x43, 0x45, 0x45, 0x45, 0x45, 0x49, 0x49, 0x49, 0x49,
	0x44, 0x4e, 0x4f, 0x4f, 0x4f, 0x4f, 0x4f, 0xd7, 0x4f, 0x55, 0x55, 0x55, 0x55, 0x59, 0xde, 0x53,
	0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x43, 0x45, 0x45, 0x45, 0x45, 0x49, 0x49, 0x49, 0x49,
	0x44, 0x4e, 0x4f, 0x4f, 0x4f, 0x4f, 0x4f, 0xf7, 0x4f, 0x55, 0x55, 0x55, 0x55, 0x59, 0xde, 0x59
};

//
// Director 5 Win, cp1252 encoding
//

const byte equalityTableD5win[256] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
	0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
	0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
	0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
	0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
	0x60, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
	0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f,
	0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x8a, 0x9b, 0x8c, 0x9d, 0x9e, 0x9f,
	0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf,
	0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xbb, 0xbc, 0xbd, 0xbe, 0xbf,
	0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf,
	0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf,
	0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf,
	0xd0, 0x98, 0x8c, 0x9e, 0x9d, 0xd5, 0xd6, 0xf7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0x9f
};


//
// Director 5, 6, 7, 8 Mac, MacRoman encoding
//

const byte equalityTableD5mac[256] = {
	0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf,
	0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
	0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
	0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
	0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
	0x60, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
	0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x80, 0x8b, 0x81, 0x82, 0x83, 0x8f,
	0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x84, 0x97, 0x98, 0x99, 0x85, 0x9b, 0x9c, 0x9d, 0x9e, 0x86,
	0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf,
	0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xbb, 0xbc, 0xbd, 0xae, 0xaf,
	0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0x88, 0x8b, 0x9b, 0xce, 0xce,
	0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd8, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf,
	0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0x89, 0x90, 0x87, 0x91, 0x8f, 0x92, 0x94, 0x95, 0x93, 0x97, 0x99,
	0xf0, 0x98, 0x9c, 0x9e, 0x9d, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff,
};

//
// Director 6, 7, 8 Win, cp1252 encoding
//

const byte equalityTableD6win[256] = {
	0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf,
	0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
	0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
	0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
	0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
	0x60, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
	0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x8b, 0x8c, 0x8d, 0x8e, 0x8f,
	0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x8a, 0x9b, 0x8c, 0x9d, 0x9e, 0x9f,
	0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf,
	0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xbb, 0xbc, 0xbd, 0xbe, 0xbf,
	0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf,
	0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf,
	0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xcb, 0xcc, 0xcd, 0xce, 0xcf,
	0xd0, 0x98, 0x8c, 0x9e, 0x9d, 0xd5, 0xd6, 0xf7, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0x9f
};

//
// Director 3, 4, 5 Mac MacRoman
//

const byte equalityTableD3mac[256] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
	0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f,
	0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f,
	0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f,
	0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x5b, 0x5c, 0x5d, 0x5e, 0x5f,
	0x60, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f,
	0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x7b, 0x7c, 0x7d, 0x7e, 0x7f,
	0x41, 0x41, 0x43, 0x45, 0x4e, 0x4f, 0x55, 0x41, 0x41, 0x41, 0x41, 0x41, 0x41, 0x43, 0x45, 0x45,
	0x45, 0x45, 0x49, 0x49, 0x49, 0x49, 0x4e, 0x4f, 0x4f, 0x4f, 0x4f, 0x4f, 0x55, 0x55, 0x55, 0x55,
	0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0x4f,
	0xb0, 0xb1, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xbb, 0xbc, 0xbd, 0xae, 0x4f,
	0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0x22, 0x22, 0xc9, 0x20, 0x41, 0x41, 0x4f, 0xce, 0xce,
	0xd0, 0xd1, 0x22, 0x22, 0x27, 0x27, 0xd6, 0xd7, 0x59, 0x59, 0xda, 0xdb, 0xdc, 0xdd, 0xde, 0xdf,
	0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0x41, 0x45, 0x41, 0x45, 0x45, 0x49, 0x49, 0x49, 0x49, 0x4f, 0x4f,
	0xf0, 0x4f, 0x55, 0x55, 0x55, 0x49, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff
};

// The large hiragana for any kana, 0 for other characters
static uint32 getLargeKana(uint32 ch) {
	static const uint16 halfWidth[] = {	// From U+FF66 on
		0x3092, 0x3042, 0x3044, 0x3046, 0x3048, 0x304A, 0x3084, 0x3086, 0x3088, 0x3064, 0x30FC,
		0x3042, 0x3044, 0x3046, 0x3048, 0x304A, 0x304B, 0x304D, 0x304F, 0x3051, 0x3053,
		0x3055, 0x3057, 0x3059, 0x305B, 0x305D, 0x305F, 0x3061, 0x3064, 0x3066, 0x3068,
		0x306A, 0x306B, 0x306C, 0x306D, 0x306E, 0x306F, 0x3072, 0x3075, 0x3078, 0x307B,
		0x307E, 0x307F, 0x3080, 0x3081, 0x3082, 0x3084, 0x3086, 0x3088,
		0x3089, 0x308A, 0x308B, 0x308C, 0x308D, 0x308F, 0x3093
	};

	if (ch >= 0xFF66 && ch < 0xFF66 + ARRAYSIZE(halfWidth))
		return halfWidth[ch - 0xFF66];
	if (ch >= 0x30A1 && ch <= 0x30F6)	// Katakana
		ch -= 0x60;

	if (ch < 0x3041 || ch > 0x3096)
		return 0;
	if (ch == 0x3095)
		return 0x304B;
	if (ch == 0x3096)
		return 0x3051;
	if (ch == 0x3063 || ch == 0x308E)
		return ch + 1;
	if (ch <= 0x304A || (ch >= 0x3083 && ch <= 0x3088))
		return ch + (ch & 1);

	return ch;
}

// The same without the marks for voiced sounds
static uint32 getBaseKana(uint32 ch) {
	ch = getLargeKana(ch);
	if (ch == 0x3094)
		return 0x3046;
	if (ch >= 0x304B && ch <= 0x3062)
		return ch - !(ch & 1);
	if (ch >= 0x3064 && ch <= 0x3065)
		return 0x3064;
	if (ch >= 0x3066 && ch <= 0x3069)
		return ch & ~1;
	if (ch >= 0x306F && ch <= 0x307D)
		return ch - ch % 3;

	return ch;
}

// The lower bits are for characters which only differ if everything else is the same
static const int kJapaneseOrderShift = 9;

static int getJapaneseMacOrder(Common::u32char_type_t ch) {
	const bool isFullWidthLetter = (ch >= 0xFF21 && ch <= 0xFF3A) || (ch >= 0xFF41 && ch <= 0xFF5A);
	const uint32 letter = isFullWidthLetter ? ch - 0xFEE0 : ch;
	int order = 0, variant = 0;

	if ((letter >= 'A' && letter <= 'Z') || (letter >= 'a' && letter <= 'z')) {
		order = letter & ~0x20;
		variant = letter >= 'a' ? 3 - isFullWidthLetter : isFullWidthLetter;
	} else if (ch == 0xFF70) {	// The long vowel mark
		order = charToNum(0x30FC);
		variant = 1;
	} else if (uint32 kana = getBaseKana(ch)) {
		order = charToNum(0x3041) + kana - 0x3041;
		variant = ch >= 0xFF66 ? 0x100 + ch - 0xFF66 : ch >= 0x30A1 ? 0x80 + ch - 0x30A1 : ch - 0x3041;
	} else if (ch >= 0xFF61 && ch <= 0xFF65) {	// Half-width punctuation is in front of the kanji
		order = 0x8800 + ch - 0xFF61;
	} else if (ch == 0xFF9E || ch == 0xFF9F) {
		order = 0xFF00 + ch - 0xFF9E;
	} else {
		order = charToNum(ch);
	}

	return (order << kJapaneseOrderShift) | variant;
}

static int getCharOrder(Common::u32char_type_t ch) {
	if (isJapaneseSystem() && g_director->getPlatform() != Common::kPlatformWindows)
		return getJapaneseMacOrder(ch);

	int num = charToNum(ch);

	if (num > 255 || g_director->getVersion() >= 1100)
		return num;

	Common::Platform pl = g_director->getPlatform();
	Common::Language lang = g_director->getLanguage();
	int version = g_director->getVersion();

	if (pl == Common::kPlatformMacintosh && lang != Common::JA_JPN && version < 500)
		return orderTableD2mac[num];

	if (pl == Common::kPlatformWindows && lang != Common::JA_JPN && version < 600)
		return orderTableD4win[num];

	if (pl == Common::kPlatformWindows && lang != Common::JA_JPN && version < 700)
		return orderTableD6win[num];

	if (pl == Common::kPlatformWindows && lang != Common::JA_JPN && version < 800)
		return orderTableD7win[num];

	if (pl == Common::kPlatformMacintosh && lang != Common::JA_JPN && version < 900)
		return orderTableD8mac[num];

	if (pl == Common::kPlatformWindows && lang != Common::JA_JPN && version < 1100)
		return orderTableD8win[num];

	warning("BUILDBOT: No char order table for Director version: %d-%s", version, Common::getLanguageCode(lang));

	return num;
}

// The variants of a letter follow each other in the order tables. This gives the
// first one of them, and other characters unchanged.
static int getBaseOrder(int order) {
	if (isJapaneseSystem() && g_director->getPlatform() != Common::kPlatformWindows)
		return order >> kJapaneseOrderShift;
	if (getCharOrder('a') > getCharOrder('B'))	// Plain order of the codes
		return order;

	int base = order;
	for (int c = 'A'; c <= 'Z'; c++) {
		int first = MIN(getCharOrder(c), getCharOrder(c + 'a' - 'A'));
		if (order < first)
			return base;

		base = first;
	}

	return order <= MAX(getCharOrder('Z'), getCharOrder('z')) ? base : order;
}

// Windows ignores hyphens, apostrophes and control characters in words, they stand
// first in the order tables. This moves them from the string to another one.
static Common::U32String splitIgnoredChars(Common::U32String &str) {
	Common::U32String words, ignored;
	for (uint i = 0; i < str.size(); i++) {
		int order = getCharOrder(str[i]);
		if (order > getCharOrder('-'))
			words += str[i];
		else if (order)	// The soft hyphen does not count at all
			ignored += str[i];
	}

	str = words;

	return ignored;
}

int compareStringOrder(const Common::String &s1, const Common::String &s2) {
	Common::U32String u32S1 = s1.decode(Common::kUtf8);
	Common::U32String u32S2 = s2.decode(Common::kUtf8);

	int version = g_director->getVersion();
	Common::U32String ignored1, ignored2;
	if (g_director->getPlatform() == Common::kPlatformWindows && g_director->getLanguage() != Common::JA_JPN && version >= 600 && version < 1100) {
		ignored1 = splitIgnoredChars(u32S1);
		ignored2 = splitIgnoredChars(u32S2);
	}

	const Common::u32char_type_t *p1 = u32S1.c_str();
	const Common::u32char_type_t *p2 = u32S2.c_str();

	// Case and accents count only if there is no other difference
	int res = 0;
	int c1, c2;
	do {
		c1 = getCharOrder(*p1);
		c2 = getCharOrder(*p2);

		if (c1 != c2) {
			int b1 = getBaseOrder(c1), b2 = getBaseOrder(c2);
			if (b1 != b2)
				return b1 - b2;
			if (!res)
				res = c1 - c2;
		}
	} while (*p1++ && *p2++);

	for (uint i = 0; !res && i < MAX(ignored1.size(), ignored2.size()); i++)
		res = (i < ignored1.size() ? getCharOrder(ignored1[i]) : 0) - (i < ignored2.size() ? getCharOrder(ignored2[i]) : 0);

	return res;
}

Common::u32char_type_t foldFullWidth(Common::u32char_type_t ch) {
	if (ch < 0xFF01 || ch > 0xFF5E)
		return ch;
	const char ascii = ch - 0xFEE0;
	return Common::isAlnum(ascii) || strchr("#&()*+-./<=>", ascii) ? ascii : ch;
}

static int getCharEquality(Common::u32char_type_t ch) {
	int num = charToNum(ch);

	if (g_director->getVersion() >= 1100) {
		// Director has its own idea of the case of letters since it uses Unicode
		switch (num) {
		case 0x9a:
		case 0x9c:
		case 0xe0:
		case 0xf1:
		case 0xf2:
		case 0xf3:
		case 0xff:
			return num;
		case 0x152:
		case 0x153:
			return 0xf2;
		case 0x161:
			return 0x160;
		case 0x17e:
			return 0xf3;
		default:
			return num > 255 ? num : equalityTableD6win[num];
		}
	}

	if (num > 255)
		return num;

	Common::Platform pl = g_director->getPlatform();
	Common::Language lang = g_director->getLanguage();
	int version = g_director->getVersion();

	if (pl == Common::kPlatformMacintosh && lang != Common::JA_JPN && version < 500)
		return equalityTableD3mac[num];

	if (lang == Common::JA_JPN)
		return num >= 'a' && num <= 'z' ? num - 'a' + 'A' : num;

	if (pl == Common::kPlatformMacintosh && lang != Common::JA_JPN && version < 900)
		return equalityTableD5mac[num];

	if (pl == Common::kPlatformWindows && lang != Common::JA_JPN && version < 500)
		return equalityTableD4win[num];

	if (pl == Common::kPlatformWindows && lang != Common::JA_JPN && version < 600)
		return equalityTableD5win[num];

	if (pl == Common::kPlatformWindows && lang != Common::JA_JPN)
		return equalityTableD6win[num];

	static bool isWarned = false;
	if (!isWarned)
		warning("BUILDBOT: No equality table for Director version: %d-%s", version, Common::getLanguageCode(lang));
	isWarned = true;
	return num >= 'a' && num <= 'z' ? num - 'a' + 'A' : num;
}

Common::U32String foldString(const Common::String &str, bool foldsWidth) {
	const bool isJapanese = g_director->getVersion() >= 1100 || g_director->getLanguage() == Common::JA_JPN;
	Common::U32String res = str.decode(Common::kUtf8);
	for (uint i = 0; i < res.size(); i++) {
		Common::u32char_type_t ch = res[i];
		if (isJapanese && !foldsWidth) {
			if (ch >= 0xFF41 && ch <= 0xFF5A)
				ch -= 0x20;
		} else if (isJapanese && ch >= 0x3000) {
			const Common::u32char_type_t ascii = foldFullWidth(ch);
			if (g_director->getVersion() >= 500 || g_director->getPlatform() == Common::kPlatformWindows || Common::isAlpha(ascii)) {
				ch = ascii;
			} else if (const uint32 kana = getBaseKana(ch)) {
				// Before Director 5 the comparison of the Mac OS is used, all variants of a kana are the same
				ch = kana;
			}
		}

		res.setChar(getCharEquality(ch), i);
	}

	return res;
}

Common::String foldMemberName(const Common::String &name, bool isLoose) {
	const int version = g_director->getVersion();
	if (version < 1100 && g_director->getLanguage() != Common::JA_JPN)
		return name;

	const bool isMac = version < 1100 && g_director->getPlatform() != Common::kPlatformWindows;
	if (!isLoose || (version >= 700 && version < 1100))
		return version < 700 ? name : foldString(name).encode(Common::kUtf8);

	Common::U32String res = name.decode(Common::kUtf8);
	for (uint i = 0; i < res.size(); i++) {
		const Common::u32char_type_t ch = res[i], ascii = foldFullWidth(ch);
		if (isMac && Common::isAlpha(ascii))
			res.setChar(ascii, i);
		else if (ch == 0x3000 && !isMac)
			res.setChar(' ', i);
		else if (const uint32 kana = isMac ? getBaseKana(ch) : getLargeKana(ch))
			res.setChar(kana, i);
	}

	// Different from all names which are not loose
	return "\x01" + foldString(res.encode(Common::kUtf8), !isMac).encode(Common::kUtf8);
}

size_t findString(const Common::String &str, const Common::String &substr, bool foldsWidth) {
	if (!isJapaneseSystem() || g_director->getVersion() >= 500 || g_director->getPlatform() == Common::kPlatformWindows)
		return foldString(str, foldsWidth).find(foldString(substr, foldsWidth));

	// Compares pieces with the same number of bytes. The first half of a character at the end does not count
	const Common::U32String source = str.decode(Common::kUtf8), target = foldString(substr);
	const uint targetBytes = substr.decode(Common::kUtf8).encode(Common::kWindows932).size();
	for (uint i = 0; i < source.size(); i++) {
		uint length = 0, bytes = 0;
		for (; i + length < source.size(); length++) {
			bytes += charToNum(source[i + length]) > 255 ? 2 : 1;
			if (bytes > targetBytes)
				break;
		}

		if (foldString(source.substr(i, length).encode(Common::kUtf8)) == target)
			return i;
	}

	return Common::U32String::npos;
}

bool compareStringEquality(const Common::String &s1, const Common::String &s2) {
	// Most strings are names in ASCII: decide without decoding them
	const char *c1 = s1.c_str(), *c2 = s2.c_str();
	for (; !((*c1 | *c2) & 0x80); c1++, c2++) {
		if (!*c1 || !*c2)
			return *c1 == *c2;
		if (*c1 != *c2 && getCharEquality((byte)*c1) != getCharEquality((byte)*c2))
			return false;
	}

	return foldString(s1) == foldString(s2);
}

void DirectorEngine::delayMillis(uint32 delay) {
	if (debugChannelSet(-1, kDebugFast))
		return;

	_system->delayMillis(delay);
}

void setupPictDecoder(Image::PICTDecoder &decoder) {
	decoder.setFontManager(g_director->_wm->_fontMan);
	// Since 7 only the Mac draws the lines, shapes and text
	decoder.setOnlyBitmaps(g_director->getPlatform() == Common::kPlatformWindows && g_director->getVersion() >= 700);
}

} // End of namespace Director

double readAppleFloat80(void *ptr_) {
	// Floats in an "80 bit IEEE Standard 754 floating
	// point number (Standard Apple Numeric Environment [SANE] data type
	// Extended).
	byte *ptr = (byte *)ptr_;

	uint16 signAndExponent = READ_BE_UINT16(&ptr[0]);
	uint64 mantissa = READ_BE_UINT64(&ptr[2]);

	return Common::XPFloat(signAndExponent, mantissa).toDouble(Common::XPFloat::kSemanticsSANE);
}

void hexdumpIfNotZero(byte *data, int len, const char *prefix) {
	bool nonZero = false;
	for (int i = 0; i < len; i++) {
		if (data[i] != 0) {
			nonZero = true;
			break;
		}
	}

	if (nonZero) {
		if (prefix)
			debugN("%s ", prefix);

		Common::hexdump(data, len);
	}
}

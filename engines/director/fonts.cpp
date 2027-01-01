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

#include "common/substream.h"

#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/movie.h"

namespace Director {

// The number of a font on the Mac, -1 if it does not exist
int getMacFont(const Common::String &name) {
	// Fonts which came with many Macs or programs. We only have similar ones
	static const struct {
		const char *name;
		int replacement;
	} similarFonts[] = {
		{ "Arial", Graphics::kMacFontHelvetica },
		{ "Courier New", Graphics::kMacFontCourier },
		{ "Palatino", Graphics::kMacFontTimes },
		{ "Times New Roman", Graphics::kMacFontTimes },
		{ "Verdana", Graphics::kMacFontGeneva }
	};

	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	if (fontMan->hasFont(name, false))
		return fontMan->getFontIdByName(name);
	for (const auto &font : similarFonts)
		if (name.equalsIgnoreCase(font.name))
			return fontMan->registerMissingFont(font.name, font.replacement, true);

	return -1;
}

void Cast::loadFontMap(Common::SeekableReadStreamEndian &stream) {
	if (stream.size() == 0)
		return;

	debugC(2, kDebugLoading, "****** Loading FontMap VWFM");

	uint16 count = stream.readUint16();
	uint32 offset = (count * 2) + 2;
	uint32 currentRawPosition = offset;

	for (uint16 i = 0; i < count; i++) {
		uint16 id = stream.readUint16();
		uint32 positionInfo = stream.pos();

		stream.seek(currentRawPosition);

		uint16 size = stream.readByte();
		Common::String font;

		for (uint16 k = 0; k < size; k++) {
			font += stream.readByte();
		}

		// Map cast font ID to window manager font ID
		FontMapEntry *entry = new FontMapEntry;
		Graphics::MacFontManager *fontMan = _vm->_wm->_fontMan;
		if (_vm->getPlatform() == Common::kPlatformMacintosh && id < 0x4000 && !font.empty()) {
			const int macFont = getMacFont(font);
			entry->toFont = macFont != -1 ? macFont : fontMan->registerMissingFont(font, Graphics::kMacFontGeneva);
		} else {
			entry->toFont = fontMan->registerFontName(font, id);
		}

		entry->platform = _platform;
		_fontMap[id] = entry;

		debugC(3, kDebugLoading, "Cast::loadFontMap: Mapping font %d (%s) to %d", id, font.c_str(), _fontMap[id]->toFont);
		currentRawPosition = stream.pos();
		stream.seek(positionInfo);
	}
}

uint16 Cast::getMappedFont(uint16 id) const {
	if (_fontMap.contains(id))
		return _fontMap[id]->toFont;

	// Director for Windows knows a few numbers of Mac fonts, the others become Arial
	if (_vm->getPlatform() == Common::kPlatformWindows && _vm->getVersion() >= 400) {
		const char *name = "Arial";

		// Later versions only know the numbers in the table, see addFixedFonts()
		if (_vm->getVersion() < 600) {
			switch (id) {
			case 0:
				name = "System";
				break;
			case 4:
				name = "Courier";
				break;
			case 2:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case 12:
			case 20:
				name = "Times New Roman";
				break;
			case 11:
			case 24:
				name = "Wingdings";
				break;
			case 22:
				name = "Courier New";
				break;
			case 23:
				name = "Symbol";
				break;
			default:
				break;
			}
		}

		int windowsFont = _vm->_wm->_fontMan->registerWindowsFont(name);
		if (windowsFont != -1)
			return windowsFont;
	}

	// Later versions for Mac use the system font, with the same exceptions as in addFixedFonts()
	if (_vm->getPlatform() != Common::kPlatformWindows && _vm->getVersion() >= 700 && !_fontMap.empty()
			&& (_version >= kFileVer700 || !(id <= 1 || id == 3 || id == 4)))
		return Graphics::kMacFontChicago;

	// Earlier ones draw a font which does not exist with Geneva, but it has no name
	if (_vm->getPlatform() == Common::kPlatformMacintosh && _vm->getVersion() < 700 && id > 1 && id < 0x4000
			&& getMacFont(_vm->_wm->_fontMan->getFontName(id)) == -1)
		return _vm->_wm->_fontMan->registerMissingFont("", Graphics::kMacFontGeneva);
	return id;
}

void Cast::loadFontMapV4(Common::SeekableReadStreamEndian &stream) {
	if (stream.size() == 0)
		return;

	debugC(2, kDebugLoading, "****** Loading FontMap Fmap");

	uint32 mapLength = stream.readUint32();
	/* uint32 namesLength = */ stream.readUint32();
	uint32 bodyStart = stream.pos();
	uint32 namesStart = bodyStart + mapLength;

	/* uint32 unk1 = */ stream.readUint32();
	/* uint32 unk2 = */ stream.readUint32();
	uint32 entriesUsed = stream.readUint32();
	/* uint32 entriesTotal = */ stream.readUint32();
	/* uint32 unk3 = */ stream.readUint32();
	/* uint32 unk4 = */ stream.readUint32();
	/* uint32 unk5 = */ stream.readUint32();

	for (uint32 i = 0; i < entriesUsed; i++) {
		uint32 nameOffset = stream.readUint32();

		uint32 returnPos = stream.pos();
		stream.seek(namesStart + nameOffset);
		uint32 nameLength = stream.readUint32();
		Common::String name = stream.readString(0, nameLength);
		stream.seek(returnPos);

		Common::Platform platform = platformFromID(stream.readUint16());
		uint16 id = stream.readUint16();

		// A number can be in the table for both platforms, the first one counts
		if (_fontMap.contains(id))
			continue;

		// Map cast font ID to window manager font ID
		FontMapEntry *entry = new FontMapEntry;
		_fontMap[id] = entry;
		entry->platform = platform;

		const Common::String mapped = isForeignFont(id) ? mapFontName(platform, name, *entry) : name;
		Graphics::MacFontManager *fontMan = _vm->_wm->_fontMan;
		int font = -1;
		if (_vm->getPlatform() == Common::kPlatformWindows) {
			if (id == 0 && _vm->getVersion() < 600) {
				// Number 0 is the system font, whatever the name says
				font = fontMan->registerWindowsFont("System");
				entry->remapChars = true;
				entry->sizeMap.clear();
			} else if (id < 0x4000 || fontMan->hasFont(mapped, true)) {
				// Windows replaces unknown fonts with Arial, but Monaco has a fixed width
				font = fontMan->registerWindowsFont(mapped.equalsIgnoreCase("Monaco") ? "Courier" : mapped);
			}
		} else if (getMacFont(mapped) != -1) {
			font = getMacFont(mapped);
		} else if (id < 0x4000) {
			font = fontMan->registerMissingFont(mapped, _vm->getVersion() < 700 ? Graphics::kMacFontGeneva : Graphics::kMacFontChicago);
		}

		entry->toFont = font != -1 ? font : fontMan->registerFontName(mapped, id);

		debugC(3, kDebugLoading, "Cast::loadFontMapV4: Mapping %s font %d (%s) to %d", getPlatformAbbrev(platform), id, name.c_str(), _fontMap[id]->toFont);
	}
}

// Font numbers which Director for Windows knows without an entry in the table
void Cast::addFixedFonts() {
	if (_vm->getPlatform() != Common::kPlatformWindows || _vm->getVersion() < 400 || _version >= kFileVer700)
		return;

	if (_vm->getVersion() < 600) {
		// The Mac system font is 0 in the texts, but 1000 in the table
		if (_fontMap.contains(1000) && !_fontMap.contains(0))
			_fontMap[0] = new FontMapEntry(*_fontMap[1000]);
		return;
	}

	static const struct {
		uint16 id;
		const char *name;
	} fixedFonts[] = { { 0, "Chicago" }, { 1, "Geneva" }, { 3, "Geneva" }, { 4, "Monaco" } };

	for (const auto &font : fixedFonts) {
		if (_fontMap.contains(font.id))
			continue;

		FontMapEntry *entry = new FontMapEntry;
		entry->platform = Common::kPlatformMacintosh;
		const Common::String mapped = mapFontName(entry->platform, font.name, *entry);
		int windowsFont = _vm->_wm->_fontMan->registerWindowsFont(mapped.equalsIgnoreCase("Monaco") ? "Courier" : mapped);
		if (windowsFont == -1) {
			delete entry;
			continue;
		}

		entry->toFont = windowsFont;
		_fontMap[font.id] = entry;
	}
}

// Takes a line of a font map apart
class FontMapLine {
public:
	// Director 4 to 6 know less than the later versions
	FontMapLine(const Common::String &line, bool isOld) : _pos(line.c_str()), _isOld(isOld) {}

	bool atEnd() {
		skipSpace();
		return !*_pos || isComment();
	}

	bool readArrow() {
		skipSpace();
		if (!isArrow())
			return false;
		_pos += 2;
		return true;
	}

	bool readPlatform(Common::String &name) {
		skipSpace();
		name.clear();
		while (*_pos && *_pos != ':')
			name += *_pos++;
		if (!*_pos)
			return false;

		_pos++;
		name.trim();
		return !_isOld || name.equalsIgnoreCase("Mac") || name.equalsIgnoreCase("Win");
	}

	// The platform can be given again in front of the name, as in "Mac:(Lingo)Geneva"
	bool readFont(Common::String &platform, Common::String &name) {
		skipSpace();
		char quote = 0;
		if (!_isOld) {
			if (isQuote())
				quote = *_pos++;

			if (*_pos == '(') {
				platform.clear();
				while (*++_pos && *_pos != ')')
					platform += *_pos;
				if (!*_pos)
					return false;

				_pos++;
			}
		}

		for (; *_pos; _pos++) {
			if (quote) {
				if (*_pos == quote)
					quote = 0;
				else
					name += *_pos;
			} else if (Common::isSpace(*_pos) || isComment() || isArrow()) {
				break;
			} else if (isQuote()) {
				quote = *_pos;
			} else if (_isOld && !Common::isAlnum(*_pos)) {
				return false;
			} else {
				name += *_pos;
			}
		}

		return !quote && !name.empty();
	}

	bool readMapNone() {
		skipSpace();
		if (!scumm_strnicmp(_pos, "Map None", 8)) {
			_pos += 8;
			return true;
		}

		if (!scumm_strnicmp(_pos, "Map All", 7))
			_pos += 7;
		return false;
	}

	bool readPair(int &from, int &to) {
		return readNumber(from) && readArrow() && readNumber(to);
	}

private:
	void skipSpace() {
		while (Common::isSpace(*_pos))
			_pos++;
	}

	bool isComment() const { return *_pos == ';' || (_pos[0] == '-' && _pos[1] == '-'); }
	bool isArrow() const { return _pos[0] == '=' && _pos[1] == '>'; }
	bool isQuote() const { return *_pos == '"' || (*_pos == '\'' && !_isOld); }

	bool readNumber(int &number) {
		skipSpace();
		if (!Common::isDigit(*_pos))
			return false;
		for (number = 0; Common::isDigit(*_pos); _pos++)
			number = MIN(number * 10 + (*_pos - '0'), 0xffff);
		return number || _isOld;
	}

	const char *_pos;
	bool _isOld;
};

static Common::Platform getFontPlatform() {
	return g_director->getPlatform() == Common::kPlatformWindows ? Common::kPlatformWindows : Common::kPlatformMacintosh;
}

bool FontXPlatformMap::readLine(const Common::String &text, bool isOld) {
	FontMapLine line(text, isOld);
	if (line.atEnd())
		return true;

	Common::String from, to;
	FontXPlatformInfo info;
	if (!line.readPlatform(from))
		return false;

	const bool isFont = !line.readArrow();
	if (isFont && (!line.readFont(from, info.fromFont) || !line.readArrow()))
		return false;
	if (!line.readPlatform(to) || (isFont && !line.readFont(to, info.toFont)))
		return false;

	const Common::Platform platform = getFontPlatform();
	const bool isWindows = platform == Common::kPlatformWindows;
	const bool isOurs = to.equalsIgnoreCase(isWindows ? "Win" : "Mac");
	const bool isForeign = from.equalsIgnoreCase(isWindows ? "Mac" : "Win");

	int fromNum, toNum;
	if (!isFont) {
		while (!line.atEnd()) {
			if (!line.readPair(fromNum, toNum))
				return false;

			// Only the upper half can be mapped
			if (fromNum < 128 || fromNum > 255 || toNum < 128 || toNum > 255) {
				if (isOld)
					continue;

				return false;
			}

			if (isOurs && isForeign)
				charMap[fromNum] = toNum;
		}

		return true;
	}

	info.remapChars = !line.readMapNone();
	while (!line.atEnd()) {
		if (!line.readPair(fromNum, toNum))
			return false;
		if (toNum && !info.sizeMap.contains(fromNum))
			info.sizeMap[fromNum] = toNum;
	}

	if (isOurs && (isForeign || from.equalsIgnoreCase("Lingo"))) {
		if (isForeign)
			info.fromPlatform = isWindows ? Common::kPlatformMacintosh : Common::kPlatformWindows;
		fonts.push_back(info);
		debugC(3, kDebugLoading, "FontXPlatformMap: Mapping %s font '%s' to '%s'", from.c_str(), info.fromFont.c_str(), info.toFont.c_str());
	}

	return true;
}

void FontXPlatformMap::load(const Common::String &text, bool isOld) {
	Common::String line;
	for (uint i = 0; i <= text.size(); i++) {
		// The text may be padded with zeros
		const char c = i < text.size() ? text[i] : 0;
		if (c && c != '\r' && c != '\n') {
			line += c;
			continue;
		}

		if (!readLine(line, isOld)) {
			warning("FontXPlatformMap: Format error in '%s'", Common::toPrintable(line).c_str());

			if (isOld) {
				// They do not use a font map with an error at all
				fonts.clear();
				charMap.clear();
				return;
			}
		}

		if (!c)
			break;

		line.clear();
	}
}

// What the players use after the font map of the movie
static const char *const defaultWindowsFonts =
	"Lingo:_DEFAULT_ => Win:System\n"
	"Lingo:Courier => Win:Courier\n"
	"Lingo:Geneva => Win:Arial\n"
	"Lingo:Helvetica => Win:Helvetica\n"
	"Lingo:Helvetica => Win:Arial\n"
	"Mac:Helv => Win:Helv\n"
	"Mac:Helv => Win:'MS Sans Serif'\n";

// These are the same for names set by Lingo
static const char *const defaultWindowsMacFonts =
	"%:Athens => Win:'Times New Roman'\n"
	"%:Athens => Win:'MS Serif'\n"
	"%:Cairo => Win:Wingdings\n"
	"%:London => Win:'Times New Roman'\n"
	"%:London => Win:'MS Serif'\n"
	"%:Monaco => Win:Courier\n"
	"%:Symbol => Win:Symbol Map None\n"
	"%:Taliesin => Win:Wingdings Map None\n"
	"%:Times => Win:'Times New Roman' 14=>12 18=>14 24=>18 30=>24\n"
	"%:Times => Win:Times 14=>12 18=>14 24=>18 30=>24\n"
	"%:Times => Win:'MS Serif'\n"
	"%:Toronto => Win:'Times New Roman'\n"
	"%:Toronto => Win:'MS Serif'\n"
	"%:Venice => Win:'Times New Roman'\n"
	"%:Venice => Win:'MS Serif'\n";

static const char *const defaultMacFonts =
	"Lingo:_DEFAULT_ => Mac:Chicago\n"
	"Win:Symbol => Mac:Symbol Map None\n";

static Common::String getWindowsMacFonts(const char *platform) {
	Common::String res;
	for (const char *c = defaultWindowsMacFonts; *c; c++) {
		if (*c == '%')
			res += platform;
		else
			res += *c;
	}

	return res;
}

// Windows letters for the Mac letters from 128 on. Those which Windows does not have get unused codes
static const byte defaultMacCharsToWin[128] = {
	196, 197, 199, 201, 209, 214, 220, 225, 224, 226, 228, 227, 229, 231, 233, 232,
	234, 235, 237, 236, 238, 239, 241, 243, 242, 244, 246, 245, 250, 249, 251, 252,
	134, 176, 162, 163, 167, 149, 182, 223, 174, 169, 153, 180, 168, 141, 198, 216,
	144, 177, 143, 142, 165, 181, 240, 221, 222, 254, 138, 170, 186, 253, 230, 248,
	191, 161, 172, 175, 131, 188, 208, 171, 187, 133, 160, 192, 195, 213, 140, 156,
	173, 151, 147, 148, 145, 146, 247, 215, 255, 159, 158, 164, 139, 155, 128, 129,
	135, 183, 130, 132, 137, 194, 202, 193, 203, 200, 205, 206, 207, 204, 211, 212,
	157, 210, 218, 219, 217, 166, 136, 152, 150, 154, 178, 190, 184, 189, 179, 185,
};

// The font map which Director writes into new movies. Protected movies only say that they have it
static const char *const standardFonts =
	"Mac:Chicago => Win:System\n"
	"Mac:Courier => Win:\"Courier New\"\n"
	"Mac:Geneva => Win:\"MS Sans Serif\"\n"
	"Mac:Helvetica => Win:Arial\n"
	"Mac:Monaco => Win:Terminal\n"
	"Mac:\"New York\" => Win:\"MS Serif\"\n"
	"Mac:Symbol => Win:Symbol Map None\n"
	"Mac:Times => Win:\"Times New Roman\" 14=>12 18=>14 24=>18 30=>24\n"
	"Mac:Palatino => Win:\"Times New Roman\"\n"
	"Win:Arial => Mac:Helvetica\n"
	"Win:\"Courier\" => Mac:Courier\n"
	"Win:\"Courier New\" => Mac:Courier\n"
	"Win:\"MS Serif\" => Mac:\"New York\"\n"
	"Win:\"MS Sans Serif\" => Mac:Geneva\n"
	"Win:Symbol => Mac:Symbol Map None\n"
	"Win:System => Mac:Chicago\n"
	"Win:Terminal => Mac:Monaco\n"
	"Win:\"Times New Roman\" => Mac:\"Times\" 12=>14 14=>18 18=>24 24=>30\n";

static const char *const standardJapaneseFonts =
	"Mac:Osaka => Win:\"\202l\202r \203S\203V\203b\203N\" Map None\n"
	"Win:\"\202l\202r \203S\203V\203b\203N\" => Mac:Osaka Map None\n"
	"Win:\"\202l\202r \226\276\222\251\" => Mac:Osaka Map None\n"
	"Win:\"\225W\217\200\203S\203V\203b\203N\" => Mac:Osaka Map None\n"
	"Win:\"\225W\217\200\226\276\222\251\" => Mac:Osaka Map None\n"
	"Win:\"\226\276\222\251\" => Mac:Osaka Map None\n";

// Since D8.5
static const char *const standardKoreanFonts =
	"Mac:AppleGothic => Win:\"\261\274\270\262\" Map None\n"
	"Mac:Seoul => Win:\"\261\303\274\255\" Map None\n"
	"Mac:AppleMyungio => Win:\"\265\270\277\362\" Map None\n"
	"Mac:\"\307\321\260\255\303\274\" => Win:\"\271\331\305\301\" Map None\n"
	"Win:\"\261\274\270\262\" => Mac:AppleGothic Map None\n"
	"Win:\"\261\274\270\262\303\274\" => Mac:AppleGothic Map None\n"
	"Win:\"\261\303\274\255\" => Mac:Seoul Map None\n"
	"Win:\"\261\303\274\255\303\274\" => Mac:Seoul Map None\n"
	"Win:\"\265\270\277\362\" => Mac:AppleMyungio Map None\n"
	"Win:\"\265\270\277\362\303\274\" => Mac:AppleMyungio Map None\n"
	"Win:\"\271\331\305\301\" => Mac:\"\307\321\260\255\303\274\" Map None\n"
	"Win:\"\271\331\305\301\303\274\" => Mac:\"\307\321\260\255\303\274\" Map None\n";

void FontXPlatformMap::loadStandard() {
	const int version = g_director->getVersion();
	const bool isOld = version < 700;
	Common::String japanese(standardJapaneseFonts), korean(standardKoreanFonts);
	if (version >= 1100) {
		japanese = Common::U32String(japanese, Common::kWindows932).encode(Common::kUtf8);
		korean = Common::U32String(korean, Common::kWindows949).encode(Common::kUtf8);
	}

	load(standardFonts, isOld);
	load(japanese, isOld);
	if (version >= 850)
		load(korean, isOld);

	// Movies of D11 have Unicode texts
	for (int i = 0; i < 128 && version < 1100; i++) {
		if (getFontPlatform() == Common::kPlatformWindows)
			charMap[i + 128] = defaultMacCharsToWin[i];
		else
			charMap[defaultMacCharsToWin[i]] = i + 128;
	}
}

void Cast::loadFXmp() {
	debugC(2, kDebugLoading, "****** Loading cross-platform font map FXmp");

	// Director 7 and later also have a font map of their own
	if (_vm->getVersion() >= 700) {
		if (_vm->getPlatform() == Common::kPlatformWindows) {
			_defaultFontMap.load(defaultWindowsFonts, false);
			_defaultFontMap.load(getWindowsMacFonts("Mac"), false);
			_defaultFontMap.load(getWindowsMacFonts("Lingo"), false);
		} else {
			_defaultFontMap.load(defaultMacFonts, false);
		}
	}

	// The font map of the movie is for its external casts, too. Director 7 and later do not look at theirs
	Common::SharedPtr<Archive> movieArchive = _movie ? _movie->getArchive() : nullptr;
	Common::SeekableReadStreamEndian *stream = nullptr;
	if (_vm->getVersion() < 700 || !movieArchive)
		stream = _castArchive->getMovieResourceIfPresent(MKTAG('F', 'X', 'm', 'p'));
	if (!stream && movieArchive)
		stream = movieArchive->getMovieResourceIfPresent(MKTAG('F', 'X', 'm', 'p'));
	if (!stream)
		return;

	// If the font map is the standard one, protected movies have only its size
	if (stream->size() == 4)
		_fontXPlatformMap.loadStandard();
	else
		_fontXPlatformMap.load(stream->readString(0, stream->size()), _vm->getVersion() < 700);
	delete stream;
}

bool Cast::isForeignFont(uint16 id) const {
	const FontMapEntry *entry = _fontMap.getValOrDefault(id);
	Common::Platform platform = _platform;
	if (entry)
		platform = entry->platform;
	else if (_vm->getVersion() >= 700 && !_fontMap.empty())
		return false;
	return platform == (_vm->getPlatform() == Common::kPlatformWindows ? Common::kPlatformMacintosh : Common::kPlatformWindows);
}

Common::String Cast::mapFontName(Common::Platform platform, const Common::String &name, FontMapEntry &entry) const {
	Graphics::MacFontManager *fontMan = _vm->_wm->_fontMan;
	const bool isWindows = _vm->getPlatform() == Common::kPlatformWindows;
	const int version = _vm->getVersion();
	// Not known for Japanese systems, where the last one is often a font without Japanese letters
	const bool takesLast = version < 700 && _vm->getPlatformEncoding() != Common::kWindows932;

	const FontXPlatformInfo *found = nullptr, *defaultInfo = nullptr, *missing = nullptr;
	for (int pass = 0; pass < 2 && !found; pass++) {
		for (const auto &info : (pass ? _defaultFontMap : _fontXPlatformMap).fonts) {
			if (info.fromPlatform != platform)
				continue;

			const bool isDefault = info.fromFont.equalsIgnoreCase("_DEFAULT_");
			const bool isSame = version >= 500 && version < 700 ? info.fromFont == name : info.fromFont.equalsIgnoreCase(name);
			if (!isDefault && !isSame)
				continue;

			if (isWindows ? !fontMan->hasFont(info.toFont, true) : getMacFont(info.toFont) == -1) {
				if (!isDefault && !missing)
					missing = &info;
			} else if (isDefault) {
				if (!defaultInfo)
					defaultInfo = &info;
			} else if (!found || takesLast) {
				// Director 7 and later take the first font which exists, the earlier ones the last
				found = &info;
			}
		}
	}

	const FontXPlatformInfo *info = found ? found : defaultInfo;
	if (info) {
		entry.remapChars = info->remapChars;
		entry.sizeMap = info->sizeMap;
		return !found && (isWindows ? fontMan->hasFont(name, true) : getMacFont(name) != -1) ? name : info->toFont;
	}

	if (missing && version >= 700)
		return missing->toFont;

	return name;
}

Common::U32String Cast::decodeFontText(const Common::String &text, uint16 id, uint16 toFont) {
	const Common::CodePage fileEncoding = getFileEncoding();
	if (fileEncoding == Common::kUtf8)
		return Common::U32String(text, fileEncoding);
	const Common::CodePage encoding = detectFontEncoding(_platform, toFont);
	if (_vm->getVersion() < 400 || (encoding != Common::kMacRoman && encoding != Common::kWindows1252))
		return Common::U32String(text, encoding);

	const Common::CodePage native = getEncoding(_vm->getPlatform(), Common::UNK_LANG);
	if (!isForeignFont(id) || !mapsFontLetters(id, toFont))
		return Common::U32String(text, native);
	// Director shows the wrong letters without a table
	if (_fontXPlatformMap.charMap.empty())
		return Common::U32String(text, native == Common::kMacRoman ? Common::kWindows1252 : Common::kMacRoman);

	Common::String res;
	for (uint i = 0; i < text.size(); i++)
		res += (char)_fontXPlatformMap.charMap.getValOrDefault(text[i], text[i]);
	return Common::U32String(res, native);
}

Common::String Cast::encodeFontText(const Common::U32String &text, uint16 id, uint16 toFont) {
	const Common::CodePage fileEncoding = getFileEncoding();
	if (fileEncoding == Common::kUtf8)
		return text.encode(fileEncoding);
	const Common::CodePage encoding = detectFontEncoding(_platform, toFont);
	if (_vm->getVersion() < 400 || (encoding != Common::kMacRoman && encoding != Common::kWindows1252))
		return text.encode(encoding);

	const Common::CodePage native = getEncoding(_vm->getPlatform(), Common::UNK_LANG);
	if (!isForeignFont(id) || !mapsFontLetters(id, toFont))
		return text.encode(native);
	if (_fontXPlatformMap.charMap.empty())
		return text.encode(native == Common::kMacRoman ? Common::kWindows1252 : Common::kMacRoman);

	CharMap toFile;
	for (auto &it : _fontXPlatformMap.charMap)
		toFile[it._value] = it._key;
	Common::String res = text.encode(native);
	for (uint i = 0; i < res.size(); i++)
		res.setChar(toFile.getValOrDefault(res[i], res[i]), i);

	return res;
}

bool Cast::mapsFontLetters(uint16 id, uint16 toFont) const {
	const FontMapEntry *entry = _fontMap.getValOrDefault(id);
	if (!entry)
		return !_vm->_wm->_fontMan->isWindowsSymbolFont(toFont);
	return entry->remapChars && (id < 0x4000 || _vm->getPlatform() != Common::kPlatformWindows);
}

uint16 Cast::getFileFont(uint16 toFont, uint16 &fontSize, int oldId) {
	const bool isOld = oldId != -1 && getMappedFont(oldId) == toFont;
	uint16 id = isOld ? oldId : toFont, fileSize = fontSize;
	int best = isOld ? 3 : 4, last = 4;	// Texts before D7 know the numbers up to 4 without a table

	for (auto &it : _fontMap) {
		const FontMapEntry *entry = it._value;
		if (it._key < 0x4000)
			last = MAX<int>(last, it._key);
		if (entry->toFont != toFont)
			continue;

		// The font itself is better than one which is replaced by it, and the size must survive
		uint16 size = fontSize;
		for (auto &sizes : entry->sizeMap) {
			if (sizes._value == fontSize) {
				size = sizes._key;
				break;
			}
		}

		const bool sameSize = entry->sizeMap.getValOrDefault(size, size) == fontSize;
		const int rank = !sameSize ? 3 : it._key == oldId ? 0 : isForeignFont(it._key) ? 2 : 1;
		if (rank < best || (rank == best && !isOld && it._key < id)) {
			best = rank;
			id = it._key;
			fileSize = size;
		}
	}

	fontSize = fileSize;
	if (best != 4)
		return id;

	const Common::String name = _vm->_wm->_fontMan->getFontName(toFont);
	if (name.empty()) {
		warning("Cast::getFileFont(): Font %d has no name", toFont);
		return id;
	}

	FontMapEntry *entry = new FontMapEntry;
	entry->toFont = toFont;
	entry->platform = _vm->getPlatform();
	_fontMap[last + 1] = entry;
	_newFonts[last + 1] = name;

	return last + 1;
}

Common::CodePage Cast::getFileEncoding() {
	// Returns the default encoding for the file this cast is contained in.
	// This depends on which platform the file was made on.
	if (_version >= kFileVer1100)
		return Common::kUtf8;
	return getEncoding(_platform, _vm->getLanguage());
}

Common::U32String Cast::decodeString(const Common::String &str) {
	const Common::CodePage encoding = getFileEncoding();
	if (_vm->getVersion() < 400 || (encoding != Common::kMacRoman && encoding != Common::kWindows1252))
		return str.decode(encoding);

	// Names and scripts have Mac letters in the files of both platforms
	if (_vm->getPlatform() != Common::kPlatformWindows)
		return str.decode(Common::kMacRoman);

	Common::String res;
	for (uint i = 0; i < str.size(); i++) {
		const byte c = str[i];
		if (_fontXPlatformMap.charMap.empty())
			res += (char)(c < 128 ? c : defaultMacCharsToWin[c - 128]);
		else
			res += (char)_fontXPlatformMap.charMap.getValOrDefault(c, c);
	}

	return res.decode(Common::kWindows1252);
}

Common::String Cast::encodeString(const Common::String &str) {
	const Common::U32String text = str.decode(Common::kUtf8);
	const Common::CodePage encoding = getFileEncoding();
	if (encoding != Common::kMacRoman && encoding != Common::kWindows1252)
		return text.encode(encoding);
	if (_vm->getPlatform() != Common::kPlatformWindows)
		return text.encode(Common::kMacRoman);

	CharMap toFile;
	for (int i = 0; i < 128 && _fontXPlatformMap.charMap.empty(); i++)
		toFile[defaultMacCharsToWin[i]] = i + 128;
	for (auto &it : _fontXPlatformMap.charMap)
		toFile[it._value] = it._key;
	Common::String res = text.encode(Common::kWindows1252);
	for (uint i = 0; i < res.size(); i++)
		res.setChar(toFile.getValOrDefault(res[i], res[i]), i);

	return res;
}

} // End of namespace Director

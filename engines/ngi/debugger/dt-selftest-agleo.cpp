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

#include "common/debug.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/anigames/client/lists.h"
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/resources.h"

namespace NGI {
namespace DT {

namespace {

using namespace AniGames;

// FNV-1a of the values, to compare them with the original
uint32 hashBytes(uint32 hash, const Common::String &text) {
	for (uint i = 0; i < text.size(); i++)
		hash = (hash ^ (byte)text[i]) * 16777619u;

	return hash;
}

void check(uint &done, uint &failed, bool ok, const char *what) {
	done++;

	if (!ok) {
		failed++;
		debug("DT agcod FAILED %s", what);
	}
}

// the values of every .cod file decoded
void testCodFiles(uint &done, uint &failed) {
	static const char *const files[] = { "deals.cod", "equip.cod", "finance.cod", "funds.cod", "math.cod", "office.cod", "scenario.cod" };
	FolderList folders;

	folders.add(".\\data\\");

	for (uint f = 0; f < ARRAYSIZE(files); f++) {
		Common::Path path;
		IniFile ini;
		uint32 hash = 2166136261u;
		uint values = 0;
		uint plain = 0;
		Common::Array<Common::String> sections;

		check(done, failed, folders.find(files[f], path) && ini.load(path), files[f]);
		ini.getSectionNames(sections);

		for (uint s = 0; s < sections.size(); s++) {
			Common::Array<Common::String> lines;

			ini.getSection(sections[s].c_str(), lines);

			for (uint l = 0; l < lines.size(); l++) {
				const int eq = lines[l].find('=');

				if (eq < 0)
					continue;

				Common::String key = lines[l].substr(0, eq);

				key.trim();

				// the letters a to p, an even count: the other values are not coded
				ini.setDecode(false);

				const Common::String raw = ini.getString(sections[s].c_str(), key.c_str());
				bool coded = !(raw.size() & 1);

				for (uint i = 0; i < raw.size(); i++)
					coded = coded && raw[i] >= 'a' && raw[i] <= 'p';

				if (!coded)
					plain++;

				ini.setDecode(true);

				hash = hashBytes(hash, sections[s] + "." + key + "=" + ini.getString(sections[s].c_str(), key.c_str()) + "\n");
				values++;
			}
		}

		debug("DT agcod %s sections %u values %u crc %08x", files[f], sections.size(), values, hash);
		check(done, failed, !plain, "a value is not coded");
	}
}

// the text of the four paks: every section of a pak as TextPaks gives it
void testTextPaks(uint &done, uint &failed) {
	FolderList folders;
	TextPaks texts(&folders);

	folders.add(".\\data\\");

	for (uint p = 1; p <= 4; p++) {
		Common::Path path;
		IniFile ini;
		uint32 hash = 2166136261u;
		uint length = 0;
		Common::Array<Common::String> sections;

		check(done, failed, folders.find(Common::String::format("txt%d.pak", p), path) && ini.load(path), "a text pak");
		ini.getSectionNames(sections);

		for (uint s = 0; s < sections.size(); s++) {
			const Common::String &text = texts.get(sections[s]);

			hash = hashBytes(hash, sections[s] + "\n" + text + "\n");
			length += text.size();
		}

		debug("DT agcod txt%u.pak sections %u chars %u crc %08x", p, sections.size(), length, hash);
	}
}

// the lines and values of the sections of Leo.ini, geo.ini, book.ini and the lists of ani_moves.ini
void testProfileFiles(uint &done, uint &failed) {
	static const char *const files[] = { "Leo.ini", "geo.ini", "book.ini" };
	static const uint32 expected[] = { 0x2bafe062, 0x269558bd, 0x76c0a3c4 };
	FolderList folders;

	folders.add(".\\data\\");

	for (uint f = 0; f < ARRAYSIZE(files); f++) {
		Common::Path path(files[f]);
		IniFile ini;
		uint32 hash = 2166136261u;
		uint lineCount = 0;
		Common::Array<Common::String> sections;

		check(done, failed, (f == 0 || folders.find(files[f], path)) && ini.load(path), files[f]);
		ini.getSectionNames(sections);

		for (uint s = 0; s < sections.size(); s++) {
			Common::Array<Common::String> lines;

			ini.getSection(sections[s].c_str(), lines, 0x100000);
			hash = hashBytes(hash, "[" + sections[s] + "]\n");

			for (uint l = 0; l < lines.size(); l++) {
				const int eq = lines[l].find('=');
				Common::String key = eq < 0 ? lines[l] : lines[l].substr(0, eq);

				key.trim();
				hash = hashBytes(hash, key + "=" + ini.getString(sections[s].c_str(), key.c_str()) + "\n");
				lineCount++;
			}
		}

		debug("DT agcod profile %s sections %u lines %u crc %08x", files[f], sections.size(), lineCount, hash);
		check(done, failed, hash == expected[f], "the values of a profile file");
	}

	uint32 hash = 2166136261u;
	uint lineCount = 0;

	for (int kind = 17; kind <= 32; kind++) {
		const char *name = ListBase::sectionName(kind);
		Common::StringArray lines;

		check(done, failed, name && ListBase::readSection("AniGames/ani_moves.ini", name, lines), "a section of ani_moves.ini");
		hash = hashBytes(hash, Common::String("[") + (name ? name : "") + "]\n");

		for (uint l = 0; l < lines.size(); l++)
			hash = hashBytes(hash, lines[l] + "\n");

		lineCount += lines.size();
	}

	debug("DT agcod profile ani_moves.ini lines %u crc %08x", lineCount, hash);
	check(done, failed, lineCount == 49 && hash == 0xc962d7d9, "the lines of the lists");
}

// IniFile on a text: comments, quotes, cases, the limit of a section buffer, the lists of numbers
void testIniFile(uint &done, uint &failed) {
	IniFile ini;
	Common::String longText = "[long]\n";
	Common::Array<Common::String> lines;
	int numbers[3] = { -1, -1, -1 };

	for (int i = 0; i < 20; i++)
		longText += Common::String::format("%s%d\n", "0123456789012345678901234567890123456789", i);

	ini.setText("; a comment\r\n[Main]\r\nName = \"quoted\" \r\n  Key=value ; text\r\nNum=42abc\r\nFlt=2.5\r\nList=4, 5 ,6\r\nPair=7,8\r\nEmpty=\r\n\r\n; skipped\r\n// skipped too\r\nplain line\r\n[other]\r\nName=second\r\n" + longText);

	check(done, failed, ini.getString("main", "name") == "quoted", "quotes are removed, names ignore the case");
	check(done, failed, ini.getString("MAIN", "key") == "value ; text", "the value runs to the end of the line");
	check(done, failed, ini.getString("main", "nothing").empty(), "a missing key is empty");
	check(done, failed, ini.getString("none", "name").empty(), "a missing section is empty");
	check(done, failed, ini.getInt("main", "num") == 42, "atoi");
	check(done, failed, ini.getFloat("main", "flt") == 2.5f, "atof");
	ini.getTriple("main", "list", numbers);
	check(done, failed, numbers[0] == 4 && numbers[1] == 5 && numbers[2] == 6, "three numbers");
	ini.getTriple("main", "pair", numbers);
	check(done, failed, numbers[0] == 7 && numbers[1] == 8 && numbers[2] == 0, "a missing number is zero");
	ini.getPair("main", "list", numbers);
	check(done, failed, numbers[0] == 4 && numbers[1] == 5, "two numbers");
	check(done, failed, ini.hasKey("main", "num") && !ini.hasKey("main", "empty") && !ini.hasKey("main", "nothing"), "hasKey");

	ini.getSection("main", lines);
	check(done, failed, lines.size() == 8 && lines[7] == "plain line", "the lines of a section without comments (; and //) and blanks");

	ini.getSection("long", lines, 0x100);
	// 6 whole lines with their separators, then 2 characters of the seventh: 254 in all
	check(done, failed, lines.size() == 7 && lines[0].size() == 41 && lines[6].size() == 2, "a section is cut by the buffer");

	check(done, failed, IniFile::decodeCod("dadecmdadhcmdadi") == "04,07,08", "decodeCod");
	check(done, failed, IniFile::decodeCod("").empty(), "decodeCod of nothing");

	Common::Array<Common::String> tokens;

	IniFile::splitTokens(" a,, b  c,", " ,", tokens);
	check(done, failed, tokens.size() == 3 && tokens[2] == "c", "splitTokens");
}


void checkRes(uint &done, uint &failed, bool ok, const char *what) {
	done++;

	if (!ok) {
		failed++;
		debug("DT agres FAILED %s", what);
	}
}

// every id of the four tables loads, with its numbers hashed
void testResourceTables(Resources &res, uint &done, uint &failed) {
	uint32 hash = 2166136261u;
	uint dibs = 0;
	uint ngbs = 0;

	for (uint i = 0; i < kImageTableSize; i++) {
		const ImageRow &row = kImageTable[i];
		Picture *picture = res.getImage(row._id);

		checkRes(done, failed, picture != nullptr, row._file);

		if (!picture)
			continue;

		checkRes(done, failed, !row._palette || (picture->_palette && picture->_palette->size() == 1024), row._file);

		if (picture->_isDib) {
			dibs++;
			checkRes(done, failed, picture->_dib._width > 0 && picture->_dib._height > 0 && picture->_dib._size > 0, "a DIB has pixels");
			hash = hashBytes(hash, Common::String::format("%d %s %d %d %d\n", row._id, row._file, picture->_dib._width, picture->_dib._height, (int)picture->_dib._type));
		} else {
			ngbs++;
			hash = hashBytes(hash, Common::String::format("%d %s %d %d 0\n", row._id, row._file, picture->width(), picture->height()));
		}

		res.releaseImage(row._id);
	}

	debug("DT agres images %u dib %u ngb %u palettes %u crc %08x", kImageTableSize, dibs, ngbs, res.palettes(), hash);

	hash = 2166136261u;

	for (uint i = 0; i < kFontTableSize; i++) {
		const FontData *font = res.getFont(kFontTable[i]._id);

		checkRes(done, failed, font != nullptr, kFontTable[i]._name);

		if (font)
			hash = hashBytes(hash, Common::String::format("%d %s %u %d %d\n", kFontTable[i]._id, kFontTable[i]._name, font->_file.size(), font->_info._height, font->_info._spacing));
	}

	debug("DT agres fonts %u crc %08x", kFontTableSize, hash);

	hash = 2166136261u;

	uint loops = 0;

	for (uint i = 0; i < kSoundTableSize; i++) {
		const SoundData *sound = res.getSound(kSoundTable[i]._id);

		checkRes(done, failed, sound && sound->_wave.size() > 12 && !memcmp(sound->_wave.data(), "RIFF", 4) && !memcmp(sound->_wave.data() + 8, "WAVE", 4), kSoundTable[i]._name);

		if (sound) {
			hash = hashBytes(hash, Common::String::format("%d %s %u %d\n", kSoundTable[i]._id, kSoundTable[i]._name, sound->_wave.size(), sound->_loop));
			loops += sound->_loop;
		}
	}

	debug("DT agres sounds %u loops %u crc %08x", kSoundTableSize, loops, hash);

	hash = 2166136261u;

	for (uint i = 0; i < kCursorTableSize; i++) {
		const CursorImage *cursor = res.getCursor(kCursorTable[i]._id);

		checkRes(done, failed, cursor && cursor->_width == 32 && cursor->_height == 32, kCursorTable[i]._file);

		if (!cursor)
			continue;

		uint transparent = 0;

		for (uint p = 0; p < cursor->_pixels.size(); p++)
			transparent += cursor->_pixels[p] == CursorImage::kKey;

		hash = hashBytes(hash, Common::String::format("%d %s %d %d %06x %06x %u\n", kCursorTable[i]._id, kCursorTable[i]._file, cursor->_hotX, cursor->_hotY, cursor->_colors[0], cursor->_colors[1], transparent));
	}

	debug("DT agres cursors %u crc %08x", kCursorTableSize, hash);
}

// the users of a cached object, the names, the texts and Leo.ini
void testResourceCaches(Resources &res, uint &done, uint &failed) {
	Picture *first = res.getImage(3);
	Picture *second = res.getImage(3);

	checkRes(done, failed, first && first == second && res.imageUsers(3) == 2, "a second user gets the same picture");
	res.releaseImage(3);
	checkRes(done, failed, res.imageUsers(3) == 1, "one user left");
	res.releaseImage(3);
	checkRes(done, failed, res.imageUsers(3) == 0, "no user, no picture");
	checkRes(done, failed, res.getImage(3) != nullptr && res.imageUsers(3) == 1, "the picture loads again");
	res.releaseImage(3);
	checkRes(done, failed, res.getImage(1000) == nullptr, "an unknown id");

	checkRes(done, failed, res.getFontByName("TINY.eft") == res.getFont(4) && res.getFontByName("comic.eft") == res.getFont(0), "a font by name");
	checkRes(done, failed, !res.getFontByName("none.eft"), "an unknown font name");

	Common::SharedPtr<SoundData> sound = res.loadSound("btn_cmn.wav", false);

	checkRes(done, failed, sound && sound->_wave.size() == 602, "a sound by name");

	const Common::String greet = res.getText("greet_letter");

	checkRes(done, failed, greet.hasPrefix("\xCF\xEE\xEF\xF0\xEE\xE1\xF3\xE9\xF2\xE5") && greet.contains("\n_\n_"), "the lines of the greeting are joined");
	checkRes(done, failed, res.getText("no_such_key").empty(), "an unknown key");
	res.eraseText("greet_letter");
	checkRes(done, failed, res.getText("greet_letter") == greet, "a text loads again");
	checkRes(done, failed, res.getText("date_format") == "\xC3\xEE\xE4 %d, %s", "date_format");

	IniFile ini;

	checkRes(done, failed, ini.load("Leo.ini"), "Leo.ini is in the game folder");
	checkRes(done, failed, ini.getInt("startup", "intro") == 1 && ini.getInt("settings", "wave_vol") == 100, "Leo.ini settings");
	checkRes(done, failed, ini.getString("urls", "leo_on_www") == "http://www.wwf.ru/leogame/", "Leo.ini urls");
}

} // namespace

bool selfTestAnigamesLeo(const Common::String &what) {
	uint done = 0;
	uint failed = 0;

	if (what == "agcod") {
		testIniFile(done, failed);
		testCodFiles(done, failed);
		testTextPaks(done, failed);
		testProfileFiles(done, failed);
		debug("DT agcod checks %u failed %u", done, failed);

		return true;
	}

	if (what == "agres") {
		Resources res;
		IniFile ini;

		check(done, failed, ini.load("Leo.ini"), "Leo.ini");
		res.loadFolders(ini);
		check(done, failed, !res.folders().empty(), "the folders");
		testResourceTables(res, done, failed);
		testResourceCaches(res, done, failed);
		debug("DT agres checks %u failed %u", done, failed);

		return true;
	}

	return selfTestAnigamesApp(what) || selfTestAnigamesWidgets(what) || selfTestAnigamesScreens(what);
}

} // namespace DT
} // namespace NGI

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
		uint lines = 0;
		Common::Array<Common::String> sections;

		check(done, failed, folders.find(Common::String::format("txt%d.pak", p), path) && ini.load(path), "a text pak");
		ini.getSectionNames(sections);

		for (uint s = 0; s < sections.size(); s++) {
			const Common::Array<Common::String> &text = texts.get(sections[s]);

			hash = hashBytes(hash, sections[s] + "\n");

			for (uint l = 0; l < text.size(); l++) {
				hash = hashBytes(hash, text[l] + "\n");
				lines++;
			}
		}

		debug("DT agcod txt%u.pak sections %u lines %u crc %08x", p, sections.size(), lines, hash);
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

	return false;
}

} // namespace DT
} // namespace NGI

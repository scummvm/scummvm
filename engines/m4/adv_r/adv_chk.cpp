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

#include "common/util.h"
#include "m4/adv_r/adv_chk.h"
#include "m4/m4.h"
#include "m4/core/errors.h"
#include "m4/fileio/sys_file.h"
#include "m4/vars.h"

namespace M4 {

static HotSpotRec *read_hotspots(SysFile *fpdef, HotSpotRec *h, int32 num) {
	char s[MAX_FILENAME_SIZE];
	HotSpotRec *head = nullptr;

	for (int32 i = 0; i < num; i++) {
		const int32 x1 = fpdef->readSint32LE();
		const int32 y1 = fpdef->readSint32LE();
		const int32 x2 = fpdef->readSint32LE();
		const int32 y2 = fpdef->readSint32LE();

		h = hotspot_new(x1, y1, x2, y2);
		if (!head)
			head = h;
		else
			head = hotspot_add(head, h, false);

		if (!h)
			error_show(FL, "Null head");
		
		h->feet_x = fpdef->readSint32LE();
		h->feet_y = fpdef->readSint32LE();
		h->facing = fpdef->readSByte();
		h->active = fpdef->readSByte();
		h->cursor_number = fpdef->readSByte();
		h->syntax = fpdef->readSByte();
		h->vocabID = fpdef->readSint32LE();
		h->verbID = fpdef->readSint32LE();

		// -------

		int32 str_len = fpdef->readSint32LE();

		if (str_len) {
			if (!fpdef->read((byte *)s, str_len))
				error_show(FL, "Could not read vocab");
			hotspot_newVocab(h, s);
		}

		str_len = fpdef->readSint32LE();

		if (str_len) {
			if (!fpdef->read((byte *)s, str_len))
				error_show(FL, "Could not read verb");
			hotspot_newVerb(h, s);
		}

		str_len = fpdef->readSint32LE();

		if (str_len) {
			if (!fpdef->read((byte *)s, str_len))
				error_show(FL, "Could not read prep");
			hotspot_newPrep(h, s);
		}

		str_len = fpdef->readSint32LE();

		if (str_len) {
			if (!fpdef->read((byte *)s, str_len))
				error_show(FL, "Could not read sprite");
			hotspot_new_sprite(h, s);
		}

		h->hash = fpdef->readSint16LE();
	}

	return head;
}

static void load_def(SysFile *fpdef) {
	char s[MAX_FILENAME_SIZE];

	fpdef->read((byte *)s, MAX_FILENAME_SIZE);
	Common::strlcpy(_G(myDef)->art_base, s, MAX_FILENAME_SIZE);

	fpdef->read((byte *)s, MAX_FILENAME_SIZE);
	Common::strlcpy(_G(myDef)->picture_base, s, MAX_FILENAME_SIZE);

	_G(myDef)->num_hotspots = fpdef->readSint32LE();
	_G(myDef)->num_parallax = fpdef->readSint32LE();
	_G(myDef)->num_props = fpdef->readSint32LE();
	_G(myDef)->front_y = fpdef->readSint32LE();
	_G(myDef)->back_y = fpdef->readSint32LE();
	_G(myDef)->front_scale = fpdef->readSint32LE();
	_G(myDef)->back_scale = fpdef->readSint32LE();

	for (int32 i = 0; i < 16; i++) {
		_G(myDef)->depth_table[i] = fpdef->readSint16LE();
	}

	_G(myDef)->numRailNodes = fpdef->readSint32LE();

	for (int32 i = 0; i < _G(myDef)->numRailNodes; i++) {
		int32 x = fpdef->readSint32LE();
		int32 y = fpdef->readSint32LE();

		if (AddRailNode(x, y, nullptr, true) < 0)
			error_show(FL, "more than %d (defn. in intrrail.h) nodes", MAXRAILNODES);
	}

	_G(myDef)->hotspots = read_hotspots(fpdef, nullptr, _G(myDef)->num_hotspots);
	_G(myDef)->parallax = read_hotspots(fpdef, nullptr, _G(myDef)->num_parallax);
	_G(myDef)->props = read_hotspots(fpdef, nullptr, _G(myDef)->num_props);
}

namespace {

/**
 * Parser for the demo's text-based scene definition files
 */
class DemoDefParser {
private:
	Common::String _name;
	Common::String _text;
	uint _pos = 0;

	char peek() const {
		return _pos < _text.size() ? _text[_pos] : '\0';
	}

	void skipSpace() {
		while (peek() == ' ' || peek() == '\t' || peek() == '\r' || peek() == '\n')
			++_pos;
	}

	bool atEnd() {
		skipSpace();
		const byte c = (byte)peek();
		return c == 0 || c == 0x1a || c == 0xff;
	}

	bool accept(char c) {
		skipSpace();
		if (peek() != c)
			return false;
		++_pos;
		return true;
	}

	void expect(char c) {
		if (!accept(c))
			error_show(FL, "%s: expected '%c' at offset %u", _name.c_str(), c, _pos);
	}

	Common::String readIdent() {
		skipSpace();
		const uint start = _pos;
		while (Common::isAlnum(peek()) || peek() == '_')
			++_pos;
		return _text.substr(start, _pos - start);
	}

	int32 readInt() {
		skipSpace();
		const bool negative = accept('-');
		if (!Common::isDigit(peek()))
			error_show(FL, "%s: expected number at offset %u", _name.c_str(), _pos);

		int32 val = 0;
		while (Common::isDigit(peek()))
			val = val * 10 + (_text[_pos++] - '0');
		return negative ? -val : val;
	}

	Common::String readString() {
		expect('"');
		const uint start = _pos;
		while (peek() && peek() != '"')
			++_pos;

		const Common::String result = _text.substr(start, _pos - start);
		expect('"');
		return result;
	}

	HotSpotRec *readHotspot() {
		expect('{');
		const int32 x1 = readInt();
		expect(',');
		const int32 y1 = readInt();
		expect(',');
		const int32 x2 = readInt();
		expect(',');
		const int32 y2 = readInt();

		HotSpotRec *h = hotspot_new(x1, y1, x2, y2);
		h->vocabID = h->verbID = 0;
		h->hash = 0;

		while (accept(',')) {
			const Common::String key = readIdent();
			expect(':');

			if (key == "sprite")
				hotspot_new_sprite(h, readString().c_str());
			else if (key == "name")
				hotspot_newVocab(h, readString().c_str());
			else if (key == "verb")
				hotspot_newVerb(h, readString().c_str());
			else if (key == "prep")
				hotspot_newPrep(h, readString().c_str());
			else if (key == "feet_x")
				h->feet_x = readInt();
			else if (key == "feet_y")
				h->feet_y = readInt();
			else if (key == "syntax")
				h->syntax = readInt();
			else if (key == "facing")
				h->facing = readInt();
			else if (key == "cursor")
				h->cursor_number = readInt();
			else
				error_show(FL, "%s: unknown hotspot field '%s'", _name.c_str(), key.c_str());
		}

		expect('}');
		return h;
	}

	HotSpotRec *readHotspotList(int32 &count) {
		HotSpotRec *head = nullptr;

		expect('{');
		while (!accept('}')) {
			head = hotspot_add(head, readHotspot(), false);
			++count;
		}

		return head;
	}

	void readRails() {
		_G(myDef)->numRailNodes = 0;

		expect('{');
		while (!accept('}')) {
			expect('(');
			const int32 x = readInt();
			expect(',');
			const int32 y = readInt();
			expect(')');

			if (AddRailNode(x, y, nullptr, true) < 0)
				error_show(FL, "more than %d (defn. in intrrail.h) nodes", MAXRAILNODES);
			++_G(myDef)->numRailNodes;
		}
	}

	void readDepths() {
		expect('(');
		for (int i = 0; i < 16; ++i) {
			if (i > 0)
				expect(',');
			_G(myDef)->depth_table[i] = readInt();
		}
		expect(')');
	}

public:
	DemoDefParser(SysFile *file) : _name(file->filename) {
		const uint32 size = file->size();
		char *buf = new char[size + 1];
		const int32 bytesRead = file->read((byte *)buf, size);
		buf[bytesRead > 0 ? bytesRead : 0] = '\0';

		_text = buf;
		delete[] buf;
	}

	void parse() {
		SceneDef *def = _G(myDef);

		if (readIdent() != "scenefile")
			error_show(FL, "%s: not a scene file", _name.c_str());
		skipSpace();
		while (peek() && peek() != ' ' && peek() != '\r' && peek() != '\n')
			++_pos;

		while (!atEnd()) {
			const Common::String key = readIdent();
			if (key == "depths") {
				readDepths();
				continue;
			} else if (key == "rails") {
				readRails();
				continue;
			} else if (key == "hotspots") {
				def->hotspots = readHotspotList(def->num_hotspots);
				continue;
			} else if (key == "parallax") {
				def->parallax = readHotspotList(def->num_parallax);
				continue;
			} else if (key == "props") {
				def->props = readHotspotList(def->num_props);
				continue;
			}

			expect(':');
			if (key == "scene")
				readInt();
			else if (key == "artbase")
				Common::strlcpy(def->art_base, readString().c_str(), MAX_FILENAME_SIZE);
			else if (key == "frontscale")
				def->front_scale = readInt();
			else if (key == "backscale")
				def->back_scale = readInt();
			else if (key == "fronty")
				def->front_y = readInt();
			else if (key == "backy")
				def->back_y = readInt();
			else
				error_show(FL, "%s: unknown field '%s'", _name.c_str(), key.c_str());
		}
	}
};

} // End of anonymous namespace

int db_def_chk_read(int16 room_code, SceneDef *rdef) {
	_G(myDef) = rdef;

	const bool isDemo = g_engine->isDemo() == GStyle_Demo;
	_G(def_filename) = Common::String::format(isDemo ? "%03d.def" : "%03d.chk", room_code);
	SysFile fpdef(_G(def_filename));

	if (isDemo && IS_RIDDLE) {
		DemoDefParser parser(&fpdef);
		parser.parse();
	} else {
		load_def(&fpdef);
	}
	fpdef.close();

	return -1; // everything happy code
}

} // End of namespace M4

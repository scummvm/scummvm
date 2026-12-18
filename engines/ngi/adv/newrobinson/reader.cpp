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

#include "common/textconsole.h"

#include "ngi/adv/newrobinson/reader.h"

namespace NGI {

namespace Newrobinson {

// textBuf_readLine (419240)
int readLine(TextBuffer &text, Common::String &line, int maxLen) {
	const int size = text._data.size();

	for (;;) {
		Common::String out;

		if (text._pos >= size || !text._data[text._pos])
			return -1;

		for (;;) {
			if (text._pos >= size) {
				line = out;

				return out.size();
			}

			const char c = text._data[text._pos];

			if (c == 13)
				break;

			out += c;
			text._pos++;

			if (static_cast<int>(out.size()) >= maxLen) {
				line = out;

				return -1;
			}
		}

		line = out;
		text._pos += 2;

		if (!out.empty())
			return out.size();
	}
}

// script_readStatement (4193B0)
bool readStatement(TextBuffer &text, Common::String &keyword, int keywordMax, Common::String &args, int argsMax) {
	if (text._data.empty())
		return false;

	bool gotKeyword = false;
	Common::String values;
	Common::String name;
	Common::String line;

	while (readLine(text, line, kLineMax) != -1) {
		if (line.lastChar() == 10) {
			if (line.size() == 1)
				continue;

			line.deleteLastChar();
		}

		if (line[0] == 9 || line[0] == 32) {
			if (!gotKeyword)
				continue;

			if (static_cast<int>(line.size() + values.size()) > argsMax)
				return false;

			values += line;
		} else {
			if (gotKeyword) {
				text._pos -= 2 + line.size();
				break;
			}

			uint i = 0;

			for (; i < line.size() && line[i] != 9 && line[i] != 32; i++) {
				if (static_cast<int>(i) >= keywordMax)
					return false;

				name += line[i];
			}

			gotKeyword = true;

			while (i < line.size() && (line[i] == 9 || line[i] == 32))
				i++;

			if (i == line.size())
				break;

			if (static_cast<int>(line.size() - i + values.size()) > argsMax)
				return false;

			values = line.substr(i);
		}
	}

	if (!gotKeyword)
		return false;

	keyword = name;
	args = values;

	return true;
}

// args_count (419D20)
int argsCount(const Common::String &args) {
	bool quoted = false;
	int count = 0;
	bool comma = false;

	for (uint i = 0; i < args.size(); i++) {
		if (args[i] == '"')
			quoted = !quoted;

		if (quoted)
			continue;

		if (args[i] == ',') {
			comma = true;
		} else {
			if (comma) {
				comma = false;
				count++;
			}

			if (!count)
				count = 1;
		}
	}

	return count;
}

// args_countSections (419C30)
int argsCountSections(const Common::String &args) {
	bool quoted = false;
	int count = 0;
	bool semicolon = false;

	for (uint i = 0; i < args.size(); i++) {
		if (args[i] == '"') {
			quoted = !quoted;
		} else if (args[i] == ';' && !quoted) {
			semicolon = true;
			continue;
		}

		if (semicolon) {
			semicolon = false;
			count++;
		}

		if (!count)
			count = 1;
	}

	return count;
}

// args_section (419890)
bool argsSection(const Common::String &args, int index, Common::String &out, int maxLen) {
	bool quoted = false;
	bool semicolon = false;
	int section = -1;
	int written = 0;

	for (uint i = 0; i < args.size(); i++) {
		const char c = args[i];

		if (c == '"') {
			quoted = !quoted;
		} else if (c == ';' && !quoted) {
			semicolon = true;
			continue;
		}

		if (semicolon) {
			semicolon = false;
			section++;
		}

		if (section == -1)
			section = 0;

		if (section != index || ((c == 9 || c == 32) && !quoted)) {
			if (section > index)
				return true;
		} else {
			if (written > maxLen)
				return false;

			if (!written)
				out.clear();

			out += c;
			written++;
		}
	}

	return true;
}

// args_get (419AF0)
bool argsGet(const Common::String &args, int index, Common::String &out, int maxLen) {
	bool quoted = false;
	int field = 0;
	int written = 0;

	for (uint i = 0; i < args.size(); i++) {
		const char c = args[i];

		if (c == '"')
			quoted = !quoted;

		if (c != ',' || quoted) {
			if (field != index || ((c == 9 || c == 32) && !quoted)) {
				if (field > index)
					return true;
			} else {
				if (written > maxLen)
					return false;

				if (!written)
					out.clear();

				out += c;
				written++;
			}
		} else {
			field++;
		}
	}

	return true;
}

// args_getInt (419A00)
int argsGetInt(const Common::String &args, int index) {
	int field = 0;
	Common::String digits;

	for (uint i = 0; i < args.size(); i++) {
		const char c = args[i];

		if (c == ',') {
			field++;
		} else if (field != index || c == 9 || c == 32) {
			if (field > index)
				break;
		} else {
			digits += c;
		}
	}

	return atoi(digits.c_str());
}

void dropLast(Common::String &text) {
	if (!text.empty())
		text.deleteLastChar();
}

Common::String unquote(const Common::String &text) {
	if (text.size() < 2)
		return Common::String();

	return text.substr(1, text.size() - 2);
}

} // End of namespace Newrobinson

} // End of namespace NGI

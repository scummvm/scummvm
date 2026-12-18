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

#ifndef NGI_NEWROBINSON_READER_H
#define NGI_NEWROBINSON_READER_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace NGI {

namespace Newrobinson {

/** The text of a file read line by line: the position and the data (size of the file) */
struct TextBuffer {
	Common::Array<byte> _data;
	int _pos = 0;

	void reset(const Common::Array<byte> &data) {
		_data = data;
		_pos = 0;
	}
};

// The longest values of the original buffers, by the place that reads them
enum {
	kKeywordMax = 80,
	kLineMax = 640
};

/** textBuf_readLine (419240): the next line without CR LF, empty lines skipped; -1 at the end */
int readLine(TextBuffer &text, Common::String &line, int maxLen);

/** script_readStatement (4193B0): keyword and values; blank-led lines continue them */
bool readStatement(TextBuffer &text, Common::String &keyword, int keywordMax, Common::String &args, int argsMax);

/** args_count (419D20): the values that the commas separate, not inside quotes */
int argsCount(const Common::String &args);

/** args_countSections (419C30): the parts that the semicolons separate, not inside quotes */
int argsCountSections(const Common::String &args);

/** args_section (419890): a part without blanks outside quotes; false if longer than the buffer */
bool argsSection(const Common::String &args, int index, Common::String &out, int maxLen);

/** args_get (419AF0): a value without blanks outside the quotes (the quotes stay) */
bool argsGet(const Common::String &args, int index, Common::String &out, int maxLen);

/** args_getInt (419A00): a value without any blanks as a number */
int argsGetInt(const Common::String &args, int index);

/** The text without its last character (the original puts a NUL there) */
void dropLast(Common::String &text);

/** The text without its first and last character */
Common::String unquote(const Common::String &text);

} // End of namespace Newrobinson

} // End of namespace NGI

#endif

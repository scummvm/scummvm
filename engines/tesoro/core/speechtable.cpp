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
#include "common/config-manager.h"

#include "tesoro/core/archive.h"
#include "tesoro/core/namekey.h"
#include "tesoro/core/speechtable.h"
#include "tesoro/core/stdiotext.h"

namespace Tesoro {

static bool keyLess(uint64 a, uint64 b) {
	if (uint32(a) != uint32(b))
		return uint32(a) < uint32(b);
	return uint32(a >> 32) < uint32(b >> 32);
}

// The tables go from the largest key to the smallest.
static bool lineAbove(const SpeechTable::Line &a, const SpeechTable::Line &b) {
	return keyLess(b.key, a.key);
}

// Voice files whose names are misspelled in the original data.
static const char *const kVoiceAliases[][2] = {
	{ "OBJ009T09.WAV", "OBJ009T05.WAV" },
	{ "ICON27T005.WAV", "ICON27005.WAV" },
	{ "ICON27T015.WAV", "ICON27015.WAV" },
	{ "ICON41T013.WAV", "ICON41T03.WAV" }
};

static uint32 findVoice(const Archive &archive, const Common::String &file) {
	const uint32 offset = archive.findEntry(file.c_str());
	if (offset || !(ConfMan.hasKey("fix_original_bugs") && ConfMan.getBool("fix_original_bugs")))
		return offset;
	for (uint i = 0; i < ARRAYSIZE(kVoiceAliases); ++i) {
		if (file == kVoiceAliases[i][0])
			return archive.findEntry(kVoiceAliases[i][1]);
	}
	return 0;
}

static bool lineAboveKey(const SpeechTable::Line &line, uint64 key) {
	return keyLess(key, line.key);
}

void SpeechTable::load(const byte *text, uint32 size, const Archive &archive) {
	_lines.clear();

	// The first pass only counts the lines; it stops once it has read into the last eight bytes.
	StdioText in(text, size);
	Common::Array<char> idBuf(size + 1), lineBuf(size + 1);
	char *id = idBuf.begin();
	char *line = lineBuf.begin();
	id[0] = line[0] = '\0';
	uint32 count = 0;
	while (size >= 8 && in.consumed() <= size - 8) {
		in.scan(" %[^,]s", id);
		in.scan(", \"%[^\"]s", line);
		++count;
		in.get();
		in.get();
	}

	in.seek(0);
	for (uint32 i = 0; i < count; ++i) {
		Line l;
		in.scan(" %[^,]s", id);
		line[0] = '\0';
		in.scan(", \"%[^\"]s", line);
		l.key = nameKey64(id);
		l.text.resize(strlen(line) + 1);
		memcpy(l.text.begin(), line, l.text.size());
		char wav[96];
		snprintf(wav, sizeof(wav), "%s.WAV", id);
		// The speech table already gives the full file name.
		Common::String file(wav);
		file.toUppercase();
		l.wavOffset = findVoice(archive, file);
		_lines.push_back(l);
		in.get();
		in.get();
	}

	Common::sort(_lines.begin(), _lines.end(), lineAbove);
}

int SpeechTable::find(uint64 key) const {
	const Line *found = Common::lowerBound(_lines.begin(), _lines.end(), key, lineAboveKey);
	if (found == _lines.end() || found->key != key)
		return -1;
	return found - _lines.begin();
}

uint32 SpeechTables::find(const char *name) const {
	const uint64 key = nameKey64(name);
	for (uint t = 0; t < kCount; ++t) {
		const int i = _tables[t].find(key);
		if (i >= 0)
			return ((t << 24) | i) + 1;
	}
	return 0;
}

} // End of namespace Tesoro

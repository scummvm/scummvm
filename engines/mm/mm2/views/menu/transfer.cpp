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
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

static const byte kMenu2ImportedStatBonus[] = {
	253, 253, 253, 253, 254, 254, 255, 255, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 0
};

static const byte kMenu2ImportedClassHp[] = {
	7, 6, 5, 5, 4, 5
};

static const uint32 kMenu2ImportedBaseExperience[] = {
	0, 0, 1500, 3000, 6000, 12000, 24000, 48000
};

static const uint32 kMenu2ImportedAdvancedExperience[] = {
	0, 0, 2000, 4000, 8000, 16000, 32000, 64000
};

static const byte kMenu2ImportedCanCast[] = {
	0, 1, 1, 1, 1, 0
};

static const byte kMenu2ImportedDelayedCaster[] = {
	0, 1, 1, 0, 0, 0
};

static const byte kMenu2ImportedUseAdvancedExperience[] = {
	0, 1, 1, 0, 1, 0
};

static const byte kMenu2ImportedUseAdvancedSpells[] = {
	0, 0, 1, 0, 1, 0
};

static const byte kMenu2ImportedSpellStatSelector[] = {
	0, 2, 1, 2, 1, 0
};

static const byte kMenu2ImportedSpellBytes[2][4][6] = {
	{
		{ 0, 92, 220, 220, 220, 0 },
		{ 0, 0, 20, 148, 148, 0 },
		{ 0, 0, 0, 3, 83, 0 },
		{ 0, 0, 0, 0, 1, 0 }
	},
	{
		{ 0, 58, 58, 58, 58, 0 },
		{ 0, 0, 13, 141, 141, 0 },
		{ 0, 0, 0, 5, 133, 0 },
		{ 0, 0, 0, 0, 3, 100 }
	}
};

static void writeMenu2Dword(Common::Array<byte> &data, uint offset, uint32 value) {
	if (offset + 3 < data.size())
		WRITE_LE_UINT32(&data[offset], value);
}

static byte importMenu2Index(byte value, byte count) {
	if (value == 0)
		return 0;

	--value;
	return value < count ? value : 0;
}

static const char *const kTransferText[] = {
	"To transfer an entire roster of Might",
	"and Magic I characters, type the FULL",
	"pathname of the ROSTER.DTA file from",
	"M&M1 disk 2.",
	"",
	"  Examples: C:\\MM\\ROSTER.DTA",
	"            A:\\ROSTER.DTA"
};

bool MM2Engine::loadCharactersFromFile(const Common::Path &path) {
	Common::File file;
	if (!file.open(path))
		return false;

	Common::Array<byte> source;
	source.resize(0x8ee);
	Common::fill(source.begin(), source.end(), 0);
	file.read(source.data(), source.size());

	Common::Array<byte> occupied;
	occupied.resize(0x12);
	Common::fill(occupied.begin(), occupied.end(), 0);
	if (file.size() >= 0x900) {
		file.seek(0x8ee);
		file.read(occupied.data(), occupied.size());
	}

	_roster._data.resize(0x1860);
	Common::fill(_roster._data.begin(), _roster._data.begin() + 0xc30, 0);

	Common::File defaults;
	if (defaults.open("default.dat"))
		defaults.read(_roster._data.data(), MIN<uint32>(0x30c, defaults.size()));

	for (uint srcSlot = 0; srcSlot < occupied.size(); ++srcSlot) {
		if (!occupied[srcSlot])
			continue;

		const uint src = srcSlot * 0x7f;
		if (src + 0x7e >= source.size())
			break;

		const uint dstSlot = source[src + 0x7e];
		const uint dst = 0x30c + dstSlot * 0x82;
		if (dst + 0x81 >= _roster._data.size())
			continue;

		Common::fill(&_roster._data[dst], &_roster._data[dst + 0x82], 0);
		_roster._data[dst + 0x0b] = 1;

		byte previous = ' ';
		for (uint i = 0; i < 10; ++i) {
			byte ch = source[src + i];
			if (ch >= 'A' && ch <= 'Z')
				ch += 0x20;
			if (previous == ' ' && ch >= 'a' && ch <= 'z')
				ch -= 0x20;
			if (!ch)
				ch = ' ';
			previous = ch;
			_roster._data[dst + i] = ch;
		}

		byte sex = source[src + 0x10];
		_roster._data[dst + 0x0c] = sex && sex < 3 ? sex - 1 : 0;

		byte alignment = importMenu2Index(source[src + 0x11], 3);
		_roster._data[dst + 0x0d] = alignment;
		_roster._data[dst + 0x6a] = alignment;

		_roster._data[dst + 0x0e] = importMenu2Index(source[src + 0x13], 5);

		_roster._data[dst + 0x0f] = importMenu2Index(source[src + 0x14], 6);

		const byte might = MIN<byte>(source[src + 0x17], 0x14);
		const byte intellect = MIN<byte>(source[src + 0x15], 0x14);
		const byte personality = MIN<byte>(source[src + 0x19], 0x14);
		const byte speed = MIN<byte>(source[src + 0x1d], 0x14);
		const byte accuracy = MIN<byte>(source[src + 0x1f], 0x14);
		const byte luck = MIN<byte>(source[src + 0x21], 0x14);
		const byte endurance = MIN<byte>(source[src + 0x1b], 0x14);
		_roster._data[dst + 0x10] = _roster._data[dst + 0x6b] = might;
		_roster._data[dst + 0x11] = _roster._data[dst + 0x6c] = intellect;
		_roster._data[dst + 0x12] = _roster._data[dst + 0x6d] = personality;
		_roster._data[dst + 0x13] = _roster._data[dst + 0x6e] = speed;
		_roster._data[dst + 0x14] = _roster._data[dst + 0x6f] = accuracy;
		_roster._data[dst + 0x15] = _roster._data[dst + 0x70] = luck;
		_roster._data[dst + 0x27] = _roster._data[dst + 0x73] = endurance;

		static const int kSourceResistanceOffsets[8] = {
			0x58, 0x5a, 0x5c, 0x5e, -1, 0x66, 0x64, 0x60
		};
		for (uint i = 0; i < ARRAYSIZE(kSourceResistanceOffsets); ++i) {
			if (kSourceResistanceOffsets[i] >= 0)
				_roster._data[dst + 0x16 + i] =
					MIN<byte>(source[src + kSourceResistanceOffsets[i]], 0x1e);
		}
		if (_roster._data[dst + 0x0f] == 5)
			_roster._data[dst + 0x1e] = MIN<byte>(source[src + 0x6c], 0x1e);

		byte level = source[src + 0x23];
		if (!level)
			level = 1;
		if (level > 6)
			level = source[src + 0x7d] < 0x80 ? 6 : 7;
		_roster._data[dst + 0x20] = level;
		_roster._data[dst + 0x71] = level;
		if (_roster._data[dst + 0x0f] == 5)
			_roster._data[dst + 0x1e] += level - 1;

		_roster._data[dst + 0x21] = MIN<byte>(source[src + 0x25], 0x1e);
		_roster._data[dst + 0x22] = 0;
		_roster._data[dst + 0x25] = 0x28;
		_roster._data[dst + 0x26] = 0;
		writeMenu2Word(_roster._data, dst + 0x5c, 100);
		writeMenu2Word(_roster._data, dst + 0x66, 1000);
		writeMenu2Word(_roster._data, dst + 0x68, 0);
		if (_roster._data[dst + 0x24] > 7)
			_roster._data[dst + 0x1f] =
				kMenu2ImportedStatBonus[MIN<byte>(_roster._data[dst + 0x24], 21)];

		const byte importedClass = MIN<byte>(_roster._data[dst + 0x0f], 5);
		uint16 hp = 0;
		for (uint i = 0; i < level; ++i)
			hp += byte(kMenu2ImportedStatBonus[endurance] + kMenu2ImportedClassHp[importedClass]);
		writeMenu2Word(_roster._data, dst + 0x5e, hp);
		writeMenu2Word(_roster._data, dst + 0x60, hp);
		writeMenu2Word(_roster._data, dst + 0x74, hp);

		if (kMenu2ImportedCanCast[importedClass]) {
			const byte delay = kMenu2ImportedDelayedCaster[importedClass] ? 6 : 0;
			byte spellLevel = (level + 1) - delay;
			if (spellLevel > 0x7f)
				spellLevel = 0;
			spellLevel >>= 1;
			_roster._data[dst + 0x23] = spellLevel;
			_roster._data[dst + 0x72] = spellLevel;

			const byte selector = kMenu2ImportedSpellStatSelector[importedClass];
			if (selector && spellLevel) {
				const byte spellStat = MIN<byte>(
					_roster._data[dst + (selector == 2 ? 0x12 : 0x11)], 20);
				uint16 sp = 0;
				for (uint i = 0; i < level; ++i)
					sp += uint16(kMenu2ImportedStatBonus[spellStat]) + 3;
				writeMenu2Word(_roster._data, dst + 0x58, sp);
				writeMenu2Word(_roster._data, dst + 0x5a, sp);
			}

			if (spellLevel) {
				const byte tableIndex = kMenu2ImportedUseAdvancedSpells[importedClass] ? 1 : 0;
				const byte spellIndex = MIN<byte>(spellLevel, 5);
				for (uint i = 0; i < 4; ++i)
					_roster._data[dst + 0x51 + i] =
						kMenu2ImportedSpellBytes[tableIndex][i][spellIndex];
			}
		}

		const uint32 *experienceTable = kMenu2ImportedUseAdvancedExperience[importedClass] ?
			kMenu2ImportedAdvancedExperience : kMenu2ImportedBaseExperience;
		const uint32 experience = experienceTable[MIN<byte>(level, 7)];
		writeMenu2Dword(_roster._data, dst + 0x62, experience);
	}

	return true;
}

void MM2Engine::showCharacterTransfer(const Formats::ImageResource &xfer) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte frameColor = _renderMode == Common::kRenderCGA ? 2 : 4;
	const byte topColor = _renderMode == Common::kRenderCGA ? 1 : 11;
	const byte bottomColor = _renderMode == Common::kRenderCGA ? 2 : 2;
	static const byte imageOrder[] = { 0, 1, 0, 2 };

	g_engine->getScreen()->clear(0);
	drawFrame(frameColor);
	fillPixelRectInclusive(8, 8, 0x137, 0x4f, 0);
	clearMenu2Cells(1, 11, 38, 22);
	drawText(10, 0, "(Transfer Characters)", color, 0, false);

	for (uint i = 0; i < 7; ++i)
		drawText(2, 0x0c + i, kTransferText[i],
			color, false);
	drawCenteredTextOpaque(0x17, "('ESC' to go back)", color);

	for (uint page = 0; page < 2; ++page) {
		fillPixelRectInclusive(8, 8, 0x136, 0x36, topColor);
		fillPixelRectInclusive(8, 0x37, 0x136, 0x4f, bottomColor);
	}

	int x = 0x18;
	for (uint pass = 0; pass < 6 && !shouldQuit(); ++pass) {
		for (uint i = 0; i < ARRAYSIZE(imageOrder) && !shouldQuit(); ++i) {
			const Formats::ImageFrame *frame = xfer.find(imageOrder[i]);
			if (frame)
				drawImageFrame(*frame, x, 8);
			g_engine->updateScreen();
			fillPixelRectInclusive(8, 8, 0x136, 0x36, topColor);
			fillPixelRectInclusive(8, 0x37, 0x136, 0x4f, bottomColor);
			if (i == 1 || i == 3)
				x += 0x10;
			waitTimerTicks(0x96);
				if (shouldQuit())
					return;
		}
	}

	x -= 0x10;
	const byte blinkColor = color;
	for (uint i = 0; i < 4 && !shouldQuit(); ++i) {
		xorPixelRectInclusive(x, 8, x + 0x3f, 0x4f, blinkColor);
		g_engine->updateScreen();
		waitTimerTicks(0x1e);
			if (shouldQuit())
				return;
	}
	x -= 8;
	const Formats::ImageFrame *frame = xfer.find(3);
	if (frame)
		drawImageFrame(*frame, x, 8);
	for (uint i = 0; i < 6 && !shouldQuit(); ++i) {
		xorPixelRectInclusive(x, 8, x + 0x57, 0x4f, blinkColor);
		g_engine->updateScreen();
		waitTimerTicks(0x1e);
			if (shouldQuit())
				return;
	}

	for (;;) {
		clearMenu2Cells(1, 20, 38, 22);
		drawText(2, 20, "Path: ", color, true);
		g_engine->updateScreen();
		const Common::String typed = readMenuText(8, 20, 0x22);
		if (shouldQuit() || typed.empty())
			return;
		Common::String baseName = typed;
		for (uint i = 0; i < typed.size(); ++i)
			if (typed[i] == '\\' || typed[i] == '/' || typed[i] == ':')
				baseName = typed.substr(i + 1);
		const Common::Path path(baseName);
		Common::File test;
		const bool found = !baseName.empty() && test.open(path);
		test.close();
		clearMenu2Cells(1, 20, 38, 22);
		if (!found) {
			drawText(6, 20, "File not found... press ENTER", color, true);
			g_engine->updateScreen();
			while (waitMenuKey() != 13 && !shouldQuit()) {
			}
			if (shouldQuit())
				return;
			continue;
		}
		loadCharactersFromFile(path);
		drawText(9, 20, "Save new roster (y/n)? ", color, true);
		g_engine->updateScreen();
		int key = 0;
		while (key != 'Y' && key != 'N' && !shouldQuit())
			key = waitMenuKey();
		if (shouldQuit())
			return;
		if (key == 'Y') {
			_roster.resetParty();
			Common::fill(_roster._persistentState.begin() + kHirelingAvailabilityOffset,
				_roster._persistentState.begin() + kHirelingAvailabilityOffset + 24, 0);
			Common::fill(_roster._persistentState.begin() + kExploredMapOffset,
				_roster._persistentState.begin() + kExploredMapOffset + 0x780, 0);
			_roster._persistentState[kTownStateOffset] = 0;
			_roster.save(rosterSaveName());
		}
		_roster.load(rosterSaveName());
		if (key == 'Y')
			return;
	}
}

} // namespace MM2
} // namespace MM

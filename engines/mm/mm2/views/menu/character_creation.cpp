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

static const char *const kMenu2Sexes[] = {
	"Male", "Female"
};

static const char *const kMenu2StatLabels[] = {
	"A - Might.......=", "B - Intellect...=", "C - Personality.=",
	"D - Endurance...=", "E - Speed.......=", "F - Accuracy....=", "G - Luck........="
};

static const int8 kMenu2RaceStatAdjustments[5][7] = {
	{ 0, 0, 0, 0, 0, 0, 0 },
	{ -1, 1, 0, -1, 0, 1, 0 },
	{ 0, -1, 0, 1, -1, 0, 1 },
	{ 0, 0, 0, 0, -1, -1, 2 },
	{ 1, -1, -1, 1, 0, 0, -1 }
};

static const byte kMenu2RaceResistTables[8][5] = {
	{ 0, 0, 0, 35, 0 },
	{ 5, 0, 10, 0, 5 },
	{ 5, 0, 10, 0, 5 },
	{ 5, 0, 10, 0, 5 },
	{ 0, 0, 0, 0, 0 },
	{ 60, 30, 0, 0, 30 },
	{ 60, 5, 60, 0, 30 },
	{ 0, 0, 0, 0, 0 }
};

static const byte kMenu2ClassAc[] = {
	0, 0, 0, 0, 0, 30, 10, 0
};

static const uint16 kMenu2ClassHpBase[] = {
	9, 7, 7, 5, 3, 5, 5, 12
};

static const uint16 kMenu2EnduranceHpBonus[] = {
	5, 12, 0, 0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 7, 8, 8
};

static const uint16 kMenu2SpellStatBonus[] = {
	8, 8, 1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 7, 8, 8
};

static const byte kMenu2SpeedAcBonus[] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 4, 5
};

static const byte kMenu2LuckStartingBackpackItems[9][8] = {
	{ 2, 3, 3, 4, 4, 4, 5, 5 },
	{ 0xa1, 0xa1, 0xa1, 0x43, 0x43, 0x42, 0x43, 0xa1 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
	{ 2, 3, 2, 1, 1, 1, 4, 1 },
	{ 3, 4, 4, 3, 2, 2, 4, 3 },
	{ 6, 7, 6, 7, 4, 4, 6, 8 },
	{ 12, 10, 12, 9, 5, 5, 8, 9 },
	{ 15, 15, 15, 11, 10, 10, 13, 15 },
	{ 19, 18, 19, 14, 66, 16, 20, 66 }
};

static const uint16 kMenu2ThrowX[] = {
	0, 24, 40, 40, 40, 40, 280, 264, 216, 192, 184
};

static const byte kMenu2ThrowY[] = {
	0, 0, 0, 0, 0, 0, 41, 44, 41, 44, 42
};

void MM2Engine::checkClassEligibility(const byte stats[7], byte eligible[8]) const {
	eligible[0] = stats[0] >= 15;
	eligible[1] = stats[0] >= 13 && stats[2] >= 13 && stats[3] >= 13;
	eligible[2] = stats[1] >= 13 && stats[5] >= 13;
	eligible[3] = stats[2] >= 13;
	eligible[4] = stats[1] >= 13;
	eligible[5] = stats[6] >= 13;
	eligible[6] = stats[4] >= 13 && stats[5] >= 13;
	eligible[7] = stats[3] >= 15;
}

void MM2Engine::rollMenu2Attributes(byte stats[7], byte eligible[8]) {
	Formats::ResidentRandom rng(_residentSeed);
	Common::fill(stats, stats + 7, 0);

	for (uint pass = 0; pass < 3; ++pass) {
		for (uint stat = 0; stat < 7; ++stat) {
			uint16 value = 0;
			rng.range(10, 79, value);
			stats[stat] += (value & 0xff) / 10;
		}
	}
	_residentSeed = rng.seed();

	checkClassEligibility(stats, eligible);
}

void MM2Engine::drawMenu2CreateOptions() {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;

	if (_roster.findFreeSlot() < 0)
		drawText(9, 11, "*** Roster is Full ***", color, false);

	for (uint i = 0; i < 7; ++i)
		drawText(2, 12 + i, kMenu2StatLabels[i], color, false);
	for (uint i = 0; i < 8; ++i) {
		drawText(0x1b, 12 + i,
			Common::String::format("- %s", kMenu2Classes[i]), color, false);
	}
	drawText(2, 20, "Select Class  (1-8)", color, false);
	drawText(2, 21, "Exchange Stat (A-G)  (ENT) to Reroll", color, true);
}

void MM2Engine::drawRolledAttributes(const byte stats[7], const byte *eligible) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;

	for (uint i = 0; i < 7; ++i)
		drawText(20, 12 + i, Common::String::format("%2u", stats[i]), color, false);
	if (eligible) {
		for (uint i = 0; i < 8; ++i) {
			drawText(0x19, 12 + i, eligible[i] ?
				Common::String::format("%u", i + 1) : " ", color, false);
		}
	}

	g_engine->updateScreen();
}

void MM2Engine::drawDiceThrowAnimation(const Formats::ImageResource &throwResource) {
	const byte background = _renderMode == Common::kRenderCGA ? 1 : 14;
	const Common::Rect visibleRect(8, 8, 0x138, 0x4f);

	for (uint imageIndex = 0; imageIndex < 11 && !throwResource.empty() && !shouldQuit(); ++imageIndex) {
		const Formats::ImageFrame *frame = throwResource.find(imageIndex);
		if (!frame)
			continue;

		const bool leftSide = imageIndex < 5;
		fillPixelRectInclusive(leftSide ? 8 : 0xd8, 8, 0x137, 0x33, 0);
		fillPixelRectInclusive(leftSide ? 8 : 0xd8, 0x34, 0x137, 0x4e, background);

		const int x = kMenu2ThrowX[imageIndex] + 8;
		const int y = kMenu2ThrowY[imageIndex] + 8;
		drawSurfaceClipped(frame->_surface, x, y, visibleRect, &frame->_mask, true);
		g_engine->updateScreen();
		waitTimerTicks(0x4b);
	}
}

void MM2Engine::setupNewCharacter(byte classId, byte race, byte alignment,
		byte sex, const Common::String &name, const byte stats[7]) {
	const int slot = _roster.findFreeSlot();
	if (slot < 0)
		return;

	const uint dst = Roster::recordOffset(slot);
	if (dst + 0x81 >= _roster._data.size())
		return;

	Common::fill(&_roster._data[dst], &_roster._data[dst + 0x82], 0);
	for (uint i = 0; i < 10; ++i)
		_roster._data[dst + i] = i < name.size() ? name[i] : ' ';

	_roster._data[dst + 0x0b] = 1;
	_roster._data[dst + 0x0c] = sex;
	_roster._data[dst + 0x0d] = alignment;
	_roster._data[dst + 0x0e] = race;
	_roster._data[dst + 0x0f] = classId;
	_roster._data[dst + 0x6a] = alignment;

	_roster._data[dst + 0x10] = _roster._data[dst + 0x6b] = stats[0];
	_roster._data[dst + 0x11] = _roster._data[dst + 0x6c] = stats[1];
	_roster._data[dst + 0x12] = _roster._data[dst + 0x6d] = stats[2];
	_roster._data[dst + 0x27] = _roster._data[dst + 0x73] = stats[3];
	_roster._data[dst + 0x13] = _roster._data[dst + 0x6e] = stats[4];
	_roster._data[dst + 0x14] = _roster._data[dst + 0x6f] = stats[5];
	_roster._data[dst + 0x15] = _roster._data[dst + 0x70] = stats[6];

	for (uint i = 0; i < ARRAYSIZE(kMenu2RaceResistTables); ++i)
		_roster._data[dst + 0x16 + i] = kMenu2RaceResistTables[i][race];
	_roster._data[dst + 0x1e] = kMenu2ClassAc[classId];
	_roster._data[dst + 0x20] = 1;
	_roster._data[dst + 0x71] = 1;
	_roster._data[dst + 0x21] = 0x12;
	_roster._data[dst + 0x24] = kMenu2SpeedAcBonus[stats[4]];
	_roster._data[dst + 0x25] = 10;
	const uint luckBonus = kMenu2EnduranceHpBonus[stats[6]];
	_roster._data[dst + 0x3a] = luckBonus ? kMenu2LuckStartingBackpackItems[luckBonus][classId] : 1;

	const uint16 hp = kMenu2EnduranceHpBonus[stats[3]] + kMenu2ClassHpBase[classId];
	writeMenu2Word(_roster._data, dst + 0x5e, hp);
	writeMenu2Word(_roster._data, dst + 0x60, hp);
	writeMenu2Word(_roster._data, dst + 0x74, hp);

	if (classId == 3 || classId == 4) {
		_roster._data[dst + 0x23] = 1;
		_roster._data[dst + 0x72] = 1;
		const byte stat = classId == 3 ? stats[2] : stats[1];
		const uint16 sp = kMenu2SpellStatBonus[stat];
		writeMenu2Word(_roster._data, dst + 0x58, sp);
		writeMenu2Word(_roster._data, dst + 0x5a, sp);
		_roster._data[dst + 0x51] = classId == 3 ? 0x5c : 0x3a;
	}

	_roster.save(rosterSaveName());
}

void MM2Engine::showCharacterCreation() {
	Formats::ImageResource throwResource;
	throwResource.loadFile(getImageResourceName("throw"));

	byte stats[7];
	byte eligible[8];

	clearMenu2Cells(1, 0x0b, 0x26, 0x16);
	drawText(10, 0, "(Create New Characters)", _renderMode == Common::kRenderCGA ? 3 : 15, false);
	drawText(0x0b, 0x17, "('ESC' to go back)", _renderMode == Common::kRenderCGA ? 3 : 15, false);

	drawMenu2CreateOptions();
	drawDiceThrowAnimation(throwResource);
	rollMenu2Attributes(stats, eligible);
	drawRolledAttributes(stats, eligible);

	auto redrawCreateScreen = [&]() {
		clearMenu2Cells(2, 0x0c, 0x26, 0x15);
		drawMenu2CreateOptions();
		drawRolledAttributes(stats, eligible);
	};

	while (!shouldQuit()) {
		const int key = waitMenuKey();
		if (key == 27)
			return;
		if (key == ' ') {
			drawDiceThrowAnimation(throwResource);
			rollMenu2Attributes(stats, eligible);
			drawRolledAttributes(stats, eligible);
			continue;
		}
		if (key == 13) {
			rollMenu2Attributes(stats, eligible);
			drawRolledAttributes(stats, eligible);
			continue;
		}
		if (key >= 'A' && key <= 'G') {
			const uint stat = key - 'A';
			clearMenu2Cells(2, 0x14, 0x1d, 0x14);
			drawText(2, 21,
				Common::String::format("Exchange Stat (%c) with stat (A-G)?  ", key),
				_renderMode == Common::kRenderCGA ? 3 : 15, true);
			const int other = waitMenuKeyInRange('A', 'G');
			if (other >= 'A' && other <= 'G' && other != key)
				SWAP(stats[stat], stats[other - 'A']);
			checkClassEligibility(stats, eligible);
			drawMenu2CreateOptions();
			drawRolledAttributes(stats, eligible);
			continue;
		}
		if (key < '1' || key > '8' || _roster.findFreeSlot() < 0)
			continue;

		const byte classId = key - '1';
		if (!eligible[classId])
			continue;

		byte originalStats[7];
		Common::copy(stats, stats + 7, originalStats);
		clearMenu2Cells(0x18, 0x0c, 0x26, 0x14);
		clearMenu2Cells(2, 0x15, 0x26, 0x15);
		drawText(0x17, 0x0c, Common::String::format("Class= %s", kMenu2Classes[classId]),
			_renderMode == Common::kRenderCGA ? 3 : 15, false);

		for (uint i = 0; i < ARRAYSIZE(kMenu2Races); ++i)
			drawText(0x19, 0x0e + i,
				Common::String::format("%u) %s", i + 1, kMenu2Races[i]),
				_renderMode == Common::kRenderCGA ? 3 : 15, false);
		drawText(9, 20, "Race (1-5)   ", _renderMode == Common::kRenderCGA ? 3 : 15, true);
		int raceKey = waitMenuKeyInRange('1', '5');
		if (raceKey == 27) {
			redrawCreateScreen();
			continue;
		}
		const byte race = raceKey - '1';
		drawText(0x17, 0x0d, Common::String::format(" Race= %s", kMenu2Races[race]),
			_renderMode == Common::kRenderCGA ? 3 : 15, false);
		for (uint i = 0; i < 7; ++i)
			stats[i] += kMenu2RaceStatAdjustments[race][i];
		drawRolledAttributes(stats, nullptr);

		clearMenu2Cells(0x19, 0x0e, 0x26, 0x13);
		for (uint i = 0; i < ARRAYSIZE(kMenu2Alignments); ++i)
			drawText(0x19, 0x0f + i,
				Common::String::format("%u) %s", i + 1, kMenu2Alignments[i]),
				_renderMode == Common::kRenderCGA ? 3 : 15, false);
		drawText(9, 20, "Alignment (1-3)", _renderMode == Common::kRenderCGA ? 3 : 15, true);
		int alignKey = waitMenuKeyInRange('1', '3');
		if (alignKey == 27) {
			Common::copy(originalStats, originalStats + 7, stats);
			redrawCreateScreen();
			continue;
		}
		const byte alignment = alignKey - '1';
		drawText(0x17, 0x0e, Common::String::format("Align= %s", kMenu2Alignments[alignment]),
			_renderMode == Common::kRenderCGA ? 3 : 15, false);

		clearMenu2Cells(0x19, 0x0f, 0x26, 0x11);
		for (uint i = 0; i < ARRAYSIZE(kMenu2Sexes); ++i)
			drawText(0x19, 0x10 + i,
				Common::String::format("%u) %s", i + 1, kMenu2Sexes[i]),
				_renderMode == Common::kRenderCGA ? 3 : 15, false);
		drawText(9, 20, "Sex (1-2)      ", _renderMode == Common::kRenderCGA ? 3 : 15, true);
		int sexKey = waitMenuKeyInRange('1', '2');
		if (sexKey == 27) {
			Common::copy(originalStats, originalStats + 7, stats);
			redrawCreateScreen();
			continue;
		}
		const byte sex = sexKey - '1';
		drawText(0x17, 0x0f, Common::String::format("  Sex= %s", kMenu2Sexes[sex]),
			_renderMode == Common::kRenderCGA ? 3 : 15, false);

		clearMenu2Cells(0x19, 0x10, 0x26, 0x11);
		clearMenu2Cells(2, 0x14, 0x15, 0x14);
		const byte promptColor = _renderMode == Common::kRenderCGA ? 3 : 15;
		drawPlayWrappedText("Type Name of Character and", 0, 0, 39, 23, 1, 20, 2, promptColor, 0);
		drawPlayWrappedText("Press 'Return' to Save", 0, 0, 39, 23, 0, 21, 2, promptColor, 0);
		drawText(0x17, 0x11, "Name:", _renderMode == Common::kRenderCGA ? 3 : 15, true);
		const Common::String name = readMenuText(0x1c, 0x11, 10);
		if (!name.empty()) {
			setupNewCharacter(classId, race, alignment, sex, name, stats);
			drawDiceThrowAnimation(throwResource);
			rollMenu2Attributes(stats, eligible);
			redrawCreateScreen();
		} else {
			Common::copy(originalStats, originalStats + 7, stats);
			redrawCreateScreen();
		}
	}
}

} // namespace MM2
} // namespace MM

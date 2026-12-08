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

#include "mm/mm2/views/play/script_services.h"
#include "common/endian.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/locations/detox.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Detox::visit(ScriptServices &services) {
	Focus focus(*this);
	byte *resident = services.engine.playResidentState().data();
	auto readRange = [&](byte column, byte row, byte first, byte last, byte &key) {
		uint16 word;
		if (!services.readAnimatedKeyRange(column, row, first, last, word)) return false;
		key = byte(word);
		return true;
	};
	auto waitFrame = [&]() {
		uint16 key;
		do { if (!services.animateInput(key)) return false; } while (!key);
		return true;
	};
	if (resident[0x392]) {
		resident[0x430] |= 1;
		const uint16 prompt = READ_LE_UINT16(resident + 0x4100);
		resident[uint16(prompt + 30)] = byte(resident[0x426] + '0');
		services.drawTrainingEscape();
		services.drawCenteredMessage(reinterpret_cast<const char *>(resident + prompt));
		byte key;
		if (!readRange(services.centeredWindow.column, services.centeredWindow.row, '1', resident[uint16(prompt + 30)], key)) return false;
		if (key != 0x1b) {
			services.trainingColumn = services.centeredWindow.column; services.trainingRow = services.centeredWindow.row;
			services.writeTrainingCharacter(key);
			const uint16 member = key - '1';
			if (member >= 8) return false;
			const uint16 slot = READ_LE_UINT16(resident + 0x416 + member * 2);
			if (slot >= 48) return false;
			const uint16 record = uint16(0x7e20 + slot * 0x82);
			resident[0x430] |= 2; services.clearTrainingRegion(0);
			static const uint16 labels[] = {0x4150, 0x415f, 0x416e, 0x417d, 0x418c, 0x419b, 0x41aa, 0x41b9};
			static const byte fields[] = {0x16, 0x1a, 0x17, 0x1b, 0x18, 0x1c, 0x19, 0x1d};
			for (uint16 i = 0; i < 8; ++i) {
				services.setTrainingCursor(i & 1 ? 22 : 2, byte(19 + i / 2));
				services.writeTrainingString(labels[i]); services.writeTrainingNumber(resident[record + fields[i]]);
			}
			g_engine->updateScreen();
			if (!waitFrame()) return false;
		}
		services.drawPlayStatusSeparator();
	} else {
		resident[0x430] |= 2; services.clearTrainingRegion(0);
		for (uint16 i = 0; i < 4; ++i) {
			services.setTrainingCursor(1, byte(i + 19)); services.writeTrainingString(READ_LE_UINT16(resident + 0x40f8 + i * 2));
		}
		g_engine->updateScreen();
		uint16 key;
		do {
			if (!services.animateInput(key)) return false;
			if (resident[uint16(0x482b + key)] & 2) key -= 0x20;
		} while (key != 'Y' && key != 'N');
		if (key == 'Y') {
			const uint16 prompt = READ_LE_UINT16(resident + 0x40f6);
			resident[uint16(prompt + 24)] = byte(resident[0x426] + '0');
			services.clearTrainingRegion(0); services.setTrainingCursor(6, 20); services.writeTrainingString(prompt); g_engine->updateScreen();
			byte selected;
			if (!readRange(services.trainingColumn, services.trainingRow, '1', resident[uint16(prompt + 24)], selected)) return false;
			if (selected != 0x1b) {
				const uint16 index = selected - '1';
				if (index >= 8) return false;
				const int16 slot = int16(READ_LE_UINT16(resident + 0x416 + index * 2));
				if (slot < 0 || slot >= 48) return false;
				const uint16 record = uint16(0x7e20 + slot * 0x82);
				services.clearTrainingCells(1, 20, 38, 20); services.setTrainingCursor(4, 20);
				if (slot < 24 && READ_LE_UINT32(resident + record + 0x66) < 100) services.writeTrainingString(0x41c8);
				else {
					const byte skills = resident[record + 0x50];
					if (!Data::removeBrainSkill(resident, services.engine.playResidentState().size(), record, skills & 15) ||
							!Data::removeBrainSkill(resident, services.engine.playResidentState().size(), record, skills >> 4)) return false;
					services.writeTrainingString(0x41e7); resident[record + 0x50] = 0;
				}
				g_engine->updateScreen(); if (!waitFrame()) return false;
			}
		}
	}
	services.finishTrainingRegions();
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM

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

#include "common/endian.h"
#include "common/system.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/full_map.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

bool FullMap::open() {
	MM2Engine &engine = *g_engine;
	ScriptServices &service = scripts();
	MapView &map = engine.mapView();
	const byte *resident = engine.playResidentState().data();
	const byte xPosition = resident[Data::kPlayX], yPosition = resident[Data::kPlayY];
	if (xPosition >= 16 || yPosition >= 16)
		return false;
	switch (resident[Data::kPlayFacing]) {
	case 'N':
		_facing = 0x20;
		break;
	case 'S':
		_facing = 0x21;
		break;
	case 'E':
		_facing = 0x22;
		break;
	case 'W':
		_facing = 0x23;
		break;
	default:
		return false;
	}
	addView();
	if (!resident[Data::kCastingSpell])
		g_engine->getScreen()->selectPage(1);
	service.clearScreenRegion(4);
	engine.getScreen()->drawCharacterFrame(resident[Data::kFrameColor]);
	engine.getScreen()->drawText(0x11, 0, Common::String::format("(%u,%u)", xPosition, yPosition), resident[Data::kNormalTextColor], false);
	service.drawEscapePrompt();
	byte images[256];
	for (uint16 y = 0; y < 16; ++y) {
		const uint16 visited = READ_LE_UINT16(resident + (uint16)(Data::kVisitedMapTiles + resident[Data::kCurrentMapId] * 0x20 + y * 2));
		for (uint16 x = 0; x < 16; ++x) {
			const uint16 mask = READ_LE_UINT16(resident + Data::kVisitedColumnMasks + x * 2);
			byte image = 0xff;
			if (visited & mask) {
				const byte tile = resident[Data::kMapWalls + x + y * 16];
				if (resident[Data::kOutdoors])
					image = tile & 0x1f;
				else {
					image = resident[Data::kAutomapTileImages + (tile >> 2)];
					if (resident[Data::kCurrentMapId] == 0x29)
						image = 8;
					else if (resident[Data::kCurrentMapId] == 0x2a || resident[Data::kCurrentMapId] == 0x2b)
						image = 4;
					else if (resident[Data::kCurrentMapId] == 0x2c)
						image = 5;
				}
			}
			images[y * 16 + x] = image;
		}
	}
	int top = 0xac;
	for (int y = 0; y < 16; ++y, top -= 11) {
		int left = 0x110;
		for (int x = 15; x >= 0; --x, left -= 16) {
			const uint index = y * 16 + x;
			if (images[index] == 0xff)
				continue;
			map.drawAutomapTile(images[index], left, top);
			const byte feature = resident[Data::kMapWalls + index] & 3;
			if (feature && !resident[Data::kOutdoors])
				map.drawAutomapTile(resident[Data::kAutomapFeatureImages + feature - 1], left - 16, top);
		}
	}
	_tile = images[yPosition * 16 + xPosition];
	if (!resident[Data::kCastingSpell]) {
		engine.getScreen()->swapPages(0, 1);
		g_engine->getScreen()->selectPage(0);
	}
	_left = xPosition * 16 + 0x20;
	_top = 0xac - yPosition * 11;
	_showFacing = false;
	drawPosition();
	_nextPoll = g_system->getMillis() + timerTicksToMillis(0xfa);
	return true;
}

void FullMap::drawPosition() {
	MapView &map = g_engine->mapView();
	if (_showFacing || _tile != 0xff)
		map.drawAutomapTile(_showFacing ? _facing : _tile, _left, _top);
	else
		g_engine->getScreen()->fillPixelRectInclusive(_left, _top, _left + 15, _top + 10, 0);
	_showFacing = !_showFacing;
	g_engine->updateScreen();
}

bool FullMap::tick() {
	const uint32 now = g_system->getMillis();
	if ((int32)(now - _nextPoll) < 0)
		return true;

	if (pollKey() == 0x1b) {
		if (!g_engine->playResidentState()[Data::kCastingSpell]) {
			g_engine->getScreen()->selectPage(1);
			g_engine->getScreen()->copyPage(1, 0);
			g_engine->updateScreen();
		}
		returnToPlay();
	} else {
		drawPosition();
		const uint32 delay = timerTicksToMillis(0xfa);
		_nextPoll += delay;
		if ((int32)(now - _nextPoll) >= 0)
			_nextPoll = now + delay;
	}
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM

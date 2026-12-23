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

#ifndef MM_MM2_DATA_PLAY_STATE_H
#define MM_MM2_DATA_PLAY_STATE_H

#include "common/array.h"

namespace MM {
namespace MM2 {

namespace Maps {

class MapData;

} // namespace Maps

class Roster;

struct PlayState {
	Common::Array<byte> resident;
	Common::Array<byte> encounterMonsters;
	byte mapId = 0;
	byte x = 0;
	byte y = 0;
	byte facing = 'N';
	byte mapType = 0;
	const byte *mapAttributes = nullptr;
	byte visualLayer[256] = {};
	byte collisionLayer[256] = {};
	byte adjacentLayers[4][256] = {};
	byte lookahead[3][4] = {};
	byte visibleSprites[20] = {};
	byte eventTile = 0;
	byte animationFrame = 1;

	bool loadMapLayers(Maps::MapData &mapData);

	bool prepareInnReturn(byte previousMode);

	void refreshViewState();

	bool restoreInnParty(Roster &roster);

	void setTownEntry(uint town);
};

} // namespace MM2
} // namespace MM

#endif

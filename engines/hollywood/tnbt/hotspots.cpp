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

#include "graphics/hotspot_renderer.h"
#include "hollywood/hotspots.h"
#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

void NextBigThingEngine::getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) {
	if (_busy || _inventory || _summary || !_room.id)
		return;
	for (byte i = 1; i < RoomInfo::kHotspotCount; ++i) {
		const Common::Point position = _room.hotspots[i].markerPoint - _camera;
		if (!_screen.getBounds().contains(position) || !_map.contains(RoomMap::kHotspot, i))
			continue;
		const Common::U32String name = hotspotName(i);
		if (!name.empty())
			hotspots.push_back(Graphics::HotspotInfo(position, name));
	}
}

Graphics::HotspotRenderer *NextBigThingEngine::createHotspotRenderer() {
	return createHollywoodHotspotRenderer();
}

void NextBigThingEngine::showAllHotspots() {
	// The close-up of the flowers does not count for the bar of the menu.
	if (_state.room != kFlowerpot &&
			Common::find(_state.helpedRooms.begin(), _state.helpedRooms.end(), _state.room) == _state.helpedRooms.end())
		_state.helpedRooms.push_back(_state.room);
	// The room turns to sepia, without the player. Every hotspot has its cursor, and the one under the mouse moves.
	Graphics::ManagedSurface room;
	_playerHidden = true;
	drawRoom();
	_playerHidden = false;
	turnToSepia();
	room.copyFrom(_screen);

	_pointing = true;
	byte selected = 0;
	uint32 start = _time;
	while (running() && !poll(false)) {
		const byte spot = _map.at(RoomMap::kHotspot, _mouse + _camera);
		if (selected != spot) {
			selected = spot;
			start = _time;
		}
		_closeup.copyFrom(room);
		for (byte i = 1; i < RoomInfo::kHotspotCount; ++i) {
			if (!_map.contains(RoomMap::kHotspot, i))
				continue;
			const uint frame = i == selected ? (_time - start) / kFrameTime : 0;
			const Common::Point center = _room.hotspots[i].markerPoint - _camera;
			_closeup.transBlitFrom(_cursors, cursorRect(hotspotTile(i, defaultVerb(i), frame + 1)),
				center - Common::Point(kCursorSize / 2, kCursorSize / 2));
		}
		tick();
	}
	_pointing = false;
	_closeup.free();
}

} // End of namespace NextBigThing
} // End of namespace Hollywood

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

#include "common/events.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

static Common::Rect markerSource(const Graphics::ManagedSurface &sheet, uint tile) {
	const int column = tile % (sheet.w / 64), row = tile / (sheet.w / 64);
	Common::Rect src(64, 64);
	src.moveTo(column * 64, row * 64);
	return src;
}

static void drawMarker(Graphics::ManagedSurface &screen, const Graphics::ManagedSurface &sheet,
		Common::Point center, uint tile, bool highlighted) {
	Common::Rect src = markerSource(sheet, tile);
	Common::Rect dst(64, 64);
	dst.moveTo(center.x - 32, center.y - 32);
	if (!screen.clip(src, dst, sheet.w, sheet.h))
		return;

	// Unselected icons have half-intensity RGB but retain their original alpha.
	for (int y = 0; y < dst.height(); ++y) {
		uint16 *out = (uint16 *)screen.getBasePtr(dst.left, dst.top + y);
		for (int x = 0; x < dst.width(); ++x) {
			byte a, r, g, b;
			sheet.format.colorToARGB(sheet.getPixel(src.left + x, src.top + y), a, r, g, b);
			if (!a)
				continue;
			const uint16 color = highlighted ? screen.format.RGBToColor(r, g, b) : screen.format.RGBToColor(r / 2, g / 2, b / 2);
			out[x] = blendRunaway565(color, out[x], a);
		}
	}
}

void RunawayEngine::showHotspotMarkers() {
	if (_inventory || _busy || _mask.empty() || _state.room == kEnd)
		return;

	// Hide the toolbar before finding the room's click regions. F2 also
	// draws arrows for exits without a label in the ScummVM overlay.
	_toolbarTime = 0;
	const Common::Array<HotspotPosition> hotspots = findHotspots(_screen.getBounds());
	if (hotspots.empty())
		return;

	const auto markerTile = [&](const HotspotPosition &spot, uint frame) {
		return actionCursorTile(spot.id, defaultVerb(spot.id), frame + 1, &spot.position);
	};
	const auto markerAt = [&](Common::Point pos) -> const HotspotPosition * {
		if (pos.y == 0 || !_screen.getBounds().contains(pos))
			return nullptr;
		const HotspotPosition *nearest = nullptr;
		for (const HotspotPosition &spot : hotspots) {
			const Common::Point offset = pos - spot.position + Common::Point(32, 32);
			if (!Common::Rect(64, 64).contains(offset))
				continue;

			// Use the resting icon so animation cannot move the hit area.
			// Where icons overlap, each remains selectable at its center.
			const Common::Rect src = markerSource(_cursors, markerTile(spot, 0));
			byte a, r, g, b;
			_cursors.format.colorToARGB(_cursors.getPixel(src.left + offset.x, src.top + offset.y), a, r, g, b);
			if (a && (!nearest || pos.sqrDist(spot.position) < pos.sqrDist(nearest->position)))
				nearest = &spot;
		}
		return nearest;
	};

	// The overlay suspends the scene clock, including Quickle's distraction.
	_ambientVoice.pause(true);
	drawRoom();
	_busy = true;
	_scrollLeft = _scrollRight = false;
	Graphics::ManagedSurface background(kWidth, kHeight, _screen.format);
	for (int y = 0; y < kHeight; ++y) {
		const uint16 *in = (const uint16 *)_screen.getBasePtr(0, y);
		uint16 *out = (uint16 *)background.getBasePtr(0, y);
		for (int x = 0; x < kWidth; ++x) {
			byte r, g, b;
			_screen.format.colorToRGB(in[x], r, g, b);
			const byte gray = (r + g + b) / 3;
			out[x] = _screen.format.RGBToColor(gray, gray, gray);
		}
	}

	CursorMan.showMouse(true);
	const HotspotPosition *hover = nullptr;
	const HotspotPosition *selected = nullptr;
	uint lastTile = 0;
	uint32 start = _system->getMillis();
	bool redraw = true, atExit = false;
	while (running()) {
		bool close = false;
		Common::Event event;
		while (!close && _eventMan->pollEvent(event)) {
			if (event.type == Common::EVENT_SCREEN_CHANGED)
				redraw = true;
			else if (event.type == Common::EVENT_MOUSEMOVE)
				_mouse = event.mouse;
			else if (event.type == Common::EVENT_LBUTTONDOWN) {
				_mouse = event.mouse;
				selected = markerAt(_mouse);
				close = selected || _mouse.y == 0;
			} else if (event.type == Common::EVENT_RBUTTONDOWN ||
					(event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START &&
					 (event.customType == kCancelAction || event.customType == kToggleHotspots))) {
				close = true;
			}
		}
		if (close || !running())
			break;

		const uint32 now = _system->getMillis();
		const HotspotPosition *underMouse = markerAt(_mouse);
		if (underMouse != hover || atExit != (_mouse.y == 0)) {
			hover = underMouse;
			atExit = _mouse.y == 0;
			start = now;
			redraw = true;
		}
		const uint frame = (now - start) / kFrameTime;
		setCursorTile(atExit ? actionCursorTile(0, kGo, frame + 1) : crossCursorTile(frame));
		const uint tile = hover ? markerTile(*hover, frame) : 0;
		if (redraw || tile != lastTile) {
			_screen.blitFrom(background);
			for (const HotspotPosition &spot : hotspots) {
				if (&spot != hover)
					drawMarker(_screen, _cursors, spot.position, markerTile(spot, 0), false);
			}
			if (hover)
				drawMarker(_screen, _cursors, hover->position, tile, true);
			present(_screen);
			redraw = false;
			lastTile = tile;
		} else {
			_system->updateScreen();
		}
		_system->delayMillis(10);
	}
	_ambientVoice.pause(false);
	_time = _cursorStart = _system->getMillis();
	if (selected && running()) {
		stopFightDialogue();
		doAction(selected->id, defaultVerb(selected->id), selected->position);
	}
	_busy = false;
	_spot = 0;
}

} // End of namespace Runaway3
} // End of namespace Hollywood

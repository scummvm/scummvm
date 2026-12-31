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

#ifndef MM_MM2_VIEWS_FULL_MAP_H
#define MM_MM2_VIEWS_FULL_MAP_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Displays the expanded map until the player returns to exploration.
 */
class FullMap : public CommandDialog {
public:
	/**
	 * Register the full-screen automap.
	 */
	FullMap() : CommandDialog("FullMap") {}

	/**
	 * Draw explored cells and start the position indicator. Reject invalid party coordinates or facing.
	 */
	bool open();

	/**
	 * Blink the indicator until Escape, leaving screen restoration to the caster during a spell.
	 */
	bool tick() override;

private:
	int _left = 0;            ///< Left edge of the party's map tile in pixels.
	int _top = 0;             ///< Top edge of the party's map tile in pixels.
	byte _tile = 0;           ///< Image beneath the party marker, or 0xff for a blank cell.
	byte _facing = 0;         ///< Direction marker image, 0x20 through 0x23.
	bool _showFacing = false; ///< Draw the direction marker instead of the underlying tile.
	uint32 _nextPoll = 0;     ///< Next marker blink deadline in milliseconds.

	/**
	 * Alternate the facing marker with the underlying tile or blank unexplored cell.
	 */
	void drawPosition();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

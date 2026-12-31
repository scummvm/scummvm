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

#ifndef MM_MM2_VIEWS_GAME_OPTIONS_H
#define MM_MM2_VIEWS_GAME_OPTIONS_H

#include "common/array.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * In-game controls shared by exploration and combat.
 */
class GameOptions : public CommandDialog {
public:
	/**
	 * Register the in-game settings overlay.
	 */
	GameOptions() : CommandDialog("GameOptions") {}

	/**
	 * Draw the option labels and highlight the current choices.
	 */
	void draw() override;

	/**
	 * Save the covered screen area before displaying the settings.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Apply option keys as they arrive and restore the covered area on Escape.
	 */
	bool tick() override;

private:
	Common::Array<byte> _background; ///< Screen pixels covered by the controls until dismissal.

	/**
	 * Redraw the values for one numbered option and report drawing success.
	 */
	bool drawSetting(byte key);

	/**
	 * Write wrapped text at the given cell, swapping the foreground and background for a
	 * highlight. Return drawing success.
	 */
	bool writeOption(const char *text, byte column, byte row, bool highlight = false);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

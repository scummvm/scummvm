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

#ifndef MM_MM2_VIEWS_QUIT_PROMPT_H
#define MM_MM2_VIEWS_QUIT_PROMPT_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Confirm quitting without checking the party into an inn.
 */
class QuitPrompt : public CommandDialog {
public:
	uint32 keymaps() const override { return KBMODE_CONFIRM; }

	/**
	 * Register the confirmation shown by the in-game quit command.
	 */
	QuitPrompt() : CommandDialog("QuitPrompt") {}

	/**
	 * Draw the quit question in the play message area.
	 */
	void draw() override;

	/**
	 * Start cursor polling immediately on focus.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Ignore unrelated keys, quit on Y and return to play on N or Escape.
	 */
	bool tick() override;

private:
	uint32 _nextPoll = 0; ///< Next prompt cursor poll in system milliseconds.
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

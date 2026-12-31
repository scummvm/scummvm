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

#ifndef MM_MM2_VIEWS_INTRO_H
#define MM_MM2_VIEWS_INTRO_H

#include "common/keyboard.h"
#include "graphics/views/view.h"
#include "mm/mm2/gfx/images.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Advances the opening sequence before the title menu takes focus.
 */
class Intro : public Graphics::Views::UIElement {
public:
	/**
	 * Register the logo and title sequence.
	 */
	Intro() : Graphics::Views::UIElement("Intro") {}

	/**
	 * Rebuild the logo or the title up to the current animation step.
	 */
	void draw() override;

	/**
	 * Remember the first skip action, deferring its consumption until the logo delay expires.
	 */
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	/**
	 * Load the opening artwork, reset skip input and start the logo timer.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Save the first raw skip key for consumption in the title or at the end of the logo delay.
	 */
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

	/**
	 * Advance the timed title layers and music, honoring a skip once the logo delay has elapsed.
	 */
	bool tick() override;

private:
	/**
	 * Progress from the logo through the title reveal to the menu handoff.
	 */
	enum Phase {
		kLogo,  ///< Present the opening logo.
		kTitle, ///< Reveal the title artwork in sequence.
		kDone   ///< Hand control to the title menu.
	};
	Gfx::ImageResource _logo;   ///< Opening logo images.
	Gfx::ImageResource _master; ///< Title artwork used by the reveal sequence.
	bool _hasMaster = false;    ///< The title artwork loaded successfully.
	Phase _phase = kLogo;       ///< Current stage of the opening presentation.
	bool _skip = false;         ///< A key or mapped action requested an early exit.
	Common::KeyState _skipKey;  ///< Raw key that interrupted the introduction.
	int _skipAction = -1;       ///< Mapped action that interrupted the introduction, or -1 for a raw key.
	uint _step = 0;             ///< Position in the title drawing order.
	uint32 _deadline = 0;       ///< Next presentation deadline in milliseconds.

	/**
	 * Paint the artwork for one step of the title sequence.
	 */
	void drawTitleStep(uint step, bool updateScreen);

	/**
	 * Stop title playback and replace the intro with the main menu.
	 */
	void finish();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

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

#ifndef MM_MM2_VIEWS_MAIN_MENU_H
#define MM_MM2_VIEWS_MAIN_MENU_H

#include "common/array.h"
#include "graphics/views/view.h"
#include "mm/mm2/gfx/images.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Routes title screen choices to the character menu and information screens.
 */
class MainMenu : public Graphics::Views::UIElement {
public:
	/**
	 * Register the globe menu shown after the intro.
	 */
	MainMenu() : Graphics::Views::UIElement("MainMenu") {}

	/**
	 * Draw the menu text and both globes at the current frame.
	 */
	void draw() override;

	/**
	 * Dispatch menu actions to the information screens, character menu or engine quit request.
	 */
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	/**
	 * Select menu bindings and start the globe sequence or resume it after a child closes.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Account for unmapped keys without selecting an option.
	 */
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

	/**
	 * Advance the twelve-frame globe cycle when its deadline expires.
	 */
	bool tick() override;

private:
	Gfx::ImageResource _globe; ///< Frames of the rotating title globe.
	bool _hasGlobe = false;    ///< Globe graphics are available for drawing.
	uint _globeFrame = 0;      ///< Current frame of the rotating globe.
	uint32 _deadline = 0;      ///< Next globe animation deadline in milliseconds.
	bool _returning = false;   ///< Focus returned from a child screen rather than initial startup.

	/**
	 * Draw the same animation frame on both sides when the artwork is available.
	 */
	void drawGlobe();

	/**
	 * Push the named view and remember to resume the globes on return.
	 */
	void openChild(const char *name);
};

/**
 * Information screen opened from the title menu.
 */
class AboutBookTwo : public Graphics::Views::UIElement {
public:
	/**
	 * Register the Book Two credits screen.
	 */
	AboutBookTwo() : Graphics::Views::UIElement("AboutBookTwo") {}

	/**
	 * Paint the credits in the current display palette.
	 */
	void draw() override;

	/**
	 * Mix the clock into the random seed and return to the menu on Escape.
	 */
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	/**
	 * Consume unmapped keys without closing the credits.
	 */
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
};

/**
 * Handles the disk copy option from the original title menu.
 */
class CopyDisk : public Graphics::Views::UIElement {
public:
	/**
	 * Register the disk-copy instructions screen.
	 */
	CopyDisk() : Graphics::Views::UIElement("CopyDisk") {}

	/**
	 * Paint the disk screen for the current stage of the animation.
	 */
	void draw() override;

	/**
	 * Queue actions while the disk moves and handle them immediately afterwards.
	 */
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	/**
	 * Reload the disk image, discard old input and schedule the first step.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	/**
	 * Retain raw keys in order with actions until the animation ends.
	 */
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

	/**
	 * Move the disk one step when due, then show instructions and process deferred input at the end.
	 */
	bool tick() override;

private:
	Gfx::ImageResource _disk;          ///< Image drawn across the copy screen.
	uint _x = 0;                       ///< Next horizontal drawing position in pixels.
	uint32 _deadline = 0;              ///< Time in milliseconds for the next drawing step.
	Common::Array<int> _queuedActions; ///< Input deferred during drawing; negative entries encode raw key codes.

	/**
	 * Display the original disk-copy instructions without performing file operations.
	 */
	void drawText();

	/**
	 * Return whether a disk frame is available and has not reached its final position.
	 */
	bool isAnimating() const;

	/**
	 * Account for an action or a negatively encoded raw key. Return true when Escape closes the screen.
	 */
	bool processAction(int action);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

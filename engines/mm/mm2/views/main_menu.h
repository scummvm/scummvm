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

class MainMenu : public Graphics::Views::UIElement {
public:
	MainMenu() : Graphics::Views::UIElement("MainMenu") {}

	void draw() override;

	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

	bool tick() override;

private:
	Gfx::ImageResource _globe;
	bool _hasGlobe = false;
	uint _globeFrame = 0;
	uint32 _deadline = 0;
	bool _returning = false;

	void drawGlobe();

	void openChild(const char *name);
};

class AboutBookTwo : public Graphics::Views::UIElement {
public:
	AboutBookTwo() : Graphics::Views::UIElement("AboutBookTwo") {}

	void draw() override;

	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
};

class CopyDisk : public Graphics::Views::UIElement {
public:
	CopyDisk() : Graphics::Views::UIElement("CopyDisk") {}

	void draw() override;

	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

	bool tick() override;

private:
	Gfx::ImageResource _disk;
	uint _x = 0;
	uint32 _deadline = 0;
	Common::Array<int> _queuedActions;

	void drawText();

	bool isAnimating() const;

	bool processAction(int action);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

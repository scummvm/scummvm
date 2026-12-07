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
#include "mm/mm2/formats/images.h"

namespace MM {
namespace MM2 {
namespace Views {

class Intro : public Graphics::Views::UIElement {
private:
	enum Phase { kLogo, kTitle, kDone };
	Formats::ImageResource _logo;
	Formats::ImageResource _master;
	bool _hasMaster = false;
	Phase _phase = kLogo;
	bool _skip = false;
	Common::KeyState _skipKey;
	int _skipAction = -1;
	uint _step = 0;
	uint32 _deadline = 0;

	void drawTitleStep(uint step, bool updateScreen);
	void finish();
public:
	Intro() : Graphics::Views::UIElement("Intro") {}

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;
	bool msgMouseDown(const Graphics::Views::MouseDownMessage &msg) override;
	void draw() override;
	bool tick() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

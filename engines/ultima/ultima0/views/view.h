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

#ifndef ULTIMA0_VIEWS_VIEW_H
#define ULTIMA0_VIEWS_VIEW_H

#include "ultima/shared/engine/view.h"
#include "ultima/ultima0/data/defines.h"
#include "ultima/ultima0/gfx/font.h"
#include "ultima/ultima0/metaengine.h"

namespace Ultima {
namespace Ultima0 {
namespace Views {

using namespace Graphics::Views;

/**
 * Base class for the views of the game
 */
class View : public Shared::View {
protected:
	byte getColor(byte r, byte g, byte b);

public:
	View(const Common::String &name, UIElement *uiParent) :
		Shared::View(name, uiParent) {
	}
	View(const Common::String &name) :
		Shared::View(name) {
	}
	~View() override {
	}

	/**
	 * Returns a surface for drawing the element
	 */
	GfxSurface getSurface(bool innerBounds = false) const {
		auto s = Shared::View::getSurface(innerBounds);
		s.setColor(C_TEXT_DEFAULT);
		return s;
	}
};

} // namespace Views
} // namespace Ultima0
} // namespace Ultima

#endif

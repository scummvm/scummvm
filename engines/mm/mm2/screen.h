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
 */

#ifndef MM_MM2_SCREEN_H
#define MM_MM2_SCREEN_H

#include "common/array.h"
#include "graphics/screen.h"

namespace Common {
class WriteStream;
}

namespace MM {
namespace MM2 {

namespace Gfx {
class DisplayDriver;
}

class DisplayPages : public Graphics::Screen {
	Graphics::ManagedSurface _back;
	byte _selected = 0;

	Graphics::ManagedSurface &page(int index) { return index ? _back : *this; }
	bool canSavePages() const;

public:
	bool visibleSelected() const { return _selected == 0; }
	Graphics::ManagedSurface &activeSurface() { return page(_selected); }
	void openBackPage();
	void selectPage(int16 index);
	void copyPage(int16 from, int16 to);
	void swapPages(int16 first, int16 second);
	void copyRegion(int16 from, int16 to, int16 left, int16 top, int16 right, int16 bottom, const Gfx::DisplayDriver &driver);
	bool copyScreenToBack();
	bool captureRegion(const Common::Rect &rect, Common::Array<byte> &pixels, bool visible);
	bool writePages(Common::WriteStream &out);
	void restorePages(const Common::Array<byte> &pixels);
};

} // namespace MM2
} // namespace MM

#endif

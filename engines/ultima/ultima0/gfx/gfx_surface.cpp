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

#include "ultima/ultima0/gfx/gfx_surface.h"

namespace Ultima {
namespace Ultima0 {
namespace Gfx {

static inline bool isColorChar(char c) {
	return (byte)c < 32 && c != '\n';
}

void GfxSurface::writeString(const Common::Point &pt, const Common::String &str,
		Graphics::TextAlign align) {
	setTextPos(pt);
	writeString(str, align);
}

void GfxSurface::writeString(const Common::String &str, Graphics::TextAlign align) {
	if (align != Graphics::kTextAlignLeft) {
		// Align using only the printable characters
		int strSize = 0;
		for (const char *p = str.c_str(); *p; ++p)
			strSize += Common::isPrint(*p) ? 1 : 0;

		Common::Point pos = getTextPos();
		pos.x -= (align == Graphics::kTextAlignCenter) ? strSize / 2 : strSize;
		setTextPos(pos);
	}

	// Control characters change the color, and the text between them is written as a run
	const char *p = str.c_str();
	while (*p) {
		if (isColorChar(*p)) {
			setColor((byte)*p++);
			continue;
		}

		const char *start = p;
		while (*p && !isColorChar(*p))
			++p;

		Graphics::Views::GfxSurface::writeString(Common::String(start, p));
	}
}

} // namespace Gfx
} // namespace Ultima0
} // namespace Ultima

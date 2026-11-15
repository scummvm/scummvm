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

#include "common/system.h"
#include "graphics/paletteman.h"
#include "mm/mm2/gfx/gfx.h"

namespace MM {
namespace MM2 {
namespace Gfx {

static const uint32 EGA_PALETTE[EGA_PALETTE_COUNT] = {
	0x000000, 0x0000aa, 0x00aa00, 0x00aaaa,
	0xaa0000, 0xaa00aa, 0xaa5500, 0xaaaaaa,
	0x555555, 0x5555ff, 0x55ff55, 0x55ffff,
	0xff5555, 0xff55ff, 0xffff55, 0xffffff
};

static const uint32 CGA_PALETTE[CGA_PALETTE_COUNT] = {
	0x000000, 0x00aaaa, 0xaa00aa, 0xaaaaaa
};

static void applyPalette(const uint32 *colors, uint count) {
	byte pal[EGA_PALETTE_COUNT * 3];
	byte *dest = pal;

	for (uint i = 0; i < count; ++i) {
		*dest++ = (colors[i] >> 16) & 0xff;
		*dest++ = (colors[i] >> 8) & 0xff;
		*dest++ = colors[i] & 0xff;
	}

	g_system->getPaletteManager()->setPalette(pal, 0, count);
}

void GFX::setPalette(Common::RenderMode renderMode) {
	if (renderMode == Common::kRenderCGA)
		applyPalette(CGA_PALETTE, CGA_PALETTE_COUNT);
	else
		applyPalette(EGA_PALETTE, EGA_PALETTE_COUNT);
}

} // namespace Gfx
} // namespace MM2
} // namespace MM

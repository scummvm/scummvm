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

#ifndef HOLLYWOOD_RUNAWAY_GRAPHICS_H
#define HOLLYWOOD_RUNAWAY_GRAPHICS_H

#include "graphics/managed_surface.h"
#include "hollywood/resource.h"

namespace Hollywood {

// Runaway 2 uses 8-bit span lengths for animations and 16-bit lengths for
// still overlays. Runaway 3 uses 16-bit lengths throughout, including player sprites.
class RoomGraphic {
public:
	enum Format { kAnimation, kPatch, kMask, kPackedAnimation, kGlass, kWideAnimation, kWidePatch };
	bool load(ChunkArchive &archive, uint chunk, Format format);
	bool loadInterface(Common::File &file, uint chunk);
	bool loadPatch(Common::Array<byte> data, Format format = kPatch);
	bool loadAnimation(const Common::Array<byte> &descriptors, Common::Array<byte> pixels);
	bool loadPackedAnimation(Common::Array<byte> data, bool wide = false);
	bool loadWideFrame(Common::Array<byte> data, uint runs);
	Common::Rect bounds(uint frame) const;
	bool covers(uint frame, int x, int y) const;
	void getCoverageMask(uint frame, Common::Array<byte> &mask, uint width, uint height) const;
	uint frameCount() const { return _offsets.size(); }
	void draw(Graphics::ManagedSurface &surface, Common::Point origin, uint frame = 0,
			const Graphics::ManagedSurface *background = nullptr) const;

private:
	bool readFrames(const byte *descriptors, uint frames, uint start);
	bool validate() const;
	int spanStride(byte mode) const;
	Common::Array<byte> _data;
	Common::Array<uint32> _offsets;
	Common::Array<uint16> _runs;
	Format _format = kPatch;
};

} // End of namespace Hollywood

#endif

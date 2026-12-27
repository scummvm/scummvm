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

constexpr Graphics::PixelFormat kRunawayRGB565(2, 5, 6, 5, 0, 11, 5, 0, 0);

enum {
	kRunawayScreenWidth = 1024,
	kRunawayScreenHeight = 768,
	kRunawayViewportHeight = 600,
	kRunawayViewportTop = (kRunawayScreenHeight - kRunawayViewportHeight) / 2
};

void createRunawayThumbnail(const Graphics::ManagedSurface &screen, Graphics::Surface &thumbnail);
bool decodeRunawaySurface(const Common::Array<byte> &pixels, int width, int height, Graphics::ManagedSurface &surface);
bool readRunawayIndexedChunk(Common::SeekableReadStream &file, uint headerSize, uint count, uint chunk, Common::Array<byte> &data);
byte findRunawayLight(Common::Point position, int width, const Common::Array<byte> &mask, const Common::Array<byte> &maps);
void dimRunawaySurface(Graphics::Surface &surface, uint brightness, uint maximum);
void dimRunawayViewport(Graphics::ManagedSurface &screen, uint brightness, uint maximum = 1000);
void drawRunawayCreditsRoll(Graphics::ManagedSurface &screen, const Graphics::ManagedSurface &roll, uint first);

inline uint16 blendRunaway565(uint16 source, uint16 destination, uint alpha) {
	const uint red = ((source >> 11) * alpha + (destination >> 11) * (255 - alpha)) / 255;
	const uint green = (((source >> 5) & 63) * alpha + ((destination >> 5) & 63) * (255 - alpha)) / 255;
	const uint blue = ((source & 31) * alpha + (destination & 31) * (255 - alpha)) / 255;
	return (red << 11) | (green << 5) | blue;
}

// Runaway 2 uses 8-bit span lengths for animations and 16-bit lengths for
// still overlays. Runaway 3 uses 16-bit lengths throughout, including player sprites.
// The Next BIG Thing adds 24-bit spans to the same layout.
class RoomGraphic {
public:
	enum Format { kAnimation, kPatch, kMask, kPackedAnimation, kGlass, kWideAnimation, kWidePatch };
	enum Part { kWhole, kBody, kShadow };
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
	// The parts are for 32-bit surfaces, where the shadow can need a color of its own.
	void draw(Graphics::ManagedSurface &surface, Common::Point origin, uint frame = 0,
			const Graphics::ManagedSurface *background = nullptr, Part part = kWhole, byte opacity = 255) const;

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

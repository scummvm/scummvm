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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_GRAPHICS_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_GRAPHICS_H

#include "common/array.h"
#include "common/path.h"
#include "common/rect.h"
#include "graphics/managed_surface.h"

namespace Common {
class RandomSource;
class SeekableReadStream;
}

namespace Hollywood {

class ChunkArchive;

void createRunawayThumbnail(const Graphics::ManagedSurface &screen, Graphics::Surface &thumbnail);
bool decodeRunawaySurface(const Common::Array<byte> &pixels, int width, int height, Graphics::ManagedSurface &surface);
bool readRunawayFile(const Common::Path &path, Common::Array<byte> &data);
bool readRunawayIndexedChunk(Common::SeekableReadStream &file, uint headerSize, uint count, uint chunk, Common::Array<byte> &data);
// RESOURCE.000 has a ten-byte (demo) or twenty-byte (retail) prefix,
// followed by two 500-entry tables.
bool readRunawayGlobalChunk(uint chunk, Common::Array<byte> &data);
bool readRunawayArtwork(ChunkArchive &archive, uint chunk, Common::Array<byte> &data);
bool loadRunawaySurface(uint chunk, int width, int height, Graphics::ManagedSurface &surface);
bool loadRunawaySurface(const Common::Path &path, int width, int height, Graphics::ManagedSurface &surface);
bool loadRunawaySurface(ChunkArchive &archive, uint chunk, int width, int height, Graphics::ManagedSurface &surface);
bool loadRunawayMask(ChunkArchive &archive, int width, int height, Common::Array<byte> &mask, Common::Array<byte> &maps, uint chunk = 1);
bool decodeRunawayMask(const Common::Array<byte> &packed, int width, int height, Common::Array<byte> &mask);
bool loadRunawayWalkMap(ChunkArchive &archive, int width, int height, Common::Array<byte> &mask, Common::Array<byte> &maps,
	Common::Array<byte> &routes, uint maskChunk = 1, uint routeChunk = 3);
byte findRunawayLight(Common::Point position, int width, const Common::Array<byte> &mask, const Common::Array<byte> &maps);
bool applyRunawayPatch(const Common::Array<byte> &patch, Graphics::ManagedSurface &surface, int yOffset = 0, int xOffset = 0);

inline uint16 blendRunaway565(uint16 source, uint16 destination, uint alpha) {
	const uint red = ((source >> 11) * alpha + (destination >> 11) * (255 - alpha)) / 255;
	const uint green = (((source >> 5) & 63) * alpha + ((destination >> 5) & 63) * (255 - alpha)) / 255;
	const uint blue = ((source & 31) * alpha + (destination & 31) * (255 - alpha)) / 255;
	return (red << 11) | (green << 5) | blue;
}

enum {
	kRunawayScreenWidth = 1024,
	kRunawayScreenHeight = 768,
	kRunawayViewportHeight = 600,
	kRunawayViewportTop = (kRunawayScreenHeight - kRunawayViewportHeight) / 2
};

// Runaway's room animations retain Hollywood's 14-byte descriptors, but use
// RGB565 spans. Coordinates are absolute room coordinates, including shadows.
class RunawayAnimation {
public:
	bool load(ChunkArchive &archive, uint chunk, uint frames);
	bool load(const Common::Array<byte> &data, uint frames);
	void draw(Graphics::ManagedSurface &surface, uint frame, int cameraX, int roomTop) const;
	uint frameCount() const { return _frames; }

private:
	bool validate(uint frames);
	Common::Array<byte> _data;
	uint _frames = 0;
};

// Brian's walking and head banks are indexed RGB565 with separate opacity and
// shadow planes. This differs from the room animation spans.
class RunawayActor {
public:
	enum Model {
		kCabin, kMuseumInterior, kMuseumHall,
		kChapters12, kChapters12Alternate, kCabinAlternate, kChapters456, kChapters456Alternate
	};

	struct RenderParams {
		Common::Point position, camera;
		int roomWidth = 0;
		float height = 455;
		// A depth layer hides the actor until his feet pass its Y threshold.
		int16 depthY[10] = {0, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767};
		byte light[3] = {100, 100, 100};
		byte shadowStrength = 100;
		bool antialias = true;
	};
	bool load(Model model = kCabin);
	bool loadTurtle(uint set, uint base);
	bool loadTurtleReach(byte facing, uint action);
	void buildTurtleActionFrames(uint action, uint trim, Common::RandomSource &random, Common::Array<byte> &frames) const;
	bool usesTurtleDemoBanks() const { return _wideIndices; }
	bool loadChapter(byte chapter, bool alternate);
	bool setFrame(uint facing, uint frame, int headFrame = -1);
	bool loadAction(uint chunk, uint frames);
	bool setActionFrame(uint frame);
	bool loadIdle(byte facing, byte action);
	bool setIdleFrame(uint frame);
	static float perspectiveHeight(Common::Point position);
	void draw(Graphics::ManagedSurface &surface, Common::Point position, int cameraX,
		int roomTop, const Common::Array<byte> &mask, const Common::Array<byte> &maps,
		bool sunlit = false, bool antialias = true) const;
	void draw(Graphics::ManagedSurface &surface, const RenderParams &params,
		const Common::Array<byte> &mask, const Common::Array<byte> &maps) const;

private:
	enum { kHeadHeight = 148, kFacings = 8, kFrames = 19,
		kHeadFacings = 6, kHeadFrames = 40 };
	uint _width = 345, _height = 518;
	int _anchorX = 168, _anchorY = 434;
	bool _museum = false;
	bool decodeBodyFrame(const Common::Array<byte> &bank, const byte *descriptor, uint end);
	bool decodeFrame(const Common::Array<byte> &bank, const byte *descriptor, uint end, bool head);
	bool loadTurtleAction(byte facing, uint action, Common::Array<byte> &descriptors, Common::Array<byte> &bank);
	bool loadActionBank(uint chunk, uint frames, Common::Array<byte> &descriptors, Common::Array<byte> &bank);
	bool setBankFrame(uint frame, const Common::Array<byte> &descriptors, const Common::Array<byte> &bank);
	Common::Array<byte> _descriptors, _headDescriptors;
	Common::Array<byte> _actionDescriptors, _actionBank;
	Common::Array<byte> _idleDescriptors, _idleBank;
	int _idleChunk = -1;
	Common::Array<byte> _banks[kFacings];
	Common::Array<byte> _headBanks[kHeadFacings];
	Common::Array<uint16> _pixels, _palette;
	Common::Array<byte> _opacity, _shadow;
	mutable Common::Array<uint16> _litPalette;
	mutable uint32 _paletteLight = 0xffffffff;
	uint _headFrames = kHeadFrames, _headHeight = kHeadHeight;
	bool _wideIndices = false;
	uint _turtleSet = 0;
	Common::Rect _bounds;
	int _loadedModel = -1;
	int _facing = -1;
	int _frame = -1;
	int _headFrame = -1;
};

} // End of namespace Hollywood

#endif

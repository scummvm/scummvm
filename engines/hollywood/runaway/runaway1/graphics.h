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

#include "common/language.h"
#include "common/path.h"
#include "hollywood/runaway/actor.h"
#include "hollywood/runaway/graphics.h"

namespace Hollywood {

class RunawayFont;

bool loadRunawayFont(RunawayFont &font, bool menuFont, bool museum, Common::Language language);
bool readRunawayFile(const Common::Path &path, Common::Array<byte> &data);
// RESOURCE.000 has a ten-byte (demo) or twenty-byte (retail) prefix,
// followed by two 500-entry tables.
bool readRunawayGlobalChunk(uint chunk, Common::Array<byte> &data);
bool readRunawayArtwork(ChunkArchive &archive, uint chunk, Common::Array<byte> &data);
bool loadRunawaySurface(uint chunk, int width, int height, Graphics::ManagedSurface &surface);
bool loadRunawaySurface(const Common::Path &path, int width, int height, Graphics::ManagedSurface &surface);
bool loadRunawaySurface(ChunkArchive &archive, uint chunk, int width, int height, Graphics::ManagedSurface &surface);
bool applyRunawayPatch(const Common::Array<byte> &patch, Graphics::ManagedSurface &surface, int yOffset = 0, int xOffset = 0);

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

class RoadActor final : public RunawayActor {
public:
	enum Model {
		kCabin, kMuseumInterior, kMuseumHall,
		kChapters12, kChapters12Alternate, kCabinAlternate, kChapters456, kChapters456Alternate
	};

	bool load(Model model = kCabin);
	bool loadChapter(byte chapter, bool alternate);
	bool loadAction(uint chunk, uint frames);
	bool prepareIdle(byte facing, RunawayIdleBody::Kind kind, Common::RandomSource &random, Common::Array<byte> &frames) override;
	using RunawayActor::draw;
	static float perspectiveHeight(Common::Point position);
	void draw(Graphics::ManagedSurface &surface, Common::Point position, int cameraX,
		int roomTop, const Common::Array<byte> &mask, const Common::Array<byte> &maps,
		bool sunlit = false, bool antialias = true) const;

private:
	bool loadIdle(byte facing, byte action);
	bool loadActionBank(uint chunk, uint frames, Common::Array<byte> &descriptors, Common::Array<byte> &bank);
	int _loadedModel = -1;
};

} // End of namespace Hollywood

#endif

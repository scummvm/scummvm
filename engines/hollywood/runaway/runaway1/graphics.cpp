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

#include "common/endian.h"
#include "common/file.h"
#include "common/util.h"

#include "hollywood/resource.h"
#include "hollywood/runaway/font.h"
#include "hollywood/runaway/runaway1/engine.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway1/ios.h"

namespace Hollywood {

bool readRunawayFile(const Common::Path &path, Common::Array<byte> &data) {
	Common::File file;
	if (!file.open(path) || file.size() <= 0 || file.size() > 32 * 1024 * 1024)
		return false;
	data.resize(file.size());
	return file.read(data.data(), data.size()) == data.size();
}

bool loadRunawaySurface(uint chunk, int width, int height, Graphics::ManagedSurface &surface) {
	Common::Array<byte> pixels;
	return readRunawayGlobalChunk(chunk, pixels) && decodeRunawaySurface(pixels, width, height, surface);
}

bool loadRunawaySurface(const Common::Path &path, int width, int height, Graphics::ManagedSurface &surface) {
	Common::Array<byte> pixels;
	return readRunawayFile(path, pixels) && decodeRunawaySurface(pixels, width, height, surface);
}

bool readRunawayArtwork(ChunkArchive &archive, uint chunk, Common::Array<byte> &data) {
	const RunawayIOSResources *ios = RunawayEngine::getIOSResources();
	return (ios && ios->readArtwork(archive.fileName(), chunk, data)) || archive.readVariableChunk(chunk, data);
}

bool loadRunawaySurface(ChunkArchive &archive, uint chunk, int width, int height, Graphics::ManagedSurface &surface) {
	Common::Array<byte> pixels;
	return readRunawayArtwork(archive, chunk, pixels) && decodeRunawaySurface(pixels, width, height, surface);
}

bool applyRunawayPatch(const Common::Array<byte> &patch, Graphics::ManagedSurface &surface, int yOffset, int xOffset) {
	if (patch.size() < 2 || surface.format.bytesPerPixel != 2)
		return false;
	uint cursor = 2;
	for (uint i = 0; i < READ_LE_UINT16(patch.data()); ++i) {
		if (patch.size() - cursor < 6)
			return false;
		const uint x = READ_LE_UINT16(patch.data() + cursor);
		const int y = READ_LE_UINT16(patch.data() + cursor + 2) + yOffset;
		const uint length = READ_LE_UINT16(patch.data() + cursor + 4);
		cursor += 6;
		if (!length || x + length > 32767 || length * 2 > patch.size() - cursor)
			return false;
		const int left = (int)x + xOffset;
		const int first = MAX(0, -left), last = MIN<int>(length, surface.w - left);
		if (y >= 0 && y < surface.h && first < last) {
			uint16 *out = (uint16 *)surface.getBasePtr(left + first, y);
			for (int pixel = first; pixel < last; ++pixel)
				*out++ = READ_LE_UINT16(patch.data() + cursor + pixel * 2);
		}
		cursor += length * 2;
	}
	return cursor == patch.size();
}

bool RunawayAnimation::load(ChunkArchive &archive, uint chunk, uint frames) {
	_frames = 0;
	return archive.readVariableChunk(chunk, _data) && validate(frames);
}

bool RunawayAnimation::load(const Common::Array<byte> &data, uint frames) {
	_data = data;
	return validate(frames);
}

bool RunawayAnimation::validate(uint frames) {
	_frames = 0;
	if (!frames || frames > 0xffff || _data.size() < frames * 14)
		return false;
	uint cursor = frames * 14;
	for (uint frame = 0; frame < frames; ++frame) {
		const byte *descriptor = _data.data() + frame * 14;
		if (READ_LE_UINT32(descriptor) != cursor - frames * 14)
			return false;
		const uint spans = READ_LE_UINT16(descriptor + 12);
		for (uint span = 0; span < spans; ++span) {
			if (_data.size() - cursor < 5)
				return false;
			const byte *run = _data.data() + cursor;
			const uint x = READ_LE_UINT16(run), y = READ_LE_UINT16(run + 2), length = run[4];
			cursor += 5;
			if (x + length > 32767 || y >= 32767 || !length || length * 2 > _data.size() - cursor)
				return false;
			cursor += length * 2;
		}
	}
	if (cursor != _data.size())
		return false;
	_frames = frames;
	return true;
}

void RunawayAnimation::draw(Graphics::ManagedSurface &surface, uint frame, int cameraX, int roomTop) const {
	if (frame >= _frames)
		return;
	const byte *descriptor = _data.data() + frame * 14;
	const byte *run = _data.data() + _frames * 14 + READ_LE_UINT32(descriptor);
	const uint spans = READ_LE_UINT16(descriptor + 12);
	for (uint span = 0; span < spans; ++span) {
		const int x = READ_LE_UINT16(run) - cameraX;
		const int y = READ_LE_UINT16(run + 2) + roomTop;
		const uint length = run[4];
		run += 5;
		if (y >= 0 && y < surface.h) {
			const int first = MAX(0, -x), last = MIN<int>(length, surface.w - x);
			if (first < last) {
				uint16 *out = (uint16 *)surface.getBasePtr(x + first, y);
				for (int i = first; i < last; ++i)
					*out++ = READ_LE_UINT16(run + i * 2);
			}
		}
		run += length * 2;
	}
}

static bool readGlobalChunk(Common::File &file, uint chunk, Common::Array<byte> &data) {
	// The first offset follows both tables, even when the first chunk is empty.
	if (file.size() < 4010 || !file.seek(10))
		return false;
	if (file.readUint32LE() == 4010)
		return readRunawayIndexedChunk(file, 10, 500, chunk, data);
	return file.seek(20) && file.readUint32LE() == 4020 && readRunawayIndexedChunk(file, 20, 500, chunk, data);
}

bool readRunawayGlobalChunk(uint chunk, Common::Array<byte> &data) {
	if (chunk == 159) {
		const RunawayIOSResources *ios = RunawayEngine::getIOSResources();
		if (ios && ios->readArtwork("RESOURCE.000", chunk, data))
			return true;
	}
	Common::File file;
	return file.open("RESOURCE.000") && readGlobalChunk(file, chunk, data);
}

bool loadRunawayFont(RunawayFont &font, bool menuFont, bool museum, Common::Language language) {
	Common::Array<byte> pixels, metrics;
	if (museum) {
		if (!readRunawayFile(Common::Path("TEMP_LET.SVG"), pixels) ||
				!readRunawayFile(Common::Path("TEMP_LET.VAL"), metrics) || metrics.size() != 117 * 5)
			return false;
	} else if (!readRunawayGlobalChunk(menuFont ? 148 : 125, pixels) ||
			!readRunawayGlobalChunk(menuFont ? 149 : 126, metrics) ||
			(metrics.size() != 119 * 5 && metrics.size() != 150 * 5 && metrics.size() != 156 * 5 &&
			 metrics.size() != 161 * 5 && metrics.size() != 181 * 5)) {
		return false;
	}
	return font.loadDOS(Common::move(pixels), metrics, language);
}

bool RoadActor::loadChapter(byte chapter, bool alternate) {
	if (chapter < 1 || chapter > 6)
		return false;
	if (chapter <= 2)
		return load(alternate ? kChapters12Alternate : kChapters12);
	if (chapter == 3)
		return load(alternate ? kCabinAlternate : kCabin);
	return load(alternate ? kChapters456Alternate : kChapters456);
}

bool RoadActor::load(Model model) {
	if (_loadedModel == model)
		return setFrame(3, 0);
	_loadedModel = -1;
	Common::File file;
	Common::Array<byte> palette;
	const bool museum = model == kMuseumInterior || model == kMuseumHall;
	const bool interior = model == kMuseumInterior;
	// Each bank contains descriptors, palette, eight walking banks, six
	// head banks and head descriptors (retail loader 0x40eac0).
	uint base = 44;
	switch (model) {
	case kChapters12: base = 10; break;
	case kChapters12Alternate: base = 27; break;
	case kCabinAlternate: base = 61; break;
	case kChapters456: base = 78; break;
	case kChapters456Alternate: base = 95; break;
	default: break;
	}
	_museum = museum;
	_width = museum ? (interior ? 237 : 238) : 345;
	_height = museum ? 455 : 518;
	_anchorX = museum ? (interior ? 120 : 119) : 168;
	_anchorY = museum ? 403 : 434;
	const char *suffix = interior ? "spi" : "spd";
	if (museum) {
		if (!readRunawayFile(Common::Path(Common::String::format("br1_%s.VAL", suffix)), _descriptors) ||
				!readRunawayFile(Common::Path(Common::String::format("br1_%s.PAL", suffix)), palette) ||
				!readRunawayFile(Common::Path(Common::String::format("ca1_%s.VAL", suffix)), _headDescriptors))
			return false;
	} else if (!file.open("RESOURCE.000") || !readGlobalChunk(file, base, _descriptors) ||
			!readGlobalChunk(file, base + 1, palette) || !readGlobalChunk(file, base + 16, _headDescriptors)) {
		return false;
	}
	if (_descriptors.size() != kFacings * kFrames * 32 || palette.size() != 512 ||
			_headDescriptors.size() != kHeadFacings * kHeadFrames * 32)
		return false;
	initFrames(palette);
	for (uint facing = 0; facing < kFacings; ++facing) {
		if (museum ? !readRunawayFile(Common::Path(Common::String::format("br1_%s%u.SPR", suffix, facing)), _banks[facing]) :
				!readGlobalChunk(file, base + 2 + facing, _banks[facing]))
			return false;
		for (uint frame = 0; frame < kFrames; ++frame) {
			if (!setFrame(facing, frame))
				return false;
		}
	}
	const byte headFacings[kHeadFacings] = {0, 1, 2, 4, 5, 7};
	for (uint bank = 0; bank < kHeadFacings; ++bank) {
		if (museum ? !readRunawayFile(Common::Path(Common::String::format("ca1_%s%u.SPR", suffix, bank)), _headBanks[bank]) :
				!readGlobalChunk(file, base + 10 + bank, _headBanks[bank]))
			return false;
		for (uint frame = 0; frame < kHeadFrames; ++frame) {
			if (!setFrame(headFacings[bank], 0, frame))
				return false;
		}
	}
	if (!setFrame(3, 0))
		return false;
	_loadedModel = model;
	return true;
}

bool RoadActor::loadAction(uint chunk, uint frames) {
	const int facing = _facing;
	return loadActionBank(chunk, frames, _actionDescriptors, _actionBank) && setFrame(facing, 0);
}

bool RoadActor::loadActionBank(uint chunk, uint frames, Common::Array<byte> &descriptors, Common::Array<byte> &bank) {
	// RESOURCE.001 has 216 banks, each preceded by 100 frame descriptors.
	// The size table counts only the sprite data after those descriptors.
	Common::File file;
	if (_loadedModel < 0 || _museum || chunk >= 216 || !frames || frames > 100 || !file.open("RESOURCE.001")) {
		return false;
	}
	file.seek(chunk * 4);
	const uint32 offset = file.readUint32LE();
	file.seek((216 + chunk) * 4);
	const uint32 size = file.readUint32LE();
	if (!offset || !size || (uint64)offset + 3200 + size > (uint64)file.size()) {
		return false;
	}
	descriptors.resize(frames * 32);
	bank.resize(size);
	file.seek(offset);
	if (file.read(descriptors.data(), descriptors.size()) != descriptors.size() ||
			!file.seek(offset + 3200) || file.read(bank.data(), size) != size) {
		return false;
	}
	for (uint frame = 0; frame < frames; ++frame) {
		if (!setBankFrame(frame, descriptors, bank)) {
			return false;
		}
	}
	return true;
}

bool RoadActor::loadIdle(byte facing, byte action) {
	if (facing >= kFacings || action < 1 || action > 3)
		return false;
	if (_museum || _loadedModel < 0)
		return false;
	// Retail 0x40ef90 selects six directions, two variants and three outfits.
	// East/west stops share the southeast/southwest standing poses.
	static const byte directions[] = {0, 1, 2, 2, 3, 4, 4, 5};
	const uint outfit = _loadedModel == kCabin || _loadedModel == kCabinAlternate ? 1 :
		_loadedModel == kChapters456 || _loadedModel == kChapters456Alternate ? 2 : 0;
	const bool alternate = _loadedModel == kChapters12Alternate || _loadedModel == kCabinAlternate ||
		_loadedModel == kChapters456Alternate;
	const uint chunk = ((outfit * 6 + directions[facing]) * 2 + alternate) * 6 + action - 1;
	if (_idleChunk == (int)chunk)
		return true;
	_idleChunk = -1;
	if (!loadActionBank(chunk, action == 1 ? 20 : 13, _idleDescriptors, _idleBank))
		return false;
	_idleChunk = chunk;
	return true;
}

bool RoadActor::prepareIdle(byte facing, RunawayIdleBody::Kind kind, Common::RandomSource &random, Common::Array<byte> &frames) {
	if (!loadIdle(facing, kind))
		return false;
	frames.clear();
	// Retail 0x435dd0: scratch twice, shrug, or hold the thinking pose.
	if (kind == RunawayIdleBody::kScratch) {
		for (uint i = 0; i < 16; ++i)
			frames.push_back(i);
		for (uint repeat = 0; repeat < 2; ++repeat) {
			for (uint i = 16; i < 20; ++i)
				frames.push_back(i);
			for (int i = 18; i >= 15; --i)
				frames.push_back(i);
		}
		for (int i = 14; i >= 0; --i)
			frames.push_back(i);
	} else if (kind == RunawayIdleBody::kShrug) {
		for (uint i = 0; i < 13; ++i)
			frames.push_back(i);
	} else {
		for (uint i = 0; i < 12; ++i)
			frames.push_back(i);
		const uint hold = (1 + random.getRandomNumber(9)) * 10;
		for (uint i = 0; i < hold; ++i)
			frames.push_back(12);
		for (int i = 11; i >= 0; --i)
			frames.push_back(i);
	}
	return true;
}

float RoadActor::perspectiveHeight(Common::Point position) {
	// Native scene callback 0x438970, also used to set footstep volume.
	if (position.x > 1079 && position.y < 542)
		return position.y * 0.98648649f - 93.675674f;
	if (position.x > 1215)
		return position.x * 0.2857143f + 93.85714f;
	return (position.y * 1.47f - 348.04f + position.x * 0.058927f + 362.462616f) * 0.5f;
}

void RoadActor::draw(Graphics::ManagedSurface &surface, Common::Point position, int cameraX,
		int roomTop, const Common::Array<byte> &mask, const Common::Array<byte> &maps, bool sunlit, bool antialias) const {
	// Scene lighting and occlusion come from the same pixel lookup as hotspots.
	const byte light = MIN<byte>(5, findRunawayLight(position, 1376, mask, maps));
	byte lights[6][3] = { {100,100,100}, {55,50,45}, {55,50,45},
		{85,80,75}, {75,70,65}, {70,65,60} };
	if (sunlit) {
		const byte windowLight[2][3] = {{90, 85, 80}, {80, 75, 70}};
		memcpy(lights[1], windowLight[0], sizeof(windowLight[0]));
		memcpy(lights[2], windowLight[1], sizeof(windowLight[1]));
	}
	RenderParams params;
	params.position = position;
	params.camera = Common::Point(cameraX, kRunawayViewportTop - roomTop);
	params.roomWidth = 1376;
	params.height = perspectiveHeight(position);
	params.antialias = antialias;
	memcpy(params.light, lights[light], sizeof(params.light));
	draw(surface, params, mask, maps);
}

} // End of namespace Hollywood

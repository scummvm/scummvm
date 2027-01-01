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

// Saving a score which was changed by score recording (D5+). An unchanged one is copied by RIFXArchive.
//
// Not all of the data in the score is known. So the original frame is written the same way
// as the recorded one, and only the bytes which differ between these are changed.

#include "common/memstream.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"

namespace Director {

typedef Common::Array<byte> ByteArray;

struct ScoreLayout {
	uint32 mainSize, spriteSize;

	ScoreLayout(uint32 version) {
		if (version < kFileVer600) {
			mainSize = kMainChannelSizeD5;
			spriteSize = kSprChannelSizeD5;
		} else if (version < kFileVer700) {
			mainSize = kMainChannelSizeD6;
			spriteSize = kSprChannelSizeD6;
		} else {
			mainSize = kMainChannelSizeD7;
			spriteSize = kSprChannelSizeD7;
		}
	}
};

// D6+: a sprite list entry of a channel, the 6 main ones are the first
struct SavedSprite {
	int channel, start, end;
	int32 id;
};

static const int kNumMainChannels = 6;
static const uint32 kSpriteInfoSize = 44;	// With one keyframe

static ByteArray serializeFrame(Frame &frame, uint32 version) {
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	frame.writeMainChannels(&stream, version);

	for (uint i = 1; i < frame._sprites.size(); i++) {
		if (version < kFileVer600)
			writeSpriteDataD5(&stream, *frame._sprites[i]);
		else if (version < kFileVer700)
			writeSpriteDataD6(&stream, *frame._sprites[i]);
		else
			writeSpriteDataD7(&stream, *frame._sprites[i]);
	}

	return ByteArray(stream.getData(), stream.size());
}

static uint32 &getSpriteListIdx(Frame &frame, int channel) {
	MainChannels &main = frame._mainChannels;
	switch (channel) {
	case 0:
		return main.scriptSpriteListIdx;
	case 1:
		return main.tempoSpriteListIdx;
	case 2:
		return main.transSpriteListIdx;
	case 3:
		return main.sound2SpriteListIdx;
	case 4:
		return main.sound1SpriteListIdx;
	case 5:
		return main.palette.spriteListIdx;
	default:
		return frame._sprites[channel - kNumMainChannels + 1]->_spriteListIdx;
	}
}

static bool isChannelUsed(const Frame &frame, int channel) {
	const MainChannels &main = frame._mainChannels;
	switch (channel) {
	case 0:
		return main.actionId.member;
	case 1:
		return main.tempo;
	case 2:
		return main.trans.member;
	case 3:
		return main.sound2.member;
	case 4:
		return main.sound1.member;
	case 5:
		return main.palette.paletteId.member;
	default: {
			const Sprite &sprite = *frame._sprites[channel - kNumMainChannels + 1];
			return sprite._castId.member || sprite._spriteType != kInactiveSprite;
		}
	}
}

// A frame as it is in the file, and as it was read
struct OriginalFrame {
	ByteArray data, parsed;
	Common::Array<bool> isPlain;	// Used channels without a sprite in the list
	Common::Array<CastMemberID> members;	// Of the sprites
};

static bool readOriginalFrames(Common::MemoryReadStreamEndian &stream, uint32 start, uint32 count, uint32 size, Frame &source, uint32 version, Common::Array<OriginalFrame> &frames) {
	OriginalFrame frame;
	frame.data.resize(size);
	frame.isPlain.resize(kNumMainChannels + source._sprites.size() - 1);
	stream.seek(start);

	while (frames.size() < count) {
		const int64 frameStart = stream.pos();
		const int64 end = frameStart + stream.readUint16();
		if (stream.eos() || end > stream.size())
			return false;

		while (stream.pos() + 4 <= end) {
			const uint32 length = stream.readUint16();
			const uint32 offset = stream.readUint16();
			ByteArray data(length);
			if (stream.read(data.data(), length) != length)
				return false;

			// There can be more channels than are displayed
			if (offset < size)
				memcpy(frame.data.data() + offset, data.data(), MIN(length, size - offset));
			stream.seek(-(int64)length, SEEK_CUR);
			source.readChannel(stream, offset, length, version);
		}

		frame.parsed = serializeFrame(source, version);
		frame.members.clear();
		for (const auto &sprite : source._sprites)
			frame.members.push_back(sprite->_castId);
		if (version >= kFileVer600) {
			for (uint i = 0; i < frame.isPlain.size(); i++)
				frame.isPlain[i] = !getSpriteListIdx(source, i) && isChannelUsed(source, i);
		}

		frames.push_back(frame);
	}

	return true;
}

static const Common::Array<BehaviorElement> *getBehaviors(const Frame &frame, int channel) {
	if (channel == 0)
		return &frame._mainChannels.behaviors;
	if (channel < kNumMainChannels)
		return nullptr;
	return &frame._sprites[channel - kNumMainChannels + 1]->_behaviors;
}

static ByteArray serializeBehaviors(const Common::Array<BehaviorElement> &behaviors) {
	ByteArray result(behaviors.size() * 8);
	for (uint i = 0; i < behaviors.size(); i++) {
		WRITE_BE_UINT16(&result[i * 8], behaviors[i].memberID.castLib);
		WRITE_BE_UINT16(&result[i * 8 + 2], behaviors[i].memberID.member);
		WRITE_BE_UINT32(&result[i * 8 + 4], behaviors[i].initializerIndex);
	}
	return result;
}

// Of sprites which start in the same frame the script channel is the last of the main ones
static bool compareSprites(const SavedSprite &a, const SavedSprite &b) {
	static const int order[kNumMainChannels] = { 5, 0, 2, 4, 3, 1 };
	if (a.start != b.start)
		return a.start < b.start;
	return (a.channel < kNumMainChannels ? order[a.channel] : a.channel) < (b.channel < kNumMainChannels ? order[b.channel] : b.channel);
}

// Brings the sprite list in line with the frames: three entries for each sprite, for its span, behaviors and name
static Common::Array<SavedSprite> updateSpriteList(const Common::Array<Frame *> &frames, const Common::Array<OriginalFrame> &originals, uint32 version, Common::Array<ByteArray> &entries) {
	Common::Array<SavedSprite> sprites;
	Common::HashMap<uint32, bool> used;
	const uint32 numOriginals = entries.size();

	// Info, behaviors and their properties, since D11 also the name
	const uint numParts = version < kFileVer1100 ? 3 : 4;
	const int numChannels = kNumMainChannels + frames[0]->_sprites.size() - 1;
	const auto isUsedAt = [&](uint frame, int channel) {
		const uint32 source = frames[frame]->_sourceFrame;
		return isChannelUsed(*frames[frame], channel) && !(source && originals[source - 1].isPlain[channel]);
	};

	for (int channel = 0; channel < numChannels; channel++) {
		for (uint first = 0, last; first < frames.size(); first = last + 1) {
			const uint32 oldId = getSpriteListIdx(*frames[first], channel);
			const bool isUsed = isUsedAt(first, channel);
			const Common::Array<BehaviorElement> *behaviors = getBehaviors(*frames[first], channel);
			for (last = first; last + 1 < frames.size(); last++) {
				if (getSpriteListIdx(*frames[last + 1], channel) != oldId || isUsedAt(last + 1, channel) != isUsed)
					break;
				if (!oldId && isUsed && behaviors && *behaviors != *getBehaviors(*frames[last + 1], channel))
					break;
			}

			const bool hasEntry = oldId > 1 && oldId + numParts <= numOriginals && entries[oldId].size() >= kSpriteInfoSize;
			if (!isUsed && !hasEntry)
				continue;

			SavedSprite sprite = { channel, (int)first + 1, (int)last + 1, (int32)oldId };
			if (!hasEntry || used.contains(oldId)) {
				sprite.id = entries.size();
				entries.resize(entries.size() + numParts);

				if (hasEntry) {
					for (uint i = 0; i < numParts; i++)
						entries[sprite.id + i] = entries[oldId + i];
				} else {
					entries[sprite.id].resize(kSpriteInfoSize);

					// How it is tweened, sprites have it for all properties
					WRITE_BE_UINT32(&entries[sprite.id][20], version < kFileVer700 ? 0x10000 : 0);
					if (channel >= kNumMainChannels)
						WRITE_BE_UINT32(&entries[sprite.id][24], version < kFileVer700 ? 0x600d : 0xfe1fd);
					else
						WRITE_BE_UINT32(&entries[sprite.id][24], version < kFileVer700 ? 1 : 0);
				}
			}

			used[sprite.id] = true;

			ByteArray &info = entries[sprite.id];
			WRITE_BE_UINT32(&info[0], sprite.start);
			WRITE_BE_UINT32(&info[4], sprite.end);
			WRITE_BE_UINT32(&info[16], channel);

			// The keyframes are counted from the start, those behind the end are gone
			for (uint i = kSpriteInfoSize; i + 4 <= info.size(); i += 4) {
				if ((int32)READ_BE_UINT32(&info[i]) > sprite.end - sprite.start) {
					info.resize(i);
					break;
				}
			}

			if (behaviors) {
				Common::Array<BehaviorElement> saved = *behaviors;
				for (auto &behavior : saved) {
					if (behavior.initializerIndex != BehaviorElement::kNewInitializer)
						continue;

					const Common::String &params = behavior.initializerParams;
					behavior.initializerIndex = entries.size();
					entries.push_back(ByteArray((const byte *)params.c_str(), params.size() + 1));
				}

				entries[sprite.id + 1] = serializeBehaviors(saved);
			}

			sprites.push_back(sprite);
		}
	}

	// Those which are gone
	if (entries.size() > 1) {
		const ByteArray &order = entries[1];
		for (uint i = 4; i + 4 <= order.size(); i += 4) {
			const uint32 id = READ_BE_UINT32(&order[i]);
			if (id > 1 && id + numParts <= numOriginals && !used.contains(id)) {
				for (uint j = 0; j < numParts; j++)
					entries[id + j].clear();
			}
		}
	}

	Common::sort(sprites.begin(), sprites.end(), compareSprites);
	ByteArray order(4 + sprites.size() * 4);
	WRITE_BE_UINT32(&order[0], sprites.size());
	for (uint i = 0; i < sprites.size(); i++)
		WRITE_BE_UINT32(&order[4 + i * 4], sprites[i].id);
	entries[1] = order;

	return sprites;
}

bool Score::writeFrames(Common::MemoryWriteStreamDynamic &out) {
	const bool hasSpriteList = _version >= kFileVer600;
	const ScoreLayout layout(_version);
	if (!_framesStream || _scoreCache.empty() || _version < kFileVer500 || (hasSpriteList && !_spriteDetailIndexValid) || _spriteRecordSize != layout.spriteSize)
		return false;

	const uint32 numSprites = _scoreCache[0]->_sprites.size() - 1;
	const uint32 frameSize = layout.mainSize + numSprites * layout.spriteSize;
	const int64 oldPos = _framesStream->pos();

	Common::Array<OriginalFrame> originals;
	uint32 numOriginals = 0;
	for (const auto &frame : _scoreCache)
		numOriginals = MAX(numOriginals, frame->_sourceFrame);
	_framesStream->seek(_firstFramePosition - 2);
	const uint16 numDisplayed = _framesStream->readUint16();
	Frame source(this, numSprites);
	bool result = readOriginalFrames(*_framesStream, _firstFramePosition, numOriginals, frameSize, source, _version, originals);

	Common::Array<ByteArray> entries;
	if (hasSpriteList) {
		for (uint i = 0; i + 1 < _spriteDetailOffsets.size() && result; i++) {
			const uint32 start = _spriteDetailOffsets[i], end = _spriteDetailOffsets[i + 1];
			if (end < start || end > (uint32)_framesStream->size()) {
				result = false;
				break;
			}

			ByteArray entry(end - start);
			_framesStream->seek(start);
			_framesStream->read(entry.data(), entry.size());
			entries.push_back(entry);
		}

		if (entries.size() < 2)
			entries.resize(2);
	}

	_framesStream->seek(oldPos);
	if (!result)
		return false;

	Common::Array<Frame *> frames;
	for (const auto &frame : _scoreCache)
		frames.push_back(new Frame(*frame));

	if (hasSpriteList) {
		const Common::Array<SavedSprite> sprites = updateSpriteList(frames, originals, _version, entries);
		for (const auto &sprite : sprites) {
			for (int i = sprite.start; i <= sprite.end; i++)
				getSpriteListIdx(*frames[i - 1], sprite.channel) = sprite.id;
		}
	}

	// A frame has the channels which differ from the one before
	Common::MemoryWriteStreamDynamic frameData(DisposeAfterUse::YES);
	ByteArray previous(frameSize);
	for (const auto &frame : frames) {
		ByteArray data = serializeFrame(*frame, _version);
		assert(data.size() == frameSize);

		if (frame->_sourceFrame) {
			const OriginalFrame &original = originals[frame->_sourceFrame - 1];
			for (uint i = 0; i < frameSize; i++) {
				if (data[i] == original.parsed[i])
					data[i] = original.data[i];
			}

			// The size of the cast member was only set to show it
			for (uint i = 1; i <= numSprites; i++) {
				const uint32 size = layout.mainSize + (i - 1) * layout.spriteSize + 16;
				if (!frame->_sprites[i]->_stretch && frame->_sprites[i]->_castId == original.members[i])
					memcpy(&data[size], &original.data[size], 4);
			}
		}

		Common::MemoryWriteStreamDynamic changes(DisposeAfterUse::YES);
		for (uint32 offset = 0; offset < frameSize;) {
			const uint32 size = offset ? layout.spriteSize : layout.mainSize;
			if (memcmp(&data[offset], &previous[offset], size)) {
				changes.writeUint16BE(size);
				changes.writeUint16BE(offset);
				changes.write(&data[offset], size);
			}

			offset += size;
		}

		if (changes.size() + 2 > 0xffff || frameSize > 0xffff)
			result = false;
		frameData.writeUint16BE(changes.size() + 2);
		if (changes.size())
			frameData.write(changes.getData(), changes.size());
		previous = data;
		delete frame;
	}

	Common::MemoryWriteStreamDynamic scoreData(DisposeAfterUse::YES);
	scoreData.writeUint32BE(20 + frameData.size());
	scoreData.writeUint32BE(20);	// Size of the header
	scoreData.writeUint32BE(frames.size());
	scoreData.writeUint16BE(_framesVersion);
	scoreData.writeUint16BE(_spriteRecordSize);
	scoreData.writeUint16BE(_numChannels);
	scoreData.writeUint16BE(numDisplayed);
	scoreData.write(frameData.getData(), frameData.size());

	if (!hasSpriteList) {
		out.write(scoreData.getData(), scoreData.size());
		return result;
	}

	entries[0] = ByteArray(scoreData.getData(), scoreData.size());
	entries[0].resize((entries[0].size() + 3) & ~3);	// As in all files of Director
	uint32 size = 0;
	for (const auto &entry : entries)
		size += entry.size();
	const uint32 padding = _version < kFileVer700 ? 1 : 0;

	out.writeUint32BE(12 + 12 + (entries.size() + 1) * 4 + size + padding);
	out.writeSint32BE(_scoreWrapperVer);
	out.writeUint32BE(12);	// Size of this header
	out.writeUint32BE(entries.size());
	out.writeUint32BE(entries.size() + 1);
	out.writeUint32BE(size + padding);

	uint32 offset = 0;
	for (const auto &entry : entries) {
		out.writeUint32BE(offset);
		offset += entry.size();
	}

	out.writeUint32BE(offset);
	for (const auto &entry : entries) {
		if (!entry.empty())
			out.write(entry.data(), entry.size());
	}

	if (padding)
		out.writeByte(0);

	return result;
}

void Score::writeLabels(Common::MemoryWriteStreamDynamic &out) {
	Common::Array<Label *> labels;
	if (_labels) {
		for (const auto &label : *_labels)
			labels.push_back(label);
	}

	Common::String text;
	out.writeUint16BE(labels.size());

	for (const auto &label : labels) {
		out.writeUint16BE(label->number);
		out.writeUint16BE(text.size());
		text += _movie->getCast()->encodeString(label->name);

		if (!label->comment.empty()) {
			Common::String comment = label->comment;
			comment.replace('\n', '\r');
			text += '\r' + comment;
		}
	}

	out.writeUint16BE(0);
	out.writeUint16BE(text.size());
	out.writeString(text);
}

} // End of namespace Director

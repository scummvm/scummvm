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

#include "common/stream.h"
#include "graphics/scaler.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

static bool isSaveRoom(SceneId id, bool demo) {
	if (id == kCorridor || id == kBedroom || id == kPhotos)
		return true;
	return !demo && (id == kCasino || id == kRecreation || id == kTelevision || (isChapter5(id) && id != kSession));
}

bool RunawayEngine::canSaveGameStateCurrently(Common::U32String *) {
	return !_busy && !_inventory && !_held && !_done && isSaveRoom(_state.room, _demo);
}

bool RunawayEngine::canLoadGameStateCurrently(Common::U32String *) {
	return !_busy && !_done;
}

bool RunawayEngine::copySaveThumbnail(Graphics::Surface &thumbnail) {
	if (!canSaveGameStateCurrently())
		return false;
	drawRoom();
	return createThumbnail(&thumbnail, &_screen);
}

Common::Error RunawayEngine::saveGameStream(Common::WriteStream *stream, bool) {
	if (!canSaveGameStateCurrently())
		return Common::kWritingFailed;
	stream->writeByte(kSaveVersion);
	stream->writeUint16LE(_state.room);
	stream->writeSint16LE(_state.position.x);
	stream->writeSint16LE(_state.position.y);
	stream->writeByte(_state.facing);
	stream->writeSint16LE(_camera.x);
	stream->write(_state.flags, kFlagCount);
	stream->writeByte(_state.items.size());
	for (byte item : _state.items)
		stream->writeByte(item);
	return stream->err() ? Common::kWritingFailed : Common::kNoError;
}

Common::Error RunawayEngine::loadGameStream(Common::SeekableReadStream *stream) {
	if (stream->readByte() != kSaveVersion)
		return Common::kReadingFailed;
	State state;
	const Room *room = findRoom(stream->readUint16LE());
	if (!room || !isSaveRoom(room->id, _demo))
		return Common::kReadingFailed;
	state.room = room->id;
	state.position.x = stream->readSint16LE();
	state.position.y = stream->readSint16LE();
	state.facing = stream->readByte();
	const int camera = stream->readSint16LE();
	if (stream->read(state.flags, kFlagCount) != kFlagCount || state.facing > 7)
		return Common::kReadingFailed;
	for (uint i = 0; i < kFlagCount; ++i) {
		byte limit = 1;
		switch (i) {
		case kLastHint:
			limit = 20;
			break;
		case kTVChannel:
			limit = 8;
			break;
		case kTVDocumentary:
		case kHintGreeting:
			limit = 7;
			break;
		case kMissionTopic:
			limit = 6;
			break;
		case kTriedSuitcase:
			limit = 5;
			break;
		case kTalkedToNice:
		case kSeenSecurityDoor:
			limit = 4;
			break;
		case kToolboxState:
		case kBoardState:
		case kCasinoHatch:
		case kCoconutState:
		case kBrianPortrait:
		case kTriedPillow:
		case kAskedHatch:
			limit = 3;
			break;
		case kNiceApproaches:
		case kSeenCasino:
		case kErnieState:
		case kUsedPhotoBoard:
		case kQuickleState:
		case kTalkedToChuck:
		case kChuckState:
		case kExaminedSpray:
		case kPhoneTopic:
		case kAskedPresident:
		case kSeenMarcelo:
		case kSeenSleepingMarcelo:
		case kTalkedToSleepingMarcelo:
		case kSeenPillow:
		case kAskedDoctors:
		case kOfferedBox:
		case kOfferedBraces:
			limit = 2;
			break;
		}
		if (state.flags[i] > limit)
			return Common::kReadingFailed;
	}
	const uint count = stream->readByte();
	if (count > (_demo ? 6 : isChapter5(state.room) ? 10 : 17))
		return Common::kReadingFailed;
	bool seen[kKey + 1] = {};
	for (uint i = 0; i < count; ++i) {
		const byte item = stream->readByte();
		if (!item || item >= ARRAYSIZE(seen) || seen[item])
			return Common::kReadingFailed;
		if (_demo && item != kFlower && item != kBox && item != kMachete && item != kElastics &&
				item != kClips && item != kFunnel)
			return Common::kReadingFailed;
		if (!isChapter5(state.room) && item > kFlashlight && item != kCandles && item != kTube &&
				item != kChips && item != kPill && item != kFunnel && item != kKey)
			return Common::kReadingFailed;
		if ((state.room == kAlley || state.room == kLadder) && item != kAlleyFunnel && item != kSpray)
			return Common::kReadingFailed;
		if (((state.room == kCamp || state.room == kTent) && item > kCigar) ||
				(state.room == kIroningRoom && item > kTiePin))
			return Common::kReadingFailed;
		seen[item] = true;
		state.items.push_back(item);
	}
	if (stream->err() || stream->eos() || state.position.x < 0 || state.position.y < 0 ||
			(uint)state.position.x >= room->width || (uint)state.position.y >= room->height ||
			(state.room == kIroningRoom && state.position.y >= kHeight) || (state.room == kLadder && state.position.y < 632))
		return Common::kReadingFailed;
	_music.stop();
	for (SoundChannel &channel : _ambience)
		channel.stop();
	_footstep.stop();
	_effect.stop();
	_scrollLeft = _scrollRight = false;
	_cursor = -1;
	_state = state;
	_loadedGame = true;
	enter(state.room, state.position, state.facing);
	_camera.x = CLIP<int>(camera, 0, MAX(0, _background.w - kWidth));
	return _error;
}

} // End of namespace Runaway3
} // End of namespace Hollywood

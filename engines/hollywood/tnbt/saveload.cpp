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
#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

static const byte kSaveVersion = 8;

bool NextBigThingEngine::canSaveGameStateCurrently(Common::U32String *) {
	return !_busy && _room.id && _scene->canSave() && !_inventory && !_summary && !_held && !_walk.active();
}

bool NextBigThingEngine::canLoadGameStateCurrently(Common::U32String *) {
	return _choosing || (!_busy && _room.id);
}

bool NextBigThingEngine::copySaveThumbnail(Graphics::Surface &thumbnail) {
	if (!canSaveGameStateCurrently())
		return false;
	drawRoom();
	return createThumbnail(&thumbnail, &_screen);
}

Common::Error NextBigThingEngine::saveGameStream(Common::WriteStream *stream, bool) {
	if (!canSaveGameStateCurrently())
		return Common::kWritingFailed;
	stream->writeByte(kSaveVersion);
	stream->writeUint16LE(_state.room);
	stream->writeSint16LE(_state.position.x);
	stream->writeSint16LE(_state.position.y);
	stream->writeByte(_state.facing);
	stream->writeByte(_state.difficulty);
	stream->write(_state.flags, kFlagCount);
	stream->writeByte(_state.items.size());
	for (byte item : _state.items)
		stream->writeByte(item);
	stream->writeUint16LE(_state.hints);
	stream->writeByte(_state.helpedRooms.size());
	for (uint16 room : _state.helpedRooms)
		stream->writeUint16LE(room);
	_state.statistics.save(*stream);
	for (const Music &music : _musics) {
		stream->writeByte(music.sample());
		stream->writeUint32LE(music.position());
	}
	return stream->err() ? Common::kWritingFailed : Common::kNoError;
}

bool NextBigThingEngine::readGame(Common::SeekableReadStream &stream, SavedGame &game) const {
	if (stream.readByte() != kSaveVersion)
		return false;
	State &state = game.state;
	state.room = stream.readUint16LE();
	state.position.x = stream.readSint16LE();
	state.position.y = stream.readSint16LE();
	state.facing = stream.readByte();
	state.difficulty = (Difficulty)stream.readByte();
	if (stream.read(state.flags, kFlagCount) != kFlagCount || state.facing > 7 || state.difficulty < kEasy ||
			state.difficulty > kHard)
		return false;
	// The second dream has other items than the first one.
	static const byte lastItems[] = {0, kAlienKit, kNoPressPass, kDagger, kSpeech, kCourage, kSteamGun};
	const uint chapter = state.room / 100;
	const Room *descriptor = findRoom(state.room);
	RoomInfo room;
	if (!descriptor || !descriptor->scene.canSave() || !room.load(*descriptor) ||
			(room.hasPlayer && !Common::Rect(room.width, room.height).contains(state.position)))
		return false;
	const byte lastItem = chapter == 5 && state.room >= kOtherElevatorPanel ? (byte)kDreamJacket : lastItems[chapter];
	for (uint count = stream.readByte(); count; --count) {
		const byte item = stream.readByte();
		if (!item || item > lastItem || Common::find(state.items.begin(), state.items.end(), item) != state.items.end())
			return false;
		state.items.push_back(item);
	}
	state.hints = stream.readUint16LE();
	for (uint count = stream.readByte(); count; --count)
		state.helpedRooms.push_back(stream.readUint16LE());
	state.statistics.load(stream);
	for (uint i = 0; i < kMusicCount; ++i) {
		game.pieces[i] = stream.readByte();
		game.positions[i] = stream.readUint32LE();
	}
	return !stream.err() && !stream.eos();
}

bool NextBigThingEngine::resumeGame(const SavedGame &game) {
	closeSummary();
	_state = game.state;
	_held = 0;
	_way = 0;
	// The pictures of the player can be the ones of another chapter.
	_descriptors.clear();
	stopSounds();
	_musics[kLastMusic].stop();
	if (!loadChapter(chapter()))
		return false;
	// The music goes on from where it was.
	for (uint i = 0; i < kMusicCount; ++i)
		_musics[i].setPiece(game.pieces[i], 0, game.positions[i]);
	if (!openRoom(_state.room))
		return false;
	placePlayer(game.state.position, game.state.facing);
	// The animations and the pictures of the player come from their files when they are drawn the first time.
	drawRoom();
	return _error.getCode() == Common::kNoError;
}

Common::Error NextBigThingEngine::loadGameStream(Common::SeekableReadStream *stream) {
	SavedGame game, previous;
	if (!readGame(*stream, game))
		return Common::kReadingFailed;
	const bool playing = _room.id;
	previous.state = _state;
	for (uint i = 0; i < kMusicCount; ++i) {
		previous.pieces[i] = _musics[i].sample();
		previous.positions[i] = _musics[i].position();
	}
	_loadedGame = resumeGame(game);
	if (_loadedGame)
		return Common::kNoError;
	// Some of its files are not there. The game that was going on continues from the same place.
	_error = Common::kNoError;
	if (!playing) {
		stopSounds();
		_state = previous.state;
		_room = RoomInfo();
		_scene = &kScene101.scene;
	} else if (!resumeGame(previous)) {
		fail("Cannot load a scene");
	}
	return Common::kReadingFailed;
}

} // End of namespace NextBigThing
} // End of namespace Hollywood

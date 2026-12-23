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
#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"
#include "engines/metaengine.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/savegame.h"
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {

bool MM2Engine::canLoadGameStateCurrently(Common::U32String *msg) {
	return _views && (!_playSessionActive || _views->_play.isWaitingForKey()) && !hasPendingRestore();
}

bool MM2Engine::canSaveGameStateCurrently(Common::U32String *msg) {
	return _playSessionActive && _views->_play.isWaitingForKey() && !hasPendingRestore();
}

Common::Error MM2Engine::loadGameState(int slot) {
	if (slot != getAutosaveSlot())
		return Engine::loadGameState(slot);
	if (_playSessionActive && _playState.resident.size() > Data::kPlayFacing)
		debug(1, "MM2: Loading autosave from facing %c", _playState.resident[Data::kPlayFacing]);
	Common::ScopedPtr<Common::SeekableReadStream> file(Resources::openSave(getSaveStateName(slot)));
	if (!file)
		return Common::kReadingFailed;
	Common::Error result = loadGameStream(file.get());
	if (result.getCode() == Common::kNoError) {
		ExtendedSavegameHeader header;
		if (::MetaEngine::readSavegameHeader(file.get(), &header))
			setTotalPlayTime(header.playtime);
	}
	return result;
}

Common::Error MM2Engine::loadGameStream(Common::SeekableReadStream *stream) {
	SavePayload save;
	if (!stream || !Resources::readSave(*stream, save))
		return Common::kReadingFailed;
	const Common::Array<byte> &state = save.resident;
	const uint count = READ_LE_UINT16(state.data() + Data::kPartyCount);
	if (state[Data::kCurrentMapId] >= 60 || state[Data::kPlayX] >= 16 || state[Data::kPlayY] >= 16 || count == 0 || count > 8)
		return Common::kReadingFailed;
	const byte mapType = Maps::getPlayMapType(state[Data::kCurrentMapId]);
	const bool outdoor = mapType == 3 || mapType == 4 || mapType == 6;
	if (state[Data::kMapType] != mapType || state[Data::kOutdoors] != (outdoor ? 1 : 0))
		return Common::kReadingFailed;
	const byte facing = state[Data::kPlayFacing];
	if (facing != 'N' && facing != 'E' && facing != 'S' && facing != 'W')
		return Common::kReadingFailed;
	for (uint i = 0; i < count; ++i) {
		if (READ_LE_UINT16(state.data() + Data::kPartyRosterIndices + i * 2) >= 48)
			return Common::kReadingFailed;
	}
	const bool alreadyPending = hasPendingRestore();
	_pendingRestore = Common::move(save);
	if (!_playSessionActive && focusedView() && !alreadyPending)
		_menuLoadInterrupt = true;
	return Common::kNoError;
}

Common::Error MM2Engine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	if (!stream || !canSaveGameStateCurrently() || _playState.resident.size() != SavePayload::kResidentSize)
		return Common::kWritingFailed;
	stream->writeUint32BE(SavePayload::kMagic);
	stream->writeByte(SavePayload::kVersion);
	stream->writeByte(_playState.animationFrame);
	if (stream->write(_playState.resident.data(), SavePayload::kResidentSize) != SavePayload::kResidentSize || stream->err())
		return Common::kWritingFailed;
	stream->writeByte(renderMode() == Common::kRenderCGA ? 1 : 0);
	if (!getScreen() || !getScreen()->writePages(*stream))
		return Common::kWritingFailed;
	return Common::kNoError;
}

} // namespace MM2
} // namespace MM

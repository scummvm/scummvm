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
 */

#include "common/endian.h"
#include "common/savefile.h"
#include "common/stream.h"
#include "common/system.h"
#include "engines/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/dialogs.h"

namespace MM {
namespace MM2 {

static const uint32 kSaveMagic = MKTAG('M', 'M', '2', 'S');
static const byte kSaveVersion = 2;
static const uint kResidentSize = 0x10000;
static const uint kPageWidth = 320, kPageHeight = 200, kPageSize = kPageWidth * kPageHeight;

bool MM2Engine::canSaveGameStateCurrently(Common::U32String *msg) {
	return _playSessionActive && _views->_play.isWaitingForKey() && _pendingSaveState.empty();
}

bool MM2Engine::canLoadGameStateCurrently(Common::U32String *msg) {
	return _views && (!_playSessionActive || _views->_play.isWaitingForKey()) && _pendingSaveState.empty();
}

bool MM2Engine::startPendingMenuLoad() {
	if (!_menuLoadInterrupt || Engine::shouldQuit())
		return false;
	_menuLoadInterrupt = false;
	if (!_spellData.isLoaded())
		_spellData.load();
	return true;
}

Common::Error MM2Engine::loadGameState(int slot) {
	if (slot != getAutosaveSlot())
		return Engine::loadGameState(slot);
	if (_playSessionActive && _playState.resident.size() > 0x3cf)
		debug(1, "MM2: Loading autosave from facing %c", _playState.resident[0x3cf]);
	Common::InSaveFile *file = g_system->getSavefileManager()->openForLoading(getSaveStateName(slot));
	if (!file)
		return Common::kReadingFailed;
	Common::Error result = loadGameStream(file);
	if (result.getCode() == Common::kNoError) {
		ExtendedSavegameHeader header;
		if (::MetaEngine::readSavegameHeader(file, &header))
			setTotalPlayTime(header.playtime);
	}
	delete file;
	return result;
}

Common::Error MM2Engine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	if (!stream || !canSaveGameStateCurrently() || _playState.resident.size() != kResidentSize)
		return Common::kWritingFailed;
	stream->writeUint32BE(kSaveMagic);
	stream->writeByte(kSaveVersion);
	stream->writeByte(_playState.animationFrame);
	if (stream->write(_playState.resident.data(), kResidentSize) != kResidentSize || stream->err())
		return Common::kWritingFailed;
	Graphics::ManagedSurface *screen = g_engine->getScreen();
	if (!screen || screen->w != kPageWidth || screen->h != kPageHeight || screen->format.bytesPerPixel != 1 ||
			_playDisplayPage.w != kPageWidth || _playDisplayPage.h != kPageHeight || _playDisplayPage.format.bytesPerPixel != 1)
		return Common::kWritingFailed;
	stream->writeByte(_renderMode == Common::kRenderCGA ? 1 : 0);
	for (uint page = 0; page < 2; ++page) {
		Graphics::ManagedSurface &surface = page ? _playDisplayPage : *screen;
		for (uint y = 0; y < kPageHeight; ++y)
			if (stream->write(surface.getBasePtr(0, y), kPageWidth) != kPageWidth)
				return Common::kWritingFailed;
	}
	if (stream->err())
		return Common::kWritingFailed;
	return Common::kNoError;
}

Common::Error MM2Engine::loadGameStream(Common::SeekableReadStream *stream) {
	if (!stream || stream->readUint32BE() != kSaveMagic)
		return Common::kReadingFailed;
	const byte version = stream->readByte();
	if (version != 1 && version != kSaveVersion)
		return Common::kReadingFailed;
	const byte frame = stream->readByte();
	Common::Array<byte> state;
	state.resize(kResidentSize);
	if (frame < 1 || frame > 3 || stream->read(state.data(), kResidentSize) != kResidentSize || stream->err())
		return Common::kReadingFailed;
	const uint count = READ_LE_UINT16(state.data() + 0x426);
	if (state[0x392] >= 60 || state[0x393] >= 16 || state[0x394] >= 16 || count == 0 || count > 8)
		return Common::kReadingFailed;
	const byte mapType = Maps::getPlayMapType(state[0x392]);
	const bool outdoor = mapType == 3 || mapType == 4 || mapType == 6;
	if (state[0x39c] != mapType || state[0x39d] != (outdoor ? 1 : 0))
		return Common::kReadingFailed;
	const byte facing = state[0x3cf];
	if (facing != 'N' && facing != 'E' && facing != 'S' && facing != 'W')
		return Common::kReadingFailed;
	for (uint i = 0; i < count; ++i)
		if (READ_LE_UINT16(state.data() + 0x416 + i * 2) >= 48)
			return Common::kReadingFailed;
	Common::Array<byte> pages;
	byte renderMode = 0;
	if (version >= 2) {
		renderMode = stream->readByte();
		if (renderMode > 1)
			return Common::kReadingFailed;
		pages.resize(kPageSize * 2);
		if (stream->read(pages.data(), pages.size()) != pages.size() || stream->err())
			return Common::kReadingFailed;
	}
	const bool alreadyPending = !_pendingSaveState.empty();
	_pendingSaveState = state;
	_pendingSavePages = pages;
	_pendingSaveRenderMode = renderMode;
	_pendingSaveFrame = frame;
	if (!_playSessionActive && focusedView() && !alreadyPending)
		_menuLoadInterrupt = true;
	return Common::kNoError;
}

} // namespace MM2
} // namespace MM

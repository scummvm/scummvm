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


#include "common/savefile.h"
#include "common/serializer.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "graphics/palette.h"
#include "graphics/paletteman.h"
#include "graphics/scaler.h"
#include "graphics/thumbnail.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Savegames: SAVE00.ICE to SAVE99.ICE, the names of the original. The first 1321 bytes are the
// data of the original savegame, so the savegames of the original game can be loaded. They are
// followed by the ScummVM header (description, thumbnail, date, play time) and by the pictures
// made by the code puzzle, which the original writes to tvNN.rik files.

Common::String BlueIceEngine::getSavegameFilename(int slot) {
	return Common::String::format("SAVE%02d.ICE", slot);
}

// The words of the original save are little-endian, and big-endian in the Macintosh release
void BlueIceEngine::syncOriginalWord(Common::Serializer &s, int16 &value) {
	if (isMac())
		s.syncAsSint16BE(value);
	else
		s.syncAsSint16LE(value);
}

// The data of the original savegame, in the original order (original savegame / loadgame).
// pointer: the pointer held when the game menu was opened.
void BlueIceEngine::syncOriginalSave(Common::Serializer &s, int16 &pointer) {
	syncOriginalWord(s, _room);
	syncOriginalWord(s, pointer);
	s.syncBytes(_flags, kFlagCount);
	s.syncBytes(_vars, kVarCount);
	for (int i = 0; i < kInventoryCount; i++)
		syncOriginalWord(s, _inventory[i]);
	s.syncBytes(_roomVisited, kRoomCount);
	s.syncBytes(_menuRooms, kRoomCount);
	s.syncBytes(_save20B, kRoomCount);
	s.syncBytes(_sparkDone, kSparkRoomCount);
	s.syncBytes(_roomDone8, kSparkRoomCount);
	for (int i = 0; i < kSparkRoomCount; i++)
		syncOriginalWord(s, _sparkLoopStart[i]);
	for (int i = 0; i < kSparkRoomCount; i++)
		syncOriginalWord(s, _sparkLoopEnd[i]);
	// The TV screens are numbered from 1
	for (int i = 1; i <= kTvSlotCount; i++)
		syncOriginalWord(s, _tvPicture[i]);
	for (int i = 1; i <= kTvSlotCount; i++)
		syncOriginalWord(s, _tvSlotOn[i]);
	for (int i = 0; i < kMarkerCount; i++)
		syncOriginalWord(s, _mapMarkers[i]);
	for (int i = 0; i < kRoomNameCount; i++)
		s.syncBytes((byte *)_roomNames[i], kRoomNameSize);
}

// Not in the original savegame: the pictures made by the code puzzle, one per room
void BlueIceEngine::syncExtraData(Common::Serializer &s) {
	for (int i = 0; i < kRoomNameCount; i++) {
		byte made = _tvImageMade[i] ? 1 : 0;
		s.syncAsByte(made);
		_tvImageMade[i] = made != 0;
		if (made)
			s.syncBytes(_tvImages[i], kTvPictureSize);
	}
}

// thumbnailSource: the screen to show in the thumbnail, the current screen if nullptr
void BlueIceEngine::writeSavegameHeader(Common::WriteStream *out, const Common::String &desc, const Graphics::Surface *thumbnailSource) {
	out->write(kSavegameSignature, kSavegameSignatureSize + 1);
	out->writeByte(kSavegameVersion);
	out->write(desc.c_str(), desc.size() + 1);

	// The thumbnail shows the screen with the current palette
	byte thumbPalette[256 * 3];
	_system->getPaletteManager()->grabPalette(thumbPalette, 0, 256);
	Graphics::Surface *thumb = new Graphics::Surface();
	if (!thumbnailSource)
		thumbnailSource = &_screen;
	::createThumbnail(thumb, (const byte *)thumbnailSource->getPixels(), kScreenWidth, kScreenHeight, thumbPalette);
	Graphics::saveThumbnail(*out, *thumb);
	thumb->free();
	delete thumb;

	TimeDate td;
	_system->getTimeAndDate(td);
	out->writeSint16LE(td.tm_year + 1900);
	out->writeSint16LE(td.tm_mon + 1);
	out->writeSint16LE(td.tm_mday);
	out->writeSint16LE(td.tm_hour);
	out->writeSint16LE(td.tm_min);
	out->writeUint32LE(getTotalPlayTime() / 1000);
}

// Reads the ScummVM header, after the signature. Returns false if it can't be read.
bool BlueIceEngine::readSavegameHeader(Common::SeekableReadStream *in, SavegameHeader &header, bool skipThumbnail) {
	header.version = 0;
	header.saveName.clear();
	header.thumbnail = nullptr;
	header.saveYear = header.saveMonth = header.saveDay = 0;
	header.saveHour = header.saveMinutes = 0;
	header.playTime = 0;

	header.version = in->readByte();
	if (header.version > kSavegameVersion)
		return false;

	char ch;
	while ((ch = (char)in->readByte()) != '\0' && !in->eos())
		header.saveName += ch;

	if (!Graphics::loadThumbnail(*in, header.thumbnail, skipThumbnail))
		return false;

	header.saveYear = in->readSint16LE();
	header.saveMonth = in->readSint16LE();
	header.saveDay = in->readSint16LE();
	header.saveHour = in->readSint16LE();
	header.saveMinutes = in->readSint16LE();
	header.playTime = in->readUint32LE();
	return !in->err();
}

// Not in the original: the description of the savegames made with the original save button, the
// initial name of the room (rooms 29 to 31 are later states of rooms 10, 14 and 27)
Common::String BlueIceEngine::savegameRoomName() const {
	int16 room = _room;
	if (room == 29)
		room = 10;
	else if (room == 30)
		room = 14;
	else if (room == 31)
		room = 27;
	return Common::String(kInitialRoomNames[room]);
}

bool BlueIceEngine::writeSavegame(int slot, const Common::String &desc, int16 pointer, const Graphics::Surface *thumbnailSource) {
	Common::OutSaveFile *saveFile = _saveFileMan->openForSaving(getSavegameFilename(slot), false);
	if (!saveFile) {
		warning("Can't create savegame slot %d", slot);
		return false;
	}

	Common::Serializer s(nullptr, saveFile);
	syncOriginalSave(s, pointer);

	// Not in the original: the room number is put in front of the description, for debugging.
	// ScummVM can't prefill the description of its save dialog, so when an existing savegame is
	// overwritten, its previous room number is replaced. The autosave slot is left alone: ScummVM
	// checks its description before overwriting it.
	Common::String saveName = desc.empty() ? savegameRoomName() : desc;
	if (slot != kAutosaveSlot) {
		if (saveName.hasPrefix("Room ")) {
			const char *separator = strstr(saveName.c_str(), " : ");
			if (separator)
				saveName = Common::String(separator + 3);
		}
		saveName = Common::String::format("Room %d : %s", _room, saveName.c_str());
	}
	writeSavegameHeader(saveFile, saveName, thumbnailSource);
	syncExtraData(s);

	saveFile->finalize();
	bool ok = !saveFile->err();
	delete saveFile;
	return ok;
}

// Reads a savegame, from the game folder if gameFolderFallback is set and the slot was never
// saved. Savegames of the original game have no ScummVM part: the pictures of the code
// puzzle are then cleared (the original reads them from tvNN.rik files).
bool BlueIceEngine::readSavegame(int slot, int16 &pointer, bool gameFolderFallback) {
	Common::SeekableReadStream *saveFile = _saveFileMan->openForLoading(getSavegameFilename(slot));
	if (!saveFile && gameFolderFallback)
		saveFile = openEither(getSavegameFilename(slot).c_str());
	if (!saveFile) {
		warning("Can't read savegame slot %d", slot);
		return false;
	}
	if (saveFile->size() < kOriginalSaveSize) {
		warning("Savegame slot %d is too short", slot);
		delete saveFile;
		return false;
	}

	Common::Serializer s(saveFile, nullptr);
	syncOriginalSave(s, pointer);

	memset(_tvImageMade, 0, sizeof(_tvImageMade));
	char signature[kSavegameSignatureSize + 1];
	SavegameHeader header;
	if (saveFile->read(signature, sizeof(signature)) == sizeof(signature)
	        && !memcmp(signature, kSavegameSignature, sizeof(signature))
	        && readSavegameHeader(saveFile, header, true)) {
		syncExtraData(s);
		setTotalPlayTime(header.playTime * 1000);
	}

	delete saveFile;
	return true;
}

bool BlueIceEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	return _saveLoadAllowed;
}

bool BlueIceEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	return _saveLoadAllowed;
}

// From the game menu, the pointer held when the menu was opened is saved, and the thumbnail shows the
// screen without the menu buttons
Common::Error BlueIceEngine::saveGameState(int slot, const Common::String &desc, bool isAutosave) {
	bool ok;
	if (_menuHeldPointer != -1)
		ok = writeSavegame(slot, desc, _menuHeldPointer, &_menuScreenCopy);
	else
		ok = writeSavegame(slot, desc, _curPointer);
	return ok ? Common::kNoError : Common::kWritingFailed;
}

// The room is shown again by the main loop, outside of the ScummVM dialog
Common::Error BlueIceEngine::loadGameState(int slot) {
	int16 pointer = _curPointer;
	if (!readSavegame(slot, pointer))
		return Common::kReadingFailed;

	_curPointer = pointer;
	_loadPending = true;
	return Common::kNoError;
}

// Like the original after loadgame: the pointer saved with the game, then the room
void BlueIceEngine::savegameRoomRefresh() {
	_loadPending = false;
	ptrSelectCurrent();
	roomLoad();
	roomDraw();
}

} // End of namespace BlueIce

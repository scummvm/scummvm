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


#include "common/memstream.h"
#include "common/savefile.h"
#include "common/system.h"

#include "engines/metaengine.h"
#include "graphics/thumbnail.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/model/savegame.h"

namespace NGI {

namespace AniGames {

namespace {

// the footer that ScummVM reads for the list of the saves
void writeFooter(Common::OutSaveFile *file, const Common::String &description, bool autosave) {
	const uint headerPos = file->pos();
	ExtendedSavegameHeader header;

	Common::strcpy_s(header.id, "SVMCR");
	header.version = NGI_SAVEGAME_VERSION;

	TimeDate curTime;

	g_system->getTimeAndDate(curTime);
	header.date = ((curTime.tm_mday & 0xFF) << 24) | (((curTime.tm_mon + 1) & 0xFF) << 16) | ((curTime.tm_year + 1900) & 0xFFFF);
	header.time = ((curTime.tm_hour & 0xFF) << 8) | ((curTime.tm_min) & 0xFF);
	header.playtime = g_ngi->getTotalPlayTime() / 1000;

	file->write(header.id, 6);
	file->writeByte(header.version);
	file->writeUint32LE(header.date);
	file->writeUint16LE(header.time);
	file->writeUint32LE(header.playtime);

	const Common::String text(description.c_str(), MIN<uint>(255, description.size()));

	file->writeByte(text.size());
	file->writeString(text);
	file->writeByte(autosave);

	Graphics::saveThumbnail(*file);

	file->writeUint32LE(headerPos);
}

}

// Archive_open (42A080)
SaveHeader makeSaveHeader(const LeoGame &game) {
	SaveHeader header;

	header._leopards = (int32)(int64)(game._leo.total() + 0.5);
	header._month = game._clock->month();
	header._year = game._clock->year();

	return header;
}

// Archive_checkHeader (42A350)
bool readSaveHeader(Common::ReadStream &stream, SaveHeader &header) {
	header._magic0 = stream.readUint32LE();
	header._magic1 = stream.readUint32LE();
	header._reserved = stream.readSint32LE();
	header._leopards = stream.readSint32LE();
	header._month = stream.readSint32LE();
	header._year = stream.readSint32LE();

	return !stream.err() && !stream.eos() && header.valid();
}

void writeSaveHeader(Common::WriteStream &stream, const SaveHeader &header) {
	stream.writeUint32LE(header._magic0);
	stream.writeUint32LE(header._magic1);
	stream.writeSint32LE(header._reserved);
	stream.writeSint32LE(header._leopards);
	stream.writeSint32LE(header._month);
	stream.writeSint32LE(header._year);
}

// Game_saveLoad (4217F0), the save
void writeGame(LeoGame &game, Common::WriteStream &stream) {
	writeSaveHeader(stream, makeSaveHeader(game));
	game.save(stream);
}

// Game_saveLoad (4217F0), the load
bool readGame(LeoGame &game, Common::SeekableReadStream &stream) {
	SaveHeader header;

	if (!readSaveHeader(stream, header))
		return false;

	// the original reads past the end of a cut file; the game as it is now comes back
	Common::MemoryWriteStreamDynamic before(DisposeAfterUse::YES);

	game.save(before);

	if (!game.resetForLoad())
		return false;

	Common::MemoryWriteStreamDynamic fresh(DisposeAfterUse::YES);

	game.save(fresh);

	if (stream.size() - stream.pos() >= (int64)fresh.size()) {
		game.load(stream);

		if (!stream.err() && !stream.eos())
			return true;
	}

	Common::MemoryReadStream kept(before.getData(), before.size());

	game.resetForLoad();
	game.load(kept);

	return false;
}

bool saveToSlot(LeoGame &game, int slot, const Common::String &description, bool autosave) {
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(g_ngi->getSaveStateName(slot)));

	if (!file) {
		warning("AniGames: the saved game %d cannot be written", slot);

		return false;
	}

	writeGame(game, *file);
	writeFooter(file.get(), description, autosave);
	file->finalize();

	return !file->err();
}

bool loadFromSlot(LeoGame &game, int slot) {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(slot)));

	if (!file)
		return false;

	if (!readGame(game, *file))
		return false;

	ExtendedSavegameHeader footer;

	if (MetaEngine::readSavegameHeader(file.get(), &footer))
		g_ngi->setTotalPlayTime(footer.playtime * 1000);

	return true;
}

bool slotHeader(int slot, SaveHeader &header) {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(slot)));

	return file && readSaveHeader(*file, header);
}

Common::String describeGame(const LeoGame &game) {
	return Common::String::format("%d  %s", (int)(int64)(game._leo.total() + 0.5), game._clock->dateText().c_str());
}

} // End of namespace AniGames

} // End of namespace NGI

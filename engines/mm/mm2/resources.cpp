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

#include "common/algorithm.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/str.h"
#include "common/system.h"
#include "common/translation.h"
#include "common/util.h"
#include "engines/engine.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/data/roster.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/resources.h"
#include "mm/mm2/savegame.h"
#include "mm/mm2/utils/lzw.h"

namespace MM {
namespace MM2 {

static const uint16 kStringBankOffsets[] = {0x0000, 0x063c, 0x0f5c, 0x1286, 0x1844};

void Resources::setRenderMode(Common::RenderMode mode) {
	_mode = mode == Common::kRenderCGA ? Common::kRenderCGA : Common::kRenderEGA;
}

bool Resources::readFile(const Common::Path &name, Common::Array<byte> &data, uint32 limit) {
	Common::File file;
	data.clear();
	if (!file.open(name))
		return false;
	const int64 size = file.size();
	if (size < 0 || (size > 0xffffffffU && limit == 0xffffffffU))
		return false;
	data.resize((uint32)(MIN<int64>(size, limit)));
	if (!data.empty() && (file.read(data.data(), data.size()) != data.size() || file.err())) {
		data.clear();
		return false;
	}
	return true;
}

static bool unpackData(const Common::Array<byte> &packed, Common::Array<byte> &data) {
	const uint32 expected = READ_LE_UINT32(packed.data());
	data = decompressLzw(packed.data() + 4, packed.size() - 4);
	return data.size() == expected;
}

bool Resources::readPackedFile(const Common::Path &name, Common::Array<byte> &data) {
	Common::Array<byte> packed;
	data.clear();
	return readFile(name, packed) && packed.size() >= 4 && unpackData(packed, data);
}

bool Resources::loadFont() {
	if (!readFile("mm2.ch", _font) || _font.size() < 128 * Gfx::kTextCellHeight) {
		GUIErrorMessage(_("Could not load the game font MM2.CH"));
		return false;
	}
	return true;
}

bool Resources::loadImage(const char *name, Gfx::ImageResource &image) const {
	Common::Array<byte> data;
	return readImage(name, data) && image.loadData(data.data(), data.size(),
		_mode == Common::kRenderCGA ? Gfx::kImageFormatCGA4 : Gfx::kImageFormatEGA16);
}

void Resources::loadSpells() {
	const uint size = 96 * 2;
	if (_spells.empty() && (!readFile("spells.dat", _spells, size) || _spells.size() != size))
		error("MM2: Could not read spell metadata from spells.dat");
}

bool Resources::readImage(const char *name, Common::Array<byte> &data) const {
	Common::String filename(name);
	filename += _mode == Common::kRenderCGA ? ".4" : ".16";
	return readFile(Common::Path(filename), data) && !data.empty();
}

bool Resources::loadItems() {
	if (!_items.empty())
		return true;
	if (!readFile("items.dat", _items) || _items.size() < Data::kItemCount * Data::kItemRecordSize) {
		_items.clear();
		return false;
	}
	for (uint i = 0; i < Data::kItemCount; ++i)
		_itemPrices[i] = READ_LE_UINT16(_items.data() + i * Data::kItemRecordSize + Data::kDosItemBasePrice);
	return true;
}

bool Resources::decodeStringBank(byte *resident, uint residentSize, byte bank,
		const byte *data, uint dataSize) {
	if (!resident || residentSize < 0x10000 || !data || bank >= ARRAYSIZE(kStringBankOffsets) || kStringBankOffsets[bank] >= dataSize)
		return false;
	const uint available = dataSize - kStringBankOffsets[bank];
	const uint length = MIN<uint>(available, Data::kStringBankSize);
	if (length < Data::kStringBankSize) {
		if (bank != kTempleStrings)
			return false;
		uint terminators = 0;
		for (uint i = 0; i < length; ++i) {
			if (data[kStringBankOffsets[bank] + i] == 1)
				++terminators;
		}
		if (terminators < 72)
			return false;
	}
	for (uint i = 0; i < length; ++i) {
		const byte value = (byte)(data[kStringBankOffsets[bank] + i] + 0x1c);
		resident[Data::kDecodedStringBank + i] = value == 0x1d ? 0 : value;
	}
	WRITE_LE_UINT16(resident + Data::kDecodedStringCursor, 0);
	return true;
}

Common::String Resources::itemName(byte item) {
	if (!loadItems() || item >= _items.size() / Data::kItemRecordSize)
		return Common::String::format("Item %u", item);
	const char *name = reinterpret_cast<const char *>(_items.data() + item * Data::kItemRecordSize);
	return Common::String(name, Common::strnlen(name, Data::kItemRecordSize));
}

bool Resources::loadItemRecords(byte *resident, uint size) {
	const uint bytes = Data::kItemCount * Data::kItemRecordSize;
	if (!resident || size < Data::kItemRecordsOffset + bytes || !loadItems())
		return false;
	Common::copy(_items.begin(), _items.begin() + bytes, resident + Data::kItemRecordsOffset);
	return true;
}

bool Resources::loadMonsterRecords(Common::Array<byte> &records) {
	return readPackedFile("monsters.dat", records) && records.size() >= 256 * 26;
}

bool Resources::loadStringBank(byte *resident, uint size, byte bank) {
	Common::Array<byte> data;
	return readPackedFile("str.dat", data) && decodeStringBank(resident, size, bank, data.data(), data.size());
}

Common::SeekableReadStream *Resources::openSave(const Common::String &name) {
	return g_system->getSavefileManager()->openForLoading(name);
}

bool Resources::readIntroMelody(Common::Array<byte> &data) {
	return readFile("timer.drv", data);
}

bool Resources::readMapEvents(bool outdoor, Common::Array<byte> &data) {
	return readFile(outdoor ? "eventso.dat" : "eventsi.dat", data);
}

bool Resources::readMapFiles(Common::Array<byte> &attributes, Common::Array<byte> &maps) {
	Common::Array<byte> packed;
	attributes.clear();
	maps.clear();
	return readFile("attrib.dat", packed) && packed.size() >= 4 &&
		readFile("map.dat", maps) && !maps.empty() && unpackData(packed, attributes);
}

void Resources::readReplaySeeds(const Common::Path &path, Common::Array<uint16> &seeds) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::FSNode(path).createReadStream());
	if (!stream)
		return;
	while (!stream->eos() && !stream->err()) {
		const Common::String line = stream->readLine();
		if (!line.empty())
			seeds.push_back((uint16)(strtol(line.c_str(), nullptr, 16)));
	}
}

void Resources::readRoster(const Common::String &saveName, Common::Array<byte> &roster, Common::Array<byte> &state) {
	Common::ScopedPtr<Common::SeekableReadStream> save(openSave(saveName));
	if (!save)
		save.reset(openSave("roster.dat"));
	Common::File stock;
	if (!save && !stock.open("roster.dat"))
		return;
	Common::ReadStream *source = save ? save.get() : &stock;
	const uint rosterRead = source->read(roster.data(), roster.size());
	const uint stateRead = source->read(state.data(), state.size());
	if (source->err() || rosterRead != roster.size() || stateRead < state.size() - 1)
		error("MM2: Could not read complete roster %s", save ? "save" : "data");
}

bool Resources::readSave(Common::SeekableReadStream &stream, SavePayload &save) {
	if (stream.readUint32BE() != SavePayload::kMagic)
		return false;
	const byte version = stream.readByte();
	if (version != 1 && version != SavePayload::kVersion)
		return false;
	save.frame = stream.readByte();
	if (save.frame < 1 || save.frame > 3)
		return false;
	save.resident.resize(SavePayload::kResidentSize);
	if (stream.read(save.resident.data(), save.resident.size()) != save.resident.size() || stream.err())
		return false;
	save.pages.clear();
	save.renderMode = 0;
	if (version >= 2) {
		save.renderMode = stream.readByte();
		if (save.renderMode > 1)
			return false;
		save.pages.resize(SavePayload::kPageSize * 2);
		if (stream.read(save.pages.data(), save.pages.size()) != save.pages.size() || stream.err())
			return false;
	}
	return true;
}

bool Resources::readTransferRoster(const Common::Path &name, Common::Array<byte> &roster, Common::Array<byte> &defaults) {
	const Common::String fileName = name.baseName();
	if (fileName.hasSuffixIgnoreCase("-roster.dta")) {
		Common::ScopedPtr<Common::SeekableReadStream> save(openSave(fileName));
		if (!save)
			return false;

		// The automap chunk follows the same 18 records and town bytes as in DOS.
		roster.resize(Roster::kTransferRosterBytes);
		if (save->read(roster.data(), roster.size()) != roster.size() || save->err())
			return false;

		// ScummVM stores a portrait instead of a transfer slot in the last byte.
		for (uint i = 0; i < Roster::kTransferSlotCount; ++i)
			roster[(i + 1) * Roster::kTransferRecordSize - 1] = (byte)i;
	} else if (!readFile(name, roster, Roster::kTransferRosterBytes)) {
		return false;
	}

	readFile("default.dat", defaults, Roster::kDefaultSlotCount * Roster::kRecordSize);
	return true;
}

} // namespace MM2
} // namespace MM

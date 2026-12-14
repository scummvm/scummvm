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

#ifndef MM_MM2_RESOURCES_H
#define MM_MM2_RESOURCES_H

#include "common/array.h"
#include "common/path.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "mm/mm2/data/equipment.h"

namespace Common {
class SeekableReadStream;
}

namespace MM {
namespace MM2 {
namespace Gfx {
class ImageResource;
}

struct SavePayload;

class Resources {
	Common::RenderMode _mode = Common::kRenderEGA;
	Common::Array<byte> _font;
	Common::Array<byte> _spells;
	Common::Array<byte> _items;
	Data::ItemPrices _itemPrices = {};

	static bool readFile(const Common::Path &name, Common::Array<byte> &data, uint32 limit = 0xffffffffU);
	static bool readPackedFile(const Common::Path &name, Common::Array<byte> &data);
	bool loadItems();

public:
	enum StringBank { kCaveStrings, kTavernStrings, kBlacksmithStrings, kControlRoomStrings, kTempleStrings };

	void setRenderMode(Common::RenderMode mode);
	Common::RenderMode renderMode() const { return _mode; }
	bool readImage(const char *name, Common::Array<byte> &data) const;
	bool loadImage(const char *name, Gfx::ImageResource &image) const;
	bool loadFont();
	const byte *font() const { return _font.data(); }
	void loadSpells();
	const Common::Array<byte> &spellMetadata() const { return _spells; }
	Common::String itemName(byte item);
	const Data::ItemPrices &itemPrices() const { return _itemPrices; }
	bool loadItemRecords(byte *resident, uint size);
	static bool loadMonsterRecords(Common::Array<byte> &records);
	static bool decodeStringBank(byte *resident, uint residentSize, byte bank,
			const byte *data, uint dataSize);
	static bool loadStringBank(byte *resident, uint size, byte bank);
	static bool readMapFiles(Common::Array<byte> &attributes, Common::Array<byte> &maps);
	static bool readMapEvents(bool outdoor, Common::Array<byte> &data);
	static bool readIntroMelody(Common::Array<byte> &data);
	static bool readTransferRoster(const Common::Path &name, Common::Array<byte> &roster, Common::Array<byte> &defaults);
	static void readRoster(const Common::String &saveName, Common::Array<byte> &roster, Common::Array<byte> &state);
	static Common::SeekableReadStream *openSave(const Common::String &name);
	static bool readSave(Common::SeekableReadStream &stream, SavePayload &save);
	static void readReplaySeeds(const Common::Path &path, Common::Array<uint16> &seeds);
};

} // namespace MM2
} // namespace MM

#endif

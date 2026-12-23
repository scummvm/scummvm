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

#ifndef MM_MM2_RESOURCES_H
#define MM_MM2_RESOURCES_H

#include "common/array.h"
#include "common/path.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "mm/mm2/data/equipment.h"

namespace Common {

class SeekableReadStream;

} // namespace Common

namespace MM {
namespace MM2 {
namespace Gfx {

class ImageResource;

} // namespace Gfx

struct SavePayload;

class Resources {
public:
	enum StringBank { kCaveStrings, kTavernStrings, kBlacksmithStrings, kControlRoomStrings, kTempleStrings };

	static bool decodeStringBank(byte *resident, uint residentSize, byte bank,
			const byte *data, uint dataSize);

	const byte *font() const { return _font.data(); }

	Common::String itemName(byte item);

	const Data::ItemPrices &itemPrices() const { return _itemPrices; }

	bool loadFont();

	bool loadImage(const char *name, Gfx::ImageResource &image) const;

	bool loadItemRecords(byte *resident, uint size);

	static bool loadMonsterRecords(Common::Array<byte> &records);

	void loadSpells();

	static bool loadStringBank(byte *resident, uint size, byte bank);

	static Common::SeekableReadStream *openSave(const Common::String &name);

	bool readImage(const char *name, Common::Array<byte> &data) const;

	static bool readIntroMelody(Common::Array<byte> &data);

	static bool readMapEvents(bool outdoor, Common::Array<byte> &data);

	static bool readMapFiles(Common::Array<byte> &attributes, Common::Array<byte> &maps);

	static void readReplaySeeds(const Common::Path &path, Common::Array<uint16> &seeds);

	static void readRoster(const Common::String &saveName, Common::Array<byte> &roster, Common::Array<byte> &state);

	static bool readSave(Common::SeekableReadStream &stream, SavePayload &save);

	static bool readTransferRoster(const Common::Path &name, Common::Array<byte> &roster, Common::Array<byte> &defaults);

	Common::RenderMode renderMode() const { return _mode; }

	void setRenderMode(Common::RenderMode mode);

	const Common::Array<byte> &spellMetadata() const { return _spells; }

private:
	Common::RenderMode _mode = Common::kRenderEGA;
	Common::Array<byte> _font;
	Common::Array<byte> _spells;
	Common::Array<byte> _items;
	Data::ItemPrices _itemPrices = {};

	bool loadItems();

	static bool readFile(const Common::Path &name, Common::Array<byte> &data, uint32 limit = 0xffffffffU);

	static bool readPackedFile(const Common::Path &name, Common::Array<byte> &data);
};

} // namespace MM2
} // namespace MM

#endif

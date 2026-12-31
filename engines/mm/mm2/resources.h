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

/**
 * Loads game files and decodes the data shared by the engine and its views.
 */
class Resources {
public:
	/**
	 * Groups of encoded messages copied to resident memory for a service.
	 */
	enum StringBank {
		kCaveStrings,        ///< Cave events and quest messages.
		kTavernStrings,      ///< Tavern orders and news.
		kBlacksmithStrings,  ///< Shop offers and transaction messages.
		kControlRoomStrings, ///< Control Room prompts and responses.
		kTempleStrings       ///< Temple and guild service messages.
	};

	/**
	 * Decode one bank from unpacked string data into resident memory and rewind the string cursor.
	 * Only the temple bank may be short, with at least 72 terminators.
	 */
	static bool decodeStringBank(byte *resident, uint residentSize, byte bank,
			const byte *data, uint dataSize);

	/**
	 * Borrow the loaded font bytes, eight scan lines per glyph.
	 */
	const byte *font() const { return _font.data(); }

	/**
	 * Read a name from the cached item records, falling back to a numbered label if unavailable.
	 */
	Common::String itemName(byte item);

	/**
	 * Return the price table populated when the item records are first loaded.
	 */
	const Data::ItemPrices &itemPrices() const { return _itemPrices; }

	/**
	 * Load MM2.CH and report a GUI error if fewer than 128 complete glyphs are available.
	 */
	bool loadFont();

	/**
	 * Read an image by base name and decode it in the current graphics mode. Return false on read
	 * or decode failure.
	 */
	bool loadImage(const char *name, Gfx::ImageResource &image) const;

	/**
	 * Copy all 256 packed item definitions to their resident offset, rejecting a missing table or
	 * insufficient space.
	 */
	bool loadItemRecords(byte *resident, uint size);

	/**
	 * Unpack monsters.dat into records and check for at least 256 entries of 26 bytes each.
	 */
	static bool loadMonsterRecords(Common::Array<byte> &records);

	/**
	 * Cache the first 192 bytes of spells.dat on demand. A missing or incomplete spell table is fatal.
	 */
	void loadSpells();

	/**
	 * Unpack str.dat and decode the selected string bank into the supplied resident buffer.
	 */
	static bool loadStringBank(byte *resident, uint size, byte bank);

	/**
	 * Open a named save through the save manager. The caller owns the returned stream, which is
	 * null on failure.
	 */
	static Common::SeekableReadStream *openSave(const Common::String &name);

	/**
	 * Append the CGA .4 or EGA .16 suffix to the base name and read the encoded bytes. Reject
	 * empty images.
	 */
	bool readImage(const char *name, Common::Array<byte> &data) const;

	/**
	 * Read the complete timer.drv file for the intro player to interpret.
	 */
	static bool readIntroMelody(Common::Array<byte> &data);

	/**
	 * Read the outdoor or indoor event file into the supplied buffer without decoding individual
	 * map blocks.
	 */
	static bool readMapEvents(bool outdoor, Common::Array<byte> &data);

	/**
	 * Read the raw map data and unpack its separate attribute table. Require a nonempty map file
	 * and the declared attribute size.
	 */
	static bool readMapFiles(Common::Array<byte> &attributes, Common::Array<byte> &maps);

	/**
	 * Append one hexadecimal seed per nonempty line in input order. Leave the list intact if the
	 * file cannot be opened.
	 */
	static void readReplaySeeds(const Common::Path &path, Common::Array<uint16> &seeds);

	/**
	 * Fill the preallocated record and state buffers from the target save, a shared roster.dat
	 * save or the game directory, in that order. Missing files leave defaults intact; only the
	 * final state byte may be absent.
	 */
	static void readRoster(const Common::String &saveName, Common::Array<byte> &roster, Common::Array<byte> &state);

	/**
	 * Read an MM2 save payload, rejecting unsupported versions, invalid animation frames or
	 * incomplete data. Version 1 lacks the display mode and screen pages.
	 */
	static bool readSave(Common::SeekableReadStream &stream, SavePayload &save);

	/**
	 * Read a DOS roster or a ScummVM target's -roster.dta from the save manager.
	 * Convert portrait bytes to transfer slots and ignore automap data for ScummVM rosters.
	 * The default MM2 characters are optional.
	 */
	static bool readTransferRoster(const Common::Path &name, Common::Array<byte> &roster, Common::Array<byte> &defaults);

	/**
	 * Return the format selection used for image filenames and decoding.
	 */
	Common::RenderMode renderMode() const { return _mode; }

	/**
	 * Select CGA only when requested explicitly; use EGA for all other settings.
	 */
	void setRenderMode(Common::RenderMode mode);

	/**
	 * Borrow the cached two-byte spell entries in spell ID order.
	 */
	const Common::Array<byte> &spellMetadata() const { return _spells; }

private:
	Common::RenderMode _mode = Common::kRenderEGA; ///< Selects CGA or EGA resources.
	Common::Array<byte> _font;                     ///< Glyph data retained for the text windows.
	Common::Array<byte> _spells;                   ///< Spell metadata indexed by the game's spell identifiers.
	Common::Array<byte> _items;                    ///< Packed item records used to initialize the game tables.
	Data::ItemPrices _itemPrices = {};             ///< Full-width gold prices indexed by item ID.

	/**
	 * Cache the packed item records and widen their little-endian base prices. Return false if the
	 * table is incomplete.
	 */
	bool loadItems();

	/**
	 * Replace data with at most limit bytes from the named file. Clear the output on read failure.
	 */
	static bool readFile(const Common::Path &name, Common::Array<byte> &data, uint32 limit = 0xffffffffU);

	/**
	 * Decode a length-prefixed LZW file and return whether the output matches its declared byte count.
	 */
	static bool readPackedFile(const Common::Path &name, Common::Array<byte> &data);
};

} // namespace MM2
} // namespace MM

#endif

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

#ifndef TOPGUN_GAMES_READING_READBOOK_H
#define TOPGUN_GAMES_READING_READBOOK_H

#include "common/array.h"
#include "common/file.h"
#include "common/formats/winexe_ne.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/games/scrolltext.h"
#include "topgun/plugin.h"

namespace Topgun {

enum {
	kReadBookFontCount = 4,
	kReadBookHeaderSize = 8,
	kReadBookRecordSize = 0x84,
	kReadBookType = 0x00,
	kReadBookTitle = 0x18,
	kReadBookTextOffset = 0x7C,
	kReadBookTextSize = 0x80,
	kReadBookMaxTextSize = 0xFFFE,
	kReadBookClipboardMargin = 0x400,
	kReadBookClipboardColumns = 72,
	kReadBookPrinterDpi = 300,
	kReadBookPageShortSide = 2330,
	kReadBookPageLongSide = 3358,
	kReadBookPageOffset = 75,
	kReadBookPageMarginPoints = 20,
	kReadBookMaxPrintPages = 5
};

class ReadBookPlugin : public Plugin, public ScrollTextWindow {
public:
	ReadBookPlugin(PluginHost *host, const Common::String &fileName);
	~ReadBookPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	uint16 callFunction(int function, const uint16 *arguments, uint16 count) override;

protected:
	void formatText(ScrollTextContext &context, ScrollTextRect &rect, uint16 flags, const Common::Point &limits) override;

private:
	PluginHost *_host;
	Common::String _fileName;
	Common::NEResources _resources;

	bool _initialized = false;
	Common::File _file;
	uint32 _typeCount = 0;
	uint32 _bookCount = 0;
	Common::Array<byte> _index;
	Common::Array<byte> _text;
	uint32 _textSize = 0;

	// Plug-in state
	void freeCurrentState();

	// Books
	const char *getRecordString(uint32 record, uint32 field) const;
	uint16 readBookInit();
	uint16 readBookTerm();
	void unloadBooks();
	uint16 getType(uint16 index, uint16 stringId);
	uint16 getBookTitle(uint16 typeString, uint16 index, uint16 stringId);
	uint16 loadBook(uint16 typeString, uint16 titleString);
	uint16 readBookCopy();
	uint16 readBookPrint(uint16 resource, uint16 bitmapOnly, uint16 orientation);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_READING_READBOOK_H

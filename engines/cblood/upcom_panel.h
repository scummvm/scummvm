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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_UPCOM_PANEL_H
#define CBLOOD_UPCOM_PANEL_H

#include "cblood/input.h"
#include "cblood/planar.h"
#include "cblood/upcom_script.h"
#include "cblood/upcom_vocabulary.h"
#include "common/endian.h"
#include "common/scummsys.h"
#include "common/span.h"

namespace CBlood {
namespace UpcomPanel {

using UpcomVocabulary::iconOffset;
using UpcomVocabulary::kIconRows;
using UpcomVocabulary::kIconSize;

enum Action {
	kInvalidTable = -2,
	kNoAction = -1,
	kMouth,
	kDeleteWord,
	kDictionary,
	kReplyWord,
	kEnteredWord,
	kScrollBar,
	kScrollBack,
	kScrollForward,
	kExit,
	kTeleportAboard,
	kScriptOption,
	kActionCount
};

enum {
	kActionHeader = 2,
	kActionBytes = 8,
	kActionTableBytes = kActionHeader + kActionCount * kActionBytes,
	kHandler = 4,
	kDisabled = 0x80,
	kTeleportFlags = kActionHeader + kTeleportAboard * kActionBytes + kHandler,
	kColumnPixels = 16,
	kColumnUnits = kColumnPixels / 2,
	kWordsPerColumn = 2,
	kBandBoundary = 45,
	kFirstBase = 2,
	kLastBase = 94,
	kLastScrollBase = kLastBase - kWordsPerColumn,
	kDictionaryColumns = 14,
	kBandStride = (kIconRows + 1) * Planar::kPitch,
	kDictionaryStart = 0x55b8
};

enum {
	kWindowStart = Planar::kWindowTop + Planar::kGroupBytes,
	kWindowGroups = Planar::kGroupsPerRow - 1,
	kBackupPitch = kWindowGroups * Planar::kGroupBytes,
	kBackupRows = Planar::kHeight - Planar::kWindowRow,
	kReplyRows = 91,
	kEntryRows = kBackupRows - kReplyRows,
	kReplyStart = 0x4608,
	kSentenceStart = 0x4658,
	kChamberStart = 0x1af8,
	kChamberRows = 64,
	kChamberPitch = 32,
	kChamberSteps = kChamberRows / 2 - 1,
	kChamberEnd = kChamberStart + (kChamberRows - 1) * Planar::kPitch + kChamberPitch,
	kExitPatchBytes = 58 * 16,
	kOptionIndicator = 23862,
	kRandomIndicator = 24502
};

void flipOptionIndicator(byte *screen);

void applyEffect(void *target, UpcomScript::Effect effect);

void clearOption(byte *screen);

struct ChamberBand {
	int32 source = 0;
	int32 destination = kChamberStart;
	uint16 rowsMinusOne = kChamberRows - 1;
};

bool saveChamber(const byte *screen, uint screenSize, byte *cache, uint cacheSize);

bool clearChamber(
		byte *screen, uint screenSize, const byte *background, uint backgroundSize,
		uint backgroundStride = kChamberPitch);

void beginChamberSweep(ChamberBand &band);

void advanceChamberSweep(ChamberBand &band);

bool drawChamberBand(
		byte *screen, uint screenSize, const byte *cache, uint cacheSize, const ChamberBand &band);

bool scrollBand(byte *screen, uint screenSize, const byte *record, uint recordSize, uint16 shift,
		bool forward, uint band);

bool drawTranslation(byte *screen, uint screenSize, const byte *font, uint fontSize, const byte *text,
		byte foreground, byte background);

bool translateWord(const byte *icons, uint iconSize, const byte *dialogue, uint dialogueSize, uint16 symbol,
		byte &lastText, byte *text, bool &changed);

uint actionOffset(uint action);

uint16 relativeX(const byte *table, uint action, uint16 x);

uint16 scrollBarBase(const byte *table, uint16 x);

void enableTeleport(byte *table, bool enabled);

int hitTest(
		const byte *table, uint tableSize, uint16 handX, uint16 handY, byte &clickLatch, uint16 &x, uint16 &y);

bool updateDictionaryMarker(byte *screen, uint screenSize, byte *initialRows, uint initialSize, uint16 base,
		int32 &oldDestination, uint16 &oldShift);

bool drawMouth(byte *screen, uint screenSize, byte *saved, uint savedSize, const byte *source,
		uint sourceSize, uint rows);

bool scrollDictionary(byte *screen, uint screenSize, byte *initialRows, uint initialSize,
		const byte *records, uint recordSize, uint16 markerBase, uint16 phase, bool forward, int32 &oldDestination,
		uint16 &oldShift);

bool drawSentenceCursor(
		byte *screen, uint screenSize, byte *saved, const byte *cursorRows, uint16 column, int32 &oldDestination);

bool drawSymbol(
		byte *screen, uint screenSize, uint destination, const byte *icons, uint iconSize, byte symbol);

bool drawSymbols(
		byte *screen, uint screenSize, uint destination, const byte *icons, uint iconSize, const byte *symbols);

bool redrawDictionary(byte *screen, uint screenSize, const byte *icons, uint iconSize, uint16 base,
		uint16 &phase, byte &clickLatch);

bool patchExit(byte *backing, uint backingSize, const byte *source, uint sourceSize);

bool patchTeleport(byte *backing, uint backingSize, const byte *cockpit, uint cockpitSize);

void restore(byte *screen, const byte *backing, uint destination, uint source, uint groups, uint rows);

bool restoreEntry(
		byte *screen, uint screenSize, const byte *backing, uint backingSize, const byte *tail, uint tailSize);

} // namespace UpcomPanel

struct UpcomDictionary {
	uint16 base = 0;
	uint16 phase = 0;

	bool scroll(bool forward);
	int symbolAt(uint action, uint16 x, uint16 y, Common::Span<const byte> controls,
			Common::Span<const byte> sentence) const;
};

struct UpcomSentence {
	byte *entered;
	uint size;
	uint16 &cursor;

	bool insert(uint16 panelMode, uint16 wordHeader, uint16 symbol);
	bool erase(byte &clickLatch);
};

struct WordPreview {
	enum Result {
		kInvalid,
		kSame,
		kDrawn
	};

	byte lastWord = 0;
	byte text[Dialogue::kWordLength] = {};

	Result show(uint16 symbol, Common::Span<byte> screen, Common::Span<const byte> icons,
			Common::Span<const byte> dialogue, Common::Span<const byte> font);
};

} // namespace CBlood

#endif

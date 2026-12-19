/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#ifndef CBLOOD_UPCOM_PANEL_H
#define CBLOOD_UPCOM_PANEL_H

#include "common/scummsys.h"
#include "common/endian.h"
#include "cblood/atari_font.h"
#include "cblood/planar.h"

namespace CBlood {
namespace UpcomPanel {

enum {
	kIconRows = 18,
	kIconSize = 2 + kIconRows * 2,
	kDictionaryColumns = 14,
	kBandStride = (kIconRows + 1) * 160,
	kDictionaryStart = 0x55b8
};

inline uint32 iconOffset(uint16 symbol) {
	return 0x100 + uint32(symbol) * kIconSize;
}

struct ChamberBand {
	int32 source = 0;
	int32 destination = 0x1af8;
	uint16 rowsMinusOne = 63;
};

inline bool saveChamber(const byte *screen, uint screenSize, byte *cache, uint cacheSize) {
	if (screenSize < 0x1af8 + 63 * 160 + 32 || cacheSize < 2048) return false;
	for (uint row = 0; row < 64; ++row) memcpy(cache + row * 32, screen + 0x1af8 + row * 160, 32);
	return true;
}

inline bool clearChamber(byte *screen, uint screenSize, const byte *background, uint backgroundSize,
		uint backgroundStride = 32) {
	if (screenSize < 0x1af8 + 63 * 160 + 32 || uint64(backgroundSize) < uint64(63) * backgroundStride + 32) return false;
	for (uint row = 0; row < 64; ++row) memcpy(screen + 0x1af8 + row * 160, background + row * backgroundStride, 32);
	return true;
}

inline void beginChamberSweep(ChamberBand &band) {
	band.source += 0x3e0;
	band.destination += 0x1360;
	band.rowsMinusOne = 1;
}

inline void advanceChamberSweep(ChamberBand &band) {
	band.source -= 32;
	band.destination -= 160;
	band.rowsMinusOne += 2;
}

inline bool drawChamberBand(byte *screen, uint screenSize, const byte *cache, uint cacheSize,
		const ChamberBand &band) {
	const uint rows = uint(band.rowsMinusOne) + 1;
	if (band.source < 0 || band.destination < 0 || uint64(band.source) + uint64(rows) * 32 > cacheSize ||
			uint64(band.destination) + uint64(rows - 1) * 160 + 32 > screenSize) return false;
	for (uint row = 0; row < rows; ++row)
		memcpy(screen + band.destination + row * 160, cache + band.source + row * 32, 32);
	return true;
}

inline void scrollPlane(byte *line, uint16 carry, bool forward) {
	if (forward) {
		for (int column = kDictionaryColumns - 1; column >= 0; --column) {
			byte *word = line + column * 8;
			const uint16 previous = READ_BE_UINT16(word);
			WRITE_BE_UINT16(word, (previous << 1) | carry);
			carry = previous >> 15;
		}
	} else {
		for (int column = 0; column < kDictionaryColumns; ++column) {
			byte *word = line + column * 8;
			const uint16 previous = READ_BE_UINT16(word);
			WRITE_BE_UINT16(word, (previous >> 1) | (carry << 15));
			carry = previous & 1;
		}
	}
}

inline bool scrollBand(byte *screen, uint screenSize, const byte *record, uint recordSize,
		uint16 shift, bool forward, uint band) {
	if (screenSize < 32000 || recordSize < kIconSize || shift < 1 || shift > 16 || band > 1) return false;
	const uint16 header = READ_BE_UINT16(record);
	const uint16 fill = (header >> 4) & 1;
	byte *line = screen + kDictionaryStart + band * kBandStride;
	for (uint row = 0; row < kIconRows; ++row, line += 160) {
		const uint16 pixel = (header & 4) ? fill : (READ_BE_UINT16(record + 2 + row * 2) >> (16 - shift)) & 1;
		scrollPlane(line + 6, (header & 1) ? pixel : fill, forward);
		scrollPlane(line, pixel, forward);
	}
	return true;
}

inline bool drawTranslation(byte *screen, uint screenSize, const byte *font, uint fontSize,
		const byte *text, byte foreground, byte background) {
	if (screenSize < 32000 || fontSize < 256 * 8) return false;
	for (uint row = 0; row < 8; ++row) {
		for (uint column = 0; column < 13; ++column) {
			const byte glyph = font[row * 256 + text[column]];
			const uint destination = (96 + row) * 160 + 104 + (column / 2) * 8 + (column & 1);
			for (uint plane = 0; plane < 4; ++plane) {
				const byte ink = (foreground & (1 << plane)) ? glyph : 0;
				const byte paper = (background & (1 << plane)) ? byte(~glyph) : 0;
				screen[destination + plane * 2] = ink | paper;
			}
		}
	}
	return true;
}

inline bool translateWord(const byte *icons, uint iconSize, const byte *dialogue, uint dialogueSize,
		uint16 symbol, byte &lastText, byte *text, bool &changed) {
	changed = false;
	const uint32 headerOffset = iconOffset(symbol);
	if (headerOffset + 2 > iconSize) return false;
	const uint16 header = READ_BE_UINT16(icons + headerOffset);
	const byte textIndex = header >> 8;
	if ((header & 4) || textIndex == lastText) return true;
	const uint64 source = 0xf31 + uint64(textIndex) * 16;
	if (source + 13 > dialogueSize) return false;
	lastText = textIndex;
	for (uint i = 0; i < 13; ++i) text[i] = dialogue[source + i] ? dialogue[source + i] : ' ';
	changed = true;
	return true;
}

inline bool previewWord(byte *screen, uint screenSize, const byte *icons, uint iconSize,
		const byte *dialogue, uint dialogueSize, uint16 symbol, byte &lastText, byte *text,
		const byte *font, uint fontSize, byte foreground, byte background, bool &changed) {
	if (screenSize < 32000 || fontSize < 256 * 8) return false;
	if (!translateWord(icons, iconSize, dialogue, dialogueSize, symbol, lastText, text, changed)) return false;
	return !changed || drawTranslation(screen, screenSize, font, fontSize, text, foreground, background);
}

inline bool previewWord(byte *screen, uint screenSize, const byte *icons, uint iconSize,
		const byte *dialogue, uint dialogueSize, uint16 symbol, byte &lastText, byte *text,
		byte foreground, byte background, bool &changed) {
	return previewWord(screen, screenSize, icons, iconSize, dialogue, dialogueSize, symbol, lastText,
		text, kAtariFont, sizeof(kAtariFont), foreground, background, changed);
}

inline bool selectPreview(uint action, uint16 x, uint16 y, const byte *table, uint tableSize,
		uint16 base, uint16 phase, const byte *text, uint textSize, uint16 &symbol) {
	if (action < 2 || action > 4 || tableSize <= 2 + action * 8) return false;
	const uint16 relative = (x & 0xff00) | byte(x - table[2 + action * 8]);
	if (action == 2) {
		const uint16 column = uint16(uint16(relative * 2) + phase) >> 4;
		symbol = uint16(base + uint16(column * 2) + (y < 45));
		return true;
	}
	const uint index = (action == 3 ? 16 : 0) + (relative >> 3);
	if (index >= textSize) return false;
	symbol = text[index];
	return true;
}

inline bool previewSelection(uint action, uint16 x, uint16 y, const byte *table, uint tableSize,
		uint16 base, uint16 phase, const byte *sentence, uint sentenceSize,
		byte *screen, uint screenSize, const byte *icons, uint iconSize,
		const byte *dialogue, uint dialogueSize, byte &lastText, byte *text,
		byte foreground, byte background, bool &changed) {
	uint16 symbol;
	if (!selectPreview(action, x, y, table, tableSize, base, phase, sentence, sentenceSize, symbol))
		return false;
	return previewWord(screen, screenSize, icons, iconSize, dialogue, dialogueSize, symbol,
		lastText, text, foreground, background, changed);
}

inline int hitTest(const byte *table, uint tableSize, uint16 handX, uint16 handY,
		byte &clickLatch, uint16 &x, uint16 &y) {
	if (tableSize < 2) return -2;
	const uint count = uint(READ_BE_UINT16(table)) + 1;
	if (count > (tableSize - 2) / 8) return -2;
	x = uint16(handX + 4) >> 1;
	y = handY;
	for (uint i = 0; i < count; ++i) {
		const byte *record = table + 2 + i * 8;
		if (byte(x) >= record[0] && byte(x) <= record[1] &&
			byte(y) >= record[2] && byte(y) <= record[3] && !(record[4] & 0x80))
			return int(i);
	}
	clickLatch = 0;
	return -1;
}

inline void xorMarker(byte *rows, uint stride, uint16 shift) {
	const uint count = shift & 63;
	const uint32 leading = count >= 32 ? 0 : 0xffffffffU >> count;
	const uint32 trailing = count >= 32 ? 0xffffffffU : ~(0x003fffffU >> count);
	const uint16 masks[] = {uint16(leading >> 16), uint16(leading), uint16(trailing >> 16), uint16(trailing)};
	for (uint row = 0; row < 5; ++row)
		for (uint group = 0; group < 4; ++group) {
			byte *word = rows + row * stride + group * 8;
			WRITE_BE_UINT16(word, READ_BE_UINT16(word) ^ masks[group]);
		}
}

inline bool updateDictionaryMarker(byte *screen, uint screenSize, byte *initialRows, uint initialSize,
		uint16 base, int32 &oldDestination, uint16 &oldShift) {
	const uint16 position = uint16(uint16(base + 3) * 3) >> 1;
	const uint16 shift = position & 15;
	const uint destination = 0x782e + ((position & 0xf0) >> 1);
	if (destination < 8 || uint64(destination) + 4 * 160 + 18 > screenSize) return false;
	if (oldDestination == int32(destination) && oldShift == shift) return true;
	if (oldDestination < 0) {
		if (initialSize < 130) return false;
		xorMarker(initialRows, 26, oldShift);
	} else {
		if (oldDestination < 8 || uint64(oldDestination) + 4 * 160 + 18 > screenSize) return false;
		xorMarker(screen + oldDestination - 8, 160, oldShift);
	}
	oldDestination = destination;
	oldShift = shift;
	xorMarker(screen + destination - 8, 160, shift);
	return true;
}

inline bool drawMouth(byte *screen, uint screenSize, byte *saved, uint savedSize,
		const byte *source, uint sourceSize, uint rows) {
	const uint destination = 0x4328;
	if (!rows || uint64(destination) + uint64(rows - 1) * 160 + 24 > screenSize ||
		uint64(rows) * 24 > savedSize || uint64(rows) * 16 > sourceSize) return false;
	Planar::mergeRows(screen, saved, source, destination, rows, 0);
	return true;
}

inline bool scrollDictionary(byte *screen, uint screenSize, byte *initialRows, uint initialSize,
		const byte *records, uint recordSize, uint16 markerBase, uint16 phase, bool forward,
		int32 &oldDestination, uint16 &oldShift) {
	const uint offset = forward ? kDictionaryColumns * 2 * kIconSize : 0;
	if (phase >= 16 || recordSize < offset + 2 * kIconSize || screenSize < 32000) return false;
	if (!updateDictionaryMarker(screen, screenSize, initialRows, initialSize, markerBase, oldDestination, oldShift))
		return false;
	return scrollBand(screen, screenSize, records + offset, recordSize - offset, phase + 1, forward, 0) &&
		scrollBand(screen, screenSize, records + offset + kIconSize, recordSize - offset - kIconSize, phase + 1, forward, 1);
}

inline bool insertWord(byte *entered, uint size, uint16 &cursor, uint16 panelMode,
		uint16 wordHeader, uint16 symbol) {
	if (size < 9 || panelMode || (wordHeader & 5)) return false;
	uint slot = cursor < 8 ? cursor : 7;
	if (cursor < 8)
		for (int i = 7; i >= int(slot); --i) entered[i + 1] = entered[i];
	entered[slot] = byte(symbol);
	cursor = slot + 1;
	return true;
}

inline bool deleteWord(byte *entered, uint size, uint16 &cursor, byte &clickLatch) {
	if (!(clickLatch & 2)) { clickLatch = 0; return false; }
	if (size < 10 || cursor > 8) return false;
	uint16 index = uint16(cursor - 1);
	if (int16(index) < 0) index = 0;
	entered[8] = entered[9] = 0;
	cursor = index;
	for (; index < 8; ++index) entered[index] = entered[index + 1];
	return true;
}

inline bool drawSentenceCursor(byte *screen, uint screenSize, byte *saved, const byte *cursorRows,
		uint16 column, int32 &oldDestination) {
	const uint destination = 0x5190 + (column > 7 ? 7 : column) * 8;
	if (uint64(destination) + 6 * 160 + 24 > screenSize ||
		(oldDestination >= 0 && uint64(oldDestination) + 6 * 160 + 24 > screenSize)) return false;
	if (oldDestination >= 0)
		for (uint row = 0; row < 7; ++row)
			memcpy(screen + oldDestination + row * 160, saved + row * 24, 24);
	oldDestination = destination;
	Planar::mergeRows(screen, saved, cursorRows, destination, 7, 0);
	return true;
}

inline bool drawSymbol(byte *screen, uint screenSize, uint destination,
		const byte *icons, uint iconSize, byte symbol) {
	const uint source = iconOffset(symbol) + 2;
	if (destination < 160 || uint64(destination) + kIconRows * 160 + 8 > screenSize ||
		source + kIconRows * 2 > iconSize) return false;
	memset(screen + destination - 160, 0, 8);
	for (uint row = 0; row < kIconRows; ++row) {
		byte *line = screen + destination + row * 160;
		memcpy(line, icons + source + row * 2, 2);
		memset(line + 2, 0, 6);
	}
	memset(screen + destination + kIconRows * 160, 0, 8);
	return true;
}

inline bool drawSymbols(byte *screen, uint screenSize, uint destination,
		const byte *icons, uint iconSize, const byte *symbols) {
	if (destination < 160 || uint64(destination) + kIconRows * 160 + 64 > screenSize) return false;
	for (uint column = 0; column < 8; ++column)
		if (!drawSymbol(screen, screenSize, destination + column * 8, icons, iconSize, symbols[column])) return false;
	return true;
}

inline bool redrawDictionary(byte *screen, uint screenSize, const byte *icons, uint iconSize,
		uint16 base, uint16 &phase, byte &clickLatch) {
	const uint32 first = iconOffset(base);
	const uint last = kDictionaryStart + (kDictionaryColumns - 1) * 8 + kBandStride + kIconRows * 160;
	if (first + kDictionaryColumns * 2 * kIconSize > iconSize || screenSize < last + 8) return false;
	phase = 0;
	for (uint column = 0; column < kDictionaryColumns; ++column) {
		const uint destination = kDictionaryStart + column * 8;
		memset(screen + destination - 160, 0, 8);
		for (uint band = 0; band < 2; ++band) {
			const byte *record = icons + first + (column * 2 + band) * kIconSize;
			const uint16 flags = READ_BE_UINT16(record);
			const uint start = destination + band * kBandStride;
			for (uint row = 0; row < kIconRows; ++row) {
				byte *target = screen + start + row * 160;
				const uint16 glyph = (flags & 4) ? 0 : READ_BE_UINT16(record + 2 + row * 2);
				WRITE_BE_UINT16(target, glyph);
				WRITE_BE_UINT16(target + 2, 0);
				WRITE_BE_UINT16(target + 4, 0);
				WRITE_BE_UINT16(target + 6, flags & 1 ? glyph : 0);
			}
			if (!band) memset(screen + start + kIconRows * 160, 0, 8);
		}
	}
	memset(screen + last, 0, 8);
	clickLatch = 0;
	return true;
}

inline bool patchExit(byte *backing, uint backingSize, const byte *source, uint sourceSize) {
	const uint width = 16, rows = 58, destination = 0x19e8, stride = 152;
	if (sourceSize < width * rows || backingSize < destination + (rows - 1) * stride + width) return false;
	for (uint row = 0; row < rows; ++row)
		memcpy(backing + destination + row * stride, source + row * width, width);
	return true;
}

inline bool patchTeleport(byte *backing, uint backingSize, const byte *cockpit, uint cockpitSize) {
	const uint width = 32, rows = 64, destination = 0x10b0, stride = 152, source = 0x1af8;
	if (cockpitSize < source + (rows - 1) * 160 + width || backingSize < destination + (rows - 1) * stride + width) return false;
	for (uint row = 0; row < rows; ++row)
		memcpy(backing + destination + row * stride, cockpit + source + row * 160, width);
	return true;
}

inline void restore(byte *screen, const byte *backing, uint destination, uint source,
		uint groups, uint rows) {
	const uint width = groups * 8;
	for (uint row = 0; row < rows; ++row)
		memcpy(screen + destination + row * 160, backing + source + row * width, width);
}

inline bool restoreEntry(byte *screen, uint screenSize, const byte *backing, uint backingSize,
		const byte *tail, uint tailSize) {
	const uint width = 152, rows = 94, source = 0x3608, destination = 0x4248;
	if (backingSize < source + rows * width || tailSize < width ||
			screenSize < destination + rows * 160 + width) return false;
	restore(screen, backing, destination, source, 19, rows);
	memcpy(screen + destination + rows * 160, tail, width);
	return true;
}

} // namespace UpcomPanel
} // namespace CBlood
#endif

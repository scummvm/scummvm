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

#include "cblood/planar.h"
#include "cblood/upcom_panel.h"
#include "graphics/fonts/ataristfont.h"

namespace CBlood {
namespace UpcomPanel {

void flipOptionIndicator(byte *screen) {
	screen[kOptionIndicator] ^= 1;
}

void applyEffect(void *target, UpcomScript::Effect effect) {
	byte *screen = static_cast<byte *>(target);
	switch (effect) {
	case UpcomScript::kToggleRandom:
		screen[kRandomIndicator] ^= 1;
		break;
	case UpcomScript::kSetOption:
		screen[kOptionIndicator] |= 1;
		break;
	}
}

void clearOption(byte *screen) {
	byte *indicator = screen + kOptionIndicator;
	WRITE_BE_UINT16(indicator, READ_BE_UINT16(indicator) & 0x007e);
}

bool saveChamber(const byte *screen, uint screenSize, byte *cache, uint cacheSize) {
	if (screenSize < kChamberEnd || cacheSize < kChamberRows * kChamberPitch)
		return false;

	for (uint row = 0; row < kChamberRows; ++row)
		memcpy(cache + row * kChamberPitch, screen + kChamberStart + row * Planar::kPitch, kChamberPitch);

	return true;
}

bool clearChamber(
		byte *screen, uint screenSize, const byte *background, uint backgroundSize, uint backgroundStride) {
	if (screenSize < kChamberEnd ||
			(uint64)backgroundSize < (uint64)(kChamberRows - 1) * backgroundStride + kChamberPitch)
		return false;

	for (uint row = 0; row < kChamberRows; ++row)
		memcpy(screen + kChamberStart + row * Planar::kPitch, background + row * backgroundStride, kChamberPitch);

	return true;
}

void beginChamberSweep(ChamberBand &band) {
	band.source += kChamberSteps * kChamberPitch;
	band.destination += kChamberSteps * Planar::kPitch;
	band.rowsMinusOne = 1;
}

void advanceChamberSweep(ChamberBand &band) {
	band.source -= kChamberPitch;
	band.destination -= Planar::kPitch;
	band.rowsMinusOne += 2;
}

bool drawChamberBand(
		byte *screen, uint screenSize, const byte *cache, uint cacheSize, const ChamberBand &band) {
	const uint rows = (uint)band.rowsMinusOne + 1;

	if (band.source < 0 || band.destination < 0 ||
			(uint64)band.source + (uint64)rows * kChamberPitch > cacheSize ||
			(uint64)band.destination + (uint64)(rows - 1) * Planar::kPitch + kChamberPitch > screenSize)
		return false;

	for (uint row = 0; row < rows; ++row)
		memcpy(screen + band.destination + row * Planar::kPitch,
				cache + band.source + row * kChamberPitch, kChamberPitch);

	return true;
}

static void scrollPlane(byte *line, uint16 carry, bool forward) {
	if (forward) {
		for (int column = kDictionaryColumns - 1; column >= 0; --column) {
			byte *word = line + column * Planar::kGroupBytes;
			const uint16 previous = READ_BE_UINT16(word);
			WRITE_BE_UINT16(word, (previous << 1) | carry);
			carry = previous >> 15;
		}
	} else {
		for (int column = 0; column < kDictionaryColumns; ++column) {
			byte *word = line + column * Planar::kGroupBytes;
			const uint16 previous = READ_BE_UINT16(word);
			WRITE_BE_UINT16(word, (previous >> 1) | (carry << 15));
			carry = previous & 1;
		}
	}
}

bool scrollBand(byte *screen, uint screenSize, const byte *record, uint recordSize, uint16 shift,
		bool forward, uint band) {
	if (screenSize < Planar::kScreenBytes || recordSize < kIconSize || shift < 1 || shift > 16 || band > 1)
		return false;

	const uint16 header = READ_BE_UINT16(record);
	const uint16 fill = (header >> 4) & 1;
	byte *line = screen + kDictionaryStart + band * kBandStride;

	for (uint row = 0; row < kIconRows; ++row, line += 160) {
		const uint16 pixel = (header & UpcomVocabulary::kBlank)
				? fill : (READ_BE_UINT16(record + 2 + row * 2) >> (16 - shift)) & 1;
		scrollPlane(line + 6, (header & UpcomVocabulary::kHidden) ? pixel : fill, forward);
		scrollPlane(line, pixel, forward);
	}

	return true;
}

bool drawTranslation(byte *screen, uint screenSize, const byte *font, uint fontSize, const byte *text,
		byte foreground, byte background) {
	if (screenSize < Planar::kScreenBytes || fontSize < sizeof(Graphics::AtariSTFont::kFontData))
		return false;

	for (uint row = 0; row < Graphics::AtariSTFont::kHeight; ++row) {
		for (uint column = 0; column < Dialogue::kWordLength; ++column) {
			const byte glyph = font[row * Graphics::AtariSTFont::kGlyphCount + text[column]];
			const uint destination = (96 + row) * Planar::kPitch + 104 + (column / 2) * 8 + (column & 1);

			for (uint plane = 0; plane < 4; ++plane) {
				const byte ink = (foreground & (1 << plane)) ? glyph : 0;
				const byte paper = (background & (1 << plane)) ? (byte)(~glyph) : 0;
				screen[destination + plane * 2] = ink | paper;
			}
		}
	}

	return true;
}

bool translateWord(const byte *icons, uint iconSize, const byte *dialogue, uint dialogueSize, uint16 symbol,
		byte &lastText, byte *text, bool &changed) {
	changed = false;
	uint16 header;
	if (!UpcomVocabulary::readHeader(icons, iconSize, symbol, header))
		return false;

	const byte textIndex = header >> 8;

	if ((header & UpcomVocabulary::kBlank) || textIndex == lastText)
		return true;

	const uint64 source = Dialogue::kActiveWords + 1 + (uint64)textIndex * Dialogue::kWordStride;

	if (source + Dialogue::kWordLength > dialogueSize)
		return false;

	lastText = textIndex;

	for (uint i = 0; i < Dialogue::kWordLength; ++i)
		text[i] = dialogue[source + i] ? dialogue[source + i] : ' ';

	changed = true;
	return true;
}

uint actionOffset(uint action) {
	return kActionHeader + action * kActionBytes;
}

uint16 relativeX(const byte *table, uint action, uint16 x) {
	return (x & 0xff00) | (byte)(x - table[actionOffset(action)]);
}

uint16 scrollBarBase(const byte *table, uint16 x) {
	const int16 distance = (int16)(relativeX(table, kScrollBar, x) - kColumnUnits);
	if (distance < 0)
		return kFirstBase;

	const uint16 offset = (uint16)((uint16)(distance * 2) / 3 * kWordsPerColumn);
	return (offset > kLastScrollBase ? (uint16)kLastScrollBase : offset) + kFirstBase;
}

void enableTeleport(byte *table, bool enabled) {
	if (enabled)
		table[kTeleportFlags] &= ~kDisabled;
	else
		table[kTeleportFlags] |= kDisabled;
}

int hitTest(
		const byte *table, uint tableSize, uint16 handX, uint16 handY, byte &clickLatch, uint16 &x, uint16 &y) {
	if (tableSize < kActionHeader)
		return kInvalidTable;

	const uint count = (uint)READ_BE_UINT16(table) + 1;

	if (count > (tableSize - kActionHeader) / kActionBytes)
		return kInvalidTable;

	x = (uint16)(handX + 4) >> 1;
	y = handY;

	for (uint i = 0; i < count; ++i) {
		const byte *record = table + actionOffset(i);
		if ((byte)x >= record[0] && (byte)x <= record[1] && (byte)y >= record[2] && (byte)y <= record[3] &&
				!(record[kHandler] & kDisabled))
			return (int)i;
	}

	clickLatch = 0;
	return kNoAction;
}

static void xorMarker(byte *rows, uint stride, uint16 shift) {
	const uint count = shift & 63;
	const uint32 leading = count >= 32 ? 0 : 0xffffffffU >> count;
	const uint32 trailing = count >= 32 ? 0xffffffffU : ~(0x003fffffU >> count);
	const uint16 masks[] = {(uint16)(leading >> 16), (uint16)leading, (uint16)(trailing >> 16), (uint16)trailing};

	for (uint row = 0; row < 5; ++row)
		for (uint group = 0; group < 4; ++group) {
			byte *word = rows + row * stride + group * Planar::kGroupBytes;
			WRITE_BE_UINT16(word, READ_BE_UINT16(word) ^ masks[group]);
		}
}

bool updateDictionaryMarker(byte *screen, uint screenSize, byte *initialRows, uint initialSize, uint16 base,
		int32 &oldDestination, uint16 &oldShift) {
	const uint16 position = (uint16)((uint16)(base + 3) * 3) >> 1;
	const uint16 shift = position & 15;
	const uint destination = 0x782e + ((position & 0xf0) >> 1);

	if (destination < 8 || (uint64)destination + 4 * Planar::kPitch + 18 > screenSize)
		return false;

	if (oldDestination == (int32)destination && oldShift == shift)
		return true;

	if (oldDestination < 0) {
		if (initialSize < 130)
			return false;

		xorMarker(initialRows, 26, oldShift);
	} else {
		if (oldDestination < 8 || (uint64)oldDestination + 4 * Planar::kPitch + 18 > screenSize)
			return false;

		xorMarker(screen + oldDestination - 8, Planar::kPitch, oldShift);
	}

	oldDestination = destination;
	oldShift = shift;
	xorMarker(screen + destination - 8, Planar::kPitch, shift);

	return true;
}

bool drawMouth(byte *screen, uint screenSize, byte *saved, uint savedSize, const byte *source,
		uint sourceSize, uint rows) {
	const uint destination = 0x4328;

	if (!rows ||
			(uint64)destination + (uint64)(rows - 1) * Planar::kPitch + 24 > screenSize ||
			(uint64)rows * 24 > savedSize || (uint64)rows * 16 > sourceSize)
		return false;

	Planar::mergeRows(screen, saved, source, destination, rows, 0);
	return true;
}

bool scrollDictionary(byte *screen, uint screenSize, byte *initialRows, uint initialSize,
		const byte *records, uint recordSize, uint16 markerBase, uint16 phase, bool forward, int32 &oldDestination,
		uint16 &oldShift) {
	const uint offset = forward ? kDictionaryColumns * 2 * kIconSize : 0;

	if (phase >= 16 || recordSize < offset + 2 * kIconSize || screenSize < Planar::kScreenBytes)
		return false;

	if (!updateDictionaryMarker(
				screen, screenSize, initialRows, initialSize, markerBase, oldDestination, oldShift))
		return false;

	return scrollBand(screen, screenSize, records + offset, recordSize - offset, phase + 1, forward, 0) &&
			scrollBand(screen, screenSize, records + offset + kIconSize, recordSize - offset - kIconSize, phase + 1,
					forward, 1);
}

bool drawSentenceCursor(
		byte *screen, uint screenSize, byte *saved, const byte *cursorRows, uint16 column, int32 &oldDestination) {
	const uint destination = 0x5190 + (column > 7 ? 7 : column) * Planar::kGroupBytes;

	if ((uint64)destination + 6 * Planar::kPitch + 24 > screenSize ||
			(oldDestination >= 0 && (uint64)oldDestination + 6 * Planar::kPitch + 24 > screenSize))
		return false;

	if (oldDestination >= 0)
		for (uint row = 0; row < 7; ++row)
			memcpy(screen + oldDestination + row * Planar::kPitch, saved + row * 24, 24);

	oldDestination = destination;
	Planar::mergeRows(screen, saved, cursorRows, destination, 7, 0);
	return true;
}

bool drawSymbol(
		byte *screen, uint screenSize, uint destination, const byte *icons, uint iconSize, byte symbol) {
	const uint source = iconOffset(symbol) + 2;

	if (destination < Planar::kPitch ||
			(uint64)destination + kIconRows * Planar::kPitch + Planar::kGroupBytes > screenSize ||
			source + kIconRows * 2 > iconSize)
		return false;

	memset(screen + destination - Planar::kPitch, 0, 8);

	for (uint row = 0; row < kIconRows; ++row) {
		byte *line = screen + destination + row * Planar::kPitch;
		memcpy(line, icons + source + row * 2, 2);
		memset(line + 2, 0, 6);
	}

	memset(screen + destination + kIconRows * Planar::kPitch, 0, 8);
	return true;
}

bool drawSymbols(
		byte *screen, uint screenSize, uint destination, const byte *icons, uint iconSize, const byte *symbols) {
	if (destination < Planar::kPitch || (uint64)destination + kIconRows * Planar::kPitch + 64 > screenSize)
		return false;

	for (uint column = 0; column < 8; ++column)
		if (!drawSymbol(screen, screenSize, destination + column * Planar::kGroupBytes,
				icons, iconSize, symbols[column]))
			return false;

	return true;
}

bool redrawDictionary(byte *screen, uint screenSize, const byte *icons, uint iconSize, uint16 base,
		uint16 &phase, byte &clickLatch) {
	const uint32 first = iconOffset(base);
	const uint last = kDictionaryStart + (kDictionaryColumns - 1) * Planar::kGroupBytes +
			kBandStride + kIconRows * Planar::kPitch;

	if (first + kDictionaryColumns * 2 * kIconSize > iconSize || screenSize < last + 8)
		return false;

	phase = 0;

	for (uint column = 0; column < kDictionaryColumns; ++column) {
		const uint destination = kDictionaryStart + column * Planar::kGroupBytes;
		memset(screen + destination - Planar::kPitch, 0, 8);

		for (uint band = 0; band < 2; ++band) {
			const byte *record = icons + first + (column * 2 + band) * kIconSize;
			const uint16 flags = READ_BE_UINT16(record);
			const uint start = destination + band * kBandStride;

			for (uint row = 0; row < kIconRows; ++row) {
				byte *target = screen + start + row * Planar::kPitch;
				const uint16 glyph = (flags & UpcomVocabulary::kBlank) ? 0 : READ_BE_UINT16(record + 2 + row * 2);
				WRITE_BE_UINT16(target, glyph);
				WRITE_BE_UINT16(target + 2, 0);
				WRITE_BE_UINT16(target + 4, 0);
				WRITE_BE_UINT16(target + 6, flags & UpcomVocabulary::kHidden ? glyph : 0);
			}

			if (!band)
				memset(screen + start + kIconRows * Planar::kPitch, 0, 8);
		}
	}

	memset(screen + last, 0, 8);
	clickLatch = 0;
	return true;
}

bool patchExit(byte *backing, uint backingSize, const byte *source, uint sourceSize) {
	const uint width = 16, rows = 58, destination = 0x19e8, stride = kBackupPitch;

	if (sourceSize < width * rows || backingSize < destination + (rows - 1) * stride + width)
		return false;

	for (uint row = 0; row < rows; ++row)
		memcpy(backing + destination + row * stride, source + row * width, width);

	return true;
}

bool patchTeleport(byte *backing, uint backingSize, const byte *cockpit, uint cockpitSize) {
	const uint width = kChamberPitch, rows = kChamberRows, destination = 0x10b0;
	const uint stride = kBackupPitch, source = kChamberStart;

	if (cockpitSize < source + (rows - 1) * Planar::kPitch + width ||
			backingSize < destination + (rows - 1) * stride + width)
		return false;

	for (uint row = 0; row < rows; ++row)
		memcpy(backing + destination + row * stride, cockpit + source + row * Planar::kPitch, width);

	return true;
}

void restore(byte *screen, const byte *backing, uint destination, uint source, uint groups, uint rows) {
	const uint width = groups * Planar::kGroupBytes;

	for (uint row = 0; row < rows; ++row)
		memcpy(screen + destination + row * Planar::kPitch, backing + source + row * width, width);
}

bool restoreEntry(
		byte *screen, uint screenSize, const byte *backing, uint backingSize, const byte *tail, uint tailSize) {
	const uint width = kBackupPitch, rows = kEntryRows, source = kReplyRows * width;
	const uint destination = kWindowStart + kReplyRows * Planar::kPitch;

	if (backingSize < source + rows * width || tailSize < width ||
			screenSize < destination + rows * Planar::kPitch + width)
		return false;

	restore(screen, backing, destination, source, kWindowGroups, rows);
	memcpy(screen + destination + rows * Planar::kPitch, tail, width);
	return true;
}

} // namespace UpcomPanel

bool UpcomDictionary::scroll(bool forward) {
	uint16 nextBase = base;
	uint16 nextPhase;

	if (forward) {
		if (nextBase == UpcomPanel::kLastBase)
			return false;

		nextPhase = (phase + 1) % UpcomPanel::kColumnPixels;

		if (!nextPhase) {
			nextBase += UpcomPanel::kWordsPerColumn;
			if (nextBase > UpcomPanel::kLastScrollBase)
				return false;
		}
	} else {
		nextPhase = phase - 1;

		if (!phase) {
			nextPhase = UpcomPanel::kColumnPixels - 1;
			nextBase -= UpcomPanel::kWordsPerColumn;

			if ((int16)nextBase < UpcomPanel::kFirstBase)
				return false;
		}
	}

	base = nextBase;
	phase = nextPhase;
	return true;
}

int UpcomDictionary::symbolAt(uint action, uint16 x, uint16 y, Common::Span<const byte> controls,
		Common::Span<const byte> sentence) const {
	using namespace UpcomPanel;

	if (action < kDictionary || action > kEnteredWord || controls.size() <= actionOffset(action))
		return -1;

	const uint16 relative = relativeX(controls.data(), action, x);
	if (action == kDictionary) {
		const uint16 column = (uint16)(relative * 2 + phase) / kColumnPixels;
		return (uint16)(base + column * kWordsPerColumn + (y < kBandBoundary));
	}

	const uint row = action == kReplyWord ? UpcomScript::kTextBytes : 0;
	const uint index = row + relative / kColumnUnits;
	return index < sentence.size() ? sentence.data()[index] : -1;
}

bool UpcomSentence::insert(uint16 panelMode, uint16 wordHeader, uint16 symbol) {
	const uint slots = UpcomScript::kRowSlots;
	if (size < slots + 1 || panelMode || (wordHeader & (UpcomVocabulary::kHidden | UpcomVocabulary::kBlank)))
		return false;

	const uint slot = cursor < slots ? cursor : slots - 1;

	if (cursor < slots) {
		for (int i = slots - 1; i >= (int)slot; --i)
			entered[i + 1] = entered[i];
	}

	entered[slot] = (byte)symbol;
	cursor = slot + 1;
	return true;
}

bool UpcomSentence::erase(byte &clickLatch) {
	if (!(clickLatch & kHandLeft)) {
		clickLatch = 0;
		return false;
	}

	const uint slots = UpcomScript::kRowSlots;
	if (size < slots + 2 || cursor > slots)
		return false;

	uint16 index = (uint16)(cursor - 1);

	if ((int16)index < 0)
		index = 0;

	entered[slots] = entered[slots + 1] = 0;
	cursor = index;

	for (; index < slots; ++index)
		entered[index] = entered[index + 1];

	return true;
}

WordPreview::Result WordPreview::show(uint16 symbol, Common::Span<byte> screen, Common::Span<const byte> icons,
		Common::Span<const byte> dialogue, Common::Span<const byte> font) {
	if (screen.size() < Planar::kScreenBytes || font.size() < sizeof(Graphics::AtariSTFont::kFontData))
		return kInvalid;

	bool changed = false;
	if (!UpcomPanel::translateWord(icons.data(), icons.size(), dialogue.data(), dialogue.size(),
			symbol, lastWord, text, changed))
		return kInvalid;

	if (!changed)
		return kSame;

	if (!UpcomPanel::drawTranslation(screen.data(), screen.size(), font.data(), font.size(), text, 15, 0))
		return kInvalid;

	return kDrawn;
}

} // namespace CBlood

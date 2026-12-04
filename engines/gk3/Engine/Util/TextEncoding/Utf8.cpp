/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/Engine/Util/TextEncoding/TextEncode.h"

#include "common/str-enc.h"
#include "common/ustr.h"

namespace GK3 {

namespace {
bool IsContinuationByte(uint8_t b) {
	return (b & 0xC0) == 0x80;
}

// Decodes the sequence at "it". Returns the sequence's byte count and its code point, or 0 if the sequence is invalid
// (bad lead byte, truncated, bad continuation byte, overlong, surrogate, or beyond U+10FFFF).
int DecodeSequence(const char *it, const char *end, uint32_t &codePoint) {
	const uint8_t lead = static_cast<uint8_t>(*it);
	const size_t available = static_cast<size_t>(end - it);
	if (lead < 0x80) {
		codePoint = lead;
		return 1;
	}

	int length = 0;
	uint32_t cp = 0;
	uint32_t minValue = 0;
	if ((lead & 0xE0) == 0xC0) {
		length = 2;
		cp = lead & 0x1F;
		minValue = 0x80;
	} else if ((lead & 0xF0) == 0xE0) {
		length = 3;
		cp = lead & 0x0F;
		minValue = 0x800;
	} else if ((lead & 0xF8) == 0xF0) {
		length = 4;
		cp = lead & 0x07;
		minValue = 0x10000;
	} else {
		return 0;
	}

	if (available < static_cast<size_t>(length)) {
		return 0;
	}
	for (int i = 1; i < length; ++i) {
		const uint8_t b = static_cast<uint8_t>(it[i]);
		if (!IsContinuationByte(b)) {
			return 0;
		}
		cp = (cp << 6) | (b & 0x3F);
	}

	if (cp < minValue || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
		return 0;
	}
	codePoint = cp;
	return length;
}

uint8_t *ConvertBufferToUtf8(const uint8_t *inBuffer, uint32_t inBufferSize, uint32_t &outBufferSize, Common::CodePage codePage) {
	// Assets include their null terminator. Decode only the text before it and append the terminator back afterwards.
	uint32_t textSize = inBufferSize;
	while (textSize > 0 && inBuffer[textSize - 1] == 0) {
		--textSize;
	}
	const uint32_t terminatorSize = inBufferSize - textSize;

	Common::U32String decoded(reinterpret_cast<const char *>(inBuffer), textSize, codePage);
	Common::String utf8 = decoded.encode(Common::kUtf8);

	outBufferSize = utf8.size() + terminatorSize;
	uint8_t *outBuffer = new uint8_t[outBufferSize > 0 ? outBufferSize : 1];
	memcpy(outBuffer, utf8.c_str(), utf8.size());
	memset(outBuffer + utf8.size(), 0, terminatorSize);
	return outBuffer;
}
} // namespace

Common::String Utf8::ReplaceInvalid(const Common::String &string) {
	Common::String result;
	const char *it = string.c_str();
	const char *end = it + string.size();
	while (it < end) {
		uint32_t codePoint = 0;
		int length = DecodeSequence(it, end, codePoint);
		if (length > 0) {
			result.append(it, it + length);
			it += length;
		} else {
			result += Common::U32String(kWhiteSquareCodePoint).encode(Common::kUtf8);

			// Skip the invalid byte, and any continuation bytes that follow it.
			++it;
			while (it < end && IsContinuationByte(static_cast<uint8_t>(*it))) {
				++it;
			}
		}
	}
	return result;
}

uint8_t *TextEncode::Cp1251ToUtf8(const uint8_t *inBuffer, uint32_t inBufferSize, uint32_t &outBufferSize) {
	return ConvertBufferToUtf8(inBuffer, inBufferSize, outBufferSize, Common::kWindows1251);
}

uint8_t *TextEncode::Cp1252ToUtf8(const uint8_t *inBuffer, uint32_t inBufferSize, uint32_t &outBufferSize) {
	return ConvertBufferToUtf8(inBuffer, inBufferSize, outBufferSize, Common::kWindows1252);
}

} // namespace GK3

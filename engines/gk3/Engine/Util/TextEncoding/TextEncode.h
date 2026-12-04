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

// The TextEncode namespace provides helpers for converting to UTF-8 from other encodings.
// This isn't comprehensive - a converter is only added when it's needed.
//
// The Utf8 namespace validates UTF-8 text ahead of decoding it with Common::U32String.
//
#ifndef GK3_ENGINE_UTIL_TEXTENCODING_TEXTENCODE_H
#define GK3_ENGINE_UTIL_TEXTENCODING_TEXTENCODE_H

#include "common/scummsys.h"
#include "common/str.h"
#include "common/ustr.h"

namespace GK3 {

namespace TextEncode {
// Extended ASCII Code Page 1251 - Cyrillic (Russian, Ukrainian, Belarusian, etc)
// Converts a buffer of bytes. The returned buffer is allocated with new[] and must be freed with delete[].
uint8_t *Cp1251ToUtf8(const uint8_t *inBuffer, uint32_t inBufferSize, uint32_t &outBufferSize);

// Extended ASCII Code Page 1252 - Western European
uint8_t *Cp1252ToUtf8(const uint8_t *inBuffer, uint32_t inBufferSize, uint32_t &outBufferSize);
} // namespace TextEncode

namespace Utf8 {
// The white square Unicode code point is used when invalid or unrenderable characters are encountered.
const uint32_t kWhiteSquareCodePoint = 9633;

// Common::U32String decodes UTF-8 without validating it (invalid bytes become garbage code points and a truncated
// trailing sequence is dropped). Where the text is not guaranteed to be valid, run it through this first: each invalid
// UTF-8 byte (and any continuation bytes following it) is replaced with kWhiteSquareCodePoint.
Common::String ReplaceInvalid(const Common::String &string);
} // namespace Utf8

} // namespace GK3

#endif

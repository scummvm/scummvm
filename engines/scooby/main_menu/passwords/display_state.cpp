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

#include "scooby/main_menu/passwords/display_state.h"

namespace Scooby {
namespace {
const int kBitsPerSymbol = 5;
const int kCharactersPerRow = 30;
const int kPasswordStateByteCount = 29;
const int kSymbolsPerGroup = 5;
const int kSymbolsPerRow = 25;

void transferPasswordBitsToAccumulator(uint16 &sourceBits, uint16 &symbolAccumulator,
									   int bitCount) {
	if (bitCount == 0) {
		return;
	}

	// rotate one source MSB through X into the accumulator, then repeat
	// until the caller-owned count reaches zero. Logical shifts retain every observable bit under the
	// proved zero-through-five count and 16-bit source-replacement lifecycle.
	do {
		bool sourceHighBit = (sourceBits & 0x8000) != 0;
		sourceBits <<= 1;
		symbolAccumulator = static_cast<uint16>((symbolAccumulator << 1) | (sourceHighBit ? 1 : 0));
		bitCount--;
	} while (bitCount != 0);
}

void packNextPasswordSymbol(uint16 &sourceBits, uint16 &symbolAccumulator) {
	transferPasswordBitsToAccumulator(sourceBits, symbolAccumulator, kBitsPerSymbol);
}

void buildPasswordChecksumAndPrefixXor(Span<uint8> packedPassword) {
	uint8 prefixXor = static_cast<uint8>((packedPassword[1] ^ packedPassword[0]) &
										 0x1F);
	packedPassword[0] = prefixXor;

	for (size_t index = 2; index < packedPassword.size(); index++) {
		prefixXor ^= packedPassword[index];
		packedPassword[index] = prefixXor;
	}
}
} // namespace

Common::Array<Common::String> PasswordDisplayState::buildPasswordStrings(int16 roomId, Span<const uint8> passwordStateBytes) {
	Common::Array<uint8> packedBytes(kPasswordStateByteCount + 2);
	uint8 roomByte = static_cast<uint8>(roomId);
	uint8 rollingByte = static_cast<uint8>((roomByte << 2) | (roomByte >> 7));
	bool carry = (roomByte & 0x40) != 0;
	for (int index = 0; index < kPasswordStateByteCount; index++) {
		uint8 previousRollingByte = rollingByte;
		rollingByte = static_cast<uint8>(((rollingByte << 1) | (carry ? 1 : 0)) ^
										 passwordStateBytes[static_cast<size_t>(index)]);
		carry = (previousRollingByte & 0x80) != 0;
	}

	packedBytes[0] = roomByte;
	packedBytes[1] = rollingByte;
	Common::copy(passwordStateBytes.begin(), passwordStateBytes.begin() + kPasswordStateByteCount,
			  packedBytes.begin() + 2);
	buildPasswordChecksumAndPrefixXor(makeSpan(packedBytes));

	int packedSourceOffset = 0;
	uint16 sourceBits = 0;
	int availableBitCount = 0;
	Common::Array<Common::String> rows(kRowCount);
	for (int rowIndex = 0; rowIndex < kRowCount; rowIndex++) {
		Common::String characters(static_cast<size_t>(kCharactersPerRow), ' ');
		for (int symbolIndex = 0; symbolIndex < kSymbolsPerRow; symbolIndex++) {
			uint16 symbolAccumulator = 0;

			// reset the symbol accumulator and reserve five source bits.
			availableBitCount -= kBitsPerSymbol;
			if (availableBitCount >= 0) {
				packNextPasswordSymbol(sourceBits, symbolAccumulator);
			} else {
				// transfer every bit left in the current source word.
				int bitDeficit = availableBitCount;
				availableBitCount += kBitsPerSymbol;
				transferPasswordBitsToAccumulator(sourceBits, symbolAccumulator, availableBitCount);

				// read the next big-endian word and derive the remaining count.
				// Original scratch byte 0xFF003D supplies the two zero bits beyond the 31-byte payload.
				sourceBits = static_cast<uint16>(packedBytes[static_cast<size_t>(
													 packedSourceOffset)]
												 << 8);
				if (packedSourceOffset + 1 < static_cast<int>(packedBytes.size())) {
					sourceBits |= packedBytes[static_cast<size_t>(packedSourceOffset + 1)];
				}

				packedSourceOffset += static_cast<int>(sizeof(uint16));
				availableBitCount = bitDeficit + 16;

				// complete the symbol from the new source word.
				transferPasswordBitsToAccumulator(sourceBits, symbolAccumulator, -bitDeficit);
			}

			int characterIndex = symbolIndex + symbolIndex / kSymbolsPerGroup;
			characters[static_cast<size_t>(characterIndex)] =
				kPasswordSymbols[symbolAccumulator];
			if (symbolIndex % kSymbolsPerGroup == kSymbolsPerGroup - 1) {
				characters[static_cast<size_t>(characterIndex + 1)] = ' ';
			}
		}

		rows[static_cast<size_t>(rowIndex)] = characters;
	}

	return rows;
}
} // namespace Scooby

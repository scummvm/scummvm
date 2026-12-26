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

#include "common/endian.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/virgil/refengine.h"

namespace Topgun {

uint16 ReferenceEngine::dfaStep(const ReDbFile *header, uint16 entry, byte character) const {
	const byte *table = header->tokenTable50.data.data();
	uint32 tableSize = header->tokenTable50.data.size();
	uint32 entryCount = READ_LE_UINT16(table);
	uint32 poolSize = tableSize - header->dfaPoolOffset;
	const byte *pool = table + header->dfaPoolOffset;

	for (uint32 index = entry; index < entryCount; index++) {
		uint32 offset = READ_LE_UINT16(table + 8 + 4 * index);

		if (offset >= poolSize) {
			warning("ReferenceEngine::dfaStep(): the string offset %u of the entry %u is outside of the table", offset, index);
			return 0;
		}

		const byte *text = pool + offset;
		const byte *end = pool + poolSize;
		bool matched = (*text == 0);

		for (const byte *position = text; !matched && position < end; position++) {
			if (*position == character)
				matched = true;
			else if (*position == 0)
				break;
		}

		if (matched)
			return READ_LE_UINT16(table + 8 + 4 * index + 2);
	}

	warning("ReferenceEngine::dfaStep(): no entry of the state %d matches the character %d", entry, character);

	return 0;
}

uint16 ReferenceEngine::cacheLastWord(ReDbContext *context) {
	const byte *record = context->cache1.last();

	if (record == nullptr)
		return 0;

	return READ_LE_UINT16(record);
}

void ReferenceEngine::seekEntryStart(const ReDbFile *header, ReDbContext *context, uint32 entry) {
	ReBitFile &bitFile = context->bitFile;
	uint16 shift = header->blockShift;
	uint32 last = context->lastEntry;
	uint32 skip = 0;

	if (last != 0 && last < entry && (((entry ^ (last + 1)) >> shift) == 0)) {
		uint16 offset = cacheLastWord(context);

		bitFile.seek((int32)(offset + context->basePosition), 0);
		skip = entry - last;
	} else {
		uint32 block = (entry >> shift) * 4;

		if (block + 4 > header->blockTable.data.size()) {
			warning("ReferenceEngine::seekEntryStart(): the entry %u is outside of the block table", entry);
			context->error->setInternal(8, 0xFE34, kReOriginTokenize);
			return;
		}

		bitFile.seek((int32)READ_LE_UINT32(header->blockTable.data.data() + block), 0);
		skip = (entry & ((1u << shift) - 1)) + 1;

		if ((entry >> shift) == 0)
			skip--;
	}

	uint16 code = 0;

	do {
		code = bitFile.readCode();

		if (code == header->endCode)
			skip--;
	} while (skip != 0 && code != kReBitFileInvalidCode);

	context->lastEntry = entry;
	context->cache1.clear();
	context->basePosition = bitFile.codeIndex();
}

uint16 ReferenceEngine::tokenize(const ReDbFile *header, ReDbContext *context, ReTokenState *state) {
	ReBitFile &bitFile = context->bitFile;
	ReCache &cache = context->cache1;
	ReError *error = context->error;
	byte *buffer = state->buffer.data();
	const byte *phraseP = header->phraseP.data.data();
	const byte *phraseQ = header->phraseQ.data.data();
	const byte *blob = header->phraseBlob.data.data();
	uint32 phraseCount = (uint32)MIN(header->phraseP.data.size(), header->phraseQ.data.size()) / 2;
	uint32 blobSize = header->phraseBlob.data.size();
	uint16 phraseLimit = (uint16)(header->phraseNodeStart * 2);
	uint16 skipElements = state->consumed;
	uint16 codesBase = 0xFFFF;
	uint16 charInPhrase = 0xFFFF;
	uint16 skipChars = 0;
	uint16 elementIndex = 0;
	uint16 finished = 0;
	uint16 lexState = kReLexerIdle;
	uint16 braceSeen = 0;
	uint16 value = 0;
	uint16 dfaEntry = 0;
	const byte *record = nullptr;

	if (context->lastEntry != state->entry) {
		seekEntryStart(header, context, state->entry);
	} else {
		uint16 key = skipElements;

		record = cache.get(key);
		skipElements = key;

		if (record != nullptr)
			elementIndex = READ_LE_UINT16(record);
	}

	bitFile.seek((int32)(elementIndex + context->basePosition), 0);

	if (record != nullptr) {
		codesBase = (uint16)(codesBase + elementIndex);
		skipChars = READ_LE_UINT16(record + 2);
	}

	elementIndex = (uint16)(state->consumed - skipElements);

	uint16 head = 0;
	uint16 tail = 2;

	for (;;) {
		uint16 stack[kReDecodeStackSize];
		uint16 stackTop = 0;
		uint16 code = bitFile.readCode();

		if (code == kReBitFileInvalidCode || code == header->endCode) {
			error->setInternal(4, 0xFEA0, kReOriginTokenize);
			state->consumed = elementIndex;
			return head;
		}

		codesBase++;

		uint32 node = (uint32)code * 2;
		charInPhrase = 0xFFFF;

		for (;;) {
			if (node / 2 >= phraseCount) {
				warning("ReferenceEngine::tokenize(): the code %d is outside of the phrase tables", (int)(node / 2));
				error->setInternal(8, 0xFE34, kReOriginTokenize);
				state->consumed = elementIndex;
				return head;
			}

			uint16 q = READ_LE_UINT16(phraseQ + node);
			uint16 p = READ_LE_UINT16(phraseP + node);

			if (node >= phraseLimit && q != 0xFFFF) {
				if (stackTop >= kReDecodeStackSize) {
					warning("ReferenceEngine::tokenize(): the phrase stack is full");
					error->setInternal(8, 0xFE34, kReOriginTokenize);
					state->consumed = elementIndex;
					return head;
				}

				stack[stackTop] = (uint16)(q * 2);
				stackTop++;
				node = (uint32)p * 2;
				continue;
			}

			const byte *source = nullptr;
			uint16 length = 0;
			byte literal = (byte)p;

			if (q == 0xFFFF) {
				source = &literal;
				length = 1;
			} else {
				if ((uint32)p + q > blobSize) {
					warning("ReferenceEngine::tokenize(): the phrase %d is outside of the phrase data", (int)(node / 2));
					error->setInternal(8, 0xFE34, kReOriginTokenize);
					state->consumed = elementIndex;
					return head;
				}

				source = blob + p;
				length = q;
			}

			for (uint16 i = 0; i < length; i++) {
				byte character = source[i];

				charInPhrase++;

				if (skipChars != 0) {
					skipChars--;
					continue;
				}

				if (character == 0xFF)
					character = 0x0A;

				if (lexState == kReLexerIdle) {
					if (character == '<') {
						lexState = kReLexerTag;
					} else {
						lexState = 0;
						braceSeen = 0;
					}
				} else if (lexState == kReLexerTag) {
					if (character == ' ') {
						character = '>';
						lexState = kReLexerAttributeStart;
					} else if (character == '>') {
						lexState = kReLexerIdle;
					}

					if (character == '{')
						braceSeen = 1;
				}

				if (skipElements == 0) {
					buffer[tail] = character;
					tail++;

					if ((int16)(tail + 1) >= (int16)state->size)
						return finished;
				}

				if (lexState == kReLexerAttribute) {
					if (character == '>')
						lexState = kReLexerAttributeEnd;
				} else if (lexState == kReLexerAttributeEnd) {
					lexState = kReLexerIdle;
					value = kReLexerAttributeValue;
				} else {
					if (lexState == kReLexerTag && braceSeen == 0 && Common::isLower(character))
						character -= 0x20;

					value = dfaStep(header, dfaEntry, character);
				}

				if (((value >> 8) & kReLexerTerminal) != 0) {
					byte sample[kReCacheElementSize];

					elementIndex++;

					WRITE_LE_UINT16(sample, codesBase);
					WRITE_LE_UINT16(sample + 2, charInPhrase);
					cache.add(sample, elementIndex);

					if (skipElements != 0) {
						skipElements--;
					} else {
						state->consumed++;
						value &= 0xDFFF;

						byte kind = (byte)(value >> 8);

						buffer[head] = kind;
						tail--;
						head++;

						if (kind < kReElementCodeFirst) {
							buffer[head] = (byte)(tail - head - 1);
							head = tail;
						} else {
							buffer[head] = (byte)value;
							head++;
						}

						tail = (uint16)(head + 2);
					}

					if (skipElements == 0) {
						buffer[tail] = character;
						tail++;
					}

					if (lexState == kReLexerAttributeStart) {
						lexState = kReLexerAttribute;
						value = 0;
					} else {
						if (character == '<') {
							lexState = kReLexerTag;
						} else {
							lexState = 0;
							braceSeen = 0;
						}

						value = dfaStep(header, 0, character);
					}
				}

				dfaEntry = value;
				finished = head;
				state->consumed = elementIndex;

				if ((uint16)(finished + 6) >= state->size)
					return finished;
			}

			if (stackTop == 0)
				break;

			stackTop--;
			node = stack[stackTop];
		}
	}
}

} // End of namespace Topgun

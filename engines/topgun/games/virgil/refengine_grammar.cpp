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

#include "topgun/games/virgil/refengine.h"

namespace Topgun {

uint16 ReferenceEngine::popGrammarItem(const ReDbFile *header, ReGrammarState &grammar) {
	const byte *table = header->tokenTable5A.data.data();
	const byte *sequences = table + header->grammarSequencesOffset;
	uint32 sequenceCount = READ_LE_UINT16(table + 4);

	while ((int16)grammar.depth > 0) {
		int16 value = (int16)grammar.stack[grammar.depth - 1];

		if (value < 0) {
			grammar.depth--;
			return (uint16)value;
		}

		if ((uint32)value >= sequenceCount) {
			warning("ReferenceEngine::popGrammarItem(): the sequence %d is outside of the table", value);
			grammar.depth = 0;
			break;
		}

		if (READ_LE_UINT16(sequences + 2 * value) == kReGrammarListEnd) {
			grammar.depth--;
			continue;
		}

		if ((uint32)value + 1 >= sequenceCount) {
			warning("ReferenceEngine::popGrammarItem(): the sequence %d does not end inside of the table", value);
			grammar.depth = 0;
			break;
		}

		if (READ_LE_UINT16(sequences + 2 * (value + 1)) == kReGrammarListEnd)
			grammar.depth--;
		else
			grammar.stack[grammar.depth - 1]++;

		return READ_LE_UINT16(sequences + 2 * value);
	}

	return kReGrammarEnd;
}

uint16 ReferenceEngine::expandGrammarState(ReTokenElement &element, uint16 state) {
	const ReDbFile *header = element.header;
	ReGrammarState &grammar = element.context->grammar;
	const byte *table = header->tokenTable5A.data.data();
	const byte *alternatives = table + header->grammarAlternativesOffset;
	const byte *accept = table + header->grammarAcceptOffset;
	uint32 stateCount = READ_LE_UINT16(table);
	uint32 alternativeCount = READ_LE_UINT16(table + 2);
	uint32 acceptCount = READ_LE_UINT16(table + 8);
	uint16 code = element.code;

	if (code != kReGrammarEnd && (code < kReTokenCodeNewline || (code >= kReTokenCodeGlyphFirst && code <= kReTokenCodeGlyphLast)))
		code = kReGrammarText;

	uint16 index = (uint16)((uint16)(state << 3) / 8);

	if (index >= stateCount) {
		warning("ReferenceEngine::expandGrammarState(): the state %d is outside of the table", index);
		return kReStatusFailed;
	}

	const byte *entry = table + 0x1A + 8 * index;
	uint16 count = READ_LE_UINT16(entry);
	uint16 first = READ_LE_UINT16(entry + 2);
	uint16 pre = READ_LE_UINT16(entry + 4);
	uint16 post = READ_LE_UINT16(entry + 6);
	int32 found = -1;
	uint16 alternative = first;

	for (uint16 i = 0; i < count; i++, alternative++) {
		if (alternative >= alternativeCount) {
			warning("ReferenceEngine::expandGrammarState(): the alternative %d is outside of the table", alternative);
			return kReStatusFailed;
		}

		uint32 position = READ_LE_UINT16(alternatives + 4 * alternative);

		while (position < acceptCount && READ_LE_UINT16(accept + 2 * position) != code && READ_LE_UINT16(accept + 2 * position) != kReGrammarListEnd)
			position++;

		if (position >= acceptCount) {
			warning("ReferenceEngine::expandGrammarState(): the accept list of the alternative %d does not end inside of the table", alternative);
			return kReStatusFailed;
		}

		if (READ_LE_UINT16(accept + 2 * position) == code) {
			found = alternative;
			break;
		}
	}

	if (found < 0)
		return kReStatusFailed;

	if (pre != 0 && runTokenProgram(element, pre) == kReStatusFailed) {
		if (grammar.depth == kReGrammarStackSize)
			return kReStatusFailed;

		grammar.stack[grammar.depth] = (uint16)(kReGrammarProgramBase - pre);
		grammar.depth++;

		return 4;
	}

	if (post != 0) {
		if (grammar.depth == kReGrammarStackSize)
			return kReStatusFailed;

		grammar.stack[grammar.depth] = (uint16)(kReGrammarProgramBase - post);
		grammar.depth++;
	}

	if (grammar.depth == kReGrammarStackSize)
		return kReStatusFailed;

	grammar.stack[grammar.depth] = READ_LE_UINT16(alternatives + 4 * found + 2);
	grammar.depth++;

	return 0;
}

uint16 ReferenceEngine::runTokenProgram(ReTokenElement &element, uint16 programOffset) {
	const ReDbFile *header = element.header;
	ReTokenSet *set = element.set;
	ReGrammarState &grammar = element.context->grammar;
	const byte *table = header->tokenTable5A.data.data();
	const byte *programs = table + header->grammarProgramsOffset;
	uint32 programSize = READ_LE_UINT16(table + 6);
	uint16 savedCount = (uint16)set->count;
	uint32 position = programOffset;
	ReToken local = element.token;
	bool first = true;

	local.text = nullptr;
	local.length = 0;

	for (;;) {
		byte opcode = 0;
		byte high = 0;
		uint32 needed = 0;
		bool defective = false;

		if (position < programSize) {
			opcode = programs[position];
			high = opcode & 0xF0;
		}

		if (high == 0) {
			if (opcode == 3 || opcode == 4 || opcode == 5 || opcode == 15)
				needed = 1;
			else if (opcode == 13 || opcode == 14)
				defective = true;
		} else if (high == 0x80 || high == 0x90 || high == 0xA0) {
			needed = 2;
		} else if (high >= 0xC0) {
			needed = opcode & 0x3F;
		} else if (high == 0x70 || high == 0xB0) {
			defective = true;
		}

		if (defective) {
			warning("ReferenceEngine::runTokenProgram(): the opcode %d never advances", opcode);
			set->error.setApi(8, 0xFE20, kReOriginTokenGet);
			opcode = 0;
		} else if (position + needed >= programSize) {
			warning("ReferenceEngine::runTokenProgram(): the program %d does not end inside of the table", programOffset);
			opcode = 0;
		}

		if (opcode == 0) {
			element.token.type = local.type;
			element.token.attribute = local.attribute;

			return 0;
		}

		high = opcode & 0xF0;

		if (high == 0) {
			switch (opcode) {
			case 1:
			case 2:
				position++;
				break;

			case 3:
			case 4:
			case 5:
				if (opcode == 3)
					memset(grammar.counters, 0, sizeof(grammar.counters));

				local.attribute = updateAttributeCounters(programs[position + 1], grammar.counters, (opcode == 4) ? 0 : 1);
				position += 2;
				break;

			case 15:
				local.type = programs[position + 1];
				position += 2;
				break;

			case 6:
				grammar.mark = grammar.tokenCount;
				position++;
				break;

			case 7:
				grammar.mark = 0;
				position++;
				break;

			case 8:
				first = false;
				element.token.flags &= 0x7F;
				position++;
				break;

			case 9:
				grammar.skipNext = 1;
				position++;
				break;

			case 10:
				element.token.flags |= kReTokenKeepNewline;
				position++;
				break;

			case 11:
				grammar.keepNewline = 1;
				position++;
				break;

			case 12:
				grammar.keepNewline = 0;
				position++;
				break;
			}
		} else if (high == 0x10) {
			local.type = opcode & 0x0F;
			position++;
		} else if (high >= 0x20 && high <= 0x60) {
			if (grammar.skipNext != 0) {
				grammar.skipNext = 0;
				position++;
				continue;
			}

			if (!hasTokenRoom(set, 5)) {
				set->count = (int16)savedCount;
				return kReStatusFailed;
			}

			byte number[16];
			uint16 length = formatListNumber(high, (int16)grammar.listCounters[opcode & 0x0F], number);

			local.text = set->textBuffer.data() + set->textUsed;
			local.length = (byte)length;
			memcpy(local.text, number, length);
			set->textUsed = (uint16)(set->textUsed + length);
			position++;

			local.flags = element.token.flags;

			if (!first)
				local.flags &= 0x7D;

			if (flushElement(3, local, element) == kReStatusFailed) {
				set->count = (int16)savedCount;
				return kReStatusFailed;
			}

			first = true;
			element.token.flags = local.flags | kReTokenPending;
		} else if (high == 0x80) {
			grammar.listCounters[opcode & 0x0F] = programs[position + 2];
			position += 3;
		} else if (high == 0x90) {
			grammar.listCounters[opcode & 0x0F] += programs[position + 2];
			position += 3;
		} else if (high == 0xA0) {
			grammar.listCounters[opcode & 0x0F] -= programs[position + 2];
			position += 3;
		} else {
			uint16 length = opcode & 0x3F;

			if (grammar.skipNext != 0) {
				grammar.skipNext = 0;
				position += length + 1;
				continue;
			}

			if (!hasTokenRoom(set, length)) {
				set->count = (int16)savedCount;
				return kReStatusFailed;
			}

			local.text = set->textBuffer.data() + set->textUsed;
			local.length = (byte)length;
			memcpy(local.text, programs + position + 1, length);
			set->textUsed = (uint16)(set->textUsed + length);
			position += length + 1;

			local.flags = element.token.flags;

			if (!first)
				local.flags &= 0x7D;

			if (flushElement(3, local, element) == kReStatusFailed) {
				set->count = (int16)savedCount;
				return kReStatusFailed;
			}

			first = true;
			element.token.flags = local.flags | kReTokenPending;
		}
	}
}

uint16 ReferenceEngine::formatListNumber(byte kind, int16 number, byte *out) const {
	uint16 length = 0;
	int32 value = number;

	if (kind == 0x20) {
		int32 divisor = 10000;

		if (value < 0) {
			out[length++] = '-';
			value = -value;
		}

		while (divisor > value)
			divisor /= 10;

		while (divisor > 1) {
			out[length++] = (byte)('0' + value / divisor);
			value %= divisor;
			divisor /= 10;
		}

		out[length++] = (byte)('0' + value);
	} else if (kind == 0x50) {
		out[length++] = (byte)(value + 0x40);
	} else if (kind == 0x60) {
		out[length++] = (byte)(value + 0x60);
	} else {
		while (value > 100) {
			out[length++] = 'C';
			value -= 100;
		}

		if (value >= 90) {
			out[length++] = 'X';
			out[length++] = 'C';
			value -= 90;
		} else if (value >= 50) {
			out[length++] = 'L';
			value -= 50;
		}

		if (value >= 40) {
			out[length++] = 'X';
			out[length++] = 'L';
			value -= 40;
		}

		while (value >= 10) {
			out[length++] = 'X';
			value -= 10;
		}

		if (value == 9) {
			out[length++] = 'I';
			out[length++] = 'X';
			value = 0;
		} else if (value >= 5) {
			out[length++] = 'V';
			value -= 5;
		} else if (value == 4) {
			out[length++] = 'I';
			out[length++] = 'V';
			value = 0;
		}

		while (value > 0) {
			out[length++] = 'I';
			value--;
		}

		if (kind == 0x40) {
			for (uint16 i = 0; i < length; i++)
				out[i] += 0x20;
		}
	}

	out[length] = 0;

	return length;
}

} // End of namespace Topgun

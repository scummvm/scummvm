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

#include "common/textconsole.h"

#include "topgun/games/virgil/refengine.h"

namespace Topgun {

uint16 ReferenceEngine::reToken(ReTokenSet *tokenSet, uint16 option, uint16 operation) {
	if (tokenSet == nullptr)
		return kReStatusFailed;

	ReError *error = &tokenSet->error;
	uint16 databaseId = (uint16)tokenSet->database;
	ReDbContext *context = nullptr;
	ReDbFile *header = nullptr;

	error->clear();

	if (wakeDatabase(error, context, header, kReOpenModeTokens, databaseId) == kReStatusFailed) {
		error->setApi(8, 0xFF06, kReOriginDatabase);
		return kReStatusFailed;
	}

	if (header->databaseType == 8) {
		warning("ReferenceEngine::reToken(): the database type %d is not supported", header->databaseType);
		sleepDatabase(error, kReOpenStateAsleep, databaseId);
		error->setApi(8, 0xFE32, kReOriginToken);
		return kReStatusFailed;
	}

	if (sleepDatabase(error, kReOpenStateAsleep, databaseId) == kReStatusFailed) {
		error->setApi(8, 0xFF04, kReOriginDatabase);
		return kReStatusFailed;
	}

	if (option == kReOptionContents)
		warning("ReferenceEngine::reToken(): the table of contents is not supported");

	if (option != kReOptionTokens) {
		error->setApi(8, 0xFE32, kReOriginToken);
		return error->severity;
	}

	if (operation == kReOperationOpen) {
		if (tokenStart(databaseId, tokenSet->entry, (uint16)(tokenSet->capacity << 3), error) == kReStatusFailed) {
			error->setApi(8, 0xFE16, kReOriginToken);
			return kReStatusFailed;
		}
	} else if (operation == kReOperationClose) {
		return tokenStop(databaseId, error);
	} else if (operation != kReOperationNext) {
		if (operation == kReOperationRandom)
			warning("ReferenceEngine::reToken(): the random access operation is not supported");

		error->setApi(8, 0xFE30, kReOriginToken);
		return kReStatusFailed;
	}

	if (tokenNext(tokenSet, operation) == kReStatusFailed) {
		tokenStop(databaseId, error);
		return kReStatusFailed;
	}

	if (error->warning == 0xFEA0)
		return tokenStop(databaseId, error);

	return error->severity;
}

uint16 ReferenceEngine::tokenStart(uint16 databaseId, uint32 entry, uint16 bufferSize, ReError *error) {
	ReDbContext *context = nullptr;
	ReDbFile *header = nullptr;

	if (wakeDatabase(error, context, header, kReOpenModeTokens, databaseId) == kReStatusFailed) {
		error->setApi(8, 0xFF06, kReOriginTokenStart);
		return kReStatusFailed;
	}

	if ((int32)entry < 1 || (int32)entry > (int32)header->lastEntry) {
		error->setApi(8, 0xFE6E, kReOriginTokenStart);
		sleepDatabase(error, kReOpenStateAsleep, databaseId);
		return kReStatusFailed;
	}

	if (context->tokenState == nullptr) {
		context->tokenState = new ReTokenState();
		context->tokenState->buffer.resize((uint32)bufferSize + 1);
		context->tokenState->size = bufferSize;
	}

	ReTokenState *state = context->tokenState;

	state->buffer[0] = 0;
	state->entry = entry;
	state->consumed = 0;

	context->cache1.clear();
	context->grammar = ReGrammarState();

	if (context->cookie != 0)
		warning("ReferenceEngine::tokenStart(): the progress callback is not supported");

	return sleepDatabase(error, kReOpenStateSleepMode, databaseId);
}

uint16 ReferenceEngine::tokenNext(ReTokenSet *set, uint16 operation) {
	ReError *error = &set->error;
	uint16 databaseId = (uint16)set->database;
	ReDbContext *context = nullptr;
	ReDbFile *header = nullptr;

	set->textBuffer[0] = 0;
	set->count = 0;

	if (wakeDatabase(error, context, header, kReOpenModeTokens, databaseId) == kReStatusFailed) {
		error->setApi(8, 0xFF06, kReOriginTokenGet);
		return kReStatusFailed;
	}

	if (context->tokenState == nullptr) {
		sleepDatabase(error, kReOpenStateSleepMode, databaseId);
		error->setApi(8, 0xFCE0, kReOriginTokenGet);
		return kReStatusFailed;
	}

	if (!header->tokenTable5A.loaded() || !header->tokenTable50.loaded()) {
		sleepDatabase(error, kReOpenStateSleepMode, databaseId);
		error->setApi(8, 0xFE34, kReOriginTokenGet);
		return kReStatusFailed;
	}

	if (set->mode != 0) {
		warning("ReferenceEngine::tokenNext(): the word splitting mode %d is not supported", set->mode);
		sleepDatabase(error, kReOpenStateSleepMode, databaseId);
		error->setApi(8, 0xFE32, kReOriginTokenGet);
		return kReStatusFailed;
	}

	ReTokenState *state = context->tokenState;
	ReGrammarState &grammar = context->grammar;

	if (operation == kReOperationNext) {
		state->consumed = grammar.resume;
		set->delivered = grammar.tokenCount;
	} else {
		grammar.mode = kReGrammarStart;
		grammar.depth = 0;
		grammar.type = 0;
		state->consumed = 0;
		grammar.tokenCount = 0;
		set->delivered = 0;
		memset(grammar.counters, 0, sizeof(grammar.counters));
	}

	uint16 result = runTokenGrammar(header, context, set, state);

	if (context->cookie != 0)
		warning("ReferenceEngine::tokenNext(): the progress callback is not supported");

	set->delivered = (uint16)(set->delivered + set->count);

	sleepDatabase(error, kReOpenStateSleepMode, databaseId);

	return result;
}

uint16 ReferenceEngine::tokenStop(uint16 databaseId, ReError *error) {
	ReDbContext *context = nullptr;
	ReDbFile *header = nullptr;

	if (wakeDatabase(error, context, header, kReOpenModeTokens, databaseId) == kReStatusFailed) {
		error->setApi(8, 0xFF06, kReOriginTokenStop);
		return kReStatusFailed;
	}

	delete context->tokenState;
	context->tokenState = nullptr;

	sleepDatabase(error, kReOpenStateAsleep, databaseId);

	return error->severity;
}

uint16 ReferenceEngine::runTokenGrammar(const ReDbFile *header, ReDbContext *context, ReTokenSet *set, ReTokenState *state) {
	ReGrammarState &grammar = context->grammar;
	ReTokenElement element;
	ReTokenReader reader;

	element.set = set;
	element.context = context;
	element.header = header;
	reader.state = state;

	set->count = 0;
	set->textUsed = 0;

	uint16 mode = grammar.mode;

	element.code = nextElement(reader, element);
	element.token.type = grammar.type;
	element.token.attribute = updateAttributeCounters(0, grammar.counters, 1);

	if (grammar.tokenCount != set->delivered)
		element.skip = (uint16)(set->delivered - grammar.tokenCount + 1);

	uint16 result = 0xFFFF;

	while (result == 0xFFFF) {
		grammar.mode = mode;

		if (mode == kReGrammarEnd) {
			if (element.code == kReGrammarEnd)
				set->error.setApi(4, 0xFEA0, kReOriginTokenGet);
			else
				set->error.setApi(4, 0xFE1F, element.code);

			result = 4;
		} else if (mode == kReGrammarText) {
			for (;;) {
				uint16 code = element.code;

				if (code == kReGrammarEnd)
					break;

				if (code >= kReTokenCodeNewline && !(code >= kReTokenCodeGlyphFirst && code <= kReTokenCodeGlyphLast))
					break;

				if (flushElement(code, element.token, element) == kReStatusFailed) {
					result = 0;
					break;
				}

				element.code = nextElement(reader, element);

				if (element.code == 0) {
					result = 0;
					break;
				}
			}

			if (element.code != 0)
				mode = popGrammarItem(header, grammar);
		} else if (element.code == mode) {
			mode = popGrammarItem(header, grammar);
			element.code = nextElement(reader, element);

			if (element.code == 0)
				result = 0;
		} else if ((int16)mode < (int16)kReGrammarProgramBase) {
			if (runTokenProgram(element, (uint16)(kReGrammarProgramBase - mode)) != 0)
				result = 0;
			else
				mode = popGrammarItem(header, grammar);
		} else if ((int16)mode >= (int16)kReGrammarStart) {
			uint16 status = expandGrammarState(element, mode);

			if (status == kReStatusFailed) {
				if (grammar.depth == kReGrammarStackSize) {
					set->error.setApi(8, 0xFE1E, kReOriginTokenGet);
					result = kReStatusFailed;
				} else if (element.code == 4 && element.token.text != nullptr && element.token.text[0] == ' ') {
					element.code = nextElement(reader, element);
				} else {
					element.code = nextElement(reader, element);
					set->error.setApi(4, 0xFE1F, kReOriginTokenGet);
					result = 4;
				}
			} else if (status == 0) {
				mode = popGrammarItem(header, grammar);
			} else if (status == 4) {
				result = 0;
			}
		} else {
			set->error.setApi(8, 0xFE20, kReOriginTokenGet);
			result = kReStatusFailed;
		}
	}

	grammar.mode = mode;
	grammar.type = element.token.type;

	return result;
}

uint16 ReferenceEngine::nextElement(ReTokenReader &reader, ReTokenElement &element) {
	ReDbContext *context = element.context;
	ReGrammarState &grammar = context->grammar;
	ReTokenState *state = reader.state;
	ReTokenSet *set = element.set;
	ReError *error = context->error;

	if (reader.remaining <= 0) {
		if (reader.done)
			return kReGrammarEnd;

		error->clear();

		uint16 saved = state->consumed;
		reader.remaining = (int16)tokenize(element.header, context, state);
		reader.cursor = 0;
		state->consumed = saved;

		if (error->severity == 4 && error->warning == 0xFEA0) {
			error->clear();
			reader.done = true;
		} else if (error->severity != 0) {
			reader.done = true;
		}
	}

	grammar.resume = state->consumed;

	if ((element.token.flags & kReTokenPending) != 0)
		element.token.flags |= kReTokenSpace;

	const byte *buffer = state->buffer.data();

	for (;;) {
		if (reader.remaining <= 0) {
			element.code = kReGrammarEnd;
			return kReGrammarEnd;
		}

		state->consumed++;

		byte kind = buffer[reader.cursor];
		element.code = kind;

		if (kind >= 1 && kind <= 4) {
			if (kind == 1)
				element.token.flags |= kReTokenPending;

			uint16 length = buffer[reader.cursor + 1];

			if (!hasTokenRoom(set, length)) {
				state->consumed--;
				return 0;
			}

			if ((uint32)reader.cursor + 2 + length > state->buffer.size()) {
				warning("ReferenceEngine::nextElement(): the element at %d is longer than the buffer", reader.cursor);
				reader.remaining = 0;
				element.code = kReGrammarEnd;
				return kReGrammarEnd;
			}

			if (element.skip != 0)
				set->textUsed = 0;

			element.token.text = set->textBuffer.data() + set->textUsed;
			element.token.length = (byte)length;
			memcpy(element.token.text, buffer + reader.cursor + 2, length);

			reader.cursor = (uint16)(reader.cursor + length + 2);
			reader.remaining = (int16)(reader.remaining - length - 2);
			set->textUsed = (uint16)(set->textUsed + length);

			return element.code;
		} else if (kind == kReElementAttribute) {
			uint16 length = buffer[reader.cursor + 1];

			reader.cursor = (uint16)(reader.cursor + length + 2);
			reader.remaining = (int16)(reader.remaining - length - 2);
		} else if (kind == kReElementLiteral) {
			reader.cursor++;
			reader.remaining--;
		} else {
			element.code = (uint16)((kind << 8) | buffer[reader.cursor + 1]);

			reader.cursor += 2;
			reader.remaining = (int16)(reader.remaining - 2);

			if (element.code >= kReTokenCodeGlyphFirst && element.code <= kReTokenCodeGlyphLast) {
				if (element.code >= kReTokenCodeSpecialFirst)
					element.token.flags |= kReTokenGlyph;

				return element.code;
			}

			if (element.code != kReTokenCodeNewline) {
				element.token.flags |= kReTokenPending;
				return element.code;
			}

			element.token.flags |= kReTokenSpace;

			if (grammar.keepNewline != 0)
				element.token.flags |= kReTokenKeepNewline;
		}

		if (reader.remaining <= 0) {
			if (reader.done)
				return kReGrammarEnd;

			uint16 saved = state->consumed;
			reader.remaining = (int16)tokenize(element.header, context, state);
			state->consumed = saved;
			reader.cursor = 0;

			if (error->severity != 0)
				reader.done = true;
		}
	}
}

uint16 ReferenceEngine::flushElement(uint16 code, ReToken &token, ReTokenElement &element) {
	ReTokenSet *set = element.set;
	uint16 status = 0;

	if (code == kReTokenCodeNewline || (int16)code >= (int16)kReTokenCodeGlyphFirst) {
		if (set->textUsed >= set->textBuffer.size()) {
			warning("ReferenceEngine::flushElement(): the text buffer is full");
			return kReStatusFailed;
		}

		token.text = set->textBuffer.data() + set->textUsed;
		set->textUsed++;
		token.length = 1;
		token.text[0] = (code == kReTokenCodeNewline) ? 0x0A : (char)code;
	}

	token.link = (byte)element.context->grammar.mark;

	if ((token.flags & kReTokenPending) != 0)
		token.flags |= kReTokenSpace;

	if ((token.attribute & kReAttributeHidden) == 0 && code != 1 && code != kReElementAttribute && token.text != nullptr && token.length != 0) {
		token.flags &= (kReTokenKeepNewline | kReTokenSpace);

		if ((int16)code > (int16)kReTokenCodeSpecialFirst)
			token.flags |= kReTokenGlyph;

		status = outToken(element, token);

		token.text = nullptr;
		token.length = 0;
		token.flags &= 0xFC;

		if (code == kReTokenCodeNewline)
			token.flags = kReTokenKeepNewline | kReTokenSpace;
		else if (code == 4)
			token.flags = kReTokenSpace;

		return status;
	}

	if (code == 4)
		token.flags = kReTokenSpace;

	return 0;
}

uint16 ReferenceEngine::outToken(ReTokenElement &element, ReToken &token) {
	ReTokenSet *set = element.set;
	ReGrammarState &grammar = element.context->grammar;

	if (set->count != 0) {
		if ((int16)(set->capacity - 1) <= set->count)
			return kReStatusFailed;

		const ReToken &previous = set->tokens[set->count - 1];

		if (previous.type != token.type)
			token.flags |= kReTokenNewField;

		if (previous.attribute != token.attribute)
			token.flags |= kReTokenAttribute;

		if ((token.flags & kReTokenPending) != 0)
			token.flags |= kReTokenBreak;

		if (((previous.flags ^ token.flags) & kReTokenPending) != 0)
			token.flags |= kReTokenBreak;

		if (previous.link != token.link)
			token.flags |= kReTokenLink;
	} else {
		if (grammar.type != token.type)
			token.flags |= kReTokenNewField;

		if (token.attribute != updateAttributeCounters(0, grammar.counters, 1))
			token.flags |= kReTokenAttribute;

		if ((token.flags & kReTokenPending) != 0)
			token.flags |= kReTokenBreak;

		if (token.link != 0)
			token.flags |= kReTokenLink;
	}

	if (grammar.tokenCount == 0)
		token.flags |= kReTokenSpace | kReTokenNewField;

	set->tokens[set->count] = token;

	if (element.skip != 0)
		element.skip--;
	else
		set->count++;

	grammar.tokenCount++;

	return 0;
}

byte ReferenceEngine::updateAttributeCounters(byte mask, byte *counters, byte increment) const {
	byte result = 0;
	byte bit = 0x80;

	for (uint16 i = 0; bit != 0; i++, bit >>= 1) {
		if ((mask & bit) != 0) {
			if (increment != 0)
				counters[i]++;
			else if (counters[i] != 0)
				counters[i]--;
		}

		if (counters[i] != 0)
			result |= bit;
	}

	return result;
}

bool ReferenceEngine::hasTokenRoom(const ReTokenSet *set, uint16 length) const {
	if ((uint16)(set->textUsed + length) >= (uint16)(set->capacity * 8 - 1))
		return false;

	if ((uint16)(set->capacity - 1) <= (uint16)set->count)
		return false;

	return true;
}

} // End of namespace Topgun

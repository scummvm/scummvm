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
#include "common/util.h"

#include "topgun/games/virgil/refengine.h"

namespace Topgun {

uint16 ReferenceEngine::reEntLst(ReEntryList *list, uint16 option, uint16 operation) {
	if (list == nullptr)
		return kReStatusFailed;

	list->error.clear();

	if (option == kReOptionEntryList) {
		if (operation != kReOperationOpen) {
			list->error.setApi(8, 0xFE30, kReOriginEntryList);
			return kReStatusFailed;
		}

		if (reHrtIni(list) == kReStatusFailed)
			list->error.setApi(8, 0xFE2E, kReOriginEntryList);
	} else {
		warning("ReferenceEngine::reEntLst(): the option %d is not supported", option);
		list->error.setApi(8, 0xFE32, kReOriginEntryList);
	}

	return list->error.severity;
}

uint16 ReferenceEngine::reHrtIni(ReEntryList *list) {
	ReDbContext *context = nullptr;
	ReDbFile *header = nullptr;
	ReError *error = &list->error;
	uint16 id = (uint16)list->database;

	if (wakeDatabase(error, context, header, kReOpenModeEntryList, id) == kReStatusFailed) {
		error->setApi(8, 0xFF06, kReOriginHeadword);
		return kReStatusFailed;
	}

	if (list->word.empty()) {
		sleepDatabase(error, 0, id);
		error->setApi(8, 0xFED1, kReOriginHeadword);
		return kReStatusFailed;
	}

	uint16 length = (uint16)list->word.size();

	if (header->maxIndexWord < length) {
		sleepDatabase(error, 0, id);
		error->setApi(8, 0xFED2, kReOriginHeadword);
		return kReStatusFailed;
	}

	uint16 result = headwordLookup(header, context, list);

	sleepDatabase(error, 0, id);

	if (list->count == 0)
		error->setApi(4, 0xFEA2, kReOriginHeadword);

	if (result != 0 && hasWildcardChar(list->word, length))
		error->setApi(8, 0xFED3, kReOriginHeadword);

	return error->severity;
}

uint16 ReferenceEngine::headwordLookup(ReDbFile *header, ReDbContext *context, ReEntryList *list) {
	const uint32 *classes = header->info.characterClasses;
	ReWorkArea &work = context->work;
	ReError *error = context->error;

	list->count = 0;

	if (classes == nullptr || header->databaseType != 6 || header->formatVersion != 1 || header->formatRevision != 16 || header->size118 != 0) {
		warning("ReferenceEngine::headwordLookup(): the database variant (type %d, version %d, revision %d) is not supported", header->databaseType, header->formatVersion, header->formatRevision);
		error->setApi(8, 0xFE32, kReOriginHeadword);
		return kReStatusFailed;
	}

	work.hits.clear();
	work.hits.resize(header->pageSize1 + 1);

	Common::String wordCopy;

	uint16 result = reVerify(wordCopy, list->word, context, header);

	if (result == kReStatusFailed)
		return kReStatusFailed;

	int variants = (int16)context->matchCount;

	if (variants <= 0)
		return 4;

	if (reHwDetn(work.hits, variants, context, header) == kReStatusFailed)
		return kReStatusFailed;

	for (int i = 0; i < variants; i++)
		convertHeadwordMarkup(work.hits[i].text, (byte)work.attributes);

	Common::String query = list->word;
	uint32 queryMask[2] = {};
	byte queryClass = slCap((const byte *)query.c_str(), 0, query.size() - 1, queryMask, classes);
	int baseCount = work.baseCount;

	Common::Array<byte> flags(header->pageSize1);

	for (int i = 0; i < variants; i++) {
		Common::String normalized = work.hits[i].text;

		normalizeHeadword(normalized, classes);

		if (wordCopy == normalized)
			flags[i] = 1;
		else
			flags[i] = 0;

		if (flags[i] != 0 && context->pageBuffer1[i] == queryClass) {
			if (addEntryToList(list, work.hits[i], error, i, baseCount, 1) == kReStatusFailed)
				break;
		}
	}

	for (int i = 0; i < variants; i++) {
		if (flags[i] != 0 && work.hits[i].address != 0) {
			if (addEntryToList(list, work.hits[i], error, i, baseCount, 1) == kReStatusFailed)
				break;
		}
	}

	for (int i = 0; i < variants; i++) {
		if (work.hits[i].address != 0) {
			if (addEntryToList(list, work.hits[i], error, i, baseCount, 1) == kReStatusFailed)
				break;
		}
	}

	return error->severity;
}

uint16 ReferenceEngine::reVerify(Common::String &out, const Common::String &word, ReDbContext *context, ReDbFile *header) {
	const uint32 *classes = header->info.characterClasses;
	ReError *error = context->error;
	Common::String buffer = word;
	int length = buffer.size();
	bool found = false;

	context->matchCount = 0;

	if (buffer.empty())
		return reVerifyExit(error, 0x32);

	if ((int16)header->maxIndexWord < length)
		return reVerifyExit(error, 0x3C);

	for (int i = 0; i < length; i++) {
		if ((classes[(byte)buffer[i]] & kReClassUpperCase) != 0)
			buffer.setChar((char)(buffer[i] + 0x20), i);
	}

	uint16 result = reGet(context, header, length, (const byte *)buffer.c_str());

	if (result != kReStatusFailed || error->internalError != 0) {
		out = buffer;
		return reVerifyExit(error, 0x50);
	}

	out = buffer;

	if (out.contains('-')) {
		for (int i = 0; i < length; i++) {
			if (out[i] == '-')
				out.setChar(' ', i);
		}

		result = reGet(context, header, length, (const byte *)out.c_str());

		if (result != kReStatusFailed || error->internalError != 0)
			return reVerifyExit(error, 0x64);

		found = true;
	} else if (out.contains(' ')) {
		for (int i = 0; i < length; i++) {
			if (out[i] == ' ')
				out.setChar('-', i);
		}

		result = reGet(context, header, length, (const byte *)out.c_str());

		if (result != kReStatusFailed || error->internalError != 0)
			return reVerifyExit(error, 0x6E);

		found = true;
	}

	if (found) {
		out.clear();

		for (int i = 0; i < length; i++) {
			if (buffer[i] != '-' && buffer[i] != ' ')
				out += buffer[i];
		}

		result = reGet(context, header, out.size(), (const byte *)out.c_str());

		if (result != kReStatusFailed || error->internalError != 0)
			return reVerifyExit(error, 0x78);
	}

	int parenthesis = -1;

	for (int i = 0; i < length && parenthesis < 0; i++) {
		if (buffer[i] == '(' || buffer[i] == ')')
			parenthesis = i;
	}

	if (parenthesis < 0) {
		out.clear();
		return reVerifyExit(error, 0x8C);
	}

	bool balanced = false;

	out.clear();

	if (buffer[parenthesis] == ')') {
		balanced = true;
		out = "(";
		length++;
	}

	out += buffer;

	int position = length - 1;

	while (position >= 0) {
		char character = out[position];

		if (character == '(') {
			out += ')';
			length++;
			balanced = true;
			break;
		}

		if (character == ')')
			break;

		position--;
	}

	if (balanced) {
		result = reGet(context, header, length, (const byte *)out.c_str());

		if (result != kReStatusFailed || error->internalError != 0)
			return reVerifyExit(error, 0x82);
	}

	out.clear();

	return reVerifyExit(error, 0x8C);
}

uint16 ReferenceEngine::reVerifyExit(ReError *error, uint16 stage) {
	switch (stage) {
	case 0x32:
		error->setInternal(8, 0xFED1, kReOriginVerify);
		return kReStatusFailed;

	case 0x3C:
		error->setInternal(8, 0xFED2, kReOriginVerify);
		return kReStatusFailed;

	case 0x50:
	case 0x64:
	case 0x6E:
	case 0x78:
	case 0x82:
	case 0x8C:
		return error->severity;

	default:
		return kReStatusFailed;
	}
}

uint16 ReferenceEngine::reGet(ReDbContext *context, ReDbFile *header, int length, const byte *word) {
	ReError *error = context->error;
	ReWorkArea &work = context->work;

	error->clear();

	if ((int16)header->maxIndexWord < length) {
		error->setInternal(8, 0xFED2, kReOriginGet);
		return kReStatusFailed;
	}

	iniDecodeForRe(header);

	work.mode = kReDecodeModeCollect;
	work.currentPage = 0xFFFF;
	work.subMode = 2;
	work.hitCount = 0;
	work.stringCount = 0;
	work.baseIndex = 0;

	sfClrPos(work);

	int duplicates = 0;
	int page = sfBisrch(word, 0, length - 1, duplicates, header->info);
	uint16 result = sfDecode(word, length, page, duplicates, context, header->info);

	if (result != kReDecodeFound) {
		error->setInternal(4, 0xFED0, kReOriginGet);
		return kReStatusFailed;
	}

	getBaseSt(context);

	context->matchCount = work.hitCount;

	if (work.hitCount != 0)
		return kReStatusOk;

	error->setInternal(8, 0xFED0, kReOriginGet);

	return kReStatusFailed;
}

void ReferenceEngine::getBaseSt(ReDbContext *context) {
	context->work.baseCount = context->work.hitCount;
}

uint16 ReferenceEngine::reHwDetn(Common::Array<ReEntry> &list, int count, ReDbContext *context, ReDbFile *header) {
	ReError *error = context->error;
	uint16 bufferSize = (uint16)(header->maxEntryLength + 1);
	Common::Array<byte> buffer(bufferSize);
	Common::String headword;
	ReEntryRecord record;

	record.buffer = buffer.data();
	record.bufferSize = bufferSize;
	record.produced = 0;

	for (int i = 0; i < count; i++) {
		record.entry = list[i].address;
		buffer[0] = 0;

		decompressEntry(context, header, 2, bufferSize, buffer.data(), &record);

		if (error->warning == 0xFEA0) {
			error->warning = 0;

			if (error->severity == 4)
				error->severity = 0;
		} else if (error->severity != 0) {
			return kReStatusFailed;
		}

		if (extractWord(buffer.data(), headword) != 0) {
			error->setInternal(8, 0xFF2D, kReOriginHeadwordDetails);
			return kReStatusFailed;
		}

		if (headword.size() >= (uint16)(header->maxWord2 + 1))
			warning("ReferenceEngine::reHwDetn(): the headword of the entry %u is longer than %d characters", list[i].address, header->maxWord2);

		list[i].text = headword;
	}

	return kReStatusOk;
}

uint16 ReferenceEngine::extractWord(const byte *text, Common::String &out) {
	const byte *position = text;
	bool found = false;
	bool alternate = false;
	bool inBrace = false;
	bool inParenthesis = false;
	bool done = false;

	out.clear();

	while (*position != 0) {
		if (*position == '<') {
			if (strncmp((const char *)position, "<WD>", 4) == 0) {
				position += 4;
				found = true;
				break;
			}

			if (strncmp((const char *)position, "<IWD>", 5) == 0) {
				position += 5;
				found = true;
				alternate = true;
				break;
			}
		}

		position++;
	}

	while (found && *position != 0) {
		if (inBrace) {
			if (strncmp((const char *)position, "}>", 2) == 0) {
				inBrace = false;
				position += 2;
			} else {
				out += "<{";
				out += (char)*position;
				position++;
				inBrace = false;
			}

			continue;
		}

		byte character = *position;

		if (character == '<' || character == 0x0A || character == 0x0D || character == 0xFF) {
			if (strncmp((const char *)position, "<{", 2) == 0) {
				inBrace = true;
				position += 2;
				continue;
			}

			if (inParenthesis) {
				out += ')';
				done = true;
				break;
			}

			if (strncmp((const char *)position, "<UP>", 4) == 0) {
				if (alternate) {
					out += "<UP>";
				} else {
					out += " (";
					inParenthesis = true;
				}

				position += 4;
				continue;
			}

			done = true;
			break;
		}

		if (character != 0xB7)
			out += (char)character;

		position++;
	}

	if (done)
		return 0;

	return kReStatusFailed;
}

void ReferenceEngine::convertHeadwordMarkup(Common::String &text, byte flags) {
	Common::String result;
	bool found = false;
	int length = text.size();
	int i = 0;

	while (i < length) {
		if (text[i] == '<' && strncmp(text.c_str() + i, "<{", 2) == 0) {
			if (strncmp(text.c_str() + i + 2, "sz", 2) == 0 && strncmp(text.c_str() + i + 4, "}>", 2) == 0) {
				found = true;

				if ((flags & 0xC0) != 0)
					result += 's';
				else
					result += 'z';

				i += 5;
			} else {
				result += Common::String(text.c_str() + i, MIN(5, length - i));
				i += 4;
			}
		} else {
			result += text[i];
		}

		i++;
	}

	if (found)
		text = result;
}

void ReferenceEngine::normalizeHeadword(Common::String &text, const uint32 *classes) {
	int length = text.size();

	for (int i = 0; i < length; i++) {
		if ((classes[(byte)text[i]] & kReClassUpperCase) != 0)
			text.setChar((char)(text[i] + 0x20), i);
	}

	if (length > 4 && text[length - 1] == ')' && (classes[(byte)text[length - 2]] & kReClassDigit) != 0) {
		int i = length - 3;

		while (text[i] != '(' && i > 1)
			i--;

		if (i > 1)
			text.erase(i - 1);
	}
}

bool ReferenceEngine::hasWildcardChar(const Common::String &word, uint16 length) const {
	for (uint16 i = 0; i < length; i++) {
		if (word[i] == '*' || word[i] == '?')
			return true;
	}

	return false;
}

uint16 ReferenceEngine::addEntryToList(ReEntryList *list, ReEntry &candidate, ReError *error, int index, int count, int one) {
	if (!acceptEntry(list))
		return kReStatusOk;

	int found = findEntryInList(list, candidate, index, count, one);

	if (found == -1) {
		if ((int16)list->capacity <= (int16)list->count) {
			error->setInternal(4, 0xFECF, kReOriginHeadword);
			return kReStatusFailed;
		}

		ReEntry &entry = list->entries[list->count];

		entry.address = candidate.address;
		entry.text = candidate.text;
		list->count++;
		candidate.address = 0;
	}

	return kReStatusOk;
}

bool ReferenceEngine::acceptEntry(const ReEntryList *list) {
	if (list->mode == 1)
		return true;

	if (list->mode == 2 || list->mode == 3)
		warning("ReferenceEngine::acceptEntry(): the mode %d is not supported", list->mode);

	return false;
}

int ReferenceEngine::findEntryInList(const ReEntryList *list, const ReEntry &candidate, int index, int count, int one) const {
	for (int i = 0; i < (int16)list->count; i++) {
		if (list->entries[i].address != candidate.address)
			continue;

		if (candidate.text == list->entries[i].text)
			return i;

		if (one == 0)
			continue;

		if (count > index)
			continue;

		if (count == 0)
			continue;

		return i;
	}

	return -1;
}

} // End of namespace Topgun

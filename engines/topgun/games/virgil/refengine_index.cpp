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
#include "common/file.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/virgil/refengine.h"

namespace Topgun {

uint16 ReferenceEngine::reIdxLst(ReIndexList *list, uint16 option, uint16 operation) {
	if (list == nullptr)
		return kReStatusFailed;

	list->error.clear();

	if (option != kReOptionIndexList) {
		warning("ReferenceEngine::reIdxLst(): the option %d is not supported", option);
		list->error.setApi(8, 0xFE32, kReOriginIndexList);
		return kReStatusFailed;
	}

	if (operation != kReOperationOpen) {
		list->error.setApi(8, 0xFE30, kReOriginIndexList);
		return kReStatusFailed;
	}

	if (reIdxMch(list) == kReStatusFailed) {
		list->error.setApi(8, 0xFE26, kReOriginIndexList);
		return kReStatusFailed;
	}

	return kReStatusOk;
}

uint16 ReferenceEngine::reIdxMch(ReIndexList *list) {
	ReDbContext *context = nullptr;
	ReDbFile *header = nullptr;

	if (wakeDatabase(&list->error, context, header, kReOpenModeIndexList, (uint16)list->database) == kReStatusFailed)
		return reIdxMchCleanup(list, 0x0A);

	if (list->signature != header->field97)
		return reIdxMchCleanup(list, 0x0F);

	ReInfoBlock &info = header->info;
	ReWorkArea &work = context->work;
	const uint32 *classes = info.characterClasses;

	if (classes == nullptr) {
		warning("ReferenceEngine::reIdxMch(): the character table does not exist");
		return reIdxMchCleanup(list, 0x3C);
	}

	context->termOffsets.resize(list->capacity);

	Common::String word = list->word;
	int length = word.size();

	for (int i = 0; i < length; i++) {
		if ((classes[(byte)word[i]] & kReClassUpperCase) != 0)
			word.setChar((char)(word[i] + 0x20), i);
	}

	const byte *wordBytes = (const byte *)word.c_str();

	iniDecodeForRe(header);

	work.subMode = 2;
	work.currentPage = 0xFFFF;
	work.hitCount = 0;
	work.stringBuffer = list->terms.data();
	work.stringBufferSize = list->bufferSize;
	work.stringCapacity = list->capacity;
	work.stringCount = 0;
	work.stringUsed = 0;
	work.mode = kReDecodeModeClosest;
	work.stringOffsets = context->termOffsets.data();

	int duplicates = 0;
	int page = sfBisrch(wordBytes, 0, length - 1, duplicates, info);

	if (sfDecode(wordBytes, length, page, duplicates + 1, context, info) != 0)
		return reIdxMchCleanup(list, 0x3C);

	list->count = work.stringCount;

	if (work.stringCount == 0)
		return reIdxMchCleanup(list, 0x41);

	if (list->capacity <= 1) {
		work.firstWord = work.wordCounter;
		list->count = 0;
		work.wantedWords = list->capacity;
		work.stringCount = 0;
		work.stringUsed = 0;
		work.mode = kReDecodeModeList;

		if (sfDecode(wordBytes, length, page, duplicates + 1, context, info) != 0)
			return reIdxMchCleanup(list, 0x3C);

		list->count = work.stringCount;

		if (work.stringCount == 0)
			return reIdxMchCleanup(list, 0x41);

		reIdxMchCleanup(list, 0x5A);

		return list->error.severity;
	}

	uint16 foundWord = work.wordCounter;
	uint16 upperWanted = (uint16)(list->capacity - (list->capacity >> 1));
	uint16 halfSize = (uint16)(list->bufferSize >> 1);
	byte *terms = list->terms.data();

	work.stringBuffer = terms + halfSize;
	work.stringBufferSize = halfSize;
	work.stringCapacity = upperWanted;
	work.stringCount = 0;
	work.stringUsed = 0;
	work.firstWord = work.wordCounter;
	list->count = 0;
	work.mode = kReDecodeModeList;
	work.wantedWords = upperWanted;

	uint16 result = sfDecode(wordBytes, length, page, (uint16)(info.pageCount - page - 1), context, info);

	if (result == kReDecodeNotFound || work.stringCount == 0)
		return reIdxMchCleanup(list, 0x3C);

	uint16 upperCount = work.stringCount;
	int upperEnd = halfSize + work.stringUsed;

	if ((int16)upperCount < (int16)work.wantedWords)
		list->error.setApi(4, 0xFEA0, kReOriginIndexMatch);

	int skip = (int16)foundWord;
	int wanted = list->capacity >> 1;
	int lowerCount = 0;
	int writePosition = halfSize - 1;
	int currentPage = page;

	while (wanted > 0 && currentPage >= 0) {
		if (skip > 0) {
			uint16 tmpSize = (uint16)((uint16)(header->maxIndexWord + 1) * skip);
			Common::Array<byte> tmp(tmpSize);
			Common::Array<uint16> tmpOffsets(skip);

			work.stringBuffer = tmp.data();
			work.stringBufferSize = tmpSize;
			work.stringCapacity = (uint16)skip;
			work.stringCount = 0;
			work.stringUsed = 0;
			work.firstWord = 0;
			work.mode = kReDecodeModeList;
			work.wantedWords = (uint16)skip;
			work.subMode = 2;
			work.stringOffsets = tmpOffsets.data();

			if (sfDecode(wordBytes, length, currentPage, 0, context, info) == kReDecodeNotFound)
				return reIdxMchCleanup(list, 0x3C);

			int found = (int16)work.stringCount;

			if (found > 0) {
				const byte *scan = tmp.data();
				int matched = 0;

				while (matched < found) {
					if (strcmp((const char *)scan, (const char *)terms + writePosition + 1) == 0)
						break;

					scan += strlen((const char *)scan) + 1;
					matched++;
				}

				int scanIndex = (int)(scan - tmp.data()) - 1;

				while (scanIndex >= 0 && writePosition >= 0 && wanted > 0) {
					terms[writePosition] = tmp[scanIndex];

					if (scanIndex == 0 || tmp[scanIndex - 1] == 0) {
						wanted--;
						lowerCount++;
					}

					writePosition--;
					scanIndex--;
				}
			}
		}

		if (wanted == 0)
			break;

		if (currentPage == 0) {
			list->error.setApi(4, 0xFEA0, kReOriginIndexMatch);
			break;
		}

		work.stringBuffer = terms;
		work.stringBufferSize = list->bufferSize;
		work.stringCapacity = list->capacity;
		work.stringCount = 0;
		work.stringUsed = 0;
		work.stringOffsets = context->termOffsets.data();
		work.firstWord = 0;
		work.mode = kReDecodeModeCount;
		work.wantedWords = list->capacity;

		currentPage--;
		sfDecode(wordBytes, length, currentPage, 0, context, info);
		skip = (int16)(uint16)(work.wordCounter + 1);
	}

	if (writePosition + 1 > 0 && upperEnd > writePosition + 1)
		memmove(terms, terms + writePosition + 1, upperEnd - (writePosition + 1));

	list->count = (uint16)(lowerCount + upperCount);

	reIdxMchCleanup(list, 0x5A);

	return list->error.severity;
}

uint16 ReferenceEngine::reIdxMchCleanup(ReIndexList *list, uint16 stage) {
	ReError *error = &list->error;

	if (stage > 0x0A) {
		if (sleepDatabase(error, 0, (uint16)list->database) == kReStatusFailed) {
			error->setInternal(8, 0xFF10, kReOriginIndexMatch);
			return kReStatusFailed;
		}
	}

	switch (stage) {
	case 0x0A:
		error->setInternal(8, 0xFF06, kReOriginIndexMatch);
		break;

	case 0x0F:
		error->setApi(8, 0xFE29, kReOriginIndexMatch);
		break;

	case 0x3C:
		error->setApi(8, 0xFEA2, kReOriginIndexMatch);
		break;

	case 0x41:
		error->setApi(4, 0xFEA2, kReOriginIndexMatch);
		break;

	default:
		break;
	}

	return kReStatusFailed;
}

void ReferenceEngine::iniDecodeForRe(ReDbFile *header) {
	ReInfoBlock &info = header->info;

	info.pageSize = header->pageSize2;
	info.codeBlob = &header->tabC8;
	info.codeOffsets = &header->tabD2;
	info.codeLengths = &header->tabDC;
	info.pageKeys = &header->tabE6;
	info.keyLength = (byte)header->low0E6;
	info.pageCount = header->count0E6;
	info.codeWidth = header->field0E8;
	info.maxDirectCode = header->count0C8;

	for (uint32 i = 0; i < header->sections.size(); i++) {
		if (header->sections[i].type == kReSectionIndex && (header->sections[i].id == 2 || header->sections[i].id == 1)) {
			info.pageBase = header->sections[i].dataBase;
			break;
		}
	}
}

void ReferenceEngine::sfClrPos(ReWorkArea &work) {
	for (byte i = 0; i < 4; i++) {
		for (byte j = 0; j < 6; j++)
			work.positionTable[7 * i + j] = 0;
	}
}

uint16 ReferenceEngine::sfDecode(const byte *word, int length, int page, int count, ReDbContext *context, const ReInfoBlock &info) {
	if (length < 1)
		return kReDecodeNotFound;

	if (context->work.subMode == 0)
		return kReStatusFailed;

	return sfReDecode(context, info, count, page, length, word);
}

int ReferenceEngine::sfBisrch(const byte *word, int first, int last, int &duplicates, const ReInfoBlock &info) const {
	byte key[256] = {};
	int keyLength = info.keyLength;
	int filled = 0;
	int index = first;

	duplicates = 0;

	if (info.pageKeys == nullptr || (uint32)info.pageCount * kReKeySize > info.pageKeys->data.size()) {
		warning("ReferenceEngine::sfBisrch(): the page key table is not initialised");
		return 0;
	}

	const byte *keys = info.pageKeys->data.data();

	while (filled < keyLength && index <= last) {
		key[filled] = word[index];
		filled++;
		index++;
	}

	memset(key + filled, 0x20, keyLength - filled);

	int low = 0;
	int high = info.pageCount;
	int page = 0;
	int matching = 0;

	while (true) {
		if (high - low < 2) {
			page = low;
			break;
		}

		int middle = (high + low) >> 1;
		int offset = middle * kReKeySize;
		int i = 0;

		page = middle;

		while (i < keyLength) {
			if (keys[offset + i] < key[i]) {
				low = middle;
				break;
			}

			if (keys[offset + i] > key[i]) {
				high = middle;
				break;
			}

			i++;
		}

		if (i == keyLength)
			break;
	}

	while (page != 0 && memcmp(keys + page * kReKeySize, key, keyLength) == 0) {
		page--;
		matching++;
	}

	while ((uint16)(matching - info.pageCount + page + 1) != 0 && memcmp(keys + (matching + page + 1) * kReKeySize, key, keyLength) == 0)
		matching++;

	duplicates = matching;

	return page;
}

uint16 ReferenceEngine::sfAdd1(ReWorkArea &work, uint16 length, byte *text) {
	text[length] = 0;

	if ((int16)work.stringCount >= (int16)work.stringCapacity)
		return kReStatusFailed;

	if ((uint16)(work.stringUsed + length) >= work.stringBufferSize)
		return kReStatusFailed;

	for (uint16 i = 0; i < work.stringCount; i++) {
		if (strcmp((const char *)text, (const char *)work.stringBuffer + work.stringOffsets[i]) == 0)
			return kReDecodeNotFound;
	}

	work.stringOffsets[work.stringCount] = work.stringUsed;
	work.stringCount++;

	memcpy(work.stringBuffer + work.stringUsed, text, length);
	work.stringBuffer[work.stringUsed + length] = 0;
	work.stringUsed = (uint16)(work.stringUsed + length + 1);

	return kReDecodeFound;
}

byte ReferenceEngine::slCap(const byte *text, int start, int end, uint32 *bitmap, const uint32 *classes) const {
	uint16 upper = 0;
	uint16 other = 0;
	uint16 firstUpper = 0;
	int first = start;
	bool overrun = false;

	bitmap[0] = 0;
	bitmap[1] = 0;

	for (int i = start; i <= end; i++) {
		uint32 characterClass = classes[text[i]];

		if ((characterClass & kReClassUpperCase) != 0) {
			upper++;

			uint16 position = (uint16)(i - start);
			uint16 offset = (uint16)((position & 0xFFE7) >> 3);

			if (offset < 8) {
				bitmap[offset >> 2] |= shiftLeft32(1, 0x1F - (position & 0x1F));
			} else if (!overrun) {
				warning("ReferenceEngine::slCap(): the case bitmap has no room for the character %d", position);
				overrun = true;
			}

			if (first == i)
				firstUpper++;
		} else if ((characterClass & kReClassLetter) != 0) {
			other++;
		} else {
			first++;
		}
	}

	if (firstUpper != 0 && upper == 1)
		return 1;

	if (other != 0 && upper != 0)
		return 3;

	if (upper != 0)
		return 2;

	return 0;
}

void ReferenceEngine::slRecap(byte *word, int length, const uint32 *mask, byte caseClass, const uint32 *classes) const {
	if (word[0] == 0)
		return;

	if (caseClass < 3) {
		if (caseClass == 1) {
			int i = 0;

			while (i < length && (classes[word[i]] & kReClassLetter) == 0)
				i++;

			if (i >= length) {
				warning("ReferenceEngine::slRecap(): the word has no letter");
				return;
			}

			if ((classes[word[i]] & kReClassLowerCase) != 0)
				word[i] -= 0x20;
		} else if (caseClass == 2) {
			for (int i = 0; i < length; i++) {
				if ((classes[word[i]] & kReClassLowerCase) != 0)
					word[i] -= 0x20;
			}
		}
	} else {
		for (int i = 0; i < length && i < kReMaxCasePositions; i++) {
			uint32 part = mask[0];

			if (i >= 32)
				part = mask[1];

			if ((part & shiftLeft32(1, 0x1F - (i & 0x1F))) != 0 && (classes[word[i]] & kReClassLowerCase) != 0)
				word[i] -= 0x20;
		}
	}
}

uint32 ReferenceEngine::shiftLeft32(uint32 value, uint16 count) const {
	count &= 0xFF;

	if (count >= 32)
		return 0;

	return value << count;
}

uint16 ReferenceEngine::sfReDecode(ReDbContext *context, const ReInfoBlock &info, int count, int page, int length, const byte *word) {
	ReWorkArea &work = context->work;
	const uint32 *classes = info.characterClasses;
	const uint16 mode = work.mode;
	const uint16 pageSize = info.pageSize;
	const uint16 bufferSize = (uint16)(info.maxIndexWord + 1);

	if (length < 1)
		return kReDecodeNotFound;

	if (mode != kReDecodeModeCollect && mode != kReDecodeModeClosest && mode != kReDecodeModeCount && mode != kReDecodeModeList) {
		warning("ReferenceEngine::sfReDecode(): the search mode %d is not supported", mode);
		return kReDecodeNotFound;
	}

	if (work.subMode != 2) {
		warning("ReferenceEngine::sfReDecode(): the search sub mode %d is not supported", work.subMode);
		return kReDecodeNotFound;
	}

	if (classes == nullptr || info.codeBlob == nullptr || info.codeOffsets == nullptr || info.codeLengths == nullptr || pageSize == 0 || context->indexPageBuffer.size() < pageSize || work.workBuffer.size() < kReWorkAreaBuffers * (uint32)bufferSize) {
		warning("ReferenceEngine::sfReDecode(): the index is not initialised");
		return kReDecodeNotFound;
	}

	const byte *blob = info.codeBlob->data.data();
	byte *wordBuffer = work.workBuffer.data();
	byte *recapBuffer = wordBuffer + 7 * bufferSize;
	byte *pageBuffer = context->indexPageBuffer.data();
	bool deltaMarker = false;

	if ((int16)info.field06 >= 7)
		deltaMarker = (info.field08 & 2) != 0;

	bool pageDecides = false;
	bool hitOnPage = false;
	bool realCase = false;
	byte caseClass = 0;
	uint16 completedLength = 0;
	uint32 mask[2] = {};
	bool firstPage = true;

	if (count != 0 && mode == kReDecodeModeCollect) {
		pageDecides = true;
		page++;
		count--;
	}

	while (true) {
		if (!firstPage || work.currentPage != (uint16)page) {
			uint32 offset = (uint32)((int32)(int16)pageSize * (int32)(int16)page) + info.pageBase;

			if (!context->file.seek(offset, SEEK_SET)) {
				if (firstPage)
					work.currentPage = 0;

				return kReDecodeNotFound;
			}

			if (context->file.read(pageBuffer, pageSize) != pageSize) {
				if (!firstPage)
					work.currentPage = 0;

				return kReDecodeNotFound;
			}

			work.currentPage = (uint16)page;
		}

		if (firstPage)
			work.wordCounter = 0xFFFF;

		int bits = 0;
		uint32 accumulator = 0;
		int position = 0;
		uint16 state = kReStateHeader;
		int wordLength = 0;
		int previousLength = 0;
		uint32 entryNumber = 0;
		uint32 delta = 0;
		int remaining = 0;
		bool leavePage = false;

		mask[0] = 0;
		mask[1] = 0;

		while (true) {
			if (position >= pageSize)
				break;

			int need = info.codeWidth - bits;
			uint32 code = (accumulator << need) & 0xFFFF;

			if (need > 8) {
				if (position >= pageSize - 1)
					break;

				code |= pageBuffer[position] << (need - 8);
				position++;
				bits += 8;
			}

			int shift = bits - info.codeWidth + 8;
			byte value = pageBuffer[position];

			code |= value >> shift;
			accumulator = value & ((1 << shift) - 1);
			position++;
			bits = bits + 8 - info.codeWidth;

			if (code == 0)
				break;

			if (code > info.maxDirectCode || code * 2 + 2 > info.codeOffsets->data.size() || code >= info.codeLengths->data.size()) {
				warning("ReferenceEngine::sfReDecode(): the code %d is outside of the code tables", code);
				return kReDecodeNotFound;
			}

			uint16 codeOffset = READ_LE_UINT16(info.codeOffsets->data.data() + code * 2);
			uint16 codeLength = info.codeLengths->data[code];

			if ((uint32)codeOffset + codeLength > info.codeBlob->data.size()) {
				warning("ReferenceEngine::sfReDecode(): the code %d is outside of the code data", code);
				return kReDecodeNotFound;
			}

			const byte *expansion = blob + codeOffset;

			for (uint16 k = 0; k < codeLength; k++) {
				byte b = expansion[k];

				if (state == kReStateHeader) {
					wordLength = (int16)(previousLength - (b & 0x3F));

					if (wordLength < 0 || wordLength >= bufferSize) {
						warning("ReferenceEngine::sfReDecode(): the word length %d is outside of the word buffer", wordLength);
						return kReDecodeNotFound;
					}

					if (realCase) {
						if (wordLength < 0x20) {
							mask[0] &= ~(shiftLeft32(1, (uint16)(0x20 - wordLength)) - 1);
							mask[1] = 0;
						} else {
							mask[1] &= ~(shiftLeft32(1, (uint16)(0x40 - wordLength)) - 1);
						}

						if ((b & 0x80) == 0)
							mask[0] &= 0x7FFFFFFF;
					} else {
						mask[0] = 0;
						mask[1] = 0;
					}

					if ((b & 0xC0) != 0) {
						if ((b & 0x80) != 0) {
							mask[0] |= 0x80000000;
							caseClass = 1;
						}

						if ((b & 0x40) != 0) {
							realCase = true;

							if ((b & 0x80) != 0) {
								uint32 allUpper = ~(shiftLeft32(1, (uint16)(0x20 - wordLength)) - 1);

								if (allUpper == mask[0] || wordLength == 0)
									caseClass = 2;
								else
									caseClass = 3;
							} else {
								caseClass = 3;
							}
						}
					} else {
						caseClass = 0;
						realCase = false;
					}

					state = kReStateCharacters;
				} else if (state == kReStateCharacters) {
					if (b == 7)
						continue;

					if (b == 0x0A) {
						warning("ReferenceEngine::sfReDecode(): the base form block is not supported");
						return kReDecodeNotFound;
					}

					if (b < 8) {
						wordBuffer[wordLength] = 0;

						if (pageDecides) {
							int comparison = strcmp((const char *)wordBuffer, (const char *)word);

							if (comparison >= 0) {
								pageDecides = false;
								page -= 2;
								count += 2;
							}

							if (count != 0) {
								leavePage = true;
								break;
							}

							pageDecides = false;
						}

						delta = 0;
						state = kReStateSkip;
						remaining = b + 3;
					} else if (!realCase) {
						if (wordLength + 1 >= bufferSize) {
							warning("ReferenceEngine::sfReDecode(): the word is longer than the word buffer");
							return kReDecodeNotFound;
						}

						wordBuffer[wordLength] = b;
						wordLength++;
					} else if ((classes[b] & kReClassUpperCase) == 0) {
						if (wordLength + 1 >= bufferSize) {
							warning("ReferenceEngine::sfReDecode(): the word is longer than the word buffer");
							return kReDecodeNotFound;
						}

						wordBuffer[wordLength] = b;
						wordLength++;

						if (caseClass == 2 && wordLength != 1)
							caseClass = 3;
					} else {
						if (wordLength + 1 >= bufferSize) {
							warning("ReferenceEngine::sfReDecode(): the word is longer than the word buffer");
							return kReDecodeNotFound;
						}

						wordBuffer[wordLength] = b + 0x20;
						wordLength++;

						if (wordLength < kReMaxCasePositions) {
							int casePosition = wordLength - 1;
							uint32 bit = shiftLeft32(1, 0x1F - (casePosition & 0x1F));

							if (casePosition < 32)
								mask[0] |= bit;
							else
								mask[1] |= bit;
						}

						if (wordLength == 2) {
							if (caseClass == 0 || caseClass == 3) {
								if ((classes[wordBuffer[0]] & kReClassLetter) != 0)
									caseClass = 3;
								else
									caseClass = 1;
							} else {
								caseClass = 2;
							}
						} else if (caseClass != 2) {
							int i = 0;

							while (wordLength - 1 > i && (classes[wordBuffer[i]] & kReClassLetter) == 0)
								i++;

							if (wordLength - i - 1 != 0)
								caseClass = 3;
							else
								caseClass = 1;
						}
					}
				} else if (state == kReStateSkip) {
					state = kReStateDelta;
				} else if (state == kReStateDelta) {
					if (remaining < 4)
						delta = (delta << 8) | b;

					remaining--;

					if (remaining != 0)
						continue;

					if (deltaMarker && delta == 0x0FFFFF)
						delta = (uint32)(-(int32)entryNumber);
					else if ((delta & 0x800000) != 0)
						delta = delta - 0x1000000;

					entryNumber = entryNumber + delta;
					state = kReStateHeader;
					completedLength = (uint16)wordLength;
					previousLength = wordLength;

					if (previousLength > 63)
						previousLength = 63;

					work.wordCounter++;

					if (mode == kReDecodeModeList) {
						if ((int16)work.wordCounter < (int16)work.firstWord)
							continue;

						memcpy(recapBuffer, wordBuffer, completedLength);
						recapBuffer[completedLength] = 0;
						slRecap(recapBuffer, completedLength, mask, caseClass, classes);
						sfAdd1(work, completedLength, recapBuffer);

						if (work.stringCount == work.wantedWords)
							return 0;

						continue;
					}

					if (mode == kReDecodeModeCount)
						continue;

					uint16 common = 0;

					if (length == completedLength || hitOnPage || mode == kReDecodeModeClosest) {
						while (common < length && common < completedLength && wordBuffer[common] == word[common])
							common++;
					}

					if (common == length && common == completedLength) {
						if (mode == kReDecodeModeClosest) {
							memcpy(recapBuffer, wordBuffer, completedLength);
							recapBuffer[completedLength] = 0;
							slRecap(recapBuffer, completedLength, mask, caseClass, classes);
							sfAdd1(work, completedLength, recapBuffer);
							return 0;
						}

						if ((int32)entryNumber > 0) {
							if (info.pageSize1 <= work.hitCount)
								return kReDecodeFound;

							if (work.hitCount >= work.hits.size() || work.hitCount >= context->pageBuffer1.size()) {
								warning("ReferenceEngine::sfReDecode(): the hit %d is outside of the hit tables", work.hitCount);
								return kReDecodeFound;
							}

							work.hits[work.hitCount].address = entryNumber;
							context->pageBuffer1[work.hitCount] = caseClass;
							work.hitCount++;
						}

						hitOnPage = true;
					} else if (word[common] < wordBuffer[common]) {
						if (mode == kReDecodeModeClosest) {
							memcpy(recapBuffer, wordBuffer, completedLength);
							recapBuffer[completedLength] = 0;
							slRecap(recapBuffer, completedLength, mask, caseClass, classes);
							sfAdd1(work, completedLength, recapBuffer);
							return 0;
						}

						position = pageSize;
					}
				}
			}

			if (leavePage)
				break;
		}

		page++;

		int pagesLeft = count;
		count--;

		if (pagesLeft == 0)
			break;

		firstPage = false;
	}

	if (hitOnPage)
		return kReDecodeFound;

	if (work.stringCount > 0 || work.hitCount > 0)
		return kReDecodeFound;

	if (mode == kReDecodeModeClosest && work.stringCount == 0) {
		memcpy(recapBuffer, wordBuffer, completedLength);
		recapBuffer[completedLength] = 0;
		slRecap(recapBuffer, completedLength, mask, caseClass, classes);
		sfAdd1(work, completedLength, recapBuffer);
		return 0;
	}

	return kReDecodeNotFound;
}

} // End of namespace Topgun

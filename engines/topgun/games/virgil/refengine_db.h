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

#ifndef TOPGUN_GAMES_VIRGIL_REFENGINE_DB_H
#define TOPGUN_GAMES_VIRGIL_REFENGINE_DB_H

#include "common/array.h"
#include "common/file.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Topgun {

enum ReDatabaseConstants {
	kReFileHeaderSize = 0x400,
	kReSectionHeaderMinimum = 0xA2,
	kReBitFileBufferSize = 0x100,
	kReBitFileInvalidCode = 0xFFFF,
	kReCacheElementSize = 4,
	kReCacheCapacity = 0x28,
	kReTokenCacheElementSize = 0xA6,
	kReTokenCacheCapacity = 0x10,
	kReDecodeStackSize = 100,
	kReWorkAreaBuffers = 8,
	kReSpellingBufferSize = 0x48,
	kReDirectoryEntrySize = 12,
	kReDescriptorSize = 16,
	kReDefaultIndexTerms = 20,
	kReDecodeModeCollect = 3,
	kReDecodeModeClosest = 0x0D,
	kReDecodeModeCount = 0x0E,
	kReDecodeModeList = 0x0F,
	kReDecodeNotFound = 0x0B,
	kReDecodeFound = 0x0A,
	kReKeySize = 4,
	kReMaxCasePositions = 64,
	kReTokenDefaultCapacity = 0x400,
	kReGrammarStackSize = 0x40,
	kReAttributeCounters = 8,
	kReListCounters = 16,
	kReGrammarStart = 0x4000,
	kReGrammarEnd = 0xFFFE,
	kReGrammarText = 1,
	kReGrammarProgramBase = 0xC000,
	kReGrammarListEnd = 0xFFFF,
	kReTokenCodeNewline = 0x1000,
	kReTokenCodeGlyphFirst = 0x1C00,
	kReTokenCodeGlyphLast = 0x1FFF,
	kReTokenCodeSpecialFirst = 0x1D00,
	kReElementAttribute = 14,
	kReElementLiteral = 15,
	kReElementCodeFirst = 0x10,
	kReLexerIdle = 0xFFFF,
	kReLexerTag = 1,
	kReLexerAttributeStart = 2,
	kReLexerAttribute = 3,
	kReLexerAttributeEnd = 4,
	kReLexerTerminal = 0x20,
	kReLexerAttributeValue = 0x2E00
};

enum ReDecodeState {
	kReStateHeader = 0,
	kReStateCharacters = 1,
	kReStateDelta = 2,
	kReStateSkip = 3
};

enum ReCharacterClass {
	kReClassUpperCase = 0x40000000,
	kReClassLowerCase = 0x20000000,
	kReClassDigit = 0x08000000,
	kReClassLetter = 0x60000040
};

enum ReSectionType {
	kReSectionEntries = 1,
	kReSectionIndex = 2
};

enum ReTableId {
	kReTableBlocks = 0x0A,
	kReTablePhraseP = 0x14,
	kReTablePhraseQ = 0x1E,
	kReTableToc = 0x28,
	kReTablePhraseBlob = 0x3C,
	kReTableTokens50 = 0x50,
	kReTableTokens5A = 0x5A,
	kReTableC8 = 0xC8,
	kReTableD2 = 0xD2,
	kReTableDC = 0xDC,
	kReTableE6 = 0xE6,
	kReTableF0 = 0xF0,
	kReTableFA = 0xFA,
	kReTable104 = 0x104,
	kReTable10E = 0x10E,
	kReTable118 = 0x118,
	kReTable122 = 0x122,
	kReTable12C = 0x12C
};

enum ReFileHeaderOffset {
	kReHeaderCheckA = 0x180,
	kReHeaderRevision = 0x182,
	kReHeaderCheckC = 0x184,
	kReHeaderCheckD = 0x186,
	kReHeaderField97 = 0x2BC,
	kReHeaderDatabaseType = 0x2C0,
	kReHeaderField9b = 0x2E2,
	kReHeaderFormatVersion = 0x314,
	kReHeaderSectionCount = 0x316,
	kReHeaderDirectory = 0x31A,
	kReHeaderSectionUnit = 0x31C,
	kReHeaderCapabilities = 0x31E
};

enum ReSectionHeaderOffset {
	kReSectionType = 0x00,
	kReSectionId = 0x02,
	kReSectionFlags = 0x19,
	kReSectionWord1A = 0x1A,
	kReSectionBlocks = 0x1E,
	kReSectionDescriptorCount = 0x50,
	kReSectionDescriptorOffset = 0x54,
	kReSectionByte5D = 0x5D,
	kReSectionLastEntry = 0x68,
	kReSectionEntriesPerBlock = 0x72,
	kReSectionPageSize1 = 0x74,
	kReSectionCodeWidth = 0x76,
	kReSectionMaxEntryLength = 0x78,
	kReSectionWord7A = 0x7A,
	kReSectionPageSize = 0x8C,
	kReSectionMaxIndexWord = 0x92,
	kReSectionField94 = 0x94,
	kReSectionFieldA0 = 0xA0
};

enum ReErrorOrigin {
	kReOriginApplication = 0x82,
	kReOriginDatabase = 0xFA,
	kReOriginLock = 0x118,
	kReOriginIndexMatch = 0xDC,
	kReOriginEntryList = 0x136,
	kReOriginDecompress = 0x12C,
	kReOriginGet = 0x168,
	kReOriginHeader = 0x1BD,
	kReOriginHeadword = 0x1C2,
	kReOriginHeadwordDetails = 0x1CC,
	kReOriginIndexList = 0x1D6,
	kReOriginVerify = 0x352,
	kReOriginTokenize = 0x131,
	kReOriginToken = 0x34A,
	kReOriginTokenGet = 0x34C,
	kReOriginTokenStart = 0x34E,
	kReOriginTokenStop = 0x350,
	kReOriginLoadFile = 0x1F4,
	kReOriginOpenDatabase = 0x1FE
};

enum ReOpenState {
	kReOpenStateAsleep = 0,
	kReOpenStateSleepMode = 2,
	kReOpenStateAwake = 4,
	kReOpenStateFresh = 0x0A,
	kReOpenModeIdle = 0x0A,
	kReOpenModeDatabase = 0x0C,
	kReOpenModeIndexList = 0x12,
	kReOpenModeTokens = 0x16,
	kReOpenModeEntryList = 0x1A,
	kReOpenModeAny = 0x22
};

struct ReError {
	uint16 severity = 0;
	uint16 warning = 0;
	uint16 apiError = 0;
	uint16 internalError = 0;
	uint16 where = 0;

	void clear();
	void setInternal(uint16 kind, uint16 code, uint16 origin);
	void setApi(uint16 kind, uint16 code, uint16 origin);
};

struct ReSection {
	uint16 type = 0;
	uint16 id = 0;
	uint32 offset = 0;
	uint32 dataBase = 0;
};

struct ReDescriptor {
	uint16 id = 0;
	uint32 offset = 0;
	uint32 field6 = 0;
	uint16 count = 0;
	uint32 size = 0;
};

struct ReTable {
	Common::Array<byte> data;

	bool loaded() const {
		return !data.empty();
	}
};

class ReCache {
public:
	void allocate(uint16 elementSize, uint16 capacity);
	void clear();
	byte *get(uint16 &key);
	byte *last();
	uint16 add(const byte *source, uint16 key);

private:
	uint16 _used = 0;
	uint16 _shift = 0;
	uint16 _capacity = 0;
	uint16 _elementSize = 0;
	Common::Array<byte> _data;
};

class ReBitFile {
public:
	void allocate(Common::File *file, uint8 width, uint16 bufferSize, uint32 limit, uint32 base);
	void init(Common::File *file, uint8 width, uint16 bufferSize, uint32 limit, uint32 base);
	int32 seek(int32 target, int8 mode);
	uint16 readCode();
	uint32 codeIndex() const;
	uint16 codesLeft() const;

private:
	uint8 _width = 0;
	int8 _shift = 0;
	uint16 _codesLeft = 0;
	uint16 _temp = 0;
	uint16 _word = 0;
	uint16 _mask = 0;
	uint16 _readPointer = 0;
	uint16 _bufferSize = 0;
	uint32 _base = 0;
	uint32 _position = 0;
	uint32 _limit = 0;
	uint32 _requested = 0;
	uint32 _received = 0;
	Common::File *_file = nullptr;
	Common::Array<byte> _buffer;

	uint16 bufferWord();
};

struct ReInfoBlock {
	uint16 field06 = 0;
	byte field08 = 0;
	byte indexFlags = 0;
	uint16 sizeFA = 0;
	byte formatRevision = 0;
	const uint32 *characterClasses = nullptr;
	uint16 maxIndexWord = 0;
	uint16 pageSize1 = 0;
	uint16 sizeF0 = 0;
	uint16 size10E = 0;
	byte count10E = 0;
	uint16 size104 = 0;
	uint16 pageSize = 0;
	uint32 pageBase = 0;
	const ReTable *codeBlob = nullptr;
	const ReTable *codeOffsets = nullptr;
	const ReTable *codeLengths = nullptr;
	const ReTable *pageKeys = nullptr;
	uint16 pageCount = 0;
	uint16 codeWidth = 0;
	uint16 maxDirectCode = 0;
	byte keyLength = 0;
};

struct ReDbFile {
	Common::String fileName;
	Common::Array<ReSection> sections;
	uint32 field97 = 0;
	uint16 field9b = 0;
	uint16 databaseType = 0;
	byte typeFlags = 0;
	byte indexFlags = 0;
	uint16 formatVersion = 0;
	uint16 formatRevision = 0;
	uint16 capabilities = 0;
	byte booleanSearch = 0;
	ReTable blockTable;
	ReTable tab122;
	uint16 count122 = 0;
	ReTable tab12C;
	uint16 field0BE = 0;
	ReTable tabE6;
	uint16 low0E6 = 0;
	uint16 count0E6 = 0;
	uint16 pageSize2 = 0;
	ReTable tabC8;
	uint16 size0C8 = 0;
	uint16 count0C8 = 0;
	ReTable tabD2;
	uint16 count0D2 = 0;
	ReTable tabDC;
	uint16 field0E8 = 0;
	ReTable booleanE6;
	uint16 booleanLow0E6 = 0;
	uint16 booleanCount0E6 = 0;
	uint16 pageSize3 = 0;
	ReTable booleanC8;
	uint16 booleanSize0C8 = 0;
	uint16 booleanCount0C8 = 0;
	ReTable booleanD2;
	uint16 booleanCount0D2 = 0;
	ReTable booleanDC;
	uint16 field10E = 0;
	uint16 phraseCodes = 0;
	uint32 streamBlocks512 = 0;
	uint32 lastEntry = 0;
	ReTable phraseP;
	ReTable phraseQ;
	uint16 substitutionCount = 0;
	uint16 maxIndexWord = 0;
	uint16 maxEntryLength = 0;
	uint16 maxWord2 = 0;
	uint16 pageSize1 = 0;
	ReTable tabFA;
	uint16 field138 = 0;
	uint16 field13A = 0;
	uint16 field13C = 0;
	uint16 field13E = 0;
	ReTable tab104;
	ReTable tabF0;
	ReTable tab10E;
	Common::Array<uint16> substitutionA;
	Common::Array<uint16> substitutionB;
	Common::Array<byte> lengthA;
	Common::Array<byte> lengthB;
	uint16 size118 = 0;
	ReTable tab118;
	uint16 codeWidth = 0;
	uint16 blockShift = 0;
	uint16 blockCount = 0;
	uint16 tocBlocks = 0;
	ReTable tocTable;
	uint16 phraseNodeStart = 0;
	ReTable phraseBlob;
	uint16 blobSize = 0;
	uint16 endCode = 0;
	ReTable tokenTable50;
	ReTable tokenTable5A;
	uint32 dfaPoolOffset = 0;
	uint32 grammarAlternativesOffset = 0;
	uint32 grammarSequencesOffset = 0;
	uint32 grammarAcceptOffset = 0;
	uint32 grammarProgramsOffset = 0;
	uint32 streamBase = 0;
	ReInfoBlock info;
};

struct ReEntry {
	uint32 address = 0;
	Common::String text;
};

struct ReWorkArea {
	uint16 mode = 0;
	uint16 subMode = 0;
	uint16 attributes = 0;
	uint16 currentPage = 0xFFFF;
	uint16 stringCount = 0;
	uint16 stringCapacity = 0;
	uint16 stringUsed = 0;
	byte *stringBuffer = nullptr;
	uint16 stringBufferSize = 0;
	uint16 *stringOffsets = nullptr;
	uint16 hitCount = 0;
	uint16 baseCount = 0;
	byte positionTable[28] = {};
	byte baseIndex = 0;
	Common::Array<ReEntry> hits;
	uint16 wordCounter = 0;
	uint16 firstWord = 0;
	uint16 wantedWords = 0;
	uint16 field138 = 0;
	uint16 field13A = 0;
	uint16 field13C = 0;
	uint16 field13E = 0;
	Common::Array<byte> workBuffer;
	byte field82[kReSpellingBufferSize] = {};
};

struct ReGrammarState {
	uint16 stack[kReGrammarStackSize] = {};
	uint16 depth = 0;
	uint16 mode = 0;
	uint16 resume = 0;
	uint16 tokenCount = 0;
	uint16 mark = 0;
	byte counters[kReAttributeCounters] = {};
	byte listCounters[kReListCounters] = {};
	byte type = 0;
	byte skipNext = 0;
	byte keepNewline = 0;
};

struct ReTokenState {
	uint32 entry = 0;
	uint16 consumed = 0;
	uint16 size = 0;
	Common::Array<byte> buffer;
};

struct ReDbContext {
	ReError *error = nullptr;
	uint32 lastEntry = 0;
	uint32 lastPosition = 0;
	uint16 lastSkip = 0;
	Common::File file;
	Common::Array<byte> pageBuffer1;
	Common::Array<byte> pageBuffer2;
	Common::Array<byte> indexPageBuffer;
	Common::Array<uint16> termOffsets;
	uint32 basePosition = 0;
	uint16 matchCount = 0;
	ReWorkArea work;
	ReBitFile bitFile;
	ReCache cache1;
	ReCache cache2;
	ReGrammarState grammar;
	ReTokenState *tokenState = nullptr;
	uint32 cookie = 0;

	~ReDbContext() {
		delete tokenState;
	}
};

struct ReEntryRecord {
	uint32 entry = 0;
	uint16 produced = 0;
	byte *buffer = nullptr;
	uint16 bufferSize = 0;
	uint16 mode = 0;
	uint16 byteCount = 0;
};

struct ReFileElement {
	uint16 id = 0;
	uint16 applicationId = 0;
	Common::String fileName;
	int16 referenceCount = 0;
	ReDbFile *header = nullptr;

	~ReFileElement() {
		delete header;
	}
};

struct ReOpenElement {
	uint16 id = 0;
	uint16 applicationId = 0;
	uint16 mode = 0;
	uint16 state = 0;
	ReFileElement *fileElement = nullptr;
	ReDbContext *context = nullptr;

	~ReOpenElement() {
		delete context;
	}
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_VIRGIL_REFENGINE_DB_H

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

#ifndef TOPGUN_GAMES_VIRGIL_REFENGINE_H
#define TOPGUN_GAMES_VIRGIL_REFENGINE_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/games/virgil/refengine_db.h"

namespace Topgun {

enum ReStatus {
	kReStatusOk = 0,
	kReStatusFailed = 8
};

enum ReObjectType {
	kReTypeApplication = 510,
	kReTypeDatabase = 520,
	kReTypeIndexList = 530,
	kReTypeEntryList = 540,
	kReTypeTokenSet = 555
};

enum ReOperation {
	kReOperationNext = 430,
	kReOperationOpen = 470,
	kReOperationClose = 480,
	kReOperationRandom = 490
};

enum ReOption {
	kReOptionDefault = 100,
	kReOptionIndexList = 180,
	kReOptionEntryList = 240,
	kReOptionContents = 160,
	kReOptionTokens = 495
};

enum ReTokenFlags {
	kReTokenKeepNewline = 0x01,
	kReTokenSpace = 0x02,
	kReTokenNewField = 0x04,
	kReTokenAttribute = 0x08,
	kReTokenBreak = 0x10,
	kReTokenLink = 0x20,
	kReTokenGlyph = 0x40,
	kReTokenPending = 0x80
};

enum ReAttribute {
	kReAttributeMedium = 0x01,
	kReAttributeItalic = 0x02,
	kReAttributeUnderline = 0x04,
	kReAttributeSmall = 0x10,
	kReAttributeRaised = 0x20,
	kReAttributeUpperCase = 0x40,
	kReAttributeHidden = 0x80
};

struct ReObject {
	virtual ~ReObject() {}
};

struct ReApplication : public ReObject {
	uint16 id = 0;
	byte attributes[4] = {};
	char version[9] = {};
	ReError error;
};

struct ReDatabase : public ReObject {
	Common::String fileName;
	uint16 attributes = 0;
	uint32 cookie = 0;
	uint16 applicationId = 0;
	uint16 databaseType = 0;
	byte flags[4] = {};
	uint16 formatRevision = 0;
	uint16 capabilities = 0;
	uint32 signature = 0;
	uint16 field9b = 0;
	int16 id = 0;
	uint32 lastEntry = 0;
	uint16 maxEntryLength = 0;
	uint16 maxIndexWord = 0;
	uint16 maxWord2 = 0;
	uint16 maxHits = 0;
	uint16 field0BE = 0;
	ReError error;
};

struct ReEntryList : public ReObject {
	Common::String word;
	byte mode = 0;
	int16 database = 0;
	uint32 unk_09 = 0;
	uint32 signature = 0;
	uint16 capacity = 0;
	ReError error;
	uint16 count = 0;
	Common::Array<ReEntry> entries;
};

struct ReIndexList : public ReObject {
	Common::String word;
	int16 database = 0;
	uint32 unk_0D = 0;
	uint32 signature = 0;
	uint16 capacity = 0;
	uint16 bufferSize = 0;
	ReError error;
	uint16 count = 0;
	Common::Array<byte> terms;
};

struct ReToken {
	char *text = nullptr;
	byte length = 0;
	byte type = 0;
	byte link = 0;
	byte flags = 0;
	byte attribute = 0;
};

struct ReTokenSet : public ReObject {
	uint32 entry = 0;
	int16 database = 0;
	byte mode = 0;
	uint16 textUsed = 0;
	uint32 unk_0E = 0;
	uint16 capacity = 0;
	uint16 delivered = 0;
	ReError error;
	int16 count = 0;
	Common::Array<char> textBuffer;
	Common::Array<ReToken> tokens;
};

struct ReTokenElement {
	uint16 code = 0;
	uint16 skip = 0;
	ReToken token;
	ReTokenSet *set = nullptr;
	ReDbContext *context = nullptr;
	const ReDbFile *header = nullptr;
};

struct ReTokenReader {
	uint16 cursor = 0;
	int16 remaining = 0;
	ReTokenState *state = nullptr;
	bool done = false;
};

class ReferenceEngine {
public:
	~ReferenceEngine();

	uint16 reMemory(ReObject *&object, const ReObject *parent, uint16 type, uint16 operation, uint16 count);
	uint16 reApp(ReApplication *application, uint16 option, uint16 operation);
	uint16 reDb(ReDatabase *database, uint16 option, uint16 operation);
	uint16 reEntLst(ReEntryList *list, uint16 option, uint16 operation);
	uint16 reIdxLst(ReIndexList *list, uint16 option, uint16 operation);
	uint16 reToken(ReTokenSet *tokenSet, uint16 option, uint16 operation);

private:
	Common::Array<ReObject *> _objects;
	Common::Array<uint16> _applications;
	Common::Array<ReFileElement *> _fileElements;
	Common::Array<ReOpenElement *> _openElements;

	// Application
	void initReAttributes(ReApplication *application);
	uint16 reOpenApplication();
	uint16 openApplication();
	uint16 reCloseApplication(uint16 id);
	uint16 closeApplication(uint16 id);
	uint16 closeDatabasesOfApplication(ReApplication *application);

	// Database
	void fillDatabaseFlags(const ReDbFile *header, ReDatabase *database);
	uint16 openDatabase(ReDatabase *database);
	uint16 verifyDbFiles(const Common::String &fileName);
	uint16 failOpenDatabase(ReError *error, uint16 stage, bool created, ReFileElement *fileElement, ReOpenElement *openElement);
	ReFileElement *getDbElement(const Common::String &fileName, uint16 applicationId);
	ReFileElement *createDbElement();
	uint16 deleteDbElement(uint16 id);
	ReOpenElement *getVdbElement(uint16 id);
	ReOpenElement *createVdbElement();
	uint16 deleteVdbElement(uint16 id);
	uint16 wakeDatabase(ReError *error, ReDbContext *&context, ReDbFile *&header, uint16 mode, uint16 id);
	uint16 sleepDatabase(ReError *error, uint16 flag, uint16 id);
	uint16 unlockOpenDatabase(const ReError *error);
	uint16 closeDatabase(ReDatabase *database);
	uint16 closeDatabaseInternal(ReError *error, uint16 id);

	// Database file
	uint16 loadDatabaseFile(const Common::String &fileName, ReDbFile *header, ReError *error);
	uint16 failLoadDatabaseFile(ReError *error, uint16 stage);
	void fillInfoBlock(ReDbFile *header);
	const uint32 *lngToA(uint16 language) const;
	uint16 checkFileHeader(const byte *buffer, uint16 first, uint16 revision, uint16 third, uint16 fourth);
	uint16 readHeaderAndSections(ReError *error, ReDbFile *header, uint16 revision, Common::File &file, const byte *fileHeader);
	uint16 failReadHeader(ReError *error, uint16 stage);
	uint16 checkSectionHeader(ReError *error, const byte *section, uint16 type, uint16 id);
	void setSectionDerivedFields(ReDbFile *header, uint16 id, uint16 type, const byte *section, const byte *fileHeader);
	uint16 loadEntrySection(ReError *error, ReDbFile *header, const Common::Array<byte> &section, uint32 sectionOffset, Common::File &file);
	uint16 failLoadEntrySection(ReError *error, uint16 stage);
	uint16 loadIndexSection(ReError *error, ReDbFile *header, const Common::Array<byte> &section, uint32 sectionOffset, Common::File &file);
	uint16 failLoadIndexSection(ReError *error, uint16 stage);
	uint16 buildSubstitutionTable(ReError *error, ReDbFile *header, uint16 size);
	uint16 loadSectionTable(uint16 mode, ReTable &destination, uint16 id, const Common::Array<ReDescriptor> &descriptors, uint32 baseOffset, Common::File &file);
	uint16 readSectionDescriptors(const Common::Array<byte> &section, Common::Array<ReDescriptor> &descriptors);
	uint16 getDescriptorCount(uint16 id, const Common::Array<ReDescriptor> &descriptors) const;
	uint32 getDescriptorSize(uint16 id, const Common::Array<ReDescriptor> &descriptors) const;
	uint32 getDescriptorField6(uint16 id, const Common::Array<ReDescriptor> &descriptors) const;
	uint16 tocBlockToTable(const ReDbFile *header, const ReTable &tocRaw);

	// Open database
	uint16 initOpenDatabase(const ReDbFile *header, ReDbContext *context, ReDatabase *database);
	uint16 exitInitOpenDatabase(ReError *error, uint16 stage);
	uint16 tocInit(const ReDbFile *header);
	uint8 allocWorkBuffers(Common::Array<byte> &buffers, uint16 size);

	// Entry text
	uint16 decompressEntry(ReDbContext *context, const ReDbFile *header, uint16 mode, uint16 maxLength, byte *out, ReEntryRecord *record);

	// Index search
	uint16 reIdxMch(ReIndexList *list);
	uint16 reIdxMchCleanup(ReIndexList *list, uint16 stage);
	void iniDecodeForRe(ReDbFile *header);
	void sfClrPos(ReWorkArea &work);
	uint16 sfDecode(const byte *word, int length, int page, int count, ReDbContext *context, const ReInfoBlock &info);
	uint16 sfReDecode(ReDbContext *context, const ReInfoBlock &info, int count, int page, int length, const byte *word);
	int sfBisrch(const byte *word, int first, int last, int &duplicates, const ReInfoBlock &info) const;
	uint16 sfAdd1(ReWorkArea &work, uint16 length, byte *text);
	byte slCap(const byte *text, int start, int end, uint32 *bitmap, const uint32 *classes) const;
	void slRecap(byte *word, int length, const uint32 *mask, byte caseClass, const uint32 *classes) const;
	uint32 shiftLeft32(uint32 value, uint16 count) const;

	// Tokens
	uint16 tokenStart(uint16 databaseId, uint32 entry, uint16 bufferSize, ReError *error);
	uint16 tokenNext(ReTokenSet *set, uint16 operation);
	uint16 tokenStop(uint16 databaseId, ReError *error);
	uint16 runTokenGrammar(const ReDbFile *header, ReDbContext *context, ReTokenSet *set, ReTokenState *state);
	uint16 nextElement(ReTokenReader &reader, ReTokenElement &element);
	uint16 flushElement(uint16 code, ReToken &token, ReTokenElement &element);
	uint16 outToken(ReTokenElement &element, ReToken &token);
	byte updateAttributeCounters(byte mask, byte *counters, byte increment) const;
	bool hasTokenRoom(const ReTokenSet *set, uint16 length) const;

	// Token lexer
	uint16 tokenize(const ReDbFile *header, ReDbContext *context, ReTokenState *state);
	void seekEntryStart(const ReDbFile *header, ReDbContext *context, uint32 entry);
	uint16 cacheLastWord(ReDbContext *context);
	uint16 dfaStep(const ReDbFile *header, uint16 entry, byte character) const;

	// Token grammar
	uint16 popGrammarItem(const ReDbFile *header, ReGrammarState &grammar);
	uint16 expandGrammarState(ReTokenElement &element, uint16 state);
	uint16 runTokenProgram(ReTokenElement &element, uint16 programOffset);
	uint16 formatListNumber(byte kind, int16 number, byte *out) const;

	// Word lookup
	uint16 reHrtIni(ReEntryList *list);
	uint16 headwordLookup(ReDbFile *header, ReDbContext *context, ReEntryList *list);
	uint16 reVerify(Common::String &out, const Common::String &word, ReDbContext *context, ReDbFile *header);
	uint16 reVerifyExit(ReError *error, uint16 stage);
	uint16 reGet(ReDbContext *context, ReDbFile *header, int length, const byte *word);
	void getBaseSt(ReDbContext *context);
	uint16 reHwDetn(Common::Array<ReEntry> &list, int count, ReDbContext *context, ReDbFile *header);
	uint16 extractWord(const byte *text, Common::String &out);
	void convertHeadwordMarkup(Common::String &text, byte flags);
	void normalizeHeadword(Common::String &text, const uint32 *classes);
	bool hasWildcardChar(const Common::String &word, uint16 length) const;
	uint16 addEntryToList(ReEntryList *list, ReEntry &candidate, ReError *error, int index, int count, int one);
	bool acceptEntry(const ReEntryList *list);
	int findEntryInList(const ReEntryList *list, const ReEntry &candidate, int index, int count, int one) const;
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_VIRGIL_REFENGINE_H

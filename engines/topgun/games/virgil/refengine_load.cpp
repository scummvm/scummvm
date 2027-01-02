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
#include "common/path.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/virgil/refengine.h"

namespace Topgun {

static const uint32 kReCharacterClasses[256] = {
	0x00100400, 0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000,
	0x00100000, 0x02100400, 0x02100400, 0x02100400, 0x02100400, 0x02100400, 0x00100000, 0x00100000,
	0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000,
	0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000, 0x00100000,
	0x02000400, 0x01800610, 0x01602630, 0x00000200, 0x00000300, 0x00000200, 0x00000200, 0x01602630,
	0x01402620, 0x01202610, 0x00600200, 0x00000200, 0x01200610, 0x01600600, 0x01A00610, 0x01000600,
	0x08000000, 0x08000000, 0x08000000, 0x08000000, 0x08000000, 0x08000000, 0x08000000, 0x08000000,
	0x08000000, 0x08000000, 0x01800610, 0x01200610, 0x01402630, 0x00000200, 0x01202630, 0x01800610,
	0x00000200, 0x50080000, 0x40000000, 0x40000080, 0x40000080, 0x50080800, 0x40000000, 0x40000000,
	0xC0000000, 0x50081880, 0x40000000, 0x40000000, 0x40000080, 0x40000080, 0x40000000, 0x50080000,
	0x40000000, 0x40000000, 0x40000000, 0x40000000, 0x40000000, 0x50080000, 0x40000080, 0x40000080,
	0x40000000, 0x40000000, 0x40000000, 0x01402620, 0x00000200, 0x01202610, 0x00000200, 0x00000200,
	0x01402620, 0x30080000, 0x20000000, 0x20000080, 0x20000080, 0x30080800, 0x20000000, 0x20000000,
	0xA0000000, 0x30081880, 0x20000000, 0x20000000, 0x20000080, 0x20000080, 0x20000000, 0x30080000,
	0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x20000000, 0x30080000, 0x20000080, 0x20000080,
	0x20000000, 0x20000000, 0x20000000, 0x01402620, 0x00000200, 0x01202610, 0x00000200, 0x00100000,
	0x00100000, 0x00100000, 0x01000020, 0x00100000, 0x01402020, 0x01000630, 0x00100000, 0x00100000,
	0x00100000, 0x00100000, 0x00100000, 0x01000030, 0x00000200, 0x00100000, 0x00100000, 0x01000020,
	0x01000020, 0x01402630, 0x01202610, 0x01402630, 0x01202630, 0x00100000, 0x01600600, 0x01E00630,
	0x00100000, 0x00000000, 0x00100000, 0x01000030, 0x00000000, 0x00100000, 0x00100000, 0x44000000,
	0x00000000, 0x01402620, 0x00000300, 0x00000300, 0x00040200, 0x00000000, 0x00000200, 0x00000200,
	0x00000300, 0x00000200, 0x00000040, 0x01602630, 0x00000200, 0x00000200, 0x00000200, 0x00000200,
	0x00000200, 0x00000200, 0x00000200, 0x00000200, 0x04000200, 0x00000000, 0x00000000, 0x00000200,
	0x00000200, 0x08000000, 0x00000040, 0x01602630, 0x08000000, 0x08000000, 0x08000000, 0x01402620,
	0x50020000, 0x54000000, 0x50004000, 0x50000000, 0x50040000, 0x50000000, 0x50000000, 0x40000000,
	0x50020800, 0x54000000, 0x50004000, 0x50040000, 0x50020000, 0x54000000, 0x50004000, 0x50040000,
	0x40000000, 0x40000000, 0x50020000, 0x54000000, 0x50004000, 0x50000000, 0x50040000, 0x50000000,
	0x50000000, 0x50020000, 0x54000000, 0x50004000, 0x50040000, 0x50000000, 0x40000000, 0x00000040,
	0x30020000, 0x34000000, 0x30004000, 0x30000000, 0x30040000, 0x30000000, 0x30000000, 0x20000000,
	0x30020800, 0x34000000, 0x30004000, 0x30040000, 0x30020000, 0x34000000, 0x30004000, 0x30040000,
	0x20000000, 0x20000000, 0x30020000, 0x34000000, 0x30004000, 0x30000000, 0x30040000, 0x30000000,
	0x30000000, 0x30020000, 0x34000000, 0x30004000, 0x30040000, 0x30000000, 0x20000000, 0x24000000
};

const uint32 *ReferenceEngine::lngToA(uint16 language) const {
	if (language > 16)
		return nullptr;

	if (language == 1 || language == 2 || language == 4 || language == 15) {
		warning("ReferenceEngine::lngToA(): the character table of language %d does not exist", language);
		return nullptr;
	}

	return kReCharacterClasses;
}

uint16 ReferenceEngine::loadDatabaseFile(const Common::String &fileName, ReDbFile *header, ReError *error) {
	Common::File file;

	if (!file.open(Common::Path(fileName)))
		return failLoadDatabaseFile(error, 0x1E);

	byte fileHeader[kReFileHeaderSize] = {};

	if (!file.seek(0, SEEK_SET))
		return failLoadDatabaseFile(error, 0x3F);

	file.read(fileHeader, kReFileHeaderSize);

	uint16 revision = READ_BE_UINT16(fileHeader + kReHeaderRevision);

	if (checkFileHeader(fileHeader, 9, revision, 5, 2) != kReStatusOk)
		return failLoadDatabaseFile(error, 0x46);

	if (readHeaderAndSections(error, header, revision, file, fileHeader) != kReStatusOk)
		return failLoadDatabaseFile(error, 0x50);

	fillInfoBlock(header);

	return kReStatusOk;
}

uint16 ReferenceEngine::failLoadDatabaseFile(ReError *error, uint16 stage) {
	uint16 code = 0;

	switch (stage) {
	case 0x14:
	case 0x3C:
		code = 0xFF9C;
		break;

	case 0x1E:
		code = 0xFF37;
		break;

	case 0x3F:
		code = 0xFF33;
		break;

	case 0x42:
		code = 0xFF34;
		break;

	case 0x46:
		code = 0xFDA8;
		break;

	case 0x50:
		code = 0xFD9E;
		break;

	default:
		warning("ReferenceEngine::failLoadDatabaseFile(): the stage 0x%X has no error code", stage);
		break;
	}

	error->setInternal(8, code, kReOriginLoadFile);

	return kReStatusFailed;
}

void ReferenceEngine::fillInfoBlock(ReDbFile *header) {
	ReInfoBlock &info = header->info;

	info.maxIndexWord = header->maxIndexWord;
	info.pageSize1 = header->pageSize1;
	info.formatRevision = (byte)header->formatRevision;
	info.characterClasses = lngToA((byte)header->formatRevision);
	info.indexFlags = header->indexFlags;
}

uint16 ReferenceEngine::checkFileHeader(const byte *buffer, uint16 first, uint16 revision, uint16 third, uint16 fourth) {
	if (strncmp((const char *)buffer, "Copyright [c] 1994  InfoSoft International, Inc.", 1) != 0)
		return kReStatusFailed;

	if (READ_BE_UINT16(buffer + kReHeaderCheckA) != first)
		return kReStatusFailed;

	if (READ_BE_UINT16(buffer + kReHeaderRevision) != revision)
		return kReStatusFailed;

	if (READ_BE_UINT16(buffer + kReHeaderCheckC) != third)
		return kReStatusFailed;

	if (READ_BE_UINT16(buffer + kReHeaderCheckD) != fourth)
		return kReStatusFailed;

	return kReStatusOk;
}

uint16 ReferenceEngine::readHeaderAndSections(ReError *error, ReDbFile *header, uint16 revision, Common::File &file, const byte *fileHeader) {
	header->formatRevision = revision;
	header->field97 = READ_BE_UINT32(fileHeader + kReHeaderField97);
	header->field9b = READ_BE_UINT16(fileHeader + kReHeaderField9b);
	header->capabilities = READ_BE_UINT16(fileHeader + kReHeaderCapabilities);
	header->databaseType = READ_BE_UINT16(fileHeader + kReHeaderDatabaseType);
	header->formatVersion = READ_BE_UINT16(fileHeader + kReHeaderFormatVersion);

	uint16 sectionCount = READ_BE_UINT16(fileHeader + kReHeaderSectionCount);
	header->sections.resize(sectionCount);

	uint16 directoryOffset = (uint16)((fileHeader[kReHeaderDirectory] << 8) | fileHeader[kReHeaderDirectory + 1]);

	if ((uint32)directoryOffset + (uint32)sectionCount * kReDirectoryEntrySize > kReFileHeaderSize) {
		warning("ReferenceEngine::readHeaderAndSections(): the section directory is outside of the file header");
		return failReadHeader(error, 0x50);
	}

	const byte *directory = fileHeader + directoryOffset;

	for (uint16 i = 0; i < sectionCount; i++) {
		header->sections[i].type = READ_BE_UINT16(directory);
		directory += 2;

		header->sections[i].id = READ_BE_UINT16(directory);
		directory += 2;

		header->sections[i].offset = READ_BE_UINT32(directory);
		directory += 4;

		header->sections[i].dataBase = READ_BE_UINT32(directory);
		directory += 4;
	}

	uint16 sectionHeaderSize = (uint16)(READ_BE_UINT16(fileHeader + kReHeaderSectionUnit) << 9);

	if (sectionHeaderSize < kReSectionHeaderMinimum) {
		warning("ReferenceEngine::readHeaderAndSections(): the section header size %d is too small", sectionHeaderSize);
		return failReadHeader(error, 0x50);
	}

	Common::Array<byte> sectionBuffer(sectionHeaderSize);

	for (uint16 i = 0; i < sectionCount; i++) {
		if (!file.seek(header->sections[i].offset, SEEK_SET))
			return failReadHeader(error, 0x3C);

		file.read(sectionBuffer.data(), sectionHeaderSize);

		if (checkSectionHeader(error, sectionBuffer.data(), header->sections[i].type, header->sections[i].id) != kReStatusOk)
			return failReadHeader(error, 0x50);

		setSectionDerivedFields(header, header->sections[i].id, header->sections[i].type, sectionBuffer.data(), fileHeader);

		switch (header->sections[i].type) {
		case kReSectionEntries:
			header->streamBase = header->sections[i].dataBase;

			if (loadEntrySection(error, header, sectionBuffer, header->sections[i].offset, file) != kReStatusOk)
				return failReadHeader(error, 0x5A);

			break;

		case kReSectionIndex:
			if (loadIndexSection(error, header, sectionBuffer, header->sections[i].offset, file) != kReStatusOk)
				return failReadHeader(error, 0x64);

			break;

		default:
			return failReadHeader(error, 0x78);
		}
	}

	return kReStatusOk;
}

uint16 ReferenceEngine::failReadHeader(ReError *error, uint16 stage) {
	uint16 code = 0;
	uint16 distance = (uint16)(stage - 0x0A);
	bool known = false;

	if (distance <= 0x78 && distance % 10 == 0) {
		known = true;

		switch (distance / 10) {
		case 0:
		case 4:
			code = 0xFF9C;
			break;

		case 2:
		case 5:
			code = 0xFF33;
			break;

		case 3:
		case 6:
			code = 0xFF34;
			break;

		case 7:
			code = 0xFD94;
			break;

		case 8:
			code = 0xFD58;
			break;

		case 9:
			code = 0xFD4E;
			break;

		case 10:
			code = 0xFD44;
			break;

		case 11:
			code = 0xFD62;
			break;

		case 1:
		case 12:
			code = 0xFF9B;
			break;

		default:
			known = false;
			break;
		}
	}

	if (!known)
		warning("ReferenceEngine::failReadHeader(): the stage 0x%X has no error code", stage);

	error->setInternal(8, code, kReOriginHeader);

	return kReStatusFailed;
}

uint16 ReferenceEngine::checkSectionHeader(ReError *error, const byte *section, uint16 type, uint16 id) {
	if (READ_BE_UINT16(section + kReSectionType) != type) {
		error->setInternal(8, 0xFD8A, kReOriginHeader);
		return kReStatusFailed;
	}

	if (READ_BE_UINT16(section + kReSectionId) != id) {
		error->setInternal(8, 0xFD80, kReOriginHeader);
		return kReStatusFailed;
	}

	return kReStatusOk;
}

void ReferenceEngine::setSectionDerivedFields(ReDbFile *header, uint16 id, uint16 type, const byte *section, const byte *fileHeader) {
	if (type == kReSectionEntries) {
		header->typeFlags = 0;

		if (header->databaseType == 2) {
			if ((section[kReSectionFlags] & 1) != 0)
				header->typeFlags = 2;
			else
				header->typeFlags |= 1;
		}
	} else if (type == kReSectionIndex) {
		if (id == 2 || id == 1)
			header->indexFlags = section[kReSectionFlags];
	}

	uint16 formatVersion = (uint16)((fileHeader[kReHeaderFormatVersion] << 8) | (uint16)(int16)(int8)fileHeader[kReHeaderFormatVersion + 1]);

	if (formatVersion == 4) {
		if (type == kReSectionIndex && id == 2) {
			int16 value = (int16)READ_BE_UINT16(section + kReSectionCodeWidth);

			if (value < (int16)header->maxWord2)
				value = (int16)header->maxWord2;

			header->maxWord2 = (uint16)value;

			int16 other = (int16)READ_BE_UINT16(section + kReSectionMaxIndexWord);

			if (value < other)
				value = other;

			header->maxWord2 = (uint16)value;
		} else if (type == kReSectionEntries && id == 1) {
			int16 value = (int16)READ_BE_UINT16(section + kReSectionWord7A);

			if (value < (int16)header->maxWord2)
				value = (int16)header->maxWord2;

			header->maxWord2 = (uint16)(value + 9);
		}
	} else if (formatVersion == 3) {
		if (type == kReSectionIndex && (id == 2 || id == 1)) {
			int16 value = (int16)READ_BE_UINT16(section + kReSectionCodeWidth);
			int16 other = (int16)READ_BE_UINT16(section + kReSectionMaxIndexWord);

			if (value < other)
				value = other;

			header->maxWord2 = (uint16)value;
		}
	} else if (formatVersion == 0) {
		header->maxWord2 = 0;
	} else {
		if (type == kReSectionEntries && id == 1)
			header->maxWord2 = (uint16)(READ_BE_UINT16(section + kReSectionWord7A) + 9);
	}
}

uint16 ReferenceEngine::loadEntrySection(ReError *error, ReDbFile *header, const Common::Array<byte> &sectionBuffer, uint32 sectionOffset, Common::File &file) {
	const byte *section = sectionBuffer.data();

	header->lastEntry = READ_BE_UINT32(section + kReSectionLastEntry);
	header->maxEntryLength = READ_BE_UINT16(section + kReSectionMaxEntryLength);
	header->codeWidth = READ_BE_UINT16(section + kReSectionCodeWidth);
	header->streamBlocks512 = (uint32)READ_BE_UINT16(section + kReSectionBlocks) << 9;

	int16 entriesPerBlock = (int16)READ_BE_UINT16(section + kReSectionEntriesPerBlock);

	if (entriesPerBlock < 0) {
		warning("ReferenceEngine::loadEntrySection(): the number of entries per block is negative");
		return failLoadEntrySection(error, 0x0A);
	}

	header->blockShift = 0;

	while (true) {
		entriesPerBlock >>= 1;

		if (entriesPerBlock == 0)
			break;

		header->blockShift++;
	}

	header->endCode = (uint16)((1 << (header->codeWidth & 31)) - 1);

	Common::Array<ReDescriptor> descriptors;

	if (readSectionDescriptors(sectionBuffer, descriptors) != kReStatusOk)
		return failLoadEntrySection(error, 0x0A);

	header->blockCount = getDescriptorCount(kReTableBlocks, descriptors);

	if (loadSectionTable(1, header->blockTable, kReTableBlocks, descriptors, sectionOffset, file) != kReStatusOk)
		return failLoadEntrySection(error, 0x14);

	header->phraseCodes = getDescriptorCount(kReTablePhraseP, descriptors);

	if (loadSectionTable(1, header->phraseP, kReTablePhraseP, descriptors, sectionOffset, file) != kReStatusOk)
		return failLoadEntrySection(error, 0x1E);

	if (loadSectionTable(1, header->phraseQ, kReTablePhraseQ, descriptors, sectionOffset, file) != kReStatusOk)
		return failLoadEntrySection(error, 0x28);

	header->tocBlocks = getDescriptorCount(kReTableToc, descriptors);

	ReTable tocRaw;

	if (loadSectionTable(3, tocRaw, kReTableToc, descriptors, sectionOffset, file) == kReStatusFailed)
		return failLoadEntrySection(error, 0x32);

	if (tocBlockToTable(header, tocRaw) == kReStatusFailed)
		return failLoadEntrySection(error, 0x3C);

	header->blobSize = (uint16)getDescriptorSize(kReTablePhraseBlob, descriptors);

	if (loadSectionTable(1, header->phraseBlob, kReTablePhraseBlob, descriptors, sectionOffset, file) == kReStatusFailed)
		return failLoadEntrySection(error, 0x46);

	if (header->blobSize != 0) {
		if (header->phraseP.data.size() < 2) {
			warning("ReferenceEngine::loadEntrySection(): the phrase table does not exist");
			return failLoadEntrySection(error, 0x78);
		}

		const byte *phraseP = header->phraseP.data.data();
		const byte *phraseQ = header->phraseQ.data.data();
		const byte *blob = header->phraseBlob.data.data();

		uint16 nodeStart = (uint16)((1 << (header->codeWidth & 31)) - READ_LE_UINT16(phraseP));
		header->phraseNodeStart = nodeStart;

		int16 count = (int16)nodeStart;
		int16 i = 0;

		while (i < count) {
			if ((uint32)(i + 1) * 2 > header->phraseP.data.size() || (uint32)(i + 1) * 2 > header->phraseQ.data.size()) {
				warning("ReferenceEngine::loadEntrySection(): the phrase tables are too short");
				return failLoadEntrySection(error, 0x78);
			}

			if (READ_LE_UINT16(phraseQ + i * 2) == 4) {
				uint16 offset = READ_LE_UINT16(phraseP + i * 2);

				if ((uint32)offset + 4 > header->phraseBlob.data.size()) {
					warning("ReferenceEngine::loadEntrySection(): the phrase %d is outside of the phrase data", i);
					return failLoadEntrySection(error, 0x78);
				}

				if (blob[offset] == 0xFE && blob[offset + 1] == 0xFE && blob[offset + 2] == 0xFE && blob[offset + 3] == 0xFE) {
					header->endCode = (uint16)i;
					break;
				}
			}

			i++;
		}

		if (i >= count)
			return failLoadEntrySection(error, 0x78);
	} else {
		header->endCode = (uint16)(header->phraseCodes - 1);
		header->phraseNodeStart = 0;
	}

	uint16 size = (uint16)getDescriptorSize(kReTableTokens50, descriptors);

	if (size != 0) {
		if (loadSectionTable(1, header->tokenTable50, kReTableTokens50, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadEntrySection(error, 0x82);

		const byte *dfa = header->tokenTable50.data.data();

		if (header->tokenTable50.data.size() < 8 || 8 + 4 * (uint32)READ_LE_UINT16(dfa) > header->tokenTable50.data.size()) {
			warning("ReferenceEngine::loadEntrySection(): the token table 0x50 is too short");
			return failLoadEntrySection(error, 0x82);
		}

		header->dfaPoolOffset = 8 + 4 * (uint32)READ_LE_UINT16(dfa);
	}

	size = (uint16)getDescriptorSize(kReTableTokens5A, descriptors);

	if (size != 0) {
		if (loadSectionTable(1, header->tokenTable5A, kReTableTokens5A, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadEntrySection(error, 0x87);

		const byte *grammar = header->tokenTable5A.data.data();

		if (header->tokenTable5A.data.size() < 0x1A) {
			warning("ReferenceEngine::loadEntrySection(): the token table 0x5A is too short");
			return failLoadEntrySection(error, 0x87);
		}

		header->grammarAlternativesOffset = 0x1A + 8 * (uint32)READ_LE_UINT16(grammar);
		header->grammarSequencesOffset = header->grammarAlternativesOffset + 4 * (uint32)READ_LE_UINT16(grammar + 2);
		header->grammarAcceptOffset = header->grammarSequencesOffset + 2 * (uint32)READ_LE_UINT16(grammar + 4);
		header->grammarProgramsOffset = header->grammarAcceptOffset + 2 * (uint32)READ_LE_UINT16(grammar + 8);

		if (header->grammarProgramsOffset + (uint32)READ_LE_UINT16(grammar + 6) > header->tokenTable5A.data.size()) {
			warning("ReferenceEngine::loadEntrySection(): the token table 0x5A is shorter than its header says");
			return failLoadEntrySection(error, 0x87);
		}
	}

	return kReStatusOk;
}

uint16 ReferenceEngine::failLoadEntrySection(ReError *error, uint16 stage) {
	uint16 code = 0;
	uint16 distance = (uint16)(stage - 0x0A);
	bool known = false;

	if (distance <= 0x6E && distance % 10 == 0) {
		known = true;

		switch (distance / 10) {
		case 0:
			code = 0xFD3A;
			break;

		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
			code = 0xFD30;
			break;

		case 8:
		case 9:
		case 10:
			code = 0xFF9B;
			break;

		case 11:
			code = 0xFD1C;
			break;

		default:
			known = false;
			break;
		}
	}

	if (!known)
		warning("ReferenceEngine::failLoadEntrySection(): the stage 0x%X has no error code", stage);

	error->setInternal(8, code, kReOriginHeader);

	return kReStatusFailed;
}

uint16 ReferenceEngine::loadIndexSection(ReError *error, ReDbFile *header, const Common::Array<byte> &sectionBuffer, uint32 sectionOffset, Common::File &file) {
	const byte *section = sectionBuffer.data();
	ReInfoBlock &info = header->info;

	info.field06 = READ_BE_UINT16(section + kReSectionWord1A);
	info.field08 = section[kReSectionByte5D];

	uint16 id = READ_BE_UINT16(section + kReSectionId);

	if (id == 1 || id == 2) {
		header->pageSize2 = READ_BE_UINT16(section + kReSectionPageSize);
		header->field0E8 = READ_BE_UINT16(section + kReSectionField94);
		header->maxIndexWord = READ_BE_UINT16(section + kReSectionMaxIndexWord);
		header->pageSize1 = READ_BE_UINT16(section + kReSectionPageSize1);
		header->field0BE = READ_BE_UINT16(section + kReSectionFieldA0);
	} else if (id == 3) {
		header->pageSize3 = READ_BE_UINT16(section + kReSectionPageSize);
		header->field10E = READ_BE_UINT16(section + kReSectionField94);
	}

	Common::Array<ReDescriptor> descriptors;

	if (readSectionDescriptors(sectionBuffer, descriptors) != kReStatusOk)
		return failLoadIndexSection(error, 0x0A);

	if (id == 1 || id == 2) {
		header->count0C8 = getDescriptorCount(kReTableC8, descriptors);
		header->size0C8 = (uint16)getDescriptorSize(kReTableC8, descriptors);

		if (loadSectionTable(1, header->tabC8, kReTableC8, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x14);

		header->count0D2 = getDescriptorCount(kReTableD2, descriptors);

		if (loadSectionTable(1, header->tabD2, kReTableD2, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x1E);

		if (loadSectionTable(1, header->tabDC, kReTableDC, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x28);

		header->low0E6 = (uint16)getDescriptorField6(kReTableE6, descriptors);
		header->count0E6 = getDescriptorCount(kReTableE6, descriptors);

		if (loadSectionTable(1, header->tabE6, kReTableE6, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x32);

		if (id == 1) {
			warning("ReferenceEngine::loadIndexSection(): the index section with id 1 is not supported");
			return failLoadIndexSection(error, 0x37);
		}

		if (loadSectionTable(3, header->tabF0, kReTableF0, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x3C);

		info.sizeF0 = (uint16)getDescriptorSize(kReTableF0, descriptors);

		if (buildSubstitutionTable(error, header, info.sizeF0) != kReStatusOk)
			return failLoadIndexSection(error, 0x46);

		info.sizeFA = (uint16)getDescriptorSize(kReTableFA, descriptors);

		if (loadSectionTable(1, header->tabFA, kReTableFA, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x50);

		if (header->tabFA.data.size() < 6) {
			warning("ReferenceEngine::loadIndexSection(): the table 0xFA is too short");
			return failLoadIndexSection(error, 0x50);
		}

		const byte *table = header->tabFA.data.data();

		header->field13C = READ_BE_UINT16(table) - 1;
		header->field138 = READ_BE_UINT16(table + 2);
		header->field13A = (uint16)(header->field13C + 2 * header->field138);
		header->field13E = READ_BE_UINT16(table + 4) - 1;

		header->size118 = (uint16)getDescriptorSize(kReTable118, descriptors);

		uint16 status = loadSectionTable(1, header->tab118, kReTable118, descriptors, sectionOffset, file);
		if (status == kReStatusFailed)
			return failLoadIndexSection(error, 0x5E);

		if (status == 4 && (header->formatRevision == 5 || header->formatRevision == 9 || header->formatRevision == 8 || header->formatRevision == 0x0C))
			return failLoadIndexSection(error, 0x5F);

		info.size104 = (uint16)getDescriptorSize(kReTable104, descriptors);

		if (loadSectionTable(1, header->tab104, kReTable104, descriptors, sectionOffset, file) == kReStatusFailed)
			return failLoadIndexSection(error, 0x64);

		info.count10E = (byte)getDescriptorCount(kReTable10E, descriptors);
		info.size10E = (uint16)getDescriptorSize(kReTable10E, descriptors);

		if (loadSectionTable(1, header->tab10E, kReTable10E, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x6E);

		if (loadSectionTable(1, header->tab122, kReTable122, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x71);

		header->count122 = getDescriptorCount(kReTable122, descriptors);

		if (loadSectionTable(1, header->tab12C, kReTable12C, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x75);
	} else if (id == 3) {
		header->booleanCount0C8 = getDescriptorCount(kReTableC8, descriptors);
		header->booleanSize0C8 = (uint16)getDescriptorSize(kReTableC8, descriptors);

		if (loadSectionTable(1, header->booleanC8, kReTableC8, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x78);

		header->booleanCount0D2 = getDescriptorCount(kReTableD2, descriptors);

		if (loadSectionTable(1, header->booleanD2, kReTableD2, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x82);

		if (loadSectionTable(1, header->booleanDC, kReTableDC, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x8C);

		header->booleanLow0E6 = (uint16)getDescriptorField6(kReTableE6, descriptors);
		header->booleanCount0E6 = getDescriptorCount(kReTableE6, descriptors);

		if (loadSectionTable(1, header->booleanE6, kReTableE6, descriptors, sectionOffset, file) != kReStatusOk)
			return failLoadIndexSection(error, 0x96);

		header->booleanSearch = 1;
	}

	return kReStatusOk;
}

uint16 ReferenceEngine::failLoadIndexSection(ReError *error, uint16 stage) {
	uint16 code = 0;
	bool known = true;

	switch (stage) {
	case 0x0A:
		code = 0xFD3A;
		break;

	case 0x14:
	case 0x1E:
	case 0x28:
	case 0x32:
	case 0x37:
	case 0x3C:
	case 0x50:
	case 0x5E:
	case 0x64:
	case 0x6E:
	case 0x71:
	case 0x75:
	case 0x78:
	case 0x82:
	case 0x8C:
	case 0x96:
		code = 0xFD30;
		break;

	case 0x46:
		code = 0xFD26;
		break;

	case 0x5A:
		code = 0xFF9B;
		break;

	default:
		known = false;
		break;
	}

	if (!known)
		warning("ReferenceEngine::failLoadIndexSection(): the stage 0x%X has no error code", stage);

	error->setInternal(8, code, kReOriginHeader);

	return kReStatusFailed;
}

uint16 ReferenceEngine::buildSubstitutionTable(ReError *error, ReDbFile *header, uint16 size) {
	int16 count = (int16)size >> 3;
	header->substitutionCount = (uint16)count;

	if (count > 0) {
		if ((uint32)count * 8 > header->tabF0.data.size()) {
			warning("ReferenceEngine::buildSubstitutionTable(): the substitution table is too short");
			return kReStatusFailed;
		}

		header->substitutionA.resize(count);
		header->substitutionB.resize(count);
		header->lengthA.resize(count);
		header->lengthB.resize(count);
	}

	const byte *table = header->tabF0.data.data();
	uint16 position = 0;

	for (int16 i = 0; i < count; i++) {
		header->substitutionA[i] = position;

		uint16 length = 0;
		while (length < 4 && table[position + length] != ' ')
			length++;

		header->lengthA[i] = (byte)length;
		position += 4;

		header->substitutionB[i] = position;

		length = 0;
		while (length < 4 && table[position + length] != ' ')
			length++;

		header->lengthB[i] = (byte)length;
		position += 4;
	}

	return kReStatusOk;
}

uint16 ReferenceEngine::loadSectionTable(uint16 mode, ReTable &destination, uint16 id, const Common::Array<ReDescriptor> &descriptors, uint32 baseOffset, Common::File &file) {
	if (mode != 1 && mode != 3) {
		warning("ReferenceEngine::loadSectionTable(): the mode %d is not supported", mode);
		return kReStatusFailed;
	}

	uint32 count = descriptors.size();
	uint32 index = 0;

	while (index < count && descriptors[index].id != id)
		index++;

	if (index >= count || descriptors[index].size == 0) {
		destination.data.clear();
		return 4;
	}

	uint32 absolute = descriptors[index].offset + baseOffset;
	uint32 size = descriptors[index].size;

	if (size > 0xFFFF)
		warning("ReferenceEngine::loadSectionTable(): the table 0x%X has %u bytes", id, size);

	destination.data.resize(size);

	uint16 status = kReStatusOk;

	if (!file.seek(absolute, SEEK_SET))
		status = kReStatusFailed;
	else
		file.read(destination.data.data(), size);

	if (status == kReStatusFailed)
		destination.data.clear();

	return status;
}

uint16 ReferenceEngine::readSectionDescriptors(const Common::Array<byte> &sectionBuffer, Common::Array<ReDescriptor> &descriptors) {
	const byte *section = sectionBuffer.data();
	uint16 count = READ_BE_UINT16(section + kReSectionDescriptorCount);
	uint32 position = (uint32)((section[kReSectionDescriptorOffset] << 8) | section[kReSectionDescriptorOffset + 1]);

	if (position + (uint32)count * kReDescriptorSize > sectionBuffer.size()) {
		warning("ReferenceEngine::readSectionDescriptors(): the descriptors are outside of the section header");
		return kReStatusFailed;
	}

	descriptors.resize(count);

	const byte *source = section + position;

	for (uint16 i = 0; i < count; i++) {
		descriptors[i].id = READ_BE_UINT16(source);
		source += 2;

		descriptors[i].offset = READ_BE_UINT32(source);
		source += 4;

		descriptors[i].field6 = READ_BE_UINT32(source);
		source += 4;

		descriptors[i].count = READ_BE_UINT16(source);
		source += 2;

		descriptors[i].size = READ_BE_UINT32(source);
		source += 4;
	}

	return kReStatusOk;
}

uint16 ReferenceEngine::getDescriptorCount(uint16 id, const Common::Array<ReDescriptor> &descriptors) const {
	for (uint32 i = 0; i < descriptors.size(); i++) {
		if (descriptors[i].id == id)
			return descriptors[i].count;
	}

	return 0;
}

uint32 ReferenceEngine::getDescriptorSize(uint16 id, const Common::Array<ReDescriptor> &descriptors) const {
	for (uint32 i = 0; i < descriptors.size(); i++) {
		if (descriptors[i].id == id)
			return descriptors[i].size;
	}

	return 0;
}

uint32 ReferenceEngine::getDescriptorField6(uint16 id, const Common::Array<ReDescriptor> &descriptors) const {
	for (uint32 i = 0; i < descriptors.size(); i++) {
		if (descriptors[i].id == id)
			return descriptors[i].field6;
	}

	return 0;
}

uint16 ReferenceEngine::tocBlockToTable(const ReDbFile *header, const ReTable &tocRaw) {
	if ((int16)header->tocBlocks <= 0)
		return kReStatusOk;

	warning("ReferenceEngine::tocBlockToTable(): a table of contents with %d blocks is not supported", header->tocBlocks);
	return kReStatusFailed;
}

uint16 ReferenceEngine::initOpenDatabase(const ReDbFile *header, ReDbContext *context, ReDatabase *database) {
	ReError *error = &database->error;

	context->pageBuffer1.resize(header->pageSize1);
	context->pageBuffer2.resize((uint16)(header->pageSize1 * 8));
	context->indexPageBuffer.resize((uint16)MAX((int16)header->pageSize2, (int16)header->pageSize3));

	if (!context->file.open(Common::Path(header->fileName)))
		return exitInitOpenDatabase(error, 0x46);

	if (tocInit(header) == kReStatusFailed)
		return exitInitOpenDatabase(error, 0x5A);

	context->work.field138 = header->field138;
	context->work.field13A = header->field13A;
	context->work.field13C = header->field13C;
	context->work.field13E = header->field13E;

	context->bitFile.allocate(&context->file, (uint8)header->codeWidth, kReBitFileBufferSize, header->streamBlocks512, header->streamBase);
	context->cache1.allocate(kReCacheElementSize, kReCacheCapacity);
	context->cache2.allocate(kReTokenCacheElementSize, kReTokenCacheCapacity);

	allocWorkBuffers(context->work.workBuffer, (uint16)(header->maxIndexWord + 1));

	return exitInitOpenDatabase(error, 0x82);
}

uint16 ReferenceEngine::exitInitOpenDatabase(ReError *error, uint16 stage) {
	uint16 distance = (uint16)(stage - 0x14);

	if (stage == 0x75) {
		error->setApi(8, 0xFF9C, kReOriginOpenDatabase);
	} else if (distance <= 0x6E && distance % 5 == 0) {
		switch (distance / 5) {
		case 0:
		case 1:
		case 2:
		case 4:
		case 6:
		case 19:
		case 21:
			error->setApi(8, 0xFF9C, kReOriginOpenDatabase);
			break;

		case 8:
		case 16:
		case 18:
		case 20:
			error->setInternal(8, 0xFF37, kReOriginOpenDatabase);
			break;

		case 10:
			error->setInternal(8, 0xFF33, kReOriginOpenDatabase);
			break;

		case 22:
			error->clear();
			break;

		default:
			error->setInternal(8, 0xFF10, kReOriginOpenDatabase);
			break;
		}
	} else {
		error->setInternal(8, 0xFF10, kReOriginOpenDatabase);
	}

	if (stage == 0x82)
		return kReStatusOk;

	return kReStatusFailed;
}

uint16 ReferenceEngine::tocInit(const ReDbFile *header) {
	if ((int16)header->tocBlocks <= 0)
		return kReStatusOk;

	warning("ReferenceEngine::tocInit(): a table of contents with %d blocks is not supported", header->tocBlocks);
	return kReStatusFailed;
}

uint8 ReferenceEngine::allocWorkBuffers(Common::Array<byte> &buffers, uint16 size) {
	buffers.resize(kReWorkAreaBuffers * (uint32)size);

	return 1;
}

} // End of namespace Topgun

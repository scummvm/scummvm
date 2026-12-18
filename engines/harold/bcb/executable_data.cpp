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

#include "common/algorithm.h"
#include "common/engine_data.h"
#include "common/file.h"
#include "common/stream.h"
#include "common/textconsole.h"

#include "harold/bcb/bcb.h"

namespace BCB {

namespace {

struct PeSection {
	uint32 virtualAddress;
	uint32 size;
	uint32 rawOffset;
	uint32 rawSize;
};

struct ExeStringProfile {
	Common::Language language;
	const char *fileName;
	Common::CodePage encoding;
	uint32 choices;
	uint32 map;
	uint32 gameOver;
	uint32 move;
	uint32 exit;
	uint32 occupied;
	uint32 empty;
	uint32 load;
	uint32 overwrite;
	uint32 save;
	uint32 noData;
	uint32 returnToTitle;
};

static const ExeStringProfile kExeStringProfiles[] = {
	{Common::KO_KOR, "bcb.exe", Common::kWindows949,
		0x00421878, 0x0041e404, 0x0041f2a8, 0x004239dc, 0x004238cc,
		0x00423a10, 0x004239f4, 0x004239a0, 0x0042394c, 0x00423934,
		0x00423980, 0x004238fc}
};

static const uint kChoiceSetCount = 102;
static const uint kSceneChoiceTextSlotsPerSet = 8;
static const uint kMapButtonTextCount = 19;
static const uint kGameOverTextCount = 10;

static bool readExecutableBytes(Common::SeekableReadStream *stream, Common::Array<byte> &data) {
	Common::ScopedPtr<Common::SeekableReadStream> executableStream(stream);
	if (!executableStream)
		return false;

	const int32 size = executableStream->size();
	if (size <= 0)
		return false;

	data.resize(size);
	return executableStream->read(&data[0], size) == (uint32)size;
}

static uint16 readUint16LE(const Common::Array<byte> &data, uint offset) {
	return data[offset] | (data[offset + 1] << 8);
}

static uint32 readUint32LE(const Common::Array<byte> &data, uint offset) {
	return data[offset] | (data[offset + 1] << 8) | (data[offset + 2] << 16) | (data[offset + 3] << 24);
}

static bool virtualAddressToFileOffset(uint32 virtualAddress, uint32 imageBase, const Common::Array<PeSection> &sections, uint &fileOffset) {
	const uint32 relativeAddress = virtualAddress - imageBase;
	for (uint i = 0; i < sections.size(); ++i) {
		const PeSection &section = sections[i];
		if (relativeAddress < section.virtualAddress || relativeAddress >= section.virtualAddress + section.size)
			continue;

		fileOffset = section.rawOffset + relativeAddress - section.virtualAddress;
		return fileOffset < section.rawOffset + section.rawSize;
	}

	return false;
}

static bool loadExeStrings(Common::SeekableReadStream *stream, const ExeStringProfile &profile, TextStringTable &strings) {
	Common::Array<byte> executableData;
	if (!readExecutableBytes(stream, executableData))
		return false;

	if (executableData.size() < 0x40 || executableData[0] != 'M' || executableData[1] != 'Z')
		return false;

	const uint32 peHeaderOffset = readUint32LE(executableData, 0x3c);
	if (peHeaderOffset > executableData.size() - 0x18 || executableData[peHeaderOffset] != 'P' || executableData[peHeaderOffset + 1] != 'E')
		return false;

	const uint sectionCount = readUint16LE(executableData, peHeaderOffset + 6);
	const uint optionalHeaderSize = readUint16LE(executableData, peHeaderOffset + 20);
	const uint optionalHeaderOffset = peHeaderOffset + 24;
	const uint sectionTableOffset = optionalHeaderOffset + optionalHeaderSize;
	if (optionalHeaderSize < 32 || sectionTableOffset + sectionCount * 40 > executableData.size())
		return false;

	const uint32 imageBase = readUint32LE(executableData, optionalHeaderOffset + 28);
	Common::Array<PeSection> sections;
	for (uint i = 0; i < sectionCount; ++i) {
		const uint sectionOffset = sectionTableOffset + i * 40;
		PeSection section;
		const uint32 virtualSize = readUint32LE(executableData, sectionOffset + 8);
		section.virtualAddress = readUint32LE(executableData, sectionOffset + 12);
		section.rawSize = readUint32LE(executableData, sectionOffset + 16);
		section.rawOffset = readUint32LE(executableData, sectionOffset + 20);
		section.size = MAX<uint32>(virtualSize, section.rawSize);
		sections.push_back(section);
	}

	auto readString = [&](uint32 address) -> Common::String {
		uint offset;
		if (!virtualAddressToFileOffset(address, imageBase, sections, offset) || offset >= executableData.size())
			return Common::String();

		const char *start = reinterpret_cast<const char *>(&executableData[offset]);
		const char *end = static_cast<const char *>(memchr(start, 0, executableData.size() - offset));
		if (!end || end == start)
			return Common::String();
		return Common::U32String(start, end - start, profile.encoding).encode(Common::kUtf8);
	};

	auto readEntry = [&](uint32 table, uint index) -> Common::String {
		uint offset;
		if (!virtualAddressToFileOffset(table + index * 4, imageBase, sections, offset) || offset > executableData.size() - 4)
			return Common::String();
		return readString(readUint32LE(executableData, offset));
	};

	for (uint set = 1; set <= kChoiceSetCount; ++set) {
		for (uint slot = 0; slot < kSceneChoiceTextSlotsPerSet; ++slot) {
			const Common::String text = readEntry(profile.choices, (set - 1) * kSceneChoiceTextSlotsPerSet + slot);
			if (text.empty())
				break;
			strings[makeTextStringKey(kTextTranslationSceneChoice, set, slot)] = text;
		}
	}
	for (uint i = 0; i < kMapButtonTextCount; ++i)
		strings[makeTextStringKey(kTextTranslationMapButton, i, 0)] = readEntry(profile.map, i);
	for (uint i = 1; i < kGameOverTextCount; ++i)
		strings[makeTextStringKey(kTextTranslationGameOver, i, 0)] = readEntry(profile.gameOver, i);

	auto readClockFormat = [&](uint32 address) {
		Common::String format = readString(address);
		Common::replace(format, "1%d", "{day}");
		Common::replace(format, "%d", "{slot}");
		const uint hour = format.find("%2d");
		if (hour != Common::String::npos)
			format.replace(hour, 3, "{hour24:2}");
		Common::replace(format, "%2d", "{min:2}");
		return format;
	};

	strings["system.scene_choice_move"] = readString(profile.move);
	strings["system.title_exit_confirm"] = readString(profile.exit);
	strings["system.save_slot_occupied"] = readClockFormat(profile.occupied);
	strings["system.save_slot_empty"] = readString(profile.empty);
	strings["system.load_slot_confirm"] = readClockFormat(profile.load);
	strings["system.save_slot_overwrite_confirm"] = readClockFormat(profile.overwrite);
	strings["system.save_slot_empty_confirm"] = readString(profile.save);
	strings["system.no_save_data"] = readString(profile.noData);
	strings["system.return_to_title_confirm"] = readString(profile.returnToTitle);
	return true;
}

} // End of anonymous namespace

Common::Error BCBEngine::loadOriginalText() {
	const ExeStringProfile *profile = nullptr;
	for (const auto &candidate : kExeStringProfiles) {
		if (candidate.language == _gameDescription->desc.language) {
			profile = &candidate;
			break;
		}
	}

	Common::U32String error;
	_engineDataAvailable = Common::load_engine_data("harold.dat", "bcb", 1, 1, error, true);
	if (!_engineDataAvailable) {
		if (!profile)
			return Common::Error(Common::kReadingFailed, error.encode());
		warning("BCB: Engine data unavailable: %s", error.encode().c_str());
	}

	const Common::Error invalidText(Common::kReadingFailed, profile ? profile->fileName : "harold.dat: bcb/strings.yml");
	TextStringTable strings;
	if (_engineDataAvailable) {
		if (!strings.load(SearchMan.createReadStreamForMember("data/strings.yml"), "strings.yml") && !profile)
			return invalidText;
		for (const auto &entry : strings) {
			if (entry._key == "system.cinema_title" || entry._key.hasPrefix("cinema."))
				_originalStrings[entry._key] = entry._value;
		}
	}

	if (profile) {
		_captionEncoding = profile->encoding;
		strings.clear();
		if (!loadExeStrings(createProgramReadStream(profile->fileName), *profile, strings))
			return invalidText;
	}

	_sceneChoiceText.resize(kChoiceSetCount + 1);
	for (uint set = 1; set <= kChoiceSetCount; ++set) {
		for (uint slot = 0; slot < kSceneChoiceTextSlotsPerSet; ++slot) {
			const char *text = strings.getString(makeTextStringKey(kTextTranslationSceneChoice, set, slot));
			if (!text || !*text)
				break;
			_sceneChoiceText[set].push_back(Common::U32String(text, Common::kUtf8));
		}
		if (_sceneChoiceText[set].empty())
			return invalidText;
	}

	_mapButtonText.resize(kMapButtonTextCount);
	_mapButtonTextSjis.resize(kMapButtonTextCount);
	for (uint i = 0; i < kMapButtonTextCount; ++i) {
		const char *text = strings.getString(makeTextStringKey(kTextTranslationMapButton, i, 0));
		if (!text || !*text) {
			if (i == 0)
				continue;
			return invalidText;
		}
		_mapButtonText[i] = Common::U32String(text, Common::kUtf8);
		if (_sjisFont && _gameDescription->desc.language == Common::JA_JPN)
			_mapButtonTextSjis[i] = _mapButtonText[i].encode(Common::kWindows932);
	}

	_gameOverText.resize(kGameOverTextCount);
	for (uint i = 1; i < kGameOverTextCount; ++i) {
		const char *text = strings.getString(makeTextStringKey(kTextTranslationGameOver, i, 0));
		if (!text || !*text)
			return invalidText;
		_gameOverText[i] = Common::U32String(text, Common::kUtf8);
	}

	static const char *const keys[] = {
		"scene_choice_move", "title_exit_confirm", "save_slot_occupied", "save_slot_empty",
		"load_slot_confirm", "save_slot_overwrite_confirm", "save_slot_empty_confirm",
		"no_save_data", "return_to_title_confirm"
	};
	for (const char *key : keys) {
		const char *text = strings.getString(Common::String("system.") + key);
		if (!text || !*text)
			return invalidText;
		_originalStrings[Common::String("system.") + key] = text;
	}
	return Common::kNoError;
}

} // End of namespace BCB

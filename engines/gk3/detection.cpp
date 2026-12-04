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

#include "base/plugins.h"
#include "common/array.h"
#include "common/endian.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/util.h"

#include "gk3/debug.h"
#include "gk3/detection.h"
#include "gk3/detection_tables.h"

const DebugChannelDef GK3MetaEngineDetection::debugFlagList[] = {
	{GK3::kDebugLog, "Log", "G-Engine log output"},
	{GK3::kDebugTools, "Tools", "Developer tools (Tab toggles; needs imgui)"},
	DEBUG_CHANNEL_END};

// The original install keeps game data in a "Data" subdirectory.
static const char *const directoryGlobs[] = {
	"data",
	nullptr};

GK3MetaEngineDetection::GK3MetaEngineDetection() : AdvancedMetaEngineDetection(GK3::gameDescriptions, GK3::gk3Games) {
	_maxScanDepth = 2;
	_directoryGlobs = directoryGlobs;
	_flags = kADFlagPreferFallbackDetection;
}

// Barn layout, as far as detection needs it: a TOC of 28 byte entries (type, 16 bytes of other data, header and entries offsets);
// "DDir" entries describe a directory, "Data" the block that asset offsets are relative to.
// The header of a directory holds its asset count at offset 80; each asset entry is at least 16 bytes.
static const uint32 kBarnTocEntrySize = 28;
static const uint32 kBarnDirHeaderSize = 84;
static const uint32 kBarnAssetEntryMinSize = 16;

// Returns false if the stream is not a well-formed Barn. The language is Common::UNK_LANG if the barn doesn't identify it.
// Official localizations renamed ESTRINGS.TXT (FSTRINGS.TXT, GSTRINGS.TXT...);
// the others kept the name, but its uncompressed size differs per language.
static bool detectBarnLanguage(Common::SeekableReadStream &barn, Common::Language &language) {
	language = Common::UNK_LANG;

	const int64 barnSize = barn.size();
	if (barnSize < 24 || barn.readUint32BE() != MKTAG('G', 'K', '3', '!') || barn.readUint32BE() != MKTAG('B', 'a', 'r', 'n'))
		return false;

	barn.skip(12);
	const uint32 tocOffset = barn.readUint32LE();
	if (tocOffset > barnSize - 4 || !barn.seek(tocOffset))
		return false;

	const uint32 tocCount = barn.readUint32LE();
	if (barn.err() || barn.eos() || tocCount > 64 || tocOffset + 4 + tocCount * kBarnTocEntrySize > (uint64)barnSize)
		return false;

	Common::Array<Common::Pair<uint32, uint32>> dirs;
	uint32 dataOffset = 0;
	for (uint32 i = 0; i < tocCount; i++) {
		uint32 type = barn.readUint32LE();
		barn.skip(16);
		uint32 headerOffset = barn.readUint32LE();
		uint32 entriesOffset = barn.readUint32LE();
		if (type == MKTAG('D', 'D', 'i', 'r')) {
			if (headerOffset > barnSize - kBarnDirHeaderSize || entriesOffset >= barnSize)
				return false;
			dirs.push_back(Common::Pair<uint32, uint32>(headerOffset, entriesOffset));
		} else if (type == MKTAG('D', 'a', 't', 'a')) {
			dataOffset = headerOffset;
		}
	}
	if (barn.err() || barn.eos())
		return false;

	static const struct {
		const char *name;
		Common::Language language;
	} renamedStrings[] = {
		{"FSTRINGS.TXT", Common::FR_FRA},
		{"GSTRINGS.TXT", Common::DE_DEU},
		{"ISTRINGS.TXT", Common::IT_ITA},
		{"SSTRINGS.TXT", Common::ES_ESP}};

	int64 englishStringsPos = -1;
	bool englishStringsCompressed = false;
	uint32 englishStringsSize = 0;
	for (uint i = 0; i < dirs.size(); i++) {
		barn.seek(dirs[i].first);
		bool isPointer = barn.readByte() != 0;
		barn.skip(31 + 48);
		uint32 assetCount = barn.readUint32LE();
		if (barn.err() || barn.eos() || assetCount > (barnSize - dirs[i].second) / kBarnAssetEntryMinSize)
			return false;

		barn.seek(dirs[i].second);
		for (uint32 j = 0; j < assetCount && !barn.eos() && !barn.err(); j++) {
			uint32 size = barn.readUint32LE();
			uint32 offset = barn.readUint32LE();
			barn.skip(5);
			byte compression = barn.readByte();
			Common::String name = barn.readString(0, barn.readByte());
			barn.skip(1);

			for (uint k = 0; k < ARRAYSIZE(renamedStrings); k++) {
				if (name.equalsIgnoreCase(renamedStrings[k].name)) {
					language = renamedStrings[k].language;
					return true;
				}
			}
			if (!isPointer && name.equalsIgnoreCase("ESTRINGS.TXT")) {
				englishStringsPos = offset;
				englishStringsCompressed = compression != 0 && compression != 3;
				englishStringsSize = size;
			}
		}
		if (barn.err())
			return false;
	}

	if (englishStringsPos < 0)
		return true;

	if (englishStringsCompressed) {
		// The uncompressed size is stored in front of the compressed data.
		if (dataOffset == 0 || dataOffset + englishStringsPos + 4 > barnSize)
			return false;
		barn.seek(dataOffset + englishStringsPos);
		englishStringsSize = barn.readUint32LE();
		if (barn.err() || barn.eos())
			return false;
	}

	// Uncompressed size of ESTRINGS.TXT in each release.
	switch (englishStringsSize) {
	case 18460: // English (GOG.com)
		language = Common::EN_ANY;
		break;
	case 19847: // Brazilian Portuguese
		language = Common::PT_BRA;
		break;
	case 19267: // Russian
		language = Common::RU_RUS;
		break;
	default:
		break;
	}
	return true;
}

ADDetectedGame GK3MetaEngineDetection::fallbackDetect(const FileMap &allFiles, const Common::FSList &fslist, ADDetectedGameExtraInfo **extra) const {
	const Common::Path coreBarn("core.brn");
	if (!allFiles.contains(coreBarn))
		return ADDetectedGame();

	Common::ScopedPtr<Common::SeekableReadStream> barn(allFiles[coreBarn].createReadStream());
	if (!barn)
		return ADDetectedGame();

	Common::Language language;
	if (!detectBarnLanguage(*barn, language))
		return ADDetectedGame();

	// The engine falls back to English for a barn that doesn't identify its language, so it is listed as English too.
	if (language == Common::UNK_LANG)
		language = Common::EN_ANY;

	if (language == Common::EN_ANY && allFiles.contains(Common::Path("pl.brn")))
		language = Common::PL_POL;

	static ADGameDescription desc;
	desc = GK3::gameDescriptions[0];
	desc.language = language;

	ADDetectedGame game(&desc);
	game.hasUnknownFiles = true;
	FileProperties props;
	if (getFileProperties(allFiles, kMD5Head, coreBarn, props))
		game.matchedFiles[coreBarn] = props;
	return game;
}

REGISTER_PLUGIN_STATIC(GK3_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, GK3MetaEngineDetection);

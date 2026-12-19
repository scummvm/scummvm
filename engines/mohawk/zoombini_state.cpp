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
#include "common/array.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/endian.h"
#include "common/fs.h"
#include "common/language.h"
#include "common/memstream.h"
#include "common/platform.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/serializer.h"
#include "common/system.h"
#include "common/translation.h"
#include "common/util.h"

#include "gui/browser.h"
#include "gui/message.h"

#include "mohawk/zoombini.h"
#include "mohawk/zoombini_dialogs.h"
#include "mohawk/zoombini_metaengine.h"
#include "mohawk/zoombini_page.h"
#include "mohawk/zoombini_pages/interactive_base.h"
#include "mohawk/zoombini_random.h"
#include "mohawk/zoombini_sound.h"
#include "mohawk/zoombini_state.h"
#include "mohawk/zoombini_text.h"

namespace Mohawk {

constexpr uint32 ZoombiniGameState::kZmbRosterFileSize;
constexpr uint32 ZmbRosterFile::kSerializedHeaderSize;
constexpr uint32 ZmbRosterFile::kSerializedEntrySize;

Common::Error ZoombiniGameState::getSaveFileWriteError(Common::SaveFileManager *saveFileMan, Common::ErrorCode fallbackErrorCode) {
	if (saveFileMan) {
		const Common::Error managerError = saveFileMan->getError();
		if (managerError.getCode() != Common::kNoError)
			return managerError;
	}
	return Common::Error(fallbackErrorCode);
}

Common::U32String ZoombiniGameState::getSaveFileWriteFailureReason(Common::SaveFileManager *saveFileMan, Common::ErrorCode fallbackErrorCode) {
	const Common::Error writeError = getSaveFileWriteError(saveFileMan, fallbackErrorCode);
	Common::U32String reason = writeError.getTranslatedDesc();
	if (saveFileMan) {
		const Common::String managerDescription = saveFileMan->getErrorDesc();
		if (!managerDescription.empty() && managerDescription != writeError.getDesc()) {
			reason += U"\n";
			reason += Common::U32String(managerDescription);
		}
	}
	return reason;
}

void ZoombiniGameState::showStateFileWriteFailure(Common::SaveFileManager *saveFileMan, const Common::String &filename, Common::ErrorCode fallbackErrorCode) {
	const Common::U32String reason = getSaveFileWriteFailureReason(saveFileMan, fallbackErrorCode);
	// I18N: %s is the saved-game filename. %S is the write failure reason reported by ScummVM.
	const Common::U32String message = Common::U32String::format(
		_("Failed to write the Zoombini saved-game file: '%s'.\n\nReason: %S"), filename.c_str(), reason.c_str());
	GUI::MessageDialog dialog(message);
	dialog.runModal();
}

void ZoombiniGameState::showRosterFileWriteFailure(Common::SaveFileManager *saveFileMan, const Common::String &filename, Common::ErrorCode fallbackErrorCode) {
	const Common::U32String reason = getSaveFileWriteFailureReason(saveFileMan, fallbackErrorCode);
	// I18N: %s is the save roster filename. %S is the write failure reason reported by ScummVM.
	const Common::U32String message = Common::U32String::format(
		_("Failed to write the Zoombini save roster file: '%s'.\n\nReason: %S"), filename.c_str(), reason.c_str());
	GUI::MessageDialog dialog(message);
	dialog.runModal();
}

const ZmbXferRouteInfo ZmbXferRouteInfo::kXferRouteInfos[] = {
	{"bridge", ZmbDestPageKind::kBridge_07, ZmbXferRouteInfo::kXferPageNameAllergicCliffs, ZmbSrcPageKind::kPicker_01, ZmbDestPageKind::kUnk_00, nullptr, ZmbRouteId::kBigBadHungry, ZmbXferRouteInfo::kXferRouteNameFromIsle},
	{"tunnels", ZmbDestPageKind::kTunnels_08, ZmbXferRouteInfo::kXferPageNameStoneColdCaves, ZmbSrcPageKind::kBridge_02, ZmbDestPageKind::kBridge_07, ZmbXferRouteInfo::kXferPageNameAllergicCliffs, ZmbRouteId::kBigBadHungry, ZmbXferRouteInfo::kXferRouteNameBigBadHungry},
	{"pizza", ZmbDestPageKind::kPizza_09, ZmbXferRouteInfo::kXferPageNamePizzaPass, ZmbSrcPageKind::kTunnels_03, ZmbDestPageKind::kTunnels_08, ZmbXferRouteInfo::kXferPageNameStoneColdCaves, ZmbRouteId::kBigBadHungry, ZmbXferRouteInfo::kXferRouteNameBigBadHungry},
	{"bc1", ZmbDestPageKind::kBC1_04, ZmbXferRouteInfo::kXferPageNameShelterRock, ZmbSrcPageKind::kPizza_04, ZmbDestPageKind::kPizza_09, ZmbXferRouteInfo::kXferPageNamePizzaPass, ZmbRouteId::kBigBadHungry, ZmbXferRouteInfo::kXferRouteNameBigBadHungry},
	{"ferry", ZmbDestPageKind::kFerry_10, ZmbXferRouteInfo::kXferPageNameCaptainCajunsFerryboat, ZmbSrcPageKind::kBC1North_05, ZmbDestPageKind::kUnk_00, ZmbXferRouteInfo::kXferPageNameShelterRock, ZmbRouteId::kWhosBayou, ZmbXferRouteInfo::kXferRouteNameWhosBayou},
	{"lilly", ZmbDestPageKind::kLilly_11, ZmbXferRouteInfo::kXferPageNameTitanicTattooedToads, ZmbSrcPageKind::kFerry_07, ZmbDestPageKind::kFerry_10, ZmbXferRouteInfo::kXferPageNameCaptainCajunsFerryboat, ZmbRouteId::kWhosBayou, ZmbXferRouteInfo::kXferRouteNameWhosBayou},
	{"slides", ZmbDestPageKind::kSlides_12, ZmbXferRouteInfo::kXferPageNameStoneRise, ZmbSrcPageKind::kLilly_08, ZmbDestPageKind::kLilly_11, ZmbXferRouteInfo::kXferPageNameTitanicTattooedToads, ZmbRouteId::kWhosBayou, ZmbXferRouteInfo::kXferRouteNameWhosBayou},
	{"bc2north", ZmbDestPageKind::kBC2_05, ZmbXferRouteInfo::kXferPageNameShadeTree, ZmbSrcPageKind::kSlides_09, ZmbDestPageKind::kSlides_12, ZmbXferRouteInfo::kXferPageNameStoneRise, ZmbRouteId::kWhosBayou, ZmbXferRouteInfo::kXferRouteNameWhosBayou},
	{"fleens", ZmbDestPageKind::kFleens_13, ZmbXferRouteInfo::kXferPageNameFleens, ZmbSrcPageKind::kBC1South_06, ZmbDestPageKind::kUnk_00, ZmbXferRouteInfo::kXferPageNameShelterRock, ZmbRouteId::kDeepDarkForest, ZmbXferRouteInfo::kXferRouteNameDeepDarkForest},
	{"hotel", ZmbDestPageKind::kHotel_14, ZmbXferRouteInfo::kXferPageNameHotelDimensia, ZmbSrcPageKind::kFleens_10, ZmbDestPageKind::kFleens_13, ZmbXferRouteInfo::kXferPageNameFleens, ZmbRouteId::kDeepDarkForest, ZmbXferRouteInfo::kXferRouteNameDeepDarkForest},
	{"net", ZmbDestPageKind::kNet_15, ZmbXferRouteInfo::kXferPageNameMudballWall, ZmbSrcPageKind::kHotel_11, ZmbDestPageKind::kHotel_14, ZmbXferRouteInfo::kXferPageNameHotelDimensia, ZmbRouteId::kDeepDarkForest, ZmbXferRouteInfo::kXferRouteNameDeepDarkForest},
	{"bc2south", ZmbDestPageKind::kBC2_05, ZmbXferRouteInfo::kXferPageNameShadeTree, ZmbSrcPageKind::kNet_12, ZmbDestPageKind::kNet_15, ZmbXferRouteInfo::kXferPageNameMudballWall, ZmbRouteId::kDeepDarkForest, ZmbXferRouteInfo::kXferRouteNameDeepDarkForest},
	{"caves", ZmbDestPageKind::kCaves_16, ZmbXferRouteInfo::kXferPageNameLionsLair, ZmbSrcPageKind::kBC2_13, ZmbDestPageKind::kUnk_00, ZmbXferRouteInfo::kXferPageNameShadeTree, ZmbRouteId::kMontDespair, ZmbXferRouteInfo::kXferRouteNameMountainsOfDespair},
	{"smoke", ZmbDestPageKind::kSmoke_17, ZmbXferRouteInfo::kXferPageNameMirrorMachine, ZmbSrcPageKind::kCaves_14, ZmbDestPageKind::kCaves_16, ZmbXferRouteInfo::kXferPageNameLionsLair, ZmbRouteId::kMontDespair, ZmbXferRouteInfo::kXferRouteNameMountainsOfDespair},
	{"maze", ZmbDestPageKind::kMaze_18, ZmbXferRouteInfo::kXferPageNameBubblewonderAbyss, ZmbSrcPageKind::kSmoke_15, ZmbDestPageKind::kSmoke_17, ZmbXferRouteInfo::kXferPageNameMirrorMachine, ZmbRouteId::kMontDespair, ZmbXferRouteInfo::kXferRouteNameMountainsOfDespair},
	{"town", ZmbDestPageKind::kTown_06, ZmbXferRouteInfo::kXferPageNameZoombiniville, ZmbSrcPageKind::kMaze_16, ZmbDestPageKind::kMaze_18, ZmbXferRouteInfo::kXferPageNameBubblewonderAbyss, ZmbRouteId::kMontDespair, ZmbXferRouteInfo::kXferRouteNameToTown},
};

const ZmbXferRouteInfo *ZmbXferRouteInfo::getZmbXferRouteInfos(uint32 &routeCount) {
	routeCount = ARRAYSIZE(kXferRouteInfos);
	return kXferRouteInfos;
}

const ZmbXferRouteInfo *ZmbXferRouteInfo::getZmbXferRouteInfo(ZmbSrcPageKind srcPage) {
	for (uint i = 0; i < ARRAYSIZE(kXferRouteInfos); i++) {
		if (kXferRouteInfos[i].srcPage == srcPage)
			return &kXferRouteInfos[i];
	}

	return nullptr;
}

bool ZmbXferRouteInfo::entersContainer() const {
	switch (destPage) {
	case ZmbDestPageKind::kBC1_04:
	case ZmbDestPageKind::kBC2_05:
	case ZmbDestPageKind::kTown_06:
		return true;
	default:
		return false;
	}
}

Common::CodePage ZoombiniGameState::getSaveNameCodePage(const Common::String &target) {
	// Save management can also be opened from launcher game options without a running engine.
	// Resolve language and platform from the requested target's config domain for save-name encoding.
	const Common::Language language = Common::parseLanguage(ConfMan.get("language", target));
	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
	return ZmbReleaseInfo::getExeCodePage(language, platform);
}

Common::U32String ZoombiniGameState::trimSaveName(const Common::U32String &name) {
	uint32 beginIdx = 0;
	uint32 endIdx = name.size();
	while (beginIdx < endIdx && name[beginIdx] == ' ')
		beginIdx += 1;
	while (beginIdx < endIdx && name[endIdx - 1] == ' ')
		endIdx -= 1;

	return name.substr(beginIdx, endIdx - beginIdx);
}

bool ZoombiniGameState::encodeRosterSaveName(const Common::U32String &saveName, Common::CodePage codePage, byte *output, uint32 outputSize) {
	if (saveName.empty())
		return false;

	Common::String encoded;
	if (!ZmbRosterEntry::encodeSaveName(saveName, codePage, encoded) || outputSize <= encoded.size())
		return false;

	memset(output, 0, outputSize);
	memcpy(output, encoded.c_str(), encoded.size());
	return true;
}

bool ZoombiniGameState::renameRosterEntry(const Common::String &target, ZmbRosterFile &roster, int slot, const Common::U32String &saveName) {
	if (!roster.hasEntry(slot) || saveName.empty())
		return false;

	const Common::CodePage codePage = ZoombiniGameState::getSaveNameCodePage(target);
	byte encodedName[23];
	if (!ZoombiniGameState::encodeRosterSaveName(saveName, codePage, encodedName, ARRAYSIZE(encodedName)))
		return false;

	for (int i = 0; i < roster.getEntryCount(); i++) {
		if (i == slot)
			continue;

		const ZmbRosterEntry &existingEntry = roster.getEntry(i);
		const uint16 existingNameLength = existingEntry.getSaveNameLength();
		if (ARRAYSIZE(existingEntry._saveName) <= existingNameLength)
			return false;
		const Common::String encodedExistingName(reinterpret_cast<const char *>(existingEntry._saveName), existingNameLength);
		const Common::U32String existingName(encodedExistingName, codePage);
		if (existingName.equals(saveName))
			return false;
	}

	ZmbRosterEntry &entry = roster.getEntry(slot);
	memcpy(entry._saveName, encodedName, ARRAYSIZE(entry._saveName));
	return true;
}

bool ZoombiniGameState::convertStateBytes(const Common::Array<byte> &srcBytes, ZmbSaveFormat destFormat, Common::Array<byte> &output) {
	if (destFormat != ZmbSaveFormat::kInvalid && ZmbStateFile::getWriteSaveFormat(destFormat) != destFormat)
		return false;
	// Decode the source layout into a local normalized state before exposing any converted bytes.
	Common::MemoryReadStream input(srcBytes.data(), srcBytes.size());
	const ZmbSaveFormat srcFormat = getSaveFormat(input);
	if (srcFormat == ZmbSaveFormat::kInvalid)
		return false;
	ZmbStateFile state;
	Common::Serializer reader(&input, nullptr);
	const bool stateSyncSucceeded = state.sync(reader, srcFormat);
	ZoombiniSaveSummary summary;
	if (!stateSyncSucceeded || input.err() || !summarizeState(state, srcFormat, summary))
		return false;
	// An unspecified or unchanged destination preserves the entire original payload, including padding.
	if (destFormat == ZmbSaveFormat::kInvalid || destFormat == srcFormat) {
		output = srcBytes;
		return true;
	}
	// Saves do not record their language or code page, so retain every name field verbatim.
	upgradeStateForVariant(state, srcFormat, destFormat);
	Common::MemoryWriteStreamDynamic buffer(DisposeAfterUse::YES);
	Common::Serializer writer(nullptr, &buffer);
	if (!state.sync(writer, destFormat) || buffer.err())
		return false;
	// Re-detect the serialized layout before publishing the output buffer.
	Common::MemoryReadStream check(buffer.getData(), buffer.size());
	if (getSaveFormat(check) != destFormat)
		return false;
	output.resize(buffer.size());
	memcpy(output.data(), buffer.getData(), buffer.size());
	return true;
}

bool ZoombiniGameState::convertSaveForTarget(const Common::String &target, int slot, ZmbSaveFormat destFormat, Common::String &backupFilename) {
	// Resolve the managed filename through a validated roster slot, then validate the input size before allocating.
	backupFilename.clear();
	Common::SaveFileManager *manager = g_system->getSavefileManager();
	ZmbRosterFile roster;
	if (!loadRosterFile(manager, target + ".WHO", roster) || !roster.isSerializedStateValid() || !roster.hasEntry(slot))
		return false;
	const Common::String filename = makeSaveFilename(target, roster.getEntry(slot).getSaveFileStem());
	if (filename.empty())
		return false;
	Common::InSaveFile *input = manager->openForLoading(filename);
	if (!input)
		return false;
	Common::Array<byte> srcBytes;
	const int64 srcSize = input->size();
	if (isValidStateFileSize(srcSize)) {
		srcBytes.resize(static_cast<uint32>(srcSize));
		if (input->read(srcBytes.data(), srcBytes.size()) != srcBytes.size() || input->err())
			srcBytes.clear();
	}
	delete input;
	Common::Array<byte> convBytes;
	if (srcBytes.empty() || !convertStateBytes(srcBytes, destFormat, convBytes))
		return false;
	// Only changed payloads need a verified backup and replacement; a no-op leaves the managed file intact.
	if (srcBytes == convBytes)
		return true;
	return replaceSaveFile(manager, filename, srcBytes, convBytes, backupFilename);
}

bool ZoombiniGameState::replaceSaveFile(Common::SaveFileManager *manager, const Common::String &filename, const Common::Array<byte> &src, const Common::Array<byte> &converted, Common::String &backupFilename) {
	// Reserve an unused temporary/backup pair so earlier conversion artifacts remain available.
	backupFilename.clear();
	Common::String temporary;
	Common::String backup;
	for (uint32 i = 0; i < 1024; i++) {
		const Common::String candidate = Common::String::format("%s-convert-%u", filename.c_str(), i);
		if (!manager->exists(candidate + ".tmp") && !manager->exists(candidate + ".bak")) {
			temporary = candidate + ".tmp";
			backup = candidate + ".bak";
			break;
		}
	}
	if (temporary.empty())
		return false;
	// Stage and finalize the converted payload while the original file is still present.
	Common::OutSaveFile *output = manager->openForSaving(temporary);
	if (!output)
		return false;
	output->write(converted.data(), converted.size());
	output->finalize();
	const bool written = !output->err();
	delete output;
	// Reopen through SaveFileManager and compare complete logical bytes; a successful write alone is insufficient.
	const auto matches = [manager](const Common::String &candidate, const Common::Array<byte> &expected) {
		Common::InSaveFile *file = manager->openForLoading(candidate);
		if (!file)
			return false;
		Common::Array<byte> bytes;
		bytes.resize(expected.size());
		const bool valid = file->size() == static_cast<int64>(expected.size()) &&
						   file->read(bytes.data(), bytes.size()) == bytes.size() && !file->err() && bytes == expected;
		delete file;
		return valid;
	};
	// Require both a verified converted file and a verified original-byte backup before removing the live file.
	if (!written || !matches(temporary, converted) || !copySaveFile(manager, filename, backup) || !matches(backup, src)) {
		manager->removeSavefile(temporary);
		return false;
	}
	// Return the verified backup name even if publication or restoration subsequently fails.
	backupFilename = backup;
	if (!manager->removeSavefile(filename)) {
		manager->removeSavefile(temporary);
		return false;
	}
	if (moveSaveFile(manager, temporary, filename) && matches(filename, converted))
		return true;
	// A failed move or readback may leave a partial destination. Restore from the verified backup and retain that backup.
	manager->removeSavefile(filename);
	if (!copySaveFile(manager, backupFilename, filename) || !matches(filename, src))
		warning("Zoombini: conversion rollback failed for '%s'; original bytes remain in '%s'", filename.c_str(), backupFilename.c_str());
	manager->removeSavefile(temporary);
	return false;
}

bool ZoombiniGameState::isValidStateFileSize(int64 size) {
	switch (size) {
	case kStateFileSizeWinV10:
	case kStateFileSizeMacV10:
	case kStateFileSizeMacV11EU:
	case kStateFileSizeWinV11:
	case kStateFileSizeMacV11US:
	case kStateFileSizeTlcV20Compat:
	case kStateFileSizeTlcV20:
		return true;
	}
	return false;
}

ZmbSaveFormat ZoombiniGameState::getSaveFormatFromSize(int32 size, Common::Platform platform) {
	// The v1 layouts have distinct exact sizes; Windows and Macintosh TLC layouts share sizes and need the platform too.
	switch (size) {
	case kStateFileSizeWinV10:
		return ZmbSaveFormat::kWinV10;
	case kStateFileSizeMacV10:
		return ZmbSaveFormat::kMacV10;
	case kStateFileSizeMacV11EU:
		return ZmbSaveFormat::kMacV11EU;
	case kStateFileSizeWinV11:
		return ZmbSaveFormat::kWinV11;
	case kStateFileSizeMacV11US:
		return ZmbSaveFormat::kMacV11US;
	case kStateFileSizeTlcV20Compat:
	case kStateFileSizeTlcV20:
		switch (platform) {
		case Common::kPlatformWindows:
			if (size == kStateFileSizeTlcV20Compat)
				return ZmbSaveFormat::kWinV20Compat;
			return ZmbSaveFormat::kWinV20;
		case Common::kPlatformMacintosh:
			if (size == kStateFileSizeTlcV20Compat)
				return ZmbSaveFormat::kMacV20Compat;
			return ZmbSaveFormat::kMacV20;
		default:
			error("ZoombiniGameState::getSaveFormatFromSize: unsupported platform %d", static_cast<int>(platform));
		}
	default:
		return ZmbSaveFormat::kInvalid;
	}
}

ZmbSaveFormat ZoombiniGameState::getSaveFormat(Common::SeekableReadStream &stream) {
	// A successful header probe restores the caller's position before any serializer consumes the state.
	const int64 position = stream.pos();
	if (stream.size() < 2 || !stream.seek(0))
		return ZmbSaveFormat::kInvalid;
	const uint16 magic = stream.readUint16BE();
	if (stream.err() || !stream.seek(position))
		return ZmbSaveFormat::kInvalid;
	// Use the Mac signature to resolve shared TLC sizes. Other signatures retain the Windows fallback for recovery;
	// the native serializer or explicit magic check decides whether the classified payload is actually valid.
	Common::Platform platform = Common::kPlatformWindows;
	if (magic == ZmbStateFile::kMacintoshMagic)
		platform = Common::kPlatformMacintosh;
	return getSaveFormatFromSize(stream.size(), platform);
}

ZmbSaveFormat ZoombiniGameState::getSaveFormat(const Common::Array<byte> &bytes) {
	// Memory conversions and file-backed loads use the same size/signature classification.
	Common::MemoryReadStream stream(bytes.data(), bytes.size());
	return getSaveFormat(stream);
}

Common::U32String ZoombiniGameState::getSaveFormatName(ZmbSaveFormat format) {
	// Keep table labels compact and distinct; C denotes a TLC compatibility input.
	switch (format) {
	case ZmbSaveFormat::kWinV10:
		return Common::U32String(U"WinV10");
	case ZmbSaveFormat::kMacV10:
		return Common::U32String(U"MacV10");
	case ZmbSaveFormat::kMacV11EU:
		return Common::U32String(U"MacV11EU");
	case ZmbSaveFormat::kWinV11:
		return Common::U32String(U"WinV11");
	case ZmbSaveFormat::kMacV11US:
		return Common::U32String(U"MacV11US");
	case ZmbSaveFormat::kWinV20Compat:
		return Common::U32String(U"WinV20C");
	case ZmbSaveFormat::kWinV20:
		return Common::U32String(U"WinV20");
	case ZmbSaveFormat::kMacV20Compat:
		return Common::U32String(U"MacV20C");
	case ZmbSaveFormat::kMacV20:
		return Common::U32String(U"MacV20");
	default:
		return Common::U32String(U"INVALID");
	}
}

ZmbSaveFormat ZmbStateFile::getWriteSaveFormat(ZmbSaveFormat format) {
	switch (format) {
	case ZmbSaveFormat::kWinV20Compat:
		return ZmbSaveFormat::kWinV20;
	case ZmbSaveFormat::kMacV20Compat:
		return ZmbSaveFormat::kMacV20;
	case ZmbSaveFormat::kWinV10:
	case ZmbSaveFormat::kMacV10:
	case ZmbSaveFormat::kWinV11:
	case ZmbSaveFormat::kMacV11EU:
	case ZmbSaveFormat::kMacV11US:
	case ZmbSaveFormat::kWinV20:
	case ZmbSaveFormat::kMacV20:
		return format;
	default:
		return ZmbSaveFormat::kInvalid;
	}
}

Common::Platform ZmbStateFile::getSavePlatform(ZmbSaveFormat format) {
	// Select byte order and geometry from the file format, independently of the currently running release.
	switch (format) {
	case ZmbSaveFormat::kWinV10:
	case ZmbSaveFormat::kWinV11:
	case ZmbSaveFormat::kWinV20Compat:
	case ZmbSaveFormat::kWinV20:
		return Common::kPlatformWindows;
	case ZmbSaveFormat::kMacV10:
	case ZmbSaveFormat::kMacV11EU:
	case ZmbSaveFormat::kMacV11US:
	case ZmbSaveFormat::kMacV20Compat:
	case ZmbSaveFormat::kMacV20:
		return Common::kPlatformMacintosh;
	default:
		error("ZmbStateFile::getSavePlatform: invalid save format %d", static_cast<int>(format));
	}
}

bool ZmbStateFile::usesMacV11EUAlignment(ZmbSaveFormat format) {
	// EUv1.1 Macintosh keeps v1.0 fields but adds the 24-byte stored stride and header/tail alignment.
	switch (format) {
	case ZmbSaveFormat::kMacV11EU:
		return true;
	default:
		return false;
	}
}

bool ZmbStateFile::isTlcSaveFormat(ZmbSaveFormat format) {
	// TLC compatibility saves omit the completion tail but retain the rest of the TLC header and entry layouts.
	switch (format) {
	case ZmbSaveFormat::kWinV20Compat:
	case ZmbSaveFormat::kWinV20:
	case ZmbSaveFormat::kMacV20Compat:
	case ZmbSaveFormat::kMacV20:
		return true;
	default:
		return false;
	}
}

bool ZmbStateFile::hasCompletionCounters(ZmbSaveFormat format) {
	// The five-word completion tail is independent of platform and absent from both TLC compatibility layouts.
	switch (format) {
	case ZmbSaveFormat::kWinV11:
	case ZmbSaveFormat::kMacV11US:
	case ZmbSaveFormat::kWinV20:
	case ZmbSaveFormat::kMacV20:
		return true;
	default:
		return false;
	}
}

ZmbSaveFormat ZoombiniGameState::getTargetSaveFormat(const MohawkEngine_Zoombini *vm) {
	const ZmbReleaseInfo &relInfo = vm->getRelInfo();
	switch (relInfo.getPlatform()) {
	case Common::kPlatformWindows:
		if (relInfo.isFamily(ZmbReleaseInfo::Family::kUsV10) || relInfo.isFamily(ZmbReleaseInfo::Family::kEuropeV1x))
			return ZmbSaveFormat::kWinV10;
		if (relInfo.isFamily(ZmbReleaseInfo::Family::kUsV11))
			return ZmbSaveFormat::kWinV11;
		return ZmbSaveFormat::kWinV20;
	case Common::kPlatformMacintosh:
		// Check the EUv1.1 alignment revision before the broader European family match.
		if ((vm->getFeatures() & GF_ZMB_11_EU) != 0)
			return ZmbSaveFormat::kMacV11EU;
		if (relInfo.isFamily(ZmbReleaseInfo::Family::kUsV10) || relInfo.isFamily(ZmbReleaseInfo::Family::kEuropeV1x))
			return ZmbSaveFormat::kMacV10;
		if (relInfo.isFamily(ZmbReleaseInfo::Family::kUsV11))
			return ZmbSaveFormat::kMacV11US;
		return ZmbSaveFormat::kMacV20;
	default:
		error("Zoombini: unsupported save platform %d", static_cast<int>(relInfo.getPlatform()));
	}
}

bool ZoombiniGameState::canLoadSaveFormat(ZmbSaveFormat srcFormat) {
	// Normalize every known layout into ZmbStateFile so any supported release can load it.
	// The target release selects its own layout when the state is saved again.
	return srcFormat != ZmbSaveFormat::kInvalid;
}

bool ZoombiniGameState::isNewerThanTargetSaveFormat(ZmbSaveFormat srcFormat, ZmbSaveFormat targetFormat) {
	// Warn about source fields the destination cannot represent, rather than ordering platform-specific enum values.
	return (ZmbStateFile::isTlcSaveFormat(srcFormat) && !ZmbStateFile::isTlcSaveFormat(targetFormat)) ||
		   (ZmbStateFile::hasCompletionCounters(srcFormat) && !ZmbStateFile::hasCompletionCounters(targetFormat));
}

void ZoombiniGameState::initializeCompletionCounters(ZmbStateFile &state) {
	for (int32 i = 0; i < ARRAYSIZE(state._routePerfectCounters); i++)
		state._routePerfectCounters[i] = 0;
	state._townDevelopLevel = 0;
}

void ZoombiniGameState::upgradeStateForVariant(ZmbStateFile &state, ZmbSaveFormat srcFormat, ZmbSaveFormat targetFormat) {
	// Initialize omitted tail fields before exposing an older/shorter payload to a release that can use them.
	if (!ZmbStateFile::hasCompletionCounters(srcFormat))
		initializeCompletionCounters(state);

	// Translate logical v1/TLC settings here; native word order and padding are handled by the serializers.
	const bool srcIsTlc = ZmbStateFile::isTlcSaveFormat(srcFormat);
	const bool targetIsTlc = ZmbStateFile::isTlcSaveFormat(targetFormat);
	if (srcIsTlc == targetIsTlc)
		return;

	if (!targetIsTlc) {
		state.setV1TransitionsDisabled(state.getV2TransitionsDisabled());
		for (int32 i = 0; i < ARRAYSIZE(state._v1FleensTraitValRotations); i++)
			state._v1FleensTraitValRotations[i] = state._v2FleensTraitValRotations[i];
		for (int32 i = 0; i < ARRAYSIZE(state._v1FleensTraitDestSlots); i++)
			state._v1FleensTraitDestSlots[i] = state._v2FleensTraitDestSlots[i];
		return;
	}

	// TLC moves the transition flag to 0x000C.
	// It also introduces TouchSense and Help Audio.
	// Use TLC new-game defaults for fields omitted by v1.x.
	state.setTouchSenseEnabled(true);
	state.setHelpAudioEnabled(true);
	state.setV2TransitionsDisabled(state.getV1TransitionsDisabled());
	for (int32 i = 0; i < ARRAYSIZE(state._v2FleensTraitValRotations); i++)
		state._v2FleensTraitValRotations[i] = state._v1FleensTraitValRotations[i];
	for (int32 i = 0; i < ARRAYSIZE(state._v2FleensTraitDestSlots); i++)
		state._v2FleensTraitDestSlots[i] = state._v1FleensTraitDestSlots[i];
	state._v2PreviousPage = state._currentPage;
}

ZmbSaveFormat ZoombiniGameState::getLoadSaveFormatFromSize(int32 size, ZmbSaveFormat targetFormat) {
	// Reproduce the target's fixed-prefix reads when exact cross-format detection is unavailable.
	// Complete native prefixes may have trailing bytes; only the documented shorter variants select a missing tail.
	switch (targetFormat) {
	case ZmbSaveFormat::kWinV10:
		// Europe v1.x reads its fixed native prefix and ignores trailing bytes.
		return kStateFileSizeWinV10 <= size ? ZmbSaveFormat::kWinV10 : ZmbSaveFormat::kInvalid;
	case ZmbSaveFormat::kWinV11:
		// US v1.1 accepts the exact v1.0 length and clears its five added words.
		if (kStateFileSizeWinV11 <= size)
			return ZmbSaveFormat::kWinV11;
		return size == kStateFileSizeWinV10 ? ZmbSaveFormat::kWinV10 : ZmbSaveFormat::kInvalid;
	case ZmbSaveFormat::kWinV20:
		// TLC v2.0 accepts the compat layout and clears its five added words.
		if (kStateFileSizeTlcV20 <= size)
			return ZmbSaveFormat::kWinV20;
		return size == kStateFileSizeTlcV20Compat ? ZmbSaveFormat::kWinV20Compat : ZmbSaveFormat::kInvalid;
	case ZmbSaveFormat::kMacV10:
		return kStateFileSizeMacV10 <= size ? ZmbSaveFormat::kMacV10 : ZmbSaveFormat::kInvalid;
	case ZmbSaveFormat::kMacV11EU:
		return kStateFileSizeMacV11EU <= size ? ZmbSaveFormat::kMacV11EU : ZmbSaveFormat::kInvalid;
	case ZmbSaveFormat::kMacV11US:
		if (kStateFileSizeMacV11US <= size)
			return ZmbSaveFormat::kMacV11US;
		return size == kStateFileSizeMacV10 ? ZmbSaveFormat::kMacV10 : ZmbSaveFormat::kInvalid;
	case ZmbSaveFormat::kMacV20:
		if (kStateFileSizeTlcV20 <= size)
			return ZmbSaveFormat::kMacV20;
		return size == kStateFileSizeTlcV20Compat ? ZmbSaveFormat::kMacV20Compat : ZmbSaveFormat::kInvalid;
	default:
		return ZmbSaveFormat::kInvalid;
	}
}

bool ZoombiniGameState::hasValidStateFileMagic(Common::SeekableReadStream &stream, ZmbSaveFormat format) {
	// State headers store the signature BE on both platforms; its value selects the native convention.
	const uint16 magic = stream.readUint16BE();
	uint16 expectedMagic = 0;
	switch (ZmbStateFile::getSavePlatform(format)) {
	case Common::kPlatformMacintosh:
		expectedMagic = ZmbStateFile::kMacintoshMagic;
		break;
	case Common::kPlatformWindows:
		expectedMagic = ZmbStateFile::kWindowsMagic;
		break;
	default:
		error("ZoombiniGameState::hasValidStateFileMagic: unsupported save platform");
		break;
	}
	return !stream.err() && magic == expectedMagic;
}

bool ZmbStateFile::isLoadablePage(ZmbDestPageKind page) {
	return page == ZmbDestPageKind::kMap_01 || (ZmbDestPageKind::kIsle_03 <= page && page <= ZmbDestPageKind::kMaze_18);
}

bool ZmbStateFile::hasValidSerializedScalars(ZmbSaveFormat format) const {
	if (1 < _flagSfxEnable || 1 < _flagBgmEnable || 1 < _flagStickyMouseEnable ||
		1 < _flagHideCursorDuringDrag || 1 < _flagDebug || 1 < _flagAutoStickyMouse ||
		1 < _v1TransitionsDisable || 1 < _tlcTouchSenseEnable ||
		1 < _tlcHelpAudioEnable || 1 < _v2TransitionsDisable || 1 < _lessActionFlag)
		return false;

	const byte *traitValRotations;
	const byte *traitDestSlots;
	if (isTlcSaveFormat(format)) {
		traitValRotations = _v2FleensTraitValRotations;
		traitDestSlots = _v2FleensTraitDestSlots;
	} else {
		traitValRotations = _v1FleensTraitValRotations;
		traitDestSlots = _v1FleensTraitDestSlots;
	}
	for (int traitKindIdx = ZmbTrait::kTraitHair; traitKindIdx <= ZmbTrait::kTraitFeet; traitKindIdx++) {
		if (5 < traitValRotations[traitKindIdx] || 4 < traitDestSlots[traitKindIdx])
			return false;
	}
	for (uint i = 0; i < ARRAYSIZE(_bcOneMushroomColors); i++) {
		if (4 < _bcOneMushroomColors[i])
			return false;
	}
	if (5 < _townScrollCol)
		return false;

	int32 generatedCount = 0;
	for (uint i = 0; i < ARRAYSIZE(_twinGenStatus); i++) {
		if (2 < _twinGenStatus[i])
			return false;
		generatedCount += _twinGenStatus[i];
	}
	return generatedCount == _zmbGeneratedCount && generatedCount <= 625;
}

void ZmbStateFile::recoverSerializedScalars(ZmbSaveFormat format) {
	setSfxEnabled(getSfxEnabled());
	setBgmEnabled(getBgmEnabled());
	setStickyMouseEnabled(getStickyMouseEnabled());
	setCursorVisible(getCursorVisible());
	setDebugEnabled(getDebugEnabled());
	setAutoStickyMouseEnabled(getAutoStickyMouseEnabled());
	setV1TransitionsDisabled(getV1TransitionsDisabled());
	setTouchSenseEnabled(getTouchSenseEnabled());
	setHelpAudioEnabled(getHelpAudioEnabled());
	setV2TransitionsDisabled(getV2TransitionsDisabled());
	setLessActionEnabled(getLessActionEnabled());

	byte *traitValRotations;
	byte *traitDestSlots;
	if (isTlcSaveFormat(format)) {
		traitValRotations = _v2FleensTraitValRotations;
		traitDestSlots = _v2FleensTraitDestSlots;
	} else {
		traitValRotations = _v1FleensTraitValRotations;
		traitDestSlots = _v1FleensTraitDestSlots;
	}
	for (int traitKindIdx = ZmbTrait::kTraitHair; traitKindIdx <= ZmbTrait::kTraitFeet; traitKindIdx++) {
		if (5 < traitValRotations[traitKindIdx])
			traitValRotations[traitKindIdx] = 0;
		if (4 < traitDestSlots[traitKindIdx])
			traitDestSlots[traitKindIdx] = 0;
	}
	for (uint i = 0; i < ARRAYSIZE(_bcOneMushroomColors); i++) {
		if (4 < _bcOneMushroomColors[i])
			_bcOneMushroomColors[i] = 0;
	}
	if (5 < _townScrollCol)
		_townScrollCol = 0;

	int16 remainingGeneratedCount = 625;
	for (uint i = 0; i < ARRAYSIZE(_twinGenStatus); i++) {
		int16 generationCount = _twinGenStatus[i] <= 2 ? _twinGenStatus[i] : 0;
		generationCount = MIN<int16>(generationCount, remainingGeneratedCount);
		_twinGenStatus[i] = static_cast<byte>(generationCount);
		remainingGeneratedCount -= generationCount;
	}
	_zmbGeneratedCount = 625 - remainingGeneratedCount;
}

bool ZmbStateFile::hasValidRodMapProgress() const {
	const byte routeProgress[4][4] = {
		{
			static_cast<byte>(_pageLevelFlags[3] & 0x0F),
			static_cast<byte>(_pageLevelFlags[4] & 0x0F),
			static_cast<byte>(_pageLevelFlags[5] & 0x0F),
			static_cast<byte>(_levelFlagRouteBigBadHungry & 0x0F),
		},
		{
			static_cast<byte>(_pageLevelFlags[6] & 0x0F),
			static_cast<byte>(_pageLevelFlags[7] & 0x0F),
			static_cast<byte>(_pageLevelFlags[8] & 0x0F),
			static_cast<byte>(_levelFlagLoWhosBayouHiDeepDarkForest & 0x0F),
		},
		{
			static_cast<byte>(_pageLevelFlags[9] & 0x0F),
			static_cast<byte>(_pageLevelFlags[10] & 0x0F),
			static_cast<byte>(_pageLevelFlags[11] & 0x0F),
			static_cast<byte>((_levelFlagLoWhosBayouHiDeepDarkForest & 0xF0) >> 4),
		},
		{
			static_cast<byte>(_pageLevelFlags[12] & 0x0F),
			static_cast<byte>(_pageLevelFlags[13] & 0x0F),
			static_cast<byte>(_pageLevelFlags[14] & 0x0F),
			static_cast<byte>(_levelFlagRouteMontDespair & 0x0F),
		},
	};

	for (uint routeIdx = 0; routeIdx < ARRAYSIZE(_routeLevels); routeIdx++) {
		if (_routeLevels[routeIdx] != 0)
			continue;
		for (uint progressIdx = 0; progressIdx < ARRAYSIZE(routeProgress[routeIdx]); progressIdx++) {
			if (4 < routeProgress[routeIdx][progressIdx])
				return false;
		}
	}
	return true;
}

void ZmbStateFile::recoverRodMapProgress() {
	const byte routeProgress[4][4] = {
		{
			static_cast<byte>(_pageLevelFlags[3] & 0x0F),
			static_cast<byte>(_pageLevelFlags[4] & 0x0F),
			static_cast<byte>(_pageLevelFlags[5] & 0x0F),
			static_cast<byte>(_levelFlagRouteBigBadHungry & 0x0F),
		},
		{
			static_cast<byte>(_pageLevelFlags[6] & 0x0F),
			static_cast<byte>(_pageLevelFlags[7] & 0x0F),
			static_cast<byte>(_pageLevelFlags[8] & 0x0F),
			static_cast<byte>(_levelFlagLoWhosBayouHiDeepDarkForest & 0x0F),
		},
		{
			static_cast<byte>(_pageLevelFlags[9] & 0x0F),
			static_cast<byte>(_pageLevelFlags[10] & 0x0F),
			static_cast<byte>(_pageLevelFlags[11] & 0x0F),
			static_cast<byte>((_levelFlagLoWhosBayouHiDeepDarkForest & 0xF0) >> 4),
		},
		{
			static_cast<byte>(_pageLevelFlags[12] & 0x0F),
			static_cast<byte>(_pageLevelFlags[13] & 0x0F),
			static_cast<byte>(_pageLevelFlags[14] & 0x0F),
			static_cast<byte>(_levelFlagRouteMontDespair & 0x0F),
		},
	};

	for (uint routeIdx = 0; routeIdx < ARRAYSIZE(_routeLevels); routeIdx++) {
		if (_routeLevels[routeIdx] != 0)
			continue;
		for (uint progressIdx = 0; progressIdx < ARRAYSIZE(routeProgress[routeIdx]); progressIdx++) {
			if (4 < routeProgress[routeIdx][progressIdx]) {
				_routeLevels[routeIdx] = 3;
				break;
			}
		}
	}
}

int16 ZoombiniGameState::countSnoidsInPack(const ZmbStateActivePack &pack) {
	return CLIP<int16>(pack.getPackZmbCount(), 0, pack.getEntryCapacity());
}

int16 ZoombiniGameState::countStoredSnoidsInChunk(const ZmbStateStoredChunk &chunk) {
	return chunk.getPopulatedEntryCount();
}

static bool isShelterSnoidInPack(const ZmbStateActivePack &pack, const ZmbStateActiveEntry &entry) {
	const bool isOccupied = entry.getIsOccupied();
	return !((isOccupied && pack.getSkipOccupiedEntries()) ||
			 (!isOccupied && pack.getSkipUnoccupiedEntries()));
}

int16 ZoombiniGameState::countShelterSnoidsInPack(const ZmbStateActivePack &pack) {
	int16 residentCount = 0;
	const int16 entryLimit = countSnoidsInPack(pack);

	for (int16 entryIdx = 0; entryIdx < entryLimit; entryIdx++) {
		const ZmbStateActiveEntry &entry = pack.getEntry(entryIdx);
		if (isShelterSnoidInPack(pack, entry))
			residentCount += 1;
	}
	return residentCount;
}

int16 ZoombiniGameState::countOccupiedSnoidsInPack(const ZmbStateActivePack &pack) {
	int16 occupiedCount = 0;
	const int16 entryLimit = countSnoidsInPack(pack);

	for (int16 entryIdx = 0; entryIdx < entryLimit; entryIdx++) {
		const ZmbStateActiveEntry &entry = pack.getEntry(entryIdx);
		if (entry.getIsOccupied())
			occupiedCount += 1;
	}
	return occupiedCount;
}

static bool hasLoadablePuzzlePack(const ZmbStateFile &state) {
	if (state._currentPage < ZmbDestPageKind::kBridge_07 || ZmbDestPageKind::kMaze_18 < state._currentPage)
		return true;

	const ZmbStateActivePack &activePack = state._zmbPackActive;
	if (activePack.getPackZmbCount() < 1 || 16 < activePack.getPackZmbCount())
		return false;
	if (state._currentPage == ZmbDestPageKind::kCaves_16 && activePack.getSkipOccupiedEntries())
		return false;
	return true;
}

void ZoombiniGameState::limitStoredSnoidsInChunk(ZmbStateStoredChunk &chunk, int16 maximumCount) {
	maximumCount = MAX<int16>(maximumCount, 0);

	int16 retainedCount = 0;
	for (int16 entryIdx = 0; entryIdx < chunk.getEntryCapacity(); entryIdx++) {
		ZmbStateStoredEntry &entry = chunk.getEntry(entryIdx);
		if (!entry.getTraits().isComplete())
			continue;
		if (retainedCount < maximumCount) {
			retainedCount += 1;
			continue;
		}
		entry.setTraits(ZmbTrait());
	}
	chunk.setStoredCount(retainedCount);
}

void ZoombiniGameState::limitShelterSnoidsInPack(ZmbStateActivePack &pack, int16 maximumCount) {
	maximumCount = MAX<int16>(maximumCount, 0);

	ZmbStateActivePack limitedPack;
	limitedPack.setSkipOccupiedEntries(pack.getSkipOccupiedEntries());
	limitedPack.setSkipUnoccupiedEntries(pack.getSkipUnoccupiedEntries());
	int16 retainedCount = 0;
	const int16 entryLimit = countSnoidsInPack(pack);
	for (int16 entryIdx = 0; entryIdx < entryLimit; entryIdx++) {
		const ZmbStateActiveEntry &entry = pack.getEntry(entryIdx);
		const bool isResident = isShelterSnoidInPack(pack, entry);
		if (isResident && maximumCount <= retainedCount)
			continue;
		if (!limitedPack.appendEntry(entry))
			break;
		if (isResident)
			retainedCount += 1;
	}
	pack = limitedPack;
}

void ZoombiniGameState::limitOccupiedSnoidsInPack(ZmbStateActivePack &pack, int16 maximumCount) {
	maximumCount = MAX<int16>(maximumCount, 0);

	ZmbStateActivePack limitedPack;
	limitedPack.setSkipOccupiedEntries(pack.getSkipOccupiedEntries());
	limitedPack.setSkipUnoccupiedEntries(pack.getSkipUnoccupiedEntries());
	int16 retainedCount = 0;
	const int16 entryLimit = countSnoidsInPack(pack);
	for (int16 entryIdx = 0; entryIdx < entryLimit; entryIdx++) {
		const ZmbStateActiveEntry &entry = pack.getEntry(entryIdx);
		const bool isOccupied = entry.getIsOccupied();
		if (isOccupied && maximumCount <= retainedCount)
			continue;
		if (!limitedPack.appendEntry(entry))
			break;
		if (isOccupied)
			retainedCount += 1;
	}
	pack = limitedPack;
}

bool ZoombiniGameState::recoverState(ZmbStateFile &state, ZmbSaveFormat format) {
	state.recoverSerializedScalars(format);
	state._storedChunkBC1.recoverSerializedState();
	state._storedChunkBC2.recoverSerializedState();
	state._storedChunkTown.recoverSerializedState();
	state._zmbPackIsle.recoverSerializedState();
	state._zmbPackBC1.recoverSerializedState();
	state._zmbPackBC2.recoverSerializedState();
	state._zmbPackActive.recoverSerializedState();

	for (uint routeIdx = 0; routeIdx < ARRAYSIZE(state._routeLevels); routeIdx++) {
		state._routeLevels[routeIdx] = CLIP<int16>(state._routeLevels[routeIdx], 0, 3);
	}
	state.recoverRodMapProgress();
	if (state._currentRoute < 0 || static_cast<int16>(ZmbDestPageKind::kMaze_18) < state._currentRoute)
		state._currentRoute = 0;
	if (!state.hasLoadableCurrentPage())
		state._currentPage = ZmbDestPageKind::kMap_01;
	if (state._v2PreviousPage != ZmbDestPageKind::kUnk_00 &&
		state._v2PreviousPage != ZmbDestPageKind::kMap_01 &&
		!(ZmbDestPageKind::kIsle_03 <= state._v2PreviousPage && state._v2PreviousPage <= ZmbDestPageKind::kMaze_18))
		state._v2PreviousPage = ZmbDestPageKind::kUnk_00;
	for (uint routeIdx = 0; routeIdx < ARRAYSIZE(state._routePerfectCounters); routeIdx++) {
		state._routePerfectCounters[routeIdx] = CLIP<int16>(state._routePerfectCounters[routeIdx], 0, 2);
	}
	state._townDevelopLevel = CLIP<int16>(state._townDevelopLevel, 0, 6);

	int32 storedBasecamp1Count = countStoredSnoidsInChunk(state._storedChunkBC1);
	int32 storedBasecamp2Count = countStoredSnoidsInChunk(state._storedChunkBC2);
	int32 storedTownCount = countStoredSnoidsInChunk(state._storedChunkTown);
	int32 residentBasecamp1Count = countShelterSnoidsInPack(state._zmbPackBC1);
	int32 residentBasecamp2Count = countShelterSnoidsInPack(state._zmbPackBC2);
	int32 activePackCount = countOccupiedSnoidsInPack(state._zmbPackActive);

	int32 basecamp1Count = CLIP<int32>(state._zmbStoredBC1Count, storedBasecamp1Count, storedBasecamp1Count + residentBasecamp1Count);
	int32 basecamp2Count = CLIP<int32>(state._zmbStoredBC2Count, storedBasecamp2Count, storedBasecamp2Count + residentBasecamp2Count);

	if (625 < activePackCount + storedTownCount + basecamp2Count + basecamp1Count) {
		// Preserve the active party and the furthest completed destinations first.
		int32 remainingCount = 625;
		const int16 activeLimit = static_cast<int16>(MIN<int32>(activePackCount, remainingCount));
		limitOccupiedSnoidsInPack(state._zmbPackActive, activeLimit);
		remainingCount -= activeLimit;

		const int16 townLimit = static_cast<int16>(MIN<int32>(storedTownCount, remainingCount));
		limitStoredSnoidsInChunk(state._storedChunkTown, townLimit);
		remainingCount -= townLimit;

		const int16 basecamp2Limit = static_cast<int16>(MIN<int32>(basecamp2Count, remainingCount));
		const int16 basecamp2StorageLimit = static_cast<int16>(MIN<int32>(storedBasecamp2Count, basecamp2Limit));
		limitStoredSnoidsInChunk(state._storedChunkBC2, basecamp2StorageLimit);
		limitShelterSnoidsInPack(state._zmbPackBC2, basecamp2Limit - basecamp2StorageLimit);
		remainingCount -= basecamp2Limit;

		const int16 basecamp1Limit = static_cast<int16>(MIN<int32>(basecamp1Count, remainingCount));
		const int16 basecamp1StorageLimit = static_cast<int16>(MIN<int32>(storedBasecamp1Count, basecamp1Limit));
		limitStoredSnoidsInChunk(state._storedChunkBC1, basecamp1StorageLimit);
		limitShelterSnoidsInPack(state._zmbPackBC1, basecamp1Limit - basecamp1StorageLimit);

		storedBasecamp1Count = countStoredSnoidsInChunk(state._storedChunkBC1);
		storedBasecamp2Count = countStoredSnoidsInChunk(state._storedChunkBC2);
		storedTownCount = countStoredSnoidsInChunk(state._storedChunkTown);
		residentBasecamp1Count = countShelterSnoidsInPack(state._zmbPackBC1);
		residentBasecamp2Count = countShelterSnoidsInPack(state._zmbPackBC2);
		activePackCount = countOccupiedSnoidsInPack(state._zmbPackActive);
		basecamp1Count = storedBasecamp1Count + residentBasecamp1Count;
		basecamp2Count = storedBasecamp2Count + residentBasecamp2Count;
	}

	state._zmbStoredBC1Count = static_cast<int16>(basecamp1Count);
	state._zmbStoredBC2Count = static_cast<int16>(basecamp2Count);
	state._zmbStoredTownCount = static_cast<int16>(storedTownCount);
	if (!hasLoadablePuzzlePack(state))
		state._currentPage = ZmbDestPageKind::kMap_01;
	state._isDirty = false;

	ZoombiniSaveSummary summary;
	return summarizeState(state, format, summary);
}

bool ZoombiniGameState::summarizeState(const ZmbStateFile &state, ZmbSaveFormat format, ZoombiniSaveSummary &summary) {
	const auto rejectState = [&summary](ZmbSaveIssue issue, const char *reason) {
		summary._stateIssue = issue;
		warning("state: corrupted save state: %s", reason);
		return false;
	};
	if (!state.hasLoadableCurrentPage() || !state.hasValidV2PreviousPage())
		return rejectState(ZmbSaveIssue::kPage, "page");
	if (!state.hasValidSerializedScalars(format))
		return rejectState(ZmbSaveIssue::kScalarFields, "scalar fields");
	if (!state._storedChunkBC1.isSerializedStateValid())
		return rejectState(ZmbSaveIssue::kBasecamp1Storage, "Basecamp 1 storage");
	if (!state._storedChunkBC2.isSerializedStateValid())
		return rejectState(ZmbSaveIssue::kBasecamp2Storage, "Basecamp 2 storage");
	if (!state._storedChunkTown.isSerializedStateValid())
		return rejectState(ZmbSaveIssue::kTownStorage, "Town storage");
	if (!state._zmbPackIsle.isSerializedStateValid())
		return rejectState(ZmbSaveIssue::kIslePack, "Isle pack");
	if (!state._zmbPackBC1.isSerializedStateValid())
		return rejectState(ZmbSaveIssue::kBasecamp1Pack, "Basecamp 1 pack");
	if (!state._zmbPackBC2.isSerializedStateValid())
		return rejectState(ZmbSaveIssue::kBasecamp2Pack, "Basecamp 2 pack");
	if (!state._zmbPackActive.isSerializedStateValid())
		return rejectState(ZmbSaveIssue::kActivePack, "active pack");
	if (!hasLoadablePuzzlePack(state))
		return rejectState(ZmbSaveIssue::kPuzzlePack, "puzzle pack");
	if (!(0 <= state._currentRoute && state._currentRoute <= static_cast<int16>(ZmbDestPageKind::kMaze_18)) ||
		!(0 <= state._townDevelopLevel && state._townDevelopLevel <= 6))
		return rejectState(ZmbSaveIssue::kProgressFields, "progress fields");
	for (uint routeIdx = 0; routeIdx < ARRAYSIZE(state._routeLevels); routeIdx++) {
		if (!(0 <= state._routeLevels[routeIdx] && state._routeLevels[routeIdx] <= 3))
			return rejectState(ZmbSaveIssue::kRouteLevel, "route level");
	}
	if (!state.hasValidRodMapProgress())
		return rejectState(ZmbSaveIssue::kRodMapProgress, "RodMap progress");
	for (uint routeIdx = 0; routeIdx < ARRAYSIZE(state._routePerfectCounters); routeIdx++) {
		if (!(0 <= state._routePerfectCounters[routeIdx] && state._routePerfectCounters[routeIdx] <= 2))
			return rejectState(ZmbSaveIssue::kPerfectCounter, "perfect counter");
	}

	const int32 basecamp1Count = state._zmbStoredBC1Count;
	const int32 basecamp2Count = state._zmbStoredBC2Count;
	const int32 townCount = state._zmbStoredTownCount;
	if (!(0 <= basecamp1Count && basecamp1Count <= 625) ||
		!(0 <= basecamp2Count && basecamp2Count <= 625) ||
		!(0 <= townCount && townCount <= 625))
		return rejectState(ZmbSaveIssue::kLogicalLocationCount, "logical location count");

	const int32 rodMapIsleCount = 625 - (basecamp1Count + basecamp2Count + townCount);
	const int32 activePackCount = countOccupiedSnoidsInPack(state._zmbPackActive);
	const int32 isleCount = rodMapIsleCount - activePackCount;
	if (!(0 <= isleCount && isleCount <= 625) ||
		!(0 <= activePackCount && activePackCount <= 625))
		return rejectState(ZmbSaveIssue::kIsleActiveCount, "Isle or active count");

	const int32 storedBasecamp1Count = countStoredSnoidsInChunk(state._storedChunkBC1);
	const int32 storedBasecamp2Count = countStoredSnoidsInChunk(state._storedChunkBC2);
	const int32 storedTownCount = countStoredSnoidsInChunk(state._storedChunkTown);
	const int32 residentBasecamp1Capacity = countShelterSnoidsInPack(state._zmbPackBC1);
	const int32 residentBasecamp2Capacity = countShelterSnoidsInPack(state._zmbPackBC2);
	if (basecamp1Count < storedBasecamp1Count || storedBasecamp1Count + residentBasecamp1Capacity < basecamp1Count ||
		basecamp2Count < storedBasecamp2Count || storedBasecamp2Count + residentBasecamp2Capacity < basecamp2Count ||
		storedTownCount != townCount)
		return rejectState(ZmbSaveIssue::kPhysicalLocationCount, "physical location count");

	summary._isleCount = static_cast<int16>(isleCount);
	summary._basecamp1Count = static_cast<int16>(basecamp1Count);
	summary._basecamp2Count = static_cast<int16>(basecamp2Count);
	summary._townCount = static_cast<int16>(townCount);
	summary._activePackCount = static_cast<int16>(activePackCount);

#ifndef NDEBUG
	// The save-management columns must reconstruct RodMap's four values.
	assert(summary._isleCount + summary._activePackCount == rodMapIsleCount);
	assert(summary._basecamp1Count == state._zmbStoredBC1Count);
	assert(summary._basecamp2Count == state._zmbStoredBC2Count);
	assert(summary._townCount == state._zmbStoredTownCount);

	// Every displayed row is a strict partition of all 625 Zoombinis.
	assert(0 <= summary._isleCount && summary._isleCount <= 625);
	assert(0 <= summary._basecamp1Count && summary._basecamp1Count <= 625);
	assert(0 <= summary._basecamp2Count && summary._basecamp2Count <= 625);
	assert(0 <= summary._townCount && summary._townCount <= 625);
	assert(0 <= summary._activePackCount && summary._activePackCount <= 625);
	assert(summary._isleCount + summary._basecamp1Count + summary._basecamp2Count +
			   summary._townCount + summary._activePackCount ==
		   625);
#endif

	return true;
}

void ZoombiniGameState::compactActivePack(ZmbStateActivePack &pack) {
	const int16 entryLimit = CLIP<int16>(pack.getPackZmbCount(), 0, pack.getEntryCapacity());

	int16 destIdx = 0;
	for (int16 srcIdx = 0; srcIdx < entryLimit; srcIdx++) {
		ZmbStateActiveEntry &entry = pack.getEntry(srcIdx);
		if (!entry.getIsOccupied() || !entry.getTraits().isComplete())
			continue;

		if (destIdx != srcIdx)
			pack.getEntry(destIdx) = entry;
		destIdx += 1;
	}

	for (int16 entryIdx = destIdx; entryIdx < pack.getEntryCapacity(); entryIdx++)
		pack.getEntry(entryIdx) = ZmbStateActiveEntry();
	pack.removeEntriesFromBack(pack.getPackZmbCount() - destIdx);
}

ZoombiniGameState::ZoombiniGameState(MohawkEngine_Zoombini *vm, Common::SaveFileManager *saveFileMan)
	: _vm(vm), _saveFileMan(saveFileMan) {
	initVariantDefaults();
}

ZoombiniGameState::~ZoombiniGameState() {
}

void ZoombiniGameState::beginPracticeState() {
	if (_practiceModeActive)
		return;

	_practiceState = _journeyState;
	_practiceModeActive = true;
}

void ZoombiniGameState::endPracticeState() {
	_practiceModeActive = false;
}

bool ZoombiniGameState::parseRoster(const Common::Array<byte> &bytes, ZmbRosterFile &roster) {
	if (bytes.size() != kZmbRosterFileSize)
		return false;

	Common::MemoryReadStream stream(bytes.begin(), bytes.size());
	return parseRoster(&stream, roster);
}

bool ZoombiniGameState::parseRoster(Common::SeekableReadStream *stream, ZmbRosterFile &roster) {
	if (!stream || stream->size() != kZmbRosterFileSize)
		return false;

	ZmbRosterFile parsedRoster;
	Common::Serializer serializer(stream, nullptr);
	const bool hasSyncSucc = parsedRoster.sync(serializer, Common::kPlatformWindows);
	const uint16 serializedCapacity = parsedRoster.getEntryCapacityForFileSize(static_cast<uint32>(stream->size()));
	if (!hasSyncSucc || stream->err() || serializedCapacity != parsedRoster.getEntryCapacity())
		return false;

	roster = parsedRoster;
	return true;
}

bool ZoombiniGameState::loadRosterFile(Common::SaveFileManager *saveFileMan, const Common::String &filename, ZmbRosterFile &roster) {
	if (!saveFileMan)
		return false;

	Common::InSaveFile *file = saveFileMan->openForLoading(filename);
	if (!file)
		return false;

	const bool result = parseRoster(file, roster);
	delete file;
	return result;
}

bool ZoombiniGameState::writeRosterFile(Common::SaveFileManager *saveFileMan, const Common::String &filename, const ZmbRosterFile &roster, Common::Platform platform, Common::ErrorCode *fallbackErrorCode) {
	if (fallbackErrorCode)
		*fallbackErrorCode = Common::kWritingFailed;
	if (!saveFileMan || !roster.isSerializedStateValid())
		return false;

	saveFileMan->clearError();
	Common::OutSaveFile *file = saveFileMan->openForSaving(filename);
	if (!file) {
		if (fallbackErrorCode)
			*fallbackErrorCode = Common::kCreatingFileFailed;
		return false;
	}

	ZmbRosterFile rosterCopy = roster;
	Common::Serializer serializer(nullptr, file);
	const bool hasSyncSucc = rosterCopy.sync(serializer, platform);
	file->finalize();
	const bool result = hasSyncSucc && !file->err();
	delete file;
	if (!result && fallbackErrorCode)
		*fallbackErrorCode = Common::kWritingFailed;
	return result;
}

bool ZoombiniGameState::saveRosterFile(Common::SaveFileManager *saveFileMan, const Common::String &filename, const ZmbRosterFile &roster,
									   Common::Platform platform) {
	return writeRosterFile(saveFileMan, filename, roster, platform, nullptr);
}

static bool getTargetStateFileNumber(const Common::String &target, const Common::String &filename, Common::String &number) {
	const Common::String prefix = target + "-";
	if (filename.size() != prefix.size() + 8 ||
		!filename.substr(0, prefix.size()).equalsIgnoreCase(prefix) ||
		!filename.substr(filename.size() - 4).equalsIgnoreCase(".ZMB"))
		return false;

	number = filename.substr(prefix.size(), 4);
	for (uint digitIdx = 0; digitIdx < number.size(); digitIdx++) {
		if (number[digitIdx] < '0' || '9' < number[digitIdx])
			return false;
	}
	return true;
}

static Common::StringArray listTargetStateFiles(Common::SaveFileManager *saveFileMan, const Common::String &target) {
	Common::StringArray result;
	if (!saveFileMan)
		return result;

	const Common::StringArray candidates = saveFileMan->listSavefiles(target + "-*.ZMB");
	for (uint fileIdx = 0; fileIdx < candidates.size(); fileIdx++) {
		Common::String number;
		if (getTargetStateFileNumber(target, candidates[fileIdx], number))
			result.push_back(candidates[fileIdx]);
	}
	Common::sort(result.begin(), result.end());
	return result;
}

static int findTargetStateFile(const Common::StringArray &filenames, const Common::String &filename) {
	for (uint fileIdx = 0; fileIdx < filenames.size(); fileIdx++) {
		if (filenames[fileIdx].equalsIgnoreCase(filename))
			return static_cast<int>(fileIdx);
	}
	return -1;
}

bool ZoombiniGameState::decodeAvailableRosterEntries(Common::SeekableReadStream *file, ZmbRosterFile &roster, uint16 &availableEntryCapacity, bool &hasSyncSucc) {
	availableEntryCapacity = 0;
	hasSyncSucc = false;
	if (!file || file->size() < static_cast<int64>(ZmbRosterFile::kSerializedHeaderSize))
		return false;

	// Only complete serialized fields inside the bounded input prefix are decoded.
	// A short final entry is ignored, and bytes beyond the fixed 50-entry format
	// are never read even when an untrusted file has trailing data.
	const uint32 readSize = static_cast<uint32>(MIN<int64>(file->size(), ZoombiniGameState::kZmbRosterFileSize));
	Common::Array<byte> bytes;
	bytes.resize(ZoombiniGameState::kZmbRosterFileSize);
	memset(bytes.begin(), 0, bytes.size());
	if (!file->seek(0) || file->read(bytes.begin(), readSize) != readSize)
		return false;

	Common::MemoryReadStream stream(bytes.begin(), bytes.size());
	Common::Serializer serializer(&stream, nullptr);
	hasSyncSucc = roster.sync(serializer, Common::kPlatformWindows);
	if (stream.err())
		return false;

	// Zero-filled missing slots let the fixed serializer run, but recovery must inspect only complete on-disk entries.
	availableEntryCapacity = roster.getEntryCapacityForFileSize(readSize);
	return true;
}

uint32 ZoombiniGameState::getRosterIssueFlagsForTarget(const Common::String &target) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	const Common::StringArray stateFiles = listTargetStateFiles(saveFileMan, target);
	Common::InSaveFile *file = saveFileMan->openForLoading(target + ".WHO");
	if (!file)
		return stateFiles.empty() ? kRosterIssueNone : kRosterIssueMissing | kRosterIssueOrphanState;

	uint32 issues = kRosterIssueNone;
	const int64 srcSize = file->size();
	if (srcSize != kZmbRosterFileSize)
		issues |= kRosterIssueSize;

	ZmbRosterFile roster;
	uint16 srcCapacity = 0;
	bool rosterSyncSucceeded = false;
	const bool decoded = decodeAvailableRosterEntries(file, roster, srcCapacity, rosterSyncSucceeded);
	delete file;
	if (!decoded)
		return issues | kRosterIssueRead |
			   (stateFiles.empty() ? kRosterIssueNone : kRosterIssueOrphanState);

	if (!rosterSyncSucceeded)
		issues |= kRosterIssueMagic;
	if (srcCapacity < roster._saveEntryCount)
		issues |= kRosterIssueEntryCount;
	if (!roster.hasValidNextSaveFileNameCounter())
		issues |= kRosterIssueNextCounter;

	const uint16 entryCount = MIN<uint16>(roster._saveEntryCount, srcCapacity);
	Common::Array<byte> referencedStateFiles;
	referencedStateFiles.resize(stateFiles.size());
	if (!referencedStateFiles.empty())
		memset(referencedStateFiles.begin(), 0, referencedStateFiles.size());
	for (uint16 entryIdx = 0; entryIdx < entryCount; entryIdx++) {
		const ZmbRosterEntry &entry = roster._entries[entryIdx];
		const uint16 saveNameLength = entry.getSaveNameLength();
		if (saveNameLength == 0 || ARRAYSIZE(entry._saveName) <= saveNameLength)
			issues |= kRosterIssueSaveName;

		const Common::String stateFilename = makeSaveFilename(target, entry.getSaveFileStem());
		if (stateFilename.empty()) {
			issues |= kRosterIssueFileStem;
			continue;
		}

		const int stateFileIdx = findTargetStateFile(stateFiles, stateFilename);
		if (stateFileIdx < 0) {
			issues |= kRosterIssueMissingState;
			continue;
		}
		if (referencedStateFiles[stateFileIdx] != 0) {
			issues |= kRosterIssueDuplicateFileStem;
			continue;
		}
		referencedStateFiles[stateFileIdx] = 1;
	}

	if (entryCount < roster.getEntryCapacity()) {
		for (uint fileIdx = 0; fileIdx < referencedStateFiles.size(); fileIdx++) {
			if (referencedStateFiles[fileIdx] == 0) {
				issues |= kRosterIssueOrphanState;
				break;
			}
		}
	}
	return issues;
}

ZoombiniGameState::ZmbRosterRecoverResult ZoombiniGameState::recoverRosterForTarget(const Common::String &target) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	const uint32 originalIssues = getRosterIssueFlagsForTarget(target);
	if (originalIssues == kRosterIssueNone)
		return ZmbRosterRecoverResult::kNotNeeded;

	const Common::String rosterFilename = target + ".WHO";
	const Common::StringArray stateFiles = listTargetStateFiles(saveFileMan, target);
	ZmbRosterFile srcRoster;
	uint16 srcEntryCount = 0;
	Common::InSaveFile *srcFile = saveFileMan->openForLoading(rosterFilename);
	const bool hadRoster = srcFile != nullptr;
	const int64 srcFileSize = srcFile ? srcFile->size() : -1;
	if (srcFile) {
		uint16 srcCapacity = 0;
		bool hasSyncSucc = false;
		if (decodeAvailableRosterEntries(srcFile, srcRoster, srcCapacity, hasSyncSucc))
			srcEntryCount = MIN<uint16>(srcRoster._saveEntryCount, srcCapacity);
		delete srcFile;
	}

	ZmbRosterFile recoveredRoster;
	Common::Array<byte> usedStateFiles;
	usedStateFiles.resize(stateFiles.size());
	if (!usedStateFiles.empty())
		memset(usedStateFiles.begin(), 0, usedStateFiles.size());
	for (uint16 srcIdx = 0; srcIdx < srcEntryCount && recoveredRoster._saveEntryCount < recoveredRoster.getEntryCapacity(); srcIdx++) {
		ZmbRosterEntry entry = srcRoster._entries[srcIdx];
		if (ARRAYSIZE(entry._saveName) <= entry.getSaveNameLength())
			entry._saveName[ARRAYSIZE(entry._saveName) - 1] = 0;
		if (entry.getSaveNameLength() == 0) {
			const Common::String recoveredName = Common::String::format("Recovered Save %u", static_cast<uint>(recoveredRoster._saveEntryCount + 1));
			memset(entry._saveName, 0, ARRAYSIZE(entry._saveName));
			memcpy(entry._saveName, recoveredName.c_str(),
				   MIN<uint32>(recoveredName.size(), ARRAYSIZE(entry._saveName) - 1));
		}

		int stateFileIdx = -1;
		const Common::String destFilename = makeSaveFilename(target, entry.getSaveFileStem());
		if (!destFilename.empty())
			stateFileIdx = findTargetStateFile(stateFiles, destFilename);
		if (0 <= stateFileIdx && usedStateFiles[stateFileIdx] != 0)
			stateFileIdx = -1;
		if (stateFileIdx < 0) {
			for (uint candidateIdx = 0; candidateIdx < stateFiles.size(); candidateIdx++) {
				if (usedStateFiles[candidateIdx] == 0) {
					stateFileIdx = static_cast<int>(candidateIdx);
					break;
				}
			}
		}
		if (stateFileIdx < 0)
			continue;

		Common::String stateNumber;
		if (!getTargetStateFileNumber(target, stateFiles[stateFileIdx], stateNumber))
			continue;
		const Common::String repairedStem = "ZOOM" + stateNumber;
		memset(entry._fileName, 0, ARRAYSIZE(entry._fileName));
		memcpy(entry._fileName, repairedStem.c_str(), repairedStem.size());
		recoveredRoster._entries[recoveredRoster._saveEntryCount] = entry;
		recoveredRoster._saveEntryCount += 1;
		usedStateFiles[stateFileIdx] = 1;
	}

	for (uint stateFileIdx = 0; stateFileIdx < stateFiles.size() && recoveredRoster._saveEntryCount < recoveredRoster.getEntryCapacity(); stateFileIdx++) {
		if (usedStateFiles[stateFileIdx] != 0)
			continue;
		Common::String stateNumber;
		if (!getTargetStateFileNumber(target, stateFiles[stateFileIdx], stateNumber))
			continue;
		ZmbRosterEntry entry;
		const Common::String recoveredName = Common::String::format("Recovered Save %u", static_cast<uint>(recoveredRoster._saveEntryCount + 1));
		memcpy(entry._saveName, recoveredName.c_str(), MIN<uint32>(recoveredName.size(), ARRAYSIZE(entry._saveName) - 1));
		const Common::String repairedStem = "ZOOM" + stateNumber;
		memcpy(entry._fileName, repairedStem.c_str(), repairedStem.size());
		recoveredRoster._entries[recoveredRoster._saveEntryCount] = entry;
		recoveredRoster._saveEntryCount += 1;
		usedStateFiles[stateFileIdx] = 1;
	}

	recoveredRoster._nextSaveFileNameCounter = 10000;
	for (uint32 counter = 0; counter <= 9999; counter++) {
		const Common::String stem = Common::String::format("ZOOM%04u", counter);
		bool usedByRoster = false;
		for (uint16 entryIdx = 0; entryIdx < recoveredRoster.getEntryCount(); entryIdx++) {
			if (recoveredRoster._entries[entryIdx].getSaveFileNumStr() == stem.substr(4)) {
				usedByRoster = true;
				break;
			}
		}
		const Common::String filename = makeSaveFilename(target, stem);
		if (filename.empty())
			return ZmbRosterRecoverResult::kWriteFailed;
		saveFileMan->clearError();
		if (!usedByRoster && !saveFileMan->exists(filename)) {
			recoveredRoster._nextSaveFileNameCounter = static_cast<uint16>(counter);
			break;
		}
	}

	Common::String tempFilename;
	for (uint32 attempt = 0; attempt < 1024 && tempFilename.empty(); attempt++) {
		const Common::String candidate = Common::String::format("%s-roster-recovery-%u.tmp", target.c_str(), attempt);
		saveFileMan->clearError();
		if (!saveFileMan->exists(candidate))
			tempFilename = candidate;
	}
	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
	if (tempFilename.empty() || !saveRosterFile(saveFileMan, tempFilename, recoveredRoster, platform)) {
		if (!tempFilename.empty()) {
			saveFileMan->clearError();
			saveFileMan->removeSavefile(tempFilename);
		}
		return ZmbRosterRecoverResult::kWriteFailed;
	}
	ZmbRosterFile verifiedTempRoster;
	if (!loadRosterFile(saveFileMan, tempFilename, verifiedTempRoster) ||
		!verifiedTempRoster.isSerializedStateValid()) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(tempFilename);
		return ZmbRosterRecoverResult::kWriteFailed;
	}

	Common::String backupFilename;
	if (hadRoster) {
		for (uint32 attempt = 0; attempt < 1024 && backupFilename.empty(); attempt++) {
			const Common::String candidate = Common::String::format("%s-roster-recovery-%u.bak", target.c_str(), attempt);
			saveFileMan->clearError();
			if (!saveFileMan->exists(candidate))
				backupFilename = candidate;
		}
		if (backupFilename.empty() || !copySaveFile(saveFileMan, rosterFilename, backupFilename)) {
			saveFileMan->clearError();
			saveFileMan->removeSavefile(tempFilename);
			return ZmbRosterRecoverResult::kBackupFailed;
		}
		Common::InSaveFile *backupFile = saveFileMan->openForLoading(backupFilename);
		const bool backupValid = 0 <= srcFileSize && backupFile && backupFile->size() == srcFileSize && !backupFile->err();
		delete backupFile;
		if (!backupValid) {
			saveFileMan->clearError();
			saveFileMan->removeSavefile(tempFilename);
			saveFileMan->clearError();
			saveFileMan->removeSavefile(backupFilename);
			return ZmbRosterRecoverResult::kBackupFailed;
		}
	}

	if (hadRoster) {
		saveFileMan->clearError();
		if (!saveFileMan->removeSavefile(rosterFilename)) {
			saveFileMan->clearError();
			saveFileMan->removeSavefile(tempFilename);
			return ZmbRosterRecoverResult::kWriteFailed;
		}
	}

	const bool replaced = moveSaveFile(saveFileMan, tempFilename, rosterFilename);
	if (replaced) {
		ZmbRosterFile verifiedRoster;
		if (loadRosterFile(saveFileMan, rosterFilename, verifiedRoster) &&
			verifiedRoster.isSerializedStateValid() && getRosterIssueFlagsForTarget(target) == kRosterIssueNone) {
			warning("state: recovered roster '%s' from available save files", rosterFilename.c_str());
			return ZmbRosterRecoverResult::kSuccess;
		}
	}

	saveFileMan->clearError();
	if (saveFileMan->exists(rosterFilename)) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(rosterFilename);
	}
	if (!hadRoster) {
		saveFileMan->clearError();
		if (saveFileMan->exists(tempFilename)) {
			saveFileMan->clearError();
			saveFileMan->removeSavefile(tempFilename);
		}
		return ZmbRosterRecoverResult::kWriteFailed;
	}
	if (!copySaveFile(saveFileMan, backupFilename, rosterFilename))
		return ZmbRosterRecoverResult::kRollbackFailed;
	saveFileMan->clearError();
	if (saveFileMan->exists(tempFilename)) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(tempFilename);
	}
	return ZmbRosterRecoverResult::kWriteFailed;
}

bool ZoombiniGameState::containsSaveFilename(const Common::Array<Common::String> &filenames, const Common::String &filename) {
	for (uint i = 0; i < filenames.size(); i++) {
		if (filenames[i].equalsIgnoreCase(filename))
			return true;
	}

	return false;
}

bool ZoombiniGameState::copySaveFile(Common::SaveFileManager *saveFileMan, const Common::String &srcFile, const Common::String &destFile) {
	if (!saveFileMan || srcFile.equalsIgnoreCase(destFile))
		return false;

	saveFileMan->clearError();
	if (saveFileMan->exists(destFile))
		return false;

	saveFileMan->clearError();
	if (saveFileMan->copySavefile(srcFile, destFile))
		return true;

	saveFileMan->clearError();
	if (saveFileMan->exists(destFile)) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(destFile);
	}
	return false;
}

bool ZoombiniGameState::moveSaveFile(Common::SaveFileManager *saveFileMan, const Common::String &src, const Common::String &dest) {
	if (!copySaveFile(saveFileMan, src, dest))
		return false;

	saveFileMan->clearError();
	if (saveFileMan->removeSavefile(src))
		return true;

	saveFileMan->clearError();
	saveFileMan->removeSavefile(dest);
	return false;
}

bool ZoombiniGameState::rollbackSaveFileCompaction(Common::SaveFileManager *saveFileMan,
												   const Common::Array<Common::String> &orgFilenames,
												   const Common::Array<Common::String> &tempFilenames,
												   const Common::Array<Common::String> &compactedFilenames,
												   int stagedCount, int compactedCount) {
	bool restored = true;
	for (int i = compactedCount - 1; 0 <= i; i--) {
		if (!moveSaveFile(saveFileMan, compactedFilenames[i], tempFilenames[i]))
			restored = false;
	}

	Common::Array<Common::String> restoredOrgFilenames;
	restoredOrgFilenames.reserve(stagedCount);
	for (int i = 0; i < stagedCount; i++) {
		// A damaged roster can have several temporary files for one original.
		// Restore that shared original once and discard the extra staged copies.
		if (containsSaveFilename(restoredOrgFilenames, orgFilenames[i])) {
			saveFileMan->clearError();
			if (saveFileMan->exists(tempFilenames[i])) {
				saveFileMan->clearError();
				if (!saveFileMan->removeSavefile(tempFilenames[i]))
					restored = false;
			}
			continue;
		}

		if (moveSaveFile(saveFileMan, tempFilenames[i], orgFilenames[i]))
			restoredOrgFilenames.push_back(orgFilenames[i]);
		else
			restored = false;
	}
	return restored;
}

ZoombiniGameState::ZmbSaveCompactResult ZoombiniGameState::compactRosterSaveFiles(Common::SaveFileManager *saveFileMan, const Common::String &target, ZmbRosterFile &roster) {
	if (!saveFileMan || !roster.isSerializedStateValid())
		return ZmbSaveCompactResult::kInvalidRoster;

	const int entryCount = roster.getEntryCount();
	Common::Array<Common::String> originalFilenames;
	Common::Array<Common::String> temporaryFilenames;
	Common::Array<Common::String> compactedFilenames;
	Common::Array<Common::String> compactedStems;
	originalFilenames.reserve(entryCount);
	temporaryFilenames.reserve(entryCount);
	compactedFilenames.reserve(entryCount);
	compactedStems.reserve(entryCount);

	bool fileNamesNeedCompaction = false;
	for (int i = 0; i < entryCount; i++) {
		const ZmbRosterEntry &entry = roster.getEntry(i);
		const Common::String storedStem = entry.getSaveFileStem();

		const Common::String originalFilename = makeSaveFilename(target, storedStem);
		if (originalFilename.empty())
			return ZmbSaveCompactResult::kInvalidRoster;
		saveFileMan->clearError();
		if (!saveFileMan->exists(originalFilename))
			return ZmbSaveCompactResult::kMissingSaveFile;

		const Common::String compactedStem = Common::String::format("ZOOM%04d", i);
		const Common::String compactedFilename = makeSaveFilename(target, compactedStem);
		if (compactedFilename.empty())
			return ZmbSaveCompactResult::kInvalidRoster;
		if (storedStem != compactedStem)
			fileNamesNeedCompaction = true;

		originalFilenames.push_back(originalFilename);
		compactedFilenames.push_back(compactedFilename);
		compactedStems.push_back(compactedStem);
	}

	for (int i = 0; i < entryCount; i++) {
		saveFileMan->clearError();
		if (saveFileMan->exists(compactedFilenames[i]) && !containsSaveFilename(originalFilenames, compactedFilenames[i]))
			return ZmbSaveCompactResult::kFileNameConflict;
	}

	const Common::String nextStem = Common::String::format("ZOOM%04d", entryCount);
	const Common::String nextFilename = makeSaveFilename(target, nextStem);
	if (nextFilename.empty())
		return ZmbSaveCompactResult::kInvalidRoster;
	saveFileMan->clearError();
	if (saveFileMan->exists(nextFilename) && !containsSaveFilename(originalFilenames, nextFilename))
		return ZmbSaveCompactResult::kFileNameConflict;

	if (!fileNamesNeedCompaction && roster._nextSaveFileNameCounter == static_cast<uint16>(entryCount))
		return ZmbSaveCompactResult::kNoChanges;

	const ZmbRosterFile originalRoster = roster;
	if (fileNamesNeedCompaction) {
		bool temporaryNamesAvailable = false;
		for (uint32 attempt = 0; !temporaryNamesAvailable; attempt++) {
			temporaryNamesAvailable = true;
			temporaryFilenames.clear();
			for (int i = 0; i < entryCount; i++) {
				const Common::String temporaryFilename = Common::String::format("%s-compact-%u-%d.tmp", target.c_str(), attempt, i);
				saveFileMan->clearError();
				if (saveFileMan->exists(temporaryFilename) || containsSaveFilename(originalFilenames, temporaryFilename) ||
					containsSaveFilename(compactedFilenames, temporaryFilename)) {
					temporaryNamesAvailable = false;
					break;
				}
				temporaryFilenames.push_back(temporaryFilename);
			}
		}

		int stagedCount = 0;
		for (int i = 0; i < entryCount; i++) {
			int duplicateSourceIdx = -1;
			for (int srcIdx = 0; srcIdx < i; srcIdx++) {
				if (originalFilenames[srcIdx].equalsIgnoreCase(originalFilenames[i])) {
					duplicateSourceIdx = srcIdx;
					break;
				}
			}

			// Preserve every damaged roster row. The first reference moves the
			// shared state into staging; later references receive staged copies.
			bool staged;
			if (0 <= duplicateSourceIdx)
				staged = copySaveFile(saveFileMan, temporaryFilenames[duplicateSourceIdx], temporaryFilenames[i]);
			else
				staged = moveSaveFile(saveFileMan, originalFilenames[i], temporaryFilenames[i]);
			if (!staged) {
				const Common::String *srcFilename;
				if (0 <= duplicateSourceIdx)
					srcFilename = &temporaryFilenames[duplicateSourceIdx];
				else
					srcFilename = &originalFilenames[i];
				saveFileMan->clearError();
				const bool srcPreserved = saveFileMan->exists(*srcFilename);
				saveFileMan->clearError();
				const bool temporaryAbsent = !saveFileMan->exists(temporaryFilenames[i]);
				if (!rollbackSaveFileCompaction(saveFileMan, originalFilenames, temporaryFilenames, compactedFilenames, stagedCount, 0) ||
					!srcPreserved || !temporaryAbsent)
					return ZmbSaveCompactResult::kRollbackFailed;
				return ZmbSaveCompactResult::kFileMoveFailed;
			}
			stagedCount += 1;
		}

		int compactedCount = 0;
		for (int i = 0; i < entryCount; i++) {
			if (!moveSaveFile(saveFileMan, temporaryFilenames[i], compactedFilenames[i])) {
				saveFileMan->clearError();
				const bool temporaryPreserved = saveFileMan->exists(temporaryFilenames[i]);
				saveFileMan->clearError();
				const bool compactedAbsent = !saveFileMan->exists(compactedFilenames[i]);
				if (!rollbackSaveFileCompaction(saveFileMan, originalFilenames, temporaryFilenames, compactedFilenames, stagedCount, compactedCount) ||
					!temporaryPreserved || !compactedAbsent)
					return ZmbSaveCompactResult::kRollbackFailed;
				return ZmbSaveCompactResult::kFileMoveFailed;
			}
			compactedCount += 1;
		}
	}

	for (int i = 0; i < entryCount; i++) {
		ZmbRosterEntry &entry = roster.getEntry(i);
		memset(entry._fileName, 0, ARRAYSIZE(entry._fileName));
		memcpy(entry._fileName, compactedStems[i].c_str(), compactedStems[i].size());
	}
	roster._nextSaveFileNameCounter = static_cast<uint16>(entryCount);

	const Common::String rosterFilename = target + ".WHO";
	Common::String rosterBackupFilename;
	for (uint32 attempt = 0; rosterBackupFilename.empty(); attempt++) {
		const Common::String candidate = Common::String::format("%s-compact-roster-%u.tmp", target.c_str(), attempt);
		saveFileMan->clearError();
		if (!saveFileMan->exists(candidate))
			rosterBackupFilename = candidate;
	}

	saveFileMan->clearError();
	if (!saveFileMan->copySavefile(rosterFilename, rosterBackupFilename)) {
		saveFileMan->clearError();
		if (saveFileMan->exists(rosterBackupFilename)) {
			saveFileMan->clearError();
			if (!saveFileMan->removeSavefile(rosterBackupFilename))
				warning("Could not remove incomplete Zoombini roster backup '%s'", rosterBackupFilename.c_str());
		}
		roster = originalRoster;
		if (fileNamesNeedCompaction &&
			!rollbackSaveFileCompaction(saveFileMan, originalFilenames, temporaryFilenames, compactedFilenames, entryCount, entryCount))
			return ZmbSaveCompactResult::kRollbackFailed;
		return ZmbSaveCompactResult::kRosterWriteFailed;
	}

	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
	if (!saveRosterFile(saveFileMan, rosterFilename, roster, platform)) {
		roster = originalRoster;
		const bool filesRestored = !fileNamesNeedCompaction ||
								   rollbackSaveFileCompaction(saveFileMan, originalFilenames, temporaryFilenames, compactedFilenames, entryCount, entryCount);
		saveFileMan->clearError();
		const bool rosterRestored = saveFileMan->copySavefile(rosterBackupFilename, rosterFilename);
		if (rosterRestored) {
			saveFileMan->clearError();
			if (!saveFileMan->removeSavefile(rosterBackupFilename))
				warning("Could not remove Zoombini roster backup '%s'", rosterBackupFilename.c_str());
		}
		if (!filesRestored || !rosterRestored)
			return ZmbSaveCompactResult::kRollbackFailed;
		return ZmbSaveCompactResult::kRosterWriteFailed;
	}

	saveFileMan->clearError();
	if (!saveFileMan->removeSavefile(rosterBackupFilename))
		warning("Could not remove Zoombini roster backup '%s'", rosterBackupFilename.c_str());

	return ZmbSaveCompactResult::kSuccess;
}

Common::Array<ZoombiniSaveSummary> ZoombiniGameState::listSaveSummaries(const Common::String &target) {
	Common::Array<ZoombiniSaveSummary> summaries;
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	ZmbRosterFile roster;
	if (!loadRosterFile(saveFileMan, target + ".WHO", roster))
		return summaries;

	const bool rosterHeaderValid = roster.hasValidEntryCount() && roster.hasValidNextSaveFileNameCounter();
	const int entryCount = roster.getEntryCount();
	for (int i = 0; i < entryCount; i++) {
		const ZmbRosterEntry &rosterEntry = roster.getEntry(i);
		ZoombiniSaveSummary summary;
		const uint16 saveNameLength = rosterEntry.getSaveNameLength();
		const bool saveNameValid = saveNameLength < ARRAYSIZE(rosterEntry._saveName);
		const uint16 boundedSaveNameLength = MIN<uint16>(saveNameLength, static_cast<uint16>(ARRAYSIZE(rosterEntry._saveName)));
		summary._saveName = Common::String(reinterpret_cast<const char *>(rosterEntry._saveName), boundedSaveNameLength);
		summary._saveFileNumber = rosterEntry.getSaveFileNumStr();
		if (!rosterHeaderValid || !saveNameValid || summary._saveFileNumber.empty()) {
			summaries.push_back(summary);
			continue;
		}
		summary._fileName = makeSaveFilename(target, rosterEntry.getSaveFileStem());
		if (summary._fileName.empty()) {
			summaries.push_back(summary);
			continue;
		}
		Common::InSaveFile *stateFile = saveFileMan->openForLoading(summary._fileName);
		if (stateFile) {
			const ZmbSaveFormat format = getSaveFormat(*stateFile);
			summary._saveFormat = format;
			if (format != ZmbSaveFormat::kInvalid) {
				ZmbStateFile state;
				Common::Serializer serializer(stateFile, nullptr);
				const bool hasSyncSucc = state.sync(serializer, format);
				if (!stateFile->err()) {
					if (!hasSyncSucc) {
						summary._stateIssue = ZmbSaveIssue::kMagic;
						warning("state: corrupted save state: magic");
					}
					if (hasSyncSucc && summarizeState(state, format, summary)) {
						summary._stateValid = true;
					} else {
						ZmbStateFile recoveredState = state;
						summary._stateRecoverable = recoverState(recoveredState, format);
					}
				}
			}
			delete stateFile;
		}

		summaries.push_back(summary);
	}

	return summaries;
}

bool ZoombiniGameState::deleteSaveForTarget(const Common::String &target, int slot) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	ZmbRosterFile roster;
	if (!loadRosterFile(saveFileMan, target + ".WHO", roster) || !roster.hasEntry(slot))
		return false;

	const Common::String filename = makeSaveFilename(target, roster.getEntry(slot).getSaveFileStem());
	if (!roster.removeEntryAt(slot))
		return false;
	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
	if (!saveRosterFile(saveFileMan, target + ".WHO", roster, platform))
		return false;
	// A corrupt roster row can still be removed, but an invalid stem must not authorize deleting a state file.
	if (filename.empty())
		return true;

	bool filenameStillReferenced = false;
	for (int i = 0; i < roster.getEntryCount(); i++) {
		if (filename.equalsIgnoreCase(makeSaveFilename(target, roster.getEntry(i).getSaveFileStem()))) {
			filenameStillReferenced = true;
			break;
		}
	}
	if (!filenameStillReferenced && !saveFileMan->removeSavefile(filename))
		warning("Could not remove deleted Zoombini save file '%s'", filename.c_str());

	return true;
}

bool ZoombiniGameState::renameSaveForTarget(const Common::String &target, int slot, const Common::U32String &saveName) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	ZmbRosterFile roster;
	if (!loadRosterFile(saveFileMan, target + ".WHO", roster))
		return false;

	if (!ZoombiniGameState::renameRosterEntry(target, roster, slot, saveName))
		return false;

	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
	return saveRosterFile(saveFileMan, target + ".WHO", roster, platform);
}

bool ZoombiniGameState::moveSaveForTarget(const Common::String &target, int slot, int destSlot) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	ZmbRosterFile roster;
	if (!loadRosterFile(saveFileMan, target + ".WHO", roster) || slot < 0 || destSlot < 0 ||
		!roster.hasEntry(slot) || !roster.hasEntry(destSlot) ||
		(slot + 1 != destSlot && destSlot + 1 != slot))
		return false;

	if (!roster.swapEntries(slot, destSlot))
		return false;

	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
	return saveRosterFile(saveFileMan, target + ".WHO", roster, platform);
}

ZoombiniGameState::ZmbSaveRecoverResult ZoombiniGameState::recoverSaveForTarget(const Common::String &target, int slot) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	ZmbRosterFile roster;
	if (!loadRosterFile(saveFileMan, target + ".WHO", roster) || !roster.isSerializedStateValid() || !roster.hasEntry(slot))
		return ZmbSaveRecoverResult::kNotRecoverable;

	const ZmbRosterEntry &rosterEntry = roster.getEntry(slot);
	const uint16 saveNameLength = rosterEntry.getSaveNameLength();
	if (ARRAYSIZE(rosterEntry._saveName) <= saveNameLength || rosterEntry.getSaveFileNumStr().empty())
		return ZmbSaveRecoverResult::kNotRecoverable;

	const Common::String filename = makeSaveFilename(target, rosterEntry.getSaveFileStem());
	if (filename.empty())
		return ZmbSaveRecoverResult::kNotRecoverable;
	Common::InSaveFile *stateFile = saveFileMan->openForLoading(filename);
	if (!stateFile)
		return ZmbSaveRecoverResult::kNotRecoverable;

	const ZmbSaveFormat format = getSaveFormat(*stateFile);
	ZmbStateFile state;
	bool stateSyncSucceeded = false;
	if (format != ZmbSaveFormat::kInvalid) {
		Common::Serializer serializer(stateFile, nullptr);
		stateSyncSucceeded = state.sync(serializer, format);
	}
	const bool stateRead = format != ZmbSaveFormat::kInvalid && !stateFile->err();
	delete stateFile;
	if (!stateRead)
		return ZmbSaveRecoverResult::kNotRecoverable;

	ZoombiniSaveSummary summary;
	if ((stateSyncSucceeded && summarizeState(state, format, summary)) || !recoverState(state, format))
		return ZmbSaveRecoverResult::kNotRecoverable;
	const ZmbSaveFormat writeFormat = ZmbStateFile::getWriteSaveFormat(format);
	if (format != writeFormat)
		upgradeStateForVariant(state, format, writeFormat);

	Common::String temporaryFilename;
	for (uint32 attempt = 0; attempt < 1024 && temporaryFilename.empty(); attempt++) {
		const Common::String candidate = Common::String::format("%s-recovery-%u.tmp", filename.c_str(), attempt);
		saveFileMan->clearError();
		if (!saveFileMan->exists(candidate))
			temporaryFilename = candidate;
	}
	if (temporaryFilename.empty())
		return ZmbSaveRecoverResult::kTemporaryWriteFailed;

	Common::OutSaveFile *outputFile = saveFileMan->openForSaving(temporaryFilename);
	if (!outputFile) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(temporaryFilename);
		return ZmbSaveRecoverResult::kTemporaryWriteFailed;
	}
	Common::Serializer outputSerializer(nullptr, outputFile);
	const bool hasSyncSucc = state.sync(outputSerializer, writeFormat);
	outputFile->finalize();
	const bool hasWriteSucc = hasSyncSucc && !outputFile->err();
	delete outputFile;
	if (!hasWriteSucc) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(temporaryFilename);
		return ZmbSaveRecoverResult::kTemporaryWriteFailed;
	}

	const auto hasExpectedFormat = [saveFileMan, format](const Common::String &candidate) {
		saveFileMan->clearError();
		Common::InSaveFile *file = saveFileMan->openForLoading(candidate);
		if (!file)
			return false;
		const bool valid = getSaveFormat(*file) == format && !file->err();
		delete file;
		return valid;
	};
	const auto isRecoveredFileValid = [saveFileMan, writeFormat](const Common::String &candidate) {
		saveFileMan->clearError();
		Common::InSaveFile *file = saveFileMan->openForLoading(candidate);
		if (!file)
			return false;
		const ZmbSaveFormat candidateFormat = getSaveFormat(*file);
		ZmbStateFile candidateState;
		bool candidateSyncSucceeded = false;
		if (candidateFormat == writeFormat) {
			Common::Serializer serializer(file, nullptr);
			candidateSyncSucceeded = candidateState.sync(serializer, writeFormat);
		}
		const bool readSucceeded = candidateFormat == writeFormat && candidateSyncSucceeded && !file->err();
		delete file;
		ZoombiniSaveSummary candidateSummary;
		return readSucceeded && summarizeState(candidateState, writeFormat, candidateSummary);
	};
	if (!isRecoveredFileValid(temporaryFilename)) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(temporaryFilename);
		return ZmbSaveRecoverResult::kTemporaryWriteFailed;
	}

	Common::String backupFilename;
	for (uint32 attempt = 0; attempt < 1024 && backupFilename.empty(); attempt++) {
		const Common::String candidate = Common::String::format("%s-recovery-%u.bak", filename.c_str(), attempt);
		saveFileMan->clearError();
		if (!saveFileMan->exists(candidate))
			backupFilename = candidate;
	}
	if (backupFilename.empty() || !copySaveFile(saveFileMan, filename, backupFilename) || !hasExpectedFormat(backupFilename)) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(temporaryFilename);
		if (!backupFilename.empty()) {
			saveFileMan->clearError();
			saveFileMan->removeSavefile(backupFilename);
		}
		return ZmbSaveRecoverResult::kBackupFailed;
	}

	saveFileMan->clearError();
	if (!saveFileMan->removeSavefile(filename)) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(temporaryFilename);
		saveFileMan->clearError();
		saveFileMan->removeSavefile(backupFilename);
		return ZmbSaveRecoverResult::kReplaceFailed;
	}

	const bool replaced = moveSaveFile(saveFileMan, temporaryFilename, filename);
	if (replaced && isRecoveredFileValid(filename)) {
		warning("state: recovered save file '%s'; backup is '%s'", filename.c_str(), backupFilename.c_str());
		return ZmbSaveRecoverResult::kSuccess;
	}

	saveFileMan->clearError();
	if (saveFileMan->exists(filename)) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(filename);
	}
	const bool restored = copySaveFile(saveFileMan, backupFilename, filename);
	saveFileMan->clearError();
	if (saveFileMan->exists(temporaryFilename)) {
		saveFileMan->clearError();
		saveFileMan->removeSavefile(temporaryFilename);
	}
	if (!restored)
		return ZmbSaveRecoverResult::kRollbackFailed;

	saveFileMan->clearError();
	if (!saveFileMan->removeSavefile(backupFilename))
		warning("state: could not remove recovery backup '%s'", backupFilename.c_str());
	return ZmbSaveRecoverResult::kReplaceFailed;
}

ZoombiniGameState::ZmbSaveCompactResult ZoombiniGameState::compactSaveFilesForTarget(const Common::String &target) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	ZmbRosterFile roster;
	if (!loadRosterFile(saveFileMan, target + ".WHO", roster))
		return ZmbSaveCompactResult::kInvalidRoster;

	return compactRosterSaveFiles(saveFileMan, target, roster);
}

bool ZoombiniGameState::isSaveCompactionNeededForTarget(const Common::String &target) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	ZmbRosterFile roster;
	if (!loadRosterFile(saveFileMan, target + ".WHO", roster))
		return false;

	if (!roster.isSerializedStateValid())
		return false;

	const int entryCount = roster.getEntryCount();
	Common::Array<Common::String> originalFilenames;
	originalFilenames.reserve(entryCount);
	bool fileNamesNeedCompaction = false;
	for (int i = 0; i < entryCount; i++) {
		const ZmbRosterEntry &entry = roster.getEntry(i);
		const Common::String storedStem = entry.getSaveFileStem();
		const Common::String originalFilename = makeSaveFilename(target, storedStem);
		if (originalFilename.empty())
			return false;
		saveFileMan->clearError();
		if (!saveFileMan->exists(originalFilename))
			return false;
		originalFilenames.push_back(originalFilename);

		const Common::String compactedStem = Common::String::format("ZOOM%04d", i);
		if (storedStem != compactedStem)
			fileNamesNeedCompaction = true;
	}

	const bool counterNeedsCompaction = roster._nextSaveFileNameCounter != static_cast<uint16>(entryCount);
	if (!fileNamesNeedCompaction && !counterNeedsCompaction)
		return false;

	// Do not offer an operation that the compactor would reject because an
	// unlisted state file already owns one of the destination names.
	for (int i = 0; i < entryCount; i++) {
		const Common::String compactedStem = Common::String::format("ZOOM%04d", i);
		const Common::String compactedFilename = makeSaveFilename(target, compactedStem);
		if (compactedFilename.empty())
			return false;
		saveFileMan->clearError();
		if (saveFileMan->exists(compactedFilename) &&
			!containsSaveFilename(originalFilenames, compactedFilename))
			return false;
	}

	const Common::String nextStem = Common::String::format("ZOOM%04d", entryCount);
	const Common::String nextFilename = makeSaveFilename(target, nextStem);
	if (nextFilename.empty())
		return false;
	saveFileMan->clearError();
	if (saveFileMan->exists(nextFilename) &&
		!containsSaveFilename(originalFilenames, nextFilename))
		return false;

	return true;
}

ZoombiniGameState::LoadGameResult ZoombiniGameState::loadGame(int slot) {
	const LoadGameResult result = loadState(slot);
	if (result != LoadGameResult::kSuccess)
		return result;

	_gameStateReadyFlag = true;
	if (_journeyState._isDirty)
		markSaveBeforeQuitPending();
	else
		clearSaveBeforeQuitPending();
	suppressSaveBeforeQuitMarkForLoad();
	_vm->syncSoundSettings();

	return LoadGameResult::kSuccess;
}

bool ZoombiniGameState::saveGame(int slot) {
	if (inPracticeMode()) {
		warning("Cannot save Zoombini game while in practice mode");
		return false;
	}
	if (_debugStateMutatedSaveHardBlockFlag) {
		warning("Cannot save synthetic Zoombini debug state");
		return false;
	}

	if (!_r.isSerializedStateValid() || !_r.hasEntry(slot))
		return false;

	if (!saveState(slot)) {
		return false;
	}
	clearSaveBeforeQuitPending();
	clearDebugStateMutatedSaveSoftBlock();
	return true;
}

bool ZoombiniGameState::saveNewGame(const Common::U32String &saveName) {
	if (_debugStateMutatedSaveHardBlockFlag) {
		warning("Cannot save synthetic Zoombini debug state");
		return false;
	}

	Common::String encodedSaveName;
	if (!_r.isSerializedStateValid() ||
		!ZmbRosterEntry::encodeSaveName(saveName, _vm->_text->getExeCodePage(), encodedSaveName) ||
		0 <= searchSaveSlotByName(saveName))
		return false;

	const int slot = getAvailableSaveSlot();
	if (slot < 0)
		return false;

	const uint16 oldFileNameCounter = _r._nextSaveFileNameCounter;
	const int32 oldCurrentSaveSlot = _currentSaveSlot;
	const bool oldStateDirty = _journeyState._isDirty;

	ZmbRosterEntry entry;
	memcpy(entry._saveName, encodedSaveName.c_str(), encodedSaveName.size());
	if (!appendNewSaveEntryForTarget(_saveFileMan, getTargetName(), _r, entry)) {
		_r._nextSaveFileNameCounter = oldFileNameCounter;
		return false;
	}

	if (!saveState(slot)) {
		_r.removeEntryAt(slot);
		_r._nextSaveFileNameCounter = oldFileNameCounter;
		_currentSaveSlot = oldCurrentSaveSlot;
		return false;
	}

	if (saveRoster()) {
		clearSaveBeforeQuitPending();
		clearDebugStateMutatedSaveSoftBlock();
		return true;
	}

	_saveFileMan->removeSavefile(getSaveFilename(slot));
	_r.removeEntryAt(slot);
	_r._nextSaveFileNameCounter = oldFileNameCounter;
	_currentSaveSlot = oldCurrentSaveSlot;
	_journeyState._isDirty = oldStateDirty;
	return false;
}

bool ZoombiniGameState::renameGame(int slot, const Common::U32String &saveName) {
	Common::String encodedSaveName;
	if (!_r.isSerializedStateValid() || !_r.hasEntry(slot) || saveName.empty() ||
		!ZmbRosterEntry::encodeSaveName(saveName, _vm->_text->getExeCodePage(), encodedSaveName))
		return false;

	const int duplicateSlot = searchSaveSlotByName(saveName);
	if (0 <= duplicateSlot && duplicateSlot != slot)
		return false;

	ZmbRosterEntry &entry = _r.getEntry(slot);
	byte oldSaveName[ARRAYSIZE(entry._saveName)];
	memcpy(oldSaveName, entry._saveName, ARRAYSIZE(oldSaveName));

	memset(entry._saveName, 0, ARRAYSIZE(entry._saveName));
	memcpy(entry._saveName, encodedSaveName.c_str(), encodedSaveName.size());
	if (saveRoster())
		return true;

	memcpy(entry._saveName, oldSaveName, ARRAYSIZE(oldSaveName));
	return false;
}

bool ZoombiniGameState::moveGame(int slot, int destSlot) {
	if (!_r.isSerializedStateValid() || !_r.hasEntry(slot) || !_r.hasEntry(destSlot) ||
		(slot + 1 != destSlot && destSlot + 1 != slot))
		return false;

	if (!_r.swapEntries(slot, destSlot))
		return false;

	if (!saveRoster()) {
		_r.swapEntries(slot, destSlot);
		return false;
	}

	if (_currentSaveSlot == slot)
		_currentSaveSlot = destSlot;
	else if (_currentSaveSlot == destSlot)
		_currentSaveSlot = slot;

	return true;
}

void ZoombiniGameState::markDebugStateMutatedSaveSoftBlock() {
	_debugStateMutatedSaveSoftBlockFlag = true;
	_journeyState._isDirty = true;
	_vm->_system->displayMessageOnOSD(_("Debugger forcibly changed the save state.\nSaving now may corrupt the save file."));
}

void ZoombiniGameState::markDebugStateMutatedSaveHardBlock() {
	_debugStateMutatedSaveHardBlockFlag = true;
	markDebugStateMutatedSaveSoftBlock();
}

bool ZoombiniGameState::deleteGameAndShiftRoster(int slot) {
	if (!_r.isSerializedStateValid() || !_r.hasEntry(slot))
		return false;

	const Common::String filename = getSaveFilename(slot);
	const ZmbRosterFile originalRoster = _r;
	const int32 originalCurrentSaveSlot = _currentSaveSlot;
	_r.removeEntryAt(slot);

	if (_currentSaveSlot == slot) {
		_currentSaveSlot = kUnsavedNewGame;
	} else if (slot < _currentSaveSlot) {
		_currentSaveSlot -= 1;
	}

	if (!saveRoster()) {
		_r = originalRoster;
		_currentSaveSlot = originalCurrentSaveSlot;
		return false;
	}

	bool filenameStillReferenced = false;
	for (int i = 0; i < _r.getEntryCount(); i++) {
		if (filename.equalsIgnoreCase(getSaveFilename(i))) {
			filenameStillReferenced = true;
			break;
		}
	}
	if (!filenameStillReferenced && !_saveFileMan->removeSavefile(filename))
		warning("Could not remove deleted Zoombini save file '%s'", filename.c_str());
	return true;
}

ZoombiniGameState::LoadGameResult ZoombiniGameState::loadState(int slot) {
	if (!_r.isSerializedStateValid() || !_r.hasEntry(slot))
		return LoadGameResult::kFailed;

	Common::String filename = getSaveFilename(slot);
	if (filename.empty())
		return LoadGameResult::kFailed;
	Common::InSaveFile *loadFile = _saveFileMan->openForLoading(filename);
	if (!loadFile) {
		const Common::ErrorCode openError = _saveFileMan->getError().getCode();
		if (openError == Common::kPathDoesNotExist)
			return LoadGameResult::kMissingFile;
		if (openError != Common::kNoError)
			return LoadGameResult::kFailed;
		if (!_saveFileMan->exists(filename)) {
			if (_saveFileMan->getError().getCode() == Common::kNoError)
				return LoadGameResult::kMissingFile;
			else
				return LoadGameResult::kFailed;
		}

		// The compression probe can reject an empty file or a partial signature before returning a stream.
		Common::ScopedPtr<Common::InSaveFile> rawFile(_saveFileMan->openRawFile(filename));
		const int64 rawSize = rawFile ? rawFile->size() : -1;
		if (0 <= rawSize && rawSize < 2)
			return LoadGameResult::kInvalidFile;
		return LoadGameResult::kFailed;
	}

	debugC(1, MohawkEngine_Zoombini::kDebugSaveLoad01, "state: loading game from '%s'", filename.c_str());

	// Prefer exact cross-platform detection, then apply the target's native prefix rules for non-exact file lengths.
	const int32 size = loadFile->size();
	const ZmbSaveFormat targetFormat = getTargetSaveFormat(_vm);
	ZmbSaveFormat srcFormat = getSaveFormat(*loadFile);
	if (!canLoadSaveFormat(srcFormat))
		srcFormat = getLoadSaveFormatFromSize(size, targetFormat);
	if (!canLoadSaveFormat(srcFormat)) {
		warning("Cannot load Zoombini save file '%s': size %d is incompatible with target format %s",
				filename.c_str(), size, getSaveFormatName(targetFormat).encode(Common::kUtf8).c_str());
		delete loadFile;
		return LoadGameResult::kInvalidFile;
	}

	if (!hasValidStateFileMagic(*loadFile, srcFormat)) {
		warning("Cannot load Zoombini save file '%s': invalid state-file magic", filename.c_str());
		delete loadFile;
		return LoadGameResult::kInvalidFile;
	}
	if (!loadFile->seek(0)) {
		warning("Cannot load Zoombini save file '%s': could not rewind after checking state-file magic", filename.c_str());
		delete loadFile;
		return LoadGameResult::kFailed;
	}

	// Show one format warning before decoding; a platform change takes precedence over a missing-field warning.
	const bool platformConversion = ZmbStateFile::getSavePlatform(srcFormat) != ZmbStateFile::getSavePlatform(targetFormat);
	Common::U32String formatWarning;
	if (platformConversion)
		formatWarning = _vm->_text->getLocalizedString(ZoombiniText::kSvmDialogBodyLoadOtherPlatformSave);
	else if (isNewerThanTargetSaveFormat(srcFormat, targetFormat))
		formatWarning = _vm->_text->getLocalizedString(ZoombiniText::kSvmDialogBodyLoadNewerSaveFormat);

	if (!formatWarning.empty() && _vm->openConfirmMsgBoxDialog(formatWarning) != ZoombiniDialogResult::kYes) {
		delete loadFile;
		return LoadGameResult::kCancelled;
	}

	// Deserialize with the source's layout into a local state; keep the current journey until all checks succeed.
	ZmbStateFile loadedState;
	Common::Serializer s(loadFile, nullptr);
	const bool stateSyncSucceeded = loadedState.sync(s, srcFormat);
	const bool readFailed = !stateSyncSucceeded || loadFile->err();
	delete loadFile;

	ZoombiniSaveSummary ignoredSummary;
	if (readFailed || !summarizeState(loadedState, srcFormat, ignoredSummary)) {
		warning("state: corrupted save file '%s'", filename.c_str());
		return LoadGameResult::kInvalidFile;
	}

	upgradeStateForVariant(loadedState, srcFormat, targetFormat);
	loadedState._isDirty = platformConversion;

	// Structural conversion preserves name bytes. Regeneration is a separate target-language decision requiring approval.
	const Common::U32String regeneratePromptBody = _vm->_text->getLocalizedString(ZoombiniText::kSvmDialogBodyAskRegenerateZoombiniNames);
	if (hasUnsupportedZoombiniName(loadedState, *_vm->_text) &&
		_vm->openConfirmMsgBoxDialog(regeneratePromptBody) == ZoombiniDialogResult::kYes) {
		replaceZoombiniNamesWithStandardNames(loadedState);
		loadedState._isDirty = true;
	}
	_journeyState = loadedState;

	_currentSaveSlot = slot;
	clearDebugStateMutatedSaveSoftBlock();
	_debugStateMutatedSaveHardBlockFlag = false;
	return LoadGameResult::kSuccess;
}

void ZoombiniGameState::syncGameState(Common::Serializer &s, ZmbSaveFormat format) {
	// Let the state-file serializer select the native fields and alignment from the format.
	_journeyState.sync(s, format);
}

void ZoombiniGameState::dumpCurrentState(Common::WriteStream &out) {
	Common::Serializer s(nullptr, &out);
	const ZmbSaveFormat targetFormat = getTargetSaveFormat(_vm);
	_journeyState.sync(s, targetFormat);
}

Common::String ZoombiniGameState::getTargetName() const {
	return ConfMan.getActiveDomainName();
}

Common::String ZoombiniGameState::makeSaveFilename(const Common::String &targetName, const Common::String &fileStem) {
	// The roster stores the legacy "ZOOM####" base name; the four-digit counter
	// suffix uniquely identifies the save within this target's namespace.
	// Check the owned string's exact length before indexing; fixed roster fields are decoded by getSaveFileStem().
	if (fileStem.size() != 8 || !fileStem.hasPrefix("ZOOM"))
		return Common::String();

	for (uint i = 4; i < fileStem.size(); i++) {
		const char digit = fileStem[i];
		if (digit < '0' || '9' < digit)
			return Common::String();
	}
	return Common::String::format("%s-%s.ZMB", targetName.c_str(), fileStem.c_str() + 4);
}

bool ZoombiniGameState::appendNewSaveEntryForTarget(Common::SaveFileManager *saveFileMan, const Common::String &target, ZmbRosterFile &roster, ZmbRosterEntry entry) {
	if (!saveFileMan || !roster.isSerializedStateValid() || roster.getEntryCapacity() <= roster.getEntryCount())
		return false;

	// Advance monotonically past both roster-owned stems and orphan files left in the target's save namespace.
	const uint16 originalCounter = roster._nextSaveFileNameCounter;
	uint32 candidateCounter = originalCounter;
	while (candidateCounter <= 9999) {
		const Common::String stem = Common::String::format("ZOOM%04u", candidateCounter);
		bool usedByRoster = false;
		for (int i = 0; i < roster.getEntryCount(); i++) {
			const Common::String saveFileNumber = roster.getEntry(i).getSaveFileNumStr();
			if (saveFileNumber.empty())
				return false;
			const Common::String existingStem = Common::String::format("ZOOM%s", saveFileNumber.c_str());
			if (existingStem == stem) {
				usedByRoster = true;
				break;
			}
		}

		const Common::String filename = makeSaveFilename(target, stem);
		if (filename.empty())
			return false;
		saveFileMan->clearError();
		if (!usedByRoster && !saveFileMan->exists(filename)) {
			// Temporarily select this free counter; restore it if appending cannot commit the roster entry.
			roster._nextSaveFileNameCounter = static_cast<uint16>(candidateCounter);
			if (roster.appendNewSaveEntry(entry))
				return true;

			roster._nextSaveFileNameCounter = originalCounter;
			return false;
		}

		candidateCounter += 1;
	}

	return false;
}

Common::String ZoombiniGameState::getSaveFilename(int slot) const {
	if (!_r.isSerializedStateValid() || !_r.hasEntry(slot))
		return Common::String();
	return makeSaveFilename(getTargetName(), _r.getEntry(slot).getSaveFileStem());
}

Common::String ZoombiniGameState::getRosterFilename() const {
	return getTargetName() + ".WHO";
}

bool ZoombiniGameState::hasUnsupportedZoombiniName(const ZmbStateFile &state, ZoombiniText &text) {
	// Active packs use their logical prefixes; stale unused tail slots must not request regeneration.
	const ZmbStateActivePack *packs[] = {
		&state._zmbPackIsle,
		&state._zmbPackBC1,
		&state._zmbPackBC2,
		&state._zmbPackActive,
	};
	for (uint32 packIdx = 0; packIdx < ARRAYSIZE(packs); packIdx++) {
		for (int16 entryIdx = 0; entryIdx < packs[packIdx]->getPackZmbCount(); entryIdx++) {
			if (!packs[packIdx]->getEntry(entryIdx).hasSupportedName(text))
				return true;
		}
	}

	// Stored belts are sparse, so inspect every serialized slot rather than treating the count as a populated prefix.
	const ZmbStateStoredChunk *chunks[] = {
		&state._storedChunkBC1,
		&state._storedChunkBC2,
		&state._storedChunkTown,
	};
	for (uint32 chunkIdx = 0; chunkIdx < ARRAYSIZE(chunks); chunkIdx++) {
		for (int16 entryIdx = 0; entryIdx < chunks[chunkIdx]->getEntryCapacity(); entryIdx++) {
			if (!chunks[chunkIdx]->getEntry(entryIdx).hasSupportedName(text))
				return true;
		}
	}

	return false;
}

void ZoombiniGameState::replaceZoombiniNamesWithStandardNames(ZmbStateFile &state) {
	// After user approval, visit the same logical packs and sparse storage as the compatibility scan.
	// Generate replacements through the active release's normal name selector, leaving empty name fields empty.
	ZmbStateActivePack *packs[] = {
		&state._zmbPackIsle,
		&state._zmbPackBC1,
		&state._zmbPackBC2,
		&state._zmbPackActive,
	};
	for (uint32 packIdx = 0; packIdx < ARRAYSIZE(packs); packIdx++) {
		for (int16 entryIdx = 0; entryIdx < packs[packIdx]->getPackZmbCount(); entryIdx++) {
			ZmbStateActiveEntry &entry = packs[packIdx]->getEntry(entryIdx);
			if (entry.hasSerializedName())
				entry.setU32Name(_vm, _vm->_text->pickNextZoombiniName());
		}
	}

	ZmbStateStoredChunk *chunks[] = {
		&state._storedChunkBC1,
		&state._storedChunkBC2,
		&state._storedChunkTown,
	};
	for (uint32 chunkIdx = 0; chunkIdx < ARRAYSIZE(chunks); chunkIdx++) {
		for (int16 entryIdx = 0; entryIdx < chunks[chunkIdx]->getEntryCapacity(); entryIdx++) {
			ZmbStateStoredEntry &entry = chunks[chunkIdx]->getEntry(entryIdx);
			if (entry.hasSerializedName())
				entry.setName(_vm, _vm->_text->pickNextZoombiniName());
		}
	}
}

bool ZoombiniGameState::saveState(int slot) {
	const Common::String filename = getSaveFilename(slot);
	if (filename.empty())
		return false;

	ZoombiniPage *page = _vm->getActivePage();
	if (!page)
		return false;

	const ZoombiniPageType pageType = page->getPageType();
	ZmbStateActivePack *temporaryDestPack = nullptr;
	bool clearActiveBeforeWrite = false;
	bool writeState = true;

	switch (pageType) {
	case ZoombiniPageType::kRodMap:
	case ZoombiniPageType::kTown:
		// These pages suppress runner serialization.
		clearActiveBeforeWrite = true;
		break;
	case ZoombiniPageType::kPicker:
	case ZoombiniPageType::kBasecamp1:
	case ZoombiniPageType::kBasecamp2:
	case ZoombiniPageType::kXfer:
	case ZoombiniPageType::kBridge:
	case ZoombiniPageType::kTunnels:
	case ZoombiniPageType::kPizza:
	case ZoombiniPageType::kFerry:
	case ZoombiniPageType::kLilly:
	case ZoombiniPageType::kSlides:
	case ZoombiniPageType::kFleens:
	case ZoombiniPageType::kHotel:
	case ZoombiniPageType::kNet:
	case ZoombiniPageType::kCaves:
	case ZoombiniPageType::kSmoke:
	case ZoombiniPageType::kMaze:
		page->saveSnoidsToPack(true);
		break;
	default:
		writeState = false;
		break;
	}

	if (writeState) {
		switch (pageType) {
		case ZoombiniPageType::kPicker:
			_journeyState._zmbPackActive.copyTo(_journeyState._zmbPackIsle);
			temporaryDestPack = &_journeyState._zmbPackIsle;
			clearActiveBeforeWrite = true;
			break;
		case ZoombiniPageType::kBasecamp1:
			_journeyState._zmbPackActive.copyTo(_journeyState._zmbPackBC1);
			temporaryDestPack = &_journeyState._zmbPackBC1;
			clearActiveBeforeWrite = true;
			break;
		case ZoombiniPageType::kBasecamp2:
			_journeyState._zmbPackActive.copyTo(_journeyState._zmbPackBC2);
			temporaryDestPack = &_journeyState._zmbPackBC2;
			clearActiveBeforeWrite = true;
			break;
		default:
			break;
		}
	}

	if (clearActiveBeforeWrite || !writeState)
		_journeyState._zmbPackActive.clearEntries();
	if (!writeState)
		return false;

	_saveFileMan->clearError();
	Common::OutSaveFile *saveFile = _saveFileMan->openForSaving(filename);
	if (!saveFile) {
		if (temporaryDestPack)
			temporaryDestPack->clearEntries();
		_journeyState._zmbPackActive.clearEntries();
		warning("Cannot create Zoombini state save file '%s': %s", filename.c_str(),
				getSaveFileWriteError(_saveFileMan, Common::kCreatingFileFailed).getDesc().c_str());
		showStateFileWriteFailure(_saveFileMan, filename, Common::kCreatingFileFailed);
		return false;
	}

	debugC(1, MohawkEngine_Zoombini::kDebugSaveLoad01, "state: saving game to '%s'", filename.c_str());

	Common::Serializer s(nullptr, saveFile);
	const ZmbSaveFormat targetFormat = getTargetSaveFormat(_vm);
	syncGameState(s, targetFormat);
	saveFile->finalize();
	const bool writeFailed = saveFile->err();
	delete saveFile;

	if (temporaryDestPack)
		temporaryDestPack->clearEntries();
	_journeyState._zmbPackActive.clearEntries();
	if (writeFailed) {
		warning("Cannot write Zoombini state save file '%s': %s", filename.c_str(),
				getSaveFileWriteError(_saveFileMan, Common::kWritingFailed).getDesc().c_str());
		showStateFileWriteFailure(_saveFileMan, filename, Common::kWritingFailed);
		return false;
	}

	_journeyState._isDirty = false;
	_currentSaveSlot = slot;
	return true;
}

void ZoombiniGameState::loadRoster() {
	Common::String filename = getRosterFilename();
	Common::InSaveFile *rosterFile = _saveFileMan->openForLoading(filename);
	if (!rosterFile) {
		return;
	}

	debugC(1, MohawkEngine_Zoombini::kDebugSaveLoad01, "state: loading roster from '%s'", filename.c_str());

	ZmbRosterFile parsedRoster;
	if (!parseRoster(rosterFile, parsedRoster) || !parsedRoster.isSerializedStateValid()) {
		warning("Invalid or corrupted Zoombini roster");
		delete rosterFile;
		return;
	}

	_r = parsedRoster;
	delete rosterFile;
}

bool ZoombiniGameState::saveRoster() {
	Common::String filename = getRosterFilename();
	debugC(1, MohawkEngine_Zoombini::kDebugSaveLoad01, "state: saving roster to '%s'", filename.c_str());
	Common::ErrorCode fallbackErrorCode;
	if (writeRosterFile(_saveFileMan, filename, _r, _vm->getPlatform(), &fallbackErrorCode))
		return true;

	if (_r.isSerializedStateValid()) {
		warning("Cannot write Zoombini save roster '%s': %s", filename.c_str(), getSaveFileWriteError(_saveFileMan, fallbackErrorCode).getDesc().c_str());
		showRosterFileWriteFailure(_saveFileMan, filename, fallbackErrorCode);
	}
	return false;
}

int16 ZmbTrait::snoidId() const {
	if (!isComplete())
		return SNOID_INCOMPLETE; // No trait, invalid id

	return (_hair - 1) * 125 + (_eyes - 1) * 25 + (_nose - 1) * 5 + (_feet - 1);
}

void ZmbTrait::recoverSerializedValues() {
	if (5 < _hair)
		_hair = TRAIT_NONE;
	if (5 < _eyes)
		_eyes = TRAIT_NONE;
	if (5 < _nose)
		_nose = TRAIT_NONE;
	if (5 < _feet)
		_feet = TRAIT_NONE;
}

void ZmbTrait::sync(Common::Serializer &s) {
	s.syncAsByte(_hair);
	s.syncAsByte(_eyes);
	s.syncAsByte(_nose);
	s.syncAsByte(_feet);

	if (s.isSaving())
		assert(hasValidValues());
}

void ZmbStateStoredEntry::sync(Common::Serializer &s, bool hasAlignedStoredEntries, Common::Platform platform) {
	// Traits and encoded names are raw byte fields; rectangle words and trailing alignment use the native layout.
	const bool isLE = platform == Common::kPlatformWindows;

	_traits.sync(s);
	switch (platform) {
	case Common::kPlatformMacintosh:
		// Native sRect stores left, top, right, bottom; the Windows state uses the reverse order.
		s.syncMultipleEndian(isLE, _rect.left);
		s.syncMultipleEndian(isLE, _rect.top);
		s.syncMultipleEndian(isLE, _rect.right);
		s.syncMultipleEndian(isLE, _rect.bottom);
		break;
	case Common::kPlatformWindows:
		s.syncMultipleEndian(isLE, _rect.bottom);
		s.syncMultipleEndian(isLE, _rect.right);
		s.syncMultipleEndian(isLE, _rect.top);
		s.syncMultipleEndian(isLE, _rect.left);
		break;
	default:
		error("ZmbStateStoredEntry::sync: unsupported platform %d", static_cast<int>(platform));
	}
	s.syncBytes(reinterpret_cast<byte *>(_name), ARRAYSIZE(_name));
	// TLC and EUv1.1 Macintosh align the next stored entry with two serialized padding bytes.
	if (hasAlignedStoredEntries)
		s.skip(2);
}

Common::U32String ZmbStateStoredEntry::getName(MohawkEngine_Zoombini *vm) const {
	const uint32 nameLength = getNameLength();
	if (ARRAYSIZE(_name) <= nameLength)
		return Common::U32String();
	return vm->_text->toU32String(_name, nameLength, ZoombiniText::kExeString);
}

void ZmbStateStoredEntry::setName(MohawkEngine_Zoombini *vm, const Common::U32String &name) {
	const Common::String encodedName = vm->_text->fromU32String(name, ZoombiniText::kExeString);
	memset(_name, 0, sizeof(_name));
	const uint32 nameLength = MIN<uint32>(encodedName.size(), ARRAYSIZE(_name) - 1);
	memcpy(_name, encodedName.c_str(), nameLength);
}

uint32 ZmbStateStoredEntry::getNameLength() const {
	for (uint32 length = 0; length < ARRAYSIZE(_name); length++) {
		if (_name[length] == 0)
			return length;
	}
	return ARRAYSIZE(_name);
}

bool ZmbStateStoredEntry::isSerializedStateValid() const {
	return _traits.hasValidValues() && getNameLength() < ARRAYSIZE(_name);
}

void ZmbStateStoredEntry::recoverSerializedState() {
	ZmbTrait traits = _traits;
	traits.recoverSerializedValues();
	_traits = traits;
	_name[ARRAYSIZE(_name) - 1] = 0;
}

bool ZmbStateStoredEntry::hasSerializedName() const {
	return _name[0] != 0;
}

bool ZmbStateStoredEntry::hasSupportedName(ZoombiniText &text) const {
	// Require an in-field NUL before passing the exact original bytes to the target release's name rules.
	const uint32 length = getNameLength();
	if (ARRAYSIZE(_name) <= length)
		return false;
	return text.isAllowedZoombiniName(Common::String(_name, length));
}

void Mohawk::ZmbStateStoredChunk::sync(Common::Serializer &s, bool hasAlignedStoredEntries, Common::Platform platform) {
	// Serialize all fixed-capacity slots, including unused ones, so subsequent chunks retain their native offsets.
	const bool isLE = platform == Common::kPlatformWindows;
	s.syncMultipleEndian(isLE, _leftmostColumnIdx);
	s.syncMultipleEndian(isLE, _storedCount);
	for (int i = 0; i < ARRAYSIZE(_entries); i++)
		_entries[i].sync(s, hasAlignedStoredEntries, platform);
}

int16 Mohawk::ZmbStateStoredChunk::getPopulatedEntryCount() const {
	int16 populatedCount = 0;
	for (int16 entryIdx = 0; entryIdx < getEntryCapacity(); entryIdx++) {
		if (_entries[entryIdx].getTraits().isComplete())
			populatedCount += 1;
	}
	return populatedCount;
}

bool Mohawk::ZmbStateStoredChunk::isSerializedStateValid() const {
	if (!(0 <= _leftmostColumnIdx && _leftmostColumnIdx <= 120) ||
		!(0 <= _storedCount && _storedCount <= getEntryCapacity()))
		return false;

	for (int16 i = 0; i < getEntryCapacity(); i++) {
		if (!_entries[i].isSerializedStateValid())
			return false;
	}
	return true;
}

void Mohawk::ZmbStateStoredChunk::recoverSerializedState() {
	_leftmostColumnIdx = CLIP<int16>(_leftmostColumnIdx, 0, 120);

	const bool storedCountValid = 0 <= _storedCount && _storedCount <= getEntryCapacity();
	int16 recoveredCount = 0;
	for (int16 i = 0; i < getEntryCapacity(); i++) {
		_entries[i].recoverSerializedState();
		if (_entries[i].getTraits().isComplete())
			recoveredCount += 1;
	}
	// A lower header is valid input because the original shelter drag restore
	// could repopulate a slot without restoring it. Consumers scan physical
	// slots, and shelter pages normalize the header before writing a new save.
	if (!storedCountValid || recoveredCount < _storedCount)
		_storedCount = recoveredCount;
}

void ZmbStateActiveEntry::sync(Common::Serializer &s, bool isTlcV20Layout, Common::Platform platform) {
	// Keep name bytes unchanged while translating coordinate words; Windows v1 uses 19 bytes, Macintosh and TLC use 20.
	const bool isLE = platform == Common::kPlatformWindows;
	_traits.sync(s);
	s.syncMultipleEndian(isLE, _posX);
	s.syncMultipleEndian(isLE, _posY);
	s.syncAsByte(_bIsOccupied);
	s.syncBytes(reinterpret_cast<byte *>(_name), ARRAYSIZE(_name));
	if (isTlcV20Layout || platform == Common::kPlatformMacintosh)
		s.skip(1);
}

bool ZmbStateActiveEntry::isSerializedStateValid() const {
	return _traits.hasValidValues() && _bIsOccupied <= 1 && getNameLength() < ARRAYSIZE(_name);
}

void ZmbStateActiveEntry::recoverSerializedState() {
	_traits.recoverSerializedValues();
	_bIsOccupied = _bIsOccupied != 0 ? 1 : 0;
	if (_bIsOccupied != 0 && !_traits.isComplete())
		_bIsOccupied = 0;
	_name[ARRAYSIZE(_name) - 1] = 0;
}

Common::U32String ZmbStateActiveEntry::getU32Name(MohawkEngine_Zoombini *vm) const {
	const uint32 nameLength = getNameLength();
	if (ARRAYSIZE(_name) <= nameLength)
		return Common::U32String();
	return vm->_text->toU32String(_name, nameLength, ZoombiniText::kExeString);
}

void ZmbStateActiveEntry::setU32Name(MohawkEngine_Zoombini *vm, const Common::U32String &name) {
	const Common::String encodedName = vm->_text->fromU32String(name, ZoombiniText::kExeString);
	memset(_name, 0, sizeof(_name));
	const uint32 nameLength = MIN<uint32>(encodedName.size(), ARRAYSIZE(_name) - 1);
	memcpy(_name, encodedName.c_str(), nameLength);
}

uint32 ZmbStateActiveEntry::getNameLength() const {
	for (uint32 length = 0; length < ARRAYSIZE(_name); length++) {
		if (_name[length] == 0)
			return length;
	}
	return ARRAYSIZE(_name);
}

bool ZmbStateActiveEntry::hasSerializedName() const {
	return _name[0] != 0;
}

bool ZmbStateActiveEntry::hasSupportedName(ZoombiniText &text) const {
	// Bound the name by its fixed field, then share the text service's codec and generator/pool validation.
	const uint32 length = getNameLength();
	if (ARRAYSIZE(_name) <= length)
		return false;
	return text.isAllowedZoombiniName(Common::String(_name, length));
}

void ZmbStateActivePack::sync(Common::Serializer &s, bool isTlcV20Layout, Common::Platform platform) {
	// The logical count controls gameplay, but the native file always contains the complete fixed entry array.
	const bool isLE = platform == Common::kPlatformWindows;
	s.syncMultipleEndian(isLE, _wPackZmbCount);
	s.syncMultipleEndian(isLE, _bSkipOccupiedEntries);
	s.syncMultipleEndian(isLE, _bSkipUnoccupiedEntries);
	for (int i = 0; i < ARRAYSIZE(_entries); i++)
		_entries[i].sync(s, isTlcV20Layout, platform);
}

bool ZmbStateActivePack::isSerializedStateValid() const {
	if (!(0 <= _wPackZmbCount && _wPackZmbCount <= getEntryCapacity()) ||
		!(0 <= _bSkipOccupiedEntries && _bSkipOccupiedEntries <= 1) ||
		!(0 <= _bSkipUnoccupiedEntries && _bSkipUnoccupiedEntries <= 1))
		return false;

	for (int16 i = 0; i < getEntryCapacity(); i++) {
		if (!_entries[i].isSerializedStateValid())
			return false;
	}
	for (int16 i = 0; i < _wPackZmbCount; i++) {
		if (!_entries[i].getTraits().isComplete())
			return false;
	}
	return true;
}

void ZmbStateActivePack::recoverSerializedState() {
	const bool packCountValid = 0 <= _wPackZmbCount && _wPackZmbCount <= getEntryCapacity();
	_bSkipOccupiedEntries = _bSkipOccupiedEntries != 0 ? 1 : 0;
	_bSkipUnoccupiedEntries = _bSkipUnoccupiedEntries != 0 ? 1 : 0;
	for (int16 i = 0; i < getEntryCapacity(); i++)
		_entries[i].recoverSerializedState();

	bool usedEntriesComplete = packCountValid;
	if (packCountValid) {
		for (int16 i = 0; i < _wPackZmbCount; i++) {
			if (!_entries[i].getTraits().isComplete()) {
				usedEntriesComplete = false;
				break;
			}
		}
	}
	if (usedEntriesComplete)
		return;

	int16 entryLimit = _wPackZmbCount;
	if (!packCountValid) {
		entryLimit = 0;
		for (int16 i = 0; i < getEntryCapacity(); i++) {
			if (_entries[i].getIsOccupied() || _entries[i].getTraits().isComplete())
				entryLimit = i + 1;
		}
	}

	ZmbStateActivePack recoveredPack;
	recoveredPack.setSkipOccupiedEntries(getSkipOccupiedEntries());
	recoveredPack.setSkipUnoccupiedEntries(getSkipUnoccupiedEntries());
	for (int16 i = 0; i < entryLimit; i++) {
		if (_entries[i].getTraits().isComplete())
			recoveredPack.appendEntry(_entries[i]);
	}
	*this = recoveredPack;
}

bool ZmbRosterFile::appendNewSaveEntry(ZmbRosterEntry entry) {
	if (!isSerializedStateValid() || getEntryCapacity() <= _saveEntryCount || 9999 < _nextSaveFileNameCounter ||
		ARRAYSIZE(entry._saveName) <= entry.getSaveNameLength())
		return false;

	const Common::String fileName = Common::String::format("ZOOM%04u", static_cast<uint32>(_nextSaveFileNameCounter));
	for (int i = 0; i < _saveEntryCount; i++) {
		const Common::String saveFileNumber = _entries[i].getSaveFileNumStr();
		if (saveFileNumber.empty())
			return false;
		const Common::String existingFileName = Common::String::format("ZOOM%s", saveFileNumber.c_str());
		if (existingFileName == fileName)
			return false;
	}

	const uint32 fileNameLength = MIN<uint32>(fileName.size(), ARRAYSIZE(entry._fileName) - 1);
	memset(entry._fileName, 0, ARRAYSIZE(entry._fileName));
	memcpy(entry._fileName, fileName.c_str(), fileNameLength);

	_entries[_saveEntryCount] = entry;
	_saveEntryCount += 1;
	_nextSaveFileNameCounter += 1;
	return true;
}

bool ZmbRosterFile::sync(Common::Serializer &r, Common::Platform platform) {
	bool magicMatches = true;
	if (r.isLoading()) {
		// Probe as big-endian: Macintosh matches directly, while Windows requires swapping its little-endian signature.
		// Preserve a mismatch result but continue decoding with the Windows fallback so recovery can inspect the fields.
		uint16 rawMagic = 0;
		r.syncAsUint16BE(rawMagic);
		if (rawMagic == ZmbStateFile::kMacintoshMagic) {
			platform = Common::kPlatformMacintosh;
		} else {
			platform = Common::kPlatformWindows;
			magicMatches = SWAP_BYTES_16(rawMagic) == ZmbStateFile::kWindowsMagic;
		}
	} else {
		// Roster signatures use native byte order, unlike state-file signatures, which are always big-endian.
		switch (platform) {
		case Common::kPlatformMacintosh: {
			uint16 magic = ZmbStateFile::kMacintoshMagic;
			r.syncAsUint16BE(magic);
			break;
		}
		case Common::kPlatformWindows: {
			uint16 magic = ZmbStateFile::kWindowsMagic;
			r.syncAsUint16LE(magic);
			break;
		}
		default:
			error("ZmbRosterFile::sync: unsupported platform %d", static_cast<int>(platform));
		}
	}
	const bool isLE = platform == Common::kPlatformWindows;
	r.syncMultipleEndian(isLE, _nextSaveFileNameCounter);
	r.syncMultipleEndian(isLE, _saveEntryCount);
	// Keep the full roster image, including unused slots, independent of the possibly damaged entry count.
	for (int32 i = 0; i < ARRAYSIZE(_entries); i++) {
		_entries[i].sync(r);
	}
	return magicMatches && !r.err();
}

bool ZmbRosterFile::isSerializedStateValid() const {
	if (!hasValidEntryCount() || !hasValidNextSaveFileNameCounter())
		return false;

	for (int16 i = 0; i < getEntryCount(); i++) {
		if (!_entries[i].isSerializedStateValid())
			return false;
	}
	return true;
}

bool ZmbRosterFile::hasValidEntryCount() const {
	return _saveEntryCount <= getEntryCapacityForFileSize(ZoombiniGameState::kZmbRosterFileSize);
}

uint16 ZmbRosterFile::getEntryCount() const {
	return MIN<uint16>(_saveEntryCount, getEntryCapacityForFileSize(ZoombiniGameState::kZmbRosterFileSize));
}

void ZmbRosterEntry::sync(Common::Serializer &r) {
	r.syncBytes(_saveName, ARRAYSIZE(_saveName));
	r.syncBytes(_fileName, ARRAYSIZE(_fileName));
}

Common::U32String ZmbRosterEntry::getSaveName(MohawkEngine_Zoombini *vm) const {
	const uint16 saveNameLength = getSaveNameLength();
	if (ARRAYSIZE(_saveName) <= saveNameLength)
		return Common::U32String();
	return vm->_text->toU32String(_saveName, saveNameLength, ZoombiniText::kExeString);
}

Common::U32String ZmbRosterEntry::getSaveName(Common::CodePage codePage) const {
	// Launcher save management has no active text service; decode only the bounded field using its selected release codec.
	const uint16 saveNameLength = getSaveNameLength();
	if (ARRAYSIZE(_saveName) <= saveNameLength)
		return Common::U32String();
	const Common::String encodedName(reinterpret_cast<const char *>(_saveName), saveNameLength);
	return Common::U32String(encodedName, codePage);
}

uint16 ZmbRosterEntry::getSaveNameLength() const {
	for (uint16 length = 0; length < ARRAYSIZE(_saveName); length++) {
		if (_saveName[length] == 0)
			return length;
	}
	return static_cast<uint16>(ARRAYSIZE(_saveName));
}

uint16 ZmbRosterEntry::getFileNameLength() const {
	for (uint16 length = 0; length < ARRAYSIZE(_fileName); length++) {
		if (_fileName[length] == 0)
			return length;
	}
	return static_cast<uint16>(ARRAYSIZE(_fileName));
}

Common::String ZmbRosterEntry::getSaveFileStem() const {
	// Find the terminator inside the fixed field before constructing a length-bearing string from untrusted save bytes.
	const uint16 fileNameLength = getFileNameLength();
	if (fileNameLength != ARRAYSIZE(_fileName) - 1)
		return Common::String();

	const Common::String fileStem(reinterpret_cast<const char *>(_fileName), fileNameLength);
	if (fileStem.size() != 8 || fileStem.substr(0, 4) != "ZOOM")
		return Common::String();

	for (uint i = 4; i < fileStem.size(); i++) {
		if (fileStem[i] < '0' || '9' < fileStem[i])
			return Common::String();
	}

	return fileStem;
}

Common::String ZmbRosterEntry::getSaveFileNumStr() const {
	const Common::String fileStem = getSaveFileStem();
	return fileStem.empty() ? Common::String() : fileStem.substr(4, 4);
}

bool ZmbRosterEntry::isSerializedStateValid() const {
	return getSaveNameLength() < ARRAYSIZE(_saveName) && !getSaveFileStem().empty();
}

bool ZmbRosterEntry::isSaveNameEncodingValid(const Common::U32String &uSaveName, Common::CodePage codePage) {
	Common::String encodedSaveName;
	if (uSaveName.encode(encodedSaveName, codePage, '?') != Common::kStringEncodingResultSucceeded)
		return false;

	const Common::U32String roundTrip(encodedSaveName, codePage);
	return roundTrip.equals(uSaveName);
}

bool ZmbRosterEntry::encodeSaveName(const Common::U32String &uSaveName, Common::CodePage codePage, Common::String &encodedSaveName) {
	if (!isSaveNameEncodingValid(uSaveName, codePage))
		return false;

	if (uSaveName.encode(encodedSaveName, codePage, '?') != Common::kStringEncodingResultSucceeded)
		return false;

	return encodedSaveName.size() < ARRAYSIZE(_saveName);
}

bool ZmbRosterEntry::checkSaveNameSize(MohawkEngine_Zoombini *vm, const Common::U32String &uSaveName) {
	Common::String encodedSaveName;
	return encodeSaveName(uSaveName, vm->_text->getExeCodePage(), encodedSaveName);
}

ZoombiniPageType ZmbStateFile::getCurrentPageType() const {
	switch (_currentPage) {
	case ZmbDestPageKind::kMap_01:
		return ZoombiniPageType::kRodMap;
	case ZmbDestPageKind::kIsle_03:
		return ZoombiniPageType::kPicker;
	case ZmbDestPageKind::kBC1_04:
		return ZoombiniPageType::kBasecamp1;
	case ZmbDestPageKind::kBC2_05:
		return ZoombiniPageType::kBasecamp2;
	case ZmbDestPageKind::kTown_06:
		return ZoombiniPageType::kTown;
	case ZmbDestPageKind::kBridge_07:
		return ZoombiniPageType::kBridge;
	case ZmbDestPageKind::kTunnels_08:
		return ZoombiniPageType::kTunnels;
	case ZmbDestPageKind::kPizza_09:
		return ZoombiniPageType::kPizza;
	case ZmbDestPageKind::kFerry_10:
		return ZoombiniPageType::kFerry;
	case ZmbDestPageKind::kLilly_11:
		return ZoombiniPageType::kLilly;
	case ZmbDestPageKind::kSlides_12:
		return ZoombiniPageType::kSlides;
	case ZmbDestPageKind::kFleens_13:
		return ZoombiniPageType::kFleens;
	case ZmbDestPageKind::kHotel_14:
		return ZoombiniPageType::kHotel;
	case ZmbDestPageKind::kNet_15:
		return ZoombiniPageType::kNet;
	case ZmbDestPageKind::kCaves_16:
		return ZoombiniPageType::kCaves;
	case ZmbDestPageKind::kSmoke_17:
		return ZoombiniPageType::kSmoke;
	case ZmbDestPageKind::kMaze_18:
		return ZoombiniPageType::kMaze;
	default:
		error("state: invalid currentPage value: %d", static_cast<int16>(_currentPage));
		return ZoombiniPageType::kNone;
	}
}

void ZmbStateFile::setCurrentPageType(ZoombiniPageType pageType) {
	ZmbDestPageKind lastPage = _currentPage;

	switch (pageType) {
	case ZoombiniPageType::kRodMap:
		_currentPage = ZmbDestPageKind::kMap_01;
		break;
	case ZoombiniPageType::kPicker:
		_currentPage = ZmbDestPageKind::kIsle_03;
		break;
	case ZoombiniPageType::kBasecamp1:
		_currentPage = ZmbDestPageKind::kBC1_04;
		break;
	case ZoombiniPageType::kBasecamp2:
		_currentPage = ZmbDestPageKind::kBC2_05;
		break;
	case ZoombiniPageType::kTown:
		_currentPage = ZmbDestPageKind::kTown_06;
		break;
	case ZoombiniPageType::kBridge:
		_currentPage = ZmbDestPageKind::kBridge_07;
		break;
	case ZoombiniPageType::kTunnels:
		_currentPage = ZmbDestPageKind::kTunnels_08;
		break;
	case ZoombiniPageType::kPizza:
		_currentPage = ZmbDestPageKind::kPizza_09;
		break;
	case ZoombiniPageType::kFerry:
		_currentPage = ZmbDestPageKind::kFerry_10;
		break;
	case ZoombiniPageType::kLilly:
		_currentPage = ZmbDestPageKind::kLilly_11;
		break;
	case ZoombiniPageType::kSlides:
		_currentPage = ZmbDestPageKind::kSlides_12;
		break;
	case ZoombiniPageType::kFleens:
		_currentPage = ZmbDestPageKind::kFleens_13;
		break;
	case ZoombiniPageType::kHotel:
		_currentPage = ZmbDestPageKind::kHotel_14;
		break;
	case ZoombiniPageType::kNet:
		_currentPage = ZmbDestPageKind::kNet_15;
		break;
	case ZoombiniPageType::kCaves:
		_currentPage = ZmbDestPageKind::kCaves_16;
		break;
	case ZoombiniPageType::kSmoke:
		_currentPage = ZmbDestPageKind::kSmoke_17;
		break;
	case ZoombiniPageType::kMaze:
		_currentPage = ZmbDestPageKind::kMaze_18;
		break;
	case ZoombiniPageType::kEasterEggSA:
	case ZoombiniPageType::kEasterEggSB:
		// These map minigames have no resume location in the save format.
		// Preserve the current page so loading can resume there.
		return;
	default:
		error("state: invalid pageType value: %d", static_cast<int32>(pageType));
		break;
	}

	if (lastPage != _currentPage)
		_v2PreviousPage = lastPage;
	_isDirty |= (lastPage != _currentPage);
}

void ZmbStateFile::setRouteCompletionFlag(ZmbRouteId routeId, int16 routeLevel) {
	if (ZmbRouteId::kMontDespair < routeId)
		return;

	const byte bitmask = static_cast<byte>(1 << (routeLevel & 3));
	switch (routeId) {
	case ZmbRouteId::kBigBadHungry:
		_levelFlagRouteBigBadHungry |= bitmask;
		break;
	case ZmbRouteId::kWhosBayou:
		_levelFlagLoWhosBayouHiDeepDarkForest |= bitmask;
		break;
	case ZmbRouteId::kDeepDarkForest:
		_levelFlagLoWhosBayouHiDeepDarkForest |= static_cast<byte>(bitmask << 4);
		break;
	case ZmbRouteId::kMontDespair:
		_levelFlagRouteMontDespair |= bitmask;
		break;
	default:
		break;
	}
}

void ZmbStateFile::markDebugXferProgress(const ZmbXferRouteInfo &routeInfo) {
	const uint16 routeIdx = static_cast<uint16>(routeInfo.routeId);
	if (static_cast<uint16>(ZmbRouteId::kMontDespair) < routeIdx)
		return;

	if (routeInfo.routeId != ZmbRouteId::kBigBadHungry)
		setRouteCompletionFlag(ZmbRouteId::kBigBadHungry, _routeLevels[0]);

	// Either incoming branch discovers BC2. Preserve existing discoveries.
	if (routeInfo.routeId == ZmbRouteId::kMontDespair && _levelFlagLoWhosBayouHiDeepDarkForest == 0) {
		ZmbRouteId incomingRoute = ZmbRouteId::kWhosBayou;
		if ((ZmbDestPageKind::kFleens_13 <= _currentPage && _currentPage <= ZmbDestPageKind::kNet_15) || (_routeLevels[1] == 0 && 0 < _routeLevels[2]))
			incomingRoute = ZmbRouteId::kDeepDarkForest;
		setRouteCompletionFlag(incomingRoute, _routeLevels[static_cast<uint16>(incomingRoute)]);
	}

	if (routeInfo.entersContainer())
		setRouteCompletionFlag(routeInfo.routeId, _routeLevels[routeIdx]);

	if (routeInfo.srcPuzzlePage != ZmbDestPageKind::kUnk_00) {
		// A simulated perfect run completes every preceding puzzle on this route.
		const byte levelBitmask = static_cast<byte>(1 << (_routeLevels[routeIdx] & 3));
		const int16 firstPage = static_cast<int16>(ZmbDestPageKind::kBridge_07) + routeIdx * 3;
		for (int16 pageIdx = firstPage; pageIdx <= static_cast<int16>(routeInfo.srcPuzzlePage); pageIdx++)
			_pageLevelFlags[pageIdx - 4] |= static_cast<byte>(levelBitmask | (levelBitmask << 4));
	}
}

bool ZmbStateFile::sync(Common::Serializer &s, ZmbSaveFormat format) {
	if (s.isSaving() && (format == ZmbSaveFormat::kInvalid || getWriteSaveFormat(format) != format))
		return false;
	// Resolve the layout from one format so its platform, field set and alignment stay consistent.
	const Common::Platform platform = getSavePlatform(format);
	const bool isTlcV20Layout = isTlcSaveFormat(format);
	const bool hasCompletionTail = hasCompletionCounters(format);
	const bool isMacV11EULayout = usesMacV11EUAlignment(format);
	// The native signature belongs to the file header, not the in-memory game state.
	// Keep decoding after a mismatch so recovery can inspect the body, and report it to the caller.
	uint16 expectedMagic = 0;
	switch (platform) {
	case Common::kPlatformMacintosh:
		expectedMagic = kMacintoshMagic;
		break;
	case Common::kPlatformWindows:
		expectedMagic = kWindowsMagic;
		break;
	default:
		error("ZmbStateFile::sync: unsupported platform %d", static_cast<int>(platform));
	}
	const bool isLE = platform == Common::kPlatformWindows;
	uint16 magic = expectedMagic;
	// These two header words are big-endian even on Windows; later words follow the platform selected above.
	s.syncAsUint16BE(magic);
	s.syncAsUint16BE(_autoStickyDelay);

	// 0x0004: Flags
	s.syncAsByte(_flagSfxEnable);
	s.syncAsByte(_flagBgmEnable);
	s.syncAsByte(_flagStickyMouseEnable);
	s.syncAsByte(_flagHideCursorDuringDrag);
	s.syncAsByte(_flagDebug);
	s.syncAsByte(_flagAutoStickyMouse);
	if (isTlcV20Layout) {
		// TLC adds the eight-byte Fleens transform tables at 0x000E-0x0015.
		// The v1 header has six corresponding bytes, so later scalar fields move by two bytes.
		s.syncAsByte(_tlcTouchSenseEnable);
		s.syncAsByte(_tlcHelpAudioEnable);
		s.syncMultipleEndian(isLE, _v2TransitionsDisable);
		for (int32 i = 0; i < ARRAYSIZE(_v2FleensTraitValRotations); i++)
			s.syncAsByte(_v2FleensTraitValRotations[i]);
		for (int32 i = 0; i < ARRAYSIZE(_v2FleensTraitDestSlots); i++)
			s.syncAsByte(_v2FleensTraitDestSlots[i]);
	} else {
		s.syncMultipleEndian(isLE, _v1TransitionsDisable);
		for (int32 i = 0; i < ARRAYSIZE(_v1FleensTraitValRotations); i++)
			s.syncAsByte(_v1FleensTraitValRotations[i]);
		for (int32 i = 0; i < ARRAYSIZE(_v1FleensTraitDestSlots); i++)
			s.syncAsByte(_v1FleensTraitDestSlots[i]);
	}
	for (int32 i = 0; i < ARRAYSIZE(_bcOneMushroomColors); i++)
		s.syncMultipleEndian(isLE, _bcOneMushroomColors[i]);
	s.syncMultipleEndian(isLE, _townScrollCol);
	s.syncMultipleEndian(isLE, _lessActionFlag);
	s.syncMultipleEndian(isLE, _fleensHighScore);
	s.syncMultipleEndian(isLE, _mudballHighScore);
	s.syncMultipleEndian(isLE, _pickerWaveBoatAnimationState);

	// v1.x 0x0028 / TLC 0x002A: Page Flags
	_pageFlagIsle.sync(s, platform);
	_pageFlagBridge.sync(s, platform);
	_pageFlagTunnels.sync(s, platform);
	_pageFlagPizza.sync(s, platform);
	_pageFlagBasecamp1.sync(s, platform);
	_pageFlagFerry.sync(s, platform);
	_pageFlagLilly.sync(s, platform);
	_pageFlagSlides.sync(s, platform);
	_pageFlagFleens.sync(s, platform);
	_pageFlagHotel.sync(s, platform);
	_pageFlagNet.sync(s, platform);
	_pageFlagBasecamp2.sync(s, platform);
	_pageFlagCaves.sync(s, platform);
	_pageFlagSmoke.sync(s, platform);
	_pageFlagMaze.sync(s, platform);
	_pageFlagTown.sync(s, platform);

	// v1.x 0x0048 / TLC 0x004A: Generated and Stored Zoombini Count
	s.syncMultipleEndian(isLE, _zmbGeneratedCount);
	s.syncMultipleEndian(isLE, _zmbStoredBC1Count);
	s.syncMultipleEndian(isLE, _zmbStoredBC2Count);
	s.syncMultipleEndian(isLE, _zmbStoredTownCount);

	// v1.x 0x0050 / TLC 0x0052: Level Flags
	s.syncAsByte(_levelFlagRouteBigBadHungry);
	s.syncAsByte(_levelFlagRouteMontDespair);
	s.syncAsByte(_levelFlagLoWhosBayouHiDeepDarkForest);
	s.syncBytes(_pageLevelFlags, ARRAYSIZE(_pageLevelFlags));

	// v1.x 0x0062 / TLC 0x0064: Memorial Stone Records
	for (int32 i = 0; i < ARRAYSIZE(_memorialYears); i++)
		s.syncMultipleEndian(isLE, _memorialYears[i]);
	for (int32 i = 0; i < ARRAYSIZE(_memorialMonths); i++)
		s.syncAsByte(_memorialMonths[i]);
	for (int32 i = 0; i < ARRAYSIZE(_memorialDays); i++)
		s.syncAsByte(_memorialDays[i]);
	for (int32 i = 0; i < ARRAYSIZE(_memorialRoutes); i++)
		s.syncAsByte(_memorialRoutes[i]);
	for (int32 i = 0; i < ARRAYSIZE(_memorialLevels); i++)
		s.syncAsByte(_memorialLevels[i]);

	// v1.x 0x00C2 / TLC 0x00C4: Route Levels
	for (int32 i = 0; i < ARRAYSIZE(_routeLevels); i++) {
		s.syncMultipleEndian(isLE, _routeLevels[i]);
	}
	if (!isTlcV20Layout)
		s.syncMultipleEndian(isLE, _currentRoute);
	int16 currentPage = static_cast<int16>(_currentPage);
	if (isTlcV20Layout) {
		// TLC moved the current page from 0x00CC to 0x00CE.
		// It stores the previous page at 0x00CC.
		// Keep @ref ZmbStateFile::_currentPage independent of the source layout.
		int16 tlcPreviousPage = static_cast<int16>(_v2PreviousPage);
		s.syncMultipleEndian(isLE, tlcPreviousPage);
		s.syncMultipleEndian(isLE, currentPage);

		if (s.isLoading()) {
			_v2PreviousPage = static_cast<ZmbDestPageKind>(tlcPreviousPage);
			_currentPage = static_cast<ZmbDestPageKind>(currentPage);
			_currentRoute = static_cast<int16>(_v2PreviousPage);
		}
	} else {
		s.syncMultipleEndian(isLE, currentPage);
		if (s.isLoading())
			_currentPage = static_cast<ZmbDestPageKind>(currentPage);
	}

	// EUv1.1 Mac aligns its first stored chunk to 0x00D0 while retaining the v1.0 header fields.
	if (isMacV11EULayout)
		s.skip(2);

	// v1.x 0x00CE / TLC 0x00D0: Stored Zoombinis on Basecamp 1
	_storedChunkBC1.sync(s, isTlcV20Layout || isMacV11EULayout, platform);

	// v1.x 0x3688 / TLC 0x3B6C: Stored Zoombinis on Basecamp 2
	_storedChunkBC2.sync(s, isTlcV20Layout || isMacV11EULayout, platform);

	// v1.x 0x6C42 / TLC 0x7608: Stored Zoombinis on Town
	_storedChunkTown.sync(s, isTlcV20Layout || isMacV11EULayout, platform);

	// v1.x 0xA1FC / TLC 0xB0A4: Active Zoombini Packs
	_zmbPackIsle.sync(s, isTlcV20Layout, platform);
	_zmbPackBC1.sync(s, isTlcV20Layout, platform);
	_zmbPackBC2.sync(s, isTlcV20Layout, platform);
	_zmbPackActive.sync(s, isTlcV20Layout, platform);

	// v1.x 0xAB94 / TLC 0xBABC: Zoombini Twin Status
	s.syncBytes(_twinGenStatus, ARRAYSIZE(_twinGenStatus));
	// Alignment belongs to the file layout, not game state; consume or emit it without retaining padding members.
	if (isMacV11EULayout)
		s.skip(3);
	else if (isTlcV20Layout || platform == Common::kPlatformMacintosh)
		s.skip(1);

	if (hasCompletionTail) {
		// Short/older layouts omit the entire tail; their missing values are initialized during variant conversion.
		// v1.x 0xAE05 / TLC 0xBD2E: Per-route perfect completion counters.
		for (int32 i = 0; i < ARRAYSIZE(_routePerfectCounters); i++) {
			s.syncMultipleEndian(isLE, _routePerfectCounters[i]);
		}
		s.syncMultipleEndian(isLE, _townDevelopLevel);
	}

	// v1.x 0xAE0F / TLC 0xBD38: EOF
	return magic == expectedMagic && !s.err();
}

ZmbSfxGroupFlags ZoombiniGameState::getSfxGroupFlagsFromPageFlag(ZmbStateFile::PageFlag &pageFlag) {
	return getSfxGroupFlagsFromPageFlag(pageFlag, getCurrentState().getCurrentPageType());
}

ZmbSfxGroupFlags ZoombiniGameState::getSfxGroupFlagsFromPageFlag(ZmbStateFile::PageFlag &pageFlag, ZoombiniPageType pageType) {
	// Practice mode has its own SFX selector and does not update the page flag.
	if (0 < _practiceLevel)
		return ZmbSfxGroupFlags::kPractice_05;

	// Increment the saturating visit count in the low 12 bits.
	pageFlag.incVisitCount();

	const int16 routeLevel = readPageRouteLevel(pageType);
	// Group 1 represents Puzzle Level 1.
	if (routeLevel == 0)
		return ZmbSfxGroupFlags::kEasy_01;

	// Group 2 represents Puzzle Levels 2-4. Its first two selectors are emitted
	// while the internal route level is 1; later visits use random selection.
	if (routeLevel == 1) {
		if (pageFlag.hasFirstHardGroupTrigger()) {
			if (!pageFlag.hasSecondHardGroupTrigger()) {
				pageFlag.setSecondHardGroupTrigger();
				return ZmbSfxGroupFlags::kHardSecondTrigger_12;
			}
		} else {
			pageFlag.setFirstHardGroupTrigger();
			return ZmbSfxGroupFlags::kHardFirstTrigger_02;
		}
	}

	// Later Group 2 visits use random selection.
	return ZmbSfxGroupFlags::kRandom_00;
}

ZmbStateFile::PageFlag &ZmbStateFile::getPageFlagFromPageType(ZoombiniPageType pageType) {
	switch (pageType) {
	case ZoombiniPageType::kPicker:
		return _pageFlagIsle;
	case ZoombiniPageType::kBridge:
		return _pageFlagBridge;
	case ZoombiniPageType::kCaves:
		return _pageFlagCaves;
	case ZoombiniPageType::kPizza:
		return _pageFlagPizza;
	case ZoombiniPageType::kBasecamp1:
		return _pageFlagBasecamp1;
	case ZoombiniPageType::kFerry:
		return _pageFlagFerry;
	case ZoombiniPageType::kLilly:
		return _pageFlagLilly;
	case ZoombiniPageType::kSlides:
		return _pageFlagSlides;
	case ZoombiniPageType::kFleens:
		return _pageFlagFleens;
	case ZoombiniPageType::kHotel:
		return _pageFlagHotel;
	case ZoombiniPageType::kNet:
		return _pageFlagNet;
	case ZoombiniPageType::kBasecamp2:
		return _pageFlagBasecamp2;
	case ZoombiniPageType::kTunnels:
		return _pageFlagTunnels;
	case ZoombiniPageType::kSmoke:
		return _pageFlagSmoke;
	case ZoombiniPageType::kMaze:
		return _pageFlagMaze;
	case ZoombiniPageType::kTown:
		return _pageFlagTown;
	default:
		error("state: invalid pageType: %u", static_cast<uint32>(pageType));
		return _pageFlagIsle; // Avoid compiler warning
	}
}

ZmbSfxGroupFlags ZoombiniGameState::getSfxGroupFlagsFromPageType(ZoombiniPageType pageType) {
	ZmbStateFile::PageFlag &pageFlag = getCurrentState().getPageFlagFromPageType(pageType);
	return getSfxGroupFlagsFromPageFlag(pageFlag, pageType);
}

int16 ZoombiniGameState::readActivePageRouteLevel() {
	return readPageRouteLevel(getCurrentState().getCurrentPageType());
}

int16 ZoombiniGameState::readPageRouteLevel(ZoombiniPageType pageType) {
	if (1 <= _practiceLevel && _practiceLevel <= 4) {
		return _practiceLevel - 1;
	}

	const ZmbStateFile &state = getCurrentState();

	// Puzzle pages 7-18 map in groups of three to @ref ZmbStateFile::_routeLevels.
	// Pages 7-9 use route 0, 10-12 route 1, 13-15 route 2, and 16-18 route 3.
	if (ZoombiniPageType::kBridge <= pageType && pageType <= ZoombiniPageType::kMaze) {
		const uint16 routeIdx =
			(static_cast<uint16>(pageType) - static_cast<uint16>(ZoombiniPageType::kBridge)) / 3;
		return state._routeLevels[routeIdx];
	}

	// Container/storage pages
	switch (pageType) {
	case ZoombiniPageType::kPicker:
	case ZoombiniPageType::kBasecamp1: // BIG BAD AND HUNGRY
		return state._routeLevels[0];
	case ZoombiniPageType::kBasecamp2: // WHO'S BAYOU or DEEP DARK FOREST
		return MAX(state._routeLevels[1], state._routeLevels[2]);
	case ZoombiniPageType::kTown: // MOUNTAIN OF DESPAIR
		return state._routeLevels[3];
	default:
		break;
	}
	return 0;
}

int16 ZoombiniGameState::readActivePageRouteId() {
	const ZmbDestPageKind currentPage = getCurrentState()._currentPage;
	if (currentPage < ZmbDestPageKind::kBridge_07 || ZmbDestPageKind::kMaze_18 < currentPage)
		return -1;
	return (static_cast<int16>(currentPage) - static_cast<int16>(ZmbDestPageKind::kBridge_07)) / 3;
}

int16 ZoombiniGameState::readRouteLevel(ZmbRouteId routeId) {
	const ZmbStateFile &state = getCurrentState();
	switch (routeId) {
	case ZmbRouteId::kBigBadHungry:
		return state._routeLevels[0];
	case ZmbRouteId::kWhosBayou:
		return state._routeLevels[1];
	case ZmbRouteId::kDeepDarkForest:
		return state._routeLevels[2];
	case ZmbRouteId::kMontDespair:
		return state._routeLevels[3];
	default:
		error("state: invalid route level for routeId(%hd)", static_cast<int16>(routeId));
		break;
	}
	return 0;
}

bool ZoombiniGameState::isValidMemorialDate(uint16 year, byte month, byte day) {
	if (year < 1 || 9999 < year || month < 1 || 12 < month || day < 1 || 31 < day)
		return false;

	static constexpr byte daysInMonth[12] = {
		31,
		28,
		31,
		30,
		31,
		30,
		31,
		31,
		30,
		31,
		30,
		31,
	};
	byte maxDay = daysInMonth[month - 1];
	const bool leapYear = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
	if (month == 2 && leapYear)
		maxDay = 29;

	return day <= maxDay;
}

int16 ZoombiniGameState::findFirstClearMemorialSlot(ZmbRouteId routeId, int16 puzzleLevel) const {
	if (ZmbRouteId::kMontDespair < routeId || puzzleLevel < 1 || 4 < puzzleLevel)
		return -1;

	// Serialized route keys are one-based; the route/level pair identifies a record independently of its physical slot.
	const ZmbStateFile &state = getCurrentState();
	const byte memorialRoute = static_cast<byte>(static_cast<uint16>(routeId) + 1);
	const byte memorialLevel = static_cast<byte>(puzzleLevel);
	for (uint16 slotIdx = 0; slotIdx < ARRAYSIZE(state._memorialRoutes); slotIdx += 1) {
		if (state._memorialRoutes[slotIdx] == memorialRoute &&
			state._memorialLevels[slotIdx] == memorialLevel)
			return static_cast<int16>(slotIdx);
	}

	return -1;
}

bool ZoombiniGameState::addFirstClearMemorial(ZmbRouteId routeId, int16 puzzleLevel, uint16 year, byte month, byte day) {
	if (ZmbRouteId::kMontDespair < routeId || puzzleLevel < 1 || 4 < puzzleLevel ||
		!isValidMemorialDate(year, month, day))
		return false;

	// A first-clear date is stable: reject an existing key before looking for the first free route-zero slot.
	if (0 <= findFirstClearMemorialSlot(routeId, puzzleLevel))
		return false;

	const byte memorialRoute = static_cast<byte>(static_cast<uint16>(routeId) + 1);
	const byte memorialLevel = static_cast<byte>(puzzleLevel);
	ZmbStateFile &state = getCurrentState();

	for (uint16 slotIdx = 0; slotIdx < ARRAYSIZE(state._memorialRoutes); slotIdx += 1) {
		if (state._memorialRoutes[slotIdx] != 0)
			continue;

		state._memorialYears[slotIdx] = year;
		state._memorialMonths[slotIdx] = month;
		state._memorialDays[slotIdx] = day;
		state._memorialRoutes[slotIdx] = memorialRoute;
		state._memorialLevels[slotIdx] = memorialLevel;
		return true;
	}

	return false;
}

void ZoombiniGameState::clearFirstClearMemorial(uint16 slotIdx) {
	ZmbStateFile &state = getCurrentState();
	if (ARRAYSIZE(state._memorialRoutes) <= slotIdx)
		return;

	state._memorialYears[slotIdx] = 0;
	state._memorialMonths[slotIdx] = 0;
	state._memorialDays[slotIdx] = 0;
	state._memorialRoutes[slotIdx] = 0;
	state._memorialLevels[slotIdx] = 0;
}

bool ZoombiniGameState::recordFirstClearMemorial(ZmbRouteId routeId, int16 puzzleLevel) {
	// Capture the host calendar once and translate its year/month bases into the native saved-date fields.
	TimeDate date;
	g_system->getTimeAndDate(date);
	return addFirstClearMemorial(routeId, puzzleLevel, static_cast<uint16>(date.tm_year + 1900), static_cast<byte>(date.tm_mon + 1), static_cast<byte>(date.tm_mday));
}

bool ZoombiniGameState::readMemorialActive(ZmbRouteId routeId, int16 puzzleLevel) const {
	// Presence is encoded by a route/level record, rather than by a separate active flag.
	return 0 <= findFirstClearMemorialSlot(routeId, puzzleLevel);
}

bool ZoombiniGameState::readMemorialDate(ZmbRouteId routeId, int16 puzzleLevel, uint16 &year, byte &month, byte &day) const {
	// Clear all outputs before lookup so a missing record cannot leave a caller's previous date visible.
	year = 0;
	month = 0;
	day = 0;

	const int16 slotIdx = findFirstClearMemorialSlot(routeId, puzzleLevel);
	if (slotIdx < 0)
		return false;

	const ZmbStateFile &state = getCurrentState();
	year = state._memorialYears[slotIdx];
	month = state._memorialMonths[slotIdx];
	day = state._memorialDays[slotIdx];
	return true;
}

bool ZoombiniGameState::setMemorialActive(ZmbRouteId routeId, int16 puzzleLevel, bool active) {
	if (ZmbRouteId::kMontDespair < routeId || puzzleLevel < 1 || 4 < puzzleLevel)
		return false;

	const int16 slotIdx = findFirstClearMemorialSlot(routeId, puzzleLevel);
	// Repeated activation preserves the first-clear date; only a newly created record receives today's date.
	if (active) {
		if (0 <= slotIdx)
			return true;

		return recordFirstClearMemorial(routeId, puzzleLevel);
	}

	if (slotIdx < 0)
		return true;

	// Deactivation clears the complete parallel-array record so its slot can be reused.
	clearFirstClearMemorial(static_cast<uint16>(slotIdx));
	return true;
}

bool ZoombiniGameState::setMemorialDate(ZmbRouteId routeId, int16 puzzleLevel, uint16 year, byte month, byte day) {
	if (ZmbRouteId::kMontDespair < routeId || puzzleLevel < 1 || 4 < puzzleLevel ||
		!isValidMemorialDate(year, month, day))
		return false;

	// Create a missing key with the requested date, or replace only the date fields of an existing record.
	const int16 slotIdx = findFirstClearMemorialSlot(routeId, puzzleLevel);
	if (slotIdx < 0)
		return addFirstClearMemorial(routeId, puzzleLevel, year, month, day);

	ZmbStateFile &state = getCurrentState();
	state._memorialYears[slotIdx] = year;
	state._memorialMonths[slotIdx] = month;
	state._memorialDays[slotIdx] = day;
	return true;
}

void ZoombiniGameState::syncRouteProgressFlags(ZmbRouteId routeId, int16 puzzleLevel) {
	if (ZmbRouteId::kMontDespair < routeId || puzzleLevel < 1 || 4 < puzzleLevel)
		return;

	// The selected level is its starting state, so only lower levels are complete.
	const uint routeIndex = static_cast<uint>(routeId);
	const byte completedLevelMask = static_cast<byte>((1 << (puzzleLevel - 1)) - 1);
	ZmbStateFile &state = getCurrentState();

	// Page flags store ordinary clears in the low nibble and perfect clears in the high nibble.
	const byte pageFlags = static_cast<byte>(completedLevelMask | (completedLevelMask << 4));

	// Each route owns three consecutive puzzle flags after the first three reserved entries.
	const uint firstPageFlagIndex = 3 + routeIndex * 3;
	for (uint puzzleIndex = 0; puzzleIndex < 3; puzzleIndex++)
		state._pageLevelFlags[firstPageFlagIndex + puzzleIndex] = pageFlags;

	// Endpoint flags use the same mask; Routes 2 and 3 occupy opposite nibbles of one byte.
	switch (routeId) {
	case ZmbRouteId::kBigBadHungry:
		state._levelFlagRouteBigBadHungry = static_cast<byte>((state._levelFlagRouteBigBadHungry & 0xF0) | completedLevelMask);
		break;
	case ZmbRouteId::kWhosBayou:
		state._levelFlagLoWhosBayouHiDeepDarkForest = static_cast<byte>((state._levelFlagLoWhosBayouHiDeepDarkForest & 0xF0) | completedLevelMask);
		break;
	case ZmbRouteId::kDeepDarkForest:
		state._levelFlagLoWhosBayouHiDeepDarkForest = static_cast<byte>((state._levelFlagLoWhosBayouHiDeepDarkForest & 0x0F) | (completedLevelMask << 4));
		break;
	case ZmbRouteId::kMontDespair:
		state._levelFlagRouteMontDespair = static_cast<byte>((state._levelFlagRouteMontDespair & 0xF0) | completedLevelMask);
		break;
	default:
		break;
	}
}

void ZoombiniGameState::syncRouteFirstClearMemorials(ZmbRouteId routeId, int16 puzzleLevel, bool removeAtOrAboveTarget) {
	if (ZmbRouteId::kMontDespair < routeId || puzzleLevel < 1 || 4 < puzzleLevel)
		return;

	// Memorial records use one-based route values.
	const byte memorialRoute = static_cast<byte>(static_cast<uint16>(routeId) + 1);
	const ZmbStateFile &state = getCurrentState();

	// A level decrease removes this route's records at the selected level and above.
	// Malformed zero-level records are removed during the same cleanup.
	for (uint16 slotIdx = 0; slotIdx < ARRAYSIZE(state._memorialRoutes); slotIdx += 1) {
		if (state._memorialRoutes[slotIdx] != memorialRoute)
			continue;

		const int16 memorialLevel = state._memorialLevels[slotIdx];
		if (removeAtOrAboveTarget && (memorialLevel == 0 || puzzleLevel <= memorialLevel))
			clearFirstClearMemorial(slotIdx);
	}

	// Ensure every lower level has a memorial, using one date for newly added records.
	TimeDate date;
	g_system->getTimeAndDate(date);
	const uint16 year = static_cast<uint16>(date.tm_year + 1900);
	const byte month = static_cast<byte>(date.tm_mon + 1);
	const byte day = static_cast<byte>(date.tm_mday);

	for (int16 memorialLevel = 1; memorialLevel < puzzleLevel; memorialLevel += 1)
		addFirstClearMemorial(routeId, memorialLevel, year, month, day);
}

bool ZoombiniGameState::hasRoutePerfectClearCounters() const {
	const ZmbReleaseInfo &relInfo = _vm->getRelInfo();
	return relInfo.isFamily(ZmbReleaseInfo::Family::kUsV11) || relInfo.isFamily(ZmbReleaseInfo::Family::kTlcV20);
}

bool ZoombiniGameState::advanceRouteLevel(ZmbRouteId routeId) {
	if (ZmbRouteId::kMontDespair < routeId)
		return false;

	const uint routeIndex = static_cast<uint>(routeId);
	ZmbStateFile &state = getCurrentState();
	const int16 routeLevel = state._routeLevels[routeIndex];
	if (3 <= routeLevel)
		return false;

	state._routeLevels[routeIndex] = routeLevel + 1;
	if (hasRoutePerfectClearCounters())
		state._routePerfectCounters[routeIndex] = 0;
	_routeLevelJustAdvanced = true;
	return true;
}

bool ZoombiniGameState::setRouteLevel(ZmbRouteId routeId, int16 routeLevel) {
	if (ZmbRouteId::kMontDespair < routeId || routeLevel < 1 || 4 < routeLevel)
		return false;

	// The save format stores Route Levels as zero-based.
	const uint routeIndex = static_cast<uint>(routeId);
	ZmbStateFile &state = getCurrentState();
	const int16 currentRouteLevel = state._routeLevels[routeIndex];
	const int16 targetRouteLevel = routeLevel - 1;
	if (currentRouteLevel == targetRouteLevel)
		return true;

	const bool routeLevelDecreased = targetRouteLevel < currentRouteLevel;
	// Raising a level uses ordinary progression; lowering it assigns directly, then reconciles flags and memorials below.
	if (currentRouteLevel < targetRouteLevel) {
		while (state._routeLevels[routeIndex] < targetRouteLevel) {
			if (!advanceRouteLevel(routeId))
				return false;
		}
	} else {
		state._routeLevels[routeIndex] = targetRouteLevel;
	}

	if (hasRoutePerfectClearCounters())
		state._routePerfectCounters[routeIndex] = 0;
	syncRouteProgressFlags(routeId, routeLevel);
	syncRouteFirstClearMemorials(routeId, routeLevel, routeLevelDecreased);

	// A debugger level change does not sit inside executeDeparture(). Do not
	// leave its one-shot completion marker for a later real puzzle departure.
	_routeLevelJustAdvanced = false;

	return true;
}

bool ZoombiniGameState::isNextPageContainer() {
	const ZmbDestPageKind currentPage = getCurrentState()._currentPage;
	return currentPage == ZmbDestPageKind::kPizza_09 || currentPage == ZmbDestPageKind::kSlides_12 ||
		   currentPage == ZmbDestPageKind::kNet_15 || currentPage == ZmbDestPageKind::kMaze_18;
}

void ZoombiniGameState::markXferContainerArrival(ZmbSrcPageKind srcPage, const ZmbXferRouteInfo &routeInfo) {
	if (routeInfo.entersContainer())
		_lastPageBeforeContainer = static_cast<uint16>(srcPage);
}

ZmbRosterEntry *ZoombiniGameState::getActiveSaveRosterEntry() {
	if (_r.isSerializedStateValid() && _r.hasEntry(_currentSaveSlot))
		return &_r.getEntry(_currentSaveSlot);

	// Unsaved new game
	if (_currentSaveSlot == kUnsavedNewGame)
		return nullptr;

	warning("Invalid current Zoombini save slot: %d", _currentSaveSlot);
	return nullptr;
}

Common::U32String ZoombiniGameState::getActiveSaveName() {
	if (_currentSaveSlot == kUnsavedNewGame)
		return _vm->_text->getLocalizedString(ZoombiniText::kNewGame);

	ZmbRosterEntry *entry = _vm->_state->getActiveSaveRosterEntry();
	return entry ? entry->getSaveName(_vm) : Common::U32String();
}

int ZoombiniGameState::searchSaveSlotByName(const Common::U32String &saveName) {
	if (!_r.isSerializedStateValid())
		return -1;

	for (uint16 i = 0; i < _r.getEntryCount(); i++) {
		const ZmbRosterEntry &entry = _r.getEntry(i);

		// Zoombini save names are case sensitive
		if (entry.getSaveName(_vm).equals(saveName))
			return i;
	}

	return -1;
}

int ZoombiniGameState::getAvailableSaveSlot() {
	if (_r.isSerializedStateValid() && _r.getEntryCount() < _r.getEntryCapacity())
		return _r.getEntryCount();

	// No available slot
	return -1;
}

void ZoombiniGameState::startNewGame(bool askSaveCurrentGame) {
	ZoombiniPage *activePage = _vm->getActivePage();
	if (!activePage || activePage->getPageCategory() != ZoombiniPageCategory::kInteractive)
		return;

	// Demos practice without a journey roster, so the generated-count gate applies to full releases only.
	// This keeps the practice-mode alert reachable in demos while preserving the full-release guard.
	if (!_vm->getRelInfo().isDemo() && _journeyState._zmbGeneratedCount == 0)
		return;

	// Ctrl+N owns the save-current-game preflight. The Options New button does not.
	if (askSaveCurrentGame && !hasDebugStateMutatedSaveHardBlock()) {
		if (_vm->openMsgBoxDialog(ZoombiniMsgBoxType::kAskSaveCurrentGame) == ZoombiniDialogResult::kYes)
			_vm->openSaveDialog();
	}

	if (inPracticeMode()) {
		_vm->openMsgBoxDialog(ZoombiniMsgBoxType::kAlertCannotCreateNewInPractice);
		return;
	}

	ZoombiniMsgBoxType promptType;
	if (needsSaveBeforeQuit())
		promptType = ZoombiniMsgBoxType::kAskCreateAndSaveNewGame;
	else
		promptType = ZoombiniMsgBoxType::kAskCreateNewGame;
	ZoombiniDialogResult result = _vm->openMsgBoxDialog(promptType);
	if (result != ZoombiniDialogResult::kYes) {
		return;
	}

	resetForNewGame();

	ZoombiniPageType nextPageType;
	if (activePage->getPageType() == ZoombiniPageType::kRodMap)
		nextPageType = ZoombiniPageType::kRodMap;
	else
		nextPageType = ZoombiniPageType::kPicker;
	_vm->setNextPage(nextPageType);
	activePage->close();
}

void ZoombiniGameState::resetForNewGame() {
	_journeyState = ZmbStateFile();
	initVariantDefaults();
	_journeyState._isDirty = true;
	clearDebugStateMutatedSaveSoftBlock();
	_debugStateMutatedSaveHardBlockFlag = false;
	_currentSaveSlot = kUnsavedNewGame;
	_gameStateReadyFlag = true;
	markSaveBeforeQuitPending();
	_ferryRuntimeState.resetForNewGame();
	_vm->syncSoundSettings();

	endPracticeState();
	_practiceLevel = 0;
}

void ZoombiniGameState::initVariantDefaults() {
	if (!_vm->getRelInfo().isFamily(ZmbReleaseInfo::Family::kTlcV20))
		return;

	_journeyState.setTouchSenseEnabled(true);
	_journeyState.setHelpAudioEnabled(true);
	_journeyState.setV2TransitionsDisabled(false);
}

bool ZoombiniGameState::getEnableTransitions() {
	if (_vm->getRelInfo().isFamily(ZmbReleaseInfo::Family::kTlcV20))
		return !_journeyState.getV2TransitionsDisabled();

	return !_journeyState.getV1TransitionsDisabled();
}

bool ZoombiniGameState::getEnableTouchSense() {
	return _vm->getRelInfo().isFamily(ZmbReleaseInfo::Family::kTlcV20) && _journeyState.getTouchSenseEnabled();
}

bool ZoombiniGameState::getEnableHelpAudio() {
	return !_vm->getRelInfo().isFamily(ZmbReleaseInfo::Family::kTlcV20) || _journeyState.getHelpAudioEnabled();
}

void ZoombiniGameState::setEnableSound(bool val, bool showNoti) {
	_journeyState.setSfxEnabled(val);
	_vm->syncSoundSettings();

	ZoombiniPage *page = _vm->getActivePage();
	if (showNoti && page && page->getPageCategory() == ZoombiniPageCategory::kInteractive) {
		ZoombiniInteractive *interactive = dynamic_cast<ZoombiniInteractive *>(page);
		if (interactive)
			interactive->showNotiBoxLong(val ? ZoombiniText::kNotiBoxSoundOn : ZoombiniText::kNotiBoxSoundOff);
	}
}

void ZoombiniGameState::setEnableMusic(bool val, bool showNoti) {
	_journeyState.setBgmEnabled(val);
	_vm->syncSoundSettings();

	ZoombiniPage *page = _vm->getActivePage();
	if (showNoti && page && page->getPageCategory() == ZoombiniPageCategory::kInteractive) {
		ZoombiniInteractive *interactive = dynamic_cast<ZoombiniInteractive *>(page);
		if (interactive)
			interactive->showNotiBoxLong(val ? ZoombiniText::kNotiBoxMusicOn : ZoombiniText::kNotiBoxMusicOff);
	}
}

void ZoombiniGameState::setEnableStickyMouse(bool val, bool showNoti) {
	_journeyState.setStickyMouseEnabled(val);

	ZoombiniPage *page = _vm->getActivePage();
	if (showNoti && page && page->getPageCategory() == ZoombiniPageCategory::kInteractive) {
		ZoombiniInteractive *interactive = dynamic_cast<ZoombiniInteractive *>(page);
		if (interactive)
			interactive->showNotiBoxLong(val ? ZoombiniText::kNotiBoxStickeyMouse : ZoombiniText::kNotiBoxNonStickeyMouse);
	}
}

void ZoombiniGameState::setEnableAutoStickyMouse(bool val) {
	_journeyState.setAutoStickyMouseEnabled(val);

	ZoombiniPage *page = _vm->getActivePage();
	if (page && page->getPageCategory() == ZoombiniPageCategory::kInteractive) {
		ZoombiniInteractive *interactive = dynamic_cast<ZoombiniInteractive *>(page);
		if (interactive)
			interactive->showNotiBoxLong(val ? ZoombiniText::kNotiBoxAutoStickeyOn : ZoombiniText::kNotiBoxAutoStickeyOff);
	}
}

void ZoombiniGameState::setEnableTransitions(bool val, bool showNoti) {
	if (_vm->getRelInfo().isFamily(ZmbReleaseInfo::Family::kTlcV20)) {
		_journeyState.setV2TransitionsDisabled(!val);
	} else {
		_journeyState.setV1TransitionsDisabled(!val);
	}

	ZoombiniPage *page = _vm->getActivePage();
	if (showNoti && page && page->getPageCategory() == ZoombiniPageCategory::kInteractive) {
		ZoombiniInteractive *interactive = dynamic_cast<ZoombiniInteractive *>(page);
		if (interactive)
			interactive->showNotiBoxLong(val ? ZoombiniText::kNotiBoxTransitionsOn : ZoombiniText::kNotiBoxTransitionsOff);
	}
}

void ZoombiniGameState::setEnableTouchSense(bool val, bool showNoti) {
	if (!_vm->getRelInfo().isFamily(ZmbReleaseInfo::Family::kTlcV20))
		return;

	_journeyState.setTouchSenseEnabled(val);

	ZoombiniPage *page = _vm->getActivePage();
	if (showNoti && page && page->getPageCategory() == ZoombiniPageCategory::kInteractive) {
		ZoombiniInteractive *interactive = dynamic_cast<ZoombiniInteractive *>(page);
		if (interactive)
			interactive->showNotiBoxLong(val ? ZoombiniText::kNotiBoxTouchSenseOn : ZoombiniText::kNotiBoxTouchSenseOff);
	}

	_vm->_system->displayMessageOnOSD(_("[WARN] Hardware feedback is not implemented in ScummVM."));
}

void ZoombiniGameState::setEnableHelpAudio(bool val, bool showNoti) {
	if (!_vm->getRelInfo().isFamily(ZmbReleaseInfo::Family::kTlcV20))
		return;

	_journeyState.setHelpAudioEnabled(val);

	ZoombiniPage *page = _vm->getActivePage();
	if (showNoti && page && page->getPageCategory() == ZoombiniPageCategory::kInteractive) {
		ZoombiniInteractive *interactive = dynamic_cast<ZoombiniInteractive *>(page);
		if (interactive)
			interactive->showNotiBoxLong(val ? ZoombiniText::kNotiBoxHelpAudioOn : ZoombiniText::kNotiBoxHelpAudioOff);
	}
}

void ZoombiniGameState::setLessActionEnabled(bool val) {
	_journeyState.setLessActionEnabled(val);

	ZoombiniPage *page = _vm->getActivePage();
	if (page && page->getPageCategory() == ZoombiniPageCategory::kInteractive) {
		ZoombiniInteractive *interactive = dynamic_cast<ZoombiniInteractive *>(page);
		if (interactive)
			interactive->showNotiBoxLong(val ? ZoombiniText::kNotiBoxLessAction : ZoombiniText::kNotiBoxMoreAction);
	}
}

void ZoombiniGameState::setCursorVisible(bool val) {
	getCurrentState().setCursorVisible(val);

	ZoombiniPage *page = _vm->getActivePage();
	if (page && page->getPageCategory() == ZoombiniPageCategory::kInteractive) {
		ZoombiniInteractive *interactive = dynamic_cast<ZoombiniInteractive *>(page);
		if (interactive)
			interactive->showNotiBoxLong(val ? ZoombiniText::kNotiBoxShowCursor : ZoombiniText::kNotiBoxHideCursor);
	}
}

int16 ZoombiniGameState::generateRandomPack(int16 count) {
	return generateRandomPack(count, false);
}

int16 ZoombiniGameState::generatePickerRandomPack() {
	ZmbStateFile &state = getCurrentState();
	// A partial Isle pack represents the Picker-side Snoids that the debug
	// replacement is allowed to consume. Limit the replacement to that count.
	const int16 isleCount = countOccupiedSnoidsInPack(state._zmbPackIsle);
	int16 maxCount = 16;
	if (0 < isleCount && isleCount < maxCount)
		maxCount = isleCount;

	// Picker stops creating Snoids at the 625-entry roster limit.
	const int16 remainingGenerated = 625 - state._zmbGeneratedCount;
	if (remainingGenerated < maxCount)
		maxCount = remainingGenerated;
	maxCount = MAX<int16>(maxCount, 0);

	return generateRandomPack(maxCount, true);
}

int16 ZoombiniGameState::generateRandomPack(int16 maxCount, bool usePickerGenerationRules) {
	ZmbStateFile &state = getCurrentState();
	ZmbStateActivePack &pack = state._zmbPackActive;
	const int16 previousOccupiedCount = countOccupiedSnoidsInPack(pack);
	pack.clearEntries();
	pack.setSkipOccupiedEntries(false);

	int16 generatedCount = 0;
	for (int16 snoidIdx = 0; snoidIdx < maxCount; snoidIdx++) {
		ZmbStateActiveEntry entry;
		ZmbTrait traits;
		bool canGenerate = false;
		for (int16 attempt = 0; usePickerGenerationRules && attempt < 64 && !canGenerate; attempt++) {
			traits._hair = static_cast<byte>(_vm->_rnd->getRandomNumber(1, 5));
			traits._eyes = static_cast<byte>(_vm->_rnd->getRandomNumber(1, 5));
			traits._nose = static_cast<byte>(_vm->_rnd->getRandomNumber(1, 5));
			traits._feet = static_cast<byte>(_vm->_rnd->getRandomNumber(1, 5));
			canGenerate = traits.isComplete() && state._twinGenStatus[traits.snoidId()] < 2;
		}

		if (!usePickerGenerationRules) {
			traits._hair = static_cast<byte>(_vm->_rnd->getRandomNumber(1, 5));
			traits._eyes = static_cast<byte>(_vm->_rnd->getRandomNumber(1, 5));
			traits._nose = static_cast<byte>(_vm->_rnd->getRandomNumber(1, 5));
			traits._feet = static_cast<byte>(_vm->_rnd->getRandomNumber(1, 5));
			canGenerate = true;
		}

		if (usePickerGenerationRules && !canGenerate) {
			// Match Picker's exhaustive fallback when random attempts do not find
			// a trait combination that can still be generated.
			for (int16 hair = 0; hair < 5 && !canGenerate; hair++) {
				for (int16 eye = 0; eye < 5 && !canGenerate; eye++) {
					for (int16 nose = 0; nose < 5 && !canGenerate; nose++) {
						for (int16 feet = 0; feet < 5; feet++) {
							traits._hair = static_cast<byte>(hair + 1);
							traits._eyes = static_cast<byte>(eye + 1);
							traits._nose = static_cast<byte>(nose + 1);
							traits._feet = static_cast<byte>(feet + 1);
							if (state._twinGenStatus[traits.snoidId()] < 2) {
								canGenerate = true;
								break;
							}
						}
					}
				}
			}
		}

		if (!canGenerate)
			break;

		entry.setTraits(traits);
		entry.setIsOccupied(true);
		entry.setU32Name(_vm, Common::U32String());
		if (!pack.appendEntry(entry))
			break;

		if (usePickerGenerationRules) {
			state._twinGenStatus[traits.snoidId()] += 1;
			state._zmbGeneratedCount += 1;
		}
		generatedCount += 1;
	}

	if (usePickerGenerationRules)
		return generatedCount;

	return 16 - previousOccupiedCount;
}

int16 ZoombiniGameState::subtractDebugGeneratedSnoidsFromIsle(int16 generatedCount) {
	if (generatedCount < 1)
		return 0;

	ZmbStateFile &state = getCurrentState();
	ZmbStateActivePack &islePack = state._zmbPackIsle;
	const int16 removeLimit = MIN<int16>(generatedCount, countOccupiedSnoidsInPack(islePack));
	int16 removedCount = 0;
	const int16 entryLimit = CLIP<int16>(islePack.getPackZmbCount(), 0, islePack.getEntryCapacity());

	for (int16 entryIdx = entryLimit; 0 < entryIdx && removedCount < removeLimit;) {
		entryIdx -= 1;
		ZmbStateActiveEntry &entry = islePack.getEntry(entryIdx);
		if (!entry.getIsOccupied() || !entry.getTraits().isComplete())
			continue;

		const int16 snoidTraitId = entry.getTraits().snoidId();
		if (0 < state._twinGenStatus[snoidTraitId])
			state._twinGenStatus[snoidTraitId] -= 1;
		if (0 < state._zmbGeneratedCount)
			state._zmbGeneratedCount -= 1;
		entry = ZmbStateActiveEntry();
		removedCount += 1;
	}

	compactActivePack(islePack);
	return removedCount;
}

bool ZoombiniSaveTransfer::zmbReadAll(Common::SeekableReadStream *stream, Common::Array<byte> &out, uint32 maximumSize) {
	if (!stream)
		return false;
	const int64 size = stream->size();
	if (size < 0 || maximumSize < static_cast<uint64>(size))
		return false;
	out.resize(static_cast<uint32>(size));
	return size == 0 || stream->read(out.begin(), static_cast<uint32>(size)) == static_cast<uint32>(size);
}

// Win 3.1/9x save folders are usually upper-case on FAT.
// Match a child case-insensitively.
// Return a node with the canonical name when it is absent.
Common::FSNode ZoombiniSaveTransfer::zmbFindChild(const Common::FSNode &dir, const Common::String &name) {
	Common::FSNode direct = dir.getChild(name);
	if (direct.exists())
		return direct;

	Common::FSList children;
	if (dir.getChildren(children, Common::FSNode::kListFilesOnly)) {
		for (Common::FSList::const_iterator it = children.begin(); it != children.end(); it++) {
			if (it->getName().equalsIgnoreCase(name))
				return *it;
		}
	}
	return dir.getChild(name);
}

bool ZoombiniSaveTransfer::zmbSaveFileExists(Common::SaveFileManager *saveFileMan, const Common::String &name) {
	Common::InSaveFile *file = saveFileMan->openForLoading(name);
	const bool exists = (file != nullptr);
	delete file;
	return exists;
}

// Write into the ScummVM save directory using its default compression.
bool ZoombiniSaveTransfer::zmbWriteToSaveFile(Common::SaveFileManager *saveFileMan, const Common::String &name, const Common::Array<byte> &bytes) {
	Common::OutSaveFile *out = saveFileMan->openForSaving(name);
	if (!out)
		return false;
	out->write(bytes.begin(), bytes.size());
	const bool ok = !out->err();
	out->finalize();
	delete out;
	return ok;
}

// Write raw, uncompressed bytes into the selected external folder.
bool ZoombiniSaveTransfer::zmbWriteToFolder(const Common::FSNode &node, const Common::Array<byte> &bytes) {
	Common::SeekableWriteStream *out = node.createWriteStream(false);
	if (!out)
		return false;
	out->write(bytes.begin(), bytes.size());
	const bool ok = !out->err();
	out->finalize();
	delete out;
	return ok;
}

void ZoombiniSaveTransfer::exportOneSave(const Common::String &target, int slot) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	ZmbRosterFile roster;
	if (!ZoombiniGameState::loadRosterFile(saveFileMan, target + ".WHO", roster) ||
		!roster.isSerializedStateValid() || !roster.hasEntry(slot)) {
		GUI::MessageDialog msg(_("The selected saved game could not be found."));
		msg.runModal();
		return;
	}

	const ZmbRosterEntry &entry = roster.getEntry(slot);
	const Common::String srcName = ZoombiniGameState::makeSaveFilename(target, entry.getSaveFileStem());
	if (srcName.empty()) {
		GUI::MessageDialog msg(_("The selected saved game is missing or invalid."));
		msg.runModal();
		return;
	}
	Common::Array<byte> stateBytes;
	Common::InSaveFile *srcSaveFile = saveFileMan->openForLoading(srcName);
	const bool read = zmbReadAll(srcSaveFile, stateBytes, static_cast<uint32>(ZoombiniGameState::kStateFileSizeTlcV20));
	delete srcSaveFile;
	if (!read || !ZoombiniGameState::isValidStateFileSize(stateBytes.size())) {
		GUI::MessageDialog msg(_("The selected saved game is missing or invalid."));
		msg.runModal();
		return;
	}

	// I18N: Title of a directory chooser for exporting one Zoombini save.
	GUI::BrowserDialog browser(_("Select the directory for the exported .TXT save"), true);
	if (browser.runModal() <= 0)
		return;

	const Common::FSNode dir = browser.getResult();
	if (!dir.isDirectory()) {
		GUI::MessageDialog msg(_("The selected destination is not a directory."));
		msg.runModal();
		return;
	}

	const Common::String baseName = entry.getSaveFileStem();
	if (baseName.empty()) {
		GUI::MessageDialog msg(_("The selected saved game is missing or invalid."));
		msg.runModal();
		return;
	}
	const Common::FSNode destFSNode = zmbFindChild(dir, baseName + ".TXT");
	if (destFSNode.exists()) {
		GUI::MessageDialog confirm(_("The .TXT file already exists. Overwrite it?"), _("Yes"), _("No"));
		if (confirm.runModal() != GUI::kMessageOK)
			return;
	}

	if (!zmbWriteToFolder(destFSNode, stateBytes)) {
		GUI::MessageDialog msg(_("Unable to export the selected saved game."));
		msg.runModal();
		return;
	}

	GUI::MessageDialog done(_("The saved game was exported as an original .TXT format."));
	done.runModal();
}

void ZoombiniSaveTransfer::importFromOriginalFolder(const Common::String &target) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();

	// I18N: Title of a directory chooser for importing saves from an installed game.
	GUI::BrowserDialog browser(_("Select the original game save directory with ZOOMBINI.WHO"), true);
	if (browser.runModal() <= 0)
		return;
	const Common::FSNode dir = browser.getResult();

	Common::FSNode rosterNode = zmbFindChild(dir, "ZOOMBINI.WHO");
	if (!rosterNode.exists()) {
		GUI::MessageDialog msg(_("The selected directory has no ZOOMBINI.WHO roster file."));
		msg.runModal();
		return;
	}

	Common::Array<byte> rosterBytes;
	ZmbRosterFile roster;
	{
		Common::SeekableReadStream *in = rosterNode.createReadStream();
		const bool read = zmbReadAll(in, rosterBytes, ZoombiniGameState::kZmbRosterFileSize);
		delete in;
		if (!read || !ZoombiniGameState::parseRoster(rosterBytes, roster) || !roster.isSerializedStateValid()) {
			GUI::MessageDialog msg(_("ZOOMBINI.WHO is not a valid Zoombinis roster file."));
			msg.runModal();
			return;
		}
	}

	// Collect the roster-referenced state files that are present in the folder.
	Common::Array<Common::FSNode> stateSrc;
	Common::Array<Common::String> stateDst;
	const int entryCount = roster.getEntryCount();
	for (int i = 0; i < entryCount; i++) {
		const Common::String base = roster.getEntry(i).getSaveFileStem();
		if (base.empty())
			continue;
		const Common::FSNode src = zmbFindChild(dir, base + ".TXT");
		if (!src.exists())
			continue;
		const Common::String destFilename = ZoombiniGameState::makeSaveFilename(target, base);
		if (destFilename.empty())
			continue;
		stateSrc.push_back(src);
		stateDst.push_back(destFilename);
	}

	// Ignore an empty roster, but warn for any existing save in this target's namespace.
	bool overwrite = !listTargetStateFiles(saveFileMan, target).empty();
	if (!overwrite) {
		ZmbRosterFile existingRoster;
		overwrite = ZoombiniGameState::loadRosterFile(saveFileMan, target + ".WHO", existingRoster) && 0 < existingRoster.getEntryCount();
	}
	if (overwrite) {
		GUI::MessageDialog confirm(_("This will overwrite existing ScummVM saves for this game. Continue?"), _("Yes"), _("No"));
		if (confirm.runModal() != GUI::kMessageOK)
			return;
	}

	int imported = 0;
	int failed = 0;
	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
	if (!ZoombiniGameState::saveRosterFile(saveFileMan, target + ".WHO", roster, platform))
		failed += 1;
	for (uint i = 0; i < stateSrc.size(); i++) {
		Common::Array<byte> bytes;
		Common::SeekableReadStream *in = stateSrc[i].createReadStream();
		const bool read = zmbReadAll(in, bytes, static_cast<uint32>(ZoombiniGameState::kStateFileSizeTlcV20));
		delete in;
		if (!read || !ZoombiniGameState::isValidStateFileSize(bytes.size())) {
			failed += 1;
			continue;
		}
		if (zmbWriteToSaveFile(saveFileMan, stateDst[i], bytes))
			imported += 1;
		else
			failed += 1;
	}

	Common::U32String result = Common::U32String::format(_("Imported %d saved game(s) from the original game directory."), imported);
	if (failed)
		result += Common::U32String("\n") + _("Some files could not be copied.");
	GUI::MessageDialog done(result);
	done.runModal();
}

void ZoombiniSaveTransfer::exportToOriginalFolder(const Common::String &target) {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();

	// Read this target's roster from the ScummVM save directory.
	Common::Array<byte> rosterBytes;
	ZmbRosterFile roster;
	{
		Common::InSaveFile *in = saveFileMan->openForLoading(target + ".WHO");
		const bool read = zmbReadAll(in, rosterBytes, ZoombiniGameState::kZmbRosterFileSize);
		delete in;
		if (!read || !ZoombiniGameState::parseRoster(rosterBytes, roster) || !roster.isSerializedStateValid()) {
			GUI::MessageDialog msg(_("This game has no ScummVM saved games to export yet."));
			msg.runModal();
			return;
		}
	}

	// I18N: Title of a directory chooser for exporting saves to an installed game.
	GUI::BrowserDialog browser(_("Select the original game directory to export into"), true);
	if (browser.runModal() <= 0)
		return;
	const Common::FSNode dir = browser.getResult();
	if (!dir.isDirectory()) {
		GUI::MessageDialog msg(_("The selected destination is not a directory."));
		msg.runModal();
		return;
	}

	// Collect the roster-referenced saves that exist in the save directory.
	Common::Array<Common::String> stateSrc;
	Common::Array<Common::FSNode> stateDst;
	const int entryCount = roster.getEntryCount();
	for (int i = 0; i < entryCount; i++) {
		const Common::String base = roster.getEntry(i).getSaveFileStem();
		if (base.empty())
			continue;
		const Common::String srcName = ZoombiniGameState::makeSaveFilename(target, base);
		if (srcName.empty() || !zmbSaveFileExists(saveFileMan, srcName))
			continue;
		stateSrc.push_back(srcName);
		stateDst.push_back(zmbFindChild(dir, base + ".TXT"));
	}

	// Read every original payload before replacing any dest files.
	Common::Array<Common::Array<byte>> statePayloads;
	for (uint i = 0; i < stateSrc.size(); i++) {
		Common::Array<byte> bytes;
		Common::InSaveFile *input = saveFileMan->openForLoading(stateSrc[i]);
		const bool read = zmbReadAll(input, bytes, static_cast<uint32>(ZoombiniGameState::kStateFileSizeTlcV20));
		delete input;
		if (!read || !ZoombiniGameState::isValidStateFileSize(bytes.size())) {
			GUI::MessageDialog msg(_("Unable to prepare every saved game for export. No destination files were changed."));
			msg.runModal();
			return;
		}
		statePayloads.push_back(bytes);
	}

	// Confirm before overwriting existing files in the destination folder.
	bool overwrite = zmbFindChild(dir, "ZOOMBINI.WHO").exists();
	for (uint i = 0; i < stateDst.size() && !overwrite; i++)
		overwrite = stateDst[i].exists();
	if (overwrite) {
		GUI::MessageDialog confirm(_("This will overwrite existing save files in the selected directory. Continue?"), _("Yes"), _("No"));
		if (confirm.runModal() != GUI::kMessageOK)
			return;
	}

	int exported = 0;
	int failed = 0;
	if (!zmbWriteToFolder(zmbFindChild(dir, "ZOOMBINI.WHO"), rosterBytes))
		failed += 1;
	for (uint i = 0; i < stateDst.size(); i++) {
		if (zmbWriteToFolder(stateDst[i], statePayloads[i]))
			exported += 1;
		else
			failed += 1;
	}

	Common::U32String result = Common::U32String::format(_("Exported %d saved game(s) to the original game directory."), exported);
	if (failed)
		result += Common::U32String("\n") + _("Some files could not be copied.");
	GUI::MessageDialog done(result);
	done.runModal();
}

} // End of namespace Mohawk

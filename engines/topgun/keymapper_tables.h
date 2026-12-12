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

#ifndef TOPGUN_KEYMAPPER_TABLES_H
#define TOPGUN_KEYMAPPER_TABLES_H

#include "backends/keymapper/hardware-input.h"
#include "backends/keymapper/keymap.h"

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

namespace Topgun {

enum KeymapSlot {
	kKeymapSlotPlain = 0,
	kKeymapSlotShift = 1,
	kKeymapSlotCtrl = 2,
	kKeymapSlotCtrlShift = 3
};

enum KeymapSection {
	kKeymapSectionMain = 0,
	kKeymapSectionSound = 1,
	kKeymapSectionShortcuts = 2,
	kKeymapSectionControls = 3
};

enum KeymapControl {
	kControlUp = 0,
	kControlDown = 1,
	kControlLeft = 2,
	kControlRight = 3,
	kControlButton1 = 4,
	kControlButton2 = 5,
	kControlsPerPlayer = 6,
	kNumControls = 12,
	kMaxControlProfiles = 8,
	kMaxControlContainers = 20
};

enum KeymapControlMask {
	kControlP1Up = 1 << 0,
	kControlP1Down = 1 << 1,
	kControlP1Left = 1 << 2,
	kControlP1Right = 1 << 3,
	kControlP1Button1 = 1 << 4,
	kControlP1Button2 = 1 << 5,
	kControlP2Up = 1 << 6,
	kControlP2Down = 1 << 7,
	kControlP2Left = 1 << 8,
	kControlP2Right = 1 << 9,
	kControlP2Button1 = 1 << 10,
	kControlP2Button2 = 1 << 11,
	kControlP1All = 0x03F,
	kControlP2All = 0xFC0
};

enum KeymapActionId {
	kActionNone = 0,
	kActionBack = 1,
	kActionQuit = 2,
	kActionSkip = 3,
	kActionPause = 4,
	kActionHelp = 5,
	kActionConfirm = 6,
	kActionToggleInfo = 8,
	kActionRadioTips = 9,
	kActionRadioClock = 10,
	kActionVolumeUp = 11,
	kActionVolumeDown = 12,
	kActionWaveVolumeUp = 13,
	kActionWaveVolumeDown = 14,
	kActionMidiVolumeUp = 15,
	kActionMidiVolumeDown = 16,
	kActionMute = 17,
	kActionMuteF7 = 18,
	kActionMuteCtrlM = 19,
	kActionRadioAudio = 20,
	kActionRadioSave = 21,
	kActionRadioLoad = 22,
	kActionScoreBox = 23,
	kActionMainMenu = 24,
	kActionHowie = 25,
	kActionInventory = 26,
	kActionShowCursor = 27,
	kActionSaveGame = 28,
	kActionResumeGame = 29,
	kActionShortcutFirst = 32,
	kActionShortcutLast = 57,
	kActionControlFirst = 64,
	kActionControlLast = kActionControlFirst + kMaxControlProfiles * kNumControls - 1,
	kActionShiftShortcutFirst = 200,
	kActionShiftShortcutLast = 225
};

enum KeymapShortcutLanguage {
	kShortcutAllLanguages = 0,
	kShortcutFrenchOnly = 1,
	kShortcutNotFrench = 2
};

enum KeymapGameMask {
	kMaskBack = 1 << kActionBack,
	kMaskQuit = 1 << kActionQuit,
	kMaskSkip = 1 << kActionSkip,
	kMaskBasic = kMaskBack | kMaskQuit | kMaskSkip,
	kMaskPause = 1 << kActionPause,
	kMaskHelp = 1 << kActionHelp,
	kMaskConfirm = 1 << kActionConfirm,
	kMaskToggleInfo = 1 << kActionToggleInfo,
	kMaskAce = (1 << kActionRadioTips) | (1 << kActionRadioClock) | (1 << kActionRadioAudio),
	kMaskAceLocalized = (1 << kActionRadioSave) | (1 << kActionRadioLoad),
	kMaskInventory = 1 << kActionInventory,
	kMaskShowCursor = 1 << kActionShowCursor,
	kMaskSaveResume = (1 << kActionSaveGame) | (1 << kActionResumeGame),
	kMaskHowie = 1 << kActionHowie,
	kMaskJungle = (1 << kActionScoreBox) | (1 << kActionMainMenu),
	kMaskVolume = (1 << kActionVolumeUp) | (1 << kActionVolumeDown),
	kMaskVolumeSplit = kMaskVolume |
		(1 << kActionWaveVolumeUp) | (1 << kActionWaveVolumeDown) |
		(1 << kActionMidiVolumeUp) | (1 << kActionMidiVolumeDown),
	kMaskMute = 1 << kActionMute,
	kMaskMuteF7 = 1 << kActionMuteF7,
	kMaskMuteCtrlM = 1 << kActionMuteCtrlM
};

struct KeymapEntry {
	uint32 id;
	const char *name;
	const char *description;
	uint16 scriptKey;
	byte slot;
	byte section;
	const char *defaultInputs[4];
};

struct KeymapGame {
	const char *gameId;
	uint32 actions;
	bool englishShortcuts;
};

struct KeymapShortcut {
	const char *gameId;
	char letter;
	const char *name;
	const char *description;
	bool shift;
	byte languages;

	KeymapShortcut(const char *gameIdValue, char letterValue, const char *nameValue, const char *descriptionValue, bool shiftValue = false, byte languagesValue = 0) :
		gameId(gameIdValue), letter(letterValue), name(nameValue), description(descriptionValue), shift(shiftValue), languages(languagesValue) {}
};

struct KeymapControlContainer {
	const char *name;
	uint16 variableBase;
};

struct KeymapControlGame {
	const char *gameId;
	const char *name;
	const char *description;
	uint32 controls;
	const char *iniSection;
	bool mirrored;
	bool needsSet;
	bool strictSet;
	KeymapControlContainer containers[kMaxControlContainers];
	const char *keys[kNumControls];
};

const KeymapEntry *getKeymapActions();
const KeymapGame *getKeymapGames();
const KeymapShortcut *getKeymapShortcuts();
const char *getKeymapShortcutInput(char letter, bool shift);
const KeymapControlGame *getKeymapControlGames();
void getKeymapControlRows(const Common::String &gameId, Common::Array<const KeymapControlGame *> &rows);
Common::String getKeymapControlKeymapId(const KeymapControlGame &game);
const char *getKeymapControlName(uint32 control);
const char *getKeymapControlDescription(uint32 control);
const char *getKeymapControlGamepadInput(uint32 control);
const char *getKeymapId(byte section);
Common::String getKeymapControlConfigKey(const KeymapControlGame &game, uint32 control);
Common::String getKeymapControlSyncKey(const KeymapControlGame &game, uint32 control);
bool isKeymapPlainKey(const Common::HardwareInput &input);
const char *getKeymapDescription(byte section);
bool isEnglishLanguage(const Common::String &language);
bool hasEnglishKeyDefaults(const Common::String &language);
byte getKeymapSlot(bool shift, bool ctrl);
byte getKeymapModifiers(byte slot);
void fillKeymapShortcut(const KeymapShortcut &shortcut, KeymapEntry &entry);
void fillKeymapControl(const KeymapControlGame &game, uint32 row, uint32 control, bool allKeys, KeymapEntry &entry);
void getTopgunKeymapEntries(const Common::String &gameId, const Common::String &language, Common::Array<KeymapEntry> &entries);
Common::KeymapArray getTopgunKeymaps(const char *target, const Common::String &gameId, const Common::String &language);

} // End of namespace Topgun

#endif // TOPGUN_KEYMAPPER_TABLES_H

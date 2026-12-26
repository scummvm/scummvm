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

#include "backends/keymapper/action.h"
#include "backends/keymapper/standard-actions.h"

#include "common/keyboard.h"
#include "common/language.h"
#include "common/translation.h"

#include "topgun/keymapper_tables.h"

namespace Topgun {

const KeymapEntry *getKeymapActions() {
	static const KeymapEntry actions[] = {
		{ kActionBack, "BACK", _s("Go back"), 0x1B, kKeymapSlotPlain, kKeymapSectionMain, { "ESCAPE", "JOY_Y", nullptr, nullptr } },
		{ kActionQuit, "QUIT", _s("Quit the game"), 0x1B, kKeymapSlotShift, kKeymapSectionMain, { "S+ESCAPE", nullptr, nullptr, nullptr } },
		{ kActionSkip, "SKIP", _s("Skip animation"), 0x20, kKeymapSlotPlain, kKeymapSectionMain, { "SPACE", nullptr, nullptr, nullptr } },
		{ kActionPause, "PAUS", _s("Pause"), 0x13, kKeymapSlotPlain, kKeymapSectionMain, { "PAUSE", "A+p", nullptr, nullptr } },
		{ kActionHelp, "HELP", _s("Help"), 0x70, kKeymapSlotPlain, kKeymapSectionMain, { "F1", nullptr, nullptr, nullptr } },
		{ kActionConfirm, "CONF", _s("Confirm"), 0x0D, kKeymapSlotPlain, kKeymapSectionMain, { "RETURN", "KP_ENTER", nullptr, nullptr } },
		{ kActionToggleInfo, "INFO", _s("Show or hide the on-screen information"), 0x70, kKeymapSlotPlain, kKeymapSectionMain, { "F1", nullptr, nullptr, nullptr } },
		{ kActionRadioTips, "WDST", _s("Radio watch: Tips page"), 0x70, kKeymapSlotPlain, kKeymapSectionMain, { "F1", nullptr, nullptr, nullptr } },
		{ kActionRadioClock, "WTCH", _s("Radio watch: Clock page"), 0x73, kKeymapSlotPlain, kKeymapSectionMain, { "F4", nullptr, nullptr, nullptr } },
		{ kActionRadioAudio, "WAUD", _s("Radio watch: Audio settings"), 0x74, kKeymapSlotPlain, kKeymapSectionMain, { "F5", nullptr, nullptr, nullptr } },
		{ kActionRadioSave, "WSAV", _s("Radio watch: Save game page"), 0x71, kKeymapSlotPlain, kKeymapSectionMain, { "F2", nullptr, nullptr, nullptr } },
		{ kActionRadioLoad, "WLOD", _s("Radio watch: Load game page"), 0x72, kKeymapSlotPlain, kKeymapSectionMain, { "F3", nullptr, nullptr, nullptr } },
		{ kActionScoreBox, "SCBX", _s("Show or hide the score box"), 0x71, kKeymapSlotPlain, kKeymapSectionMain, { "F2", nullptr, nullptr, nullptr } },
		{ kActionMainMenu, "MMNU", _s("Go to the main menu"), 0x4D, kKeymapSlotCtrl, kKeymapSectionMain, { "C+m", nullptr, nullptr, nullptr } },
		{ kActionHowie, "HOWI", _s("Show or hide Howie"), 0x71, kKeymapSlotPlain, kKeymapSectionMain, { "F2", nullptr, nullptr, nullptr } },
		{ kActionInventory, "INVT", _s("Inventory"), 0x49, kKeymapSlotPlain, kKeymapSectionMain, { "i", nullptr, nullptr, nullptr } },
		{ kActionShowCursor, "CRSR", _s("Show the mouse cursor"), 0x71, kKeymapSlotPlain, kKeymapSectionMain, { "F2", nullptr, nullptr, nullptr } },
		{ kActionSaveGame, "SAVE", _s("Save the game"), 0x78, kKeymapSlotPlain, kKeymapSectionMain, { "F9", nullptr, nullptr, nullptr } },
		{ kActionResumeGame, "RSME", _s("Resume the saved game"), 0x79, kKeymapSlotPlain, kKeymapSectionMain, { "F10", nullptr, nullptr, nullptr } },
		{ kActionVolumeUp, "VLUP", _s("Volume up"), 0x6B, kKeymapSlotPlain, kKeymapSectionSound, { "KP_PLUS", "A+UP", nullptr, nullptr } },
		{ kActionVolumeDown, "VLDN", _s("Volume down"), 0x6D, kKeymapSlotPlain, kKeymapSectionSound, { "KP_MINUS", "A+DOWN", nullptr, nullptr } },
		{ kActionWaveVolumeUp, "WVUP", _s("Speech and effects volume up"), 0x6B, kKeymapSlotShift, kKeymapSectionSound, { "S+KP_PLUS", "S+A+UP", nullptr, nullptr } },
		{ kActionWaveVolumeDown, "WVDN", _s("Speech and effects volume down"), 0x6D, kKeymapSlotShift, kKeymapSectionSound, { "S+KP_MINUS", "S+A+DOWN", nullptr, nullptr } },
		{ kActionMidiVolumeUp, "MDUP", _s("Music volume up"), 0x6B, kKeymapSlotCtrl, kKeymapSectionSound, { "C+KP_PLUS", "C+A+UP", nullptr, nullptr } },
		{ kActionMidiVolumeDown, "MDDN", _s("Music volume down"), 0x6D, kKeymapSlotCtrl, kKeymapSectionSound, { "C+KP_MINUS", "C+A+DOWN", nullptr, nullptr } },
		{ kActionMute, "MUTE", _s("Mute sound"), 0x6A, kKeymapSlotPlain, kKeymapSectionSound, { "KP_MULTIPLY", "A+m", nullptr, nullptr } },
		{ kActionMuteF7, "MUF7", _s("Mute sound"), 0x76, kKeymapSlotPlain, kKeymapSectionSound, { "F7", "A+m", nullptr, nullptr } },
		{ kActionMuteCtrlM, "MUCM", _s("Mute sound"), 0x4D, kKeymapSlotCtrl, kKeymapSectionSound, { "C+m", "A+m", nullptr, nullptr } },
		{ kActionNone, nullptr, nullptr, 0, kKeymapSlotPlain, kKeymapSectionMain, { nullptr, nullptr, nullptr, nullptr } }
	};

	return actions;
}

const KeymapGame *getKeymapGames() {
	static const KeymapGame games[] = {
		{ "tuneland", kMaskBasic | kMaskHelp | kMaskHowie | kMaskVolume | kMaskMuteCtrlM, false },
		{ "pythonwaste", kMaskBasic | kMaskHelp | kMaskConfirm | kMaskVolume, false },
		{ "bestshot", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskVolume | kMaskMuteF7, false },
		{ "headshot", kMaskBasic | kMaskPause | kMaskConfirm | kMaskSaveResume | kMaskVolume | kMaskMuteF7, false },
		{ "hotshot", kMaskBasic | kMaskPause | kMaskConfirm | kMaskSaveResume | kMaskVolume | kMaskMuteF7, false },
		{ "lineshot", kMaskBasic | kMaskPause | kMaskConfirm | kMaskSaveResume | kMaskVolume | kMaskMuteF7, false },
		{ "peterwolf", kMaskBasic | kMaskPause | kMaskShowCursor | kMaskVolume, false },
		{ "7thlevelsamplers", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskVolume | kMaskMuteF7, false },
		{ "battlebeast", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskVolumeSplit | kMaskMute, false },
		{ "junglegames", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskJungle | kMaskVolumeSplit | kMaskMute, false },
		{ "bugdrop", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskJungle | kMaskVolumeSplit | kMaskMute, false },
		{ "burper", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskJungle | kMaskVolumeSplit | kMaskMute, false },
		{ "hippohop", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskJungle | kMaskVolumeSplit | kMaskMute, false },
		{ "junglepinball", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskJungle | kMaskVolumeSplit | kMaskMute, false },
		{ "topsyturvy", kMaskBasic | kMaskPause | kMaskToggleInfo | kMaskConfirm | kMaskVolumeSplit | kMaskMute, false },
		{ "djalibowling", kMaskBasic | kMaskPause | kMaskToggleInfo | kMaskConfirm | kMaskVolumeSplit | kMaskMute, false },
		{ "upsydaisy", kMaskBasic | kMaskPause | kMaskToggleInfo | kMaskConfirm | kMaskVolumeSplit | kMaskMute, false },
		{ "greatword", kMaskBasic | kMaskPause | kMaskHelp | kMaskVolumeSplit | kMaskMute, true },
		{ "greatreading", kMaskBasic | kMaskPause | kMaskHelp | kMaskVolumeSplit | kMaskMute, true },
		{ "greatmath", kMaskBasic | kMaskPause | kMaskHelp | kMaskVolumeSplit | kMaskMute, true },
		{ "arcadeamerica", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskVolumeSplit | kMaskMute, false },
		{ "holygrail", kMaskBasic | kMaskPause | kMaskHelp | kMaskConfirm | kMaskVolumeSplit | kMaskMute, false },
		{ "aceventura", kMaskBasic | kMaskPause | kMaskAce | kMaskInventory | kMaskConfirm | kMaskVolumeSplit | kMaskMute, false },
		{ "virgilreality", kMaskBasic | kMaskPause | kMaskConfirm | kMaskVolumeSplit | kMaskMute, false },
		{ "virgilsexperimenten", kMaskBasic | kMaskPause | kMaskVolumeSplit | kMaskMute, false },
		{ "coldblooded", kMaskBack | kMaskQuit | kMaskPause, false },
		{ "dominion", kMaskBack | kMaskSkip | kMaskPause, false },
		{ "tamagotchi", kMaskBack | kMaskQuit | kMaskVolumeSplit | kMaskMute, false },
		{ "barneycircus", kMaskBack | kMaskQuit | kMaskPause | kMaskVolumeSplit | kMaskMute, false },
		{ "barneyfarm", kMaskBack | kMaskQuit | kMaskPause | kMaskVolumeSplit | kMaskMute, false },
		{ "barneysea", kMaskBack | kMaskQuit | kMaskPause | kMaskVolumeSplit | kMaskMute, false },
		{ "barneyisland", kMaskBack | kMaskQuit | kMaskPause | kMaskVolumeSplit | kMaskMute, false },
		{ "meaningoflife", kMaskQuit | kMaskSkip | kMaskPause | kMaskVolumeSplit | kMaskMute, false },
		{ nullptr, 0, false }
	};

	return games;
}

const KeymapShortcut *getKeymapShortcuts() {
	static const KeymapShortcut shortcuts[] = {
		{ "battlebeast", 'P', "SCTP", _s("Show or hide the points") },
		{ "battlebeast", 'T', "SCTT", _s("Show or hide the time left") },
		{ "battlebeast", 'W', "SCTW", _s("Show or hide the weapons") },
		{ "greatreading", 'A', "SCTA", _s("Go to Alphabet Soup") },
		{ "greatreading", 'D', "SCTD", _s("Go to the front door") },
		{ "greatreading", 'F', "SCTF", _s("Go to the fishing game") },
		{ "greatreading", 'H', "SCTH", _s("Go to Howie-Rama") },
		{ "greatreading", 'L', "SCTL", _s("Go to the library") },
		{ "greatreading", 'M', "SCTM", _s("Go to the maze") },
		{ "greatreading", 'O', "SCTO", _s("Go to the pipe organ") },
		{ "greatreading", 'P', "SCTP", _s("Go to the previous screen") },
		{ "greatreading", 'S', "SCTS", _s("Go to the Morning Stink") },
		{ "greatreading", 'U', "SCTU", _s("Go to the Mushroom Underworld") },
		{ "greatreading", 'X', "SCTX", _s("Go to free play") },
		{ "greatreading", 'Z', "SCTZ", _s("Open the parental control") },
		{ "junglegames", 'B', "SCTB", _s("Go to Burper") },
		{ "junglegames", 'D', "SCTD", _s("Go to Bug Drop") },
		{ "junglegames", 'H', "SCTH", _s("Go to Hippo Hop") },
		{ "junglegames", 'P', "SCTP", _s("Go to Pinball") },
		{ "junglegames", 'S', "SCTS", _s("Go to Slingshooter") },
		{ "pythonwaste", 'R', "SCTR", _s("Toggle the restricted mode") },
		{ "pythonwaste", 'S', "SCTS", _s("Slow down the ball in the Pin Ball Game") },
		{ "pythonwaste", 'F', "SCTF", _s("Speed up the ball in the Pin Ball Game") },
		{ "pythonwaste", 'B', "SSHB", _s("Go to the Chicken Game"), true },
		{ "pythonwaste", 'C', "SSHC", _s("Go to the Corridor"), true },
		{ "pythonwaste", 'D', "SSHD", _s("Go to the Pythonizer"), true },
		{ "pythonwaste", 'L', "SSHL", _s("Go to the Loonatorium"), true },
		{ "pythonwaste", 'G', "SSHG", _s("Go to the Gallery"), true },
		{ "pythonwaste", 'P', "SSHP", _s("Go to the Pig Game"), true },
		{ "pythonwaste", 'S', "SSHS", _s("Go to the Stage"), true },
		{ "pythonwaste", 'T', "SSHT", _s("Go to the TV Room"), true },
		{ "pythonwaste", 'W', "SSHW", _s("Go to the Gopher Game"), true },
		{ "pythonwaste", 'Z', "SSHZ", _s("Go to the Brain"), true },
		{ "tuneland", 'H', "SSHH", _s("Go to the farmhouse"), true, kShortcutNotFrench },
		{ "tuneland", 'B', "SSHB", _s("Go to the barn"), true, kShortcutNotFrench },
		{ "tuneland", 'P', "SSHP", _s("Go to the pond"), true, kShortcutNotFrench },
		{ "tuneland", 'W', "SSHW", _s("Go to the woods"), true, kShortcutNotFrench },
		{ "tuneland", 'T', "SSHT", _s("Go to the train station"), true, kShortcutNotFrench },
		{ "tuneland", 'M', "SSHM", _s("Go to the mountain"), true, kShortcutNotFrench },
		{ "tuneland", 'V', "SSHV", _s("Go to the valley"), true, kShortcutNotFrench },
		{ "tuneland", 'Y', "SSHY", _s("Go to the barnyard"), true, kShortcutNotFrench },
		{ "tuneland", 'C', "SSHC", _s("Go to the farmhouse"), true, kShortcutFrenchOnly },
		{ "tuneland", 'G', "SSHG", _s("Go to the barn"), true, kShortcutFrenchOnly },
		{ "tuneland", 'E', "SSHE", _s("Go to the pond"), true, kShortcutFrenchOnly },
		{ "tuneland", 'B', "SSHB", _s("Go to the woods"), true, kShortcutFrenchOnly },
		{ "tuneland", 'Q', "SSHQ", _s("Go to the train station"), true, kShortcutFrenchOnly },
		{ "tuneland", 'M', "SSHM", _s("Go to the mountain"), true, kShortcutFrenchOnly },
		{ "tuneland", 'V', "SSHV", _s("Go to the valley"), true, kShortcutFrenchOnly },
		{ "tuneland", 'F', "SSHF", _s("Go to the barnyard"), true, kShortcutFrenchOnly },
		{ "greatmath", 'B', "SCTB", _s("Go to Blasteroids") },
		{ "greatmath", 'C', "SCTC", _s("Go to Catch a Match") },
		{ "greatmath", 'D', "SCTD", _s("Go to the front door") },
		{ "greatmath", 'F', "SCTF", _s("Go to the Fractionizer") },
		{ "greatmath", 'I', "SCTI", _s("Go to the Ice Cream Machine") },
		{ "greatmath", 'L', "SCTL", _s("Go to the library") },
		{ "greatmath", 'M', "SCTM", _s("Go to the maze") },
		{ "greatmath", 'S', "SCTS", _s("Go to the Soaker") },
		{ "greatmath", 'T', "SCTT", _s("Go to The Big Time") },
		{ "greatword", 'A', "SCTA", _s("Go to the attic") },
		{ "greatword", 'B', "SCTB", _s("Go to the ballroom") },
		{ "greatword", 'C', "SCTC", _s("Go to the cheese") },
		{ "greatword", 'F', "SCTF", _s("Go to the front door") },
		{ "greatword", 'G', "SCTG", _s("Go to the stink gun") },
		{ "greatword", 'L', "SCTL", _s("Go to the library") },
		{ "greatword", 'M', "SCTM", _s("Go to the maze") },
		{ "greatword", 'P', "SCTP", _s("Go to the peanut scale") },
		{ "greatword", 'S', "SCTS", _s("Go to the scary stories") },
		{ "greatword", 'W', "SCTW", _s("Go to the compound words") },
		{ "greatword", 'Z', "SCTZ", _s("Change the levels or add words") },
		{ nullptr, 0, nullptr, nullptr }
	};

	return shortcuts;
}

const char *getKeymapShortcutInput(char letter, bool shift) {
	static const char *const controlInputs[] = {
		"C+a", "C+b", "C+c", "C+d", "C+e", "C+f", "C+g", "C+h", "C+i", "C+j", "C+k", "C+l", "C+m",
		"C+n", "C+o", "C+p", "C+q", "C+r", "C+s", "C+t", "C+u", "C+v", "C+w", "C+x", "C+y", "C+z"
	};

	static const char *const shiftInputs[] = {
		"S+a", "S+b", "S+c", "S+d", "S+e", "S+f", "S+g", "S+h", "S+i", "S+j", "S+k", "S+l", "S+m",
		"S+n", "S+o", "S+p", "S+q", "S+r", "S+s", "S+t", "S+u", "S+v", "S+w", "S+x", "S+y", "S+z"
	};

	return shift ? shiftInputs[letter - 'A'] : controlInputs[letter - 'A'];
}

const KeymapControlGame *getKeymapControlGames() {
	static const KeymapControlGame games[] = {
		{ "junglegames", "burper", _s("Burper controls"), kControlP1All,
			"Timon and Pumbaa's Jungle Games.Burper", true, true, false, { { "jungburp.bin", 1701 } },
			{ "UP", "DOWN", "LEFT", "RIGHT", "x", "z", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
		{ "junglegames", "bugdrop", _s("Bug Drop controls"), (kControlP1All & ~kControlP1Up) | (kControlP2All & ~kControlP2Up),
			"Timon and Pumbaa's Jungle Games.BugDrop", false, true, false, { { "jungbugd.bin", 1701 } },
			{ nullptr, "DOWN", "LEFT", "RIGHT", "COMMA", "PERIOD", nullptr, "x", "z", "c", "2", "1" } },
		{ "junglegames", "hippohop", _s("Hippo Hop controls"), kControlP1All,
			"Timon and Pumbaa's Jungle Games.HippoHop", true, true, false, { { "junghipp.bin", 1701 } },
			{ "UP", "DOWN", "LEFT", "RIGHT", "x", "z", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
		{ "junglegames", "pinball", _s("Pinball controls"), kControlP1Up | kControlP1Button1 | kControlP1Button2,
			"Timon and Pumbaa's Jungle Games.Pinball", true, true, false, { { "jungpinb.bin", 1701 } },
			{ "UP", nullptr, nullptr, nullptr, "z", "SLASH", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
		{ "burper", nullptr, _s("Game controls"), kControlP1All,
			"Timon and Pumbaa's Jungle Games.Burper", true, true, false, { { "jungburp.bin", 1701 } },
			{ "UP", "DOWN", "LEFT", "RIGHT", "x", "z", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
		{ "hippohop", nullptr, _s("Game controls"), kControlP1All,
			"Timon and Pumbaa's Jungle Games.HippoHop", true, true, false, { { "junghipp.bin", 1701 } },
			{ "UP", "DOWN", "LEFT", "RIGHT", "x", "z", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
		{ "junglepinball", nullptr, _s("Game controls"), kControlP1Up | kControlP1Button1 | kControlP1Button2,
			"Timon and Pumbaa's Jungle Games.Pinball", true, true, false, { { "jungpinb.bin", 1701 } },
			{ "UP", nullptr, nullptr, nullptr, "z", "SLASH", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
		{ "bugdrop", nullptr, _s("Game controls"), (kControlP1All & ~kControlP1Up) | (kControlP2All & ~kControlP2Up),
			"Timon and Pumbaa's Jungle Games.BugDrop", false, true, false, { { "jungbugd.bin", 1701 } },
			{ nullptr, "DOWN", "LEFT", "RIGHT", "COMMA", "PERIOD", nullptr, "x", "z", "c", "2", "1" } },
		{ "upsydaisy", nullptr, _s("Game controls"), kControlP1All | kControlP2All,
			"Topsy Turvy Games.Upsy", false, true, false, { { "topsupsy.bin", 251 } },
			{ "UP", "DOWN", "LEFT", "RIGHT", "COMMA", "PERIOD", "s", "x", "z", "c", "1", "2" } },
		{ "upsydaisy", "outwords", _s("Outwords controls"), kControlP1Button1 | kControlP2Button1,
			"Topsy Turvy Games.Outwords", false, false, false, { { "topsword.bin", 251 } },
			{ nullptr, nullptr, nullptr, nullptr, "q", nullptr, nullptr, nullptr, nullptr, nullptr, "p", nullptr } },
		{ "djalibowling", "outwords", _s("Outwords controls"), kControlP1Button1 | kControlP2Button1,
			"Topsy Turvy Games.Outwords", false, false, false, { { "topsword.bin", 251 } },
			{ nullptr, nullptr, nullptr, nullptr, "q", nullptr, nullptr, nullptr, nullptr, nullptr, "p", nullptr } },
		{ "topsyturvy", "upsy", _s("Upsy Daisy controls"), kControlP1All | kControlP2All,
			"Topsy Turvy Games.Upsy", false, true, false, { { "topsupsy.bin", 251 } },
			{ "UP", "DOWN", "LEFT", "RIGHT", "COMMA", "PERIOD", "s", "x", "z", "c", "1", "2" } },
		{ "topsyturvy", "chiseler", _s("Chiseler controls"),
			kControlP1Left | kControlP1Right | kControlP1Button1 | kControlP2Left | kControlP2Right | kControlP2Button1,
			"Topsy Turvy Games.Chiseler", false, true, false, { { "topschis.bin", 251 } },
			{ nullptr, nullptr, "LEFT", "RIGHT", "9", nullptr, nullptr, nullptr, "z", "c", "1", nullptr } },
		{ "topsyturvy", "outwords", _s("Outwords controls"), kControlP1Button1 | kControlP2Button1,
			"Topsy Turvy Games.Outwords", false, false, false, { { "topsword.bin", 251 } },
			{ nullptr, nullptr, nullptr, nullptr, "q", nullptr, nullptr, nullptr, nullptr, nullptr, "p", nullptr } },
		{ "battlebeast", nullptr, _s("Game controls"), kControlP1All | kControlP2All,
			"Battle Beast", false, true, true, { { "orderfrm.bin", 207 }, { "battle.bin", 424 }, { "options.bin", 108 } },
			{ "f", "v", "c", "b", "1", "2", "UP", "DOWN", "LEFT", "RIGHT", "9", "0" } },
		{ "arcadeamerica", nullptr, _s("Game controls"), kControlP1All | kControlP2Button1 | kControlP2Button2,
			"Arcade America", false, true, false,
			{ { "arcala.bin", 2254 }, { "arccan.bin", 2254 }, { "arcokl.bin", 2254 }, { "arcokl1.bin", 2254 }, { "arcrus.bin", 2254 },
				{ "arcwas.bin", 2254 }, { "arcalc.bin", 3177 }, { "arcmap.bin", 185 }, { "arcmar.bin", 2283 }, { "arcmia.bin", 2828 },
				{ "arcmia1.bin", 2330 }, { "arcnew.bin", 2331 }, { "arcnew1.bin", 2330 }, { "arcveg.bin", 2383 }, { "arcsetup.bin", 2265 },
				{ "alcatraz.bin", 1227 }, { "setup.bin", 1919 } },
			{ "UP", "DOWN", "LEFT", "RIGHT", "z", "c", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
		{ "holygrail", "deadtris", _s("Deadtris controls"),
			kControlP1Up | kControlP1Down | kControlP1Left | kControlP1Right | kControlP2Up | kControlP2Down | kControlP2Left | kControlP2Right,
			nullptr, false, true, true, { { "deadtris.bin", 0 } },
			{ "UP", "DOWN", "LEFT", "RIGHT", nullptr, nullptr, "w", "s", "d", "a", nullptr, nullptr } },
		{ "holygrail", "fight", _s("Fight controls"), kControlP1All,
			nullptr, false, true, true, { { "fight.bin", 0 } },
			{ "UP", "DOWN", "LEFT", "RIGHT", "x", "z", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } },
		{ nullptr, nullptr, nullptr, 0, nullptr, false, false, false, { { nullptr, 0 } },
			{ nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr } }
	};

	return games;
}

void getKeymapControlRows(const Common::String &gameId, Common::Array<const KeymapControlGame *> &rows) {
	for (const KeymapControlGame *game = getKeymapControlGames(); game->gameId; game++) {
		if (gameId == game->gameId)
			rows.push_back(game);
	}
}

Common::String getKeymapControlKeymapId(const KeymapControlGame &game) {
	if (!game.name)
		return "topgun-controls";

	return Common::String("topgun-controls-") + game.name;
}

const char *getKeymapControlName(uint32 control) {
	static const char *const names[] = {
		"P1UP", "P1DN", "P1LF", "P1RT", "P1B1", "P1B2",
		"P2UP", "P2DN", "P2LF", "P2RT", "P2B1", "P2B2"
	};

	return names[control];
}

const char *getKeymapControlDescription(uint32 control) {
	static const char *const descriptions[] = {
		_s("Player 1 Up"), _s("Player 1 Down"), _s("Player 1 Left"), _s("Player 1 Right"), _s("Player 1 Button 1"), _s("Player 1 Button 2"),
		_s("Player 2 Up"), _s("Player 2 Down"), _s("Player 2 Left"), _s("Player 2 Right"), _s("Player 2 Button 1"), _s("Player 2 Button 2")
	};

	return descriptions[control];
}

const char *getKeymapControlGamepadInput(uint32 control) {
	static const char *const inputs[] = {
		"JOY_UP", "JOY_DOWN", "JOY_LEFT", "JOY_RIGHT", "JOY_A", "JOY_B",
		nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
	};

	return inputs[control];
}

const char *getKeymapId(byte section) {
	static const char *const ids[] = {
		"topgun",
		"topgun-sound",
		"topgun-shortcuts"
	};

	return ids[section];
}

Common::String getKeymapControlConfigKey(const KeymapControlGame &game, uint32 control) {
	return Common::String("keymap_") + getKeymapControlKeymapId(game) + "_" + getKeymapControlName(control);
}

Common::String getKeymapControlSyncKey(const KeymapControlGame &game, uint32 control) {
	if (!game.name)
		return Common::String("topgun_control_") + getKeymapControlName(control);

	return Common::String("topgun_control_") + game.name + "_" + getKeymapControlName(control);
}

bool isKeymapPlainKey(const Common::HardwareInput &input) {
	return input.type == Common::kHardwareInputTypeKeyboard &&
		(input.key.flags & (Common::KBD_CTRL | Common::KBD_SHIFT | Common::KBD_ALT | Common::KBD_META)) == 0;
}

const char *getKeymapDescription(byte section) {
	static const char *const descriptions[] = {
		_s("Game keys"),
		_s("Sound keys"),
		_s("Game shortcuts")
	};

	return descriptions[section];
}

bool isEnglishLanguage(const Common::String &language) {
	Common::Language parsed = Common::parseLanguage(language);

	return parsed == Common::EN_ANY || parsed == Common::EN_GRB || parsed == Common::EN_USA || parsed == Common::UNK_LANG;
}

bool hasEnglishKeyDefaults(const Common::String &language) {
	Common::Language parsed = Common::parseLanguage(language);

	return isEnglishLanguage(language) || parsed == Common::IT_ITA || parsed == Common::JA_JPN;
}

byte getKeymapSlot(bool shift, bool ctrl) {
	if (shift && ctrl)
		return kKeymapSlotCtrlShift;

	if (shift)
		return kKeymapSlotShift;

	if (ctrl)
		return kKeymapSlotCtrl;

	return kKeymapSlotPlain;
}

byte getKeymapModifiers(byte slot) {
	switch (slot) {
	case kKeymapSlotShift:
		return Common::KBD_SHIFT;

	case kKeymapSlotCtrl:
		return Common::KBD_CTRL;

	case kKeymapSlotCtrlShift:
		return Common::KBD_SHIFT | Common::KBD_CTRL;

	default:
		return 0;
	}
}

void fillKeymapShortcut(const KeymapShortcut &shortcut, KeymapEntry &entry) {
	entry.id = (shortcut.shift ? kActionShiftShortcutFirst : kActionShortcutFirst) + (shortcut.letter - 'A');
	entry.name = shortcut.name;
	entry.description = shortcut.description;
	entry.scriptKey = 0x41 + (shortcut.letter - 'A');
	entry.slot = shortcut.shift ? kKeymapSlotShift : kKeymapSlotCtrl;
	entry.section = kKeymapSectionShortcuts;
	entry.defaultInputs[0] = getKeymapShortcutInput(shortcut.letter, shortcut.shift);
	entry.defaultInputs[1] = nullptr;
	entry.defaultInputs[2] = nullptr;
	entry.defaultInputs[3] = nullptr;
}

void fillKeymapControl(const KeymapControlGame &game, uint32 row, uint32 control, bool allKeys, KeymapEntry &entry) {
	const char *key = game.keys[control];

	if (!allKeys && (control >= kControlButton1))
		key = nullptr;

	entry.id = kActionControlFirst + row * kNumControls + control;
	entry.name = getKeymapControlName(control);
	entry.description = getKeymapControlDescription(control);
	entry.scriptKey = 0;
	entry.slot = kKeymapSlotPlain;
	entry.section = kKeymapSectionControls;

	uint32 count = 0;

	if (key)
		entry.defaultInputs[count++] = key;

	if (getKeymapControlGamepadInput(control))
		entry.defaultInputs[count++] = getKeymapControlGamepadInput(control);

	while (count < ARRAYSIZE(entry.defaultInputs))
		entry.defaultInputs[count++] = nullptr;
}

void getTopgunKeymapEntries(const Common::String &gameId, const Common::String &language, Common::Array<KeymapEntry> &entries) {
	const KeymapGame *game = nullptr;

	for (const KeymapGame *candidate = getKeymapGames(); candidate->gameId; candidate++) {
		if (gameId == candidate->gameId) {
			game = candidate;
			break;
		}
	}

	if (!game)
		return;

	uint32 actions = game->actions;

	if (gameId == "aceventura" && !isEnglishLanguage(language))
		actions |= kMaskAceLocalized;

	for (const KeymapEntry *action = getKeymapActions(); action->id != kActionNone; action++) {
		if ((actions & (1u << action->id)) != 0)
			entries.push_back(*action);
	}

	if (gameId == "greatword") {
		static const uint32 volumeIds[] = {
			kActionVolumeUp, kActionVolumeDown, kActionWaveVolumeUp, kActionWaveVolumeDown, kActionMidiVolumeUp, kActionMidiVolumeDown
		};

		static const char *const volumeInputs[] = { "F9", "F8", "S+F9", "S+F8", "C+F9", "C+F8" };

		for (uint32 i = 0; i < entries.size(); i++) {
			for (uint32 j = 0; j < ARRAYSIZE(volumeIds); j++) {
				if (entries[i].id == volumeIds[j])
					entries[i].defaultInputs[2] = volumeInputs[j];
			}
		}
	}

	Common::Array<const KeymapControlGame *> rows;
	getKeymapControlRows(gameId, rows);

	for (uint32 row = 0; row < rows.size(); row++) {
		for (uint32 control = 0; control < kNumControls; control++) {
			if ((rows[row]->controls & (1u << control)) == 0)
				continue;

			KeymapEntry entry;
			fillKeymapControl(*rows[row], row, control, hasEnglishKeyDefaults(language), entry);
			entries.push_back(entry);
		}
	}

	if (game->englishShortcuts && !isEnglishLanguage(language))
		return;

	bool french = (Common::parseLanguage(language) == Common::FR_FRA);

	for (const KeymapShortcut *shortcut = getKeymapShortcuts(); shortcut->gameId; shortcut++) {
		if (gameId != shortcut->gameId)
			continue;

		if ((shortcut->languages == kShortcutFrenchOnly && !french) || (shortcut->languages == kShortcutNotFrench && french))
			continue;

		KeymapEntry entry;
		fillKeymapShortcut(*shortcut, entry);
		entries.push_back(entry);
	}
}

Common::KeymapArray getTopgunKeymaps(const char *target, const Common::String &gameId, const Common::String &language) {
	Common::KeymapArray keymaps;
	Common::Array<KeymapEntry> entries;

	Common::Array<const KeymapControlGame *> rows;
	getKeymapControlRows(gameId, rows);

	bool cursorPad = rows.empty();

	Common::Keymap *mouseKeymap = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "engine-default", _("Default game keymappings"));
	mouseKeymap->setPartialMatchAllowed(false);

	Common::Action *action = new Common::Action(Common::kStandardActionLeftClick, _("Left click"));
	action->setLeftClickEvent();
	action->addDefaultInputMapping("MOUSE_LEFT");
	action->addDefaultInputMapping("JOY_A");
	mouseKeymap->addAction(action);

	action = new Common::Action(Common::kStandardActionMiddleClick, _("Middle click"));
	action->setMiddleClickEvent();
	action->addDefaultInputMapping("MOUSE_MIDDLE");
	mouseKeymap->addAction(action);

	action = new Common::Action(Common::kStandardActionRightClick, _("Right click"));
	action->setRightClickEvent();
	action->addDefaultInputMapping("MOUSE_RIGHT");
	action->addDefaultInputMapping("JOY_B");
	mouseKeymap->addAction(action);

	action = new Common::Action(Common::kStandardActionMoveUp, _("Cursor up"));
	action->setKeyEvent(Common::KEYCODE_UP);

	if (cursorPad)
		action->addDefaultInputMapping("JOY_UP");

	action->allowKbdRepeats();
	mouseKeymap->addAction(action);

	action = new Common::Action(Common::kStandardActionMoveDown, _("Cursor down"));
	action->setKeyEvent(Common::KEYCODE_DOWN);

	if (cursorPad)
		action->addDefaultInputMapping("JOY_DOWN");

	action->allowKbdRepeats();
	mouseKeymap->addAction(action);

	action = new Common::Action(Common::kStandardActionMoveLeft, _("Cursor left"));
	action->setKeyEvent(Common::KEYCODE_LEFT);

	if (cursorPad)
		action->addDefaultInputMapping("JOY_LEFT");

	action->allowKbdRepeats();
	mouseKeymap->addAction(action);

	action = new Common::Action(Common::kStandardActionMoveRight, _("Cursor right"));
	action->setKeyEvent(Common::KEYCODE_RIGHT);

	if (cursorPad)
		action->addDefaultInputMapping("JOY_RIGHT");

	action->allowKbdRepeats();
	mouseKeymap->addAction(action);

	keymaps.push_back(mouseKeymap);

	getTopgunKeymapEntries(gameId, language, entries);

	uint32 numKeymaps = kKeymapSectionShortcuts + 1 + rows.size();

	for (uint32 index = 0; index < numKeymaps; index++) {
		Common::Keymap *keymap = nullptr;
		bool controls = (index > kKeymapSectionShortcuts);

		for (uint i = 0; i < entries.size(); i++) {
			const KeymapEntry &entry = entries[i];

			if (controls) {
				if (entry.section != kKeymapSectionControls || (entry.id - kActionControlFirst) / kNumControls != index - kKeymapSectionShortcuts - 1)
					continue;
			} else if (entry.section != index) {
				continue;
			}

			if (!keymap) {
				if (controls) {
					const KeymapControlGame &row = *rows[index - kKeymapSectionShortcuts - 1];

					keymap = new Common::Keymap(Common::Keymap::kKeymapTypeGame, getKeymapControlKeymapId(row), _(row.description));
				} else {
					keymap = new Common::Keymap(Common::Keymap::kKeymapTypeGame, getKeymapId(index), _(getKeymapDescription(index)));
				}

				keymap->setPartialMatchAllowed(false);
			}

			action = new Common::Action(entry.name, _(entry.description));
			action->setCustomEngineActionEvent(entry.id);

			if (!controls)
				action->allowKbdRepeats();

			for (uint j = 0; j < ARRAYSIZE(entry.defaultInputs) && entry.defaultInputs[j]; j++)
				action->addDefaultInputMapping(entry.defaultInputs[j]);

			keymap->addAction(action);
		}

		if (keymap)
			keymaps.push_back(keymap);
	}

	return keymaps;
}

} // End of namespace Topgun

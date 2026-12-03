/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 */

#include "common/system.h"
#include "common/savefile.h"
#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/translation.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/standard-actions.h"

#include "comet/comet.h"
#include "comet/metaengine.h"

static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_COPY_PROTECTION,
		{
			_s("Copy protection"),
			_s("Enable original copy protection for the floppy version"),
			"copy_protection",
			true,
			0,
			0
		}
	},
	{
		GAMEOPTION_INVERT_INVENTORY_ARROWS,
		{
			_s("Intuitive inventory arrows"),
			_s("Show the up arrow when items are hidden above and the down arrow when more follow (the original game draws them the other way round)"),
			"invert_inventory_arrows",
			false,
			0,
			0
		}
	},
	{
		GAMEOPTION_ORIGINAL_SAVELOAD,
		{
			_s("Use original save/load screens"),
			_s("Use the game's own save and load screens instead of the ScummVM ones"),
			"originalsaveload",
			false,
			0,
			0
		}
	},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

const ADExtraGuiOptionsMap *CometMetaEngine::getAdvancedExtraGuiOptions() const {
	return optionsList;
}

static void addKeyAction(Common::Keymap *keymap, const char *id, const Common::U32String &description,
		const Common::KeyState &key, const char *input) {
	Common::Action *action = new Common::Action(id, description);
	action->setKeyEvent(key);
	action->addDefaultInputMapping(input);
	keymap->addAction(action);
}

Common::KeymapArray CometMetaEngine::initKeymaps(const char *target) const {
	using namespace Common;

	// The floppy does not use the mouse
	const bool floppy = ConfMan.get("extra", target) == "Floppy";
	const bool museum = ConfMan.get("gameid", target) == "musee";

	Keymap *keymap = new Keymap(Keymap::kKeymapTypeGame, "comet-default", _("Default keymappings"));
	// Ctrl+letter has its own meaning, it must not count as the letter
	keymap->setPartialMatchAllowed(false);

	if (!floppy) {
		Action *action = new Action(kStandardActionLeftClick, _("Walk / Select"));
		action->setLeftClickEvent();
		action->addDefaultInputMapping("MOUSE_LEFT");
		keymap->addAction(action);

		action = new Action(kStandardActionRightClick, _("Verb bar / Back"));
		action->setRightClickEvent();
		action->addDefaultInputMapping("MOUSE_RIGHT");
		keymap->addAction(action);
	}

	addKeyAction(keymap, "CONFIRM", _("Confirm / Skip text"), KeyState(KEYCODE_RETURN, ASCII_RETURN), "RETURN");
	addKeyAction(keymap, "ESCAPE", _("Cancel"), KeyState(KEYCODE_ESCAPE, ASCII_ESCAPE), "ESCAPE");
	addKeyAction(keymap, "COMMANDS", _("Verb bar"), KeyState(KEYCODE_TAB, ASCII_TAB), "TAB");
	addKeyAction(keymap, kStandardActionMoveUp, _("Up"), KeyState(KEYCODE_UP), "UP");
	addKeyAction(keymap, kStandardActionMoveDown, _("Down"), KeyState(KEYCODE_DOWN), "DOWN");
	addKeyAction(keymap, kStandardActionMoveLeft, _("Left"), KeyState(KEYCODE_LEFT), "LEFT");
	addKeyAction(keymap, kStandardActionMoveRight, _("Right"), KeyState(KEYCODE_RIGHT), "RIGHT");

	addKeyAction(keymap, "TALK", _("Talk"), KeyState(KEYCODE_t, 't'), "t");
	addKeyAction(keymap, "GET", _("Take"), KeyState(KEYCODE_g, 'g'), "g");
	addKeyAction(keymap, "LOOK", _("Look"), KeyState(KEYCODE_l, 'l'), "l");
	addKeyAction(keymap, "MENU", _("Game menu"), KeyState(KEYCODE_d, 'd'), "d");
	addKeyAction(keymap, "PAUSE", _("Pause"), KeyState(KEYCODE_p, 'p'), "p");
	if (!museum) {
		addKeyAction(keymap, "INVENTORY", _("Inventory"), KeyState(KEYCODE_o, 'o'), "o");
		addKeyAction(keymap, "USE", _("Use item"), KeyState(KEYCODE_u, 'u'), "u");
		addKeyAction(keymap, "MAP", _("Map"), KeyState(KEYCODE_m, 'm'), "m");
		addKeyAction(keymap, "JOURNAL", _("Journal"), KeyState(KEYCODE_i, 'i'), "i");
	}

	return Keymap::arrayOf(keymap);
}

const char *CometMetaEngine::getName() const {
	return "comet";
}

Common::Error CometMetaEngine::createInstance(OSystem *syst, Engine **engine, const Comet::CometGameDescription *desc) const {
	*engine = new Comet::CometEngine(syst, desc);
	return Common::kNoError;
}

bool CometMetaEngine::hasFeature(MetaEngineFeature f) const {
	return
		(f == kSupportsListSaves) ||
		(f == kSupportsLoadingDuringStartup) ||
		(f == kSupportsDeleteSave) ||
		(f == kSavesSupportMetaInfo) ||
		(f == kSavesSupportThumbnail);
}

SaveStateList CometMetaEngine::listSaves(const char *target) const {
	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	Comet::CometEngine::SaveHeader header;
	Common::String pattern = target;
	pattern += ".???";

	Common::StringArray filenames;
	filenames = saveFileMan->listSavefiles(pattern.c_str());
	Common::sort(filenames.begin(), filenames.end());	// Sort (hopefully ensuring we are sorted numerically..)

	SaveStateList saveList;
	for (Common::StringArray::const_iterator file = filenames.begin(); file != filenames.end(); file++) {
		// Obtain the last 3 digits of the filename, since they correspond to the save slot
		int slotNum = atoi(file->c_str() + file->size() - 3);

		if (slotNum >= 0 && slotNum <= 999) {
			Common::InSaveFile *in = saveFileMan->openForLoading(file->c_str());
			if (in) {
				if (Comet::CometEngine::readSaveHeader(in, false, header) == Comet::CometEngine::kRSHENoError) {
					saveList.push_back(SaveStateDescriptor(this, slotNum, header.description));
				}
				delete in;
			}
		}
	}

	return saveList;
}

int CometMetaEngine::getMaximumSaveSlot() const {
	return 999;
}

int CometMetaEngine::getAutosaveSlot() const {
	return Comet::CometEngine::kAutosaveSlot;
}

bool CometMetaEngine::removeSaveState(const char *target, int slot) const {
	// Slot 0 can't be deleted, it's for restarting the game(s)
	if (slot == 0)
		return false;

	Common::SaveFileManager *saveFileMan = g_system->getSavefileManager();
	Common::String filename = Comet::CometEngine::getSavegameFilename(target, slot);

	saveFileMan->removeSavefile(filename.c_str());

	Common::StringArray filenames;
	Common::String pattern = target;
	pattern += ".???";
	filenames = saveFileMan->listSavefiles(pattern.c_str());
	Common::sort(filenames.begin(), filenames.end());	// Sort (hopefully ensuring we are sorted numerically..)

	for (Common::StringArray::const_iterator file = filenames.begin(); file != filenames.end(); ++file) {
		// Obtain the last 3 digits of the filename, since they correspond to the save slot
		int slotNum = atoi(file->c_str() + file->size() - 3);

		// Rename every slot greater than the deleted slot,
		// Also do not rename quicksaves.
		if (slotNum > slot && slotNum < 990) {
			saveFileMan->renameSavefile(file->c_str(), filename.c_str());
			filename = Comet::CometEngine::getSavegameFilename(target, ++slot);
		}
	}

	return true;
}

SaveStateDescriptor CometMetaEngine::querySaveMetaInfos(const char *target, int slot) const {
	Common::String filename = Comet::CometEngine::getSavegameFilename(target, slot);
	Common::InSaveFile *in = g_system->getSavefileManager()->openForLoading(filename.c_str());

	if (in) {
		Comet::CometEngine::SaveHeader header;
		Comet::CometEngine::kReadSaveHeaderError error;

		error = Comet::CometEngine::readSaveHeader(in, true, header);
		delete in;

		if (error == Comet::CometEngine::kRSHENoError) {
			SaveStateDescriptor desc(this, slot, header.description);
			desc.setThumbnail(header.thumbnail);

			return desc;
		}
	}

	return SaveStateDescriptor();
}

#if PLUGIN_ENABLED_DYNAMIC(COMET)
REGISTER_PLUGIN_DYNAMIC(COMET, PLUGIN_TYPE_ENGINE, CometMetaEngine);
#else
REGISTER_PLUGIN_STATIC(COMET, PLUGIN_TYPE_ENGINE, CometMetaEngine);
#endif

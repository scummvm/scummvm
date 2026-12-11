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

#include "common/system.h"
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

	// The floppy and the demos, which run on the floppy's code, do not use the mouse
	const Common::String version = ConfMan.get("extra", target);
	const bool floppy = version == "Floppy" || version.hasSuffix("Demo");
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
		(f == kSavesUseExtendedFormat) ||
		(f == kSimpleSavesNames) ||
		(f == kSavesSupportCreationDate) ||
		(f == kSavesSupportPlayTime) ||
		(f == kSupportsLoadingDuringStartup) ||
		(f == kSupportsDeleteSave) ||
		(f == kSavesSupportMetaInfo) ||
		(f == kSavesSupportThumbnail);
}

int CometMetaEngine::getMaximumSaveSlot() const {
	return 999;
}

int CometMetaEngine::getAutosaveSlot() const {
	return Comet::CometEngine::kAutosaveSlot;
}

void CometMetaEngine::getSavegameThumbnail(Graphics::Surface &thumb) {
	if (g_engine)
		((Comet::CometEngine *)g_engine)->createSaveThumbnail(thumb);
}

#if PLUGIN_ENABLED_DYNAMIC(COMET)
REGISTER_PLUGIN_DYNAMIC(COMET, PLUGIN_TYPE_ENGINE, CometMetaEngine);
#else
REGISTER_PLUGIN_STATIC(COMET, PLUGIN_TYPE_ENGINE, CometMetaEngine);
#endif

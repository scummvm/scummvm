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
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/standard-actions.h"

#include "common/translation.h"

#include "magicturn/detection.h"
#include "magicturn/input.h"
#include "magicturn/magicturn.h"
#include "magicturn/metaengine.h"

namespace MagicTurn {

static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_INVERT_Y,
		{
			_s("Invert Y-axis on mouse"),
			_s("Look up when the mouse is moved up"),
			"invert_y",
			false,
			0,
			0
		}
	},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

struct KeybindingRecord {
	MagicTurnAction action;
	const char *id;
	const char *description;
	const char *defaultKey;
	const char *defaultJoystick;
};

static const KeybindingRecord keybindings[] = {
	{ kActionMoveForward, "FORWARD", _s("Move forward"), "q", "JOY_RIGHT_TRIGGER" },
	{ kActionMoveBackward, "BACKWARD", _s("Move backward"), "a", "JOY_LEFT_TRIGGER" },
	{ kActionStrafeLeft, "LEFT", _s("Strafe left"), "z", "JOY_LEFT_SHOULDER" },
	{ kActionStrafeRight, "RIGHT", _s("Strafe right"), "x", "JOY_RIGHT_SHOULDER" },
	// The original has the vertical axis of an airplane
	{ kActionLookUp, "TURNUP", _s("Look up"), "DOWN", "JOY_DOWN" },
	{ kActionLookDown, "TURNDOWN", _s("Look down"), "UP", "JOY_UP" },
	{ kActionTurnLeft, "TURNLEFT", _s("Turn left"), "LEFT", "JOY_LEFT" },
	{ kActionTurnRight, "TURNRIGHT", _s("Turn right"), "RIGHT", "JOY_RIGHT" },
	{ kActionUse, "USE", _s("Use / Talk"), "u", "JOY_X" },
	{ kActionInventory, "INVENTORY", _s("Inventory"), "i", "JOY_Y" },
	{ kActionConfirm, "ENTER", _s("Confirm"), "RETURN", nullptr },
	{ kActionSkip, "SKIP", _s("Skip cutscene"), "F8", "JOY_BACK" },
	{ kActionMenu, "MENU", _s("Menu"), "ESCAPE", nullptr }
};

} // End of namespace MagicTurn

const char *MagicTurnMetaEngine::getName() const {
	return "magicturn";
}

Common::Error MagicTurnMetaEngine::createInstance(OSystem *syst, Engine **engine, const ADGameDescription *desc) const {
	*engine = new MagicTurn::MagicTurnEngine(syst, desc);
	return Common::kNoError;
}

bool MagicTurnMetaEngine::hasFeature(MetaEngineFeature f) const {
	return checkExtendedSaves(f) ||
		(f == kSupportsLoadingDuringStartup);
}

const ADExtraGuiOptionsMap *MagicTurnMetaEngine::getAdvancedExtraGuiOptions() const {
	return MagicTurn::optionsList;
}

Common::KeymapArray MagicTurnMetaEngine::initKeymaps(const char *target) const {
	Common::Keymap *keymap = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "magicturn", _("Default keymappings"));

	Common::Action *act = new Common::Action(Common::kStandardActionLeftClick, _("Left click"));
	act->setLeftClickEvent();
	act->addDefaultInputMapping("MOUSE_LEFT");
	act->addDefaultInputMapping("JOY_A");
	keymap->addAction(act);

	act = new Common::Action(Common::kStandardActionRightClick, _("Right click"));
	act->setRightClickEvent();
	act->addDefaultInputMapping("MOUSE_RIGHT");
	act->addDefaultInputMapping("JOY_B");
	keymap->addAction(act);

	for (const MagicTurn::KeybindingRecord &record : MagicTurn::keybindings) {
		act = new Common::Action(record.id, _(record.description));
		act->setCustomEngineActionEvent(record.action);
		act->addDefaultInputMapping(record.defaultKey);
		if (record.defaultJoystick)
			act->addDefaultInputMapping(record.defaultJoystick);
		keymap->addAction(act);
	}

	return Common::Keymap::arrayOf(keymap);
}

void MagicTurnMetaEngine::getSavegameThumbnail(Graphics::Surface &thumbnail) {
	static_cast<MagicTurn::MagicTurnEngine *>(g_engine)->drawThumbnail(thumbnail);
}

#if PLUGIN_ENABLED_DYNAMIC(MAGICTURN)
REGISTER_PLUGIN_DYNAMIC(MAGICTURN, PLUGIN_TYPE_ENGINE, MagicTurnMetaEngine);
#else
REGISTER_PLUGIN_STATIC(MAGICTURN, PLUGIN_TYPE_ENGINE, MagicTurnMetaEngine);
#endif

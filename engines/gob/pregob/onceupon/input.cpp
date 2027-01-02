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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 */

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymapper.h"
#include "backends/keymapper/standard-actions.h"

#include "common/intrinsics.h"
#include "common/system.h"
#include "common/translation.h"
#include "common/util.h"

#include "gob/pregob/onceupon/input.h"

namespace Gob {

namespace OnceUpon {

// An unbound physical button must not bypass the mouse keymap.
static const Common::CustomEventType kMappedMouse = 0x4F55494E;

static void addControl(Common::Keymap &map, const char *id,
		const Common::U32String &description, GameAction control,
		const char *keyboard, const char *secondary = nullptr) {
	Common::Action *action = new Common::Action(id, description);
	action->setCustomEngineActionEvent(control);
	action->addDefaultInputMapping(keyboard);
	if (secondary)
		action->addDefaultInputMapping(secondary);
	map.addAction(action);
}

Common::KeymapArray createKeymaps() {
	using namespace Common;
	Keymap *common = new Keymap(Keymap::kKeymapTypeGame, "onceupon-common", _("Mouse controls"));
	Keymap *controls = new Keymap(Keymap::kKeymapTypeGame, "onceupon-controls", _("Game controls"));
	Keymap *pointer = new Keymap(Keymap::kKeymapTypeGame, "onceupon-pointer", _("Selection and exploration"));
	Keymap *forest = new Keymap(Keymap::kKeymapTypeGame, "onceupon-forest", _("Forest controls"));
	forest->setEnabled(false);

	Action *action = new Action(kStandardActionLeftClick, _("Left click"));
	action->setLeftClickEvent();
	action->event.customType = kMappedMouse;
	action->addDefaultInputMapping("MOUSE_LEFT");
	action->addDefaultInputMapping("JOY_A");
	common->addAction(action);
	action = new Action(kStandardActionRightClick, _("Right click"));
	action->setRightClickEvent();
	action->event.customType = kMappedMouse;
	action->addDefaultInputMapping("MOUSE_RIGHT");
	action->addDefaultInputMapping("JOY_B");
	common->addAction(action);

	addControl(*controls, "MENU", _("Game menu"), kActionMenu, "ESCAPE", "F5");
	addControl(*controls, "CONFIRM", _("Confirm"), kActionConfirm, "RETURN", "KP_ENTER");
	addControl(*pointer, "CONTINUE", _("Continue"), kActionContinue, "SPACE");
	addControl(*pointer, "UP", _("Move cursor up"), kActionUp, "UP", "JOY_UP");
	addControl(*pointer, "DOWN", _("Move cursor down"), kActionDown, "DOWN", "JOY_DOWN");
	addControl(*pointer, "LEFT", _("Move cursor left"), kActionLeft, "LEFT", "JOY_LEFT");
	addControl(*pointer, "RIGHT", _("Move cursor right"), kActionRight, "RIGHT", "JOY_RIGHT");

	addControl(*forest, "LEFT", _("Walk left"), kActionLeft, "LEFT", "JOY_LEFT");
	addControl(*forest, "RIGHT", _("Walk right"), kActionRight, "RIGHT", "JOY_RIGHT");
	addControl(*forest, "JUMP", _("Jump"), kActionUp, "UP", "JOY_UP");
	addControl(*forest, "CROUCH", _("Crouch"), kActionDown, "DOWN", "JOY_DOWN");
	addControl(*forest, "JUMP_LEFT", _("Jump left"), kActionJumpLeft, "HOME", "KP7");
	addControl(*forest, "JUMP_RIGHT", _("Jump right"), kActionJumpRight, "PAGEUP", "KP9");
	addControl(*forest, "CROUCH_LEFT", _("Crouch left"), kActionCrouchLeft, "END", "KP1");
	addControl(*forest, "CROUCH_RIGHT", _("Crouch right"), kActionCrouchRight, "PAGEDOWN", "KP3");
	addControl(*forest, "CAST", _("Cast a spell"), kActionCast, "SPACE", "JOY_X");
	addControl(*forest, "STOP", _("Stop"), kActionStop, "LCTRL", "RCTRL");
	action = new Action("SKIP_LEVEL", _("Skip Level"));
	action->setCustomEngineActionEvent(kActionSkipLevel);
	forest->addAction(action);

	// Ctrl+F5 and controller Start remain the global map's main-menu actions.
	KeymapArray maps;
	maps.push_back(common);
	maps.push_back(controls);
	maps.push_back(pointer);
	maps.push_back(forest);
	return maps;
}

KeyboardInput::KeyboardInput() : _registered(false), _context(kPointerInput) {
	releaseActions();
}

KeyboardInput::~KeyboardInput() {
	end();
}

void KeyboardInput::begin() {
	end();
	releaseActions();
	_context = kPointerInput;
	applyContext();
	// Dialogs can consume releases before they reach Gob's input loop.
	g_system->getEventManager()->getEventDispatcher()->registerObserver(this, Common::EventManager::kEventRemapperPriority + 1, false);
	_registered = true;
}

void KeyboardInput::end() {
	if (_registered)
		g_system->getEventManager()->getEventDispatcher()->unregisterObserver(this);
	_registered = false;
}

void KeyboardInput::releaseActions() {
	memset(_bindings, 0, sizeof(_bindings));
	_held = _presses = 0;
}

uint32 KeyboardInput::takePresses() {
	const uint32 presses = _presses;
	_presses = 0;
	return presses;
}

void KeyboardInput::setContext(InputContext context) {
	if (context == _context)
		return;
	releaseActions();
	_context = context;
	applyContext();
}

void KeyboardInput::applyContext() {
	Common::Keymapper *mapper = g_system->getEventManager()->getKeymapper();
	mapper->setGameKeymapState("onceupon-controls", _context != kTextInput);
	mapper->setGameKeymapState("onceupon-pointer", _context == kPointerInput);
	mapper->setGameKeymapState("onceupon-forest", _context == kForestInput);
}

void KeyboardInput::clampActionPointer(int16 &x, int16 &y) {
	x = CLIP<int16>(x, 15, 288);
	y = CLIP<int16>(y, 49, 171);
}

void KeyboardInput::moveActionPointer(int16 &x, int16 &y, uint32 heldKeys) {
	if (heldKeys & kActionUp)
		y -= 4;
	if (heldKeys & kActionDown)
		y += 4;
	if (heldKeys & kActionRight)
		x += 4;
	if (heldKeys & kActionLeft)
		x -= 4;
}

bool KeyboardInput::mappedControlsActive() const {
	const Common::Keymapper *mapper = g_system->getEventManager()->getKeymapper();
	const Common::Keymap *map = mapper->getKeymap("onceupon-common");
	return map && map->isEnabled() && mapper->isEnabled() &&
		mapper->enabledKeymapType() == Common::Keymap::kKeymapTypeGame;
}

bool KeyboardInput::notifyEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_FOCUS_LOST:
		releaseActions();
		break;

	case Common::EVENT_KEYDOWN:
		// Gob queues Return but cannot translate keypad Enter. End the name
		// here and let the editor drain earlier letters before submitting it.
		if (!typing() || !mappedControlsActive())
			return false;
		if (event.kbd.keycode == Common::KEYCODE_KP_ENTER && !event.kbdRepeat)
			_presses |= kActionConfirm;
		return (_presses & kActionConfirm) && event.kbd.keycode != Common::KEYCODE_ESCAPE &&
			event.kbd.keycode != Common::KEYCODE_F5;

	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
	case Common::EVENT_CUSTOM_ENGINE_ACTION_END: {
		const uint32 action = event.customType;
		if (!action || action > kActionCrouchRight || (action & (action - 1)))
			return false;

		// Two bindings can hold the same action. Release it only on the last up.
		byte &count = _bindings[Common::intLog2(action)];
		if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
			if (!count++)
				_presses |= action;
			_held |= action;
		} else if (count && !--count) {
			_held &= ~action;
		}
		return true;
	}

	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_RBUTTONDOWN:
	case Common::EVENT_RBUTTONUP:
		return event.customType != kMappedMouse && mappedControlsActive();

	default:
		break;
	}
	return false;
}

} // End of namespace OnceUpon

} // End of namespace Gob

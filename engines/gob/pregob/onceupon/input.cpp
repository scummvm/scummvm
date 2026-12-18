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

#include "common/system.h"
#include "common/translation.h"
#include "common/util.h"

#include "gob/pregob/onceupon/input.h"

namespace Gob {

namespace OnceUpon {

// Keymapper preserves this game-local tag on the generated key/mouse pair.
// Unbound physical controls arrive without it and must not bypass remapping.
static const Common::CustomEventType kMappedInput = 0x4F55494E;

static void addKey(Common::Keymap &map, const char *id,
		const Common::U32String &description, Common::KeyCode key, uint16 ascii,
		const char *keyboard, const char *secondary = nullptr) {
	Common::Action *action = new Common::Action(id, description);
	action->setKeyEvent(Common::KeyState(key, ascii));
	action->event.customType = kMappedInput;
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
	action->event.customType = kMappedInput;
	action->addDefaultInputMapping("MOUSE_LEFT");
	action->addDefaultInputMapping("JOY_A");
	common->addAction(action);
	action = new Action(kStandardActionRightClick, _("Right click"));
	action->setRightClickEvent();
	action->event.customType = kMappedInput;
	action->addDefaultInputMapping("MOUSE_RIGHT");
	action->addDefaultInputMapping("JOY_B");
	common->addAction(action);

	addKey(*controls, "MENU", _("Game menu"), KEYCODE_ESCAPE, ASCII_ESCAPE, "ESCAPE", "F5");
	addKey(*controls, "CONFIRM", _("Confirm"), KEYCODE_RETURN, ASCII_RETURN, "RETURN", "KP_ENTER");
	addKey(*pointer, "CONTINUE", _("Continue"), KEYCODE_SPACE, ASCII_SPACE, "SPACE");
	addKey(*pointer, "UP", _("Move cursor up"), KEYCODE_UP, 0, "UP", "JOY_UP");
	addKey(*pointer, "DOWN", _("Move cursor down"), KEYCODE_DOWN, 0, "DOWN", "JOY_DOWN");
	addKey(*pointer, "LEFT", _("Move cursor left"), KEYCODE_LEFT, 0, "LEFT", "JOY_LEFT");
	addKey(*pointer, "RIGHT", _("Move cursor right"), KEYCODE_RIGHT, 0, "RIGHT", "JOY_RIGHT");

	addKey(*forest, "LEFT", _("Walk left"), KEYCODE_LEFT, 0, "LEFT", "JOY_LEFT");
	addKey(*forest, "RIGHT", _("Walk right"), KEYCODE_RIGHT, 0, "RIGHT", "JOY_RIGHT");
	addKey(*forest, "JUMP", _("Jump"), KEYCODE_UP, 0, "UP", "JOY_UP");
	addKey(*forest, "CROUCH", _("Crouch"), KEYCODE_DOWN, 0, "DOWN", "JOY_DOWN");
	addKey(*forest, "JUMP_LEFT", _("Jump left"), KEYCODE_HOME, 0, "HOME", "KP7");
	addKey(*forest, "JUMP_RIGHT", _("Jump right"), KEYCODE_PAGEUP, 0, "PAGEUP", "KP9");
	addKey(*forest, "CROUCH_LEFT", _("Crouch left"), KEYCODE_END, 0, "END", "KP1");
	addKey(*forest, "CROUCH_RIGHT", _("Crouch right"), KEYCODE_PAGEDOWN, 0, "PAGEDOWN", "KP3");
	addKey(*forest, "CAST", _("Cast a spell"), KEYCODE_SPACE, ASCII_SPACE, "SPACE", "JOY_X");
	addKey(*forest, "STOP", _("Stop"), KEYCODE_LCTRL, 0, "LCTRL", "RCTRL");
	action = new Action("SKIP_LEVEL", _("Skip Level"));
	action->setCustomEngineActionEvent(kSkipLevel);
	forest->addAction(action);

	// Ctrl+F5 and controller Start remain the global map's main-menu actions.
	KeymapArray maps;
	maps.push_back(common);
	maps.push_back(controls);
	maps.push_back(pointer);
	maps.push_back(forest);
	return maps;
}

const KeyboardInput::Binding KeyboardInput::kBindings[] = {
	{Common::KEYCODE_UP,       0x00001, true},  {Common::KEYCODE_DOWN,     0x00002, true},
	{Common::KEYCODE_RIGHT,    0x00004, true},  {Common::KEYCODE_LEFT,     0x00008, true},
	{Common::KEYCODE_RETURN,   0x00010, true},  {Common::KEYCODE_KP_ENTER, 0x00010, true},
	{Common::KEYCODE_SPACE,    0x00020, true},  {Common::KEYCODE_ESCAPE,   0x00040, true},
	{Common::KEYCODE_LCTRL,    0x00080, true},  {Common::KEYCODE_RCTRL,    0x00080, true},
	{Common::KEYCODE_LSHIFT,   0x00100, false}, {Common::KEYCODE_RSHIFT,   0x00200, false},
	{Common::KEYCODE_LALT,     0x00400, false}, {Common::KEYCODE_RALT,     0x00400, false},
	{Common::KEYCODE_F1,       0x00800, false}, {Common::KEYCODE_F2,       0x01000, false},
	{Common::KEYCODE_F3,       0x02000, false}, {Common::KEYCODE_F4,       0x04000, false},
	{Common::KEYCODE_HOME,     0x08000, true},  {Common::KEYCODE_KP7,      0x08000, true},
	{Common::KEYCODE_PAGEUP,   0x10000, true},  {Common::KEYCODE_KP9,      0x10000, true},
	{Common::KEYCODE_END,      0x20000, true},  {Common::KEYCODE_KP1,      0x20000, true},
	{Common::KEYCODE_PAGEDOWN, 0x40000, true},  {Common::KEYCODE_KP3,      0x40000, true},
	{Common::KEYCODE_F5,       0x00000, true}   // Menu shortcut, no held action.
};

KeyboardInput::KeyboardInput() : _confirmation(0), _registered(false), _context(kPointerInput) {
	memset(_pressed, 0, sizeof(_pressed));
	releaseActions();
}

KeyboardInput::~KeyboardInput() {
	end();
}

void KeyboardInput::begin() {
	end();
	memset(_pressed, 0, sizeof(_pressed));
	_confirmation = 0;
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
	memset(_mapped, 0, sizeof(_mapped));
	clearForestInput();
}

bool KeyboardInput::takeSkipLevel() {
	const bool skip = _skipLevel;
	_skipLevel = false;
	return skip;
}

void KeyboardInput::clearForestInput() {
	_skipLevel = false;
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
	if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kSkipLevel &&
		_context == kForestInput && mappedControlsActive()) {
		_skipLevel = true;
		return true;
	}
	if (event.type == Common::EVENT_FOCUS_LOST) {
		memset(_pressed, 0, sizeof(_pressed));
		_confirmation = 0;
		releaseActions();
	} else if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP) {
		const bool down = event.type == Common::EVENT_KEYDOWN;
		for (uint i = 0; i < ARRAYSIZE(kBindings); ++i) {
			if (kBindings[i].key != event.kbd.keycode)
				continue;
			const bool mapped = mappedControlsActive();
			if (mapped && event.customType == kMappedInput) {
				// Releasing one binding must not stop another held binding.
				if (!down && _mapped[i])
					--_mapped[i];
				else if (down && !event.kbdRepeat)
					++_mapped[i];
			} else if (mapped && _context != kTextInput && kBindings[i].control) {
				return true;
			} else if (!down || !event.kbdRepeat) {
				_pressed[i] = down;
			}
			return false;
		}

		static const Common::KeyCode answers[] = {Common::KEYCODE_y, Common::KEYCODE_j,
			Common::KEYCODE_s, Common::KEYCODE_o, Common::KEYCODE_n};
		for (uint i = 0; i < ARRAYSIZE(answers); ++i) {
			if (answers[i] != event.kbd.keycode)
				continue;
			if (event.customType == kMappedInput && mappedControlsActive())
				break;
			if (!down)
				_confirmation &= ~(1 << i);
			else if (!event.kbdRepeat)
				_confirmation |= 1 << i;
			break;
		}
	} else if (event.customType != kMappedInput &&
			(event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_LBUTTONUP ||
			event.type == Common::EVENT_RBUTTONDOWN || event.type == Common::EVENT_RBUTTONUP)) {
		return mappedControlsActive();
	}
	return false;
}

uint32 KeyboardInput::heldKeys() const {
	uint32 result = 0;
	const bool mapped = mappedControlsActive() && _context != kTextInput;
	for (uint i = 0; i < ARRAYSIZE(kBindings); ++i)
		if (_mapped[i] || (_pressed[i] && (!mapped || !kBindings[i].control)))
			result |= kBindings[i].mask;
	return result;
}

} // End of namespace OnceUpon

} // End of namespace Gob

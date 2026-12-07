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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/algorithm.h"
#include "common/translation.h"
#include "common/system.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/keymapper.h"
#include "backends/keymapper/standard-actions.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/input.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/util.h"

namespace Nancy {

const char *InputManager::_mazeKeymapID = "nancy-maze";

// The backend reports typed characters in Unicode, while the games store one byte per
// character. Cyrillic becomes Windows-1251 in the Russian games. Anything else that
// doesn't fit in a byte is dropped, instead of getting cut down to an unrelated character.
static uint16 unicodeToGameChar(uint16 c) {
	if (c >= 0x410 && c <= 0x44F && isCyrillicGame()) {
		// А-я are in the same order in both encodings
		return c - 0x410 + 0xC0;
	}

	return c <= 0xFF ? c : 0;
}

void InputManager::processEvents() {
	using namespace Common;
	Common::Event event;

	_inputs &= ~(NancyInput::kLeftMouseButtonDown | NancyInput::kLeftMouseButtonUp | NancyInput::kRightMouseButtonDown | NancyInput::kRightMouseButtonUp | NancyInput::kRaycastMap | NancyInput::kMouseWheel);
	_otherKbdInput.clear();

	while (g_nancy->getEventManager()->pollEvent(event)) {
		switch (event.type) {
		case EVENT_KEYDOWN:
			if (!isKeyHeld(event.kbd.keycode)) {
				_heldKeys.push_back(event.kbd.keycode);
			}

			// A held esc key repeats; once its press was taken away, so are the repeats
			if (event.kbd.keycode == KEYCODE_ESCAPE) {
				_isEscEaten &= event.kbdRepeat;
				if (_isEscEaten) {
					break;
				}
			}

			event.kbd.ascii = unicodeToGameChar(event.kbd.ascii);

			// Push all keyboard events into an array and let getInput() callers handle them
			_otherKbdInput.push_back(event.kbd);
			_inputBeginState = g_nancy->getState();
			break;
		case EVENT_KEYUP:
			for (uint i = 0; i < _heldKeys.size(); ++i) {
				if (_heldKeys[i] == event.kbd.keycode) {
					_heldKeys.remove_at(i);
					break;
				}
			}

			break;
		case EVENT_WHEELUP:
			_inputs |= NancyInput::kMouseWheelUp;
			_inputBeginState = g_nancy->getState();
			break;
		case EVENT_WHEELDOWN:
			_inputs |= NancyInput::kMouseWheelDown;
			_inputBeginState = g_nancy->getState();
			break;
		case EVENT_CUSTOM_ENGINE_ACTION_START:
			_inputBeginState = g_nancy->getState();

			switch (event.customType) {
			case kNancyActionLeftClick:
				_inputs |= NancyInput::kLeftMouseButtonDown;
				_inputs |= NancyInput::kLeftMouseButtonHeld;
				break;
			case kNancyActionRightClick:
				_inputs |= NancyInput::kRightMouseButtonDown;
				_inputs |= NancyInput::kRightMouseButtonHeld;
				break;
			case kNancyActionMoveUp:
				_inputs |= NancyInput::kMoveUp;
				break;
			case kNancyActionMoveDown:
				_inputs |= NancyInput::kMoveDown;
				break;
			case kNancyActionMoveLeft:
				_inputs |= NancyInput::kMoveLeft;
				break;
			case kNancyActionMoveRight:
				_inputs |= NancyInput::kMoveRight;
				break;
			case kNancyActionMoveFast:
				_inputs |= NancyInput::kMoveFastModifier;
				break;
			case kNancyActionOpenMainMenu:
				_inputs |= NancyInput::kOpenMainMenu;
				break;
			case kNancyActionShowRaycastMap:
				_inputs |= NancyInput::kRaycastMap;
				break;
			default:
				break;
			}

			break;
		case EVENT_CUSTOM_ENGINE_ACTION_END:
			switch (event.customType) {
			case kNancyActionLeftClick:
				_inputs |= NancyInput::kLeftMouseButtonUp;
				_inputs &= ~NancyInput::kLeftMouseButtonHeld;
				break;
			case kNancyActionRightClick:
				_inputs |= NancyInput::kRightMouseButtonUp;
				_inputs &= ~NancyInput::kRightMouseButtonHeld;
				break;
			case kNancyActionMoveUp:
				_inputs &= ~NancyInput::kMoveUp;
				break;
			case kNancyActionMoveDown:
				_inputs &= ~NancyInput::kMoveDown;
				break;
			case kNancyActionMoveLeft:
				_inputs &= ~NancyInput::kMoveLeft;
				break;
			case kNancyActionMoveRight:
				_inputs &= ~NancyInput::kMoveRight;
				break;
			case kNancyActionMoveFast:
				_inputs &= ~NancyInput::kMoveFastModifier;
				break;
			case kNancyActionOpenMainMenu:
				_inputs &= ~NancyInput::kOpenMainMenu;
				break;
			case kNancyActionShowRaycastMap:
				_inputs &= ~NancyInput::kRaycastMap;
				break;
			default:
				break;
			}

			break;
		default:
			break;
		}
	}

	if (_inputs == 0 && _otherKbdInput.size() == 0) {
		_inputBeginState = NancyState::kNone;
	}
}

bool InputManager::isKeyHeld(Common::KeyCode key) const {
	return Common::find(_heldKeys.begin(), _heldKeys.end(), key) != _heldKeys.end();
}

NancyInput InputManager::getInput() const {
	NancyInput ret;

	// Filter out inputs that began in other states; e.g. if the mouse was pushed and held down
	// in a previous state, the button up event won't fire. Right now we simply block all events
	// until everything's clear, but if that causes problems the fix should be easy.
	if (_inputBeginState == g_nancy->getState()) {
		ret.input = _inputs;
		ret.otherKbdInput = _otherKbdInput;
	} else {
		ret.input = 0;
	}

	if (_mouseEnabled || g_nancy->getState() == NancyState::kCredits) {
		ret.screenMousePos = g_nancy->getEventManager()->getMousePos();
		ret.mousePos = g_nancy->_graphics->screenToGame(ret.screenMousePos);
	} else {
		ret.eatMouseInput();
	}

	return ret;
}

// The default keymap of the engines turns esc into a key, next to the menu key
static void removeEscKeys(Common::Array<Common::KeyState> &keys) {
	for (uint i = 0; i < keys.size();) {
		if (keys[i].keycode == Common::KEYCODE_ESCAPE) {
			keys.remove_at(i);
		} else {
			++i;
		}
	}
}

void NancyInput::eatMainMenuKey() {
	input &= ~kOpenMainMenu;
	removeEscKeys(otherKbdInput);
}

void InputManager::eatMainMenuKey() {
	_inputs &= ~NancyInput::kOpenMainMenu;
	removeEscKeys(_otherKbdInput);
	_isEscEaten = true;
}

void InputManager::forceCleanInput() {
	_inputs = 0;
	_otherKbdInput.clear();
}

void InputManager::setKeymapEnabled(Common::String keymapName, bool enabled) {
	Common::Keymapper *keymapper = g_nancy->getEventManager()->getKeymapper();
	Common::Keymap *keymap = keymapper->getKeymap(keymapName);
	if (keymap)
		keymap->setEnabled(enabled);
}

void InputManager::setVKEnabled(bool enabled) {
	g_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, enabled);
}

void InputManager::initKeymaps(Common::KeymapArray &keymaps, const char *target) {
	using namespace Common;
	using namespace Nancy;

	Common::String gameId = ConfMan.get("gameid", target);
	Keymap *mainKeymap = new Keymap(Keymap::kKeymapTypeGame, "nancy-main", _("Nancy Drew"));
	Action *act;

	act = new Action(kStandardActionLeftClick, _("Left click"));
	act->setLeftClickEvent();
	act->setCustomEngineActionEvent(kNancyActionLeftClick);
	act->addDefaultInputMapping("MOUSE_LEFT");
	act->addDefaultInputMapping("JOY_A");
	mainKeymap->addAction(act);

	act = new Action(kStandardActionRightClick, _("Right click"));
	act->setRightClickEvent();
	act->setCustomEngineActionEvent(kNancyActionRightClick);
	act->addDefaultInputMapping("MOUSE_RIGHT");
	act->addDefaultInputMapping("JOY_B");
	mainKeymap->addAction(act);

	act = new Action(kStandardActionMoveUp, _("Move up"));
	act->setCustomEngineActionEvent(kNancyActionMoveUp);
	act->addDefaultInputMapping("UP");
	act->addDefaultInputMapping("JOY_UP");
	mainKeymap->addAction(act);

	act = new Action(kStandardActionMoveDown, _("Move down"));
	act->setCustomEngineActionEvent(kNancyActionMoveDown);
	act->addDefaultInputMapping("DOWN");
	act->addDefaultInputMapping("JOY_DOWN");
	mainKeymap->addAction(act);

	act = new Action(kStandardActionMoveLeft, _("Move left"));
	act->setCustomEngineActionEvent(kNancyActionMoveLeft);
	act->addDefaultInputMapping("LEFT");
	act->addDefaultInputMapping("JOY_LEFT");
	mainKeymap->addAction(act);

	act = new Action(kStandardActionMoveRight, _("Move right"));
	act->setCustomEngineActionEvent(kNancyActionMoveRight);
	act->addDefaultInputMapping("RIGHT");
	act->addDefaultInputMapping("JOY_RIGHT");
	mainKeymap->addAction(act);

	act = new Action("FASTM", _("Fast move modifier"));
	act->setCustomEngineActionEvent(kNancyActionMoveFast);
	act->addDefaultInputMapping("LCTRL");
	act->addDefaultInputMapping("JOY_LEFT_SHOULDER");
	mainKeymap->addAction(act);

	act = new Action("MMENU", _("Open main menu"));
	act->setCustomEngineActionEvent(kNancyActionOpenMainMenu);
	act->addDefaultInputMapping("ESCAPE");
	act->addDefaultInputMapping("JOY_START");
	mainKeymap->addAction(act);

	keymaps.push_back(mainKeymap);

	if (gameId == "nancy3" || gameId == "nancy6") {
		Keymap *mazeKeymap = new Keymap(Keymap::kKeymapTypeGame, _mazeKeymapID, _("Nancy Drew - Maze"));

		act = new Action("RAYCM", _("Show / hide maze map"));
		act->setCustomEngineActionEvent(kNancyActionShowRaycastMap);
		act->addDefaultInputMapping("m");
		act->addDefaultInputMapping("JOY_RIGHT_SHOULDER");
		mazeKeymap->addAction(act);
		mazeKeymap->setEnabled(false);

		keymaps.push_back(mazeKeymap);
	}
}

} // End of namespace Nancy

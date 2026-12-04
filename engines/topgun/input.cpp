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
#include "backends/keymapper/keymapper.h"

#include "common/array.h"
#include "common/config-manager.h"
#include "common/endian.h"
#include "common/events.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "topgun/child_windows.h"
#include "topgun/display.h"
#include "topgun/keymapper_tables.h"
#include "topgun/libraries/audio/audio.h"
#include "topgun/libraries/sprite/sprite.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

bool TopgunEngine_v1_0::peekInputMessage(Message &message) {
	Common::EventManager *eventManager = g_system->getEventManager();
	Common::Event event;

	updateKeymaps();

	while (true) {
		if (!eventManager->pollEvent(event))
			return false;

		if (isReplacedByDoubleClick(event))
			continue;

		if (dropsRawKey(event))
			continue;

		if (translate(event, message))
			return true;
	}
}

bool TopgunEngine_v1_0::isReplacedByDoubleClick(const Common::Event &event) {
	if (!_classDoubleClicks)
		return false;

	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_RBUTTONDOWN:
	case Common::EVENT_MBUTTONDOWN:
	case Common::EVENT_X1BUTTONDOWN:
	case Common::EVENT_X2BUTTONDOWN:
		break;

	default:
		return false;
	}

	if (!ConfMan.getBool("original_dbl_click_behavior"))
		return false;

	uint32 now = g_system->getMillis();
	Common::Rect area(_doubleClickPoint.x - TG_HOST_DOUBLE_CLICK_WIDTH / 2, _doubleClickPoint.y - TG_HOST_DOUBLE_CLICK_HEIGHT / 2,
		_doubleClickPoint.x + TG_HOST_DOUBLE_CLICK_WIDTH / 2, _doubleClickPoint.y + TG_HOST_DOUBLE_CLICK_HEIGHT / 2);

	if (_doubleClickButton == event.type && now - _doubleClickTime <= TG_HOST_DOUBLE_CLICK_TIME && area.contains(event.mouse)) {
		_doubleClickButton = Common::EVENT_INVALID;
		return true;
	}

	_doubleClickButton = event.type;
	_doubleClickTime = now;
	_doubleClickPoint = event.mouse;

	return false;
}

void TopgunEngine_v1_0::discardPendingInput(uint16 id) {
	Common::EventManager *eventManager = g_system->getEventManager();
	Common::Array<Common::Event> kept;
	Common::Event event;
	Message message;

	updateKeymaps();

	while (eventManager->pollEvent(event)) {
		if (id == 0) {
			isReplacedByDoubleClick(event);
			continue;
		}

		if (dropsRawKey(event))
			continue;

		if (translate(event, message) && message.id == id) {
			isReplacedByDoubleClick(event);
			continue;
		}

		kept.push_back(event);
	}

	for (uint i = 0; i < kept.size(); i++)
		eventManager->pushEvent(kept[i]);
}

void TopgunEngine_v1_0::applyGameSettings() {
	_keymapSyncPending = true;
}

void TopgunEngine_v1_0::updateKeymaps() {
	if (_keymapSyncPending) {
		_keymapSyncPending = false;
		releaseHeldControlKeys();
		syncKeymapControls();
	}

	bool allowed = keymapsAllowed();
	bool controlsAllowed[kMaxControlProfiles] = { false };
	bool controlsChanged = false;
	bool controlsDisabled = false;

	for (uint32 i = 0; i < _controlProfiles.size(); i++) {
		controlsAllowed[i] = allowed && keymapControlsAvailable(i);

		if (controlsAllowed[i] != _keymapControlsEnabled[i]) {
			controlsChanged = true;

			if (!controlsAllowed[i])
				controlsDisabled = true;
		}
	}

	if (allowed == _keymapsEnabled && !controlsChanged)
		return;

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();

	if (allowed != _keymapsEnabled) {
		_keymapsEnabled = allowed;

		if (!allowed)
			releaseHeldKeymapKeys();

		for (byte section = kKeymapSectionMain; section <= kKeymapSectionShortcuts; section++) {
			Common::Keymap *keymap = keymapper->getKeymap(getKeymapId(section));

			if (keymap)
				keymap->setEnabled(allowed);
		}
	}

	if (controlsDisabled)
		releaseHeldControlKeys();

	for (uint32 i = 0; i < _controlProfiles.size(); i++) {
		if (controlsAllowed[i] == _keymapControlsEnabled[i])
			continue;

		_keymapControlsEnabled[i] = controlsAllowed[i];

		Common::Keymap *keymap = keymapper->getKeymap(getKeymapControlKeymapId(*_controlProfiles[i]));

		if (keymap)
			keymap->setEnabled(controlsAllowed[i]);
	}
}

void TopgunEngine_v1_0::pushKeymapKeyUp(uint16 scriptKey) {
	Common::KeyCode keyCodes[2];

	if (scriptKeyToKeyCodes(scriptKey, keyCodes) == 0)
		return;

	Common::Event event;
	event.type = Common::EVENT_KEYUP;
	event.kbd = Common::KeyState(keyCodes[0], 0, 0);
	g_system->getEventManager()->pushEvent(event);
}

void TopgunEngine_v1_0::releaseHeldKeymapKeys() {
	for (uint i = 0; i < _keymapKeysDown.size(); i++)
		pushKeymapKeyUp(_keymapKeysDown[i]);

	_keymapKeysDown.clear();
}

void TopgunEngine_v1_0::releaseHeldControlKeys() {
	for (uint32 i = 0; i < kMaxControlProfiles * kNumControls; i++) {
		if (_keymapControlKeys[i] != 0) {
			pushKeymapKeyUp(_keymapControlKeys[i]);
			_keymapControlKeys[i] = 0;
		}
	}
}

bool TopgunEngine_v1_0::findOwnedKey(const Common::KeyState &key, bool anySlot, uint16 &scriptKey) const {
	byte slot = getKeymapSlot((key.flags & Common::KBD_SHIFT) != 0, (key.flags & Common::KBD_CTRL) != 0);

	for (uint i = 0; i < _keymapActions.size(); i++) {
		const KeymapAction &entry = _keymapActions[i];

		if (!anySlot && entry.slot != slot)
			continue;

		Common::KeyCode keyCodes[2];
		uint16 count = scriptKeyToKeyCodes(entry.scriptKey, keyCodes);

		for (uint16 j = 0; j < count; j++) {
			if (keyCodes[j] == key.keycode) {
				scriptKey = entry.scriptKey;
				return true;
			}
		}
	}

	return false;
}

bool TopgunEngine_v1_0::dropsRawKey(const Common::Event &event) {
	uint16 scriptKey;

	if (event.type == Common::EVENT_KEYUP) {
		if (!findOwnedKey(event.kbd, true, scriptKey))
			return false;

		if (releaseKeymapKey(scriptKey))
			return false;

		return _keymapsEnabled;
	}

	if (event.type != Common::EVENT_KEYDOWN || !_keymapsEnabled)
		return false;

	return findOwnedKey(event.kbd, false, scriptKey);
}

bool TopgunEngine_v1_0::translateKeymapAction(const Common::Event &event, Message &message) {
	bool down = (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START);
	bool control = (event.customType >= kActionControlFirst && event.customType <= kActionControlLast);
	uint16 scriptKey = 0;
	byte slot = kKeymapSlotPlain;

	if (control) {
		if (!resolveControlKey(event.customType, down, scriptKey))
			return false;
	} else if (!resolveKeymapAction(event.customType, scriptKey, slot)) {
		return false;
	}

	Common::KeyCode keyCodes[2];

	if (scriptKeyToKeyCodes(scriptKey, keyCodes) == 0)
		return false;

	if (!control) {
		if (down)
			markKeymapKeyDown(scriptKey);
		else if (!releaseKeymapKey(scriptKey))
			return false;
	}

	Common::Event keyEvent;
	keyEvent.type = down ? Common::EVENT_KEYDOWN : Common::EVENT_KEYUP;
	keyEvent.kbd = Common::KeyState(keyCodes[0], 0, getKeymapModifiers(slot));

	return translate(keyEvent, message);
}

bool TopgunEngine_v1_0::resolveKeymapAction(uint32 actionId, uint16 &scriptKey, byte &slot) const {
	for (uint i = 0; i < _keymapActions.size(); i++) {
		if (_keymapActions[i].id == actionId) {
			scriptKey = _keymapActions[i].scriptKey;
			slot = _keymapActions[i].slot;
			return true;
		}
	}

	return false;
}

void TopgunEngine_v1_0::markKeymapKeyDown(uint16 scriptKey) {
	for (uint i = 0; i < _keymapKeysDown.size(); i++) {
		if (_keymapKeysDown[i] == scriptKey)
			return;
	}

	_keymapKeysDown.push_back(scriptKey);
}

bool TopgunEngine_v1_0::releaseKeymapKey(uint16 scriptKey) {
	for (uint i = 0; i < _keymapKeysDown.size(); i++) {
		if (_keymapKeysDown[i] == scriptKey) {
			_keymapKeysDown.remove_at(i);
			return true;
		}
	}

	return false;
}

bool TopgunEngine_v1_0::translate(const Common::Event &event, Message &message) {
	message.param = 0;
	message.data = 0;
	message.shift = false;
	message.ctrl = false;

	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_RBUTTONDOWN:
		message.id = (event.type == Common::EVENT_LBUTTONDOWN) ? kMsgLButtonDown : kMsgRButtonDown;
		message.data = ((uint32)(uint16)event.mouse.y << 16) | (uint16)event.mouse.x;
		return true;

	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
	case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
		return translateKeymapAction(event, message);

	case Common::EVENT_KEYDOWN:
		if ((event.kbd.flags & Common::KBD_ALT) != 0 || event.kbd.keycode == Common::KEYCODE_F10)
			return false;

		message.id = kMsgKeyDown;
		message.param = (uint16)event.kbd.keycode;
		message.shift = (event.kbd.flags & Common::KBD_SHIFT) != 0;
		message.ctrl = (event.kbd.flags & Common::KBD_CTRL) != 0;
		return true;

	case Common::EVENT_SCREEN_CHANGED:
		invalidateScreen();
		return false;

	default:
		return false;
	}
}

uint16 TopgunEngine_v1_0::scriptKeyToKeyCodes(uint16 scriptKey, Common::KeyCode *keyCodes) const {
	if (scriptKey >= 0x41 && scriptKey <= 0x5A) {
		keyCodes[0] = (Common::KeyCode)(Common::KEYCODE_a + (scriptKey - 0x41));
		return 1;
	}

	if (scriptKey >= 0x30 && scriptKey <= 0x39) {
		keyCodes[0] = (Common::KeyCode)(Common::KEYCODE_0 + (scriptKey - 0x30));
		return 1;
	}

	if (scriptKey >= 0x60 && scriptKey <= 0x69) {
		keyCodes[0] = (Common::KeyCode)(Common::KEYCODE_KP0 + (scriptKey - 0x60));
		return 1;
	}

	if (scriptKey >= 0x70 && scriptKey <= 0x7B) {
		keyCodes[0] = (Common::KeyCode)(Common::KEYCODE_F1 + (scriptKey - 0x70));
		return 1;
	}

	switch (scriptKey) {
	case 0x08:
		keyCodes[0] = Common::KEYCODE_BACKSPACE;
		return 1;
	case 0x09:
		keyCodes[0] = Common::KEYCODE_TAB;
		return 1;
	case 0x0D:
		keyCodes[0] = Common::KEYCODE_RETURN;
		keyCodes[1] = Common::KEYCODE_KP_ENTER;
		return 2;
	case 0x10:
		keyCodes[0] = Common::KEYCODE_LSHIFT;
		keyCodes[1] = Common::KEYCODE_RSHIFT;
		return 2;
	case 0x11:
		keyCodes[0] = Common::KEYCODE_LCTRL;
		keyCodes[1] = Common::KEYCODE_RCTRL;
		return 2;
	case 0x12:
		keyCodes[0] = Common::KEYCODE_LALT;
		keyCodes[1] = Common::KEYCODE_RALT;
		return 2;
	case 0x13:
		keyCodes[0] = Common::KEYCODE_PAUSE;
		return 1;
	case 0x1B:
		keyCodes[0] = Common::KEYCODE_ESCAPE;
		return 1;
	case 0x20:
		keyCodes[0] = Common::KEYCODE_SPACE;
		return 1;
	case 0x21:
		keyCodes[0] = Common::KEYCODE_PAGEUP;
		return 1;
	case 0x22:
		keyCodes[0] = Common::KEYCODE_PAGEDOWN;
		return 1;
	case 0x23:
		keyCodes[0] = Common::KEYCODE_END;
		return 1;
	case 0x24:
		keyCodes[0] = Common::KEYCODE_HOME;
		return 1;
	case 0x25:
		keyCodes[0] = Common::KEYCODE_LEFT;
		return 1;
	case 0x26:
		keyCodes[0] = Common::KEYCODE_UP;
		return 1;
	case 0x27:
		keyCodes[0] = Common::KEYCODE_RIGHT;
		return 1;
	case 0x28:
		keyCodes[0] = Common::KEYCODE_DOWN;
		return 1;
	case 0x2D:
		keyCodes[0] = Common::KEYCODE_INSERT;
		return 1;
	case 0x2E:
		keyCodes[0] = Common::KEYCODE_DELETE;
		return 1;
	case 0x6A:
		keyCodes[0] = Common::KEYCODE_KP_MULTIPLY;
		return 1;
	case 0x6B:
		keyCodes[0] = Common::KEYCODE_KP_PLUS;
		return 1;
	case 0x6D:
		keyCodes[0] = Common::KEYCODE_KP_MINUS;
		return 1;
	case 0x6E:
		keyCodes[0] = Common::KEYCODE_KP_PERIOD;
		return 1;
	case 0x6F:
		keyCodes[0] = Common::KEYCODE_KP_DIVIDE;
		return 1;
	case 0xBA:
		keyCodes[0] = Common::KEYCODE_SEMICOLON;
		return 1;
	case 0xBB:
		keyCodes[0] = Common::KEYCODE_EQUALS;
		return 1;
	case 0xBC:
		keyCodes[0] = Common::KEYCODE_COMMA;
		return 1;
	case 0xBD:
		keyCodes[0] = Common::KEYCODE_MINUS;
		return 1;
	case 0xBE:
		keyCodes[0] = Common::KEYCODE_PERIOD;
		return 1;
	case 0xBF:
		keyCodes[0] = Common::KEYCODE_SLASH;
		return 1;
	case 0xC0:
		keyCodes[0] = Common::KEYCODE_BACKQUOTE;
		return 1;
	case 0xDB:
		keyCodes[0] = Common::KEYCODE_LEFTBRACKET;
		return 1;
	case 0xDC:
		keyCodes[0] = Common::KEYCODE_BACKSLASH;
		return 1;
	case 0xDD:
		keyCodes[0] = Common::KEYCODE_RIGHTBRACKET;
		return 1;
	case 0xDE:
		keyCodes[0] = Common::KEYCODE_QUOTE;
		return 1;
	default:
		return 0;
	}
}

void TopgunEngine_v1_0::handleKeyDownMessage(Common::KeyCode keycode, bool shift, bool ctrl) {
	if (keycode == Common::KEYCODE_F2) {
		_globalFlags[8] = (_globalFlags[8] == 0) ? 1 : 0;
		writePrivateProfileString(TG_INI_V1_0_SECTION, TG_INI_V1_0_KEY_HOWIE, (_globalFlags[8] != 0) ? "1" : "0");
	}

	runKeyScript(keycode, shift, ctrl);
}

void TopgunEngine_v1_0::runKeyScript(Common::KeyCode keycode, bool shift, bool ctrl) {
	uint16 script = 0;

	if (keycode == Common::KEYCODE_KP_PLUS || keycode == Common::KEYCODE_KP_MINUS) {
		adjustMasterVolumeByKey(keycode);
	} else {
		KeyScriptRecord record;
		if (_keyScripts.tryGetVal((int)keycode, record)) {
			if (shift)
				script = record.shift;
			else if (ctrl)
				script = record.ctrl;
			else
				script = record.plain;
		}
	}

	if (script != 0)
		runScriptResource(script);
}

void TopgunEngine_v1_0::handleMouseButtonDown(int16 x, int16 y) {
	if (_inputBusy)
		return;

	if (!_cursorEnabled)
		return;

	_globalFlags[3] = 1;

	runClickScriptAt(x, y);
}

void TopgunEngine_v1_0::runClickScriptAt(int16 x, int16 y) {
	uint16 script = 0;

	x -= display()->viewportOrigin().x;
	y -= display()->viewportOrigin().y;

	uint16 sprite = spriteLibrary()->spritePicked(x, y);
	if (sprite != 0) {
		int32 id = spriteLibrary()->spriteGetId(sprite);
		if (_records && (uint32)id < (uint32)_numResources)
			script = _records[id].clickScript;
		else
			warning("TopgunEngine_v1_0::handleMouseButtonDown(): resource id %d is out of range", id);
	}

	if (script == 0) {
		int index = (int)_numHotspots - 1;
		while (index >= 0) {
			const HotspotRecord &hotspot = _hotspots[index];
			if (hotspot.left <= x && x < hotspot.right && hotspot.top <= y && y < hotspot.bottom && hotspot.script != 0)
				break;

			index--;
		}

		if (index >= 0)
			script = _hotspots[index].script;
	}

	if (script != 0)
		runScriptResource(script);
}

void TopgunEngine_v1_0::addOrUpdateClickRegion(const byte *record) {
	int16 left = READ_LE_INT16(record + 6);
	int16 top = READ_LE_INT16(record + 8);
	int16 right = READ_LE_INT16(record + 10);
	int16 bottom = READ_LE_INT16(record + 12);
	uint16 script = READ_LE_UINT16(record + 4);
	uint16 index = 0;

	if (_numHotspots != 0) {
		do {
			const HotspotRecord &hotspot = _hotspots[index];

			if (hotspot.left == left && hotspot.top == top && hotspot.right == right && hotspot.bottom == bottom)
				break;

			index++;
		} while (index < _numHotspots);
	}

	if (index < _numHotspots) {
		_hotspots[index].script = script;
		return;
	}

	if (_numHotspots < TG_HOST_MAX_HOTSPOTS) {
		HotspotRecord &hotspot = _hotspots[_numHotspots];
		hotspot.left = left;
		hotspot.top = top;
		hotspot.right = right;
		hotspot.bottom = bottom;
		hotspot.script = script;
		_numHotspots++;
	}
}

void TopgunEngine_v1_1::handleKeyDownMessage(Common::KeyCode keycode, bool shift, bool ctrl) {
	runKeyScript(keycode, shift, ctrl);
}

void TopgunEngine_v1_1::handleMouseButtonDown(int16 x, int16 y) {
	if (_cursorMode == 3)
		return;

	_globalFlags[0] = 1;

	runClickScriptAt(x, y);
}

void TopgunEngine_v1_0::adjustMasterVolumeByKey(Common::KeyCode keycode) {
	uint32 volume = audioLibrary()->audioCommand(0x82, 0, 0, nullptr);
	uint32 stepped = stepVolumeLevels5Bit(volume, keycode == Common::KEYCODE_KP_PLUS);
	audioLibrary()->audioCommand(0x83, 0, stepped, nullptr);
}

uint32 TopgunEngine_v1_0::stepVolumeLevels5Bit(uint32 volume, bool up) {
	uint16 left = (volume & 0xFFFF) >> 11;
	uint16 right = (volume >> 16) >> 11;

	if (up && left < 31 && right < 31) {
		left++;
		right++;
	} else if (!up && left != 0 && right != 0) {
		left--;
		right--;
	}

	uint32 outLeft = ((uint32)left * 0xFFFF) / 31;
	uint32 outRight = ((uint32)right * 0xFFFF) / 31;
	return (outRight << 16) | outLeft;
}

bool TopgunEngine_v1_2::translate(const Common::Event &event, Message &message) {
	message.param = 0;
	message.data = 0;
	message.shift = false;
	message.ctrl = false;

	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_RBUTTONDOWN:
	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_RBUTTONUP: {
		if (event.type == Common::EVENT_MOUSEMOVE)
			message.id = kMsgV1_2MouseMove;
		else if (event.type == Common::EVENT_LBUTTONDOWN)
			message.id = kMsgLButtonDown;
		else if (event.type == Common::EVENT_RBUTTONDOWN)
			message.id = kMsgRButtonDown;
		else if (event.type == Common::EVENT_LBUTTONUP)
			message.id = kMsgV1_2LButtonUp;
		else
			message.id = kMsgV1_2RButtonUp;

		int modifiers = g_system->getEventManager()->getModifierState();

		message.data = ((uint32)(uint16)event.mouse.y << 16) | (uint16)event.mouse.x;
		message.shift = (modifiers & Common::KBD_SHIFT) != 0;
		message.ctrl = (modifiers & Common::KBD_CTRL) != 0;

		if (_childWindowList)
			_childWindowList->routeMouse(message);

		return true;
	}

	case Common::EVENT_KEYDOWN: {
		uint16 key = keyCodeToScriptKey(event.kbd.keycode);
		if (key != TG_HOST_V1_2_NO_KEY)
			_keyStates[key] = true;

		if (_childWindowList && _childWindowList->routeKey(event.kbd, message))
			return true;

		// Of the keys with Alt only the one that switches the application is handled
		if ((event.kbd.flags & Common::KBD_ALT) != 0) {
			if (event.kbd.keycode != Common::KEYCODE_TAB)
				return false;

			message.id = kMsgV1_2SysKeyDown;
			message.param = TG_HOST_V1_2_VK_TAB;
			return true;
		}

		message.shift = (event.kbd.flags & Common::KBD_SHIFT) != 0;
		message.ctrl = (event.kbd.flags & Common::KBD_CTRL) != 0;

		if (event.kbd.keycode == Common::KEYCODE_F10) {
			if (_version < kVersionV1_2_1)
				return false;

			message.id = kMsgV1_2SysKeyDown;
			message.param = (uint16)event.kbd.keycode;
			return true;
		}

		message.id = kMsgKeyDown;
		message.param = (uint16)event.kbd.keycode;
		message.data = event.kbd.ascii;
		return true;
	}

	case Common::EVENT_KEYUP: {
		uint16 key = keyCodeToScriptKey(event.kbd.keycode);
		if (key != TG_HOST_V1_2_NO_KEY)
			_keyStates[key] = false;

		if (_version < kVersionV1_2_2)
			return false;

		if (_childWindowList && _childWindowList->getFocus() != kChildWindowGame)
			return false;

		if ((event.kbd.flags & Common::KBD_ALT) != 0 || event.kbd.keycode == Common::KEYCODE_F10)
			return false;

		message.id = kMsgV1_2_4KeyUp;
		message.param = (uint16)event.kbd.keycode;
		message.shift = (event.kbd.flags & Common::KBD_SHIFT) != 0;
		message.ctrl = (event.kbd.flags & Common::KBD_CTRL) != 0;
		return true;
	}

	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
	case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
		return translateKeymapAction(event, message);

	case Common::EVENT_JOYAXIS_MOTION:
		if (_version < kVersionV1_2_1 || !_joystickCaptured)
			return false;

		if (event.joystick.axis == 0)
			_joystickX = (uint16)(event.joystick.position - Common::JOYAXIS_MIN);
		else if (event.joystick.axis == 1)
			_joystickY = (uint16)(event.joystick.position - Common::JOYAXIS_MIN);
		else
			return false;

		message.id = kMsgV1_2_1Joystick1Move;
		message.param = _joystickButtons;
		message.data = ((uint32)_joystickY << 16) | _joystickX;
		return true;

	case Common::EVENT_JOYBUTTON_DOWN:
	case Common::EVENT_JOYBUTTON_UP: {
		if (_version < kVersionV1_2_1 || !_joystickCaptured)
			return false;

		int button = event.joystick.button - Common::JOYSTICK_BUTTON_A;
		if (button < 0 || button > 3)
			return false;

		bool down = (event.type == Common::EVENT_JOYBUTTON_DOWN);

		if (down)
			_joystickButtons |= (byte)(1 << button);
		else
			_joystickButtons &= (byte)~(1 << button);

		message.id = down ? kMsgV1_2_1Joystick1ButtonDown : kMsgV1_2_1Joystick1ButtonUp;
		message.param = (uint16)((0x100 << button) | _joystickButtons);
		message.data = ((uint32)_joystickY << 16) | _joystickX;
		return true;
	}

	case Common::EVENT_SCREEN_CHANGED:
		invalidateScreen();
		return false;

	default:
		return false;
	}
}

bool TopgunEngine_v1_2::peekInputMessage(Message &message) {
	if (!_cursorApplied)
		applyCursorFromRegister();

	if (_hasPendingChar) {
		message = _pendingChar;
		_hasPendingChar = false;
		return true;
	}

	if (!TopgunEngine_v1_0::peekInputMessage(message))
		return false;

	if (message.id == kMsgV1_2MouseMove) {
		Common::EventManager *eventManager = g_system->getEventManager();
		Common::Event event;

		while (eventManager->pollEvent(event)) {
			if (event.type != Common::EVENT_MOUSEMOVE) {
				eventManager->pushEvent(event);
				break;
			}

			translate(event, message);
		}
	}

	// Windows sends no character for Delete, the cursor keys and the function keys
	if (message.id == kMsgKeyDown && message.data != 0 && message.param != Common::KEYCODE_DELETE) {
		uint32 character = message.data;

		if (_version >= kVersionV2_0_1 && character >= 0x80 && message.param < Common::KEYCODE_KP0) {
			Common::String encoded = Common::U32String((Common::u32char_type_t)character).encode(getTextCodePage());
			character = (byte)encoded[0];
		}

		if (character <= 0xFF) {
			_pendingChar = Message();
			_pendingChar.id = kMsgV1_2Char;
			_pendingChar.param = (uint16)character;
			_hasPendingChar = true;
		}
	}

	return true;
}

uint16 TopgunEngine_v1_2::keyCodeToScriptKey(Common::KeyCode keycode) {
	Common::KeyCode keyCodes[2];
	uint16 keyTableSize = TG_HOST_V1_2_KEY_TABLE_SIZE;

	if (_version >= kVersionV1_2_6)
		keyTableSize = TG_INPUT_V1_2_4_KEY_TABLE_SIZE;

	for (uint16 key = 1; key < keyTableSize; key++) {
		uint16 count = scriptKeyToKeyCodes(key, keyCodes);

		for (uint16 i = 0; i < count; i++) {
			if (keyCodes[i] == keycode)
				return key;
		}
	}

	return TG_HOST_V1_2_NO_KEY;
}

bool TopgunEngine_v1_2::keymapsAllowed() const {
	if (_textEditObjectId != 0)
		return false;

	return !_childWindowList || _childWindowList->getFocus() == kChildWindowGame;
}

bool TopgunEngine_v1_2::isKeyboardSetAttached(byte set) const {
	if (!_keyboardRouted)
		return false;

	for (uint16 i = 0; i < TG_INPUT_V1_2_4_KEY_TABLE_SIZE; i++) {
		if (_keyRoutes[i].device == set && _keyRoutes[i].code != 0)
			return true;
	}

	return false;
}

const KeymapControlContainer *TopgunEngine_v1_2::findControlContainer(const KeymapControlGame &profile) const {
	for (uint32 i = 0; i < kMaxControlContainers && profile.containers[i].name; i++) {
		if (Common::String(_currentSceneName).equalsIgnoreCase(profile.containers[i].name))
			return &profile.containers[i];
	}

	return nullptr;
}

bool TopgunEngine_v1_2::isControlSceneActive(const KeymapControlGame &profile) const {
	return findControlContainer(profile) != nullptr;
}

bool TopgunEngine_v1_2::controlsSupported() const {
	return !(getGameId() == "battlebeast" && (_gameDescription->flags & ADGF_DEMO));
}

bool TopgunEngine_v1_2::findControlSet(const KeymapControlGame &profile, uint32 player, byte &set) const {
	if (!profile.needsSet) {
		set = (byte)player;
		return true;
	}

	if (profile.strictSet) {
		set = (byte)player;
		return isKeyboardSetAttached(set);
	}

	if (player == 0 && isKeyboardSetAttached(0)) {
		set = 0;
		return true;
	}

	if (isKeyboardSetAttached(1)) {
		set = 1;
		return true;
	}

	return false;
}

bool TopgunEngine_v1_2::keymapControlsAvailable(uint32 profile) const {
	const KeymapControlGame &row = *_controlProfiles[profile];

	if (!controlsSupported())
		return false;

	if ((!row.needsSet || _controlProfiles.size() > 1) && !isControlSceneActive(row))
		return false;

	return !row.needsSet || isKeyboardSetAttached(0) || isKeyboardSetAttached(1);
}

bool TopgunEngine_v1_2::resolveControlKey(uint32 actionId, bool down, uint16 &scriptKey) {
	uint32 offset = actionId - kActionControlFirst;
	uint32 profile = offset / kNumControls;
	uint32 index = offset % kNumControls;

	if (profile >= _controlProfiles.size())
		return false;

	if (!down) {
		scriptKey = _keymapControlKeys[offset];
		_keymapControlKeys[offset] = 0;
		return scriptKey != 0;
	}

	byte set = 0;

	if (!findControlSet(*_controlProfiles[profile], index / kControlsPerPlayer, set))
		return false;

	scriptKey = _keyboardSetKeys[set][index % kControlsPerPlayer];

	Common::KeyCode keyCodes[2];

	if (scriptKey == 0 || scriptKeyToKeyCodes(scriptKey, keyCodes) == 0)
		return false;

	_keymapControlKeys[offset] = scriptKey;
	return true;
}

bool TopgunEngine_v1_2::parseControlKeyName(const char *key, uint32 &index) const {
	Common::String name(key);

	if (!name.hasPrefixIgnoreCase("Key") || name.size() < 4 || name.size() > 5)
		return false;

	index = 0;

	for (uint32 i = 3; i < name.size(); i++) {
		if (!Common::isDigit(name[i]))
			return false;

		index = index * 10 + (name[i] - '0');
	}

	return index < kNumControls;
}

Common::Action *TopgunEngine_v1_2::findControlAction(const KeymapControlGame &profile, uint32 index, Common::Keymap *&keymap) const {
	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();

	keymap = keymapper->getKeymap(getKeymapControlKeymapId(profile));

	if (!keymap)
		return nullptr;

	const Common::Keymap::ActionArray &actions = keymap->getActions();

	for (uint i = 0; i < actions.size(); i++) {
		if (strcmp(actions[i]->id, getKeymapControlName(index)) == 0)
			return actions[i];
	}

	return nullptr;
}

uint16 TopgunEngine_v1_2::getControlKeymapKey(const KeymapControlGame &profile, uint32 index, uint16 preferred) {
	Common::Keymap *keymap;
	Common::Action *action = findControlAction(profile, index, keymap);

	if (!action)
		return 0;

	Common::Array<Common::HardwareInput> mapping = keymap->getActionMapping(action);
	uint16 first = 0;

	for (uint i = 0; i < mapping.size(); i++) {
		if (!isKeymapPlainKey(mapping[i]))
			continue;

		uint16 vk = keyCodeToScriptKey(mapping[i].key.keycode);

		if (vk == TG_HOST_V1_2_NO_KEY)
			continue;

		if (vk == preferred)
			return vk;

		if (first == 0)
			first = vk;
	}

	return first;
}

bool TopgunEngine_v1_2::setControlKeymapKey(const KeymapControlGame &profile, uint32 index, uint16 vk, uint16 oldVk) {
	Common::Keymap *keymap;
	Common::Action *action = findControlAction(profile, index, keymap);

	if (!action)
		return false;

	Common::KeyCode newCodes[2];

	if (scriptKeyToKeyCodes(vk, newCodes) == 0) {
		warning("TopgunEngine_v1_2::setControlKeymapKey(): the key %d has no counterpart in the keymapper", vk);
		return false;
	}

	uint16 ownedKey = 0;

	if (findOwnedKey(Common::KeyState(newCodes[0], 0, 0), true, ownedKey)) {
		warning("TopgunEngine_v1_2::setControlKeymapKey(): the key %d is already used by another action of the keymapper", vk);
		return false;
	}

	Common::KeyCode oldCodes[2];
	uint16 numOldCodes = (oldVk != 0) ? scriptKeyToKeyCodes(oldVk, oldCodes) : 0;
	Common::Array<Common::HardwareInput> mapping = keymap->getActionMapping(action);
	Common::Array<Common::HardwareInput> kept;
	bool changed = false;
	bool present = false;

	for (uint i = 0; i < mapping.size(); i++) {
		bool drop = false;

		if (isKeymapPlainKey(mapping[i])) {
			if (mapping[i].key.keycode == newCodes[0])
				present = true;

			for (uint16 j = 0; j < numOldCodes; j++) {
				if (mapping[i].key.keycode == oldCodes[j] && mapping[i].key.keycode != newCodes[0])
					drop = true;
			}
		}

		if (drop)
			changed = true;
		else
			kept.push_back(mapping[i]);
	}

	if (!present) {
		Common::Event event;
		event.type = Common::EVENT_KEYDOWN;
		event.kbd = Common::KeyState(newCodes[0], 0, 0);

		Common::HardwareInput input = g_system->getEventManager()->getKeymapper()->findHardwareInput(event);

		if (input.type == Common::kHardwareInputTypeInvalid) {
			warning("TopgunEngine_v1_2::setControlKeymapKey(): the key %d is not known to the keymapper", vk);
			return false;
		}

		kept.push_back(input);
		changed = true;
	}

	if (!changed)
		return true;

	keymap->unregisterMapping(action);

	for (uint i = 0; i < kept.size(); i++)
		keymap->registerMapping(action, kept[i]);

	keymap->saveMappings();
	return true;
}

uint16 TopgunEngine_v1_2::getSyncedControlKey(const KeymapControlGame &profile, uint32 index) const {
	Common::String key = getKeymapControlSyncKey(profile, index);

	return ConfMan.hasKey(key) ? (uint16)ConfMan.getInt(key) : 0;
}

void TopgunEngine_v1_2::setSyncedControlKey(const KeymapControlGame &profile, uint32 index, uint16 vk) {
	ConfMan.setInt(getKeymapControlSyncKey(profile, index), vk);
}

uint16 TopgunEngine_v1_2::getControlIniKey(const KeymapControlGame &profile, uint32 index) {
	Common::String value;

	loadIniFile();

	if (!_iniFile.getKey(Common::String::format("Key%u", index), profile.iniSection, value))
		return 0;

	uint32 number = parseIniInteger(value.c_str());

	return (number > 0 && number < TG_INPUT_V1_2_4_KEY_TABLE_SIZE) ? (uint16)number : 0;
}

void TopgunEngine_v1_2::setControlGameKey(const KeymapControlGame &profile, uint32 index, uint16 vk) {
	static const byte kPluginKinds[kControlsPerPlayer] = { 3, 5, 7, 6, 1, 2 };

	uint32 numPlayers = profile.mirrored ? 2 : 1;
	const KeymapControlContainer *container = findControlContainer(profile);

	loadIniFile();

	for (uint32 player = 0; player < numPlayers; player++) {
		uint32 target = index + player * kControlsPerPlayer;
		byte set = (byte)(target / kControlsPerPlayer);
		byte slot = (byte)(target % kControlsPerPlayer);

		_iniFile.setKey(Common::String::format("Key%u", target), profile.iniSection, Common::String::format("%u", vk));

		if (!container)
			continue;

		_keyboardSetKeys[set][slot] = (byte)vk;
		setVariableSlot(container->variableBase + target, vk);

		if (isKeyboardSetAttached(set))
			bindKeyboardSetToDevice(set, 1);

		int function = _plugin ? _plugin->findFunction("KBD_SETKEY") : -1;

		if (function >= 0) {
			uint16 arguments[3] = { set, kPluginKinds[slot], vk };

			_plugin->callFunction(function, arguments, 3);
		}
	}
}

bool TopgunEngine_v1_2::isControlKeyDuplicate(const KeymapControlGame &profile, uint32 index, uint16 vk) {
	for (uint32 other = 0; other < kNumControls; other++) {
		if (other == index || (profile.controls & (1 << other)) == 0)
			continue;

		if (!profile.strictSet && other / kControlsPerPlayer != index / kControlsPerPlayer)
			continue;

		if (getControlIniKey(profile, other) == vk)
			return true;
	}

	return false;
}

void TopgunEngine_v1_2::controlSectionFlushed(const char *section) {
	for (uint32 row = 0; row < _controlProfiles.size(); row++) {
		const KeymapControlGame &profile = *_controlProfiles[row];

		if (!profile.iniSection || !Common::String(section).equalsIgnoreCase(profile.iniSection))
			continue;

		Common::Keymap *keymap = nullptr;

		for (uint32 index = 0; index < kNumControls; index++) {
			if ((profile.controls & (1 << index)) == 0)
				continue;

			Common::Action *action = findControlAction(profile, index, keymap);

			if (action)
				keymap->resetMapping(action);

			ConfMan.removeKey(getKeymapControlSyncKey(profile, index), ConfMan.getActiveDomainName());
		}

		if (keymap)
			keymap->saveMappings();

		ConfMan.flushToDisk();
	}
}

void TopgunEngine_v1_2::reconcileControlKey(const KeymapControlGame &profile, uint32 index, bool &iniChanged, bool &configChanged) {
	Common::Keymap *keymap;

	if (!findControlAction(profile, index, keymap))
		return;

	uint16 gameKey = getControlIniKey(profile, index);
	uint16 syncedKey = getSyncedControlKey(profile, index);
	uint16 mapKey = getControlKeymapKey(profile, index, (gameKey != 0) ? gameKey : syncedKey);
	bool customized = ConfMan.hasKey(getKeymapControlConfigKey(profile, index));
	bool toGame = false;
	bool toKeymap = false;
	uint16 target = 0;

	if (syncedKey != 0) {
		target = syncedKey;

		if (mapKey != 0 && mapKey != syncedKey) {
			target = mapKey;
			toGame = true;
		} else if (gameKey != 0 && gameKey != syncedKey) {
			target = gameKey;
			toKeymap = true;
		}
	} else if (gameKey != 0 && mapKey != 0) {
		target = gameKey;

		if (gameKey != mapKey) {
			if (customized) {
				target = mapKey;
				toGame = true;
			} else {
				toKeymap = true;
			}
		}
	} else if (gameKey != 0) {
		target = gameKey;
		toKeymap = true;
	} else if (mapKey != 0 && customized) {
		target = mapKey;
		toGame = true;
	}

	if (target == 0)
		return;

	if (toGame && target != gameKey) {
		if (isControlKeyDuplicate(profile, index, target)) {
			warning("TopgunEngine_v1_2::reconcileControlKey(): the key %d of the keymapper is already used by another control of the game", target);
			return;
		}

		setControlGameKey(profile, index, target);
		iniChanged = true;
	}

	if (toKeymap && target != mapKey) {
		if (!setControlKeymapKey(profile, index, target, (syncedKey != 0) ? syncedKey : mapKey))
			return;

		configChanged = true;
	}

	if (target != syncedKey) {
		setSyncedControlKey(profile, index, target);
		configChanged = true;
	}
}

void TopgunEngine_v1_2::syncKeymapControls() {
	if (!controlsSupported())
		return;

	bool iniChanged = false;
	bool configChanged = false;

	for (uint32 row = 0; row < _controlProfiles.size(); row++) {
		if (!_controlProfiles[row]->iniSection)
			continue;

		for (uint32 index = 0; index < kNumControls; index++) {
			if ((_controlProfiles[row]->controls & (1 << index)) != 0)
				reconcileControlKey(*_controlProfiles[row], index, iniChanged, configChanged);
		}
	}

	if (iniChanged)
		saveIniFile();

	if (configChanged)
		ConfMan.flushToDisk();
}

void TopgunEngine_v1_2::controlKeyWritten(const char *section, const char *key, int32 vk) {
	uint32 index = 0;

	if (!parseControlKeyName(key, index) || vk <= 0 || vk >= TG_INPUT_V1_2_4_KEY_TABLE_SIZE)
		return;

	for (uint32 row = 0; row < _controlProfiles.size(); row++) {
		const KeymapControlGame &profile = *_controlProfiles[row];

		if (!profile.iniSection || !Common::String(section).equalsIgnoreCase(profile.iniSection))
			continue;

		if ((profile.mirrored && index >= kControlsPerPlayer) || (profile.controls & (1 << index)) == 0)
			return;

		uint16 oldKey = getSyncedControlKey(profile, index);

		if (oldKey == 0)
			oldKey = _keyboardSetKeys[index / kControlsPerPlayer][index % kControlsPerPlayer];

		if (oldKey == vk)
			return;

		if (!setControlKeymapKey(profile, index, (uint16)vk, oldKey))
			return;

		setSyncedControlKey(profile, index, (uint16)vk);
		ConfMan.flushToDisk();
		return;
	}
}

void TopgunEngine_v1_2::adjustMasterVolumeByKey(Common::KeyCode keycode) {
	uint32 volume = audioLib()->audioGetMasterVolume();
	uint32 stepped = stepVolumeLevels5Bit(volume, keycode == Common::KEYCODE_KP_PLUS);

	audioLib()->audioSetMasterVolume(stepped);
}

void TopgunEngine_v1_2::transformPointForDisplayZoom(Common::Point32 &point) {
	point.x = wrapCoordinate(point.x - display()->viewportOrigin().x);
	point.y = wrapCoordinate(point.y - display()->viewportOrigin().y);

	if (_version >= kVersionV2_0_4 && spriteLib()->getSpriteStretchEnabled())
		point = display()->scaleToLogical(point);

	if (_displayZoomActive && _displayZoomMode != 0) {
		int32 mode = signedValue(_displayZoomMode);
		int32 half = mode / 2;
		int32 scaledX = (int32)((uint32)point.x + (uint32)half) / mode;
		int32 scaledY = (int32)((uint32)point.y + (uint32)half) / mode;

		point.x = wrapCoordinate((int32)((uint32)scaledX + (uint32)signedValue(_displayZoomX)));
		point.y = wrapCoordinate((int32)((uint32)scaledY + (uint32)signedValue(_displayZoomY)));
	}
}

bool TopgunEngine_v1_2::postRunScript(int32 script, int32 argument1, int32 argument2) {
	postMessage(kMsgV1_2RunScript, (uint16)script, ((uint32)(uint16)argument2 << 16) | (uint16)argument1);
	return true;
}

int32 TopgunEngine_v1_2::postMouseEventScript(uint16 code) {
	if (_version >= kVersionV2_0)
		return static_cast<TopgunEngine_v1_2_4 *>(this)->runScriptHookWithArg(_mouseEventScript, code);

	byte record[18];

	memset(record, 0, sizeof(record));
	WRITE_LE_UINT16(record + 2, _mouseEventScript);

	if (_version >= kVersionV1_2_3) {
		WRITE_LE_UINT16(record + 6, (uint16)(code - ((_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS)));
		record[5] = 1;

		int32 saved = _scriptResult;
		_scriptResult = 0;
		o_callScript(record);

		uint16 result = _scriptResult;
		_scriptResult = saved;
		return result;
	}

	record[4] = 1;
	WRITE_LE_UINT16(record + 5, (uint16)(code - TG_HOST_V1_2_LITERAL_BIAS));

	o_callScript(record);
	return 0;
}

void TopgunEngine_v1_2::handleMouseButtonMessage(const Message &message) {
	bool left = (message.id == kMsgLButtonDown);
	Common::Point32 point((int16)(message.data & 0xFFFF), (int16)(message.data >> 16));

	if (_version >= kVersionV1_2_4 && _mouseAsStick && _flagActivated && static_cast<TopgunEngine_v1_2_4 *>(this)->mouseAsStickMessage(point, message.id))
		return;

	if (left)
		_leftButtonDown = true;
	else
		_rightButtonDown = true;

	if (_gamePaused)
		return;

	bool wallpaperSelection = true;
	if (_version >= kVersionV1_2_9)
		wallpaperSelection = static_cast<TopgunEngine_v1_2_4 *>(this)->_wallpaperSelectionEnabled;

	if (left && wallpaperSelection && message.shift && message.ctrl) {
		warning("beginRubberBandSelection UNIMPLEMENTED");
	} else if (left && _version >= kVersionV1_2_7_1 && _version <= kVersionV1_2_11 && static_cast<TopgunEngine_v1_2_4 *>(this)->_rubberBandScript != 0) {
		transformPointForDisplayZoom(point);

		_captureDrag = true;
		_rubberBandMode = true;
		static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteRubberBand(true, point.x, point.y, false);

		_captureDragStart = Common::Point((int16)point.x, (int16)point.y);
		_captureDragEnd = _captureDragStart;
		return;
	}

	if (_version >= kVersionV1_2_7_1 && _version <= kVersionV1_2_11 && _rubberBandMode)
		return;

	if (_cursorMode == TG_HOST_V1_2_CURSOR_MODE_BUSY || _cursorMode == TG_HOST_V1_2_CURSOR_MODE_HIDDEN)
		return;

	if (_dragSpriteId != 0)
		return;

	transformPointForDisplayZoom(point);

	if (_version >= kVersionV1_2_3_2) {
		writeVariable(TG_HOST_V1_2_4_VARIABLE_MOUSE_BUTTON, left ? TG_HOST_V1_2_MOUSE_BUTTON_LEFT : TG_HOST_V1_2_MOUSE_BUTTON_RIGHT);
		writeVariable(TG_HOST_V1_2_4_VARIABLE_CLICK_X, wrapValue(point.x));
		writeVariable(TG_HOST_V1_2_4_VARIABLE_CLICK_Y, wrapValue(point.y));
	} else if (_version >= kVersionV1_2_3) {
		writeVariable(TG_HOST_V1_2_3_VARIABLE_MOUSE_BUTTON, left ? TG_HOST_V1_2_MOUSE_BUTTON_LEFT : TG_HOST_V1_2_MOUSE_BUTTON_RIGHT);
		writeVariable(TG_HOST_V1_2_3_VARIABLE_CLICK_X, wrapValue(point.x));
		writeVariable(TG_HOST_V1_2_3_VARIABLE_CLICK_Y, wrapValue(point.y));
	} else {
		writeVariable(TG_HOST_V1_2_VARIABLE_MOUSE_BUTTON, left ? TG_HOST_V1_2_MOUSE_BUTTON_LEFT : TG_HOST_V1_2_MOUSE_BUTTON_RIGHT);
		writeVariable(TG_HOST_V1_2_VARIABLE_CLICK_X, wrapValue(point.x));
		writeVariable(TG_HOST_V1_2_VARIABLE_CLICK_Y, wrapValue(point.y));
	}

	if (_mouseEventScript != 0 && postMouseEventScript(TG_HOST_V1_2_MOUSE_EVENT_DOWN) == 0)
		return;

	int32 script = 0;
	int32 argument = 0;
	int32 clickedId = 0;
	uint16 sprite = spriteLib()->spritePicked(point.x, point.y);

	if (sprite != 0) {
		clickedId = wrapValue(spriteLib()->spriteGetId(sprite));
		int32 index = operandValue(clickedId);

		if (isRecordIndexValid(index, "handleMouseButtonMessage") && _records[index].data) {
			const byte *object = _records[index].data;
			uint16 draggableOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_DRAGGABLE : TG_HOST_V1_2_SPRITE_DATA_DRAGGABLE;
			uint16 dragScriptOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_DRAG_SCRIPT : TG_HOST_V1_2_SPRITE_DATA_DRAG_SCRIPT;
			uint16 disabledOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_DISABLED : TG_HOST_V1_2_SPRITE_DATA_DISABLED;
			uint16 clickScriptOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_CLICK_SCRIPT : TG_HOST_V1_2_SPRITE_DATA_CLICK_SCRIPT;

			if (_version >= kVersionV1_2_7_1) {
				draggableOffset = TG_INPUT_V1_2_7_1_OBJECT_DRAGGABLE;
				dragScriptOffset = TG_INPUT_V1_2_7_1_OBJECT_DRAG_SCRIPT;
				disabledOffset = TG_INPUT_V1_2_7_1_OBJECT_DISABLED;
			}

			if (_version >= kVersionV2_0_2)
				draggableOffset = TG_INPUT_V2_0_2_OBJECT_DRAGGABLE;

			uint16 argumentOffset = TG_INPUT_V1_2_7_1_OBJECT_CLICK_ARGUMENT;

			if (is32Bit()) {
				draggableOffset = TG_INPUT_V2_0_6_OBJECT_DRAGGABLE;
				dragScriptOffset = TG_INPUT_V2_0_6_OBJECT_DRAG_SCRIPT;
				disabledOffset = TG_INPUT_V2_0_6_OBJECT_DISABLED;
				argumentOffset = TG_INPUT_V2_0_6_OBJECT_CLICK_ARGUMENT;
			}

			if (object[draggableOffset] != 0) {
				_dragSpriteId = clickedId;
				_dragStartX = point.x;
				_dragStartY = point.y;
				script = readResourceField(object + dragScriptOffset);
			} else if (object[disabledOffset] == 0) {
				script = readResourceField(object + clickScriptOffset);

				if (_version >= kVersionV1_2_7_1)
					argument = readResourceField(object + argumentOffset);
			}
		}
	}

	if (script == 0) {
		clickedId = 0;

		if (_version >= kVersionV1_2_7_1 && _version < kVersionV2_0)
			clickedId = (uint16)(0 - TG_HOST_V1_2_4_LITERAL_BIAS);
	}

	if (script == 0) {
		int16 region = (int16)_numClickRegions - 1;

		while (region >= 0) {
			const ClickRegion_v1_2 &candidate = _clickRegions[region];

			if (candidate.disabled == 0 && candidate.left <= point.x && candidate.right > point.x && candidate.top <= point.y && candidate.bottom > point.y && candidate.script != 0)
				break;

			region--;
		}

		if (region >= 0) {
			script = _clickRegions[region].script;
			argument = _clickRegions[region].argument;
		}
	}

	if (script != 0)
		postRunScript(script, (_version >= kVersionV1_2_3_1) ? clickedId : 0, argument);
}

void TopgunEngine_v1_2::handleMouseButtonUpMessage(const Message &message) {
	bool left = (message.id == kMsgV1_2LButtonUp);
	Common::Point32 point((int16)(message.data & 0xFFFF), (int16)(message.data >> 16));

	if (_version >= kVersionV1_2_4 && _mouseAsStick && (_flagActivated || _version >= kVersionV1_2_7_1) && static_cast<TopgunEngine_v1_2_4 *>(this)->mouseAsStickMessage(point, message.id))
		return;

	if (left)
		_leftButtonDown = false;
	else
		_rightButtonDown = false;

	if (_gamePaused)
		return;

	if (_version >= kVersionV1_2_7_1 && _version <= kVersionV1_2_11 && _rubberBandMode) {
		if (left && _captureDrag) {
			_rubberBandMode = false;
			_captureDrag = false;
			static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteRubberBand(false, 0, 0, false);
			static_cast<TopgunEngine_v1_2_4 *>(this)->callRubberBandScript();
		} else if (left) {
			warning("endRubberBandSelection UNIMPLEMENTED");
		}

		return;
	}

	if (_mouseEventScript != 0 && postMouseEventScript(TG_HOST_V1_2_MOUSE_EVENT_UP) == 0)
		return;

	if (_dragSpriteId != 0) {
		transformPointForDisplayZoom(point);
		dropDraggedSprite(point.x, point.y);
	}
}

void TopgunEngine_v1_2::handleMouseMoveMessage(const Message &message) {
	Common::Point32 point((int16)(message.data & 0xFFFF), (int16)(message.data >> 16));

	if (_version >= kVersionV1_2_4) {
		if (!_flagActivated)
			return;

		if (_mouseAsStick && static_cast<TopgunEngine_v1_2_4 *>(this)->mouseAsStickMessage(point, message.id))
			return;
	}

	if (_version >= kVersionV1_2_7_1 && _version <= kVersionV1_2_11 && _rubberBandMode) {
		if (_captureDrag) {
			transformPointForDisplayZoom(point);
			static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteRubberBand(true, point.x, point.y, _rightButtonDown);
			_captureDragEnd = Common::Point((int16)point.x, (int16)point.y);
		} else {
			warning("updateRubberBand UNIMPLEMENTED");
		}

		return;
	}

	transformPointForDisplayZoom(point);

	if (_version >= kVersionV1_2_3_2) {
		writeVariable(TG_HOST_V1_2_4_VARIABLE_MOUSE_X, wrapValue(point.x));
		writeVariable(TG_HOST_V1_2_4_VARIABLE_MOUSE_Y, wrapValue(point.y));
	} else if (_version >= kVersionV1_2_3) {
		writeVariable(TG_HOST_V1_2_3_VARIABLE_MOUSE_X, wrapValue(point.x));
		writeVariable(TG_HOST_V1_2_3_VARIABLE_MOUSE_Y, wrapValue(point.y));
	} else {
		writeVariable(TG_HOST_V1_2_VARIABLE_MOUSE_X, wrapValue(point.x));
		writeVariable(TG_HOST_V1_2_VARIABLE_MOUSE_Y, wrapValue(point.y));
	}

	if (_gamePaused)
		return;

	if (_mouseEventScript != 0 && postMouseEventScript(TG_HOST_V1_2_MOUSE_EVENT_MOVE) == 0)
		return;

	if (_version >= kVersionV1_2_9 && _cursorMode == TG_HOST_V1_2_CURSOR_MODE_HIDDEN) {
		if (_version >= kVersionV2_0_3 && _hoverSprite != 0)
			static_cast<TopgunEngine_v1_2_4 *>(this)->postSpriteLeaveScript();

		return;
	}

	if (_dragSpriteId != 0) {
		int32 index = operandValue(_dragSpriteId);

		if (isRecordIndexValid(index, "handleMouseMoveMessage"))
			spriteLib()->spriteOffset(_records[index].handle, wrapCoordinate((int32)((uint32)point.x - (uint32)_dragStartX)), wrapCoordinate((int32)((uint32)point.y - (uint32)_dragStartY)));

		_dragStartX = point.x;
		_dragStartY = point.y;
		return;
	}

	if (_version >= kVersionV1_2_3_2 && _hoverSpriteScript != 0 && static_cast<TopgunEngine_v1_2_4 *>(this)->updateSpriteHoverFromPoint(point.x, point.y) &&
			_version < kVersionV2_0)
		return;

	if (_numHoverRegions != 0)
		updateHoverRegionFromPoint(point.x, point.y);
}

void TopgunEngine_v1_2::dropDraggedSprite(int32 x, int32 y) {
	if (_version >= kVersionV1_2_3_2) {
		writeVariable(TG_HOST_V1_2_4_VARIABLE_DROP_X, wrapValue(x));
		writeVariable(TG_HOST_V1_2_4_VARIABLE_DROP_Y, wrapValue(y));
	} else if (_version >= kVersionV1_2_3) {
		writeVariable(TG_HOST_V1_2_3_VARIABLE_DROP_X, wrapValue(x));
		writeVariable(TG_HOST_V1_2_3_VARIABLE_DROP_Y, wrapValue(y));
	} else {
		writeVariable(TG_HOST_V1_2_VARIABLE_DROP_X, wrapValue(x));
		writeVariable(TG_HOST_V1_2_VARIABLE_DROP_Y, wrapValue(y));
	}

	int32 index = operandValue(_dragSpriteId);

	if (isRecordIndexValid(index, "dropDraggedSprite") && _records[index].data) {
		uint16 dropScriptOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_DROP_SCRIPT : TG_HOST_V1_2_SPRITE_DATA_DROP_SCRIPT;
		if (_version >= kVersionV1_2_7_1)
			dropScriptOffset = TG_INPUT_V1_2_7_1_OBJECT_DROP_SCRIPT;
		if (is32Bit())
			dropScriptOffset = TG_INPUT_V2_0_6_OBJECT_DROP_SCRIPT;

		int32 script = readResourceField(_records[index].data + dropScriptOffset);

		if (script != 0)
			postRunScript(script, (_version >= kVersionV1_2_3_1) ? _dragSpriteId : 0, 0);
	}

	_dragSpriteId = 0;
}

void TopgunEngine_v1_2::handleKeyDownMessage(Common::KeyCode keycode, bool shift, bool ctrl) {
	uint16 key = keyCodeToScriptKey(keycode);

	if (_version >= kVersionV1_2_3_1) {
		if (key == TG_HOST_V1_2_NO_KEY)
			return;

		// F10 arrives as a system key, which the filter of the demo does not see
		if ((_version >= kVersionV1_2_3_2 || keycode != Common::KEYCODE_F10) && callMessageFilter(kMsgKeyDown, key, 0, 0))
			return;
	}

	if (_keyboardRouted && !keyboardRoutedKeyDown(key))
		return;

	if (_version >= kVersionV1_2_1) {
		if (key == TG_INPUT_V1_2_1_VK_PAUSE)
			togglePauseState();

		if (_gamePaused)
			return;
	}

	if (_version < kVersionV1_2_3_1 && (key == TG_HOST_V1_2_VK_ADD || key == TG_HOST_V1_2_VK_SUBTRACT)) {
		adjustMasterVolumeByKey(keycode);
		return;
	}

	if (_version >= kVersionV1_2_7_1 && _version <= kVersionV1_2_11 && _rubberBandMode && key == TG_HOST_V1_2_VK_ESCAPE) {
		if (_captureDrag) {
			_rubberBandMode = false;
			_captureDrag = false;
			static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteRubberBand(false, 0, 0, false);
			static_cast<TopgunEngine_v1_2_4 *>(this)->callRubberBandScript();
		} else {
			warning("endRubberBandSelection UNIMPLEMENTED");
		}

		return;
	}

	if (_version >= kVersionV1_2_3_2 && _keyHookScript != 0 && static_cast<TopgunEngine_v1_2_4 *>(this)->postKeyHookScript(key) == 0)
		return;

	if (_textEditObjectId != 0)
		return;

	uint16 keyTableSize = (_version >= kVersionV1_2_4) ? TG_INPUT_V1_2_4_KEY_TABLE_SIZE : TG_HOST_V1_2_KEY_TABLE_SIZE;

	if (key >= keyTableSize)
		return;

	const KeyEntry_v1_2 &entry = _keyTable[key];
	if (entry.disabled != 0)
		return;

	int32 script;

	if (_version >= kVersionV2_0_2 && shift && ctrl)
		script = entry.ctrlShift;
	else if (shift)
		script = entry.shift;
	else if (ctrl)
		script = entry.ctrl;
	else
		script = entry.plain;

	if (script != 0) {
		if (_version >= kVersionV1_2_12)
			static_cast<TopgunEngine_v1_2_4 *>(this)->runScriptHookWithArg(script, key);
		else
			runScriptResource(script);
	}
}

void TopgunEngine_v1_2::handleCharMessage(uint16 character) {
	if (_gamePaused)
		return;

	uint16 object = getTextObjectFromId(_textEditObjectId);
	if (object == 0)
		return;

	bool changed = false;

	if (character == TG_HOST_V1_2_CHAR_ESCAPE || character == TG_HOST_V1_2_CHAR_RETURN) {
		changed = endTextEdit(object, character == TG_HOST_V1_2_CHAR_ESCAPE);
	} else if (character == TG_HOST_V1_2_CHAR_BACKSPACE) {
		changed = textEditBackspace(object, false);
	} else if (_version == kVersionV1_2_8 && character == '.') {
		// The period has the value of the Delete key code, the original clears the text for both
		changed = textEditBackspace(object, true);
	} else if (character >= TG_HOST_V1_2_CHAR_FIRST_PRINTABLE || (_version >= kVersionV1_2_1 && character == 0x0A)) {
		if (_version < kVersionV1_2_4 || _version >= kVersionV2_0_2 || character != 0x40)
			changed = textEditAppendChar(object, (byte)character);
	}

	if (changed && _textEditObjectId != 0)
		refreshTextObjectBitmap(object);
}

void TopgunEngine_v1_2::handleDeleteKeyMessage() {
	if (_gamePaused)
		return;

	uint16 object = getTextObjectFromId(_textEditObjectId);
	if (object == 0)
		return;

	bool changed = textEditBackspace(object, true);

	if (changed && _textEditObjectId != 0)
		refreshTextObjectBitmap(object);
}

void TopgunEngine_v1_2::handleSysKeyDownAltTab(const Message &message) {
	if (message.param == TG_HOST_V1_2_VK_TAB && !_altTab) {
		_appActive = false;
		_flagActivated = false;

		if (_version >= kVersionV1_2_12)
			static_cast<TopgunEngine_v1_2_4 *>(this)->notifyPluginsFocusChanged(false);

		audioLib()->audioActivate(0);
		_savedCursorMode = _cursorMode;
		_cursorMode = TG_HOST_V1_2_CURSOR_MODE_ARROW;
		applyCursorFromRegister();
	}
}

uint16 TopgunEngine_v1_2::getTextObjectFromId(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "getTextObjectFromId"))
		return 0;

	return _records[index].object;
}

void TopgunEngine_v1_2::o_bindKeyScript(const byte *record) {
	int32 key = readResourceField(record + 2);
	if (_version >= kVersionV1_2_8)
		key = operandValue(key);

	uint16 keyTableSize = (_version >= kVersionV1_2_4) ? TG_INPUT_V1_2_4_KEY_TABLE_SIZE : TG_HOST_V1_2_KEY_TABLE_SIZE;
	uint16 first = 0;
	uint16 last = keyTableSize - 1;

	if (key != 0) {
		if ((uint32)key >= keyTableSize) {
			warning("TopgunEngine_v1_2::o_bindKeyScript(): key %d is out of range", key);
			return;
		}

		first = (uint16)key;
		last = (uint16)key;
	}

	uint16 scriptOffset = 2 + scriptFieldSize();
	uint16 flagsOffset = 8;
	if (is32Bit())
		flagsOffset = 0x0C;

	bool ctrlShiftFlag = false;
	bool ctrlFlag;
	bool shiftFlag;
	bool enableFlag;
	bool disableFlag;
	bool keyUpFlag;

	if (_version >= kVersionV2_0_2) {
		ctrlShiftFlag = (record[flagsOffset] != 0 && record[flagsOffset + 1] != 0);
		ctrlFlag = (record[flagsOffset] != 0);
		shiftFlag = (record[flagsOffset + 1] != 0);
		enableFlag = (record[flagsOffset + 2] != 0);
		disableFlag = (record[flagsOffset + 3] != 0);
		keyUpFlag = (record[flagsOffset + 4] != 0);
	} else if (_version >= kVersionV2_0) {
		ctrlFlag = ((record[6] & TG_SCRIPT_V2_0_KEY_CTRL) != 0);
		shiftFlag = ((record[6] & TG_SCRIPT_V2_0_KEY_SHIFT) != 0);
		enableFlag = ((record[6] & TG_SCRIPT_V2_0_KEY_ENABLE) != 0);
		disableFlag = ((record[6] & TG_SCRIPT_V2_0_KEY_DISABLE) != 0);
		keyUpFlag = ((record[6] & TG_SCRIPT_V2_0_KEY_UP) != 0);
	} else {
		ctrlFlag = (record[6] != 0);
		shiftFlag = (record[7] != 0);
		enableFlag = (record[8] != 0);
		disableFlag = (record[9] != 0);
		keyUpFlag = (_version >= kVersionV1_2_2 && record[0x0A] != 0);
	}

	for (uint16 i = first; i <= last; i++) {
		KeyEntry_v1_2 &entry = _keyTable[i];

		if (enableFlag) {
			entry.disabled = 0;
		} else if (disableFlag) {
			entry.disabled = 1;
		} else {
			if (ctrlShiftFlag)
				entry.ctrlShift = readResourceField(record + scriptOffset);
			else if (ctrlFlag)
				entry.ctrl = readResourceField(record + scriptOffset);
			else if (shiftFlag)
				entry.shift = readResourceField(record + scriptOffset);
			else if (keyUpFlag)
				entry.keyUp = readResourceField(record + scriptOffset);
			else
				entry.plain = readResourceField(record + scriptOffset);

			entry.disabled = 0;
		}
	}
}

bool TopgunEngine_v1_2::o_setClickScript(const byte *record) {
	byte allFlag = record[0x0E];
	byte enableFlag = record[0x0F];
	byte disableFlag = record[0x10];

	if (_version >= kVersionV1_2_7_1) {
		allFlag = record[0x10];
		enableFlag = record[0x11];
		disableFlag = record[0x12];
	}

	if (_version >= kVersionV2_0 && _version < kVersionV2_0_2) {
		allFlag = record[0x10] & TG_SCRIPT_V2_0_CLICK_ALL;
		enableFlag = record[0x10] & TG_SCRIPT_V2_0_CLICK_ENABLE;
		disableFlag = record[0x10] & TG_SCRIPT_V2_0_CLICK_DISABLE;
	}

	uint16 scriptOffset = 2 + scriptFieldSize();

	if (is32Bit()) {
		allFlag = record[0x1E];
		enableFlag = record[0x1F];
		disableFlag = record[0x20];
	}

	if (allFlag != 0) {
		if (enableFlag != 0)
			setAllClickRegionsAndSpriteObjectsEnabled(0);
		else if (disableFlag != 0)
			setAllClickRegionsAndSpriteObjectsEnabled(1);
		else
			setAllSpriteObjectsCursor(readResourceField(record + scriptOffset));

		return true;
	}

	int32 id = readResourceField(record + 2);

	if (id == 0) {
		addOrUpdateClickRegion(record);
		return true;
	}

	ensureResourceDataLoaded(id);

	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "o_setClickScript") || !_records[index].data) {
		warning("TopgunEngine_v1_2::o_setClickScript(): the sprite %d has no data", index);
		return true;
	}

	byte *object = _records[index].data;
	uint16 disabledOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_DISABLED : TG_HOST_V1_2_SPRITE_DATA_DISABLED;
	uint16 clickScriptOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_CLICK_SCRIPT : TG_HOST_V1_2_SPRITE_DATA_CLICK_SCRIPT;

	if (_version >= kVersionV1_2_7_1) {
		disabledOffset = TG_INPUT_V1_2_7_1_OBJECT_DISABLED;

		uint16 argumentOffset = 0x0E;
		uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;

		if (_version >= kVersionV2_0) {
			argumentOffset = 6;
			literalBias = 0;
		}

		uint16 objectArgumentOffset = TG_INPUT_V1_2_7_1_OBJECT_CLICK_ARGUMENT;
		if (is32Bit()) {
			argumentOffset = 0x0A;
			disabledOffset = TG_INPUT_V2_0_6_OBJECT_DISABLED;
			objectArgumentOffset = TG_INPUT_V2_0_6_OBJECT_CLICK_ARGUMENT;
		}

		if (readResourceField(record + argumentOffset) != 0)
			writeResourceField(object + objectArgumentOffset, wrapValue(operandValue(readResourceField(record + argumentOffset)) - literalBias));
		else
			writeResourceField(object + objectArgumentOffset, 0);
	}

	object[disabledOffset] = 0;

	if (disableFlag != 0)
		object[disabledOffset] = 1;
	else if (enableFlag != 0)
		object[disabledOffset] = 0;
	else
		writeResourceField(object + clickScriptOffset, readResourceField(record + scriptOffset));

	return true;
}

void TopgunEngine_v1_2::addOrUpdateClickRegion(const byte *record) {
	uint16 rectOffset = 6;
	uint16 argumentOffset = 0x0E;
	uint16 literalBias = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;

	if (_version >= kVersionV2_0) {
		rectOffset = 8;
		argumentOffset = 6;
		literalBias = 0;
	}

	if (is32Bit()) {
		rectOffset = 0x0E;
		argumentOffset = 0x0A;
	}

	uint16 scriptOffset = 2 + scriptFieldSize();
	int32 left = signedValue(operandValue(readResourceField(record + rectOffset)));
	int32 top = signedValue(operandValue(readResourceField(record + rectOffset + scriptFieldSize())));
	int32 right = signedValue(operandValue(readResourceField(record + rectOffset + 2 * scriptFieldSize())));
	int32 bottom = signedValue(operandValue(readResourceField(record + rectOffset + 3 * scriptFieldSize())));
	uint16 index = 0;

	if (_numClickRegions != 0) {
		do {
			const ClickRegion_v1_2 &region = _clickRegions[index];

			if (region.left == left && region.top == top && region.right == right && region.bottom == bottom)
				break;

			index++;
		} while (index < _numClickRegions);
	}

	if (_numClickRegions <= index) {
		if (!appendClickRegion())
			return;

		index = _numClickRegions - 1;
	}

	ClickRegion_v1_2 &region = _clickRegions[index];
	byte enableFlag = record[0x0F];
	byte disableFlag = record[0x10];

	if (_version >= kVersionV1_2_7_1) {
		enableFlag = record[0x11];
		disableFlag = record[0x12];
	}

	if (_version >= kVersionV2_0 && _version < kVersionV2_0_2) {
		enableFlag = record[0x10] & TG_SCRIPT_V2_0_CLICK_ENABLE;
		disableFlag = record[0x10] & TG_SCRIPT_V2_0_CLICK_DISABLE;
	}

	if (is32Bit()) {
		enableFlag = record[0x1F];
		disableFlag = record[0x20];
	}

	if (disableFlag != 0) {
		region.disabled = 1;
	} else if (enableFlag != 0) {
		region.disabled = 0;
	} else if (_version >= kVersionV1_2_12 && readResourceField(record + scriptOffset) == 0) {
		_numClickRegions--;

		for (uint16 i = index; i < _numClickRegions; i++)
			_clickRegions[i] = _clickRegions[i + 1];
	} else {
		region.left = left;
		region.top = top;
		region.right = right;
		region.bottom = bottom;
		region.script = readResourceField(record + scriptOffset);

		if (_version >= kVersionV1_2_3 && region.script != 0)
			region.script = wrapValue(operandValue(region.script) - literalBias);

		if (_version >= kVersionV1_2_7_1) {
			region.argument = readResourceField(record + argumentOffset);

			if (region.argument != 0)
				region.argument = wrapValue(operandValue(region.argument) - literalBias);
		}

		region.disabled = 0;
	}
}

bool TopgunEngine_v1_2::appendClickRegion() {
	uint16 maxRegions = TG_HOST_V1_2_MAX_CLICK_REGIONS;
	if (_version >= kVersionV1_2_7_1)
		maxRegions = TG_INPUT_V1_2_7_1_MAX_CLICK_REGIONS;
	else if (_version >= kVersionV1_2_6)
		maxRegions = TG_INPUT_V1_2_6_MAX_CLICK_REGIONS;
	else if (_version >= kVersionV1_2_4)
		maxRegions = TG_INPUT_V1_2_4_MAX_CLICK_REGIONS;

	if (is32Bit())
		maxRegions = TG_INPUT_V2_0_6_MAX_CLICK_REGIONS;

	if (_numClickRegions >= maxRegions)
		return false;

	if (_numClickRegions >= _clickRegions.size())
		_clickRegions.push_back(ClickRegion_v1_2());
	else if (_version >= kVersionV1_2_4)
		_clickRegions[_numClickRegions] = ClickRegion_v1_2();

	_numClickRegions++;
	return true;
}

void TopgunEngine_v1_2::setAllSpriteObjectsCursor(int32 value) {
	if (value == 0) {
		_numClickRegions = 0;
	} else {
		for (uint16 i = 0; i < _numClickRegions; i++) {
			_clickRegions[i].script = value;
			_clickRegions[i].disabled = 0;
		}
	}

	if (!_records)
		return;

	uint16 spriteType = kResV1_2Sprite;
	if (_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;
	else if (_version >= kVersionV1_2_3_1)
		spriteType = kResV1_2_4Sprite;
	else if (_version >= kVersionV1_2_3)
		spriteType = kResV1_2_3Sprite;
	uint16 clickScriptOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_CLICK_SCRIPT : TG_HOST_V1_2_SPRITE_DATA_CLICK_SCRIPT;

	for (int32 i = 0; i < _numResources; i++) {
		if (resourceLib()->resGetType(_file, i) == spriteType && _records[i].data)
			writeResourceField(_records[i].data + clickScriptOffset, value);
	}
}

void TopgunEngine_v1_2::setAllClickRegionsAndSpriteObjectsEnabled(byte disabled) {
	for (uint16 i = 0; i < _numClickRegions; i++)
		_clickRegions[i].disabled = disabled;

	if (!_records)
		return;

	uint16 spriteType = kResV1_2Sprite;
	if (_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;
	else if (_version >= kVersionV1_2_3_1)
		spriteType = kResV1_2_4Sprite;
	else if (_version >= kVersionV1_2_3)
		spriteType = kResV1_2_3Sprite;
	uint16 disabledOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_DISABLED : TG_HOST_V1_2_SPRITE_DATA_DISABLED;
	if (_version >= kVersionV1_2_7_1)
		disabledOffset = TG_INPUT_V1_2_7_1_OBJECT_DISABLED;
	if (is32Bit())
		disabledOffset = TG_INPUT_V2_0_6_OBJECT_DISABLED;

	for (int32 i = 0; i < _numResources; i++) {
		if (resourceLib()->resGetType(_file, i) == spriteType && _records[i].data)
			_records[i].data[disabledOffset] = disabled;
	}
}

bool TopgunEngine_v1_2::o_setSpriteObjectProperties(const byte *record) {
	int32 id = readResourceField(record + 2);

	ensureResourceDataLoaded(id);

	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "o_setSpriteObjectProperties") || !_records[index].data) {
		warning("TopgunEngine_v1_2::o_setSpriteObjectProperties(): the sprite %d has no data", index);
		return true;
	}

	byte *object = _records[index].data;
	uint16 dropScriptOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_DROP_SCRIPT : TG_HOST_V1_2_SPRITE_DATA_DROP_SCRIPT;
	uint16 dragScriptOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_DRAG_SCRIPT : TG_HOST_V1_2_SPRITE_DATA_DRAG_SCRIPT;
	uint16 draggableOffset = (_version >= kVersionV1_2_3_1) ? TG_INPUT_V1_2_4_OBJECT_DRAGGABLE : TG_HOST_V1_2_SPRITE_DATA_DRAGGABLE;

	if (_version >= kVersionV1_2_7_1) {
		dropScriptOffset = TG_INPUT_V1_2_7_1_OBJECT_DROP_SCRIPT;
		dragScriptOffset = TG_INPUT_V1_2_7_1_OBJECT_DRAG_SCRIPT;
		draggableOffset = TG_INPUT_V1_2_7_1_OBJECT_DRAGGABLE;
	}

	if (_version >= kVersionV2_0_2)
		draggableOffset = TG_INPUT_V2_0_2_OBJECT_DRAGGABLE;

	if (is32Bit()) {
		dropScriptOffset = TG_INPUT_V2_0_6_OBJECT_DROP_SCRIPT;
		dragScriptOffset = TG_INPUT_V2_0_6_OBJECT_DRAG_SCRIPT;
		draggableOffset = TG_INPUT_V2_0_6_OBJECT_DRAGGABLE;
	}

	byte releaseFlag = record[2 + 3 * scriptFieldSize()];

	writeResourceField(object + dropScriptOffset, readResourceField(record + 2 + 2 * scriptFieldSize()));
	writeResourceField(object + dragScriptOffset, readResourceField(record + 2 + scriptFieldSize()));
	object[draggableOffset] = (releaseFlag == 0) ? 1 : 0;

	if (_dragSpriteId == id && releaseFlag != 0) {
		Common::Point cursor = g_system->getEventManager()->getMousePos();

		dropDraggedSprite(cursor.x, cursor.y);
	}

	return true;
}

bool TopgunEngine_v1_2::o_setHoverRegion(const byte *record) {
	byte clearFlag = record[0x0E];
	if (_version >= kVersionV1_2_9)
		clearFlag = record[0x14];
	else if (_version >= kVersionV1_2_7_1)
		clearFlag = record[0x12];

	if (_version >= kVersionV2_0 && _version < kVersionV2_0_2)
		clearFlag &= TG_SCRIPT_V2_0_HOVER_CLEAR;

	if (is32Bit())
		clearFlag = record[0x26];

	if (_version >= kVersionV1_2_3 && clearFlag != 0) {
		if (_version >= kVersionV1_2_3_2)
			_hoverRegionCurrent = 0;

		_numHoverRegions = 0;
		return true;
	}

	if (readResourceField(record + 2 + 4 * scriptFieldSize()) == 0)
		return removeHoverRegion(record);

	return addHoverRegion(record);
}

bool TopgunEngine_v1_2::addHoverRegion(const byte *record) {
	uint16 fieldSize = scriptFieldSize();
	int32 left = signedValue(operandValue(readResourceField(record + 2)));
	int32 top = signedValue(operandValue(readResourceField(record + 2 + fieldSize)));
	int32 right = signedValue(operandValue(readResourceField(record + 2 + 2 * fieldSize)));
	int32 bottom = signedValue(operandValue(readResourceField(record + 2 + 3 * fieldSize)));
	int32 sprite = 0;
	uint16 index = 0;

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	if (_version >= kVersionV1_2_9 && readResourceField(record + 2 + 8 * fieldSize) != 0)
		sprite = wrapValue(operandValue(readResourceField(record + 2 + 8 * fieldSize)) - literalBias);

	if (_numHoverRegions != 0) {
		do {
			const HoverRegion_v1_2 &region = _hoverRegions[index];

			if (sprite != 0) {
				if (region.sprite == sprite)
					break;
			} else if (region.left == left && region.top == top && region.right == right && region.bottom == bottom) {
				break;
			}

			index++;
		} while (index < _numHoverRegions);
	}

	if (_numHoverRegions <= index) {
		uint16 maxRegions = TG_HOST_V1_2_MAX_HOVER_REGIONS;
		if (_version >= kVersionV1_2_12)
			maxRegions = TG_HOST_V1_2_12_MAX_HOVER_REGIONS;

		if (_numHoverRegions >= maxRegions)
			return false;

		index = _numHoverRegions;
		_numHoverRegions++;
	}

	HoverRegion_v1_2 &region = _hoverRegions[index];

	region.left = left;
	region.top = top;
	region.right = right;
	region.bottom = bottom;

	if (_version >= kVersionV1_2_7_1) {
		int32 enterScript = readResourceField(record + 2 + 4 * fieldSize);
		int32 enterArgument = readResourceField(record + 2 + 5 * fieldSize);
		int32 leaveScript = readResourceField(record + 2 + 6 * fieldSize);
		int32 leaveArgument = readResourceField(record + 2 + 7 * fieldSize);

		region.enterScript = (enterScript != 0) ? wrapValue(operandValue(enterScript) - literalBias) : 0;
		region.enterArgument = (enterArgument != 0) ? wrapValue(operandValue(enterArgument) - literalBias) : 0;
		region.leaveScript = (leaveScript != 0) ? wrapValue(operandValue(leaveScript) - literalBias) : 0;
		region.leaveArgument = (leaveArgument != 0) ? wrapValue(operandValue(leaveArgument) - literalBias) : 0;
		region.sprite = sprite;
	} else {
		region.enterScript = READ_LE_UINT16(record + 0x0A);
		region.leaveScript = READ_LE_UINT16(record + 0x0C);

		if (_version >= kVersionV1_2_3) {
			uint16 bias = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;

			if (region.enterScript != 0)
				region.enterScript = (uint16)(operandValue(region.enterScript) - bias);

			if (region.leaveScript != 0)
				region.leaveScript = (uint16)(operandValue(region.leaveScript) - bias);
		}
	}

	Common::Point32 cursor = g_system->getEventManager()->getMousePos();
	transformPointForDisplayZoom(cursor);

	if (_version >= kVersionV1_2_9 || (region.left <= cursor.x && region.right > cursor.x && region.top <= cursor.y && region.bottom > cursor.y))
		updateHoverRegionFromPoint(cursor.x, cursor.y);

	return true;
}

bool TopgunEngine_v1_2::removeHoverRegion(const byte *record) {
	uint16 fieldSize = scriptFieldSize();
	int32 left = signedValue(operandValue(readResourceField(record + 2)));
	int32 top = signedValue(operandValue(readResourceField(record + 2 + fieldSize)));
	int32 right = signedValue(operandValue(readResourceField(record + 2 + 2 * fieldSize)));
	int32 bottom = signedValue(operandValue(readResourceField(record + 2 + 3 * fieldSize)));
	int32 sprite = 0;
	uint16 index = 0;

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	if (_version >= kVersionV1_2_9 && readResourceField(record + 2 + 8 * fieldSize) != 0)
		sprite = wrapValue(operandValue(readResourceField(record + 2 + 8 * fieldSize)) - literalBias);

	if (_numHoverRegions != 0) {
		do {
			const HoverRegion_v1_2 &region = _hoverRegions[index];

			if (sprite != 0) {
				if (region.sprite == sprite)
					break;
			} else if (region.left == left && region.top == top && region.right == right && region.bottom == bottom) {
				break;
			}

			index++;
		} while (index < _numHoverRegions);
	}

	if (_numHoverRegions > index) {
		_numHoverRegions--;

		for (uint16 i = index; i < _numHoverRegions; i++)
			_hoverRegions[i] = _hoverRegions[i + 1];

		if (_hoverRegionCurrent != 0) {
			uint16 current = _hoverRegionCurrent - 1;

			if (current == index)
				_hoverRegionCurrent = 0;
			else if (current > index)
				_hoverRegionCurrent--;
		}
	}

	return true;
}

void TopgunEngine_v1_2::updateHoverRegionFromPoint(int32 x, int32 y) {
	int16 found = (int16)_numHoverRegions - 1;

	while (found >= 0) {
		const HoverRegion_v1_2 &region = _hoverRegions[found];

		if (_version >= kVersionV1_2_9 && region.sprite != 0) {
			int32 index = operandValue(region.sprite);

			if (isRecordIndexValid(index, "updateHoverRegionFromPoint") && _records[index].handle != 0 && spriteLib()->spriteIsPicked(_records[index].handle, x, y))
				break;
		} else if (region.left <= x && region.right > x && region.top <= y && region.bottom > y) {
			break;
		}

		found--;
	}

	uint16 leaveArgument = 0;
	uint16 enterArgument = 0;

	if (_version >= kVersionV2_0) {
		leaveArgument = 0;
		enterArgument = 1;
	} else if (_version >= kVersionV1_2_3_2) {
		leaveArgument = (uint16)(0 - TG_HOST_V1_2_4_LITERAL_BIAS);
		enterArgument = (uint16)(1 - TG_HOST_V1_2_4_LITERAL_BIAS);
	} else if (_version >= kVersionV1_2_3_1) {
		leaveArgument = (uint16)(0 - TG_HOST_V1_2_LITERAL_BIAS);
		enterArgument = (uint16)(1 - TG_HOST_V1_2_LITERAL_BIAS);
	}

	int16 current = (int16)_hoverRegionCurrent - 1;

	if (current != found) {
		if (current >= 0) {
			int32 script = _hoverRegions[current].leaveScript;

			if (script != 0 && !postRunScript(script, leaveArgument, _hoverRegions[current].leaveArgument))
				return;
		}

		_hoverRegionCurrent = 0;
	}

	if (found < 0 || current == found)
		return;

	int32 script = _hoverRegions[found].enterScript;

	if (script != 0 && !postRunScript(script, enterArgument, _hoverRegions[found].enterArgument))
		return;

	_hoverRegionCurrent = (uint16)(found + 1);
}

void TopgunEngine_v1_2::handleKeyUpMessage(Common::KeyCode keycode) {
	uint16 key = keyCodeToScriptKey(keycode);

	if (_version >= kVersionV1_2_3_1) {
		if (key == TG_HOST_V1_2_NO_KEY)
			return;

		if (callMessageFilter(kMsgV1_2_4KeyUp, key, 0, 0))
			return;
	}

	if (_keyboardRouted && !keyboardRoutedKeyUp(key))
		return;

	if (_version >= kVersionV1_2_3_1 && _gamePaused)
		return;

	uint16 keyTableSize = (_version >= kVersionV1_2_4) ? TG_INPUT_V1_2_4_KEY_TABLE_SIZE : TG_HOST_V1_2_KEY_TABLE_SIZE;

	if (key >= keyTableSize)
		return;

	int32 script = _keyTable[key].keyUp;

	if (script != 0) {
		if (_version >= kVersionV1_2_12)
			static_cast<TopgunEngine_v1_2_4 *>(this)->runScriptHookWithArg(script, key);
		else
			runScriptResource(script);
	}
}

void TopgunEngine_v1_2::togglePauseState() {
	if (_version < kVersionV1_2_2)
		audioLib()->audioStopAllWaves(nullptr);
	else if (_version < kVersionV1_2_4)
		audioLib()->audioPause(_gamePaused ? 0 : 1);

	if (_pauseScript != 0) {
		int32 hookResult;

		if (_version >= kVersionV2_0) {
			hookResult = static_cast<TopgunEngine_v1_2_4 *>(this)->runScriptHookWithArg(_pauseScript, _gamePaused ? 0 : 1);
		} else {
			byte record[18];

			memset(record, 0, sizeof(record));
			WRITE_LE_UINT16(record + 2, _pauseScript);

			if (_version >= kVersionV1_2_3) {
				record[5] = 1;
				WRITE_LE_UINT16(record + 6, (uint16)((_gamePaused ? 0 : 1) - ((_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS)));
			} else {
				record[4] = 1;
				WRITE_LE_UINT16(record + 5, (uint16)((_gamePaused ? 0 : 1) - TG_HOST_V1_2_LITERAL_BIAS));
			}

			int32 savedResult = _scriptResult;

			if (_version >= kVersionV1_2_7)
				_scriptResult = 0;

			o_callScript(record);

			hookResult = _scriptResult;

			if (_version >= kVersionV1_2_12)
				_scriptResult = savedResult;
		}

		if (_version >= kVersionV1_2_7 && hookResult != 0)
			return;

		spriteLib()->spriteAnimate();
	} else if (_version >= kVersionV1_2_4) {
		audioLib()->audioPause(_gamePaused ? 0 : 1);
	}

	_gamePaused = !_gamePaused;

	if (_version >= kVersionV1_2_12)
		static_cast<TopgunEngine_v1_2_4 *>(this)->notifyServicePause(_gamePaused);

	if (_version >= kVersionV1_2_7)
		static_cast<TopgunEngine_v1_2_4 *>(this)->releaseOrRestoreDeviceGroups(_gamePaused);
}

int32 TopgunEngine_v1_2_4::postKeyHookScript(uint16 vk) {
	if (_version >= kVersionV2_0)
		return runScriptHookWithArg(_keyHookScript, vk);

	byte record[18];

	memset(record, 0, sizeof(record));
	WRITE_LE_UINT16(record + 2, _keyHookScript);
	WRITE_LE_UINT16(record + 6, (uint16)(vk - TG_HOST_V1_2_4_LITERAL_BIAS));
	record[5] = 1;

	int32 saved = _scriptResult;
	_scriptResult = 0;
	o_callScript(record);

	uint16 result = _scriptResult;
	_scriptResult = saved;
	return result;
}

int32 TopgunEngine_v1_2_4::runScriptHookWithArg(int32 script, int32 argument) {
	byte record[TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE];

	memset(record, 0, sizeof(record));
	writeResourceField(record + 2, script);

	if (_version >= kVersionV2_0) {
		writeResourceField(record + callHeaderSize(), argument);
		record[callCountOffset()] = 1;
	} else {
		WRITE_LE_UINT16(record + 6, (uint16)(argument - TG_HOST_V1_2_4_LITERAL_BIAS));
		record[5] = 1;
	}

	int32 saved = _scriptResult;
	_scriptResult = 0;

	if (_version >= kVersionV2_0)
		static_cast<TopgunEngine_v2_0 *>(this)->callScriptWithArguments(record);
	else
		o_callScript(record);

	int32 result = _scriptResult;
	_scriptResult = saved;
	return result;
}

bool TopgunEngine_v1_2_4::postRunScript(int32 script, int32 argument1, int32 argument2) {
	return enqueuePostedScriptRun(script, argument1, argument2);
}

void TopgunEngine_v1_2_4::cancelMouseCapture() {
	if (!_captureDrag)
		return;

	_rubberBandMode = false;
	_captureDrag = false;
	spriteLib()->spriteRubberBand(false, 0, 0, false);
}

void TopgunEngine_v1_2_4::callRubberBandScript() {
	byte record[18];

	memset(record, 0, sizeof(record));
	WRITE_LE_UINT16(record + 2, _rubberBandScript);
	WRITE_LE_UINT16(record + 6, (uint16)(_captureDragStart.x - TG_HOST_V1_2_4_LITERAL_BIAS));
	WRITE_LE_UINT16(record + 8, (uint16)(_captureDragStart.y - TG_HOST_V1_2_4_LITERAL_BIAS));
	WRITE_LE_UINT16(record + 10, (uint16)(_captureDragEnd.x - TG_HOST_V1_2_4_LITERAL_BIAS));
	WRITE_LE_UINT16(record + 12, (uint16)(_captureDragEnd.y - TG_HOST_V1_2_4_LITERAL_BIAS));
	record[5] = 4;

	int32 saved = _scriptResult;
	_scriptResult = 0;
	o_callScript(record);
	_scriptResult = saved;
}

void TopgunEngine_v1_2_4::idleRearm() {
	uint32 start = getEngineMillis();
	if (_version >= kVersionV2_0_5)
		start = _lastInputTime;

	_idleDeadline = start + _idleDelay;
}

void TopgunEngine_v1_2_4::idleCheck() {
	if (_idleScript == 0)
		return;

	if (getEngineMillis() < _idleDeadline)
		return;

	enqueuePostedScriptRun(_idleScript, 0, 0);
	_idleScript = 0;
}

bool TopgunEngine_v1_2_4::updateSpriteHoverFromPoint(int32 x, int32 y) {
	uint16 sprite = spriteLib()->spritePicked(x, y);

	if (sprite == 0) {
		if (_hoverSprite != 0)
			postSpriteLeaveScript();

		return false;
	}

	int32 id = wrapValue(spriteLib()->spriteGetId(sprite));

	if (_hoverSprite == id)
		return true;

	if (_hoverSprite != 0)
		postSpriteLeaveScript();

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	if (_version < kVersionV1_2_4) {
		byte record[18];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record + 2, _hoverSpriteScript);
		WRITE_LE_UINT16(record + 6, id);
		WRITE_LE_UINT16(record + 8, (uint16)(1 - TG_HOST_V1_2_4_LITERAL_BIAS));
		record[5] = 2;
		o_callScript(record);
		_hoverSprite = id;
	} else {
		_hoverSprite = id;
		enqueuePostedScriptRun(_hoverSpriteScript, id, (uint16)(1 - literalBias));
	}

	return true;
}

void TopgunEngine_v1_2_4::postSpriteLeaveScript() {
	if (_version < kVersionV1_2_4) {
		byte record[18];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record + 2, _hoverSpriteScript);
		WRITE_LE_UINT16(record + 6, _hoverSprite);
		WRITE_LE_UINT16(record + 8, (uint16)(0 - TG_HOST_V1_2_4_LITERAL_BIAS));
		record[5] = 2;
		o_callScript(record);
	} else {
		uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
		if (_version >= kVersionV2_0)
			literalBias = 0;

		enqueuePostedScriptRun(_hoverSpriteScript, _hoverSprite, (uint16)(0 - literalBias));
	}

	_hoverSprite = 0;
}

void TopgunEngine_v1_2_4::refreshHoverAtCursor() {
	if (_cursorMode == TG_HOST_V1_2_CURSOR_MODE_HIDDEN) {
		if (_hoverSprite != 0)
			postSpriteLeaveScript();

		return;
	}

	Common::Point32 cursor = g_system->getEventManager()->getMousePos();
	transformPointForDisplayZoom(cursor);

	if (_hoverSpriteScript != 0)
		updateSpriteHoverFromPoint(cursor.x, cursor.y);

	if (_numHoverRegions != 0)
		updateHoverRegionFromPoint(cursor.x, cursor.y);
}

void TopgunEngine_v1_2_4::o_getKeyState(const byte *record) {
	int32 key = readResourceField(record + 2 + scriptFieldSize());

	if (_version >= kVersionV1_2_8) {
		key = operandValue(key);

		if ((uint32)key >= TG_HOST_V1_2_KEY_STATE_SIZE)
			return;
	}

	writeVariable(readResourceField(record + 2), builtinGetKeyState((uint16)key));
}

void TopgunEngine_v1_2_4::o_setMouseEventScript(const byte *record) {
	int32 script = readResourceField(record + 2);

	if (_version >= kVersionV1_2_9 && _version < kVersionV2_0 && script != 0)
		script = (uint16)(operandValue(script) - TG_HOST_V1_2_4_LITERAL_BIAS);

	_mouseEventScript = script;
}

void TopgunEngine_v1_2::o_setJoystickScript(const byte *record) {
	int32 index = readResourceField(record + 2);

	if ((uint32)index >= TG_JOYSTICK_V1_2_1_NUM_SCRIPTS) {
		warning("TopgunEngine_v1_2::o_setJoystickScript(): slot %d is out of range", index);
		return;
	}

	_joystickScripts[index] = readResourceField(record + 2 + scriptFieldSize());
}

uint16 TopgunEngine_v1_2_4::builtinGetKeyState(int32 vk) {
	if ((uint32)vk < TG_HOST_V1_2_KEY_STATE_SIZE && _keyStates[vk])
		return 1;

	return 0;
}

uint16 TopgunEngine_v1_2_4::builtinSetDraggedSpriteId(int32 id) {
	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	int32 raw = wrapValue(id - literalBias);
	uint16 spriteType = kResV1_2_4Sprite;
	if (_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;

	if (!isResourceObjectLoaded(raw, spriteType))
		return 0;

	_dragSpriteId = raw;

	if (_version >= kVersionV2_0) {
		_dragStartX = signedValue(readVariable(TG_HOST_V1_2_4_VARIABLE_MOUSE_X));
		_dragStartY = signedValue(readVariable(TG_HOST_V1_2_4_VARIABLE_MOUSE_Y));
	}

	return 1;
}

int32 TopgunEngine_v1_2_4::builtinSetKeyHookScript(int32 script) {
	int32 previous = _keyHookScript;

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	script = wrapValue(script);
	_keyHookScript = script != 0 ? wrapValue(script - literalBias) : 0;
	return operandValue(previous);
}

int32 TopgunEngine_v1_2_4::builtinSetSpriteHoverScript(int32 script) {
	script = wrapValue(script);

	int32 previous = _hoverSpriteScript;
	uint16 scriptType = kResV1_2_4Script;
	if (_version >= kVersionV2_0_1)
		scriptType = kResV2_0_1Script;
	else if (_version >= kVersionV1_2_12)
		scriptType = kResV1_2_12Script;
	else if (_version >= kVersionV1_2_6)
		scriptType = kResV1_2_6Script;

	if (script == 0 || resourceLib()->resGetType(_file, script) == scriptType) {
		if (_hoverSpriteScript != 0 && _hoverSprite != 0)
			postSpriteLeaveScript();

		uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
		if (_version >= kVersionV2_0)
			literalBias = 0;

		_hoverSpriteScript = script != 0 ? wrapValue(script - literalBias) : 0;

		if (script != 0) {
			Common::Point32 cursor = g_system->getEventManager()->getMousePos();

			transformPointForDisplayZoom(cursor);
			updateSpriteHoverFromPoint(cursor.x, cursor.y);
		}
	}

	return operandValue(previous);
}

int32 TopgunEngine_v1_2_4::builtinGetMouseEventScript() {
	return operandValue(_mouseEventScript);
}

uint16 TopgunEngine_v1_2_4::builtinSetJoystickDistanceMode(int32 value) {
	_joystickDirectionFlag = (value != 0);
	return 110;
}

uint16 TopgunEngine_v1_2_4::builtinSetJoystickButtonOffsetMode(int32 value) {
	_joystickButtonFlag = (value != 0);
	return 130;
}

static const byte kDeviceCodes[TG_DEVICE_V1_2_3_CODE_TABLE_SIZE] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x07, 0x06, 0x08, 0x0A, 0x09, 0x0C, 0x0B, 0x00, 0x00, 0x07,
	0x06, 0x03, 0x0A, 0x09, 0x05, 0x0C, 0x0B, 0xFE, 0x01, 0xFD, 0x02, 0xFB, 0x04, 0xF7, 0x08, 0x00
};

static const byte kDirectionCodes[16] = {
	0x00, 0x03, 0x05, 0x88, 0x07, 0x0A, 0x0C, 0x88, 0x06, 0x09, 0x0B, 0x88, 0x88, 0x88, 0x88, 0x88
};

static const byte kMouseStickCodes[4] = { 5, 7, 3, 6 };

void TopgunEngine_v1_2::clearJoystickScripts() {
	for (uint16 i = 0; i < TG_JOYSTICK_V1_2_1_NUM_SCRIPTS; i++)
		_joystickScripts[i] = 0;
}

void TopgunEngine_v1_2::clearDeviceState() {
	for (uint16 i = 0; i < TG_INPUT_V1_2_4_KEY_TABLE_SIZE; i++)
		_keyRoutes[i] = KeyRoute_v1_2_4();

	for (uint16 i = 0; i < TG_DEVICE_V1_2_3_NUM_GROUPS; i++)
		_deviceGroups[i] = DeviceGroup_v1_2_4();

	_mouseStickDeadRect = Common::Rect();
	_mouseStickOuterRect = Common::Rect();
	_mouseStickCode = 0;

	for (uint16 i = 0; i < TG_DEVICE_V1_2_3_NUM_DEVICES; i++)
		_deviceOwners[i] = 0;

	for (uint16 i = 0; i < TG_DEVICE_V1_2_3_NUM_KEYBOARD_SETS; i++)
		_keyboardDirections[i] = 0;

	for (uint16 i = 0; i < TG_JOYSTICK_V1_2_1_NUM_SCRIPTS; i++)
		_joystickStates[i] = 0;

	for (uint16 i = 0; i < TG_JOYSTICK_V1_2_1_NUM_STICKS; i++)
		_joystickLastIndex[i] = 0;
}

uint16 TopgunEngine_v1_2::insertDeviceBindingSorted(uint16 count, DeviceBinding_v1_2_4 *list, const byte *record) {
	uint16 position = 0;

	if (count != 0) {
		int32 priority = readResourceField(record + 2 + 3 * scriptFieldSize());

		do {
			if ((uint32)priority >= (uint32)list[position].priority)
				break;

			position++;
		} while (position < count);
	}

	for (uint16 i = count; i > position; i--)
		list[i] = list[i - 1];

	list[position].id = readResourceField(record + 2 + scriptFieldSize());
	list[position].script = readResourceField(record + 2 + 2 * scriptFieldSize());
	list[position].priority = readResourceField(record + 2 + 3 * scriptFieldSize());
	list[position].mask = readResourceField(record + 2 + 4 * scriptFieldSize());
	list[position].active = 1;
	return count + 1;
}

void TopgunEngine_v1_2::setAllBindingScripts(int32 script, uint16 count, DeviceBinding_v1_2_4 *list) {
	for (uint16 i = 0; i < count; i++)
		list[i].script = script;
}

void TopgunEngine_v1_2::setAllBindingActive(byte active, uint16 count, DeviceBinding_v1_2_4 *list) {
	for (uint16 i = 0; i < count; i++)
		list[i].active = active;
}

void TopgunEngine_v1_2::fillJoystickStateBytes(byte value, byte stick) {
	if (stick >= TG_JOYSTICK_V1_2_1_NUM_STICKS) {
		warning("TopgunEngine_v1_2::fillJoystickStateBytes(): stick %d is out of range", stick);
		return;
	}

	for (uint16 i = 0; i < TG_DEVICE_V1_2_3_JOYSTICK_STATE_SIZE; i++)
		_joystickStates[stick * TG_DEVICE_V1_2_3_JOYSTICK_STATE_SIZE + i] = value;
}

uint16 TopgunEngine_v1_2::deleteDeviceBinding(uint16 index, uint16 count, DeviceBinding_v1_2_4 *list) {
	if (count <= index) {
		if (_version >= kVersionV1_2_3_1)
			return count;

		// Bug in the original: it takes one off the count and moves 64 KB of memory from past the last binding
		warning("TopgunEngine_v1_2::deleteDeviceBinding(): there is no binding %d to delete", index);
		return count != 0 ? count - 1 : 0;
	}

	count--;

	for (uint16 i = index; i < count; i++)
		list[i] = list[i + 1];

	return count;
}

uint16 TopgunEngine_v1_2::updateDeviceBindingList(uint16 maxEntries, uint16 count, DeviceBinding_v1_2_4 *list, const byte *record) {
	uint16 index = 0;

	if (count != 0) {
		int32 id = readResourceField(record + 2 + scriptFieldSize());

		do {
			if (id == list[index].id)
				break;

			index++;
		} while (index < count);
	}

	if (maxEntries <= index)
		return maxEntries;

	uint16 flagsOffset = 2 + 5 * scriptFieldSize();

	if (record[flagsOffset + 1] != 0) {
		list[index].active = 1;
		return count;
	}

	if (record[flagsOffset + 2] != 0) {
		list[index].active = 0;
		return count;
	}

	if (readResourceField(record + 2 + 2 * scriptFieldSize()) == 0)
		return deleteDeviceBinding(index, count, list);

	if (readResourceField(record + 2 + 3 * scriptFieldSize()) == 0) {
		list[index].script = readResourceField(record + 2 + 2 * scriptFieldSize());
		list[index].id = readResourceField(record + 2 + scriptFieldSize());
		return count;
	}

	if (maxEntries > count)
		return insertDeviceBindingSorted(count, list, record);

	return count;
}

void TopgunEngine_v1_2_4::fireDeviceGroupStateScript(byte group) {
	DeviceGroup_v1_2_4 &state = _deviceGroups[group];
	uint16 pressedMask = state.pressedMask;
	uint16 lastCode = state.lastCode;

	if (_version >= kVersionV1_2_7) {
		state.pressedMask = 0;
		state.lastCode = 0;
	}

	if (state.stateScript == 0)
		return;

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	if ((pressedMask & 1) != 0)
		enqueuePostedScriptRun(state.stateScript, (uint16)(group - literalBias), (uint16)(0xFE - literalBias));

	if ((pressedMask & 2) != 0)
		enqueuePostedScriptRun(state.stateScript, (uint16)(group - literalBias), (uint16)(0xFD - literalBias));

	if (_version >= kVersionV1_2_7) {
		if ((pressedMask & 4) != 0)
			enqueuePostedScriptRun(state.stateScript, (uint16)(group - literalBias), (uint16)(0xFB - literalBias));

		if ((pressedMask & 8) != 0)
			enqueuePostedScriptRun(state.stateScript, (uint16)(group - literalBias), (uint16)(0xF7 - literalBias));
	}

	if (lastCode != 0)
		enqueuePostedScriptRun(state.stateScript, (uint16)(group - literalBias), (uint16)(0 - literalBias));
}

void TopgunEngine_v1_2_4::releaseOrRestoreDeviceGroups(bool release) {
	for (byte group = 0; group < TG_DEVICE_V1_2_3_NUM_GROUPS; group++) {
		if (_deviceGroups[group].attached == 0)
			continue;

		if (release)
			fireDeviceGroupStateScript(group);
		else
			resetDeviceGroup(1, group);
	}
}

void TopgunEngine_v1_2_4::resetDeviceGroup(byte value, byte group) {
	DeviceGroup_v1_2_4 &state = _deviceGroups[group];

	switch (state.type) {
	case TG_DEVICE_V1_2_3_TYPE_JOYSTICK:
		fillJoystickStateBytes(value, state.device - TG_DEVICE_V1_2_4_JOYSTICK_BASE);
		break;

	case TG_DEVICE_V1_2_3_TYPE_KEYBOARD:
		bindKeyboardSetToDevice(state.device - TG_DEVICE_V1_2_4_KEYBOARD_BASE, value);
		break;

	case TG_DEVICE_V1_2_4_TYPE_MOUSE:
		resetMouseStick(value);
		break;

	default:
		break;
	}
}

void TopgunEngine_v1_2::callDeviceGroupScript(uint16 group, int32 argument, int32 script) {
	byte record[18];
	uint16 literalBias = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;

	memset(record, 0, sizeof(record));
	WRITE_LE_UINT16(record + 2, script);
	WRITE_LE_UINT16(record + 6, (uint16)(group - literalBias));
	WRITE_LE_UINT16(record + 8, argument);
	record[5] = 2;
	o_callScript(record);
}

void TopgunEngine_v1_2::comboHistoryTimeoutCallback(byte timerId) {
	byte groupIndex = (byte)(timerId - 2);

	if (groupIndex >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2::comboHistoryTimeoutCallback(): timer %d is out of range", timerId);
		return;
	}

	DeviceGroup_v1_2_4 &group = _deviceGroups[groupIndex];

	if (group.numBindingsB != 0) {
		scanDeviceBindingsListB(groupIndex);
		return;
	}

	uint16 history = group.history;
	group.history = 0;

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	for (uint16 i = 0; i < group.numBindingsA; i++) {
		const DeviceBinding_v1_2_4 &entry = group.bindingsA[i];

		if (wrapValue(entry.mask & history) == entry.priority && entry.active != 0 && entry.script != 0) {
			if (group.latchMode != 0)
				group.latch = entry;
			else if (_version < kVersionV1_2_4)
				callDeviceGroupScript(groupIndex, entry.id, entry.script);
			else
				static_cast<TopgunEngine_v1_2_4 *>(this)->enqueuePostedScriptRun(entry.script, (uint16)(groupIndex - literalBias), entry.id);

			return;
		}
	}
}

void TopgunEngine_v1_2::scanDeviceBindingsListB(byte group) {
	if (group >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2::scanDeviceBindingsListB(): group %d is out of range", group);
		return;
	}

	DeviceGroup_v1_2_4 &state = _deviceGroups[group];
	uint16 history = state.history;

	state.history = 0;

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	for (uint16 i = 0; i < state.numBindingsB; i++) {
		const DeviceBinding_v1_2_4 &entry = state.bindingsB[i];

		if (wrapValue(entry.mask & history) == entry.priority && entry.active != 0 && entry.script != 0) {
			if (state.latchMode != 0)
				state.latch = entry;
			else if (_version < kVersionV1_2_4)
				callDeviceGroupScript(group, entry.id, entry.script);
			else
				static_cast<TopgunEngine_v1_2_4 *>(this)->enqueuePostedScriptRun(entry.script, (uint16)(group - literalBias), entry.id);

			return;
		}
	}
}

void TopgunEngine_v1_2::deviceGroupInputEvent(byte code, byte device) {
	if (device >= TG_DEVICE_V1_2_3_NUM_DEVICES) {
		warning("TopgunEngine_v1_2::deviceGroupInputEvent(): device %d is out of range", device);
		return;
	}

	byte groupIndex = _deviceOwners[device];

	if (_version < kVersionV1_2_4) {
		if (device >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
			warning("TopgunEngine_v1_2::deviceGroupInputEvent(): group %d is out of range", device);
			return;
		}

		groupIndex = device;
	}

	DeviceGroup_v1_2_4 &group = _deviceGroups[groupIndex];
	byte sentCode = code;
	bool released = false;

	switch (code) {
	case 0xF7:
	case 0xFB:
	case 0xFD:
	case 0xFE:
		group.pressedMask &= code;
		released = true;
		break;

	case 0:
		group.lastCode = 0;
		released = true;
		break;

	case 1:
	case 2:
	case 4:
	case 8:
		group.pressedMask |= code;
		break;

	default:
		if (group.remap == 1) {
			if (code < TG_DEVICE_V1_2_3_CODE_TABLE_SIZE)
				sentCode = kDeviceCodes[code];
			else
				warning("TopgunEngine_v1_2::deviceGroupInputEvent(): code %d is out of range", code);
		}

		group.lastCode = (_version >= kVersionV1_2_3_1) ? code : sentCode;
		break;
	}

	if (_version >= kVersionV1_2_4 && _textEditObjectId != 0)
		return;

	if (group.stateScript != 0) {
		uint16 literalBias = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;
		if (_version >= kVersionV2_0)
			literalBias = 0;

		if (_version < kVersionV1_2_4)
			callDeviceGroupScript(groupIndex, (uint16)(sentCode - literalBias), group.stateScript);
		else
			static_cast<TopgunEngine_v1_2_4 *>(this)->enqueuePostedScriptRun(group.stateScript, (uint16)(groupIndex - literalBias), (uint16)(sentCode - literalBias));
	}

	if (released)
		return;

	if (group.history == 0)
		addNativeTimer(groupIndex + 2, _inputTimeout, kNativeTimerV1_2_4ComboHistory, 0);

	group.history = (uint16)(((group.history & 0x00FF) << 4) + sentCode);
}

bool TopgunEngine_v1_2::keyboardRoutedKeyDown(uint16 vk) {
	if (_version >= kVersionV1_2_3_1 && _gamePaused)
		return true;

	if (vk >= TG_INPUT_V1_2_4_KEY_TABLE_SIZE)
		return true;

	// The original has only 128 routes and reads the device groups past them
	if (_version < kVersionV1_2_3_2 && vk >= TG_HOST_V1_2_KEY_TABLE_SIZE) {
		warning("TopgunEngine_v1_2::keyboardRoutedKeyDown(): key %d is out of range", vk);
		return true;
	}

	KeyRoute_v1_2_4 &route = _keyRoutes[vk];

	// Bug in the first version with device groups: it swallows the keys it does not route and hands on the routed ones
	if (route.armed == 0)
		return _version >= kVersionV1_2_3_1;

	if (_version < kVersionV1_2_3_2 && (_keyStates[TG_HOST_V1_2_VK_SHIFT] || _keyStates[TG_HOST_V1_2_VK_CONTROL]))
		return _version == kVersionV1_2_3_1;

	route.armed = 0;

	byte code = route.code;
	byte device = route.device;

	if (code == 0x10 || code == 0x20 || code == 0x40 || code == 0x80) {
		byte previousCode = kDirectionCodes[_keyboardDirections[device]];

		_keyboardDirections[device] |= (byte)(code >> 4);
		findNativeTimer(device);

		code = kDirectionCodes[_keyboardDirections[device]];
		if (code == TG_DEVICE_V1_2_3_NO_DIRECTION) {
			if (_version < kVersionV1_2_7 || previousCode == TG_DEVICE_V1_2_3_NO_DIRECTION)
				return false;

			code = 0;
		}
	}

	byte inputDevice = device + TG_DEVICE_V1_2_4_KEYBOARD_BASE;
	if (_version < kVersionV1_2_4)
		inputDevice = device;

	deviceGroupInputEvent(code, inputDevice);
	return _version == kVersionV1_2_3;
}

bool TopgunEngine_v1_2::keyboardRoutedKeyUp(uint16 vk) {
	if (_version >= kVersionV1_2_3_1 && _gamePaused)
		return true;

	if (vk >= TG_INPUT_V1_2_4_KEY_TABLE_SIZE)
		return true;

	if (_version < kVersionV1_2_3_2 && vk >= TG_HOST_V1_2_KEY_TABLE_SIZE) {
		warning("TopgunEngine_v1_2::keyboardRoutedKeyUp(): key %d is out of range", vk);
		return true;
	}

	KeyRoute_v1_2_4 &route = _keyRoutes[vk];

	if (route.code == 0)
		return _version >= kVersionV1_2_3_1;

	route.armed = 1;

	byte code = route.code;
	byte device = route.device;

	if (code == 0x10 || code == 0x20 || code == 0x40 || code == 0x80) {
		byte previousCode = kDirectionCodes[_keyboardDirections[device]];

		_keyboardDirections[device] &= (byte)~(code >> 4);

		if (_keyboardDirections[device] != 0 && (_version < kVersionV1_2_7 || previousCode != TG_DEVICE_V1_2_3_NO_DIRECTION)) {
			addNativeTimer(device, TG_DEVICE_V1_2_3_KEY_RELEASE_DELAY, kNativeTimerV1_2_4KeyRelease, 0);

			// Bug in the demo: the code of the released key is also sent right away
			if (_version != kVersionV1_2_3_1)
				return _version == kVersionV1_2_3;
		} else {
			findNativeTimer(device);

			code = kDirectionCodes[_keyboardDirections[device]];
			if (code == TG_DEVICE_V1_2_3_NO_DIRECTION)
				return false;
		}
	} else {
		code = (byte)~code;
	}

	byte inputDevice = device + TG_DEVICE_V1_2_4_KEYBOARD_BASE;
	if (_version < kVersionV1_2_4)
		inputDevice = device;

	deviceGroupInputEvent(code, inputDevice);
	return _version == kVersionV1_2_3;
}

void TopgunEngine_v1_2::keyReleaseDelayTimerCallback(byte device) {
	if (device >= TG_DEVICE_V1_2_3_NUM_KEYBOARD_SETS) {
		warning("TopgunEngine_v1_2::keyReleaseDelayTimerCallback(): device %d is out of range", device);
		return;
	}

	byte code = kDirectionCodes[_keyboardDirections[device]];

	byte inputDevice = device + TG_DEVICE_V1_2_4_KEYBOARD_BASE;
	if (_version < kVersionV1_2_4)
		inputDevice = device;

	if (code != TG_DEVICE_V1_2_3_NO_DIRECTION)
		deviceGroupInputEvent(code, inputDevice);
}

void TopgunEngine_v1_2::bindKeyboardSetToDevice(byte device, byte value) {
	if (device >= TG_DEVICE_V1_2_3_NUM_KEYBOARD_SETS) {
		warning("TopgunEngine_v1_2::bindKeyboardSetToDevice(): keyboard set %d is out of range", device);
		return;
	}

	// The demo keeps the other routes and also writes the ones of a set that is being released
	if (_version >= kVersionV1_2_3_2) {
		for (uint16 i = 0; i < TG_INPUT_V1_2_4_KEY_TABLE_SIZE; i++) {
			if (_keyRoutes[i].device == device) {
				_keyRoutes[i].armed = 0;
				_keyRoutes[i].code = 0;
			}
		}

		if (value == 0)
			return;
	}

	if (_version >= kVersionV1_2_4)
		_keyboardDirections[device] = 0;

	uint16 numSlots = TG_DEVICE_V1_2_3_KEYBOARD_SET_SLOTS;
	if (_version >= kVersionV1_2_6)
		numSlots = TG_DEVICE_V1_2_6_KEYBOARD_SET_SLOTS;

	for (uint16 slot = 0; slot < numSlots; slot++) {
		byte vk = _keyboardSetKeys[device][slot];

		_keyRoutes[vk].device = device;
		_keyRoutes[vk].armed = value;
		_keyRoutes[vk].code = _keyboardSetCodes[device][slot];

		if (_version >= kVersionV1_2_4 && _keyStates[vk])
			keyboardRoutedKeyDown(vk);
	}
}

bool TopgunEngine_v1_2_4::mouseAsStickMessage(Common::Point32 point, uint16 message) {
	if (_gamePaused)
		return true;

	byte code = 0;

	if (message == kMsgV1_2MouseMove) {
		transformPointForDisplayZoom(point);
		setVariableSlot(TG_HOST_V1_2_4_VARIABLE_MOUSE_X, wrapValue(point.x));
		setVariableSlot(TG_HOST_V1_2_4_VARIABLE_MOUSE_Y, wrapValue(point.y));

		if (_mouseStickDeadRect.left <= point.x && _mouseStickDeadRect.right > point.x && _mouseStickDeadRect.top <= point.y && _mouseStickDeadRect.bottom > point.y) {
			code = 0;
		} else {
			int32 angle = utilsLibrary()->getAngle(point.x, point.y);

			if (_mouseStickOuterRect.left > point.x || _mouseStickOuterRect.right <= point.x || _mouseStickOuterRect.top > point.y || _mouseStickOuterRect.bottom <= point.y) {
				point = computeRayRectIntersection(angle, 0, 0,
					_mouseStickOuterRect.left + TG_DEVICE_V1_2_4_STICK_RAY_MARGIN, _mouseStickOuterRect.top + TG_DEVICE_V1_2_4_STICK_RAY_MARGIN,
					_mouseStickOuterRect.right - TG_DEVICE_V1_2_4_STICK_RAY_MARGIN, _mouseStickOuterRect.bottom - TG_DEVICE_V1_2_4_STICK_RAY_MARGIN);
				setVariableSlot(TG_HOST_V1_2_4_VARIABLE_MOUSE_X, wrapValue(point.x));
				setVariableSlot(TG_HOST_V1_2_4_VARIABLE_MOUSE_Y, wrapValue(point.y));
				g_system->warpMouse(point.x + display()->viewportOrigin().x, point.y + display()->viewportOrigin().y);
			}

			int32 quadrant = utilsLibrary()->getQuadrant((angle + TG_DEVICE_V1_2_4_STICK_ANGLE_ROTATION) % TG_DEVICE_V1_2_4_STICK_FULL_TURN);
			code = kMouseStickCodes[quadrant];
		}

		if (code == _mouseStickCode)
			return true;

		_mouseStickCode = code;
	} else if (message == kMsgLButtonDown) {
		code = 1;
	} else if (message == kMsgV1_2LButtonUp) {
		code = 0xFE;
	} else if (message == kMsgRButtonDown) {
		code = 2;
	} else if (message == kMsgV1_2RButtonUp) {
		code = 0xFD;
	} else {
		warning("TopgunEngine_v1_2_4::mouseAsStickMessage(): message %d is not handled", message);
		return true;
	}

	deviceGroupInputEvent(code, TG_DEVICE_V1_2_4_MOUSE);
	return true;
}

void TopgunEngine_v1_2_4::resetMouseStick(byte value) {
	if (value == 0)
		return;

	int16 deadInflate = TG_DEVICE_V1_2_4_STICK_DEAD_INFLATE;
	int16 outerInflate = TG_DEVICE_V1_2_4_STICK_OUTER_INFLATE;
	if (_version >= kVersionV2_0_1) {
		deadInflate = TG_DEVICE_V2_0_1_STICK_DEAD_INFLATE;
		outerInflate = TG_DEVICE_V2_0_1_STICK_OUTER_INFLATE;
	}

	_mouseStickDeadRect = Common::Rect();
	_mouseStickOuterRect = Common::Rect();
	_mouseStickDeadRect.grow(deadInflate);
	_mouseStickOuterRect.grow(outerInflate);
	_mouseStickCode = 0;
	setVariableSlot(TG_HOST_V1_2_4_VARIABLE_MOUSE_X, 0);
	setVariableSlot(TG_HOST_V1_2_4_VARIABLE_MOUSE_Y, 0);
	g_system->warpMouse(display()->viewportOrigin().x, display()->viewportOrigin().y);
}

void TopgunEngine_v1_2::o_setDeviceGroupBinding(const byte *record) {
	int32 groupIndex = operandValue(readResourceField(record + 2));

	if ((uint32)groupIndex >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2::o_setDeviceGroupBinding(): group %d is out of range", groupIndex);
		return;
	}

	DeviceGroup_v1_2_4 &group = _deviceGroups[groupIndex];
	uint16 flagsOffset = 2 + 5 * scriptFieldSize();
	uint16 scriptOffset = 2 + 2 * scriptFieldSize();

	if (record[flagsOffset] != 0) {
		if (record[flagsOffset + 1] != 0)
			setAllBindingActive(1, group.numBindingsA, group.bindingsA);
		else if (record[flagsOffset + 2] != 0)
			setAllBindingActive(0, group.numBindingsA, group.bindingsA);
		else if (readResourceField(record + scriptOffset) == 0)
			group.numBindingsA = 0;
		else
			setAllBindingScripts(readResourceField(record + scriptOffset), group.numBindingsA, group.bindingsA);
	} else {
		group.numBindingsA = updateDeviceBindingList(TG_DEVICE_V1_2_3_MAX_BINDINGS_A, group.numBindingsA, group.bindingsA, record);
	}
}

void TopgunEngine_v1_2::o_setDeviceGroupBindingB(const byte *record) {
	uint16 groupIndex = operandValue(READ_LE_UINT16(record + 2));

	if (groupIndex >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2::o_setDeviceGroupBindingB(): group %d is out of range", groupIndex);
		return;
	}

	DeviceGroup_v1_2_4 &group = _deviceGroups[groupIndex];

	if (record[0x0C] != 0) {
		if (record[0x0D] != 0)
			setAllBindingActive(1, group.numBindingsB, group.bindingsB);
		else if (record[0x0E] != 0)
			setAllBindingActive(0, group.numBindingsB, group.bindingsB);
		else if (READ_LE_UINT16(record + 6) == 0)
			group.numBindingsB = 0;
		else
			setAllBindingScripts(READ_LE_UINT16(record + 6), group.numBindingsB, group.bindingsB);
	} else {
		group.numBindingsB = updateDeviceBindingList(TG_DEVICE_V1_2_3_MAX_BINDINGS_B, group.numBindingsB, group.bindingsB, record);
	}
}

void TopgunEngine_v1_2::o_getDeviceGroupState(const byte *record) {
	int32 groupIndex = operandValue(readResourceField(record + 2));

	if ((uint32)groupIndex >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2::o_getDeviceGroupState(): group %d is out of range", groupIndex);
		return;
	}

	DeviceGroup_v1_2_4 &group = _deviceGroups[groupIndex];
	uint16 code = group.lastCode;

	if (_version >= kVersionV1_2_3_1 && group.remap == 1) {
		if (code < TG_DEVICE_V1_2_3_CODE_TABLE_SIZE)
			code = kDeviceCodes[code];
		else
			warning("TopgunEngine_v1_2::o_getDeviceGroupState(): code %d is out of range", code);
	}

	writeVariable(readResourceField(record + 2 + scriptFieldSize()), code);
	writeVariable(readResourceField(record + 2 + 2 * scriptFieldSize()), group.pressedMask);
	writeVariable(readResourceField(record + 2 + 3 * scriptFieldSize()), (group.latchMode != 0 && group.latch.script != 0) ? 1 : 0);
}

void TopgunEngine_v1_2::o_deviceGroupLatch(const byte *record) {
	uint16 groupIndex = operandValue(READ_LE_UINT16(record + 2));

	if (groupIndex >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2::o_deviceGroupLatch(): group %d is out of range", groupIndex);
		return;
	}

	DeviceGroup_v1_2_4 &group = _deviceGroups[groupIndex];
	uint16 mode = operandValue(READ_LE_UINT16(record + 4));

	group.latchMode = (byte)mode;

	if (mode == 0 && operandValue(READ_LE_UINT16(record + 6)) != 0 && group.latch.script != 0) {
		if (_version < kVersionV1_2_4)
			callDeviceGroupScript(groupIndex, group.latch.id, group.latch.script);
		else
			static_cast<TopgunEngine_v1_2_4 *>(this)->enqueuePostedScriptRun(group.latch.script, (uint16)(READ_LE_UINT16(record + 2) - TG_HOST_V1_2_4_LITERAL_BIAS), group.latch.id);

		group.latch.script = 0;
		return;
	}

	group.latch.script = 0;
}

void TopgunEngine_v1_2::o_setDeviceGroupFlag(const byte *record) {
	uint16 groupIndex = operandValue(READ_LE_UINT16(record + 2));

	if (groupIndex >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2::o_setDeviceGroupFlag(): group %d is out of range", groupIndex);
		return;
	}

	_deviceGroups[groupIndex].remap = (operandValue(READ_LE_UINT16(record + 4)) != 0) ? 1 : 0;
}

int32 TopgunEngine_v1_2::o_setDeviceGroupScript(const byte *record) {
	int32 groupIndex = operandValue(readResourceField(record + 2));

	if ((uint32)groupIndex >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2::o_setDeviceGroupScript(): group %d is out of range", groupIndex);
		return 0;
	}

	int32 previous = _deviceGroups[groupIndex].stateScript;
	int32 script = readResourceField(record + 2 + scriptFieldSize());

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	if (_version < kVersionV1_2_4)
		_deviceGroups[groupIndex].stateScript = script;
	else if (script != 0)
		_deviceGroups[groupIndex].stateScript = wrapValue(operandValue(script) - literalBias);
	else
		_deviceGroups[groupIndex].stateScript = 0;

	return previous;
}

void TopgunEngine_v1_2::o_deviceGroupButtonState(const byte *record) {
	int32 groupIndex = operandValue(readResourceField(record + 2));

	if (_version >= kVersionV2_0)
		groupIndex = (byte)groupIndex;

	if ((uint32)groupIndex >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2::o_deviceGroupButtonState(): group %d is out of range", groupIndex);
		return;
	}

	byte group = (byte)groupIndex;
	DeviceGroup_v1_2_4 &state = _deviceGroups[group];

	if (_version < kVersionV1_2_4) {
		if (state.type == TG_DEVICE_V1_2_3_TYPE_JOYSTICK)
			fillJoystickStateBytes(record[5], group);
		else if (state.type == TG_DEVICE_V1_2_3_TYPE_KEYBOARD)
			bindKeyboardSetToDevice(group, record[5]);

		if (record[5] != 0 || record[6] != 0)
			return;

		if (record[4] == TG_DEVICE_V1_2_3_TYPE_JOYSTICK)
			fillJoystickStateBytes(1, group);
		else if (record[4] == TG_DEVICE_V1_2_3_TYPE_KEYBOARD)
			bindKeyboardSetToDevice(group, 1);

		state.type = record[4];
		_keyboardRouted = (_deviceGroups[0].type == TG_DEVICE_V1_2_3_TYPE_KEYBOARD || _deviceGroups[1].type == TG_DEVICE_V1_2_3_TYPE_KEYBOARD);
		_joystickRouted = (_deviceGroups[0].type == TG_DEVICE_V1_2_3_TYPE_JOYSTICK || _deviceGroups[1].type == TG_DEVICE_V1_2_3_TYPE_JOYSTICK);
		return;
	}

	TopgunEngine_v1_2_4 *newer = static_cast<TopgunEngine_v1_2_4 *>(this);
	uint16 typeOffset = 2 + 2 * scriptFieldSize();
	byte attachFlag = record[typeOffset + 1];
	byte releaseFlag = record[typeOffset + 2];
	int32 deviceOperand = readResourceField(record + 2 + scriptFieldSize());

	if (state.device != 0 && state.device < TG_DEVICE_V1_2_3_NUM_DEVICES && _deviceOwners[state.device] == group) {
		if (_version >= kVersionV1_2_7) {
			newer->resetDeviceGroup(attachFlag, group);

			if (state.type == TG_DEVICE_V1_2_4_TYPE_MOUSE)
				_mouseAsStick = (attachFlag != 0);

			state.attached = attachFlag;
		} else {
			switch (state.type) {
			case TG_DEVICE_V1_2_3_TYPE_JOYSTICK:
				fillJoystickStateBytes(attachFlag, state.device - TG_DEVICE_V1_2_4_JOYSTICK_BASE);
				break;

			case TG_DEVICE_V1_2_3_TYPE_KEYBOARD:
				bindKeyboardSetToDevice(state.device - TG_DEVICE_V1_2_4_KEYBOARD_BASE, attachFlag);
				break;

			case TG_DEVICE_V1_2_4_TYPE_MOUSE:
				newer->resetMouseStick(attachFlag);
				_mouseAsStick = (attachFlag != 0);
				break;

			default:
				break;
			}
		}
	}

	if (releaseFlag != 0)
		newer->fireDeviceGroupStateScript(group);

	if (attachFlag != 0 || releaseFlag != 0)
		return;

	switch (record[typeOffset]) {
	case TG_DEVICE_V1_2_3_TYPE_JOYSTICK: {
		uint16 device = operandValue(deviceOperand);

		state.device = (byte)(device + TG_DEVICE_V1_2_4_JOYSTICK_BASE);

		if (_version < kVersionV1_2_7)
			fillJoystickStateBytes(1, (byte)device);

		break;
	}

	case TG_DEVICE_V1_2_3_TYPE_KEYBOARD: {
		uint16 device = operandValue(deviceOperand);

		state.device = (byte)(device + TG_DEVICE_V1_2_4_KEYBOARD_BASE);

		if (_version < kVersionV1_2_7)
			bindKeyboardSetToDevice((byte)device, 1);

		break;
	}

	case TG_DEVICE_V1_2_4_TYPE_MOUSE:
		state.device = TG_DEVICE_V1_2_4_MOUSE;

		if (_version < kVersionV1_2_7)
			newer->resetMouseStick(1);

		_mouseAsStick = true;
		break;

	default:
		break;
	}

	state.type = record[typeOffset];

	if (state.device >= TG_DEVICE_V1_2_3_NUM_DEVICES) {
		warning("TopgunEngine_v1_2::o_deviceGroupButtonState(): device %d is out of range", state.device);
		return;
	}

	if (state.type != 0)
		_deviceOwners[state.device] = group;
	else if (_deviceOwners[state.device] == group && state.device == TG_DEVICE_V1_2_4_MOUSE)
		_mouseAsStick = false;

	if (_version >= kVersionV1_2_7) {
		state.attached = (state.type != 0) ? 1 : 0;
		newer->resetDeviceGroup(state.attached, group);
	}

	_keyboardRouted = (_deviceGroups[0].type == TG_DEVICE_V1_2_3_TYPE_KEYBOARD || _deviceGroups[1].type == TG_DEVICE_V1_2_3_TYPE_KEYBOARD);
	_joystickRouted = (_deviceGroups[0].type == TG_DEVICE_V1_2_3_TYPE_JOYSTICK || _deviceGroups[1].type == TG_DEVICE_V1_2_3_TYPE_JOYSTICK);
}

uint16 TopgunEngine_v1_2_4::builtinSetKeyboardSetKey(uint16 set, uint16 kind, uint16 vk) {
	byte setIndex = (byte)set;

	if (setIndex >= TG_DEVICE_V1_2_3_NUM_KEYBOARD_SETS) {
		warning("TopgunEngine_v1_2_4::builtinSetKeyboardSetKey(): keyboard set %d is out of range", setIndex);
		return 107;
	}

	switch ((byte)kind) {
	case 1:
		_keyboardSetKeys[setIndex][4] = (byte)vk;
		break;

	case 2:
		_keyboardSetKeys[setIndex][5] = (byte)vk;
		break;

	case 3:
		_keyboardSetKeys[setIndex][0] = (byte)vk;
		break;

	case 4:
		if (_version >= kVersionV1_2_6)
			_keyboardSetKeys[setIndex][6] = (byte)vk;

		break;

	case 5:
		_keyboardSetKeys[setIndex][1] = (byte)vk;
		break;

	case 6:
		_keyboardSetKeys[setIndex][3] = (byte)vk;
		break;

	case 7:
		_keyboardSetKeys[setIndex][2] = (byte)vk;
		break;

	case 8:
		if (_version >= kVersionV1_2_6)
			_keyboardSetKeys[setIndex][7] = (byte)vk;

		break;

	default:
		break;
	}

	return 107;
}

uint16 TopgunEngine_v1_2_4::builtinReattachDeviceGroup(int32 group, int32 flag) {
	if ((uint32)group >= TG_DEVICE_V1_2_3_NUM_GROUPS) {
		warning("TopgunEngine_v1_2_4::builtinReattachDeviceGroup(): group %d is out of range", group);
		return 137;
	}

	DeviceGroup_v1_2_4 &state = _deviceGroups[group];
	byte base = state.device;

	if (base >= TG_DEVICE_V1_2_3_NUM_DEVICES) {
		warning("TopgunEngine_v1_2_4::builtinReattachDeviceGroup(): device %d is out of range", base);
		return 137;
	}

	_deviceOwners[base] = (byte)group;

	if (flag != 0) {
		byte other = (byte)((group + 1) & 1);
		DeviceGroup_v1_2_4 &otherState = _deviceGroups[other];

		if (otherState.device != 0 && otherState.device < TG_DEVICE_V1_2_3_NUM_DEVICES && _deviceOwners[otherState.device] == other) {
			if (_version >= kVersionV1_2_7) {
				otherState.attached = 0;
				resetDeviceGroup(0, other);

				if (otherState.type == TG_DEVICE_V1_2_4_TYPE_MOUSE)
					_mouseAsStick = (base == TG_DEVICE_V1_2_4_MOUSE);
			} else {
				switch (otherState.type) {
				case TG_DEVICE_V1_2_3_TYPE_JOYSTICK:
					fillJoystickStateBytes(0, otherState.device - TG_DEVICE_V1_2_4_JOYSTICK_BASE);
					break;

				case TG_DEVICE_V1_2_3_TYPE_KEYBOARD:
					bindKeyboardSetToDevice(otherState.device - TG_DEVICE_V1_2_4_KEYBOARD_BASE, 0);
					break;

				case TG_DEVICE_V1_2_4_TYPE_MOUSE:
					resetMouseStick(0);
					_mouseAsStick = (base == TG_DEVICE_V1_2_4_MOUSE);
					break;

				default:
					break;
				}
			}
		}
	}

	if (_version >= kVersionV1_2_7) {
		state.attached = 1;
		resetDeviceGroup(1, (byte)group);

		if (state.type == TG_DEVICE_V1_2_4_TYPE_MOUSE)
			_mouseAsStick = true;

		return 137;
	}

	switch (state.type) {
	case TG_DEVICE_V1_2_3_TYPE_JOYSTICK:
		fillJoystickStateBytes(1, base - TG_DEVICE_V1_2_4_JOYSTICK_BASE);
		break;

	case TG_DEVICE_V1_2_3_TYPE_KEYBOARD:
		bindKeyboardSetToDevice(base - TG_DEVICE_V1_2_4_KEYBOARD_BASE, 1);
		break;

	case TG_DEVICE_V1_2_4_TYPE_MOUSE:
		resetMouseStick(1);
		_mouseAsStick = true;
		break;

	default:
		break;
	}

	return 137;
}

int32 TopgunEngine_v1_2::joystickGetScriptForDirectionCode(uint16 offset, uint16 flags) {
	uint16 index = joystickButtonIndex(flags);

	if (index == TG_JOYSTICK_V1_2_1_NO_INDEX)
		return 0;

	return _joystickScripts[index + offset];
}

uint16 TopgunEngine_v1_2::joystickButtonIndex(uint16 flags) {
	byte changed = (byte)(flags >> 8);
	byte state = (byte)flags;

	if ((changed & 1) != 0)
		return (state & 1) != 0 ? 0x0A : 0x09;

	if ((changed & 2) != 0)
		return (state & 2) != 0 ? 0x0C : 0x0B;

	if ((changed & 4) != 0)
		return (state & 4) != 0 ? 0x0E : 0x0D;

	if ((changed & 8) != 0)
		return (state & 8) != 0 ? 0x10 : 0x0F;

	return TG_JOYSTICK_V1_2_1_NO_INDEX;
}

uint16 TopgunEngine_v1_2::joystickDirectionIndex(uint16 offset, const uint16 *center, uint16 x, uint16 y) {
	uint16 code;

	if (_joystickDirectionFlag)
		code = joystickDirectionByDistance(center, x, y);
	else
		code = joystickDirection8Way(center, x, y);

	return code + offset;
}

uint16 TopgunEngine_v1_2::joystickDirectionByDistance(const uint16 *center, uint16 x, uint16 y) {
	int32 deltaX = (int32)x - (int32)center[0];
	int32 deltaY = (int32)y - (int32)center[1];
	uint32 distanceX = (uint32)(deltaX < 0 ? -deltaX : deltaX);
	uint32 distanceY = (uint32)(deltaY < 0 ? -deltaY : deltaY);

	if (distanceX <= TG_JOYSTICK_V1_2_1_DISTANCE_THRESHOLD && distanceY <= TG_JOYSTICK_V1_2_1_DISTANCE_THRESHOLD)
		return 0;

	if (distanceY > distanceX)
		return deltaY > 0 ? 6 : 3;

	return deltaX < 0 ? 2 : 1;
}

uint16 TopgunEngine_v1_2::joystickDirection8Way(const uint16 *center, uint16 x, uint16 y) {
	int32 centerX = center[0];
	int32 centerY = center[1];
	int32 threshold = (_version >= kVersionV1_2_3_2) ? TG_JOYSTICK_V1_2_4_EIGHT_WAY_THRESHOLD : TG_JOYSTICK_V1_2_1_EIGHT_WAY_THRESHOLD;
	uint16 code = 0;

	if (centerY - threshold > (int32)y)
		code = 3;

	if (centerY + threshold < (int32)y)
		code += 6;

	if (centerX + threshold < (int32)x)
		code += 1;

	if (centerX - threshold > (int32)x)
		code += 2;

	return code;
}

int32 TopgunEngine_v1_2::joystickGetScriptForPosition(uint16 offset, const uint16 *center, uint16 x, uint16 y) {
	return _joystickScripts[joystickDirectionIndex(offset, center, x, y)];
}

uint16 TopgunEngine_v1_2::joystickMessageToIndex(const Message &message) {
	uint16 x = (uint16)(message.data & 0xFFFF);
	uint16 y = (uint16)(message.data >> 16);
	uint16 index = 0;

	switch (message.id) {
	case kMsgV1_2_1Joystick1Move:
		index = joystickDirectionIndex(_joystickButtonFlag ? TG_JOYSTICK_V1_2_1_STICK_OFFSET : 0, _joystickCenter[0], x, y);
		break;

	case kMsgV1_2_1Joystick2Move:
		index = joystickDirectionIndex(_joystickButtonFlag ? 0 : TG_JOYSTICK_V1_2_1_STICK_OFFSET, _joystickCenter[1], x, y);
		break;

	case kMsgV1_2_1Joystick1ButtonDown:
	case kMsgV1_2_1Joystick1ButtonUp:
		index = joystickButtonIndex(message.param);

		if (index != TG_JOYSTICK_V1_2_1_NO_INDEX)
			index += _joystickButtonFlag ? TG_JOYSTICK_V1_2_1_STICK_OFFSET : 0;

		break;

	case kMsgV1_2_1Joystick2ButtonDown:
	case kMsgV1_2_1Joystick2ButtonUp:
		index = joystickButtonIndex(message.param);

		if (index != TG_JOYSTICK_V1_2_1_NO_INDEX)
			index += _joystickButtonFlag ? 0 : TG_JOYSTICK_V1_2_1_STICK_OFFSET;

		break;

	default:
		break;
	}

	return index;
}

void TopgunEngine_v1_2::handleJoystickButtonMessage(const Message &message) {
	if (_version >= kVersionV1_2_3_1 && _gamePaused)
		return;

	uint16 index = joystickMessageToIndex(message);

	if (index == TG_JOYSTICK_V1_2_1_NO_INDEX)
		return;

	if (index >= TG_JOYSTICK_V1_2_1_NUM_SCRIPTS) {
		warning("TopgunEngine_v1_2::handleJoystickButtonMessage(): slot %d is out of range", index);
		return;
	}

	if (_joystickStates[index] == 0)
		return;

	byte stick = (index >= TG_JOYSTICK_V1_2_1_STICK_OFFSET) ? 1 : 0;

	if (message.id == kMsgV1_2_1Joystick1ButtonDown || message.id == kMsgV1_2_1Joystick2ButtonDown) {
		if (index > 0)
			_joystickStates[index - 1] = 1;
	} else if (message.id == kMsgV1_2_1Joystick1ButtonUp || message.id == kMsgV1_2_1Joystick2ButtonUp) {
		if (index + 1 < TG_JOYSTICK_V1_2_1_NUM_SCRIPTS)
			_joystickStates[index + 1] = 1;
	} else {
		_joystickStates[_joystickLastIndex[stick]] = 1;
		_joystickLastIndex[stick] = (byte)index;
	}

	_joystickStates[index] = 0;

	byte code = kDeviceCodes[TG_DEVICE_V1_2_3_JOYSTICK_CODES_OFFSET + index - stick * TG_JOYSTICK_V1_2_1_STICK_OFFSET];

	byte inputDevice = stick + TG_DEVICE_V1_2_4_JOYSTICK_BASE;
	if (_version < kVersionV1_2_4)
		inputDevice = stick;

	deviceGroupInputEvent(code, inputDevice);
}

void TopgunEngine_v1_2::handleJoystickMessage(const Message &message) {
	if (_version >= kVersionV1_2_3_1 && callMessageFilter(message.id, message.param, (uint16)(message.data & 0xFFFF), (uint16)(message.data >> 16)))
		return;

	if (_joystickRouted) {
		handleJoystickButtonMessage(message);
		return;
	}

	uint16 x = (uint16)(message.data & 0xFFFF);
	uint16 y = (uint16)(message.data >> 16);
	int32 script = 0;

	switch (message.id) {
	case kMsgV1_2_1Joystick1Move:
		script = joystickGetScriptForPosition(_joystickButtonFlag ? TG_JOYSTICK_V1_2_1_STICK_OFFSET : 0, _joystickCenter[0], x, y);
		break;

	case kMsgV1_2_1Joystick2Move:
		script = joystickGetScriptForPosition(_joystickButtonFlag ? 0 : TG_JOYSTICK_V1_2_1_STICK_OFFSET, _joystickCenter[1], x, y);
		break;

	case kMsgV1_2_1Joystick1ButtonDown:
	case kMsgV1_2_1Joystick1ButtonUp:
		script = joystickGetScriptForDirectionCode(_joystickButtonFlag ? TG_JOYSTICK_V1_2_1_STICK_OFFSET : 0, message.param);
		break;

	case kMsgV1_2_1Joystick2ButtonDown:
	case kMsgV1_2_1Joystick2ButtonUp:
		script = joystickGetScriptForDirectionCode(_joystickButtonFlag ? 0 : TG_JOYSTICK_V1_2_1_STICK_OFFSET, message.param);
		break;

	default:
		break;
	}

	if (script != 0)
		runScriptResource(script);
}

void TopgunEngine_v1_2::joystickInit() {
	_numJoysticks = 0;

	if (_maxJoySticks == 0)
		return;

	// The system offers a single joystick through its events; it is centred at the middle of the axis range
	if (ConfMan.hasKey("joystick_num") && ConfMan.getInt("joystick_num") >= 0) {
		_joystickCaptured = true;
		_joystickCenter[0][0] = TG_JOYSTICK_V1_2_1_AXIS_CENTER;
		_joystickCenter[0][1] = TG_JOYSTICK_V1_2_1_AXIS_CENTER;
		_numJoysticks++;
	}

	if (_numJoysticks < _maxJoySticks && _numJoysticks == 0)
		_maxJoySticks = 0;
}

void TopgunEngine_v1_2::joystickRelease() {
	if (!_joystickCaptured)
		return;

	_joystickCaptured = false;
}

} // End of namespace Topgun

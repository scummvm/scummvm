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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "gob/gob.h"
#include "gob/util.h"
#include "gob/video.h"

#include "gob/pregob/onceupon/onceupon.h"

namespace Gob {

namespace OnceUpon {

void OnceUpon::discardCharacters() {
	_keyboard.takePresses();
	int16 key;
	while (_vm->_util->checkKey(key)) {
	}
}

void OnceUpon::discardTextBeforePrompt() {
	_vm->_util->processInput();
	readPagePresses();
}

void OnceUpon::beginMenuInput() {
	_page.clearPress();
	// Keep the forest map active so releases reach the same actions under the overlay.
	if (_keyboard.typing())
		_keyboard.setContext(kPointerInput);
#ifdef USE_TTS
	cancelNarration();
#endif
	_vm->_util->processInput();
	discardCharacters();
	if (_pendingRestore)
		return;
	_activations.clear();
	_vm->_util->forceMouseButtonsSync();
	int16 x, y;
	_vm->_util->getMouseState(&x, &y, &_menuHeld);
	_menuIgnoredButtons = _menuHeld;
	_menuInputActive = true;
}

void OnceUpon::endMenuInput() {
#ifdef USE_TTS
	cancelNarration();
#endif
	_menuInputActive = false;
	pollFreshInput();
}

OnceUpon::MenuInput OnceUpon::checkMenuInput(int16 &x, int16 &y, MouseButtons &buttons) {
	if (_pendingRestore) {
		x = y = 0;
		buttons = kMouseButtonsNone;
		return kMenuIdle;
	}
	_vm->_util->forceMouseButtonsSync();
	MouseButtons held;
	_vm->_util->getMouseState(&x, &y, &held);
	_menuIgnoredButtons = (MouseButtons)((uint32)_menuIgnoredButtons & (uint32)held);
	buttons = (MouseButtons)((uint32)held & ~(uint32)_menuHeld & ~(uint32)_menuIgnoredButtons);
	if (buttons == kMouseButtonsRight && _rightPress == kRightIgnored)
		buttons = kMouseButtonsNone;
	_menuHeld = held;
	if (!_activations.empty()) {
		const Activation press = _activations.front();
		_activations.pop_front();
		x = press.x;
		y = press.y;
		buttons = press.buttons;
	}
	const uint32 actions = _keyboard.takePresses();
	const int16 key = _vm->_util->checkKey();
	if (actions & kActionMenu)
		return kMenuBack;
	if (actions & (kActionConfirm | kActionContinue))
		return kMenuSelect;
	return (key || actions) ? kMenuOtherKey : kMenuIdle;
}

OnceUpon::SceneInput OnceUpon::readSceneInput(uint policy) {
	SceneInput input;
	_vm->_util->getMouseState(&input.x, &input.y, &input.buttons);
	if (input.buttons == kMouseButtonsRight && _rightPress == kRightIgnored)
		input.buttons = kMouseButtonsNone;
	input.keys = _keyboard.heldKeys();
	input.awaitingRelease = (policy & kWaitNameMouseRelease) && (input.buttons & kMouseButtonsLeft);
	input.key = input.awaitingRelease ? 0 : _vm->_util->checkKey();
	if (_page.blocksControls() || _page.menuRequested()) {
		if (input.buttons == kMouseButtonsNone && input.keys == 0)
			_freshInput = false;
		input.pressed = readPagePresses(input.key) & kActionSkipLevel;
		if (_page.menuRequested()) {
			input.pressed |= kActionMenu;
			_page.clearPress();
		}
		input.activation = false;
		input.buttons = kMouseButtonsNone;
		input.keys = input.key = 0;
		return input;
	}
	// Keypad Enter submits after the last buffered letter, like Return.
	input.pressed = _keyboard.typing() && (input.awaitingRelease || input.key) ? 0 : _keyboard.takePresses();
	if (policy & kFlushCharacters) {
		// Reveal and the completed ending discard ordinary buffered characters.
		int16 next;
		while (_vm->_util->checkKey(next))
			if (next == kKeyEscape)
				input.key = next;
	}
	input.activation = false;
	if (_freshInput) {
		if (input.buttons == kMouseButtonsNone && input.keys == 0)
			_freshInput = false;
		_activations.clear();
		input.buttons = kMouseButtonsNone;
		input.keys = 0;
		input.pressed &= kActionSkipLevel;
		input.key = 0;
	} else if (!_activations.empty()) {
		const Activation &press = _activations.front();
		input.x = press.x;
		input.y = press.y;
		input.activation = press.buttons == kMouseButtonsLeft;
		if (press.buttons == kMouseButtonsRight)
			input.pressed |= kActionMenu;
		_activations.pop_front();
	}
	if (_page.actionCaption() && (input.pressed & (_sceneKind == kSceneForest ? kActionConfirm : kActionContinue)))
		_page.requestAdvance();
	return input;
}

uint32 OnceUpon::readPagePresses(int16 key) {
	const uint32 actions = _keyboard.takePresses();
	_page.actions(actions);
	for (Common::List<Activation>::const_iterator it = _activations.begin(); it != _activations.end(); ++it)
		if (it->buttons == kMouseButtonsRight)
			_page.requestMenu();
	_activations.clear();

	do {
		if (key)
			_page.keyDown(key);
	} while (_vm->_util->checkKey(key));
#ifdef USE_TTS
	if (_page.advanceRequested())
		_narration.cancel();
#endif
	return actions;
}

void OnceUpon::openPreparedPage() {
	if (_page.blocksControls() || _page.preparedBlocksControls())
		readPagePresses();
#ifdef USE_TTS
	_narration.cancel();
#endif
	_page.publish();
	// Input polled before publication belongs to the previous caption.
	if (_page.actionCaption())
		_keyboard.clearPress(_sceneKind == kSceneForest ? kActionConfirm : kActionContinue);
}

void OnceUpon::publishPreparedPage() {
	if (!_page.hasPrepared() || _palette.holdingBlack() || _menuInputActive || _paused)
		return;
	// Assign queued presses to the old page before the new pixels reach the screen.
	_vm->_util->processInput();
	if (_pendingRestore || _vm->shouldQuit() || _paused || _menuInputActive)
		return;
	openPreparedPage();
	_vm->_video->retrace();
}

void OnceUpon::pollFreshInput() {
	_page.clearPress();
	_activations.clear();
	_keyboard.takePresses();
	_freshInput = true;
	if (!_pendingRestore) {
		_vm->_util->processInput();
		discardCharacters();
	}
}

void OnceUpon::pauseChanged(bool paused, uint32) {
	// RuntimeClock tracks the pause interval itself.
	if (paused == _paused)
		return;
	_paused = paused;
	_page.clearPress();
	_keyboard.releaseActions();
	if (paused) {
		pauseGameplay();
#ifdef USE_TTS
		cancelNarration();
#endif
	} else {
		_clock.resume();
		pollFreshInput();
	}
}

bool OnceUpon::handleKeyEvent(const Common::Event &event) {
	if (event.type != Common::EVENT_KEYDOWN)
		return false;
	if (event.kbdRepeat)
		return _menuInputActive || !_scene || !_scene->acceptsKeyRepeat(event.kbd);
	if (_keyboard.typing())
		return false;

	// Unbound shortcuts must not reach gameplay through Gob's key translation.
	switch (event.kbd.keycode) {
	case Common::KEYCODE_F5:
	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_SPACE:
	case Common::KEYCODE_UP:
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_RIGHT:
		return true;
	default:
		return false;
	}
}

void OnceUpon::handleFocusLost() {
	// Discard only events preceding the focus loss in Gob's input queue.
	_vm->_util->initInput();
	_activations.clear();
	_page.clearPress();
	_menuIgnoredButtons = kMouseButtonsBoth;
	_rightPress = kRightIgnored;
}

void OnceUpon::handleMouseDown(int16 x, int16 y, MouseButtons buttons) {
	MouseButtons held;
	int16 mouseX, mouseY;
	_vm->_util->getMouseState(&mouseX, &mouseY, &held);
	if (held & buttons)
		return;

	if (buttons == kMouseButtonsRight) {
		_rightPress = (held & kMouseButtonsLeft) ? kRightIgnored : kRightUnqueued;
		if (_rightPress == kRightIgnored)
			return;
	} else if (held & kMouseButtonsRight) {
		// The still-held right press belongs to this chord, even if it arrived first.
		_page.cancelRightPress();
		if (_rightPress == kRightQueued && !_activations.empty())
			_activations.pop_back();
		_rightPress = kRightIgnored;
	}

	if (_menuInputActive) {
		_menuIgnoredButtons = (MouseButtons)((uint32)_menuIgnoredButtons & (uint32)held);
		if (_menuIgnoredButtons & buttons)
			return;
	} else if (_page.blocksControls() ||
			(_page.actionCaption() && _sceneKind == kSceneForest && buttons == kMouseButtonsLeft)) {
		if (!_paused)
			_page.mouseDown(buttons);
		return;
	} else if ((_scene && _scene->activateMovie(buttons)) || !_acceptActivations || _freshInput) {
		return;
	}

	if (_activations.size() >= 16)
		return;
	Activation activation;
	activation.x = x + _vm->_video->_scrollOffsetX - _vm->_video->_screenDeltaX;
	activation.y = y + _vm->_video->_scrollOffsetY - _vm->_video->_screenDeltaY;
	activation.buttons = buttons;
	_activations.push_back(activation);
	if (buttons == kMouseButtonsRight)
		_rightPress = kRightQueued;
}

} // End of namespace OnceUpon

} // End of namespace Gob

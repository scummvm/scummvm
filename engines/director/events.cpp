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

#include "common/events.h"
#include "common/keyboard.h"
#include "common/system.h"
#include "common/translation.h"

#include "audio/mixer.h"

#include "gui/message.h"

#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/channel.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/castmember/digitalvideo.h"
#include "director/debugger/debugtools.h"
#include "director/lingo/xtras-cast/textxtra.h"

namespace Director {

int DirectorEngine::getMacTicks() { return (int)(g_system->getMillis() * 60 / 1000.) - _tickBaseline; }

bool DirectorEngine::pollEvent(Common::Event &event) {
	// used by UnitTest XObject
	if (!_injectedEvents.empty()) {
		event = _injectedEvents.remove_at(0);
		return true;
	}
	return g_system->getEventManager()->pollEvent(event);
}

// Drops waiting input of the user. Tells if there was some for the scripts.
bool DirectorEngine::flushInputEvents() {
	Common::Array<Common::Event> others;
	Common::Event event;
	while (pollEvent(event)) {
		if (event.type == Common::EVENT_KEYDOWN) {
			_pressedKeys[event.kbd.keycode] = true;
		} else if (event.type == Common::EVENT_KEYUP) {
			_pressedKeys.erase(event.kbd.keycode);
			if (_heldKey == event.kbd.keycode)
				_heldKey = Common::KEYCODE_INVALID;
		} else if (!Common::isMouseEvent(event)) {
			others.push_back(event);
		}
	}

	_injectedEvents = others;

	bool result = _stage->getCurrentMovie() && _stage->getCurrentMovie()->flushInputEvents();
	for (auto &it : _windowList)
		if (it->getCurrentMovie() && it->getCurrentMovie()->flushInputEvents())
			result = true;
	return result;
}

bool DirectorEngine::processSysEvents(bool captureClick, bool skipWindowManager) {
	debugC(9, kDebugEvents, "\n@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
	debugC(9, kDebugEvents, "@@@@   Processing events");
	debugC(9, kDebugEvents, "@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");

	Common::Event event;
	while (pollEvent(event)) {
		if (Director::DT::isMouseInputIgnored()) {
			if (Common::isMouseEvent(event)) {
				if (event.type == Common::EVENT_LBUTTONDOWN) {
					Window *window = g_director->getCurrentWindow();
					Score *score = window->getCurrentMovie()->getScore();
					uint16 spriteId = 0;

					if (g_director->getVersion() < 400)
						spriteId = score->getActiveSpriteIDFromPos(event.mouse);
					else
						spriteId = score->getMouseSpriteIDFromPos(event.mouse);

					Director::DT::setSelectedChannel(spriteId);
					window->render(true);
				}
				continue;
			}
		}

		if (skipWindowManager || !_wm->processEvent(event)) {
			// We only want to handle these events if the event
			// wasn't handled by the window manager.
			switch (event.type) {
			case Common::EVENT_MOUSEMOVE:
				if (_cursorWindow) {
					// The cursor is no longer in a window.
					// Set it to the default arrow cursor.
					_wm->replaceCursor(Graphics::kMacCursorArrow);
					_cursorWindow = nullptr;
				}
				break;
			default:
				break;
			}
		}

		// We want to handle these events regardless.
		switch (event.type) {
		case Common::EVENT_MOUSEMOVE:
			_isCursorObscured = false;
			break;
		case Common::EVENT_QUIT:
			processEventQUIT();
			if (captureClick)
				return true;
			break;
		case Common::EVENT_FOCUS_GAINED:
		case Common::EVENT_FOCUS_LOST:
			processFocusEvent(event.type == Common::EVENT_FOCUS_GAINED);
			break;
		case Common::EVENT_LBUTTONDOWN:
		case Common::EVENT_RBUTTONDOWN:
		case Common::EVENT_KEYDOWN:
			if (captureClick)
				return true;
			break;
		default:
			break;
		}
	}

	return false;
}

// The movies on the stage and in all windows get it once per change
void DirectorEngine::processFocusEvent(bool isActive) {
	if (isActive == _isActive || getVersion() < 700)
		return;

	_isActive = isActive;
	const LEvent event = isActive ? kEventActivateApplication : kEventDeactivateApplication;
	if (_stage->getCurrentMovie())
		_stage->getCurrentMovie()->queueInputEvent(event, 0, Common::Point(-1, -1));
	for (uint i = 0; i < _windowList.size(); i++) {
		if (_windowList[i]->getCurrentMovie())
			_windowList[i]->getCurrentMovie()->queueInputEvent(event, 0, Common::Point(-1, -1));
	}
}

void DirectorEngine::processEventQUIT() {
	// While a movie is loaded there is none. run() stops the next one then
	if (!_stage->getCurrentMovie())
		return;

	if (g_lingo->_exitLock) {
		Common::U32String message = _("The game prevents quitting at this moment. Are you sure you want to quit anyway?");
		GUI::MessageDialog dialog(message, _("Yes"), _("No"));

		g_system->getEventManager()->resetQuit(); // Clear the quit event
		_mixer->pauseAll(true);

		int result = dialog.runModal();
		if (result == GUI::kMessageOK)
			_stage->getCurrentMovie()->getScore()->_playState = kPlayStopped;
		_mixer->pauseAll(false);
	} else {
		_stage->getCurrentMovie()->getScore()->_playState = kPlayStopped;
	}
}

bool Window::processSysEvent(Common::Event &event) {
	bool flag = false;

	if (g_lingo) {
		Window *prev = g_director->getCurrentWindow();
		prev->incRefCount();
		g_director->setCurrentWindow(this);
		g_lingo->switchStateFromWindow();

		Common::Event movieEvent = event;
		if (Common::isMouseEvent(event) && event.mouse != Common::Point(-1, -1)) {
			// The position counts from the frame of the window, not from its content
			const Common::Rect &frame = _window->getDimensions(), &content = _window->getInnerDimensions();
			movieEvent.mouse = toMoviePos(event.mouse + Common::Point(frame.left - content.left, frame.top - content.top));
		}

		if (_currentMovie && _currentMovie->processSysEvent(movieEvent))
			flag = true;

		g_director->setCurrentWindow(prev);
		prev->decRefCount();
		g_lingo->switchStateFromWindow();
	}

	return flag;
}

// Clicks in the control bar of a video don't reach the movie
bool Movie::processControlBar(const Common::Event &event) {
	Common::Rect bar;
	const Common::Array<Channel *> &channels = _score->_channels;

	if (event.type == Common::EVENT_LBUTTONDOWN && !_vm->_wm->isActivatingClick()) {
		for (int i = (int)channels.size() - 1; i >= 0; i--) {
			DigitalVideoCastMember *video = channels[i]->getControlBar(bar);
			if (video && bar.contains(event.mouse) && !video->ignoresControlBar(channels[i])) {
				video->setChannel(channels[i]);
				_controlBarChannel = i;
				_controlBarDragged = video->clickControlBar(event.mouse.x - bar.left, bar.width());
				return true;
			}
		}
	} else if (_controlBarChannel != -1 && (event.type == Common::EVENT_MOUSEMOVE || event.type == Common::EVENT_LBUTTONUP)) {
		DigitalVideoCastMember *video = _controlBarChannel < (int)channels.size() ? channels[_controlBarChannel]->getControlBar(bar) : nullptr;
		if (video && _controlBarDragged)
			video->dragControlBar(event.mouse.x - bar.left, bar.width());
		if (event.type == Common::EVENT_LBUTTONUP)
			_controlBarChannel = -1;
		return true;
	}

	return false;
}

// Tab goes to the next field with autoTab, and does nothing in others
bool Movie::leaveField() {
	const uint16 current = _score->getSpriteIDOfActiveWidget();
	const Common::Array<Channel *> &channels = _score->_channels;
	const Sprite *sprite = current ? channels[current]->_sprite : nullptr;
	if (!sprite || !sprite->_cast || sprite->_cast->_type != kCastText)
		return false;

	for (uint i = 1; sprite->isAutoTab() && i < channels.size(); i++) {
		const uint id = (current + i) % channels.size();
		Channel *next = channels[id];
		if (!next->_sprite->_cast || !next->_visible || !next->_sprite->getEditable())
			continue;

		if (next->_sprite->_cast->_type == kCastText && next->_widget) {
			const int selection = next->_sprite->isAutoTab() ? -1 : 0;
			static_cast<Graphics::MacText *>(next->_widget)->setSelRange(selection, selection);
			_vm->_wm->setActiveWidget(next->_widget);
			break;
		} else if (next->_sprite->_cast->_type == kCastXtra) {
			TextXtra::getKeyboardFocus();	// Tell it about this field
			TextXtra::setKeyboardFocus(id, true);
			break;
		}
	}

	return true;
}

// Before Director 7 a held sprite goes to the mouse in every frame, also if that rests
void Movie::dragHeldSprite() {
	if (_vm->getVersion() >= 200 && _vm->getVersion() < 700 && _currentDraggedChannel && _currentDraggedChannel->_sprite->_moveable)
		dragSprite(_window->getMousePos());
}

void Movie::dragSprite(const Common::Point &mousePos) {
	const Common::Point pos = _currentDraggedChannel->constrainPosition(_draggingSpriteOffset + mousePos);
	_currentDraggedChannel->setPosition(pos.x, pos.y);
	_currentDraggedChannel->_sprite->_isDragged = true;
	_currentDraggedChannel->setDirty();
}

void Movie::processRollovers() {
	if (g_director->getVersion() < 500)
		return;

	if (g_director->getVersion() < 600) {
		// In D5, these events are only generated if a mouse button is pressed
		if (DT::isMouseInputIgnored() || g_system->getEventManager()->getButtonState() == 0)
			return;
	} else if (_lastMousePos != Common::Point(0, 0)) {
		// Sprites can come to the mouse, too. The position is 0, 0 until the first event
		_currentHoveredSpriteId = _score->getRolloverSpriteIDFromPos(_lastMousePos);
	}

	if (_currentHoveredSpriteId == _lastEnteredChannelId)
		return;

	const uint16 left = _lastEnteredChannelId;
	_lastEnteredChannelId = _currentHoveredSpriteId;
	if (left)
		processEvent(kEventMouseLeave, left);
	if (_lastEnteredChannelId)
		processEvent(kEventMouseEnter, _lastEnteredChannelId);
}

// Since Director 7 also sprites without a text have the keyboard focus
static uint16 getKeySprite() {
	const uint16 active = g_director->getCurrentMovie()->getScore()->getSpriteIDOfActiveWidget();
	return active || g_director->getVersion() < 700 ? active : MAX(TextXtra::getKeyboardFocus(), 0);
}

void Movie::sendKeyToMembers(const Common::KeyState &key, bool isDown) {
	for (uint i = 1; i < _score->_channels.size(); i++) {
		Channel *channel = _score->_channels[i];
		if (channel->_sprite->_cast)
			channel->_sprite->_cast->trackKey(channel, key, isDown);
	}
}

bool Movie::processSysEvent(Common::Event &event) {
	// When in GUI message box is being shown, movie may record clicking on the message box as a movie event
	// Make sure that these events (mouseUp, mouseDown) are not recorded in the movie
	if (_inGuiMessageBox) {
		return false;
	}

	Score *sc = getScore();
	if (processControlBar(event))
		return true;

	uint16 spriteId = 0;
	bool result = true;

	if (Common::isMouseEvent(event) && event.mouse != Common::Point(-1, -1)) {
		if (g_director->getVersion() < 400)
			spriteId = _score->getActiveSpriteIDFromPos(event.mouse);
		else
			spriteId = _score->getMouseSpriteIDFromPos(event.mouse);

		_currentHoveredSpriteId = g_director->getVersion() < 600 ? spriteId : _score->getRolloverSpriteIDFromPos(event.mouse);
		_lastMousePos = event.mouse;
	}

	Common::Point pos;

	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		pos = event.mouse;
		if (g_director->_wm->_mouseDown && g_director->getVersion() >= 700)
			TextXtra::dragMouse(_lastClickedSpriteId, pos);

		_lastEventTime = g_director->getMacTicks();
		_lastRollTime =	 _lastEventTime;

		if (_vm->getCursorWindow() != _window) {
			// Cursor just entered this window. Force a cursor update.
			_vm->setCursorWindow(_window);
			sc->renderCursor(pos, true);
		} else {
			sc->renderCursor(pos);
		}

		// hiliteChannelId is specified for BitMap castmember, so we deal with them separately with other castmember
		// if we are moving out of bounds, then we don't hilite it anymore
		if (_currentHiliteChannelId && (sc->_channels[_currentHiliteChannelId]->isMouseIn(pos) != kCollisionYes)) {
			g_director->getCurrentWindow()->setDirty(true);
			sc->_channels[_currentHiliteChannelId]->setDirty();
			_currentHiliteChannelId = 0;
		}

		// for the list style button, we still have chance to trigger events though button.
		if (!(g_director->_wm->_mode & Graphics::kWMModeButtonDialogStyle) && g_director->_wm->_mouseDown && g_director->_wm->_hilitingWidget) {
			if (spriteId > 0 && sc->_channels[spriteId]->_sprite->shouldHilite()
					&& (!getInvertStyleVW() || spriteId == _currentMouseDownChannelId)) {
				_currentHiliteChannelId = spriteId;
				g_director->getCurrentWindow()->setDirty(true);
				sc->_channels[_currentHiliteChannelId]->setDirty();
			}
		}

		if (_currentDraggedChannel) {
			if (!_currentDraggedChannel->_sprite->_moveable) {
				_currentDraggedChannel = nullptr;
			} else if (event.mouse != _lastDragPos) {
				// Scripts can place the sprite while the mouse rests
				_lastDragPos = event.mouse;
				dragSprite(event.mouse);
			}
		}

		return result;

	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_RBUTTONDOWN:
		pos = event.mouse;
		if (sc->_waitForClick) {
			sc->_waitForClick = false;
			sc->renderCursor(pos, true);
		} else {
			pos = event.mouse;
			if (!spriteId && !getMainLingoArch()->primaryEventHandlers.contains(kEventMouseDown))
				_window->skipOverviewColumn();

			// FIXME: Check if these are tracked with the right mouse button
			_lastEventTime = g_director->getMacTicks();
			_lastClickTime2 = _lastClickTime;
			_lastClickTime = _lastEventTime;
			_lastClickReset = _lastEventTime;
			_lastClickPos = pos;
			if (_timeOutMouse)
				_lastTimeOut = _lastEventTime;

			LEvent ev = kEventMouseDown;
			// In D5 and up, right mouse clicks don't trigger the mouseDown handler.
			// They are caught by the rightMouseDown handler only.
			if ((g_director->getVersion() >= 500) && event.type == Common::EVENT_RBUTTONDOWN)
				ev = kEventRightMouseDown;

			if (g_director->getVersion() >= 500 && event.type == Common::EVENT_LBUTTONDOWN && _vm->_emulateMultiButtonMouse) {
				if (g_director->getPlatform() == Common::kPlatformMacintosh) {
					// On Mac, when the mouse button and Control key are pressed
					// at the same time, this simulates right button click
					if (_vm->_keyFlags & Common::KBD_CTRL) {
						ev = kEventRightMouseDown;
					}
				}
			}

			debugC(3, kDebugEvents, "Movie::processSysEvent(): Button Down @(%d, %d), movie '%s'", pos.x, pos.y, _macName.c_str());
			result = processInputEvent(ev, 0, pos);
			if (ev == kEventMouseDown && g_director->getVersion() >= 700)
				TextXtra::handleMouse(spriteId, pos, true);
			if (ev == kEventMouseDown && spriteId && sc->_channels[spriteId]->_sprite->_cast)
				sc->_channels[spriteId]->_sprite->_cast->processMouseDown(sc->_channels[spriteId]);

			// D5 has special behavior here
			if (g_director->getVersion() >= 500 && g_director->getVersion() < 600) {
				if (_lastClickedSpriteId)
					processInputEvent(kEventMouseEnter, _lastClickedSpriteId, pos);
			}
		}

		return result;

	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_RBUTTONUP:
		{
			pos = event.mouse;

			debugC(3, kDebugEvents, "Movie::processSysEvent(): Button Up @(%d, %d), movie '%s'", pos.x, pos.y, _macName.c_str());

			LEvent ev = kEventMouseUp;
			// In D5 and up, right mouse clicks don't trigger the mouseUp handler.
			// They are caught by the rightMouseUp handler only.
			if ((g_director->getVersion() >= 500) && event.type == Common::EVENT_RBUTTONUP)
				ev = kEventRightMouseUp;

			if (g_director->getVersion() >= 500 && event.type == Common::EVENT_LBUTTONUP && _vm->_emulateMultiButtonMouse) {
				if (g_director->getPlatform() == Common::kPlatformMacintosh) {
					// On Mac, when the mouse button and Control key are pressed
					// at the same time, this simulates right button click
					if (_vm->_keyFlags & Common::KBD_CTRL) {
						ev = kEventRightMouseUp;
					}
				}
			}

			if (ev == kEventMouseUp && g_director->getVersion() >= 700)
				TextXtra::handleMouse(_lastClickedSpriteId, pos, false);
			if (g_director->getVersion() >= 600 && _lastClickedSpriteId && _lastClickedSpriteId != spriteId)
				processInputEvent(kEventMouseUpOutSide, _lastClickedSpriteId, pos);
			result = processInputEvent(ev, 0, pos);

			// D5 has special behavior here
			if (g_director->getVersion() >= 500 && g_director->getVersion() < 600) {
				if (spriteId)
					processInputEvent(kEventMouseLeave, spriteId, pos);
			}

			sc->renderCursor(pos);
		}
		return result;

	case Common::EVENT_KEYDOWN:
		_vm->_pressedKeys[event.kbd.keycode] = true;
		_vm->_keyFlags = event.kbd.flags;
		sendKeyToMembers(event.kbd, true);

		if (event.kbd.keycode == Common::KEYCODE_LSHIFT || event.kbd.keycode == Common::KEYCODE_RSHIFT ||
			event.kbd.keycode == Common::KEYCODE_LCTRL || event.kbd.keycode == Common::KEYCODE_RCTRL ||
			event.kbd.keycode == Common::KEYCODE_LALT || event.kbd.keycode == Common::KEYCODE_RALT ||
			event.kbd.keycode == Common::KEYCODE_LSUPER || event.kbd.keycode == Common::KEYCODE_RSUPER) {
			// modifier keys don't trigger a KEYDOWN event
			return true;
		}

		_vm->_pressedKeyCode = _vm->_KeyCodes.contains(event.kbd.keycode) ? _vm->_KeyCodes[event.kbd.keycode] : 0;
		_vm->_pressedKey = event.kbd.keycode == Common::KEYCODE_KP_ENTER ? 3 : event.kbd.ascii;

		// While most non-letter keys don't affect "the keyPress", there
		// are some that do and (sadly) we have to account for that.
		switch (event.kbd.keycode) {
		case Common::KEYCODE_LEFT:
			_vm->_pressedKey = 28;
			break;
		case Common::KEYCODE_RIGHT:
			_vm->_pressedKey = 29;
			break;
		case Common::KEYCODE_UP:
			_vm->_pressedKey = 30;
			break;
		case Common::KEYCODE_DOWN:
			_vm->_pressedKey = 31;
			break;
		default:
			break;
		}

		_vm->_heldKey = event.kbd.keycode;

		if (_window->_acceleratorTakesKeys) {
			if (event.kbd.keycode == Common::KEYCODE_PERIOD && (event.kbd.flags & (Common::KBD_CTRL | Common::KBD_META)))
				_window->_acceleratorTakesKeys = false;
			return true;
		}

		debugC(1, kDebugEvents, "Movie::processEvent(): movie '%s', keycode: %d", _macName.c_str(), _vm->_pressedKeyCode);

		_lastEventTime = g_director->getMacTicks();
		_lastKeyTime = _lastEventTime;
		if (_timeOutKeyDown)
			_lastTimeOut = _lastEventTime;

		result = processInputEvent(kEventKeyDown, getKeySprite());
		if (result && event.kbd.keycode == Common::KEYCODE_TAB && leaveField())
			result = false;
		if (!sc->_acceptsKeysVW)
			result = false;

		// Hidden while text is typed in Director 2 to 4 for Mac, not in 6 and later
		if (result && _vm->getVersion() < 500 && _vm->getPlatform() == Common::kPlatformMacintosh && _vm->_wm->getActiveWidget() && _vm->_wm->getActiveWidget()->isEditable())
			_vm->_isCursorObscured = true;
		g_director->loadSlowdownCooloff();
		return result;

	case Common::EVENT_KEYUP:
		_vm->_pressedKeys.erase(event.kbd.keycode);
		if (_vm->_heldKey == event.kbd.keycode)
			_vm->_heldKey = Common::KEYCODE_INVALID;
		sendKeyToMembers(event.kbd, false);
		result = processInputEvent(kEventKeyUp, getKeySprite());
		_vm->_keyFlags = event.kbd.flags;
		return result;

	default:
		break;
	}

	return false;
}

bool Window::processWMEvent(Graphics::WindowClick click, Common::Event &event) {
	bool flag = false;
	switch (click) {
	case Graphics::kBorderCloseButton:
		if (_currentMovie && event.type == Common::EVENT_LBUTTONUP) {
			_currentMovie->processEvent(kEventCloseWindow, 0);
			setVisible(false);

			// Later versions leave the other windows inactive
			if (isMacDirector7()) {
				const Common::List<Graphics::BaseMacWindow *> &windows = _wm->getWindowStack();
				for (auto it = windows.reverse_begin(); it != windows.end(); --it) {
					if ((*it)->isVisible() && *it != _vm->getStage()->getMacWindow()) {
						_wm->setActiveWindow((*it)->getId());
						break;
					}
				}
			}

			flag = true;
		}
		break;

	case Graphics::kBorderActivate:
		drawSizeBox();
		if (!_isActivationIgnored)
			sendWindowEvent(kEventActivateWindow);
		flag = true;
		break;

	case Graphics::kBorderDeactivate:
		drawSizeBox();
		if (!_isActivationIgnored)
			sendWindowEvent(kEventDeactivateWindow);
		flag = true;
		break;

	case Graphics::kBorderDragged:
		sendWindowEvent(kEventMoveWindow);
		flag = true;
		break;

	case Graphics::kBorderResizeButton:
		if (event.type == Common::EVENT_MOUSEMOVE) {
			reset();
			render(true);
		}
		return true;	// Not for the movie

	case Graphics::kBorderCollapseButton:
		if (event.type == Common::EVENT_LBUTTONUP && _vm->getPlatform() == Common::kPlatformWindows)
			sendSizeEvents();
		return true;	// Not for the movie

	case Graphics::kBorderResized:
		// Only Windows can move the upper left corner
		if (_window->getPressedPos() != Common::Point(_window->getDimensions().left, _window->getDimensions().top))
			sendSizeEvents();
		else
			sendWindowEvent(kEventResizeWindow);

		flag = true;
		break;

	case Graphics::kBorderMaximizeButton:
		if (event.type == Common::EVENT_LBUTTONUP) {
			reset();
			render(true);
			if (_vm->getPlatform() == Common::kPlatformWindows)
				sendSizeEvents();
			else
				sendWindowEvent(kEventZoomWindow);

			flag = true;
			break;
		}
		break;
	default:
		break;
	}

	flag |= processSysEvent(event);
	return flag;
}

// The handlers of these events run at once, in the middle of the script which shows or hides the window
void Window::show() {
	const bool wasShown = isShown();
	_isActivationIgnored = _isActiveBehind || (!wasShown && (isWindowsDirector6() || isWindowsDirector7()));
	Window *previous = !wasShown && isWindowsDirector7() && _vm->getVersion() >= 1000 ? _vm->getActiveWindow() : nullptr;
	if (previous && previous != this)
		previous->_isActivationIgnored = true;
	else if (_isActiveBehind)
		_vm->getStage()->_isActivationIgnored = true;

	setVisible(true);
	_isActiveBehind = false;
	_isActivationIgnored = false;
	_vm->getStage()->_isActivationIgnored = false;

	if (previous && previous != this) {
		previous->_isActivationIgnored = false;
		if (previous->_currentMovie)
			previous->_currentMovie->processEvent(kEventDeactivateWindow);
	}

	if (wasShown || !_currentMovie || _isStage || _vm->getVersion() < 500)
		return;

	if (isWindowsDirector7()) {
		_currentMovie->processEvent(kEventActivateWindow);

		if (!_wasOpened) {
			_wasOpened = true;
			_currentMovie->processEvent(kEventResizeWindow);
			_currentMovie->processEvent(kEventMoveWindow);
		}
	}

	_currentMovie->processEvent(kEventOpenWindow);
	if (isWindowsDirector6())
		sendWindowEvent(kEventActivateWindow);
}

void Window::hide() {
	const bool wasShown = isShown();
	const bool wasActive = _window->isActive();
	setVisible(false);
	if (!wasShown || !_currentMovie || _isStage || _vm->getVersion() < 500)
		return;

	// Windows tells an active window about it as well
	const bool hasNext = wasActive && _vm->getVersion() >= 1000;
	if (isWindowsDirector7() && wasActive) {
		_currentMovie->processEvent(kEventDeactivateWindow);
		if (hasNext)
			activateNext();
	}

	if (_vm->getVersion() >= 700)
		_currentMovie->processEvent(kEventDeactivateWindow);
	_currentMovie->processEvent(kEventCloseWindow);
	if (isWindowsDirector6() && wasActive)
		_currentMovie->queueInputEvent(kEventDeactivateWindow, 0, Common::Point(-1, -1));

	if (hasNext && !isWindowsDirector7()) {
		_currentMovie->queueInputEvent(kEventDeactivateWindow, 0, Common::Point(-1, -1));
		activateNext();
	}
}

// On the Mac the window of the player gets active when the movie is there already
void Window::sendFirstActivation() {
	if (!_wasOpened && _isStage && _vm->getVersion() >= 1000 && _vm->getPlatform() == Common::kPlatformMacintosh)
		sendWindowEvent(kEventActivateWindow);
	_wasOpened |= _isStage;
}

// Since version 10 the window in front, or the stage, takes the place of an active one which is gone
void Window::activateNext() {
	Window *next = _vm->getFrontWindow();
	_isActivationIgnored = true;
	next->_isActivationIgnored = isWindowsDirector7();
	_wm->setActiveWindow(next->getId(), false);
	_isActivationIgnored = false;
	next->_isActivationIgnored = false;
	if (isWindowsDirector7() && next->_currentMovie)
		next->_currentMovie->processEvent(kEventActivateWindow);
}

// The order of the windows doesn't change the active one in the later versions for Windows
void Window::moveToBack() {
	if (isWindowsDirector7() && _window->isActive())
		_isActiveBehind = true;
	_isActivationIgnored = _isActiveBehind;
	_vm->getStage()->_isActivationIgnored = _isActiveBehind;
	_wm->moveWindowToBack(getId());
	_isActivationIgnored = false;
	_vm->getStage()->_isActivationIgnored = false;
}

// Windows also reports the new place, and the way back only as a new place and size
void Window::sendSizeEvents() {
	const bool isMinimized = _window->isMinimized();
	const bool isBig = _window->isZoomed() && !isMinimized;

	const bool isOld = _vm->getVersion() < 700;
	if (isOld)
		sendWindowEvent(kEventResizeWindow);
	sendWindowEvent(kEventMoveWindow);
	if (!isOld && !isMinimized && !isBig)
		sendWindowEvent(kEventResizeWindow);
	if (isMinimized || isBig)
		sendWindowEvent(kEventZoomWindow);

	if (isMinimized) {
		// The next window gets active, which sends the event
		const Common::List<Graphics::BaseMacWindow *> &windows = _wm->getWindowStack();
		for (auto it = windows.reverse_begin(); it != windows.end(); --it) {
			if ((*it)->isVisible() && *it != _window) {
				_wm->setActiveWindow((*it)->getId(), false);
				break;
			}
		}
	} else if (_wasMinimized) {
		sendWindowEvent(kEventActivateWindow);
	}

	_wasMinimized = isMinimized;
}

void Window::sendWindowEvent(LEvent event) {
	// Built-in window events introduced in D5.
	// Could fire if lower-version has a similarly named event.
	if (_vm->getVersion() < 500)
		return;

	// The one on the stage gets them since version 10
	if (_currentMovie && _window->isVisible() && (!_isStage || _vm->getVersion() >= 1000)) {
		// We cannot call processEvent here directly because it might
		// be called from within another event processing (like 'on startMovie'	)
		// which would mess up the Lingo state.
		_currentMovie->queueInputEvent(event, 0, Common::Point(-1, -1));
	}
}


} // End of namespace Director

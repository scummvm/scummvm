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

#include "common/scummsys.h"

#if defined(SDL_BACKEND)

#include "backends/events/sdl/sdl-events.h"
#include "backends/platform/sdl/sdl.h"
#include "backends/graphics/sdl/sdl-graphics.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/textconsole.h"
#include "common/fs.h"
#include "engines/engine.h"
#include "gui/gui-manager.h"

SdlEventSource::~SdlEventSource() {
	closeJoystick();
}

#if SDL_VERSION_ATLEAST(2, 0, 0)
void SdlEventSource::acquireImeCompositionControl() {
	if (_imeCompositionEnabled)
		cancelImeComposition(Common::ImeComposition::kDiscardAll);

	// Synchronize the first controlled scope with the existing native text-input
	// state. SDL text input is also used for non-IME text such as dead keys and
	// non-English layouts, so an acquisition must not unconditionally stop it.
	if (_imeCompositionControlStateStack.empty()) {
#if SDL_VERSION_ATLEAST(3, 0, 0)
		SDL_Window *window = _graphicsManager ? _graphicsManager->getWindow()->getSDLWindow() : nullptr;
		_textInputEnabled = window && SDL_TextInputActive(window);
#else
		_textInputEnabled = SDL_IsTextInputActive() == SDL_TRUE;
#endif
	}

	// Every nested owner starts with composition disabled. Preserve ordinary
	// text input only when it was already active without composition. If the
	// outer owner was composing, stopping text input below also cancels that
	// unfinished native composition.
	const ImeCompositionControlState previousState(_imeCompositionEnabled, _textInputEnabled);
	const bool textInputEnabledWithoutComposition =
		!previousState.compositionEnabled && previousState.textInputEnabled;
	_imeCompositionControlStateStack.push(previousState);
	_imeCompositionEnabled = false;
	_textInputEnabled = textInputEnabledWithoutComposition;
	applyNativeTextInputState();
}

void SdlEventSource::setImeCompositionArea(const Common::Rect &area) {
	if (!_graphicsManager)
		return;

	const Common::Rect windowArea = _graphicsManager->convertOverlayToSdlWindow(area);
	if (windowArea.isEmpty())
		return;

	SDL_Rect nativeArea;
	nativeArea.x = windowArea.left;
	nativeArea.y = windowArea.top;
	nativeArea.w = windowArea.width();
	nativeArea.h = windowArea.height();

#if SDL_VERSION_ATLEAST(3, 0, 0)
	SDL_Window *window = _graphicsManager->getWindow()->getSDLWindow();
	if (!SDL_SetTextInputArea(window, &nativeArea, 0))
		warning("Could not set SDL text input area: %s", SDL_GetError());
#else
	SDL_SetTextInputRect(&nativeArea);
#endif
}

void SdlEventSource::setImeCompositionEnabled(bool enable) {
	// The feature state is meaningful only inside a controlled input scope.
	// Enabling it does not acquire another scope.
	if (_imeCompositionControlStateStack.empty())
		return;

	const ImeCompositionControlState &previousState = _imeCompositionControlStateStack.top();
	const bool textInputEnabledWithoutComposition =
		!previousState.compositionEnabled && previousState.textInputEnabled;

	if (!enable && _imeCompositionEnabled)
		cancelImeComposition(Common::ImeComposition::kDiscardAll);

	_imeCompositionEnabled = enable;
	_textInputEnabled = enable || textInputEnabledWithoutComposition;
	applyNativeTextInputState();
}

void SdlEventSource::cancelImeComposition(Common::ImeComposition::EventPurge purge) {
	if (!_imeCompositionEnabled || !_textInputEnabled)
		return;

	_queuedImeCancellation = false;
#if SDL_VERSION_ATLEAST(3, 0, 0)
	SDL_Window *window = _graphicsManager ? _graphicsManager->getWindow()->getSDLWindow() : nullptr;
	if (window && !SDL_ClearComposition(window))
		warning("Could not clear SDL text composition: %s", SDL_GetError());
#elif SDL_VERSION_ATLEAST(2, 0, 22)
	SDL_ClearComposition();
#else
	// Older SDL 2 can only cancel by restarting input.
	// SDL_StopTextInput() also flushes SDL_TEXTINPUT, so leave pending commits in place.
	if (purge == Common::ImeComposition::kDiscardAll || !SDL_HasEvent(SDL_TEXTINPUT)) {
		_textInputEnabled = false;
		applyNativeTextInputState();
		_textInputEnabled = true;
		applyNativeTextInputState();
	}
#endif
	discardNativeTextInputEvents(purge);
	// The dispatcher may already have drained SDL into the Common queue.
	if (g_system->getEventManager())
		g_system->getEventManager()->purgeImeCompositionEvents(purge);
}

void SdlEventSource::releaseImeCompositionControl() {
	if (_imeCompositionControlStateStack.empty())
		return;

	const ImeCompositionControlState previousState = _imeCompositionControlStateStack.pop();

	// Do not let an unfinished composition owned by the closing scope leak into
	// an outer text-input session.
	if (_imeCompositionEnabled)
		cancelImeComposition(Common::ImeComposition::kDiscardAll);

	// Restore both parts of the saved state. The outermost pop therefore returns
	// SDL to the native text-input state observed by the first acquisition.
	_imeCompositionEnabled = previousState.compositionEnabled;
	_textInputEnabled = previousState.textInputEnabled;
	applyNativeTextInputState();
}

void SdlEventSource::applyNativeTextInputState() {
#if SDL_VERSION_ATLEAST(3, 0, 0)
	SDL_Window *window = _graphicsManager ? _graphicsManager->getWindow()->getSDLWindow() : nullptr;
	if (!window)
		return;

	if (_textInputEnabled) {
		if (!SDL_TextInputActive(window) && !SDL_StartTextInput(window)) {
			warning("Could not start SDL text input: %s", SDL_GetError());
			_textInputEnabled = false;
			_imeCompositionEnabled = false;
		}
	} else {
		if (SDL_TextInputActive(window) && !SDL_StopTextInput(window))
			warning("Could not stop SDL text input: %s", SDL_GetError());
		discardNativeTextInputEvents(Common::ImeComposition::kDiscardAll);
	}
#else
	if (_textInputEnabled) {
		if (!SDL_IsTextInputActive()) {
			SDL_StartTextInput();
			if (!SDL_IsTextInputActive()) {
				warning("Could not start SDL text input: %s", SDL_GetError());
				_textInputEnabled = false;
				_imeCompositionEnabled = false;
			}
		}
	} else {
		if (SDL_IsTextInputActive())
			SDL_StopTextInput();
		discardNativeTextInputEvents(Common::ImeComposition::kDiscardAll);
	}
#endif
}

void SdlEventSource::discardNativeTextInputEvents(Common::ImeComposition::EventPurge purge) {
#if SDL_VERSION_ATLEAST(3, 0, 0)
	// SDL 3 manages the lifetime of event text internally.
	if (purge == Common::ImeComposition::kDiscardAll)
		SDL_FlushEvent(SDL_EVENT_TEXT_INPUT);
	SDL_FlushEvent(SDL_EVENT_TEXT_EDITING);
#else
	if (purge == Common::ImeComposition::kDiscardAll)
		SDL_FlushEvent(SDL_TEXTINPUT);
	SDL_FlushEvent(SDL_TEXTEDITING);
#if SDL_VERSION_ATLEAST(2, 0, 22)
	// SDL 2 requires the application to free the text of SDL_TEXTEDITING_EXT events.
	// SDL_FlushEvent() would discard the event without freeing its text.
	SDL_Event event;
	while (0 < SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_TEXTEDITING_EXT, SDL_TEXTEDITING_EXT))
		SDL_free(event.editExt.text);
#endif
#endif
}

bool SdlEventSource::pollImeCompositionCancellation(Common::Event &event) {
	if (!_queuedImeCancellation)
		return false;

	_queuedImeCancellation = false;
	event.type = Common::EVENT_IME_COMPOSITION;
	event.imeComposition = Common::ImeComposition(Common::ImeComposition::kCancelled);
	return true;
}

#endif

bool SdlEventSource::processMouseEvent(Common::Event &event, int x, int y, int relx, int rely) {
	_mouseX = x;
	_mouseY = y;

	event.mouse.x = x;
	event.mouse.y = y;
	event.relMouse.x = relx;
	event.relMouse.y = rely;

	if (_graphicsManager) {
		return _graphicsManager->notifyMousePosition(event.mouse);
	}

	return true;
}

#if SDL_VERSION_ATLEAST(2, 0, 0)
Common::Point SdlEventSource::getTouchscreenSize() {
	int windowWidth, windowHeight;
	SDL_GetWindowSize((dynamic_cast<SdlGraphicsManager*>(_graphicsManager))->getWindow()->getSDLWindow(), &windowWidth, &windowHeight);
	return Common::Point(windowWidth, windowHeight);
}

bool SdlEventSource::isTouchPortTouchpadMode(SDL_TouchID port) {
       return g_system->getFeatureState(OSystem::kFeatureTouchpadMode);
}

bool SdlEventSource::isTouchPortActive(SDL_TouchID port) {
	return true;
}

void SdlEventSource::convertTouchXYToGameXY(float touchX, float touchY, int *gameX, int *gameY) {
	int windowWidth, windowHeight;
	SDL_GetWindowSize((dynamic_cast<SdlGraphicsManager*>(_graphicsManager))->getWindow()->getSDLWindow(), &windowWidth, &windowHeight);

	*gameX = windowWidth * touchX;
	*gameY = windowHeight * touchY;
}
#endif

bool SdlEventSource::handleMouseMotion(SDL_Event &ev, Common::Event &event) {
	event.type = Common::EVENT_MOUSEMOVE;

#if defined(MACOSX) && SDL_VERSION_ATLEAST(2, 0, 4)
	// WORKAROUND: macOS 26 sometimes delivers a mouse motion event carrying
	// a stale position, typically replaying an old cursor position when the
	// cursor crosses the window edge shortly after a focus change, which
	// makes the cursor visibly teleport for a frame. This is an Apple bug,
	// reported to SDL as https://github.com/libsdl-org/SDL/issues/15967;
	// SDL works around another form of it (in fullscreen Spaces, SDL commit
	// c39d772a07) by relying on the global mouse position query, which
	// remains correct even when event positions lie. A truthful motion
	// event matches the global mouse position minus the window position (up
	// to a small pipeline lag), so when the two disagree significantly,
	// trust the global position instead of the event.
	//
	// The workaround can be disabled at runtime through
	// OSystem::kFeatureStaleMousePositionWorkaround; the testbed engine
	// does this in EventTests::staleMousePosition() so it can be checked
	// periodically whether the underlying bug still occurs. Once SDL or
	// macOS fixes it, the workaround can be removed.
	//
	// SDL 2.0.4 is required because that is when SDL_GetGlobalMouseState()
	// was introduced. With older SDL (e.g. an SDL 1.2 build via
	// sdl12-compat) the workaround is unavailable and the bug remains.
	if (_staleMousePositionWorkaround) {
		SdlGraphicsManager *gm = dynamic_cast<SdlGraphicsManager *>(_graphicsManager);
		SDL_Window *win = gm ? gm->getWindow()->getSDLWindow() : nullptr;
		bool relativeMode;
		int gx, gy;
#if SDL_VERSION_ATLEAST(3, 0, 0)
		relativeMode = win && SDL_GetWindowRelativeMouseMode(win);
		float fgx, fgy;
		SDL_GetGlobalMouseState(&fgx, &fgy);
		gx = (int)fgx;
		gy = (int)fgy;
#else
		relativeMode = SDL_GetRelativeMouseMode() == SDL_TRUE;
		SDL_GetGlobalMouseState(&gx, &gy);
#endif
		if (win && !relativeMode) {
			int wx, wy, ww, wh;
			SDL_GetWindowPosition(win, &wx, &wy);
			SDL_GetWindowSize(win, &ww, &wh);
			// Clamp to the window like SDL does for motion events at the edges
			const int tx = CLIP<int>(gx - wx, 0, ww - 1);
			const int ty = CLIP<int>(gy - wy, 0, wh - 1);
			if (ABS(tx - (int)ev.motion.x) > 16 || ABS(ty - (int)ev.motion.y) > 16) {
				debug(2, "SdlEventSource: corrected stale mouse position (%d,%d) to (%d,%d)",
						(int)ev.motion.x, (int)ev.motion.y, tx, ty);
				ev.motion.x = tx;
				ev.motion.y = ty;
			}
		}
	}
#endif

	return processMouseEvent(event, ev.motion.x, ev.motion.y, ev.motion.xrel, ev.motion.yrel);
}

bool SdlEventSource::handleMouseButtonDown(SDL_Event &ev, Common::Event &event) {
	if (ev.button.button == SDL_BUTTON_LEFT)
		event.type = Common::EVENT_LBUTTONDOWN;
	else if (ev.button.button == SDL_BUTTON_RIGHT)
		event.type = Common::EVENT_RBUTTONDOWN;
#if defined(SDL_BUTTON_WHEELUP) && defined(SDL_BUTTON_WHEELDOWN)
	else if (ev.button.button == SDL_BUTTON_WHEELUP)
		event.type = Common::EVENT_WHEELUP;
	else if (ev.button.button == SDL_BUTTON_WHEELDOWN)
		event.type = Common::EVENT_WHEELDOWN;
#endif
#if defined(SDL_BUTTON_MIDDLE)
	else if (ev.button.button == SDL_BUTTON_MIDDLE)
		event.type = Common::EVENT_MBUTTONDOWN;
#endif
#if defined(SDL_BUTTON_X1)
	else if (ev.button.button == SDL_BUTTON_X1)
		event.type = Common::EVENT_X1BUTTONDOWN;
#endif
#if defined(SDL_BUTTON_X2)
	else if (ev.button.button == SDL_BUTTON_X2)
		event.type = Common::EVENT_X2BUTTONDOWN;
#endif
	else
		return false;

	return processMouseEvent(event, ev.button.x, ev.button.y);
}

bool SdlEventSource::handleMouseButtonUp(SDL_Event &ev, Common::Event &event) {
	if (ev.button.button == SDL_BUTTON_LEFT)
		event.type = Common::EVENT_LBUTTONUP;
	else if (ev.button.button == SDL_BUTTON_RIGHT)
		event.type = Common::EVENT_RBUTTONUP;
#if defined(SDL_BUTTON_MIDDLE)
	else if (ev.button.button == SDL_BUTTON_MIDDLE)
		event.type = Common::EVENT_MBUTTONUP;
#endif
#if defined(SDL_BUTTON_X1)
	else if (ev.button.button == SDL_BUTTON_X1)
		event.type = Common::EVENT_X1BUTTONUP;
#endif
#if defined(SDL_BUTTON_X2)
	else if (ev.button.button == SDL_BUTTON_X2)
		event.type = Common::EVENT_X2BUTTONUP;
#endif
	else
		return false;

	return processMouseEvent(event, ev.button.x, ev.button.y);
}

bool SdlEventSource::handleSysWMEvent(SDL_Event &ev, Common::Event &event) {
	return false;
}

int SdlEventSource::mapSDLJoystickButtonToOSystem(Uint8 sdlButton) {
	const Common::JoystickButton osystemButtons[] = {
	    Common::JOYSTICK_BUTTON_A,
	    Common::JOYSTICK_BUTTON_B,
	    Common::JOYSTICK_BUTTON_X,
	    Common::JOYSTICK_BUTTON_Y,
	    Common::JOYSTICK_BUTTON_LEFT_SHOULDER,
	    Common::JOYSTICK_BUTTON_RIGHT_SHOULDER,
	    Common::JOYSTICK_BUTTON_BACK,
	    Common::JOYSTICK_BUTTON_START,
	    Common::JOYSTICK_BUTTON_LEFT_STICK,
	    Common::JOYSTICK_BUTTON_RIGHT_STICK
	};

	if (sdlButton >= ARRAYSIZE(osystemButtons)) {
		return -1;
	}

	return osystemButtons[sdlButton];
}

bool SdlEventSource::handleJoyButtonDown(SDL_Event &ev, Common::Event &event) {
	int button = mapSDLJoystickButtonToOSystem(ev.jbutton.button);
	if (button < 0) {
		return false;
	}

	event.type = Common::EVENT_JOYBUTTON_DOWN;
	event.joystick.button = button;

	return true;
}

bool SdlEventSource::handleJoyButtonUp(SDL_Event &ev, Common::Event &event) {
	int button = mapSDLJoystickButtonToOSystem(ev.jbutton.button);
	if (button < 0) {
		return false;
	}

	event.type = Common::EVENT_JOYBUTTON_UP;
	event.joystick.button = button;

	return true;
}

bool SdlEventSource::handleJoyAxisMotion(SDL_Event &ev, Common::Event &event) {
	event.type = Common::EVENT_JOYAXIS_MOTION;
	event.joystick.axis = ev.jaxis.axis;
	event.joystick.position = ev.jaxis.value;

	return true;
}

#define HANDLE_HAT_UP(new, old, mask, joybutton) \
	if ((old & mask) && !(new & mask)) { \
		event.joystick.button = joybutton; \
		g_system->getEventManager()->pushEvent(event); \
	}

#define HANDLE_HAT_DOWN(new, old, mask, joybutton) \
	if ((new & mask) && !(old & mask)) { \
		event.joystick.button = joybutton; \
		g_system->getEventManager()->pushEvent(event); \
	}

bool SdlEventSource::handleJoyHatMotion(SDL_Event &ev, Common::Event &event) {
	event.type = Common::EVENT_JOYBUTTON_UP;
	HANDLE_HAT_UP(ev.jhat.value, _lastHatPosition, SDL_HAT_UP, Common::JOYSTICK_BUTTON_DPAD_UP)
	HANDLE_HAT_UP(ev.jhat.value, _lastHatPosition, SDL_HAT_DOWN, Common::JOYSTICK_BUTTON_DPAD_DOWN)
	HANDLE_HAT_UP(ev.jhat.value, _lastHatPosition, SDL_HAT_LEFT, Common::JOYSTICK_BUTTON_DPAD_LEFT)
	HANDLE_HAT_UP(ev.jhat.value, _lastHatPosition, SDL_HAT_RIGHT, Common::JOYSTICK_BUTTON_DPAD_RIGHT)

	event.type = Common::EVENT_JOYBUTTON_DOWN;
	HANDLE_HAT_DOWN(ev.jhat.value, _lastHatPosition, SDL_HAT_UP, Common::JOYSTICK_BUTTON_DPAD_UP)
	HANDLE_HAT_DOWN(ev.jhat.value, _lastHatPosition, SDL_HAT_DOWN, Common::JOYSTICK_BUTTON_DPAD_DOWN)
	HANDLE_HAT_DOWN(ev.jhat.value, _lastHatPosition, SDL_HAT_LEFT, Common::JOYSTICK_BUTTON_DPAD_LEFT)
	HANDLE_HAT_DOWN(ev.jhat.value, _lastHatPosition, SDL_HAT_RIGHT, Common::JOYSTICK_BUTTON_DPAD_RIGHT)

	_lastHatPosition = ev.jhat.value;

	return false;
}

bool SdlEventSource::remapKey(SDL_Event &ev, Common::Event &event) {
	return false;
}

void SdlEventSource::fakeWarpMouse(const int x, const int y) {
	_queuedFakeMouseMove = true;
	_fakeMouseMove.type = Common::EVENT_MOUSEMOVE;
	_fakeMouseMove.mouse = Common::Point(x, y);
}

void SdlEventSource::setEngineRunning(const bool value) {
	_engineRunning = value;
}

bool SdlEventSource::handleResizeEvent(Common::Event &event, int w, int h) {
	if (_graphicsManager) {
		_graphicsManager->notifyResize(w, h);

		// If the screen changed, send an Common::EVENT_SCREEN_CHANGED
		int screenID = g_system->getScreenChangeID();
		if (screenID != _lastScreenID) {
			_lastScreenID = screenID;
			event.type = Common::EVENT_SCREEN_CHANGED;
			return true;
		}
	}

	return false;
}

#endif

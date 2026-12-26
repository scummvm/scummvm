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

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "graphics/screen.h"
#include "graphics/scaler.h"
#include "harold/bcb/bcb.h"
#include "harold/bcb/cinema.h"
#include "harold/bcb/script.h"
#include "harold/bcb/static_data.h"
#include "video/avi_decoder.h"

namespace BCB {

static const StaticRect kMainSceneMciControlHitRect = {16, 48, 416, 248};
static const StaticRect kTitleMciControlHitRect = {120, 100, 520, 300};
static const StaticRect kMovieQueueControlHitRect = {341, 414, 407, 452};
static const StaticRect kSystemMenuControlHitRect = {265, 414, 330, 452};
static const uint32 kCursorRefreshMillis = 10;
static const uint32 kCursorIdleMillis = 3000;
static const int kMovieControlStripNormalSourceX = 0;
static const int kMovieControlStripSkipPressedSourceX = 0x98;
static const int kMovieControlStripPausePressedSourceX = 0x130;

void BCBEngine::handleLeftButtonDown(const Common::Point &mousePosition) {
	clearControlFocus(false);
	if (_activeMovieVideo && shouldDrawMovieControlStrip()) {
		if (kSystemMenuControlHitRect.contains(mousePosition)) {
			handlePauseAction();
			return;
		}

		if (kMovieQueueControlHitRect.contains(mousePosition)) {
			handleSkipAction();
			return;
		}
	}

	const bool activeMovieHit = !_cinematicFrame.isEmpty() ? _cinematicFrame.contains(mousePosition) :
		(_currentDisplayState == kDisplayTitle && kTitleMciControlHitRect.contains(mousePosition)) ||
		((_currentDisplayState == kDisplayScene || _currentDisplayState == kDisplaySceneReplay) && kMainSceneMciControlHitRect.contains(mousePosition)) ||
		(_currentDisplayState == kDisplayMapReplay && kMapSubmodeMciControlHitRect.contains(mousePosition));
	if (_activeMovieVideo ? activeMovieHit : (_currentDisplayState == kDisplayLogo || _currentDisplayState == kDisplayStill)) {
		handleSkipAction();
		return;
	}

	if (((_currentDisplayState == kDisplayScene && !_cinematicLayout) || _currentDisplayState == kDisplayMap) && !_activeMovieVideo) {
		if (kSystemMenuControlHitRect.contains(mousePosition)) {
			createThumbnailFromScreen(&_gameplayThumbnail);
			drawSceneChoiceControlStrip(kMovieControlStripPausePressedSourceX);
			enterSystemMenu();
			return;
		}

		if (kMovieQueueControlHitRect.contains(mousePosition)) {
			playUiSound();
			drawSceneChoiceControlStrip(kMovieControlStripSkipPressedSourceX);
			delayWithEventPolling(160, false);
			_previousDisplayStateBeforeSystem = _currentDisplayState;
			_sceneChoiceActive = false;
			_mapControlsActive = false;
			if (_currentDisplayState == kDisplayScene) {
				stopSceneIdleMovie();
				_currentDisplayState = kDisplaySceneReplay;
			} else {
				stopMapMoveMovie();
				drawMapSubmodeMovieBackdrop(!_cinematicLayout);
				_currentDisplayState = kDisplayMapReplay;
			}
			_queuedMoviePlaybackIndex = 0;
			processQueuedMovieSequence();
			return;
		}
	}

	if (_currentDisplayState == kDisplayScene && _sceneChoiceActive) {
		handleSceneChoiceClick(mousePosition);
		return;
	}

	if (handleComputerClick(mousePosition))
		return;

	if (handleMapControlClick(mousePosition))
		return;

	if (handleSystemClick(mousePosition))
		return;

	if (_currentDisplayState != kDisplayTitle || !_titleButtonsActive)
		return;

	if (_cinemaAvailable && !_titleLoadSlotsActive && CinemaViewer::titleButtonRect().contains(mousePosition)) {
		CinemaViewer::pressTitleButton(*this);
		delayWithEventPolling(80);
		runCinemaViewer();
		return;
	}

	for (uint i = 1; i < ARRAYSIZE(kTitleButtonTable); ++i) {
		const ButtonControlRecord &button = kTitleButtonTable[i];
		const Common::Rect rect(button.x, button.y, button.x + button.width, button.y + button.height);
		if (!rect.contains(mousePosition))
			continue;

		drawTitleButton(i, true);
		delayWithEventPolling(80);

		switch (button.controlId) {
		case 51:
			startNewGameFromTitle();
			break;
		case 52:
			drawTitleButton(i, false);
			_titleButtonsActive = false;
			_titleLoadSlotsActive = false;
			if (loadGameState(0).getCode() != Common::kNoError)
				_titleButtonsActive = true;
			break;
		case 53:
			_systemSaveLoadSlotActionMode = 2;
			_titleLoadSlotsActive = true;
			drawTitleButton(i, false);
			drawSystemSaveLoadSlots();
			break;
		case 54:
			if (_titleLoadSlotsActive) {
				_titleLoadSlotsActive = false;
				_systemSaveLoadSlotActionMode = 0;
				restoreTitleScreenRegion(Common::Rect(0, 0, 640, 480));
			}
			drawTitleButton(i, false);
			if (showSystemConfirmationDialog(displayString("system.title_exit_confirm").decode(), true))
				quitGame();
			break;
		default:
			drawTitleButton(i, false);
			break;
		}
		return;
	}
}

bool BCBEngine::pollInputEvent(Common::Event &event) {
	const bool received = g_system->getEventManager()->pollEvent(event);
	if (received && Common::isMouseEvent(event))
		event.mouse.x -= _screen->getOffsetFromOwner().x;
	const uint32 now = g_system->getMillis();
	const bool action = received && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
	const bool navigation = action && event.customType >= kBCBActionSkip && event.customType <= kBCBActionChoice9;
	if (navigation)
		_navigationActive = true;
	if (received && (event.type == Common::EVENT_MOUSEMOVE || event.type == Common::EVENT_LBUTTONDOWN ||
	                 event.type == Common::EVENT_WHEELUP || event.type == Common::EVENT_WHEELDOWN ||
	                 (action && event.customType == kBCBActionInteract))) {
		_navigationActive = false;
		_lastMouseActivityMillis = now;
		if (!_activeMovieCursorHidden && !CursorMan.isVisible())
			CursorMan.showMouse(true);
	} else if (navigation || now - _lastMouseActivityMillis >= kCursorIdleMillis) {
		if (_activeMovieCursorHidden)
			_activeMovieCursorWasVisible = false;
		else if (CursorMan.isVisible())
			CursorMan.showMouse(false);
	}
	return received;
}

bool BCBEngine::pollEvents() {
	return pollEvents(true);
}

bool BCBEngine::pollEvents(bool handleClicks) {
	Common::Event event;

	while (pollInputEvent(event)) {
		switch (event.type) {
		case Common::EVENT_QUIT:
		case Common::EVENT_RETURN_TO_LAUNCHER:
			quitGame();
			return false;
		case Common::EVENT_MOUSEMOVE:
			clearControlFocus();
			_mousePosition = event.mouse;
			break;
		case Common::EVENT_LBUTTONDOWN:
			_mousePosition = event.mouse;
			if (handleClicks)
				handleLeftButtonDown(_mousePosition);
			break;
		case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
			if (handleClicks)
				handleKeymapperAction(event.customType);
			break;
		case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
			if (_currentDisplayState == kDisplaySystem && !_systemSaveLoadSlotActionMode &&
			        (event.customType == kBCBActionLeft || event.customType == kBCBActionRight))
				ConfMan.flushToDisk();
			break;
		default:
			break;
		}
	}

	return !shouldQuit();
}

void BCBEngine::handleKeymapperAction(Common::CustomEventType action) {
	if (action == kBCBActionInteract) {
		handleLeftButtonDown(_mousePosition);
	} else if (action == kBCBActionEscape) {
		clearControlFocus();
		handleEscapeAction();
	} else if (action == kBCBActionSkip) {
		handleSkipAction();
	} else if (action == kBCBActionPause) {
		handlePauseAction();
	} else if (action >= kBCBActionChoice1 && action <= kBCBActionChoice9) {
		clearControlFocus();
		handleSceneChoiceKeyboardSelection(action - kBCBActionChoice1 + 1);
	} else if (action >= kBCBActionUp && action <= kBCBActionSelect) {
		handleNavigation(action);
	}
}

static bool isControlStripButton(const Common::Rect &rect) {
	return rect == kSystemMenuControlHitRect || rect == kMovieQueueControlHitRect;
}

static int computerTabIndex(const Common::Rect &rect) {
	for (uint i = 0; i < ARRAYSIZE(kComputerChoiceGroupHitRects); ++i) {
		if (kComputerChoiceGroupHitRects[i].contains(rect.center()))
			return i;
	}
	return -1;
}

void BCBEngine::clearControlFocus(bool present) {
	if (_focusedControl.isEmpty())
		return;
	if (_currentDisplayState == kDisplayComputer && computerTabIndex(_focusedControl) >= 0) {
		drawComputerTabs(_computerChoiceGroupIndex);
	} else if (isControlStripButton(_focusedControl)) {
		if (_activeMovieVideo)
			drawMovieControlStrip(_activeMoviePaused ? kMovieControlStripPausePressedSourceX : kMovieControlStripNormalSourceX, false);
		else
			drawSceneChoiceControlStrip(kMovieControlStripNormalSourceX, false);
	} else {
		_screen->copyRectToSurface(_focusBacking.getPixels(), _focusBacking.pitch, _focusedControl.left,
			_focusedControl.top, _focusedControl.width(), _focusedControl.height());
	}
	_focusedControl = Common::Rect();
	if (present)
		_screen->update();
}

void BCBEngine::focusControl(Common::Rect rect) {
	clearControlFocus(false);
	_focusedControl = rect;
	if (_currentDisplayState == kDisplayComputer) {
		const int tab = computerTabIndex(rect);
		if (tab >= 0) {
			drawComputerTabs(tab);
			_screen->update();
			return;
		}
	}
	if (isControlStripButton(rect)) {
		const int sourceX = rect == kSystemMenuControlHitRect ? kMovieControlStripPausePressedSourceX : kMovieControlStripSkipPressedSourceX;
		if (_activeMovieVideo)
			drawMovieControlStrip(sourceX);
		else
			drawSceneChoiceControlStrip(sourceX);
		return;
	}
	Graphics::Surface &screen = *_screen->surfacePtr();
	if (_focusBacking.w != rect.width() || _focusBacking.h != rect.height())
		_focusBacking.create(rect.width(), rect.height(), screen.format);
	_focusBacking.blitFrom(screen, rect, Common::Point());

	if (_currentDisplayState == kDisplayTitle && !_titleLoadSlotsActive) {
		if (rect == CinemaViewer::titleButtonRect())
			CinemaViewer::pressTitleButton(*this);
		else
			for (uint i = 1; i < ARRAYSIZE(kTitleButtonTable); ++i)
				if (rect == kTitleButtonTable[i].rect())
					drawTitleButton(i, true);
		return;
	}
	if (_currentDisplayState == kDisplaySystem && !_systemSaveLoadSlotActionMode) {
		for (uint i = 1; i < ARRAYSIZE(kSystemSubmodeButtonTable); ++i)
			if (rect == kSystemSubmodeButtonTable[i].rect())
				drawSystemSubmodeButton(i, true);
		return;
	}

	if (_currentDisplayState == kDisplayComputer && rect != kComputerPrimaryButtonTable[1].rect())
		rect.top = rect.bottom - 16;

	const bool mapMarker = _currentDisplayState == kDisplayMap;
	const int tint = mapMarker ? 4 : 2;
	if (_currentDisplayState == kDisplayScene) {
		for (uint i = 1; i < ARRAYSIZE(kSceneChoiceButtonTable); ++i)
			if (rect == sceneChoiceButton(i).rect())
				drawSceneChoiceButtons(stateDword(kStateSceneChoiceUiSetToShowId), false, i);
	}
	for (int y = rect.top; y < rect.bottom; ++y) {
		for (int x = rect.left; x < rect.right; ++x) {
			byte r, g, b;
			screen.format.colorToRGB(screen.getPixel(x, y), r, g, b);
			screen.setPixel(x, y, screen.format.RGBToColor(
				((8 - tint) * r + tint * 255) / 8,
				((8 - tint) * g + tint * 210) / 8,
				((8 - tint) * b + tint * 90) / 8));
		}
	}
	if (!mapMarker)
		screen.frameRect(rect, screen.format.RGBToColor(255, 222, 115));
	_screen->addDirtyRect(rect);
	_screen->update();
}

void BCBEngine::getNavigationControls(Common::Array<Common::Rect> &controls) const {
	if (_titleLoadSlotsActive || (_currentDisplayState == kDisplaySystem && _systemSaveLoadSlotActionMode)) {
		for (uint i = 1; i < ARRAYSIZE(kSystemButtonTable); ++i)
			controls.push_back(kSystemButtonTable[i].rect());
	} else if (_currentDisplayState == kDisplayTitle && _titleButtonsActive) {
		for (uint i = 1; i < ARRAYSIZE(kTitleButtonTable); ++i)
			controls.push_back(kTitleButtonTable[i].rect());
		if (_cinemaAvailable)
			controls.push_back(CinemaViewer::titleButtonRect());
	} else if (_currentDisplayState == kDisplaySystem) {
		for (uint i = 1; i < ARRAYSIZE(kSystemSubmodeButtonTable); ++i)
			controls.push_back(kSystemSubmodeButtonTable[i].rect());
	} else if (_currentDisplayState == kDisplayComputer && _computerControlsActive) {
		for (const auto &group : kComputerChoiceGroupHitRects)
			controls.push_back(Common::Rect(group.left, group.top, group.right, group.bottom));
		for (const auto &rect : _computerActiveChoiceRects)
			controls.push_back(rect);
		controls.push_back(kComputerPrimaryButtonTable[1].rect());
	} else if (_currentDisplayState == kDisplayComputerDetail && _computerDetailControlsActive) {
		if (_computerDetailNextVariantEnabled)
			controls.push_back(kComputerDetailButtonTable[2].rect());
		controls.push_back(kComputerDetailButtonTable[1].rect());
	} else if (_currentDisplayState == kDisplayScene && _sceneChoiceActive) {
		for (int i = 1; i <= _sceneChoiceEnabledButtonLimit && i < (int)ARRAYSIZE(kSceneChoiceButtonTable); ++i)
			if (isSceneChoiceButtonVisible(i))
				controls.push_back(sceneChoiceButton(i).rect());
	} else if (_currentDisplayState == kDisplayMap && _mapControlsActive) {
		for (uint i = 1; i < ARRAYSIZE(kMapButtonTable); ++i)
			if (isMapButtonEnabled(i))
				controls.push_back(kMapButtonTable[i].rect());
	}
	if (((_currentDisplayState == kDisplayScene && !_cinematicLayout) || _currentDisplayState == kDisplayMap) && !controls.empty()) {
		controls.push_back(kSystemMenuControlHitRect);
		controls.push_back(kMovieQueueControlHitRect);
	}
}

void BCBEngine::restoreNavigationFocus() {
	if (!_navigationActive || !_focusedControl.isEmpty() || _activeMovieVideo)
		return;

	Common::Array<Common::Rect> controls;
	getNavigationControls(controls);
	if (controls.empty())
		return;

	Common::Rect preferred;
	if (_titleLoadSlotsActive || (_currentDisplayState == kDisplaySystem && _systemSaveLoadSlotActionMode))
		preferred = _lastSlotControl;
	else if (_currentDisplayState == kDisplayTitle)
		preferred = _lastTitleControl;
	else if (_currentDisplayState == kDisplaySystem)
		preferred = _lastSystemControl;
	else if (_currentDisplayState == kDisplayMap)
		preferred = _lastMapLocation;
	else if (_currentDisplayState == kDisplayScene && _lastConversationButton)
		preferred = sceneChoiceButton(_lastConversationButton).rect();
	else if (_currentDisplayState == kDisplayComputer) {
		preferred = controls[_computerChoiceGroupIndex];
		for (uint i = 0; i < _computerActiveChoiceIds.size(); ++i) {
			if (_computerActiveChoiceIds[i] == _lastComputerChoiceId) {
				preferred = _computerActiveChoiceRects[i];
				break;
			}
		}
	}

	focusControl(Common::find(controls.begin(), controls.end(), preferred) != controls.end() ? preferred : controls.front());
}

void BCBEngine::handleNavigation(Common::CustomEventType action) {
	const bool select = action == kBCBActionSelect;
	if (_activeMovieVideo && shouldDrawMovieControlStrip()) {
		if (action == kBCBActionLeft || action == kBCBActionRight) {
			focusControl(action == kBCBActionLeft ? kSystemMenuControlHitRect : kMovieQueueControlHitRect);
			return;
		}
		if (select && (_activeMoviePaused || _focusedControl == kSystemMenuControlHitRect) &&
		        _focusedControl != kMovieQueueControlHitRect) {
			handleLeftButtonDown(Common::Rect(kSystemMenuControlHitRect).center());
			return;
		}
	}
	if (_activeMovieVideo || _currentDisplayState == kDisplayLogo || _currentDisplayState == kDisplayStill) {
		if (select)
			handleSkipAction();
		return;
	}

	if (_currentDisplayState == kDisplaySystem && !_systemSaveLoadSlotActionMode &&
	        (action == kBCBActionLeft || action == kBCBActionRight)) {
		adjustSystemVolume(action == kBCBActionLeft ? -1 : 1);
		return;
	}

	Common::Array<Common::Rect> controls;
	getNavigationControls(controls);
	if (controls.empty())
		return;

	uint current = 0;
	while (current < controls.size() && controls[current] != _focusedControl)
		++current;
	if (select) {
		const Common::Rect &target = controls[current < controls.size() ? current : 0];
		if (_titleLoadSlotsActive || (_currentDisplayState == kDisplaySystem && _systemSaveLoadSlotActionMode))
			_lastSlotControl = target;
		else if (_currentDisplayState == kDisplayTitle)
			_lastTitleControl = target;
		else if (_currentDisplayState == kDisplaySystem)
			_lastSystemControl = target;
		else if (_currentDisplayState == kDisplayComputer && computerTabIndex(target) >= 0)
			_lastComputerChoiceId = -1;
		handleLeftButtonDown(target.center());
		return;
	}
	const bool backwards = action == kBCBActionUp || action == kBCBActionLeft;
	const bool enterComputerGrid = _currentDisplayState == kDisplayComputer && action == kBCBActionDown;
	if (enterComputerGrid && current == controls.size())
		current = _computerChoiceGroupIndex;
	if (current == controls.size()) {
		focusControl(backwards ? controls.back() : controls.front());
		return;
	}

	const Common::Point origin = controls[current].center();
	const bool vertical = _currentDisplayState != kDisplayComputerDetail &&
		(action == kBCBActionUp || action == kBCBActionDown);
	const bool fromComputerTab = enterComputerGrid && computerTabIndex(controls[current]) >= 0;
	const bool map = _currentDisplayState == kDisplayMap;
	const Common::Rect &source = map && current < _mapNavigationBounds.size() ? _mapNavigationBounds[current] : controls[current];
	int bestScore = INT_MAX;
	const Common::Rect *best = nullptr;
	bool bestInRow = false;
	for (uint i = 0; i < controls.size(); ++i) {
		const Common::Rect &rect = controls[i];
		const Common::Point delta = rect.center() - origin;
		const int forward = (vertical ? delta.y : delta.x) * (backwards ? -1 : 1);
		int sideways = ABS(vertical ? delta.x : delta.y);
		if (map && vertical) {
			const Common::Rect &target = i < _mapNavigationBounds.size() ? _mapNavigationBounds[i] : rect;
			sideways = MAX<int>(0, MAX(source.left, target.left) - MIN(source.right, target.right));
		}
		const int maxSideways = map ? 2 * forward : forward;
		if (forward <= 0 || (!fromComputerTab && sideways > maxSideways))
			continue;
		const bool inRow = map && !vertical && source.top < rect.bottom && source.bottom > rect.top;
		const int score = forward + 2 * sideways;
		if (inRow != bestInRow ? inRow : score < bestScore) {
			bestInRow = inRow;
			bestScore = score;
			best = &rect;
		}
	}
	if (best)
		focusControl(*best);
}

void BCBEngine::handleEscapeAction() {
	if (_activeMovieVideo) {
		handleSkipAction();
	} else if (_cinematicLayout && _currentDisplayState == kDisplayScene && _sceneChoiceActive) {
		clearControlFocus(false);
		createThumbnailFromScreen(&_gameplayThumbnail);
		enterSystemMenu();
	} else if (_currentDisplayState == kDisplayScene || _currentDisplayState == kDisplayMap) {
		handleLeftButtonDown(Common::Rect(kSystemMenuControlHitRect).center());
	} else if (_currentDisplayState == kDisplayTitle && _titleLoadSlotsActive) {
		_titleLoadSlotsActive = false;
		_systemSaveLoadSlotActionMode = 0;
		restoreTitleScreenRegion(Common::Rect(0, 0, 640, 480));
	} else if (_currentDisplayState == kDisplaySystem) {
		if (_systemSaveLoadSlotActionMode) {
			_systemSaveLoadSlotActionMode = 0;
			showSystemScreen();
		} else {
			activateSystemExitButton();
		}
	} else if (_currentDisplayState == kDisplayComputer && _computerControlsActive) {
		handleComputerClick(kComputerPrimaryButtonTable[1].rect().center());
	} else if (_currentDisplayState == kDisplayComputerDetail && _computerDetailControlsActive) {
		handleComputerClick(kComputerDetailButtonTable[1].rect().center());
	}
}

void BCBEngine::handlePauseAction() {
	if (_activeMovieVideo) {
		clearControlFocus(false);
		_activeMoviePaused = !_activeMoviePaused;
		_activeMovieVideo->pauseVideo(_activeMoviePaused);
		drawMovieControlStrip(_activeMoviePaused ? kMovieControlStripPausePressedSourceX : kMovieControlStripNormalSourceX);
	} else if (_sceneIdleVideo) {
		_sceneIdleVideo->pauseVideo(!_sceneIdleVideo->isPaused());
	}
}

void BCBEngine::handleSkipAction() {
	if (_currentDisplayState == kDisplayComputerDetail && _computerDetailControlsActive && _computerDetailNextVariantEnabled) {
		clearControlFocus(false);
		handleComputerClick(kComputerDetailButtonTable[2].rect().center());
		return;
	}

	if (_activeMovieVideo) {
		clearControlFocus(false);
		if (shouldDrawMovieControlStrip())
			drawMovieControlStrip(kMovieControlStripSkipPressedSourceX);
		delayWithEventPolling(160, false);
		finishActiveMovie(true);
		return;
	}

	if (_currentDisplayState == kDisplayLogo) {
		transitionFromLogoToTitle();
		return;
	}

	if (_currentDisplayState == kDisplayStill) {
		playUiSound();
		completePendingStillImageScreen();
	}
}

void BCBEngine::serviceCursorRefresh(bool screenUpdated) {
	const uint32 now = g_system->getMillis();

	if (screenUpdated) {
		_lastCursorRefreshMillis = now;
		return;
	}

	if (now - _lastCursorRefreshMillis >= kCursorRefreshMillis) {
		_lastCursorRefreshMillis = now;
		_screen->update();
	}
}

void BCBEngine::delayWithEventPolling(uint32 millis) {
	delayWithEventPolling(millis, true);
}

void BCBEngine::delayWithEventPolling(uint32 millis, bool handleClicks) {
	const uint32 start = g_system->getMillis();

	while (!shouldQuit() && g_system->getMillis() - start < millis) {
		pollEvents(handleClicks);
		updateMenuBackgroundMusic();
		serviceCursorRefresh();

		const uint32 elapsed = g_system->getMillis() - start;
		if (elapsed >= millis)
			break;

		g_system->delayMillis(MIN<uint32>(10, millis - elapsed));
	}
}

} // End of namespace BCB

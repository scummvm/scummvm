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

#include "common/textconsole.h"

#include "topgun/games/barney/barny7th.h"

namespace Topgun {

int32 Barny7thPlugin::scriptCreateControl(int32 parent, int32 sprite, uint32 type, uint32 flags, int32 id, int32 mnemonic, uint32 extraCount) {
	if (sprite == 0)
		return 0;

	BarnyWindowProcedure procedure = kBarnyProcedureNone;

	switch (type) {
	case kBarnyControlStatic:
		procedure = kBarnyProcedureStatic;
		break;
	case kBarnyControlStateButton:
		type = kBarnyControlPushButton;
		flags |= kBarnyFlagReportsState;
		procedure = kBarnyProcedureButton;
		break;
	case kBarnyControlPushButton:
	case kBarnyControlDefaultPushButton:
	case kBarnyControlCheckBox:
	case kBarnyControlRadioButton:
	case kBarnyControlAutoRadioButton:
		procedure = kBarnyProcedureButton;
		break;
	default:
		return 0;
	}

	BarnyWindow *parentWindow = nullptr;

	if (parent != 0) {
		parentWindow = scriptWindow(parent, "scriptCreateControl");
		if (!parentWindow)
			return 0;
	}

	if (parentWindow && parentWindow->type == kBarnyWindowMenu)
		flags |= kBarnyFlagSendsHover;

	int32 level = parentWindow ? parentWindow->level : 0;
	BarnyWindow *window = windowCreate(parentWindow, sprite, type, flags | kBarnyFlagControl, id, 0, level, extraCount, procedure);
	if (!window)
		return 0;

	window->mnemonic = mnemonic;
	windowRepaint(window, 1);

	return window->handle;
}

int32 Barny7thPlugin::staticWndProc(BarnyWindow *window, uint32 message, int32 argument) {
	switch (message) {
	case kBarnyMessageCreate:
		return staticInit(window);
	case kBarnyMessagePaint:
		if (argument != 0) {
			staticDraw(window);
		} else {
			uint16 sprite = windowResolveSprite(window->sprite);
			if (sprite != 0) {
				_host->spriteEmptyQueue(sprite);
				_host->spriteHide(sprite, true);
			}
		}

		return 1;
	case kBarnyMessageCheck: {
		uint16 sprite = windowResolveSprite(window->sprite);
		if (sprite == 0)
			return 1;

		if ((uint32)(_host->spriteGetNumCels(sprite) - 1) < (uint32)argument)
			return 0;

		window->cels[0] = argument;
		windowRepaint(window, 1);

		return 1;
	}
	case kBarnyMessageWantsHotCursor:
		return 0;
	default:
		return 1;
	}
}

int32 Barny7thPlugin::staticInit(BarnyWindow *window) {
	if (windowResolveSprite(window->sprite) == 0)
		return -1;

	window->flags |= kBarnyFlagStatic;
	return 1;
}

void Barny7thPlugin::staticDraw(BarnyWindow *window) {
	uint16 sprite = windowResolveSprite(window->sprite);
	if (sprite != 0)
		_host->spriteShow(sprite, window->cels[0], true);
}

int32 Barny7thPlugin::buttonWndProc(BarnyWindow *window, uint32 message, int32 argument) {
	switch (message) {
	case kBarnyMessageCreate:
		return buttonInitCels(window);
	case kBarnyMessagePaint:
		if (argument != 0) {
			buttonDraw(window);
		} else {
			window->reportedState = kBarny7thNoReportedState;

			uint16 sprite = windowResolveSprite(window->sprite);
			if (sprite != 0) {
				_host->spriteEmptyQueue(sprite);
				_host->spriteHide(sprite, true);
				window->hovered = 0;
			}
		}

		return 1;
	case kBarnyMessageCheck:
	case kBarnyMessageSetCheck: {
		if (message == kBarnyMessageCheck && window->type == kBarnyControlAutoRadioButton) {
			buttonApplyClick(window, false);
			return 1;
		}

		uint32 checked = (argument != 0) ? kBarnyWindowChecked : 0;

		if ((window->state & kBarnyWindowChecked) == checked)
			return 1;

		window->state ^= kBarnyWindowChecked;
		windowRepaint(window, 1);

		return 1;
	}
	case kBarnyMessageMouseDown:
		buttonMouseDown(window);
		return 1;
	case kBarnyMessageMouseUp:
		buttonMouseUp(window);
		return 1;
	case kBarnyMessageMouseMove:
		buttonMouseMove(window);
		return 1;
	case kBarnyMessageHover:
		window->hovered = argument;

		if (argument != 0 || (window->state & kBarnyWindowEffectivelyVisible)) {
			buttonDraw(window);
		} else {
			window->reportedState = kBarny7thNoReportedState;

			uint16 sprite = windowResolveSprite(window->sprite);
			if (sprite != 0) {
				_host->spriteEmptyQueue(sprite);
				_host->spriteHide(sprite, true);
			}
		}

		return 1;
	case kBarnyMessageSetFocus:
		if (window->clicking == 0 && window->type == kBarnyControlAutoRadioButton)
			buttonApplyClick(window, false);

		return 1;
	case kBarnyMessageKillFocus:
		windowSetCapture(window, false);
		windowRepaint(window, 1);
		window->keyPressed = 0;
		return 1;
	case kBarnyMessageKeyDown:
		return buttonKeyDown(window, argument);
	case kBarnyMessageKeyUp:
		buttonKeyUp(window, argument);
		return 1;
	case kBarnyMessageWantsHotCursor:
		return (window->flags & kBarnyFlagNoHotCursor) ? 0 : 1;
	case kBarnyMessageMnemonic:
		return (window->mnemonic != argument) ? 1 : 0;
	default:
		return 1;
	}
}

void Barny7thPlugin::buttonDraw(BarnyWindow *window) {
	if (!(window->state & kBarnyWindowEffectivelyVisible))
		return;

	uint32 look = 2;

	if (window->state & kBarnyWindowEffectivelyEnabled)
		look = (window->hovered != 0) ? 1 : 0;

	if (window->flags & kBarnyFlagReportsState) {
		buttonNotifyState(window, (look == 1) ? 2 : 0);
		return;
	}

	uint16 sprite = windowResolveSprite(window->sprite);
	if (sprite == 0)
		return;

	if (window->state & kBarnyWindowChecked)
		look += 3;

	int32 cel = window->hovered;
	if (look < kBarny7thButtonCelCount)
		cel = window->cels[look];

	_host->spriteShow(sprite, cel, true);
}

void Barny7thPlugin::buttonNotifyState(BarnyWindow *window, uint32 state) {
	if (!(window->state & kBarnyWindowEffectivelyVisible))
		return;

	uint32 previous = window->reportedState;
	window->reportedState = state | (window->state & (kBarnyWindowEnabled | kBarnyWindowChecked));

	if (window->hovered != 0)
		window->reportedState |= 8;

	if (window->flags & kBarnyFlagRedrawing)
		windowNotifyParent(window, kBarnyNotifyButtonState, window->reportedState);
	else if (window->reportedState != previous)
		windowNotifyParent(window, kBarnyNotifyButtonState, (previous << 16) | window->reportedState);
}

void Barny7thPlugin::buttonApplyClick(BarnyWindow *window, bool notify) {
	if (window->type == kBarnyControlCheckBox) {
		windowSendMessage(window, kBarnyMessageSetCheck, (window->state & kBarnyWindowChecked) ? 0 : 1, 0);
	} else if (window->type == kBarnyControlAutoRadioButton) {
		BarnyWindow *current = window;
		uint32 steps = 0;

		do {
			if (current->type == kBarnyControlRadioButton || current->type == kBarnyControlAutoRadioButton) {
				if (current == window)
					current->flags |= kBarnyFlagTabStop;
				else
					current->flags &= ~(uint32)kBarnyFlagTabStop;

				windowSendMessage(current, kBarnyMessageSetCheck, (current == window) ? 1 : 0, 0);
			}

			if (isWindowLost(current, "buttonApplyClick"))
				return;

			int32 next = scriptGetDlgGroupItem(windowHandle(current->parent), current->handle, 0);
			current = scriptWindow(next, "buttonApplyClick");
			if (!current)
				return;

			steps++;
			if (steps > _context->windows.size()) {
				warning("Barny7thPlugin::buttonApplyClick(): the group of the button %d does not lead back to it", window->handle);
				break;
			}
		} while (current != window);
	}

	if (notify)
		windowNotifyParent(window, kBarnyNotifyClick, window->state & kBarnyWindowChecked);
}

int32 Barny7thPlugin::buttonInitCels(BarnyWindow *window) {
	uint16 sprite = windowResolveSprite(window->sprite);
	if (sprite == 0)
		return -1;

	uint32 count = _host->spriteGetNumCels(sprite);

	window->cels[0] = 0;
	window->cels[1] = (count > 1) ? 1 : 0;
	window->cels[2] = (count > 2) ? 2 : 0;
	window->cels[3] = (count > 3) ? 3 : window->cels[0];
	window->cels[4] = (count > 4) ? 4 : window->cels[1];

	return 1;
}

void Barny7thPlugin::buttonMouseDown(BarnyWindow *window) {
	if (_context->captureWindow)
		return;

	if (!(window->state & kBarnyWindowEffectivelyEnabled))
		return;

	if (window->flags & kBarnyFlagReportsState) {
		buttonNotifyState(window, 2);
	} else if (window->state & kBarnyWindowEffectivelyVisible) {
		uint16 sprite = windowResolveSprite(window->sprite);
		if (sprite != 0) {
			uint32 look = (window->state & kBarnyWindowChecked) ? 4 : 1;
			_host->spriteShow(sprite, window->cels[look], true);
		}
	}

	if (isWindowLost(window, "buttonMouseDown"))
		return;

	windowSetCapture(window, true);
	window->clicking = 1;
	windowSetFocus(window);
	window->clicking = 0;
}

void Barny7thPlugin::buttonMouseUp(BarnyWindow *window) {
	windowSetCapture(window, false);
	windowRepaint(window, 1);

	if (isWindowLost(window, "buttonMouseUp"))
		return;

	if (_context->browseWindow == window)
		buttonApplyClick(window, true);
}

int32 Barny7thPlugin::buttonKeyDown(BarnyWindow *window, int32 key) {
	if (_context->captureWindow == window)
		return 1;

	if (key == kBarnyKeySpace || key == kBarnyKeyReturn) {
		window->keyPressed = 1;

		if (window->flags & kBarnyFlagReportsState) {
			buttonNotifyState(window, 2);
		} else if (window->state & kBarnyWindowEffectivelyVisible) {
			uint16 sprite = windowResolveSprite(window->sprite);
			if (sprite != 0) {
				uint32 look = (window->state & kBarnyWindowChecked) ? 4 : 1;
				_host->spriteShow(sprite, window->cels[look], true);
			}
		}

		return 0;
	}

	window->keyPressed = 0;
	windowSetCapture(window, false);

	return windowForwardToParent(window, kBarnyMessageKeyDown, key, window->handle);
}

void Barny7thPlugin::buttonKeyUp(BarnyWindow *window, int32 key) {
	if (_context->captureWindow == window)
		return;

	windowSetCapture(window, false);

	if (key != kBarnyKeySpace)
		key = kBarnyKeyReturn;

	if (key != 0) {
		if (window->keyPressed != 0) {
			windowRepaint(window, 1);
			buttonApplyClick(window, true);
		}
	} else {
		windowForwardToParent(window, kBarnyMessageKeyUp, key, window->handle);
	}

	window->keyPressed = 0;
}

void Barny7thPlugin::buttonMouseMove(BarnyWindow *window) {
	uint32 look = (_context->browseWindow == window || window->hovered != 0) ? 1 : 0;

	if (window->flags & kBarnyFlagReportsState) {
		buttonNotifyState(window, (look == 1) ? 2 : 0);
		return;
	}

	if (!(window->state & kBarnyWindowEffectivelyVisible))
		return;

	uint16 sprite = windowResolveSprite(window->sprite);
	if (sprite == 0)
		return;

	if (window->state & kBarnyWindowChecked)
		look += 3;

	_host->spriteShow(sprite, window->cels[look], true);
}

} // End of namespace Topgun

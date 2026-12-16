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

#include "snatcher/input.h"
#include "snatcher/graphics.h"


namespace Snatcher {

void MouseHandler::addTraceRegion(TraceRegion region) {
	if (region.numH && region.numV)
		_traceRegions.push_back(region);
}

void MouseHandler::clearTraceRegions() {
	_releaseFlags = _releaseFlagsL = _releaseFlagsR = 0;
	_traceRegions.clear();
	_lastActiveRegion = nullptr;
}

void MouseHandler::parseEvent(const Common::Event &evt) {
	if (evt.type == Common::EVENT_LBUTTONUP) {
		if (_buttonFlagsL) {
			_releaseFlagsL |= _buttonFlagsL;
			_buttonFlagsL = 0;
		}
		_buttonDownL = false;
	}
	if (evt.type == Common::EVENT_RBUTTONUP) {
		if (_buttonFlagsR) {
			_releaseFlagsR |= _buttonFlagsR;
			_buttonFlagsR = 0;
		}
		_buttonDownR = false;
	}

	if (evt.type != Common::EVENT_MOUSEMOVE && evt.type != Common::EVENT_LBUTTONDOWN && evt.type != Common::EVENT_RBUTTONDOWN && evt.type != Common::EVENT_WHEELUP && evt.type != Common::EVENT_WHEELDOWN)
		return;

	Common::Point mousePos(evt.mouse.x * _virtualWidth / _realScreenWidth, evt.mouse.y * _virtualHeight / _realScreenHeight);
	//debug("MouseHandler::parseEvent(): evt.type=%d, evt.mouse.x=%d, evt.mouse.y=%d", evt.type, mousePos.x, mousePos.y);
	followMouse(mousePos, evt.type);
}

void MouseHandler::gotoLastPos(int delay) {
	Common::Point &dest = _clickedPos.y != -1 ? _clickedPos : _movePos;
	if (dest.y != -1) {
		for (const TraceRegion &region : _traceRegions) {
			if (!region.contains(dest))
				continue;
			followMouse(dest, Common::EVENT_USER_FIRST_AVAILABLE);
			_feedTimer = delay; // Take into account the verbs tab's down/up anim and init time.
			break;
		}
		_movePos.y = -1;
	}
}

void MouseHandler::raiseNextEvent(uint16 &singleFrameFlags, uint16 &sustainedFlags) {
	if (_feedTimer && _feedTimer--)
		return;

	_feedTimer = _feedDelay;

	if (!_eventChain.empty()) {
		const ControllerEvent &evt = _eventChain.front();

		if (evt.type & kEventTypeSingleFrame)
			singleFrameFlags = evt.flags;
		if (evt.type & kEventTypeSustained)
			sustainedFlags = evt.flags;

		_eventChain.pop_front();
	}

	if (_eventChain.empty()) {
		if (_releaseFlags) {
			sustainedFlags = (sustainedFlags & ~_releaseFlags) | _buttonFlagsL | _buttonFlagsR;
			_releaseFlags = 0;
		}
		if (_releaseFlagsL) {
			sustainedFlags &= ~_releaseFlagsL;
			_releaseFlagsL = 0;
		}
		if (_releaseFlagsR) {
			sustainedFlags &= ~_releaseFlagsR;
			_releaseFlagsR = 0;
		}
	}
}

bool MouseHandler::isActive() const {
	return !_traceRegions.empty();
}

void MouseHandler::followMouse(const Common::Point &newPos, int mouseEventType) {
	_newActiveRegion = nullptr;
	_movePos.y = -1;

	for (const TraceRegion &region : _traceRegions) {
		if (!region.contains(newPos)) {
			if (_eventChain.empty() && region.trackObjectDest.x != -1)
				region.trackObjectDest = Common::Point(-1, -1);
			continue;
		}

		if (region.trackingMode != kNoFollow)
			_newActiveRegion = &region;

		Common::Point vector(0, 0);
		if (region.tracker != nullptr)
			(*region.tracker)(vector);
		Common::Point cpos(vector);

		// Regions that are only clickable and do not track movement get -1 coords.
		if (region.startPosX != -1 && region.startPosY != -1) {
			bool hitCell = false;
			for (int i = 0; i < region.numH; ++i) {
				for (int j = 0; j < region.numV; ++j) {
					int16 cellLeft = region.left + i * (region.cellWidth + region.padWidth);
					int16 cellTop = region.top + j * (region.cellHeight + region.padHeight);
					int16 cellRight = cellLeft + region.cellWidth - 1;
					int16 cellBottom = cellTop + region.cellHeight - 1;
					if (newPos.x >= cellLeft && newPos.x <= cellRight && newPos.y >= cellTop && newPos.y <= cellBottom) {
						cpos.x = region.startPosX + i;
						cpos.y = region.startPosY + j;
						hitCell = true;
						break;
					}
				}
			}
			if (!hitCell)
				continue;
		}

		if (region.events == nullptr)
			continue;

		_movePos = newPos;

		if (((mouseEventType == Common::EVENT_LBUTTONDOWN && (region.trackingMode & kFollowLeftClick)) || (mouseEventType == Common::EVENT_RBUTTONDOWN && (region.trackingMode & kFollowRightClick)) ||
				(mouseEventType == Common::EVENT_MOUSEMOVE && ((region.trackingMode & kFollowMovement) || (_buttonDownL && (region.trackingMode & kFollowLeftDrag)) || (_buttonDownR && (region.trackingMode & kFollowRightDrag)))) ||
						(mouseEventType == Common::EVENT_USER_FIRST_AVAILABLE && (region.trackingMode & kSeekToCurPos))) && (cpos != vector && cpos != region.trackObjectDest)) {
			
			int16 diffX = ABS(cpos.x - vector.x);
			int16 diffY = ABS(cpos.y - vector.y);
			_eventChain.clear();

			Common::String dbgStr;
			int timeOut = 80;
			bool failed = false;

			if (diffX || diffY) {
				region.trackObjectDest = cpos;
				Common::Point m(vector);

				int16 ex = cpos.x < vector.x ? region.events->moveLeft.flags : (cpos.x > vector.x ? region.events->moveRight.flags : 0x00);
				ControllerEventType xt = cpos.x < vector.x ? region.events->moveLeft.type : (cpos.x > vector.x ? region.events->moveRight.type : kEventTypeInvalid);
				int16 ey = cpos.y < vector.y ? region.events->moveUp.flags : (cpos.y > vector.y ? region.events->moveDown.flags : 0x00);
				ControllerEventType yt = cpos.y < vector.y ? region.events->moveUp.type : (cpos.y > vector.y ? region.events->moveDown.type : kEventTypeInvalid);

				if (xt & kEventTypeSustained)
					_releaseFlags |= ex;
				if (yt & kEventTypeSustained)
					_releaseFlags |= ey;

				char dbgX = cpos.x < vector.x ? 'L' : 'R';
				char dbgY = cpos.y < vector.y ? 'U' : 'D';
				int16 dirX = cpos.x < vector.x ? -1 : 1;
				int16 dirY = cpos.y < vector.y ? -1 : 1;
				GetStepProc getStepX = &MouseHandler::getStepDistance<false>;
				GetStepProc getStepY = &MouseHandler::getStepDistance<true>;
				int16 c1 = 0;
				int16 c2 = 0;
				int16 *mx = &m.x;
				int16 *my = &m.y;

				bool swp = diffX < diffY;

				if (swp) {
					SWAP(diffX, diffY);
					SWAP(ex, ey);
					SWAP(xt, yt);
					SWAP(mx, my);
					SWAP(dirX, dirY);
					SWAP(getStepX, getStepY);
					SWAP(dbgX, dbgY);
				}

				uint32 incr = diffY ? (diffY + 1) * 0x10000 / (diffX + 1) : 0;
				uint32 cnt = 0;

				ControllerEvent ce;

				while (m != cpos) {
					int16 stepX = 0;
					int16 stepY = 0;
					int16 c3 = 0;
					ce.flags = 0;

					if (diffX > 0)
						stepX = (this->*getStepX)(*mx, *my, diffX, diffY, dirX, c1);

					if (diffY == 0 && stepX == 0 && diffX == -c1)
						c3 = -c1;

					cnt += incr * MAX<int>(1, stepX);

					if (cnt >= 0x10000) {
						cnt -= 0x10000;
						if (diffY > 0) {
							stepY = (this->*getStepY)(*my, *mx + stepX * dirX, diffY, diffX - stepX, dirY, c3);
							if (stepY == 0)
								stepY = (this->*getStepY)(*my, *mx, diffY, diffX - stepX, dirY, c3);
							c2 = c1;
							if (diffX > 0 && stepY > 0) {
								int16 stepX2 = (this->*getStepX)(*mx, *my + stepY * dirY, diffX, diffY, dirX, c1);
								if (stepX2 < stepX) {
									stepX = stepX2;
									c2 = c1;
								}
							}

							diffY -= stepY;
							*my += stepY * dirY;
							c3 -= c2;
							cnt -= incr * c3;
						}
					}

					stepX += c3;
					diffX -= stepX;

					*mx += stepX * dirX;
					if (stepX) {
						ce.flags |= ex;
						ce.type = ce.type | xt;
						dbgStr = dbgStr + dbgX + '-';
						c1 = c2 = 0;
					}

					if (stepY) {
						ce.flags |= ey;
						ce.type = ce.type | yt;
						dbgStr = dbgStr + dbgY + '-';
					}

					if (ce.flags)
						_eventChain.push_back(ce);

					if (diffY < 0 || diffX < 0 || ((diffX == 0 && diffY == 0) && m != cpos) || --timeOut == 0) {
						failed = true;
						dbgStr.chop(1);
						dbgStr += "...ABORT ";
						break;
					}
				}

				if (failed) {
					dbgStr.chop(1);
					warning("%s(): Pathfinding from (%d, %d) to (%d, %d)...%s\n  Path='%s'", __FUNCTION__, vector.x, vector.y, cpos.x, cpos.y, /* failed ?*/ "FAILED" /* : "SUCCESS"*/, dbgStr.c_str());
				}
			}
		}

		if (region.events->buttonDownL.type != kEventTypeInvalid && mouseEventType == Common::EVENT_LBUTTONDOWN && !_buttonDownL) {
			if (region.events->buttonDownL.type & kEventTypeSustained)
				_buttonFlagsL |= region.events->buttonDownL.flags;
			_eventChain.push_back(region.events->buttonDownL);
			_clickedPos = newPos;
			_buttonDownL = true;
		}
		
		if (region.events->buttonDownR.type != kEventTypeInvalid && mouseEventType == Common::EVENT_RBUTTONDOWN && !_buttonDownR) {
			if (region.events->buttonDownR.type & kEventTypeSustained)
				_buttonFlagsR |= region.events->buttonDownR.flags;
			_eventChain.push_back(region.events->buttonDownR);
			_clickedPos = newPos;
			_buttonDownR = true;
		}

		if (region.events->scrollWheelUp.type != kEventTypeInvalid && mouseEventType == Common::EVENT_WHEELUP)
			_eventChain.push_back(region.events->scrollWheelUp);

		if (region.events->scrollWheelDown.type != kEventTypeInvalid && mouseEventType == Common::EVENT_WHEELDOWN)
			_eventChain.push_back(region.events->scrollWheelDown);
	}

	if (_newActiveRegion != _lastActiveRegion && _lastActiveRegion != nullptr && (_newActiveRegion == nullptr ||
		(_newActiveRegion->tracker && _lastActiveRegion->tracker && _newActiveRegion->tracker->tid != _lastActiveRegion->tracker->tid))) {
		if (_lastActiveRegion->events != nullptr) {
			if (_releaseFlags || _releaseFlagsL || _releaseFlagsR) {
				_eventChain.clear();
				_lastActiveRegion->trackObjectDest = Common::Point(-1, -1);
			}
		}
		_clickedPos.y = -1;
		_movePos.y = -1;
	}

	_lastActiveRegion = _newActiveRegion;
}

template<bool swp> int16 MouseHandler::getStepDistance(int16 x, int16 y, int16 remX, int16 remY, int16 dir, int16 &correction) const {
	int16 mxx = swp ? y : x;
	int16 mxy = swp ? x : y;
	int16 t1 = 1;
	const TraceRegion *r1 = nullptr;
	for (const TraceRegion &r : _traceRegions) {
		if (r.startPosY == -1)
			continue;
		if (mxy >= r.range.top && mxy <= r.range.bottom && mxx >= r.range.left && mxx <= r.range.right) {
			r1 = &r;
			t1 = swp ? r.stepV : r.stepH;
			if ((dir < 0 && (t1 > (swp ? mxy - r.range.top - r.stepV + 1 : mxx - r.range.left - r.stepH + 1))) ||
				(dir > 0 && (t1 > (swp ? r.range.bottom - mxy - r.stepV + 1 : r.range.right - mxx - r.stepH + 1)))) {
				t1 = 0;
				correction = -remX;
			}
		}
	}

	if (r1 == nullptr)
		return t1;

	assert(r1->tracker);

	int16 t2 = 0;
	for (const TraceRegion &r : _traceRegions) {
		if (r.tracker && r.tracker->tid != r1->tracker->tid)
			t1 = t1;

		if (r.startPosY == -1 || &r == r1 || (r.tracker && r.tracker->tid != r1->tracker->tid))
			continue;

		int step = swp ? r1->stepV : r1->stepH;
		int sp1 = swp ? r.startPosY : r.startPosX;
		int sp1s = swp ? r.startPosX : r.startPosY;
		int sp2 = swp ? r.startPosY + (r.numV - 1) * r.stepV : r.startPosX + (r.numH - 1) * r.stepH;
		int sp2s = swp ? r.startPosX + (r.numH - 1) * r.stepH : r.startPosY + (r.numV - 1) * r.stepV;

		if (dir > 0) {
			int16 spos = swp ? r.range.top : r.range.left;
			if (spos > x && spos - x <= step && y >= (swp ? r.range.left : r.range.top) && y <= (swp ? r.range.right : r.range.bottom)) {
				correction = 0;
				t2 = sp1 - x;
				if (y < sp1s)
					correction = y - sp1s;
				else if (y > sp2s)
					correction = 1;
				else if (t2 > remX) {
					if (remY > 0) {
						t1 = t2 = 0;
						correction = -1;
					} else {
						t2 = 1;
						correction = -1;
					}
				}
			}
		} else {
			int16 spos = swp ? r.range.bottom : r.range.right;
			if (spos < x && x - spos <= step && y >= (swp ? r.range.left : r.range.top) && y <= (swp ? r.range.right : r.range.bottom)) {
				correction = 0;
				t2 = x - sp2;
				if (y > sp2s)
					correction = sp2s - y;
				else if (y < sp1s)
					correction = sp1s - y;
				else if (t2 > remX) {
					if (remY > 0) {
						t1 = t2 = 0;
						correction = -1;
					} else {
						t2 = 1;
						correction = -1;
					}
				}
			}
		}
	}
	return t2 > 0 ? t2 : MIN<int16>(t1, remX);
}

MouseHandler::TraceRegion::TraceRegion(int16 x, int16 y, uint16 w, uint16 h, uint16 cellW, uint16 cellH, uint16 padW, uint16 padH, MouseTracker *cb, TrackingMode mode, int16 traceStartPosX, int16 traceStartPosY,
	int16 traceStepH, int16 traceStepV, EventMapping *eventMapping) :
		left(x), top(y), right(x + w - 1), bottom(y + h - 1), cellWidth(cellW), cellHeight(cellH), padWidth(padW), padHeight(padH), tracker(cb), trackingMode(mode), startPosX(traceStartPosX), startPosY(traceStartPosY),
			stepH(traceStepH), stepV(traceStepV), events(eventMapping) {
	numH = (w + padWidth) / (cellWidth + padWidth);
	numV = (h + padHeight) / (cellHeight + padHeight);
	range.left = startPosX - ((stepH - 1) / 2);
	range.right = startPosX + (stepH / 2) + (numH - 1) * stepH;
	range.top = startPosY - ((stepV - 1) / 2);
	range.bottom = startPosY + (stepV / 2) + (numV - 1) * stepV;
	if (cb && traceStartPosX != -1 && traceStartPosY != -1)
		(*cb)(trackObjectDest);
}

InputHandler::InputHandler(Common::EventManager *eventManager, GraphicsEngine *gfx) : _evt(eventManager), _gfx(gfx),
	_realScreenWidth(gfx->realScreenWidth()), _realScreenHeight(gfx->realScreenHeight()), _virtualWidth(gfx->screenWidth()), _virtualHeight(gfx->screenHeight()) {
	static const InputEvent defaultKeyEvents[] = {
		// Arrow buttons
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_UP,			0x00, 0x01, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP8,		0x00, 0x01, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_DOWN,		0x00, 0x02, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP2,		0x00, 0x02, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_LEFT,		0x00, 0x04, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP4,		0x00, 0x04, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_RIGHT,		0x00, 0x08, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP6,		0x00, 0x08, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP7,		0x00, 0x05, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP9,		0x00, 0x09, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP3,		0x00, 0x0A, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_KP1,		0x00, 0x06, false },

		// Start button
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_RETURN,		0x00, 0x80, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_SPACE,		0x00, 0x80, false }
	};

	for (const InputEvent &k : defaultKeyEvents)
		_keyEvents.push_back(k);

	assert(_realScreenWidth > 0 && _realScreenHeight > 0 && _virtualWidth > 0 && _virtualHeight > 0);

	_mouseHandler = new MouseHandler(_realScreenWidth, _realScreenHeight, _virtualWidth, _virtualHeight);
}

InputHandler::~InputHandler() {
	delete _mouseHandler;
	_keyEvents.clear();
}

void InputHandler::update(GameState &state) {
	Common::Event evt;
	_lastKeys &= ~_releaseKeys;
	_releaseKeys = 0;
	state.input.singleFrameControllerFlags = state.input.singleFrameControllerFlagsRemapped = 0;

	if ((state.conf.mouseControl != 0) != _enableMouse || lightGunModeChanged() || (_mouseHandler->isActive() && !state.aseq) != _mouseHandlerActive)
		updateMouseCursor(state.conf.mouseControl && !state.aseq);

	updateMouseRegions(state, _enableMouse);

	while (_evt->pollEvent(evt)) {
		for (const InputEvent &k : _keyEvents) {
			if (evt.type == k.pressType && (k.kc == Common::KEYCODE_INVALID || evt.kbd.keycode == k.kc) && (k.kFlag == 0 || (evt.kbd.flags & k.kFlag))) {
				if (k.kc != Common::KEYCODE_INVALID && k.releaseType != Common::EVENT_INVALID) {
					state.input.sustainedControllerFlags |= k.internalEvent;
					// The A, B and C buttons can be reconfigured in the main menu. This applies the setting.
					for (int f = 4; f < 7; ++f) {
						if (k.internalEvent & (1 << f))
							state.input.sustainedControllerFlagsRemapped |= (1 << remapControllerButton(state.conf.controllerSetup, f));
					}
					state.input.sustainedControllerFlagsRemapped |= (k.internalEvent & ~0x70);
				}

				if (!(_lastKeys & k.internalEvent)) {
					state.input.singleFrameControllerFlags |= k.internalEvent;
					// The A, B and C buttons can be reconfigured in the main menu. This applies the setting.
					for (int f = 4; f < 7; ++f) {
						if (k.internalEvent & (1 << f))
							state.input.singleFrameControllerFlagsRemapped |= (1 << remapControllerButton(state.conf.controllerSetup, f));
					}
					state.input.singleFrameControllerFlagsRemapped |= (k.internalEvent & ~0x70);
					_lastKeys |= k.internalEvent;
					if (_keyRepeat || k.releaseType == Common::EVENT_INVALID)
						_releaseKeys |= k.internalEvent;
					if (k.updateCoords)
						lightGunUpdateCoords(state, evt);
				}

			} else if ((evt.type == k.releaseType) && (k.kc == Common::KEYCODE_INVALID || evt.kbd.keycode == k.kc) && (k.kFlag == 0 || (evt.kbd.flags & k.kFlag))) {
				_lastKeys &= ~k.internalEvent;
				if (k.kc != Common::KEYCODE_INVALID && k.releaseType != Common::EVENT_INVALID) {
					state.input.sustainedControllerFlags &= ~k.internalEvent;
					for (int f = 4; f < 7; ++f) {
						if (k.internalEvent & (1 << f))
							state.input.sustainedControllerFlagsRemapped &= ~(1 << remapControllerButton(state.conf.controllerSetup, f));
					}
					state.input.sustainedControllerFlagsRemapped &= ~(k.internalEvent & ~0x70);
				}
			}
		}

		if (_enableMouse)
			_mouseHandler->parseEvent(evt);
	}

	if (_enableMouse) {
		if (!state.input.singleFrameControllerFlags) {
			// If there are no "real" key presses we check if the mouse handler has produced something...
			_mouseHandler->raiseNextEvent(state.input.singleFrameControllerFlags, state.input.sustainedControllerFlags);

			if (state.input.singleFrameControllerFlags) {
				state.input.singleFrameControllerFlagsRemapped = state.input.singleFrameControllerFlags & ~0x70;
				for (int f = 4; f < 7; ++f) {
					if (state.input.singleFrameControllerFlags & (1 << f))
						state.input.singleFrameControllerFlagsRemapped |= (1 << remapControllerButton(state.conf.controllerSetup, f));
				}
			} else {
				state.input.singleFrameControllerFlagsRemapped = 0;
			}
			if (state.input.sustainedControllerFlags) {
				state.input.sustainedControllerFlagsRemapped = state.input.sustainedControllerFlags & ~0x70;
				for (int f = 4; f < 7; ++f) {
					if (state.input.sustainedControllerFlags & (1 << f))
						state.input.sustainedControllerFlagsRemapped |= (1 << remapControllerButton(state.conf.controllerSetup, f));
				}
			} else {
				state.input.sustainedControllerFlagsRemapped = 0;
			}
		}
	}

	if (lightGunActivated() && state.input.singleFrameControllerFlags & 0x100)
		_gfx->setVar(7, _gfx->getVar(7) | 4);
}

const Common::Point &InputHandler::getLightGunLastRealPos() const {
	return _dummy;
}

void InputHandler::resetMouseHandler() {
	_lastMouseMode = -1;
	_mouseHandler->clearTraceRegions();
}

void InputHandler::updateMouseCursor(bool configMouse) {
	bool lg = lightGunActivated();
	_enableMouse = configMouse;
	_mouseHandlerActive = _mouseHandler->isActive();
	if (lg) {
		resetMouseHandler();
		_gfx->toggleMouseCursor(GraphicsEngine::kMouseCursorCrosshair);
	} else {
		_gfx->toggleMouseCursor((_enableMouse && _mouseHandlerActive) ? GraphicsEngine::kMouseCursorDefault : GraphicsEngine::kMouseCursorNone);
	}
}

InputHandler *InputHandler::create(Common::Platform platform, Common::EventManager *eventManager, GraphicsEngine *gfx, UI *ui) {
	switch (platform) {
	case Common::kPlatformSegaCD:
		return createSegaInputHandler(eventManager, gfx, ui);
	default:
		break;
	};

	return nullptr;
}

} // End of namespace Snatcher

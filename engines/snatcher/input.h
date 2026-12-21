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


#ifndef SNATCHER_INPUT_H
#define SNATCHER_INPUT_H

#include "common/events.h"
#include "common/list.h"
#include "common/platform.h"
#include "common/scummsys.h"
#include "snatcher/state.h"


namespace Common {
class SeekableReadStream;
class SeekableWriteStream;
class EventManager;
}

namespace Snatcher {

class UI;
struct MouseTracker;

class MouseHandler {
public:
	MouseHandler(int realScreenWidth, int realScreenHeight, int virtualWidth, int virtualHeight) : _traceRegions(), _eventChain(), _realScreenWidth(realScreenWidth), _realScreenHeight(realScreenHeight), _virtualWidth(virtualWidth), _virtualHeight(virtualHeight) {
		assert(realScreenWidth > 0 && realScreenHeight > 0 && virtualWidth > 0 && virtualHeight > 0);
	}
	~MouseHandler() {}

	enum ControllerEventType : uint8 {
		kEventTypeInvalid = 0,
		kEventTypeSingleFrame = 1 << 0,
		kEventTypeSustained = 1 << 1
	};
	constexpr friend ControllerEventType operator|(ControllerEventType a, ControllerEventType b) {
		return static_cast<ControllerEventType>(static_cast<uint8>(a) | static_cast<uint8>(b));
	}

	struct ControllerEvent {
		ControllerEvent(ControllerEventType tp, uint16 flg) : type(tp), flags(flg) {}
		ControllerEvent() {}
		ControllerEventType type = kEventTypeInvalid;
		uint16 flags = 0;
	};

	struct EventMapping {
		EventMapping() : moveUp(), moveDown(), moveLeft(), moveRight(), buttonDownL(), buttonDownR(), scrollWheelUp(), scrollWheelDown() {}
		EventMapping(uint8 up, uint8 down, uint8 left, uint8 right, uint8 leftBtn, uint8 rightBtn, uint8 wheelUp, uint8 wheelDown) :
			moveUp(kEventTypeSingleFrame, up), moveDown(kEventTypeSingleFrame, down), moveLeft(kEventTypeSingleFrame, left), moveRight(kEventTypeSingleFrame, right),
				buttonDownL(kEventTypeSingleFrame, leftBtn), buttonDownR(kEventTypeSingleFrame, rightBtn), scrollWheelUp(kEventTypeSingleFrame, wheelUp), scrollWheelDown(kEventTypeSingleFrame, wheelDown) {}
		void clearButtonActions() {
			buttonDownL = ControllerEvent();
			buttonDownR = ControllerEvent();
			scrollWheelUp = ControllerEvent();
			scrollWheelDown = ControllerEvent();
		}
		ControllerEvent moveUp;
		ControllerEvent moveDown;
		ControllerEvent moveLeft;
		ControllerEvent moveRight;
		ControllerEvent buttonDownL;
		ControllerEvent buttonDownR;
		ControllerEvent scrollWheelUp;
		ControllerEvent scrollWheelDown;
	};

	enum TrackingMode : uint8 {
		kNoFollow				= 0,
		kFollowMovement			= 1 << 0,
		kFollowLeftClick		= 1 << 1,
		kFollowRightClick		= 1 << 2,
		kFollowLeftDrag			= 1 << 3,
		kFollowRightDrag		= 1 << 4,
		kSeekToCurPos			= 1 << 5,
		kFollowDefault = kFollowMovement | kFollowLeftClick | kFollowRightClick | kSeekToCurPos
	};
	constexpr friend TrackingMode operator|(TrackingMode a, TrackingMode b) {
		return static_cast<TrackingMode>(static_cast<uint8>(a) | static_cast<uint8>(b));
	}

	struct TraceRegion {
		TraceRegion(int16 x, int16 y, uint16 w, uint16 h, uint16 cellW, uint16 cellH, uint16 padW, uint16 padH, MouseTracker *cb, TrackingMode mode, int16 traceStartPosX, int16 traceStartPosY,
			int16 traceStepH, int16 traceStepV, EventMapping *eventMapping);

		bool contains(const Common::Point &p) const {
			return p.x >= left && p.x <= right && p.y >= top && p.y <= bottom;
		}

		int16 left = 0;
		int16 top = 0;
		int16 right = 0;
		int16 bottom = 0;
		int16 numH = 0;
		int16 numV = 0;
		int16 cellWidth = 0;
		int16 cellHeight = 0;
		int16 padWidth = 0;
		int16 padHeight = 0;
		int16 startPosX = 0;
		int16 startPosY = 0;
		int16 stepH = 0;
		int16 stepV = 0;
		Common::Rect range = Common::Rect(0, 0, 0, 0);
		EventMapping *events = nullptr;
		MouseTracker *tracker = nullptr;
		TrackingMode trackingMode = kNoFollow;
		mutable Common::Point trackObjectDest = Common::Point(0, 0);
	};

	void addTraceRegion(TraceRegion region);
	void clearTraceRegions();

	void parseEvent(const Common::Event &evt);
	void gotoLastPos(int delay);
	void raiseNextEvent(uint16 &singleFrameFlags, uint16 &sustainedFlags);
	bool isActive() const;

private:
	void followMouse(const Common::Point &newPos, int mouseEventType);
	template<bool swp> int16 getStepDistance(int16 x, int16 y, int16 remX, int16 remY, int16 dir, int16 &correction) const;
	typedef int16 (MouseHandler::*GetStepProc)(int16 x, int16 y, int16 remX, int16 remY, int16 dir, int16 &correction) const;

	Common::List<const ControllerEvent> _eventChain;
	Common::List<TraceRegion> _traceRegions;
	const TraceRegion *_newActiveRegion = nullptr;
	const TraceRegion *_lastActiveRegion = nullptr;
	Common::Point _clickedPos = Common::Point(0, -1);
	Common::Point _movePos = Common::Point(0, -1);
	bool _buttonDownL = false;
	bool _buttonDownR = false;
	uint8 _buttonFlagsL = 0;
	uint8 _buttonFlagsR = 0;
	uint8 _releaseFlags = 0;
	uint8 _releaseFlagsL = 0;
	uint8 _releaseFlagsR = 0;
	int _feedTimer = 0;
	const int _realScreenWidth = 0;
	const int _realScreenHeight = 0;
	const int _virtualWidth = 0;
	const int _virtualHeight = 0;
	const int _feedDelay = 1;
};

class GraphicsEngine;

class InputHandler {
	friend struct MouseTracker;
public:
	virtual ~InputHandler();

	void update(GameState &state);

	virtual void enableLightGun(bool enable) {}
	virtual const Common::Point &getLightGunLastRealPos() const;

	void resetMouseHandler();
	
private:
	void updateMouseCursor(bool configMouse);
	virtual void updateMouseRegions(const GameState &state, bool enable) = 0;
	virtual bool lightGunActivated() const { return false; }
	virtual bool lightGunModeChanged() const { return false; }
	virtual void lightGunUpdateCoords(GameState &state, const Common::Event &evt) {}
	virtual uint8 remapControllerButton(uint8 conf, uint8 bit) const { return bit; }
	virtual void mouseTrackingCallback(int id, Common::Point &v) const = 0;

	uint16 _lastKeys = 0;
	uint16 _releaseKeys = 0;
	bool _keyRepeat = false;
	bool _enableMouse = false;
	bool _mouseHandlerActive = false;
	Common::Point _dummy = Common::Point(0, 0);
	Common::EventManager *_evt = nullptr;

protected:
	InputHandler(Common::EventManager *eventManager, GraphicsEngine *gfx);

	struct InputEvent {
		Common::EventType pressType;
		Common::EventType releaseType;
		Common::KeyCode kc;
		uint16 kFlag;
		uint16 internalEvent;
		bool updateCoords;
	};

	Common::List<InputEvent> _keyEvents;
	GraphicsEngine *_gfx = nullptr;
	MouseHandler *_mouseHandler = nullptr;
	int _lastMouseMode = -1;

	const int _realScreenWidth = 0;
	const int _realScreenHeight = 0;
	const int _virtualWidth = 0;
	const int _virtualHeight = 0;

private:
	static InputHandler *createSegaInputHandler(Common::EventManager *eventManager, GraphicsEngine *gfx, UI *ui);

public:
	static InputHandler *create(Common::Platform platform, Common::EventManager *eventManager, GraphicsEngine *gfx, UI *ui);
};

struct MouseTracker {
	MouseTracker(int id, InputHandler *hdl) : handler(hdl), tid(id) {}
	InputHandler *handler = nullptr;
	const int tid = 0;
	void operator()(Common::Point &point) {
		if (handler)
			handler->mouseTrackingCallback(tid, point);
	}
};

} // End of namespace Snatcher

#endif // SNATCHER_INPUT_H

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


#include "snatcher/graphics.h"
#include "snatcher/input.h"
#include "snatcher/ui.h"

namespace Snatcher {

class SCDInputHandler : public InputHandler {
public:
	SCDInputHandler(Common::EventManager *eventManager, GraphicsEngine *gfx, UI *ui);
	~SCDInputHandler();

	void enableLightGun(bool enable) override;
	const Common::Point &getLightGunLastRealPos() const override;

private:
	void updateMouseRegions(const GameState &state, bool enable) override;
	bool lightGunActivated() const override;
	bool lightGunModeChanged() const override;
	void lightGunUpdateCoords(GameState &state, const Common::Event &evt) override;
	uint8 remapControllerButton(uint8 conf, uint8 bit) const override;

	void mouseTrackingCallback(int id, Common::Point &v) const override;

	mutable bool _enableLightGun = false;
	bool _enableLightGunRequest = false;
	Common::Point _realLightGunPos = Common::Point();

	UI *_ui = nullptr;
	int16 _mouseConfVar1 = 0;
	int16 _mouseConfVar2 = 0;
	int16 _uiAreaType = 0;

	MouseTracker *_mouseTracker = nullptr;
	MouseTracker *_mouseTracker2 = nullptr;
	MouseHandler::EventMapping _eventMapping;
	MouseHandler::EventMapping _eventMapping2;
	MouseHandler::EventMapping _eventMapping3;
};

SCDInputHandler::SCDInputHandler(Common::EventManager *eventManager, GraphicsEngine *gfx, UI *ui) : InputHandler(eventManager, gfx), _ui(ui) {
	static const InputEvent scdKeyEvents[] = {
		// A, B, C buttons
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_a,			0x00, 0x10, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_b,			0x00, 0x20, false },
		{ Common::EVENT_KEYDOWN,		Common::EVENT_KEYUP,		Common::KEYCODE_c,			0x00, 0x40, false },
		// Lightgun
		{ Common::EVENT_LBUTTONDOWN,	Common::EVENT_LBUTTONUP,	Common::KEYCODE_INVALID,	0x00, 0x100, true },
		// Lightgun Start button
		{ Common::EVENT_RBUTTONDOWN,	Common::EVENT_RBUTTONUP,	Common::KEYCODE_INVALID,	0x00, 0x200, false }
	};

	for (const InputEvent &k : scdKeyEvents)
		_keyEvents.push_back(k);

	_eventMapping = _eventMapping2 = _eventMapping3 = MouseHandler::EventMapping(0x01, 0x02, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00);

	// Special config for handling the flashlight
	_eventMapping3.buttonDownL = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSustained, 0x20);
	_eventMapping3.moveUp.type = _eventMapping3.moveDown.type = _eventMapping3.moveLeft.type = _eventMapping3.moveRight.type = MouseHandler::kEventTypeSingleFrame | MouseHandler::kEventTypeSustained;
	_eventMapping3.moveUp.flags |= 0x20;
	_eventMapping3.moveDown.flags |= 0x20;
	_eventMapping3.moveLeft.flags |= 0x20;
	_eventMapping3.moveRight.flags |= 0x20;
	// With these commented out lines, we could make the verbs selectable via mouse wheel and right click for the flashlight scene.
	// But it seems a bit confusing to suddenly have the C button assigned to right mouse clicking when it is usually left. And I
	// don't want the dragging of the light on the right button, that's just not comfortable (not even on desktop systems, but even
	// less on tablets and phones).
	//_eventMapping3.buttonDownR = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x40);
	//_eventMapping3.scrollWheelUp = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x01);
	//_eventMapping3.scrollWheelDown = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x02);
}

SCDInputHandler::~SCDInputHandler() {
	delete _mouseTracker;
	delete _mouseTracker2;
}

void SCDInputHandler::enableLightGun(bool enable) {
	_enableLightGunRequest = enable;
}

const Common::Point &SCDInputHandler::getLightGunLastRealPos() const {
	return _realLightGunPos;
}

void SCDInputHandler::mouseTrackingCallback(int id, Common::Point &v) const {
	v.x = 0;
	switch (id) {
	case 0:
		v.y = (_gfx->getAnimParameter(17, GraphicsEngine::kAnimParaFrame) == 3) ? 0 : 1;
		break;
	case 1:
		v.y = CLIP<int>(_gfx->getAnimParameter(25, GraphicsEngine::kAnimParaFrame) >> 2, 0, 3);
		break;
	case 2:
		v.y = CLIP<int>(_gfx->getAnimParameter(32, GraphicsEngine::kAnimParaFrame) >> 2, 0, 4);
		break;
	case 4:
		v.x = ((CLIP<int>(_ui->_flashLight.posX >> 16, -71, 69) + 72) >> 1);
		v.y = ((CLIP<int>(_ui->_flashLight.posY >> 16, -39, 37) + 40) >> 1);
		break;
	case 5:
		v.y = _ui->_hiliteVerb;
		break;
	case 6:
		v.x = CLIP<int>(((_ui->_vkeybPosTotal % 12) - 7) / 2, 0, 2);
		v.y = CLIP<int>(_ui->_vkeybPosTotal / 12, 0, 3);
		break;
	case 7:
		v.x = CLIP<int>(((_ui->_vkeybPosTotal % 52) - 27) / 2, 0, 12);
		v.y = CLIP<int>(_ui->_vkeybPosTotal / 52, 0, 2);
		break;
	default:
		v.y = 0;
		break;
	}
}

bool SCDInputHandler::lightGunActivated() const {
	_enableLightGun = _enableLightGunRequest;
	return _enableLightGun;
}

bool SCDInputHandler::lightGunModeChanged() const	{
	return _enableLightGun != _enableLightGunRequest;
}

void SCDInputHandler::lightGunUpdateCoords(GameState &state, const Common::Event &evt) {
	_realLightGunPos = evt.mouse;
	// Revert aspect ratio correction, if necessary.
	_realLightGunPos.x = (_realLightGunPos.x * _gfx->screenWidth()) / _gfx->realScreenWidth();
	_realLightGunPos.y = (_realLightGunPos.y * _gfx->screenHeight()) / _gfx->realScreenHeight();
	// The lightgun coordinates are supposed to be based on a 256 x 256 system, with 128 being
	// the screen center. I solve this by always adding the diff to the y-bias.
	state.input.lightGunPos.x = CLIP<int>(_realLightGunPos.x - state.conf.lightGunBias.x, 0, 255);
	state.input.lightGunPos.y = CLIP<int>(_realLightGunPos.y - state.conf.lightGunBias.y, 0, 255);
}

uint8 SCDInputHandler::remapControllerButton(uint8 conf, uint8 bit) const {
	static const uint8 scdKeyConfigs[6][3] = {
		{ 6, 4, 5 }, { 6, 5, 4 }, { 4, 6, 5 },
		{ 4, 5, 6 }, { 5, 4, 6 }, { 5, 6, 4 }
	};

	bit -= 4;
	assert(conf < ARRAYSIZE(scdKeyConfigs) && bit < ARRAYSIZE(scdKeyConfigs[0]));

	return scdKeyConfigs[conf][bit];
}

void SCDInputHandler::updateMouseRegions(const GameState &state, bool enable) {
	int mouseMode = -1;
	uint8 saveSlotHRange[4] = { 0 };

	if (enable) {
		if (state.modPhaseTop == 1 && state.modPhaseSub == 2) {
			// Main menu, load menu and startup/options menu
			const uint8 modeMenuFrames[] = {9, 10, 11};
			for (int i = 0; i < ARRAYSIZE(modeMenuFrames); ++i) {
				if (state.frameNo == modeMenuFrames[i]) {
					mouseMode = i;
					break;
				}
			}

			if (state.frameNo == 11) {
				if (_lastMouseMode == mouseMode && _mouseConfVar1 != state.conf.useLightGun)
					_lastMouseMode = -1;
				_mouseConfVar1 = state.conf.useLightGun;
			} else if (state.frameNo == 10) {
				if (_lastMouseMode != mouseMode) {
					int r = 1;
					uint8 *sr = nullptr;
					for (int i = 0; i < 4; ++i) {
						// For empty save slots, we have to extend the tracking range of the neighboring mouse regions
						// with valid slots, so they get smooth hilite transitions. We check the necessary adjustments here.
						if (state.saveInfo.slotUsage & (1 << i)) {
							sr = &saveSlotHRange[i];
							*sr = r;
							r = 1;
						} else if (sr) {
							if (*sr == 1)
								(*sr)++;
							else
								r = 3;
						}
					}
				}
			}

		} else if (state.modPhaseTop == 5) {
			if (_ui->_progress == 5) {
				// Text message display. We want to catch clicks anywhere in the verb area including the wait cursor.
				mouseMode = 3;
			} else if (_ui->_progress2 >= 100) {
				if (_ui->_verbInterfaceMode < 2) {
					// Normal verb interface and flashlight control.
					mouseMode = 5 - _ui->_verbInterfaceMode;
					int16 cv = _ui->_lastVerbDrawn;
					int16 cv2 = _ui->_numVerbsMax;
					if (_ui->_verbsTabCurPage == 2)
						cv = cv2 = _ui->_lastPageWrapPos;
					if (_lastMouseMode == mouseMode && (_mouseConfVar1 != cv || _mouseConfVar2 != cv2 || _uiAreaType != _gfx->getVerbAreaType()))
						_lastMouseMode = -1;
					_mouseConfVar1 = cv;
					_mouseConfVar2 = cv2;
					_uiAreaType = _gfx->getVerbAreaType();
					if (_mouseConfVar1 == 0 || !_gfx->transitionStateBusy())
						mouseMode = -1;
				} else {
					// Videophone and virtual keyboard.
					mouseMode = _ui->_verbInterfaceMode + 4;
					_mouseConfVar1 = 0;
					if (!_gfx->transitionStateBusy())
						mouseMode = -1;
				}
			}
		}
	}

	if (mouseMode == _lastMouseMode)
		return;

	_mouseHandler->clearTraceRegions();
	_eventMapping.clearButtonActions();
	_eventMapping2.clearButtonActions();
	delete _mouseTracker;
	delete _mouseTracker2;
	_mouseTracker = nullptr;
	_mouseTracker2 = nullptr;
	_lastMouseMode = mouseMode;

	if (mouseMode == -1)	
		return;

	_mouseTracker = new MouseTracker(mouseMode, this);

	switch (mouseMode) {
	case 0: // Main Menu
		_eventMapping.buttonDownL = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x80);
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(90, 164, 86, 26, 86, 13, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 0, 0, 1, 1, &_eventMapping));
		break;

	case 1: // Load Menu
		_eventMapping.buttonDownL = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x80);
		_eventMapping.buttonDownR = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x10);
		for (int i = 0; i < 4; ++i) {
			if (state.saveInfo.slotUsage & (1 << i)) {
				// Add trace regions only for valid slots. For the empty ones, we extend the tracking range of the neighboring regions appropriately, so that we get smooth hilite transitions.
				_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(56, 59 + 32 * i, 146, 27, 146, 27, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 0, i, 1, saveSlotHRange[i], &_eventMapping));
			}
		}
		_eventMapping2.buttonDownR = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x10);
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(0, 0, 256, 224, 256, 224, 0, 0, nullptr, MouseHandler::kNoFollow, -1, -1, 0, 0, &_eventMapping2));
		break;

	case 2: // Startup Menu
		// We need to add a trace region for each button, since they have different dimensions. But this also allows us to handle the input a bit better than what the controller does.
		// To modify the options we have to press left/right there. The A/B/C buttons do nothing. And if you hit start it will just start the game, regardless of the selected option
		// (unless it is the lightgun option, then it will start that). So instead, we allow left-clicking or mouse-wheeling the options and only launch the game when clicking the quit button.
		_eventMapping.buttonDownL = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x04);
		_eventMapping.scrollWheelUp = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x04);
		_eventMapping.scrollWheelDown = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x08);
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(40, 44, 175, 22, 175, 22, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 0, 0, 1, 1, &_eventMapping));
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(40, 72, 175, 38, 175, 38, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 0, 1, 1, 1, &_eventMapping));
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(40, 116, 175, 22, 175, 22, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 0, 2, 1, 1, &_eventMapping));
		_eventMapping2.buttonDownL = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x80);
		if (_mouseConfVar1)
			_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(40, 144, 175, 22, 175, 22, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 0, 3, 1, 1, &_eventMapping2));
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(96, 171, 63, 22, 63, 22, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 0, 4, 1, _mouseConfVar1 ? 1 : 3, &_eventMapping2));
		break;

	case 3: // Text Message
		_eventMapping.buttonDownL = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x40);
		_eventMapping.buttonDownR = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x20);
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(0, 0, 256, 224, 256, 224, 0, 0, nullptr, MouseHandler::kNoFollow, -1, -1, 0, 0, &_eventMapping));
		break;

	case 4: // Flashlight
		// We make the clickable area a bit larger than the actually explorable zone, so that players can click slightly out of bounds and still move the flashlight.
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(15, 5, 220, 126, 2, 2, 0, 0, _mouseTracker, MouseHandler::kFollowLeftClick | MouseHandler::kFollowLeftDrag, -19, -14, 2, 2, &_eventMapping3));
		_mouseTracker2 = _mouseTracker;
		_mouseTracker = new MouseTracker(5, this);

	//fallthrough
	case 5: // Verb Interface
		_eventMapping.buttonDownL = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x40);
		_eventMapping2.buttonDownR = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x20);
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(16, _uiAreaType ? 159 : 143, 224, _mouseConfVar1 * 9, 224, 9, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 0, 0, 1, 1, &_eventMapping));
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(16, _uiAreaType ? 159 : 143, 224, _mouseConfVar2 * 9, 224, _mouseConfVar2 * 9, 0, 0, nullptr, MouseHandler::kNoFollow, -1, -1, 0, 0, &_eventMapping2));
		break;

	case 6: // Videophone
		_eventMapping.buttonDownL = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x40);
		_eventMapping.buttonDownR = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x20);
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(200, 151, 41, 57, 9, 9, 7, 7, _mouseTracker, MouseHandler::kFollowDefault, 0, 0, 1, 1, &_eventMapping));
		break;

	case 7: // Virtual Keyboard. We need multiple regions, since the keys in the bottom row have different sizes.
		_eventMapping.buttonDownL = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x40);
		_eventMapping.buttonDownR = MouseHandler::ControllerEvent(MouseHandler::kEventTypeSingleFrame, 0x20);
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(25, 161, 206, 30, 14, 14, 2, 2, _mouseTracker, MouseHandler::kFollowDefault, 0, 0, 1, 1, &_eventMapping));
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(25, 193, 46, 14, 14, 14, 2, 0, _mouseTracker, MouseHandler::kFollowDefault, 0, 2, 1, 1, &_eventMapping));
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(72, 193, 46, 14, 46, 14, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 4, 2, 3, 1, &_eventMapping));
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(121, 193, 62, 14, 62, 14, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 7, 2, 4, 1, &_eventMapping));
		_mouseHandler->addTraceRegion(MouseHandler::TraceRegion(185, 193, 46, 14, 46, 14, 0, 0, _mouseTracker, MouseHandler::kFollowDefault, 11, 2, 3, 1, &_eventMapping));
		break;
	default:
		break;
	}

	if (mouseMode != 3)
		_mouseHandler->gotoLastPos(mouseMode == 5 && _mouseConfVar1 == _mouseConfVar2 ? 8 : 6);
}

InputHandler *InputHandler::createSegaInputHandler(Common::EventManager *eventManager, GraphicsEngine *gfx, UI *ui) {
	return new SCDInputHandler(eventManager, gfx, ui);
}

} // End of namespace Snatcher

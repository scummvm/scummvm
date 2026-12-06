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

#include "common/endian.h"
#include "common/events.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "bolt/bolt.h"
#include "bolt/carnival/cdi_display.h"

namespace Bolt {

static const byte kButtonTable[16] = {
	0x00, 0x01, 0x02, 0x03, 0x02, 0x03, 0x02, 0x03, 0x05, 0x05, 0x07, 0x07, 0x04, 0x05, 0x06, 0x07
};

static const byte kDirectionTable[16] = {
	0xFF, 0x02, 0x06, 0xFF, 0x04, 0x03, 0x05, 0xFF, 0x00, 0x01, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

bool BoltEngine::initInterrupts() {
	_intStruct.tickStep = 1;
	_intStruct.frameStep = 1;
	_intStruct.spare = 0x1A5E0;
	_intStruct.fieldTotal = 0;

	return true;
}

void BoltEngine::termInterrupts() {
}

void BoltEngine::addIntNode(IntNode *node) {
	IntNode *tail;

	if (node == nullptr)
		return;

	node->next = nullptr;

	if (_intRoot == nullptr) {
		_intRoot = node;
		return;
	}

	tail = _intRoot;
	while (tail->next != nullptr)
		tail = tail->next;

	tail->next = node;
}

void BoltEngine::deleteIntNode(IntNode *node) {
	IntNode *current;

	if (node == nullptr)
		return;

	if (node == _intRoot) {
		_intRoot = nullptr;
		return;
	}

	current = _intRoot;
	while (current != nullptr && current->next != node)
		current = current->next;

	if (current != nullptr)
		current->next = node->next;
}

int32 BoltEngine::addSignal(SignalHandler func, int32 arg) {
	int32 slot;

	for (slot = 0; slot < (int32)ARRAYSIZE(_signalFuncs); slot++) {
		if (_signalFuncs[slot] == nullptr) {
			_signalFuncs[slot] = func;
			_signalArgs[slot] = arg;
			return 0x100 + slot * 4;
		}
	}

	return 0;
}

void BoltEngine::removeSignal(int32 code) {
	int32 slot = (code - 0x100) / 4;

	if (code < 0x100)
		return;

	if (slot >= (int32)ARRAYSIZE(_signalFuncs) || (code & 3) != 0) {
		warning("BoltEngine::removeSignal(): The signal code 0x%X is out of range", code);
		return;
	}

	_signalFuncs[slot] = nullptr;
	_signalArgs[slot] = 0;
}

void BoltEngine::dispatchSignal(int32 code) {
	int32 slot = (code - 0x100) / 4;

	if ((code & 0x17C) == code && code >= 0x100 && slot < (int32)ARRAYSIZE(_signalFuncs) && _signalFuncs[slot] != nullptr) {
		_signalFuncs[slot](_signalArgs[slot]);
		return;
	}

	warning("BoltEngine::dispatchSignal(): Unexpected signal number $%X - Application terminated", code);
}

void BoltEngine::videoSig() {
	IntNode *node;
	uint32 start;
	uint32 end;
	uint32 count;
	int16 flipCountdown = _intStruct.flipCountdown;
	bool acknowledge = true;

	if (flipCountdown >= 0) {
		flipCountdown--;
		_intStruct.flipCountdown = flipCountdown;

		if (flipCountdown > 0)
			acknowledge = false;
	}

	if (acknowledge) {
		if (_flipRequest & 1) {
			_flipRequest &= 0xFE;
			_intStruct.flipCountdown = _intStruct.flipReload;
		}
	}

	if (_syncFlip != 0) {
		setLCT(_syncFlip);
		_syncFlip = 0;
		_colorChange |= 1;
	}

	for (node = _intRoot; node != nullptr; node = node->next) {
		if (node->flags & 1)
			continue;

		if (!(node->flags & 2)) {
			node->counter--;
			if (node->counter > 0)
				continue;

			node->counter = node->reload;
		}

		if (node->func == nullptr) {
			warning("BoltEngine::videoSig(): The interrupt node has no function");
			continue;
		}

		node->func();
	}

	if (_colorChange & 1) {
		_colorChange &= 0xFE;

		if ((int16)_cdiLowColor <= (int16)_cdiHighColor) {
			start = (uint16)(_cdiLowColor + (uint16)((uint16)(_cdiLowColor + 0x40) >> 6));
			end = (uint32)_cdiHighColor + (((uint32)_cdiHighColor + 0x40) >> 6);
			count = end - start + 1;

			if (count <= 0x104 && start < 0x104)
				_compositor->dcWrfct(_vPath, _fctA, start + 0x14, count, _cdiColors + start * sizeof(uint32));
		}

		_cdiLowColor = 0x100;
		_cdiHighColor = 0;
	}

	_intStruct.frameCount += _intStruct.frameStep;
	_intStruct.tickCount += _intStruct.tickStep;
	_intStruct.fieldCount++;
	_intStruct.fieldTotal++;

	_compositor->dcSsig(_vPath, _vidSignal, 0);
}

void BoltEngine::videoSigCb(int32 arg) {
	((BoltEngine *)g_engine)->videoSig();
}

void BoltEngine::waitFrame(int32 count) {
	int32 remaining = count;
	uint16 previous;

	if (remaining <= 0)
		return;

	do {
		previous = _intPtr->frameCount;

		while (_intPtr->frameCount == previous && !shouldQuit())
			osSleep(1);

		remaining--;
	} while (remaining > 0);
}

bool BoltEngine::initInput() {
	ControllerRecord record;
	Common::String name;
	int16 found = 0;
	int32 i;

	for (;;) {
		name = csdDevname(5, found + 1);
		if (name.empty())
			break;

		_controllerData[found].path = osOpen(name, 3);
		if (_controllerData[found].path == -1)
			break;

		_compositor->ptOrg(_controllerData[found].path, 0, 0);
		_compositor->ptPos(_controllerData[found].path, 0x180, 0xF0);

		found++;
		if (3 < found)
			break;
	}

	_numControllers = found;

	for (i = 0; i <= 3; i++) {
		_controllerData[i].flags = 0;
		_controllerData[i].lastX = 0x180;
		_controllerData[i].lastY = 0xF0;
	}

	for (i = 0; i < _numControllers; i++)
		readController(8 + i, &record);

	return true;
}

bool BoltEngine::readController(int16 code, ControllerRecord *record) {
	return readControllerPointer(code & 3, record);
}

bool BoltEngine::readControllerPointer(int16 index, ControllerRecord *record) {
	ControllerData *controller;
	uint32 buttons = 0;
	int32 x = 0;
	int32 y = 0;
	int16 delta;
	int16 leftover;
	int16 absX;
	int16 absY;
	int16 savedX;
	uint16 bits;
	byte state;

	if (index >= _numControllers) {
		*record = ControllerRecord();
		return false;
	}

	controller = &_controllerData[index];

	_compositor->ptCoord(controller->path, &buttons, &x, &y);

	delta = (int16)x;
	if (!(controller->flags & 2)) {
		delta = (int16)(x - controller->lastX);

		if (!(controller->flags & 1))
			delta = (int16)(delta + controller->remainderX);

		controller->remainderX = 0;
	}

	if (!(controller->flags & 1)) {
		leftover = delta;

		if (delta == -1)
			delta = 0;

		delta = (int16)(delta >> 1);
		leftover = (int16)(leftover - (int16)(delta + delta));
		controller->remainderX = leftover;
	}

	record->deltaX = delta;

	delta = (int16)y;
	if (!(controller->flags & 2)) {
		delta = (int16)(y - controller->lastY);

		if (!(controller->flags & 1))
			delta = (int16)(delta + controller->remainderY);

		controller->remainderY = 0;
	}

	if (!(controller->flags & 1)) {
		leftover = delta;

		if (delta == -1)
			delta = 0;

		delta = (int16)(delta >> 1);
		leftover = (int16)(leftover - (int16)(delta + delta));
		controller->remainderY = leftover;
	}

	record->deltaY = delta;

	if (!(controller->flags & 2)) {
		if (x != controller->lastX || y != controller->lastY) {
			_compositor->ptPos(controller->path, 0x180, 0xF0);
			controller->lastX = 0x180;
			controller->lastY = 0xF0;
		}
	}

	state = controller->stateA;
	if (buttons & 1)
		state |= 8;

	state = kButtonTable[state];
	record->buttonA = state;
	controller->stateA = state & 0xFC;

	state = controller->stateB;
	if (buttons & 2)
		state |= 8;

	state = kButtonTable[state];
	record->buttonB = state;
	controller->stateB = state & 0xFC;

	record->spare[0] = 0;
	record->spare[1] = 0;

	bits = 0;
	absX = record->deltaX;
	absY = record->deltaY;

	if (absX != 0) {
		if (absX > 0) {
			bits |= 1;
		} else {
			bits |= 2;
			absX = (int16)-absX;
		}
	}

	if (absY != 0) {
		if (absY > 0) {
			bits |= 4;
		} else {
			bits |= 8;
			absY = (int16)-absY;
		}
	}

	savedX = absX;
	absX = (int16)((uint16)absX >> 1);

	if (absX < absY) {
		absY = (int16)((uint16)absY >> 1);

		if (!(absY < savedX))
			bits &= 0xFFFC;
	} else {
		bits &= 0xFFF3;
	}

	record->directionBits = (int16)bits;
	record->direction = (int16)(int8)kDirectionTable[bits];

	return true;
}

Common::String BoltEngine::csdDevname(int32 type, int32 num) {
	if (num != 1)
		return Common::String();

	switch (type) {
	case 2:
		return "/audio";
	case 3:
		return "/video";
	case 5:
		return "/pointer";
	default:
		return Common::String();
	}
}

Common::String BoltEngine::csdDevparam(const Common::String &name) {
	if (name == "/video")
		return _tvPal ? "TV 625" : "TV";

	return Common::String();
}

int32 BoltEngine::osOpen(const Common::String &name, int32 mode) {
	if (name == "/audio")
		return kAudioPath;

	return _compositor->openPath(name);
}

int32 BoltEngine::osClose(int32 path) {
	if (path == kAudioPath)
		return 0;

	return _compositor->closePath(path);
}

void BoltEngine::osSleep(int32 ticks) {
	int32 i;

	for (i = 0; i < ticks; i++)
		pumpSignals();
}

int32 BoltEngine::scAtten(int32 path, uint32 attenuation) {
	if (path != kAudioPath) {
		_compositor->setErrno(201);
		return -1;
	}

	return 0;
}

void BoltEngine::pumpSignals() {
	Common::Event event;
	uint64 elapsed;
	uint32 now;
	int32 pending;
	int32 signal;
	int32 i;

	if (_inPumpSignals)
		return;

	_inPumpSignals = true;

	while (_eventMan->pollEvent(event) && !shouldQuit()) {
		switch (event.type) {
		case Common::EVENT_MOUSEMOVE:
			_compositor->addPointerMotion(event.relMouse.x, event.relMouse.y);
			break;
		case Common::EVENT_LBUTTONDOWN:
			_hostButtons |= 1;
			_compositor->setPointerButtons(_hostButtons);
			break;
		case Common::EVENT_LBUTTONUP:
			_hostButtons &= ~1u;
			_compositor->setPointerButtons(_hostButtons);
			break;
		case Common::EVENT_RBUTTONDOWN:
			_hostButtons |= 2;
			_compositor->setPointerButtons(_hostButtons);
			break;
		case Common::EVENT_RBUTTONUP:
			_hostButtons &= ~2u;
			_compositor->setPointerButtons(_hostButtons);
			break;
		default:
			break;
		}
	}

	now = _system->getMillis();

	if (!_fieldClockStarted) {
		_fieldEpoch = now;
		_fieldCount = 0;
		_fieldClockStarted = true;
	}

	elapsed = ((uint64)(now - _fieldEpoch) * (_tvPal ? 50 : 60)) / 1000;
	pending = (int32)(elapsed - _fieldCount);

	if (pending > 6) {
		_fieldCount += pending - 6;
		pending = 6;
	}

	for (i = 0; i < pending && !shouldQuit(); i++) {
		_fieldCount++;

		signal = _compositor->latchField();
		if (signal != 0)
			dispatchSignal(signal);
	}

	if (pending > 0) {
		_compositor->runField();
		_compositor->present();
	} else {
		_system->delayMillis(1);
	}

	_inPumpSignals = false;
}

} // End of namespace Bolt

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
#include "common/system.h"
#include "common/textconsole.h"

#include "bolt/bolt.h"
#include "bolt/carnival/cdi_audio.h"
#include "bolt/carnival/cdi_display.h"
#include "bolt/carnival/cdi_mpeg.h"
#include "bolt/carnival/cdi_pointer.h"
#include "bolt/carnival/cdi_stream.h"

namespace Bolt {

static const byte kButtonTable[16] = {
	0x00, 0x01, 0x02, 0x03, 0x02, 0x03, 0x02, 0x03, 0x05, 0x05, 0x07, 0x07, 0x04, 0x05, 0x06, 0x07
};

static const byte kMaxDeferredSignals = 8;

static const byte kDirectionTable[16] = {
	0xFF, 0x02, 0x06, 0xFF, 0x04, 0x03, 0x05, 0xFF, 0x00, 0x01, 0x07, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

bool BoltEngine::initInterrupts() {
	_intStruct.tickStep = 1;
	_intStruct.frameStep = 1;

	return true;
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
	_signalDeferred[slot] = 0;
}

void BoltEngine::dispatchSignal(int32 code) {
	int32 slot = (code - 0x100) / 4;

	if ((code & 0x17C) == code && code >= 0x100 && slot < (int32)ARRAYSIZE(_signalFuncs) && _signalFuncs[slot] != nullptr) {
		if (_signalActive[slot]) {
			if (code == _vidSignal)
				_compositor->dcSsig(_vPath, _vidSignal, 0);
			else if (_signalDeferred[slot] < kMaxDeferredSignals)
				_signalDeferred[slot]++;
			else
				warning("BoltEngine::dispatchSignal(): The deferred signal queue of the slot %d is full", slot);

			return;
		}

		_signalActive[slot] = true;
		_signalFuncs[slot](_signalArgs[slot]);

		while (_signalDeferred[slot] > 0 && _signalFuncs[slot] != nullptr) {
			_signalDeferred[slot]--;
			_signalFuncs[slot](_signalArgs[slot]);
		}

		_signalDeferred[slot] = 0;
		_signalActive[slot] = false;
		return;
	}

	warning("BoltEngine::dispatchSignal(): The signal code 0x%X has no handler", code);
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

Common::String BoltEngine::csdDevnameMem(int32 type, int32 num) {
	if (_mpeg == nullptr || num != 1)
		return Common::String();

	if (type == 0x5A)
		return "/mv";

	if (type == 0x5B)
		return "/ma";

	return Common::String();
}

int32 BoltEngine::osOpen(const Common::String &name, int32 mode) {
	if (name == "/mv")
		return kMpegVideoPath;

	if (name == "/ma")
		return kMpegAudioPath;

	if (name == "/audio")
		return kAudioPath;

	if (name.hasPrefix("/"))
		return _compositor->openPath(name);

	return _stream->openPath(name);
}

int32 BoltEngine::osClose(int32 path) {
	if (path == kMpegVideoPath || path == kMpegAudioPath || path == kAudioPath)
		return 0;

	if (path >= CdiStreamPlayer::kFirstPath)
		return _stream->closePath(path);

	return _compositor->closePath(path);
}

int32 BoltEngine::osLseek(int32 path, int32 position, int32 whence) {
	if (path < CdiStreamPlayer::kFirstPath) {
		_compositor->setErrno(201);
		return -1;
	}

	return _stream->seekPath(path, position, whence);
}

void BoltEngine::waitMilliseconds(uint32 milliseconds) {
	uint32 deadline = _system->getMillis() + milliseconds;

	while (_system->getMillis() < deadline && !shouldQuit()) {
		pumpSignals();
		_system->delayMillis(1);
	}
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

	_audio->setAttenuation(attenuation);

	return 0;
}

void BoltEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);

	releaseInput();
}

void BoltEngine::releaseInput() {
	_hostButtons = 0;

	if (_pointer != nullptr)
		_pointer->releaseAll();
}

void BoltEngine::pumpSignals() {
	Common::Event event;
	uint64 elapsed;
	uint32 now;
	int32 pending;
	int32 signal;
	int32 i;

	_pumpDepth++;

	while (_eventMan->pollEvent(event) && !shouldQuit()) {
		switch (event.type) {
		case Common::EVENT_MOUSEMOVE:
			_pointer->setHostPointer(event.mouse.x, event.mouse.y);
			break;
		case Common::EVENT_LBUTTONDOWN:
			_pointer->setHostPointer(event.mouse.x, event.mouse.y);
			_hostButtons |= 1;
			_pointer->setButtons(_hostButtons);
			break;
		case Common::EVENT_LBUTTONUP:
			_pointer->setHostPointer(event.mouse.x, event.mouse.y);
			_hostButtons &= ~1u;
			_pointer->setButtons(_hostButtons);
			break;
		case Common::EVENT_RBUTTONDOWN:
			_pointer->setHostPointer(event.mouse.x, event.mouse.y);
			_hostButtons |= 2;
			_pointer->setButtons(_hostButtons);
			break;
		case Common::EVENT_RBUTTONUP:
			_pointer->setHostPointer(event.mouse.x, event.mouse.y);
			_hostButtons &= ~2u;
			_pointer->setButtons(_hostButtons);
			break;
		case Common::EVENT_KEYDOWN:
		case Common::EVENT_KEYUP:
			switch (event.kbd.keycode) {
			case Common::KEYCODE_LEFT:
				_pointer->setPadKey(CdiPointer::kPadLeft, event.type == Common::EVENT_KEYDOWN);
				break;
			case Common::KEYCODE_RIGHT:
				_pointer->setPadKey(CdiPointer::kPadRight, event.type == Common::EVENT_KEYDOWN);
				break;
			case Common::KEYCODE_UP:
				_pointer->setPadKey(CdiPointer::kPadUp, event.type == Common::EVENT_KEYDOWN);
				break;
			case Common::KEYCODE_DOWN:
				_pointer->setPadKey(CdiPointer::kPadDown, event.type == Common::EVENT_KEYDOWN);
				break;
			case Common::KEYCODE_ESCAPE:
				_pointer->setPadButton(event.type == Common::EVENT_KEYDOWN);
				break;
			default:
				break;
			}

			break;
		case Common::EVENT_FOCUS_LOST:
			releaseInput();
			break;
		default:
			break;
		}
	}

	_stream->advance(_system->getMillis());

	if (_pumpDepth == 1 && _mpeg != nullptr)
		_mpeg->advance(_system->getMillis());

	now = _system->getMillis();

	pumpAlarms(now);
	_audio->pump(now);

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

	_pumpDepth--;
}

} // End of namespace Bolt

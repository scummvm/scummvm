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

#include "common/debug.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "audio/audiostream.h"
#include "audio/decoders/raw.h"

#include "backends/audiocd/audiocd.h"

#include "graphics/cursorman.h"

#include "tiger/detection.h"
#include "tiger/graphics.h"
#include "tiger/resource.h"
#include "tiger/scene.h"
#include "tiger/tiger.h"

namespace Tiger {

static const uint32 kOpcodeBit = 0x80000000;

ScenePlayer::ScenePlayer(TigerEngine *vm) : _vm(vm), _speech(nullptr), _speechPlaying(false) {
	_preloadedCel = nullptr;
	_pointerHidden = false;
	_pointerWasVisible = true;
	reset();
}

ScenePlayer::~ScenePlayer() {
	stopSound();
	reset();
}

void ScenePlayer::reset() {
	for (uint i = 0; i < _objects.size(); ++i) {
		if (_vm->_gfx && _objects[i]->getMagic() == kMagicCel)
			_vm->_gfx->forgetCel(*(Cel *)_objects[i]);
		delete _objects[i];
	}
	_objects.clear();
	delete _preloadedCel;	// read by loadCelShownTooEarly but never claimed by a LOAD
	_preloadedCel = nullptr;
	_code.clear();
	_pc = 0;
	_sp = 0;
	memset(_stack, 0, sizeof(_stack));
	memset(_vars, 0, sizeof(_vars));
	memset(_slots, 0, sizeof(_slots));
	_pendingClut = nullptr;
	_preloadedSound = nullptr;
	_clockStarted = false;
	_soundStarted = false;
	_startTime = 0;
	if (_file.isOpen())
		_file.close();
}

bool ScenePlayer::play(const Common::Path &filename) {
	stopSound();
	reset();

	if (!_file.open(filename)) {
		warning("Tiger: can't open scene '%s'", filename.toString().c_str());
		return false;
	}

	Rtf rtf;
	if (!rtf.load(_file) || rtf._type != Rtf::kTypeScript) {
		warning("Tiger: '%s' is not a scene script", filename.toString().c_str());
		_file.close();
		return false;
	}
	_code = rtf._code;

	debugC(1, kDebugScript, "Playing scene '%s' (%d dwords)", filename.toString().c_str(), _code.size());
	_pointerHidden = false;

	while (_pc < _code.size() && !_vm->shouldQuit() && !_vm->isSkipRequested()) {
		const uint32 word = _code[_pc++];
		if (!(word & kOpcodeBit)) {
			push(word);
			continue;
		}
		if (!execute(word & 0x7F))
			break;
	}

	stopSound();
	reset();
	_vm->clearSkipRequest();
	if (_pointerHidden)
		CursorMan.showMouse(_pointerWasVisible);
	return true;
}

void ScenePlayer::hidePointer() {
	// In the original the pointer disappears once a scene shows pictures and comes
	// back when it ends (checked against recordings of both games). It stays during
	// sound-only scenes, such as Condor's time announcements.
	if (_pointerHidden)
		return;
	_pointerWasVisible = CursorMan.isVisible();
	CursorMan.showMouse(false);
	_pointerHidden = true;
}

uint32 ScenePlayer::pop() {
	if (_sp <= 0) {
		warning("Tiger: RTF stack underflow at %d", _pc - 1);
		return 0;
	}
	return _stack[--_sp];
}

void ScenePlayer::push(uint32 value) {
	if (_sp >= kStackSize) {
		warning("Tiger: RTF stack overflow at %d", _pc - 1);
		return;
	}
	_stack[_sp++] = value;
}

uint32 ScenePlayer::addObject(TigerObject *obj) {
	if (!obj)
		return 0;
	_objects.push_back(obj);
	return _objects.size();
}

TigerObject *ScenePlayer::getObject(uint32 handle) const {
	if (handle == 0 || handle > _objects.size())
		return nullptr;
	return _objects[handle - 1];
}

TigerObject *ScenePlayer::loadNextObject() {
	// rtf_loadNextObject: api_load("", 3) = next object of the open file
	TigerObject *obj = loadObject(_file);
	if (!obj)
		warning("Tiger: LOAD failed at offset %d", (int)_file.pos());
	return obj;
}

Cel *ScenePlayer::loadCelShownTooEarly(uint32 slot) {
	// Murder's INTRO.RTF (slots 7 and 8) and P14.RTF (slot 2) show a slot just *before*
	// "LOAD; <slot>; CELUSE" binds its picture, probably a bug in the scene compiler.
	// The original only changes the palette there, so those three pictures never appear
	// (the title card at the end of the intro, the Professor reading in P14). We restore
	// them: the picture is read now, and the following LOAD returns it.
	if (_pc + 2 >= _code.size() || _code[_pc] != (kOpcodeBit | kOpLoad) ||
			_code[_pc + 1] != slot || _code[_pc + 2] != (kOpcodeBit | kOpCelUse))
		return nullptr;

	if (!_preloadedCel)
		_preloadedCel = loadNextObject();
	if (!_preloadedCel || _preloadedCel->getMagic() != kMagicCel)
		return nullptr;

	debugC(1, kDebugScript, "Slot %d shown before it is loaded: picture restored", slot);
	return (Cel *)_preloadedCel;
}

Cel *ScenePlayer::getSlot(uint32 slot) const {
	return (slot < kNumSlots) ? _slots[slot] : nullptr;
}

void ScenePlayer::flushPendingClut() {
	// rtf_flushPendingClut
	if (_pendingClut) {
		_vm->_gfx->setPalette(*_pendingClut);
		_pendingClut = nullptr;
	}
}

bool ScenePlayer::execute(uint32 op) {
	switch (op) {
	case kOpPrint:
		debugC(1, kDebugScript, "RTF print: %d", pop());
		break;

	case kOpLoad:
		if (_preloadedCel) {
			// Already read by a show op (see loadCelShownTooEarly)
			push(addObject(_preloadedCel));
			_preloadedCel = nullptr;
		} else {
			push(addObject(loadNextObject()));
		}
		break;

	case kOpCelFree: {
		// Freeing a cel also drops the screen saved under it, without restoring it
		const uint32 slot = pop();
		Cel *cel = getSlot(slot);
		if (cel)
			_vm->_gfx->forgetCel(*cel);
		if (slot < kNumSlots)
			_slots[slot] = nullptr;
		break;
	}

	case kOpWait:
		opWait(pop());
		break;

	case kOpSetVar: {
		const uint32 index = pop();
		const uint32 value = pop();
		if (index < kNumVars)
			_vars[index] = value;
		break;
	}

	case kOpGetVar: {
		const uint32 index = pop();
		push(index < kNumVars ? _vars[index] : 0);
		break;
	}

	case kOpDrop:
		pop();
		break;

	case kOpShowCelSave: {
		// rtfop10: pop slot, then the transition id, which is ignored (always a plain draw).
		// api_celShowSaveBg saves the screen under the cel, then draws it. A cel that
		// is already shown is left alone. The slot keeps its cel for op 0x11.
		const uint32 slot = pop();
		pop();
		Cel *cel = getSlot(slot);

		debugC(2, kDebugScript, "ShowCelSave slot %d%s", slot, cel ? "" : " (empty slot)");

		flushPendingClut();
		if (cel && !_vm->_gfx->hasSavedArea(*cel)) {
			hidePointer();
			_vm->_gfx->showCel(*cel, kTransitionDraw);
		}
		break;
	}

	case kOpShowCel:
	case kOpShowCelKeep: {
		// rtfop12_showCel / rtfop1F_showCelAlt: pop slot, then transition id
		const uint32 slot = pop();
		const uint32 transition = pop();
		Cel *cel = getSlot(slot);
		if (!cel)
			cel = loadCelShownTooEarly(slot);

		debugC(2, kDebugScript, "ShowCel op %02X slot %d transition %d%s", op, slot, transition, cel ? "" : " (empty slot)");

		// The original only flushes the palette and draws when the cel is larger than 4x4.
		flushPendingClut();
		if (cel && (cel->_surface.w > 4 || cel->_surface.h > 4)) {
			hidePointer();
			_vm->_gfx->drawCel(*cel, transition);
		}

		// Only op 0x12 frees the slot; 0x1F keeps it (INTRO alternates two slots with it)
		if (op == kOpShowCel && slot < kNumSlots)
			_slots[slot] = nullptr;
		break;
	}

	case kOpHideCel: {
		// rtfop11: pop slot, then the transition id (ignored). api_celHide puts back the
		// screen saved by op 0x10, then the cel is freed.
		const uint32 slot = pop();
		pop();
		Cel *cel = getSlot(slot);
		if (cel)
			_vm->_gfx->hideCel(*cel);
		if (slot < kNumSlots)
			_slots[slot] = nullptr;
		break;
	}

	case kOpCelUse: {
		// rtfop13: pop slot, then the cel handle
		const uint32 slot = pop();
		const uint32 handle = pop();
		TigerObject *obj = getObject(handle);
		if (slot < kNumSlots) {
			_slots[slot] = (obj && obj->getMagic() == kMagicCel) ? (Cel *)obj : nullptr;
			if (obj && !_slots[slot])
				warning("Tiger: CELUSE on a non-cel object (0x%04X)", obj->getMagic());
		}
		break;
	}

	case kOpCdPlay: {
		const uint32 track = pop();
		debugC(1, kDebugSound, "CD play track %d", track);
		g_system->getAudioCDManager()->play(track, 1, 0, 0);
		break;
	}

	case kOpCdStop:
		debugC(1, kDebugSound, "CD stop");
		g_system->getAudioCDManager()->stop();
		break;

	case kOpSndPlay:
		queueSound(getObject(pop()));
		break;

	case kOpSndNext: {
		TigerObject *obj = _preloadedSound;
		_preloadedSound = nullptr;
		if (!obj)
			obj = getObject(addObject(loadNextObject()));
		queueSound(obj);
		break;
	}

	case kOpSetClut: {
		// rtfop20: deferred until the next cel display
		TigerObject *obj = getObject(pop());
		if (obj && obj->getMagic() == kMagicClut)
			_pendingClut = (const Clut *)obj;
		break;
	}

	case kOpEnd:
		return false;

	default:
		// 0-4, 7-9, 0x0F, 0x17, 0x19-0x1E: no-op in the original table
		break;
	}

	return true;
}

void ScenePlayer::opWait(uint32 target) {
	// rtfop0B_waitUntil
	if (!_soundStarted && (int32)target > 0) {
		// The first positive wait starts the sound and (re)starts the scene clock
		startSound();
		_soundStarted = true;
		_startTime = g_system->getMillis();
		_clockStarted = true;
	}

	if (target == 0 && !_clockStarted) {
		_startTime = g_system->getMillis();
		_clockStarted = true;
		return;
	}

	const uint32 end = _startTime + target;

	// If the next opcode is SNDNEXT, load the sound now so it starts without a gap
	if (_pc < _code.size() && _code[_pc] == (kOpcodeBit | kOpSndNext) && !_preloadedSound) {
		_preloadedSound = loadNextObject();
		addObject(_preloadedSound);
	}

	while (g_system->getMillis() < end) {
		if (!_vm->pollEvents() || _vm->isSkipRequested())
			return;
		g_system->updateScreen();
		g_system->delayMillis(5);
	}
}

void ScenePlayer::queueSound(TigerObject *obj) {
	if (!obj || obj->getMagic() != kMagicSound)
		return;

	const Sound *snd = (const Sound *)obj;
	if (snd->_data.empty())
		return;

	if (!_speech)
		_speech = Audio::makeQueuingAudioStream(Sound::kSampleRate, false);

	byte *buf = (byte *)malloc(snd->_data.size());
	memcpy(buf, snd->_data.data(), snd->_data.size());
	_speech->queueBuffer(buf, snd->_data.size(), DisposeAfterUse::YES, Audio::FLAG_UNSIGNED);

	debugC(2, kDebugSound, "Queued %d bytes of speech", snd->_data.size());

	// Sounds queued after the scene clock started play immediately
	if (_soundStarted)
		startSound();
}

void ScenePlayer::startSound() {
	// sub_19732: start the playback of the queued speech
	if (_speech && !_speechPlaying) {
		_vm->_mixer->playStream(Audio::Mixer::kSpeechSoundType, &_speechHandle, _speech, -1,
								Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::YES);
		_speechPlaying = true;
	}
}

void ScenePlayer::stopSound() {
	if (!_speech)
		return;
	if (_speechPlaying)
		_vm->_mixer->stopHandle(_speechHandle);	// the mixer disposes of the stream
	else
		delete _speech;
	_speech = nullptr;
	_speechPlaying = false;
}

} // End of namespace Tiger

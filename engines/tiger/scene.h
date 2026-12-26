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

#ifndef TIGER_SCENE_H
#define TIGER_SCENE_H

#include "common/array.h"
#include "common/file.h"
#include "common/path.h"

#include "audio/mixer.h"

namespace Audio {
class QueuingAudioStream;
}

namespace Tiger {

class TigerEngine;
class TigerObject;
class Cel;
class Clut;

/** RTF opcodes (dword with bit 31 set, opcode = low 7 bits) */
enum RtfOpcode {
	kOpPrint       = 0x05,
	kOpLoad        = 0x06,
	kOpCelFree     = 0x0A,
	kOpWait        = 0x0B,
	kOpSetVar      = 0x0C,
	kOpGetVar      = 0x0D,
	kOpDrop        = 0x0E,
	kOpShowCelSave = 0x10,
	kOpHideCel     = 0x11,
	kOpShowCel     = 0x12,
	kOpCelUse      = 0x13,
	kOpCdPlay      = 0x14,
	kOpCdStop      = 0x15,
	kOpSndPlay     = 0x16,
	kOpNop17       = 0x17,
	kOpSndNext     = 0x18,
	kOpShowCelKeep = 0x1F,
	kOpSetClut     = 0x20,
	kOpEnd         = 0x7F
};

/**
 * Plays a scene file (SCENE/xxx.RTF): a small stack machine (rtf_run) whose
 * media objects are read on demand from the same file (op LOAD).
 */
class ScenePlayer {
public:
	explicit ScenePlayer(TigerEngine *vm);
	~ScenePlayer();

	/** Returns false if the file could not be played. */
	bool play(const Common::Path &filename);

private:
	/** Hides the pointer for the rest of the scene */
	void hidePointer();
	bool _pointerHidden;
	bool _pointerWasVisible;

	static const int kStackSize = 64;
	static const int kNumVars = 256;
	static const int kNumSlots = 100;

	void reset();
	bool execute(uint32 op);

	uint32 pop();
	void push(uint32 value);

	uint32 addObject(TigerObject *obj);
	TigerObject *getObject(uint32 handle) const;
	TigerObject *loadNextObject();

	void opWait(uint32 target);
	void queueSound(TigerObject *obj);
	void startSound();
	void stopSound();
	void flushPendingClut();
	Cel *getSlot(uint32 slot) const;
	Cel *loadCelShownTooEarly(uint32 slot);

	TigerEngine *_vm;
	Common::File _file;
	Common::Array<uint32> _code;
	uint _pc;

	uint32 _stack[kStackSize];
	int _sp;
	uint32 _vars[kNumVars];
	Cel *_slots[kNumSlots];
	Common::Array<TigerObject *> _objects;	///< everything loaded by this scene; handle = index + 1

	const Clut *_pendingClut;
	TigerObject *_preloadedSound;
	TigerObject *_preloadedCel;

	bool _clockStarted;
	bool _soundStarted;
	uint32 _startTime;

	Audio::QueuingAudioStream *_speech;
	bool _speechPlaying;
	Audio::SoundHandle _speechHandle;
};

} // End of namespace Tiger

#endif // TIGER_SCENE_H

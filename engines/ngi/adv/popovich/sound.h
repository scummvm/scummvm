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

#ifndef NGI_POPOVICH_SOUND_H
#define NGI_POPOVICH_SOUND_H

#include "common/array.h"
#include "common/str.h"

#include "audio/mixer.h"

namespace NGI {

class GameVar;
class NGIArchive;

namespace Popovich {

enum {
	// the duplicates of a sound: 7 until 200502, 30 from 200601 (Sound_ctorDefault 41EB00)
	kSlotCountMax = 30,
	kSlotCount = 7,
	kPlayLooping = 1,
	// the flags of IDirectSoundBuffer::Play that exist; any other bit fails the call
	kPlayKnownFlags = 0xEF,
	// Sound +212 dwFlags: the sound is positional by the ani that plays it
	kFlagByAni = 1
};

class PSound;

// a buffer with the 5 dwords of the original (buffer, ani, copy, position, loop)
struct SoundSlot {
	bool _buffer = false;
	Audio::SoundHandle _handle;
	int _aniId = 0;
	int _aniCopyId = 0;
	/** +12: the position saved by SoundSlot_pause, 0 when none */
	int _savedPos = 0;
	/** +16 */
	int _loop = 0;
	/** DirectSound volume and pan of the buffer (SetVolume, SetPan) */
	int _volume = 0;
	int _pan = 0;
	bool _paused = false;
	/** lostpilots: the buffer plays logically but holds no mixer channel (silent) */
	bool _culled = false;
	/** the sound of the buffer, set by the start */
	PSound *_owner = nullptr;
	/** start time (game ms, shifted by pauses), the play flags and the pause time of the last start */
	uint32 _startTime = 0;
	uint32 _pausedAt = 0;
	int _playFlags = 0;
};

class PSound {
public:
	/** +40 title, +44 id, +212 dwFlags */
	Common::String _title;
	int _id = 0;
	int _flags = 0;
	/** +4: the file of the wave (not in a library), +52: the wave from the library, +28 its size */
	Common::String _path;
	byte *_data = nullptr;
	uint _dataSize = 0;
	/** the length of the wave in ms (lostpilots culling) */
	uint32 _lengthMs = 0;
	/** +48 and +52..+64: the main buffer; +68: seven duplicates */
	SoundSlot _main;
	SoundSlot _dups[kSlotCountMax];

	PSound() {}
	// Sound_ctorFromVar (428740)
	PSound(int sceneId, GameVar *var, NGIArchive *lib);
	// Sound_dtor_ (4288C0)
	~PSound();

	// Sound_updateVolume (428920), vtable slot 5
	void updateVolume();
	// Sound_free (428DC0), vtable slot 6
	void free();
	// Sound_play (4289C0), slot 7; 200601 (41EE20): volume and pan of the buffer, -1 follows the ani
	// returns the buffer that plays (the scene queues of 200601 keep it), null when there is none
	SoundSlot *play(int flags, int aniId, int aniCopyId, int volume = -1, int pan = -1);
	// Sound_stop (428BB0)
	void stop();
	// Sound_updatePanAll (428C30)
	void updatePanAll();
	// Sound_setPanAndVolumeByStaticAni (428C70)
	void setPanAndVolumeByStaticAni(SoundSlot &slot);
	// Sound_getStatus (428E10)
	int getStatus();
	// Sound_pause (429510), Sound_resume (429540)
	void pause();
	void resume();

	// the state and the IDirectSoundBuffer calls of a buffer (the debug tools ask isPlaying)
	static bool isPlaying(const SoundSlot &slot);
	static void setVolume(SoundSlot &slot, int volume);
	static void setPan(SoundSlot &slot, int pan);
	static void stopSlot(SoundSlot &slot);

private:
	// the duplicates in use: 30 from 200601
	int slotCount() const;
	bool createBuffer();
	void startSlot(SoundSlot &slot, int flags);
	// the start of Sound_play for one buffer
	void playSlot(SoundSlot &slot, int flags, int aniId, int aniCopyId, int volume, int pan);
	static void applyMixer(SoundSlot &slot);
	// lostpilots: silent buffers hold no mixer channel
	bool cullsSilent() const;
	void playStream(SoundSlot &slot, uint32 offsetMs);
	static void updateCulling(SoundSlot &slot);
	static bool slotPause(SoundSlot &slot);
	static bool slotResume(SoundSlot &slot);
};

class PSoundList {
public:
	/** +4 data and +8 count */
	Common::Array<PSound *> _sounds;
	/** +20: the library of the scene */
	NGIArchive *_lib = nullptr;

	// SoundList_ctor (428E30)
	PSoundList();
	// SoundList_deletingDtor (428EB0) with the dtor 428ED0
	~PSoundList();

	// SoundList_loadFromVar (429050)
	bool loadFromVar(int sceneId, GameVar *var);
	// SoundList_free (428F90)
	void free();
	// SoundList_freeAll (200605 41F4F0): Sound_free of every sound, the sounds stay
	void freeBuffers();
};

/** The sound lists of the scenes that exist now, null before the first (for the debug tools) */
const Common::Array<PSoundList *> *soundLists();

} // End of namespace Popovich

} // End of namespace NGI

#endif

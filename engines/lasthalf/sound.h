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

#ifndef LASTHALF_SOUND_H
#define LASTHALF_SOUND_H

#include "common/scummsys.h"

#ifdef USE_VORBIS
#include "audio/mixer.h"
#endif

namespace Lasthalf {

// Sound System
// All sound is optional in lasthalf, if files are not found or ScummVM was built
// without sound or vorbis support, playback will silently fail (literally).
// Sound in lasthalf1 is provided through an optional file (lh1sounds.ogg)
// which contains recordings of the original PC speaker and Covox Speech Thing
// lines.
class Sound {
public:
	// Voice lines, originally available through the Covox Speech Thing.
	// Recorded from the original game and provided via an optional data
	// file, lh1sounds.ogg. The file contains the samples concatenated one
	// after another; the part boundaries live in sound.cpp.
	enum VoiceLine {
		kVoiceWelcome = 0,  // Title screen (Laugh, Welcome, title melody)
		kVoiceGoodEvening,  // Room 1 (opening the front door)
		kVoiceOnlyFools,    // Room 32 (opening the secret bookcase door)
		kVoiceNoEscape,     // Room 28 (attic) death sound, instead of the melody
		kVoiceScream,       // Scream played after 40 turns
		kVoiceDeath         // Death melody with the play-again question
	};

	~Sound();

	// Looks for lh1sounds.ogg in the game directory and keeps the
	// whole file in memory. Called once at engine start; absent file
	// means silent by design.
	void init();

	// Plays one voice line from the in-memory copy of lh1sounds.ogg.
	// Silent when the file was not found. The most recently started
	// line can be interrupted with stop().
	void playLH1Sound(VoiceLine line);

	// Interrupts the voice line currently playing (if any).
	void stop();

private:
#ifdef USE_VORBIS
	byte *_soundData = nullptr;       // in-memory copy of lh1sounds.ogg
	uint32 _soundSize = 0;
	Audio::SoundHandle _currentHandle;
	bool _handleActive = false;
#endif
};

} // End of namespace Lasthalf

#endif // LASTHALF_SOUND_H

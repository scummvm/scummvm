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

namespace Lasthalf {

// Static class for the optional voice lines. All audio is optional:
// built without Vorbis support (USE_VORBIS undefined) every method is
// a silent no-op, exactly like a missing lh1sounds.ogg. This header
// deliberately includes no audio headers so the engine compiles with
// all optional audio functionality disabled.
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

	// Looks for lh1sounds.ogg in the game directory and keeps the
	// whole file in memory. Called once at engine start; absent file
	// means silent by design.
	static void init();

	// Plays one voice line from the in-memory copy of lh1sounds.ogg.
	// Silent when the file was not found. The most recently started
	// line can be interrupted with stop().
	static void playLH1Sound(VoiceLine line);

	// Interrupts the voice line currently playing (if any).
	static void stop();
};

} // End of namespace Lasthalf

#endif // LASTHALF_SOUND_H

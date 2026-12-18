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

#ifndef NGI_NEWROBINSON_SOUND_H
#define NGI_NEWROBINSON_SOUND_H

#include "audio/mixer.h"
#include "common/array.h"
#include "common/ptr.h"

namespace NGI {

namespace Newrobinson {

/** A sound of the game: one wave and a row of buffers that play it (sound_create 422BA0) */
class Sound {
public:
	enum {
		kLoop = 1
	};

	/** The wave file as the archive has it; copies is the count of buffers, the music has one */
	Sound(const Common::Array<byte> &wave, int copies, Audio::Mixer::SoundType type);
	~Sound();

	/** sound_setParams (4224A0): pan and volume in 1/100 dB, frequency 0 is the one of the file */
	void setParams(int pan, int volume, int frequency);
	/** sound_play (4223E0): flags 1 loops, a looped sound needs a single buffer */
	bool play(int flags);
	/** sound_stop (422520): every buffer */
	void stop();
	/** sound_isPlaying (422430) */
	bool isPlaying() const;

	/** The volume of the hundredths of a decibel of a slider (0 .. 5000): -4600 and lower is mute */
	static int volumeOf(int option);

private:
	struct Buffer {
		Audio::SoundHandle _handle;
		int _pan = 0;
		int _volume = 0;
		int _frequency = 0;
	};

	Common::Array<byte> _wave;
	Audio::Mixer::SoundType _type;
	Common::Array<Buffer> _buffers;
	uint _current = 0;
};

typedef Common::SharedPtr<Sound> SoundPtr;

} // End of namespace Newrobinson

} // End of namespace NGI

#endif

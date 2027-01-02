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

#ifndef CASTLX_SOUND_H
#define CASTLX_SOUND_H

#include "common/mutex.h"
#include "common/scummsys.h"

namespace OPL {
class OPL;
}

namespace Castlx {

/**
 * AdLib music and sound effects player, ported from the original driver.
 *
 * The original driver also handles the PC speaker and an MPU-401: only the AdLib
 * path is implemented. A song file (SONG0.OUT, SONG1.OUT) starts with a table of
 * song offsets, each song with this header:
 * - +00 speed (timer ticks per row), +02 channel count (9 melodic, 11 rhythm mode)
 * - +04 MIDI program table, +06 effect table, +08 pitch envelope table (13 bytes each)
 * - +0A instrument table (12 bytes each), +0C one order list per channel, +22 pattern table
 * Patterns are byte streams: a note (0-7F, 0 = rest), 80-9F duration, A0-BF instrument,
 * C0-DF volume, E0 transpose, E1 pitch envelope, E2 effect speed, E3 instrument, FF end.
 * Sound effects are short patterns played on 4 extra channels that take over channels 0-3.
 */
class Sound {
public:
	Sound();
	~Sound();

	/** Driver function 0: detect the device and reset the chip. Returns the device (1 = AdLib) */
	byte init();
	/** Driver function 1: prepare a song of a song file; channels stay stopped */
	void loadSong(const byte *data, uint32 size, int index);
	/** Driver function 2: silence every channel */
	void silenceAll();
	/** Driver function 3: per-channel control (start, stop, fade, loop...) or global settings */
	uint16 control(int16 value, uint16 flags, uint16 mask);
	/** Driver function 4: play a sound effect of the current song file */
	void playEffect(int id, uint16 flags, uint16 mask);
	/** Driver function 5: mute or unmute the carriers */
	void toggleMute();

	/** The timer interrupt only runs the driver while music is active */
	void setActive(bool active);
	/** ScummVM's Music and SFX volumes (0-255), applied to the music and the effect channels */
	void setVolumes(int musicVolume, int sfxVolume);

private:
	enum {
		kMusicChannels = 11,
		kEffectChannels = 4,
		kStopped = 0x40,
		kRestart = 0x01,
		kEffectActive = 0x02,
		kLoop = 0x20
	};

	struct Envelope {
		int16 base;        // +00, moved by the loop delta
		int16 offset;      // +02, sum of the step deltas
		int32 dataPos;     // +04, envelope steps in the song (3 bytes each: count, delta, speed)
		int8 loopDelta;    // +08
		byte step;         // +0A, offset of the current step (0, 3, 6, 9)
		byte flags;        // +0B, 1 = apply the delta, 4 = finished, 80 = loop
		byte counter;      // +0C
		byte repeat;       // +0D
	};

	struct Channel {
		int32 orderStart;       // +00
		bool orderInDriver;     // +02, effect channels read their order list from effectOrder
		Channel *parent;        // +04, hardware channel owner (itself for music channels)
		int32 patternPos;       // +06
		int32 orderPos;         // +08
		Channel *effect;        // +0E
		uint16 freq;            // +10, block and F-number
		uint16 freqBase;        // +12
		uint16 position;        // +14, position in the order list
		uint16 flags;           // +16
		byte instrument;        // +18
		uint16 duration;        // +1A, rows left
		uint16 durationReload;  // +1C
		byte transpose;         // +1E
		byte volume;            // +1F, current attenuation (0 = loud, 3F = silent)
		byte fadeCounter;       // +20
		byte effectOrder[2];    // +21, order list of an effect: pattern, FF
		byte targetVolume;      // +23
		byte carrierOnly;       // +24, 0 when both operators produce sound
		byte volumeOffset;      // +25
		Envelope env;           // +26
	};

	void onTimer();
	byte scaleVolume(byte volume, bool effect) const;
	static byte volumeToAttenuation(int volume);
	void tick();
	void tickChannel(Channel *ch, int hwChannel, bool effect);
	void loadInstrument(Channel *ch, int hwChannel, byte instrument);
	uint16 envelopeStep(Envelope *env, uint16 freq);
	void silenceChannel(int hwChannel);
	void keyOff(int hwChannel);
	void resetRegisters();
	void flushRegisters();
	void writeRegister(int reg, byte value);
	byte readSong(int32 pos) const;
	uint16 readSongWord(int32 pos) const;
	byte orderByte(const Channel *ch, int32 pos) const;
	const byte *channelOperators() const;

	OPL::OPL *_opl;
	Common::Mutex _mutex;
	bool _active;

	byte _shadow[256];      // Register image built by the player
	byte _written[256];     // Last image sent to the chip

	const byte *_song;
	uint32 _songSize;
	int32 _songBase;        // Offset of the song header in the file

	// Driver globals
	uint16 _outVolume;      // +00
	uint16 _outFreq;        // +02
	int32 _envelopeTable;   // +04
	int32 _patternTable;    // +08
	byte _enabled;          // +0E, also guards against reentrance
	byte _speedCounter;     // +0F
	byte _speed;            // +10
	byte _masterVolume;     // +11
	byte _fadeSpeed;        // +12
	int32 _instrumentTable; // +13
	int32 _effectTable;     // +19
	byte _effectSpeedCounter; // +1B
	byte _effectSpeed;      // +1C
	byte _channelCount;
	bool _muted;
	byte _musicAttenuation; // ScummVM Music and SFX volumes as extra attenuation steps, not in the original driver
	byte _sfxAttenuation;
	bool _retrigger;                // An instrument byte was read this tick: the note is keyed off on the chip, then on again by the flush

	Channel _channels[kMusicChannels + kEffectChannels];
};

} // End of namespace Castlx

#endif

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

#ifndef HOLLYWOOD_RUNAWAY_AUDIO_H
#define HOLLYWOOD_RUNAWAY_AUDIO_H

#include "common/array.h"
#include "common/file.h"
#include "common/ustr.h"
#include "hollywood/sound.h"

namespace Audio {
class SeekableAudioStream;
}

namespace Common {
class RandomSource;
}

namespace Hollywood {

Audio::SeekableAudioStream *makeRunawayAudioStream(Common::SeekableReadStream *stream, bool compressed);
Common::U32String decodeRunawayText(byte *record, uint size, byte key, Common::CodePage codePage = Common::kWindows1252);

// Runaway 2 and 3 share the indexed sound banks and dialogue files.
class RunawaySoundBank {
public:
	RunawaySoundBank(Audio::Mixer *mixer, Common::RandomSource &random, Common::CodePage codePage = Common::kWindows1252) :
		_random(random), _mixer(mixer), _codePage(codePage) {}
	virtual ~RunawaySoundBank() = default;

	bool load(uint lipRecordSize);
	int findLine(uint32 id) const;
	uint32 lineId(uint index) const { return index < _ids.size() ? _ids[index] : 0; }
	virtual bool readLine(uint index, Common::U32String &subtitle);
	bool playLine(uint index, Common::U32String &subtitle);
	void loadBackgroundLipSync(uint index) { loadLipSync(index, _backgroundMouth); }
	byte mouth(uint32 elapsed, bool background = false, byte maxFrame = 8) const;
	byte faceFrame(uint32 elapsed, bool eyes) const;
	uint32 lineDuration() const { return _lineDuration; }
	bool speaking() const { return _speech.channel.isPlaying(); }
	void setSpeechVolume(byte volume) { _speech.channel.setVolume(volume); }
	void stopSpeech() { _speech.channel.stop(); }

	void playInventorySound(uint index) { playMenuSample(index, Audio::Mixer::kSFXSoundType, _interface, 160); }
	uint32 playMenuSample(uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop = false);
	uint32 play(const char *archive, uint index, Audio::Mixer::SoundType type, SoundChannel &channel, byte volume, bool loop = false, uint startMs = 0,
		const Common::Point *position = nullptr);

protected:
	struct Effect {
		SoundChannel channel;
		int x = 0, y = 0, z = 0;
		byte volume = 0;
		uint sample = 0;
		Common::Point project(Common::Point listener, byte &level) const;
		void update(Common::Point listener);
	};

	virtual uint32 playSpeech(uint index);
	Common::RandomSource &_random;
	Effect _speech;
	SoundChannel _interface;

private:
	void loadLipSync(uint index, Common::Array<byte> &mouth, Common::Array<byte> *eyes = nullptr);

	Audio::Mixer *_mixer;
	const Common::CodePage _codePage;
	uint32 _lineDuration = 0;
	Common::File _text, _lipSync;
	uint _lipRecordSize = 0;
	Common::Array<uint32> _ids;
	Common::Array<byte> _mouth, _eyes, _backgroundMouth;
};

} // End of namespace Hollywood

#endif

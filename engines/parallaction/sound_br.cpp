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

#include "common/stream.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "audio/mixer.h"
#include "audio/midiparser.h"
#include "audio/midiplayer.h"
#include "audio/mods/paula.h"
#include "audio/mods/protracker.h"
#include "audio/decoders/raw.h"

#include "parallaction/disk.h"
#include "parallaction/parallaction.h"
#include "parallaction/sound.h"


namespace Parallaction {


/*
 * List of calls to the original music driver.
 *
 *
 * 1 set music buffer segment
 * 2 set music buffer offset
 * 3 set music buffer size
 * 4 play/resume
 * 5 stop
 * 6 pause
 * 7 set channel volume
 * 8 set fade in flag
 * 9 set fade out flag
 * 10 set global volume
 * 11 shutdown
 * 12 get status (stopped, playing, paused)
 * 13 set fade volume change rate
 * 14 get global volume
 * 15 get fade in flag
 * 16 get fade out flag
 * 17 set tempo
 * 18 get tempo
 * 19 get fade volume change rate
 * 20 get looping flag
 * 21 set looping flag
 * 22 get version??
 * 23 get version??
 * 24 get busy flag (dsp has pending data)
 */

// ADLIBMSC.EXE replaces a bad PPQN (POTIOMKY.MSC) with the default
static const uint16 kMaxPpqn = 255;
static const uint16 kDefaultPpqn = 192;

// ADLIBMSC.EXE fades out over eight beats
static const uint32 kFadeOutBeats = 8;

// full volume for ADLIBMSC.EXE
static const int kMaxVolumeDos = 127;

// full volume for destracker.library
static const int kMaxVolumeAmiga = 64;
// the original plays every sound at full volume (0x847e): this is the level
// at which Audio::Paula, used for the music, plays a voice at full volume
static const int kSfxVolumeAmiga = 96;

class MidiParser_MSC : public MidiParser {
protected:
	void parseNextEvent(EventInfo &info) override;
	bool loadMusic(const byte *data, uint32 size) override;

	uint8  read1(const byte *&data) {
		return *data++;
	}

	void parseMetaEvent(EventInfo &info);
	void parseMidiEvent(EventInfo &info);

	bool byte_11C5A;
	uint8 _beats;
	uint8 _lastEvent;
	const byte *_trackEnd;

public:
	MidiParser_MSC() : byte_11C5A(false), _beats(0), _lastEvent(0), _trackEnd(nullptr) {
	}
};

void MidiParser_MSC::parseMetaEvent(EventInfo &info) {
	const byte *playPos = _position._subtracks[0]._playPos;

	uint8 type = read1(playPos);
	uint8 len = read1(playPos);
	info.ext.type = type;
	info.length = len;
	info.ext.data = nullptr;

	if (type == 0x51) {
		info.ext.data = playPos;
	} else {
		warning("unknown meta event 0x%02X", type);
		info.ext.type = 0;
	}

	playPos += len;

	_position._subtracks[0]._playPos = playPos;
}

void MidiParser_MSC::parseMidiEvent(EventInfo &info) {
	const byte *playPos = _position._subtracks[0]._playPos;
	uint8 type = info.command();

	switch (type) {
	case 0x8:
	case 0x9:
	case 0xA:
	case 0xB:
	case 0xE:
		info.basic.param1 = read1(playPos);
		info.basic.param2 = read1(playPos);
		break;

	case 0xC:
	case 0xD:
		info.basic.param1 = read1(playPos);
		info.basic.param2 = 0;
		break;

	default:
		warning("Unexpected midi event 0x%02X in midi data", info.event);
	}

	//if ((type == 0xB) && (info.basic.param1 == 64)) info.basic.param2 = 127;
	_position._subtracks[0]._playPos = playPos;
}

void MidiParser_MSC::parseNextEvent(EventInfo &info) {
	const byte *playPos = _position._subtracks[0]._playPos;

	info.start = playPos;

	if (playPos >= _trackEnd) {
		// fake an end-of-track meta event
		info.delta = 0;
		info.event = 0xFF;
		info.ext.type = 0x2F;
		info.length = 0;
		return;
	}

	info.length = 0;
	info.delta = readVLQ(playPos);
	info.event = read1(playPos);

	if (info.event == 0xFF) {
		_position._subtracks[0]._playPos = playPos;
		parseMetaEvent(info);
		return;
	}

	if (info.event < 0x80) {
		playPos--;
		info.event = _lastEvent;
	}

	_position._subtracks[0]._playPos = playPos;
	parseMidiEvent(info);
	_lastEvent = info.event;
}

bool MidiParser_MSC::loadMusic(const byte *data, uint32 size) {
	unloadMusic();

	const byte *pos = data;

	if (memcmp("MSCt", pos, 4)) {
		warning("Expected header not found in music file");
		return false;
	}
	pos += 4;

	_beats = read1(pos);
	_ppqn = read2low(pos);
	if (_ppqn > kMaxPpqn)
		_ppqn = kDefaultPpqn;

	if (byte_11C5A) {
		// do something with byte_11C4D
	}

	_lastEvent = 0;
	_trackEnd = data + size;

	_numTracks = 1;
	_numSubtracks[0] = 1;
	_tracks[0][0] = pos;

	setTempo(500000);
	setTrack(0);
	return true;
}


MidiParser *createParser_MSC() {
	return new MidiParser_MSC;
}


class MidiPlayer_MSC : public Audio::MidiPlayer {
public:

	MidiPlayer_MSC();

	void play(Common::SeekableReadStream *stream);
	void setLooping(bool looping);
	void stop() override;
	void fadeOut();
	void setFadeOut(bool enable);
	bool isFadingOut() const { return _fadeOutLength != 0; }
	virtual void pause(bool p);
	void pause() override { assert(0); } // overridden
	void setVolume(int volume) override;
	void setGameVolume(int volume);
	void onTimer() override;

protected:
	void sendToChannel(byte channel, uint32 b) override;

private:
	void updateMasterVolume();
	void setVolumeInternal(int volume);
	void updateFadeOut();
	bool _paused;
	bool _fadeOut;
	uint32 _fadeOutLength;
	uint32 _fadeOutTicks;
	uint32 _fadeOutLastTick;
	int _gameVolume;	// set by the scripts
	int _optionsVolume;	// set by the user
};



MidiPlayer_MSC::MidiPlayer_MSC()
	: _paused(false), _fadeOut(true), _fadeOutLength(0), _fadeOutTicks(0), _fadeOutLastTick(0),
	_gameVolume(255), _optionsVolume(255) {

	MidiDriver::DeviceHandle dev = MidiDriver::detectDevice(MDT_MIDI | MDT_ADLIB | MDT_PREFER_GM);
	const MusicType musicType = MidiDriver::getMusicType(dev);
	if (musicType == MT_ADLIB) {
		_driver = createAdLibDriver();
	} else {
		_driver = MidiDriver::createMidi(dev);
	}
	assert(_driver);

	int ret = _driver->open();
	if (ret == 0) {
		_driver->setTimerCallback(this, &timerCallback);
	}
}

void MidiPlayer_MSC::play(Common::SeekableReadStream *stream) {
	Common::StackLock lock(_mutex);

	stop();
	if (!stream)
		return;

	// each piece starts at full channel volume (ADLIBMSC.EXE at 0x129e)
	memset(_channelsVolume, 127, sizeof(_channelsVolume));
	setVolumeInternal(_paused ? 0 : _masterVolume);

	int size = stream->size();
	_midiData = (uint8 *)malloc(size);
	if (_midiData) {
		stream->read(_midiData, size);
		delete stream;

		_parser = createParser_MSC();
		_parser->loadMusic(_midiData, size);
		_parser->setTrack(0);
		_parser->setMidiDriver(this);
		_parser->setTimerRate(_driver->getBaseTempo());
		// as in the Amiga version, each piece starts looping
		_isLooping = true;
		_isPlaying = true;
	}
}

void MidiPlayer_MSC::setLooping(bool looping) {
	Common::StackLock lock(_mutex);

	// a piece playing without loop stops at its end
	_isLooping = looping;
}

void MidiPlayer_MSC::stop() {
	Common::StackLock lock(_mutex);

	Audio::MidiPlayer::stop();
	if (_fadeOutLength) {
		_fadeOutLength = 0;
		setVolumeInternal(_masterVolume);
	}
}

void MidiPlayer_MSC::fadeOut() {
	Common::StackLock lock(_mutex);

	// a second STOP during the fade out stops at once
	uint32 fadeOutLength = 0;
	if (_fadeOut && !_fadeOutLength && _parser)
		fadeOutLength = _parser->getPPQN() * kFadeOutBeats;
	if (!fadeOutLength) {
		stop();
		return;
	}

	_fadeOutLength = fadeOutLength;
	_fadeOutTicks = 0;
	_fadeOutLastTick = _parser->getTick();
}

void MidiPlayer_MSC::setFadeOut(bool enable) {
	_fadeOut = enable;
}

void MidiPlayer_MSC::updateFadeOut() {
	uint32 tick = _parser->getTick();
	// the tick goes back to 0 when the piece loops
	_fadeOutTicks += (tick >= _fadeOutLastTick) ? tick - _fadeOutLastTick : tick;
	_fadeOutLastTick = tick;

	if (_fadeOutTicks < _fadeOutLength) {
		setVolumeInternal(_masterVolume * (_fadeOutLength - _fadeOutTicks) / _fadeOutLength);
		return;
	}

	// as the driver, the end of the fade out enables it again
	stop();
	_fadeOut = true;
}

void MidiPlayer_MSC::pause(bool p) {
	_paused = p;
	setVolumeInternal(_paused ? 0 : _masterVolume);
}

void MidiPlayer_MSC::onTimer() {
	Common::StackLock lock(_mutex);

	if (!_paused && _isPlaying && _parser) {
		_parser->onTimer();
		if (_fadeOutLength && _parser)
			updateFadeOut();
	}
}

void MidiPlayer_MSC::setVolume(int volume) {
	_optionsVolume = CLIP(volume, 0, 255);
	updateMasterVolume();
}

void MidiPlayer_MSC::setGameVolume(int volume) {
	_gameVolume = CLIP(volume, 0, 255);
	updateMasterVolume();
}

void MidiPlayer_MSC::updateMasterVolume() {
	Common::StackLock lock(_mutex);

	_masterVolume = _gameVolume * _optionsVolume / 255;
	setVolumeInternal(_paused ? 0 : _masterVolume);
}

void MidiPlayer_MSC::setVolumeInternal(int volume) {
	Common::StackLock lock(_mutex);
	for (int i = 0; i < kNumChannels; ++i) {
		if (_channelsTable[i]) {
			_channelsTable[i]->volume(_channelsVolume[i] * volume / 255);
		}
	}
}

void MidiPlayer_MSC::sendToChannel(byte channel, uint32 b) {
	// the volume can be set before the first note of a piece
	if (!_channelsTable[channel]) {
		const uint32 volume = _channelsVolume[channel] * _masterVolume / 255;
		Audio::MidiPlayer::sendToChannel(channel, 0x07B0 | (volume << 16));
	}
	Audio::MidiPlayer::sendToChannel(channel, b);
}

DosSoundMan_br::DosSoundMan_br(Parallaction_br *vm) : SoundMan_br(vm) {
	_midiPlayer = new MidiPlayer_MSC();
	assert(_midiPlayer);
	_midiPlayer->syncVolume();
}

DosSoundMan_br::~DosSoundMan_br() {
	delete _midiPlayer;
}

// Sound Blaster time constants: rate = 1000000 / (256 - constant)
static const int kSoundBlasterClock = 1000000;
static const int kSoundBlasterTimeConstants = 256;

int DosSoundMan_br::getSfxRate() const {
	// SBEFF.EXE turns the FREQ of the HEAR zone into a time constant
	// and keeps only its low byte (0x256-0x275)
	uint8 timeConstant = kSoundBlasterTimeConstants - kSoundBlasterClock / _sfxRate;
	return kSoundBlasterClock / (kSoundBlasterTimeConstants - timeConstant);
}

Audio::AudioStream *DosSoundMan_br::loadChannelData(const char *filename, Channel *ch, bool looping) {
	Common::SeekableReadStream *stream = _vm->_disk->loadSound(filename);

	uint32 dataSize = stream->size();
	byte *data = (byte *)malloc(dataSize);
	if (stream->read(data, dataSize) != dataSize)
		error("DosSoundMan_br::loadChannelData: Read failed");

	delete stream;

	int rate = 11025;
	if (_sfxRate > 0)
		rate = getSfxRate();

	ch->stream = Audio::makeLoopingAudioStream(
			Audio::makeRawStream(data, dataSize, rate, Audio::FLAG_UNSIGNED),
			looping ? 0 : 1);
	return ch->stream;
}

void DosSoundMan_br::playMusic() {
	if (_musicFile.empty()) {
		return;
	}

	if (!_musicEnabled) {
		return;
	}

	Common::SeekableReadStream *s = _vm->_disk->loadMusic(_musicFile.c_str());
	assert(s);
	// as midicommand_ in the original, each piece starts at full volume
	setMusicVolume(kMaxVolumeDos);
	_midiPlayer->play(s);
}

void DosSoundMan_br::stopMusic() {
	_midiPlayer->stop();
}

void DosSoundMan_br::fadeOutMusic() {
	_midiPlayer->fadeOut();
}

void DosSoundMan_br::setMusicFadeOut(bool fadeOut) {
	_midiPlayer->setFadeOut(fadeOut);
}

void DosSoundMan_br::setMusicVolume(int volume) {
	// midicommand_ sends nothing while the music is disabled
	if (_musicEnabled)
		_midiPlayer->setGameVolume(volume * 255 / kMaxVolumeDos);
}

void DosSoundMan_br::syncVolume() {
	_midiPlayer->syncVolume();
}

bool DosSoundMan_br::isMusicPlaying() const {
	// as midicommand_ in the original, a piece fading out is stopped
	return _midiPlayer->isPlaying() && !_midiPlayer->isFadingOut();
}

void DosSoundMan_br::setMusicLooping(bool looping) {
	_midiPlayer->setLooping(looping);
}

void DosSoundMan_br::pause(bool p) {
	_midiPlayer->pause(p);
}

AmigaSoundMan_br::AmigaSoundMan_br(Parallaction_br *vm) : SoundMan_br(vm)  {
	_musicStream = nullptr;
	_musicVolume = Audio::Mixer::kMaxChannelVolume;
}

AmigaSoundMan_br::~AmigaSoundMan_br() {
	stopMusic();
}

// the demo loads its sounds at this rate (0x77de)
static const int kAmigaDemoSfxRate = 4000;

int AmigaSoundMan_br::getSfxRate() const {
	// the demo turns the FREQ of the HEAR zone into a Paula period,
	// truncated (0x774a)
	int period = Audio::Paula::kPalPaulaClock / _sfxRate;
	return Audio::Paula::kPalPaulaClock / period;
}

Audio::AudioStream *AmigaSoundMan_br::loadChannelData(const char *filename, Channel *ch, bool looping) {
	Common::SeekableReadStream *stream = _vm->_disk->loadSound(filename);
	Audio::AudioStream *input = nullptr;

	if (_vm->getFeatures() & GF_DEMO) {
		uint32 dataSize = stream->size();
		int8 *data = (int8 *)malloc(dataSize);
		if (stream->read(data, dataSize) != dataSize)
			error("DosSoundMan_br::loadChannelData: Read failed");

		// the original has no guard and divides by zero on FREQ 0;
		// a FREQ out of range keeps the default rate here
		int rate = kAmigaDemoSfxRate;
		if (_sfxRate > 0 && _sfxRate <= Audio::Paula::kPalPaulaClock)
			rate = getSfxRate();
		input = Audio::makeRawStream((byte *)data, dataSize, rate, 0);
	} else {
		// the game ignores FREQ (0x84e6) and plays at the rate in VHDR
		input = Audio::make8SVXStream(*stream, looping);
	}

	delete stream;

	ch->stream = input;
	return input;
}

int AmigaSoundMan_br::getSfxVolume(int /*volume*/) const {
	return kSfxVolumeAmiga;
}

void AmigaSoundMan_br::playMusic() {
	stopMusic();

	if (!_musicEnabled) {
		return;
	}

	debugC(1, kDebugAudio, "AmigaSoundMan_ns::playMusic()");

	Common::SeekableReadStream *stream = _vm->_disk->loadMusic(_musicFile.c_str());
	// NOTE: Music files don't always exist
	if (!stream)
		return;

	_musicStream = Audio::makeProtrackerStream(stream);
	delete stream;

	debugC(3, kDebugAudio, "AmigaSoundMan_ns::playMusic(): created new music stream");

	_mixer->playStream(Audio::Mixer::kMusicSoundType, &_musicHandle, _musicStream, -1, _musicVolume, 0, DisposeAfterUse::NO, false);
}

void AmigaSoundMan_br::stopMusic() {
	debugC(1, kDebugAudio, "AmigaSoundMan_ns::stopMusic()");

	if (_mixer->isSoundHandleActive(_musicHandle)) {
		_mixer->stopHandle(_musicHandle);
		delete _musicStream;
		_musicStream = nullptr;
	}
}

bool AmigaSoundMan_br::isMusicPlaying() const {
	return _mixer->isSoundHandleActive(_musicHandle);
}

void AmigaSoundMan_br::pause(bool p) {
	_mixer->pauseHandle(_musicHandle, p);
}

void AmigaSoundMan_br::setMusicLooping(bool /*looping*/) {
	// the Protracker module always loops, so LOOP 0 does nothing
}

void AmigaSoundMan_br::setMusicVolume(int volume) {
	// as in the original, ignored without a piece playing, then kept for the next ones
	volume /= 4;	// bigred at 0x8698
	if (!isMusicPlaying() || volume > kMaxVolumeAmiga)
		return;

	_musicVolume = volume * Audio::Mixer::kMaxChannelVolume / kMaxVolumeAmiga;
	_mixer->setChannelVolume(_musicHandle, _musicVolume);
}

SoundMan_br::SoundMan_br(Parallaction_br *vm) : _vm(vm) {
	_mixer = _vm->_mixer;

	_musicEnabled = true;
	_sfxEnabled = true;

	_musicLooping = false;
	_musicRestart = false;

	_sfxLooping = false;
	_sfxVolume = 0;
	_sfxRate = 0;
	_sfxChannel = 0;
}

SoundMan_br::~SoundMan_br() {
	stopAllSfx();
}

void SoundMan_br::stopAllSfx() {
	stopSfx(0);
	stopSfx(1);
	stopSfx(2);
	stopSfx(3);
}

void SoundMan_br::setMusicFile(const char *name) {
	// the same piece keeps playing, as in the original
	if (_musicFile.equalsIgnoreCase(name))
		return;

	stopMusic();
	_musicFile = name;
}

void SoundMan_br::playSfx(const char *filename, uint channel, bool looping, int volume) {
	// the original has a single voice: the channel only names the sample
	// (SBEFF.EXE on DOS, bigred at 0xa19e on Amiga)
	stopSfx(0);

	if (!_sfxEnabled) {
		return;
	}

	volume = getSfxVolume(volume);

	debugC(1, kDebugAudio, "SoundMan_br::playSfx(%s, %u, %i, %i)", filename, channel, looping,
		volume);

	Channel *ch = &_channels[0];
	Audio::AudioStream *input = loadChannelData(filename, ch, looping);
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &ch->handle, input, -1, volume);
}

void SoundMan_br::stopSfx(uint channel) {
	if (channel >= NUM_SFX_CHANNELS) {
		warning("unknown sfx channel");
		return;
	}

	debugC(1, kDebugAudio, "SoundMan_br::stopSfx(%i)", channel);
	_mixer->stopHandle(_channels[channel].handle);
	_channels[channel].stream = nullptr;
}

void SoundMan_br::execute(int command, const char *parm) {
	uint32 n = parm ? strtoul(parm, nullptr, 10) : 0;
	bool b = (n == 1) ? true : false;

	switch (command) {
	case SC_PLAYMUSIC:
		// as midicommand_ in the original: a piece already playing goes on;
		// a piece that ended without loop starts again, as on Amiga (DOS
		// stays silent until a STOP)
		if (!isMusicPlaying())
			playMusic();
		break;
	case SC_STOPMUSIC:
		fadeOutMusic();
		break;
	case SC_SETMUSICFADEOUT:
		setMusicFadeOut(n != 0);
		break;
	case SC_SETMUSICVOLUME:
		setMusicVolume(n);
		break;
	case SC_SETMUSICLOOPING:
		_musicLooping = (n != 0);
		setMusicLooping(_musicLooping);
		break;
	case SC_SETMUSICRESTART:
		// as processcommand_ in the original, PLAY sets it only for a looping piece
		if (!n)
			_musicRestart = false;
		else if (_musicLooping)
			_musicRestart = true;
		break;
	case SC_SETMUSICFILE:
		if (!parm)
			error("no parameter passed to SC_SETMUSICFILE");
		setMusicFile(parm);
		break;

	case SC_PLAYSFX:
		if (!parm)
			error("no parameter passed to SC_PLAYSFX");
		playSfx(parm, _sfxChannel, _sfxLooping, _sfxVolume);
		break;
	case SC_STOPSFX:
		stopSfx(n);
		break;

	case SC_SETSFXCHANNEL:
		_sfxChannel = n;
		break;
	case SC_SETSFXLOOPING:
		_sfxLooping = b;
		break;
	case SC_SETSFXVOLUME:
		_sfxVolume = n;
		break;
	case SC_SETSFXRATE:
		_sfxRate = n;
		break;

	case SC_PAUSE:
		pause(b);
		break;

	default:
		break;
	}
}

void SoundMan_br::enableSfx(bool enable) {
	if (!enable) {
		stopAllSfx();
	}
	_sfxEnabled = enable;
}

void SoundMan_br::enableMusic(bool enable) {
	// playMusic() does nothing while the music is disabled
	_musicEnabled = enable;
	if (!enable) {
		stopMusic();
	} else if (_musicRestart) {
		// restarts on both platforms, as musiconoff_ on DOS (0x130f7);
		// the Amiga original only turns the player back on (0x1844)
		playMusic();
	}
	// as musiconoff_ in the original
	setMusicFadeOut(enable);
}

bool SoundMan_br::isSfxEnabled() const {
	return _sfxEnabled;
}

bool SoundMan_br::isMusicEnabled() const {
	return _musicEnabled;
}

bool SoundMan_br::isSfxPlaying() const {
	// the single voice of playSfx
	return _mixer->isSoundHandleActive(_channels[0].handle);
}

} // namespace Parallaction

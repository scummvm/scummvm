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

// SNDDecoder based on snd2wav by Abraham Macias Paredes
// https://github.com/System25/drxtract/blob/master/snd2wav
// License: GNU GPL v2 (see COPYING file for details)

#include "audio/audiostream.h"
#include "common/file.h"
#include "common/macresman.h"
#include "common/memstream.h"
#include "common/substream.h"

#include "audio/decoders/wave.h"
#include "audio/decoders/raw.h"
#include "audio/softsynth/pcspk.h"
#include "audio/decoders/aiff.h"
#include "audio/decoders/mp3.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sound.h"
#include "director/util.h"
#include "director/window.h"
#include "director/castmember/sound.h"

namespace Director {

int getNumSoundChannels() {
	return g_director->getVersion() >= 1150 ? 16 : 8;
}

DirectorSound::DirectorSound(Window *window) : _window(window) {
	uint numChannels = 2;
	if (g_director->getVersion() >= 300) {
		numChannels = 4;
	}

	for (uint i = 1; i <= numChannels; i++) {
		_channels[i] = new SoundChannel();
	}

	_mixer = g_system->getMixer();

	_speaker = new Audio::PCSpeaker();
	_speaker->init();

	_enable = true;
}

DirectorSound::~DirectorSound() {
	this->stopSound();
	unloadSampleSounds();
	delete _speaker;
	for (auto &it : _channels)
		delete it._value;
}

SoundChannel *DirectorSound::getChannel(int soundChannel) {
	if (!assertChannel(soundChannel))
		return nullptr;
	return _channels[soundChannel];
}

void DirectorSound::playFile(Common::String filename, int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	if (debugChannelSet(-1, kDebugFast))
		return;

	AudioFileDecoder af(filename);
	Common::Array<CuePoint> cuePoints;
	Audio::AudioStream *sound = nullptr;
	if (g_director->getVersion() < 600 || af.readCuePoints(cuePoints))
		sound = af.getAudioStream(false, false, DisposeAfterUse::YES);

	cancelFade(soundChannel);
	stopSound(soundChannel);

	setChannelDefaultVolume(soundChannel);
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_channels[soundChannel]->handle, sound, -1, getChannelVolume(soundChannel));
	_channels[soundChannel]->originalRate = (int)_mixer->getChannelRate(_channels[soundChannel]->handle);
	if (_channels[soundChannel]->pitchShiftPercent != 100) {
		_mixer->setChannelRate(_channels[soundChannel]->handle, _channels[soundChannel]->originalRate*_channels[soundChannel]->pitchShiftPercent/100);
	}

	// Set the last played sound so that cast member 0 in the sound channel doesn't stop this file.
	setLastPlayedSound(soundChannel, SoundID(), false);
	_channels[soundChannel]->fromLastMovie = false;
	if (sound && g_director->getVersion() >= 600)
		setPlayedPart(soundChannel, cuePoints, 0, af.getDuration(), 1);
}

void DirectorSound::playMCI(Audio::AudioStream &stream, uint32 from, uint32 to) {
	Audio::SeekableAudioStream *seekStream = dynamic_cast<Audio::SeekableAudioStream *>(&stream);
	Audio::SubSeekableAudioStream *subSeekStream = new Audio::SubSeekableAudioStream(seekStream, Audio::Timestamp(from, seekStream->getRate()), Audio::Timestamp(to, seekStream->getRate()));

	// TODO: make sound enable settings work on this one
	_mixer->stopHandle(_scriptSound);
	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_scriptSound, subSeekStream);
}

uint8 DirectorSound::getChannelVolume(int soundChannel) {
	if (!assertChannel(soundChannel))
		return 0;

	return _enable ? _channels[soundChannel]->volume : 0;
}

void DirectorSound::setChannelDefaultVolume(int soundChannel) {
	int vol = _volumes.getValOrDefault(soundChannel, 255);

	_channels[soundChannel]->volume = vol;
}

void DirectorSound::setChannelPitchShift(int soundChannel, int pitchShiftPercent) {
	_channels[soundChannel]->pitchShiftPercent = pitchShiftPercent;
	if (isChannelActive(soundChannel)) {
		_mixer->setChannelRate(_channels[soundChannel]->handle, _channels[soundChannel]->originalRate*_channels[soundChannel]->pitchShiftPercent/100);
	}
}


void DirectorSound::playStream(Audio::AudioStream &stream, int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	cancelFade(soundChannel);

	_mixer->stopHandle(_channels[soundChannel]->handle);
	_channels[soundChannel]->status = kSoundIdle;
	_channels[soundChannel]->pauseStatus = kSoundIdle;
	_channels[soundChannel]->part = PlayedPart();
	_channels[soundChannel]->playCount++;

	setChannelDefaultVolume(soundChannel);


	_mixer->playStream(Audio::Mixer::kSFXSoundType, &_channels[soundChannel]->handle, &stream, -1, getChannelVolume(soundChannel));
	_channels[soundChannel]->originalRate = (int)_mixer->getChannelRate(_channels[soundChannel]->handle);
	if (_channels[soundChannel]->pitchShiftPercent != 100) {
		_mixer->setChannelRate(_channels[soundChannel]->handle, _channels[soundChannel]->originalRate*_channels[soundChannel]->pitchShiftPercent/100);
	}
	_channels[soundChannel]->fromLastMovie = false;
}

void DirectorSound::playStream(Audio::SeekableAudioStream &stream, int soundChannel, const Common::Array<CuePoint> &cuePoints, int spriteId) {
	const int duration = stream.getLength().msecs();
	stopSound(soundChannel);
	playStream(stream, soundChannel);
	// Cast member 0 in the sound channel of the score does not stop it
	setLastPlayedSound(soundChannel, SoundID(), false);
	setPlayedPart(soundChannel, cuePoints, 0, duration, 1);
	_channels[soundChannel]->part.spriteId = spriteId;
	_channels[soundChannel]->part.isOfXtra = true;
}

void DirectorSound::pauseStream(int soundChannel, bool isPaused) {
	// The mixer counts how often it is paused
	if (!isChannelActive(soundChannel) || (_channels[soundChannel]->pauseStatus != kSoundIdle) == isPaused)
		return;
	_mixer->pauseHandle(_channels[soundChannel]->handle, isPaused);
	_channels[soundChannel]->pauseStatus = isPaused ? kSoundPaused : kSoundIdle;
}

void DirectorSound::addIdleSound(IdleSound *sound) {
	_idleSounds.push_back(sound);
}

void DirectorSound::removeIdleSound(IdleSound *sound) {
	for (uint i = 0; i < _idleSounds.size(); i++)
		if (_idleSounds[i] == sound)
			_idleSounds.remove_at(i--);
}

void DirectorSound::processIdleSounds() {
	// They leave the list themselves
	for (int i = _idleSounds.size() - 1; i >= 0; i--)
		_idleSounds[i]->idle();
}

int DirectorSound::getFreeChannel() {
	int soundChannel = getNumSoundChannels();
	while (soundChannel > 0 && isChannelActive(soundChannel))
		soundChannel--;
	return soundChannel;
}

// The channels are shared by all windows, a sound belongs to the movie which has started it
Movie *DirectorSound::getMovie(int soundChannel) {
	Window *window = _channels[soundChannel]->window;
	if (!window || !g_director->isWindowRegistered(window) || !window->getCurrentMovie())
		window = _window;
	return window->getCurrentMovie();
}

void DirectorSound::playSound(SoundID soundID, int soundChannel, bool forPuppet) {
	switch (soundID.type) {
	case kSoundCast:
		playCastMember(CastMemberID(soundID.u.cast.member, soundID.u.cast.castLib), soundChannel, forPuppet);
		break;
	case kSoundExternal:
		playExternalSound(soundID.u.external.menu, soundID.u.external.submenu, soundChannel);
		break;
	}
}

void DirectorSound::playCastMember(CastMemberID memberID, int soundChannel, bool forPuppet) {
	if (!assertChannel(soundChannel))
		return;

	if (memberID.member == 0) {
		// Normally cast member 0 stops the sound.
		// But there are some sounds where it doesn't. Those are:
		//   1. playFile
		//   2. FPlay
		//   3. non-puppet looping sounds
		//   4. sounds of another window
		//   5. maybe more?
		Window *owner = _channels[soundChannel]->window;
		if (owner && owner != g_director->getCurrentWindow() && isChannelActive(soundChannel))
			return;

		if (shouldStopOnZero(soundChannel)) {
			stopSound(soundChannel);
			// Director 4, 1 and 2 will stop after the current loop iteration, but
			// Director 3 will continue looping until the sound is replaced.
		} else if ((g_director->getVersion() >= 400 || g_director->getVersion() < 300) && !_channels[soundChannel]->fromLastMovie) {
			// If there is a loopable stream specified, set the loop to expire by itself
			if (_channels[soundChannel]->loopPtr) {
				debugC(5, kDebugSound, "DirectorSound::playCastMember(): telling loop in channel %d to stop", soundChannel);
				endLoop(soundChannel);
			}

			// Don't stop the currently playing sound, just set the last played sound to 0.
			setLastPlayedSound(soundChannel, SoundID(), false);
		}
	} else {
		CastMember *soundCast = g_director->getCurrentMovie()->getCastMember(memberID);
		if (soundCast) {
			if (soundCast->_type != kCastSound) {
				warning("DirectorSound::playCastMember: attempted to play a non-SoundCastMember %s", memberID.asString().c_str());
			} else {
				bool looping = ((SoundCastMember *)soundCast)->isLooping();
				bool stopOnZero = true;

				// For a non-puppet sound, if the sound is the same ID as the last
				// played, do nothing.
				if (!forPuppet && isLastPlayedSound(soundChannel, memberID))
					return;

				if (!forPuppet && looping) {
					// We know that this is a non-puppet, looping sound.
					// We don't want to stop it if this channel's cast member changes to 0.
					stopOnZero = false;
				}
				if (!forPuppet && g_director->getVersion() < 300)
					stopOnZero = !((SoundCastMember *)soundCast)->_goesOn;

				AudioDecoder *ad = ((SoundCastMember *)soundCast)->_audio;
				if (!ad) {
					warning("DirectorSound::playCastMember: no audio data attached to %s", memberID.asString().c_str());
					return;
				}

				Audio::AudioStream *as;
				as = ad->getAudioStream(looping, forPuppet);

				if (!as) {
					warning("DirectorSound::playCastMember: audio data failed to load from cast");
					return;
				}
				// For looping sounds, keep a copy of the AudioStream so it is
				// possible to gracefully stop the playback
				if (looping)
					_channels[soundChannel]->loopPtr = dynamic_cast<Audio::LoopableAudioStream *>(as);
				else
					_channels[soundChannel]->loopPtr = nullptr;
				playStream(*as, soundChannel);
				const Common::Array<CuePoint> &cuePoints = ((SoundCastMember *)soundCast)->_cuePoints;
				if (g_director->getVersion() >= 600) {
					setPlayedPart(soundChannel, cuePoints, 0, ad->getDuration(), looping ? 0 : 1);
					if (looping)
						ad->getLoopTimes(_channels[soundChannel]->part.loopStart, _channels[soundChannel]->part.loopEnd);
				}
				debugC(5, kDebugSound, "DirectorSound::playCastMember(): playing cast ID %s, channel %d, looping %d, stopOnZero %d, forPuppet %d, volume %d", memberID.asString().c_str(), soundChannel, looping, stopOnZero, forPuppet, _channels[soundChannel]->volume);
				setLastPlayedSound(soundChannel, memberID, stopOnZero);
			}
		} else {
			warning("DirectorSound::playCastMember: couldn't find %s", memberID.asString().c_str());
		}
	}
}

void DirectorSound::setSoundEnabled(bool enabled) {
	if (_enable == enabled)
		return;
	if (!enabled)
		stopSound();
	_enable = enabled;
}

void SNDDecoder::loadExternalSoundStream(Common::SeekableReadStreamEndian &stream) {
	_size = stream.readUint32BE();

	uint16 sampleRateFlag = stream.readUint16();
	const bool isLooping = stream.readUint16() != 0;

	_data = (byte *)malloc(_size);
	stream.read(_data, _size);
	if (isLooping)
		_loopEnd = _size;

	switch (sampleRateFlag) {
	case 1:
		_rate = 22254;
		break;
	case 2:
		_rate = 11127;
		break;
	case 3:
		_rate = 7300;
		break;
	case 4:
		_rate = 5500;
		break;
	default:
		warning("DirectorSound::loadExternalSoundStream: Can't handle sampleRateFlag %d, using default one", sampleRateFlag);
		_rate = 5500;
		break;
	}

	_flags = Audio::FLAG_UNSIGNED;
	_channels = 1;
}

void DirectorSound::registerFade(int soundChannel, bool fadeIn, int ticks, bool autoStop) {
	if (!assertChannel(soundChannel))
		return;

	int startVol = fadeIn ? 0 :  _channels[soundChannel]->volume;
	int targetVol = fadeIn ? _channels[soundChannel]->volume : 0;
	registerFade(soundChannel, startVol, targetVol, ticks, autoStop);
}

void DirectorSound::registerFade(int soundChannel, int startVol, int targetVol, int ticks, bool autoStop, bool keepsTarget) {
	if (!assertChannel(soundChannel))
		return;

	debugC(5, kDebugSound, "DirectorSound::registerFade(): registered fading channel %d over %d ticks, startVol: %d, targetVol: %d, autostop: %d", soundChannel, ticks, startVol, targetVol, autoStop);

	// sound enable is not working on fade sounds, so we just return directly when sounds are not enabling
	if (!_enable || ticks < 0)
		return;

	cancelFade(soundChannel);
	ticks = MAX(ticks, 1);

	_channels[soundChannel]->fade = new FadeParams(startVol, targetVol, ticks, _window->getVM()->getMacTicks(), targetVol > startVol, autoStop);
	_channels[soundChannel]->fade->keepsTarget = keepsTarget;
	_mixer->setChannelVolume(_channels[soundChannel]->handle, startVol);

	_channels[soundChannel]->volume = startVol;
}

bool DirectorSound::fadeChannels() {
	bool ongoing = false;

	for (auto &it : _channels) {
		FadeParams *fade = it._value->fade;
		if (!fade)
			continue;

		fade->lapsedTicks = _window->getVM()->getMacTicks() - fade->startTicks;
		if (fade->lapsedTicks > fade->totalTicks) {
			if (fade->autoStop)
				stopSound(it._key);
			else if (fade->keepsTarget)
				cancelFade(it._key);
			else if (g_director->getVersion() >= 850 && it._value->volume != fade->targetVol) {
				// Nobody has looked at its end
				_mixer->setChannelVolume(it._value->handle, fade->targetVol);
				it._value->volume = fade->targetVol;
			}
			continue;
		}

		const int fadeVol = (int)(((int64)fade->startVol * (fade->totalTicks - fade->lapsedTicks) + (int64)fade->targetVol * fade->lapsedTicks) / fade->totalTicks);

		debugC(5, kDebugSound, "DirectorSound::fadeChannel(): fading channel %d volume to %d", it._key, fadeVol);
		_mixer->setChannelVolume(it._value->handle, fadeVol);

		it._value->volume = fadeVol;
		ongoing = true;
	}
	return ongoing;
}

void DirectorSound::cancelFade(int soundChannel) {
	if (!assertChannel(soundChannel))
		return;
	// NOTE: It is assumed that soundChannel has already been validated, which is
	// why this method is private.

	if (_channels[soundChannel]->fade) {
		int restoreVol = _channels[soundChannel]->fade->fadeIn ? _channels[soundChannel]->fade->targetVol : _channels[soundChannel]->fade->startVol;
		if (_channels[soundChannel]->fade->keepsTarget) {
			// A fade which did not come to its end leaves the volume where it is, the next sound has the other one
			const FadeParams *fade = _channels[soundChannel]->fade;
			const int ticks = MIN<int>(_window->getVM()->getMacTicks() - fade->startTicks, fade->totalTicks);
			restoreVol = (int)(((int64)fade->startVol * (fade->totalTicks - ticks) + (int64)fade->targetVol * ticks) / fade->totalTicks);
			_channels[soundChannel]->volume = restoreVol;
			if (_channels[soundChannel]->fade->targetVol)
				_volumes[soundChannel] = _channels[soundChannel]->fade->targetVol;
		}
		debugC(5, kDebugSound, "DirectorSound::cancelFade(): resetting channel %d volume to %d", soundChannel, restoreVol);
		_mixer->setChannelVolume(_channels[soundChannel]->handle, restoreVol);

		delete _channels[soundChannel]->fade;
		_channels[soundChannel]->fade = nullptr;
	}
}

bool DirectorSound::isChannelActive(int soundChannel) {
	if (!assertChannel(soundChannel))
		return false;

	if (!_mixer->isSoundHandleActive(_channels[soundChannel]->handle))
		return false;

	// Looped sounds are considered to be inactive after the first play
	// WORKAROUND HACK, needed for the7colors (D3). Sounds started by Lingo stay active in D4
	if (_channels[soundChannel]->loopPtr != nullptr && g_director->getVersion() < 500 && !isChannelPuppet(soundChannel))
		return _channels[soundChannel]->loopPtr->getCompleteIterations() < 1;

	return true;
}

bool DirectorSound::assertChannel(int soundChannel) {
	if (soundChannel <= 0) {
		warning("DirectorSound::assertChannel(): Invalid sound channel %d", soundChannel);
		return false;
	}
	if (!_channels.contains(soundChannel)) {
		debugC(5, kDebugSound, "DirectorSound::assertChannel(): allocating sound channel %d", soundChannel);
		_channels[soundChannel] = new SoundChannel();
	}
	return true;
}

void DirectorSound::loadSampleSounds(uint type) {
	if (type < kMinSampledMenu || type > kMaxSampledMenu) {
		warning("DirectorSound::loadSampleSounds: Invalid menu number %d", type);
		return;
	}

	if (!_sampleSounds[type - kMinSampledMenu].empty() || !_synthSounds[type - kMinSampledMenu].empty())
		return;

	// trying to load external sample sounds
	// lazy loading
	uint32 tag = MKTAG('C', 'S', 'N', 'D');
	uint id = 0xFF;
	Archive *archive = nullptr;

	if (g_director->getVersion() < 400 && g_director->getPlatform() == Common::kPlatformMacintosh) {
		// Early versions open this file by themselves
		const Common::Path path(g_director->getCurrentWindow()->getCurrentPath() + "Sounds", g_director->_dirSeparator);
		if (!g_director->_allSeenResFiles.contains(path)) {
			Common::SharedPtr<Archive> sounds(new MacArchive());
			if (sounds->openFile(findPath(path))) {
				g_director->_openResFiles.setVal(path, sounds);
				g_director->_allSeenResFiles.setVal(path, sounds);
				g_director->addArchiveToOpenList(path);
			}
		}
	}

	for (auto &it : g_director->_allOpenResFiles) {
		if (!g_director->_allSeenResFiles.contains(it)) {
			warning("DirectorSound::loadSampleSounds(): file %s not found in allSeenResFiles, skipping", it.toString().c_str());
			break;
		}
		Common::Array<uint32> idList = g_director->_allSeenResFiles[it]->getResourceIDList(tag);
		for (uint j = 0; j < idList.size(); j++) {
			if (static_cast<uint>(idList[j] & 0xFF) == type) {
				id = idList[j];
				archive = g_director->_allSeenResFiles[it].get();
				break;
			}
		}
		if (id != 0xFF)
			break;
	}

	if (!archive && g_director->getVersion() < 100) {
		// Later players of VideoWorks: a sound resource for each number, instead of menus
		for (auto &it : g_director->_allOpenResFiles) {
			Archive *file = g_director->_allSeenResFiles.contains(it) ? g_director->_allSeenResFiles[it].get() : nullptr;
			if (!file || !file->hasResource(MKTAG('s', 'n', 'd', ' '), 1000 + type))
				continue;

			Common::SeekableReadStreamEndian *sndData = file->getResource(MKTAG('s', 'n', 'd', ' '), 1000 + type);
			SNDDecoder *decoder = new SNDDecoder();
			if (decoder->loadStream(*sndData)) {
				decoder->resetLoopBounds();	// Played once
				_sampleSounds[type - kMinSampledMenu].push_back(decoder);
			} else {
				delete decoder;
			}
			delete sndData;
			return;
		}
	}

	if (!archive) {
		warning("DirectorSound::loadSampleSounds(): could not find a valid archive");
		return;
	}

	if (id == 0xFF) {
		warning("Score::loadSampleSounds: can not find CSND resource with id %d", type);
		return;
	}

	Common::SeekableReadStreamEndian *csndData = archive->getResource(tag, id);

	// Sampled sounds begin with 0 and a 68k branch, the others are for the synthesizer of VideoWorks
	if ((csndData->readUint32() & 0xfffff000) != 0x6000) {
		if (g_director->getVersion() < 300) {
			Common::Array<byte> &menu = _synthSounds[type - kMinSampledMenu];
			menu.resize(csndData->size());
			csndData->seek(0);
			csndData->read(menu.data(), menu.size());
			delete csndData;
			return;
		}
		warning("DirectorSound::loadSampleSounds: The sounds of menu %d are not sampled", type);
		delete csndData;
		return;
	}

	// contains how many csnd data
	uint16 num = csndData->readUint16();

	// read the offset first;
	Common::Array<uint32> offset(num);
	for (uint i = 0; i < num; i++)
		offset[i] = csndData->readUint32();

	for (uint i = 0; i < num; i++) {
		csndData->seek(offset[i]);

		SNDDecoder *ad = new SNDDecoder();
		ad->loadExternalSoundStream(*csndData);
		_sampleSounds[type - kMinSampledMenu].push_back(ad);
	}

	delete csndData;
}

void DirectorSound::unloadSampleSounds() {
	for (uint i = 0; i < kNumSampledMenus; i++) {
		for (uint j = 0; j < _sampleSounds[i].size(); j++) {
			delete _sampleSounds[i][j];
		}
		_sampleSounds[i].clear();
		_synthSounds[i].clear();
	}
}

// The menu begins with the number of its sounds and their offsets. The noises of the second one bring their own
// player for the original, then comes the same table.
SynthStream::SynthStream(const Common::Array<byte> &menu, uint16 item, const Common::Point *place) : _data(menu), _place(place) {
	const uint32 kNoiseTable = 0x13a;
	_isNoise = !readWord(0);
	const uint32 table = _isNoise ? kNoiseTable : 0;
	const uint16 count = readWord(table);
	item = MIN<uint16>(MAX<int16>(item, 1), count);
	_pos = table + readWord(table + 2 * item);
	_isOver = !count;
	if (_isNoise) {
		_increment = 0xf00000;
		_mask = 0;
	}

	for (int i = 0; i < 256; i++)
		_wave[i] = CLIP<int>((int)floor(128 + 128 * sin(2 * M_PI * i / 256)), 0, 255);
}

uint16 SynthStream::readWord(uint32 pos) const {
	return pos + 2 <= _data.size() ? READ_BE_UINT16(&_data[pos]) : 0;
}

byte SynthStream::readByte() {
	return _pos < _data.size() ? _data[_pos++] : 0xff;	// 0xff is the end
}

void SynthStream::readNote() {
	// The limit is for loops without notes
	const int y = _place ? CLIP<int>(_place->y, 0, 343) : 154;
	for (int i = 0; i < 1000; i++) {
		byte op = readByte();
		switch (op) {
		case 0x80:
			_pos--;
			_slope = readWord(_pos) << 16 | readWord(_pos + 2);
			_pos += 4;
			continue;
		case 0x81:		// Without a note
			_increment = readWord(_pos);
			_pos += 2;
			_ticks = readByte();
			return;
		case 0x82:		// Higher at the top
			_transpose = 11 - y / 29;
			_pos++;
			continue;
		case 0x90:
			_slope = 0;
			_pos++;
			continue;
		case 0x91:
			_mask = readByte();
			continue;
		case 0x92:
			_maskSlope = readByte();
			continue;
		case 0xa1:		// The same, and louder at the right
			_mask = _place ? (uint16)MIN<int>(_place->x, 511) / 2 : 0;
			// fall through
		case 0xa0: {
			const int note = _place ? 85 - y / 4 : 85;
			op = (note / 12) << 4 | (note % 12);
			break;
		}
		case 0xc0: {
			const uint32 back = 2 * readByte() + 2;
			if (back > _pos)
				break;
			_pos -= back;
			continue;
		}
		default:
			break;
		}
		if (op & 0x80)
			break;

		// Octave and half tone, the first one is a C with 65.4 Hz in octave 0
		const int tone = op & 0xf;
		_increment = 0;
		if (tone != 12)
			_increment = (uint32)(6310776 * pow(2.0, (tone + _transpose) / 12.0) + 0.5) >> (7 - (op >> 4));
		_ticks = readByte();
		return;
	}
	_isOver = true;
}

void SynthStream::readNoise() {
	const byte mask = readByte();
	if (mask & 0x80) {
		_isOver = true;
		return;
	}
	_randomMask = mask << 16 | 0xffff;
	_ticks = readByte();
}

void SynthStream::step() {
	if (_ticks == 0xff) {
		_isOver = true;
	} else if (!--_ticks) {
		if (_isNoise)
			readNoise();
		else
			readNote();
	}
	if (_isOver)
		return;

	if (!_isNoise) {
		_increment += _slope;
		_mask += _maskSlope;
	}

	for (int i = 0; i < kSamplesPerTick; i++) {
		_phase += _increment;
		if (!_isNoise) {
			_samples[i] = _wave[(_phase >> 16) & 0xff] & _mask;
			continue;
		}

		// A saw tooth, each one with another length and upside down
		if (_phase & 0x1000000) {
			_phase &= 0xffffff;
			_mask ^= 0xff;
			for (int j = 0; j < 2; j++)
				_random = (_random << 1) ^ (_random & 0x80000000 ? 0x1d872b41 : 0);
			_increment = (_random & _randomMask) | 0x10000;
		}
		_samples[i] = (_phase >> 16) ^ _mask;
	}
	_used = 0;
}

int SynthStream::readBuffer(int16 *buffer, const int numSamples) {
	int i = 0;
	for (; i < numSamples; i++) {
		if (_used == kSamplesPerTick) {
			step();
			if (_isOver)
				break;
		}
		buffer[i] = (_samples[_used++] - 128) * 256;
	}
	return i;
}

void DirectorSound::playExternalSound(uint16 menu, uint16 submenu, int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	SoundID soundId(kSoundExternal, menu, submenu);
	// If the sound is the same ID ast the last played, do nothing.
	if (isLastPlayedSound(soundChannel, soundId))
		return;

	if (menu < kMinSampledMenu || menu > kMaxSampledMenu) {
		warning("DirectorSound::playExternalSound: Invalid menu number %d", menu);
		return;
	}

	Common::Array<SNDDecoder *> &menuSounds = _sampleSounds[menu - kMinSampledMenu];
	if (menuSounds.empty())
		loadSampleSounds(menu);

	const Common::Array<byte> &synthMenu = _synthSounds[menu - kMinSampledMenu];
	if (!synthMenu.empty()) {
		debugC(5, kDebugSound, "DirectorSound::playExternalSound(): playing menu ID %d, submenu ID %d with the synthesizer, channel %d", menu, submenu, soundChannel);
		playStream(*new SynthStream(synthMenu, submenu, g_director->getVersion() < 100 ? &_synthPlace : nullptr), soundChannel);
		setLastPlayedSound(soundChannel, soundId);
		return;
	}

	if (!submenu && menuSounds.size() == 1 && g_director->getVersion() < 100)
		submenu = 1;	// Not a menu, but a single sound resource

	if (1 <= submenu && submenu <= menuSounds.size()) {
		debugC(5, kDebugSound, "DirectorSound::playExternalSound(): playing menu ID %d, submenu ID %d, channel %d, volume %d", menu, submenu, soundChannel, _channels[soundChannel]->volume);
		SNDDecoder *decoder = menuSounds[submenu - 1];
		playStream(*decoder->getAudioStream(decoder->hasLoopBounds()), soundChannel);
		if (g_director->getVersion() < 100 && g_lingo->_globalvars.contains("vwNote")) {
			// NOTE of a later player: the key, 60 is the recorded pitch
			const int note = CLIP(g_lingo->_globalvars["vwNote"].asInt(), 1, 127);
			_mixer->setChannelRate(_channels[soundChannel]->handle, (uint32)(_channels[soundChannel]->originalRate * pow(2.0, (note - 60) / 12.0)));
		}
		setLastPlayedSound(soundChannel, soundId);
	} else {
		stopSound(soundChannel);
		setLastPlayedSound(soundChannel, soundId);	// It is not tried again in each frame
		warning("DirectorSound::playExternalSound: Could not find sound %d %d", menu, submenu);
	}
}

void DirectorSound::changingMovie(Window *window) {
	for (auto &it : _channels) {
		if (it._value->puppetWindow && it._value->puppetWindow != window && isChannelPuppet(it._key))
			continue;
		if (it._value->window && it._value->window != window)
			continue;

		it._value->movieChanged = true;
		it._value->playList.clear();	// These are cast members of the old movie

		// When switching movies, the puppetSound flag is disabled. This means any sound (channel or script)
		// can take over. Any existing sound that is playing (sample or loop) will continue to play until that happens.
		if (isChannelPuppet(it._key)) {
			disablePuppetSound(it._key); // disable puppet sound
		}

		if (isChannelActive(it._key)) {
			// Don't stop this sound until there's a new, non-zero sound in this channel.
			it._value->stopOnZero = false;

			// If this is a looping sound, make it loop automatically until that happens.
			const SoundID &lastPlayedSound = it._value->lastPlayedSound;
			if (lastPlayedSound.type == kSoundCast) {
				CastMemberID memberID(lastPlayedSound.u.cast.member, lastPlayedSound.u.cast.castLib);
				CastMember *soundCast = getMovie(it._key)->getCastMember(memberID);
				if (soundCast && soundCast->_type == kCastSound && static_cast<SoundCastMember *>(soundCast)->isLooping()) {
					_mixer->loopChannel(it._value->handle);
				}
			}

			// Flag that this is from a previous movie, therefore looping should continue.
			it._value->fromLastMovie = true;
		}
	}
	unloadSampleSounds(); // TODO: we can possibly keep this between movies
}

void DirectorSound::setLastPlayedSound(int soundChannel, SoundID soundId, bool stopOnZero) {
	_channels[soundChannel]->lastPlayedSound = soundId;
	_channels[soundChannel]->window = g_director->getCurrentWindow();
	_channels[soundChannel]->stopOnZero = stopOnZero;
	_channels[soundChannel]->movieChanged = false;
}

bool DirectorSound::isLastPlayedSound(int soundChannel, const SoundID &soundId) {
	return !_channels[soundChannel]->movieChanged && _channels[soundChannel]->window == g_director->getCurrentWindow() && _channels[soundChannel]->lastPlayedSound == soundId;
}

bool DirectorSound::shouldStopOnZero(int soundChannel) {
	return _channels[soundChannel]->stopOnZero;
}

void DirectorSound::stopSound(int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	debugC(5, kDebugSound, "DirectorSound::stopSound(): stopping channel %d", soundChannel);
	if (_channels[soundChannel]->loopPtr)
		_channels[soundChannel]->loopPtr = nullptr;
	cancelFade(soundChannel);
	if (_channels[soundChannel]->preFadeVolume >= 0)
		_channels[soundChannel]->volume = _channels[soundChannel]->preFadeVolume;
	_channels[soundChannel]->preFadeVolume = -1;
	_mixer->stopHandle(_channels[soundChannel]->handle);
	_channels[soundChannel]->status = kSoundIdle;
	_channels[soundChannel]->pauseStatus = kSoundIdle;
	_channels[soundChannel]->part = PlayedPart();
	_channels[soundChannel]->playCount++;
	setLastPlayedSound(soundChannel, SoundID());
	_channels[soundChannel]->fromLastMovie = false;
	return;
}

void DirectorSound::stopSound() {
	debugC(5, kDebugSound, "DirectorSound::stopSound(): stopping all channels");
	for (auto &it : _channels) {
		if (!it._value)
			continue;

		if (it._value->loopPtr)
			it._value->loopPtr = nullptr;
		cancelFade(it._key);

		_mixer->stopHandle(it._value->handle);
		it._value->status = kSoundIdle;
		it._value->pauseStatus = kSoundIdle;
		it._value->part = PlayedPart();
		it._value->playCount++;
		setLastPlayedSound(it._key, SoundID());
		it._value->fromLastMovie = false;
	}

	_mixer->stopHandle(_scriptSound);
	_speaker->quit();
}

void DirectorSound::stopSoundsOf(Window *window) {
	for (auto &it : _channels) {
		if (it._value->puppetWindow == window)
			disablePuppetSound(it._key);
		if (it._value->window == window)
			stopSound(it._key);
	}
}

void DirectorSound::systemBeep() {
	debugC(5, kDebugSound, "DirectorSound::systemBeep(): beep!");
	_speaker->play(Audio::PCSpeaker::kWaveFormSquare, 500, 150);
}

bool DirectorSound::isChannelPuppet(int soundChannel) {
	if (!assertChannel(soundChannel))
		return false;

	// cast member ID 0 means "not a puppet"
	if (_channels[soundChannel]->puppet.type == kSoundCast && _channels[soundChannel]->puppet.u.cast.member == 0)
		return false;

	return true;
}

void DirectorSound::setPuppetSound(SoundID soundId, int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	if (soundId.isZero()) {
		// If soundId is zero, kill the current sound and clear the puppet flag.
		stopSound(soundChannel);
		disablePuppetSound(soundChannel);
	} else {
		// soundId is non-zero, set the puppet sound value to that.
		_channels[soundChannel]->newPuppet = true;
		_channels[soundChannel]->puppet = soundId;
		_channels[soundChannel]->puppetWindow = g_director->getCurrentWindow();
		_channels[soundChannel]->stopOnZero = true;
	}
}

void DirectorSound::disablePuppetSound(int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	_channels[soundChannel]->puppet = SoundID();
}

void DirectorSound::playPuppetSound(int soundChannel) {
	if (!assertChannel(soundChannel))
		return;

	// only play if the puppet was just set
	if (!_channels[soundChannel]->newPuppet || _channels[soundChannel]->puppetWindow != g_director->getCurrentWindow())
		return;

	debugC(5, kDebugSound, "DirectorSound::playPuppetSound(): playing on channel %d", soundChannel);

	_channels[soundChannel]->newPuppet = false;
	playSound(_channels[soundChannel]->puppet, soundChannel, true);
}

void DirectorSound::playFPlaySound() {
	if (_fplayQueue.empty())
		return;
	// only when the previous sound is finished, shall we play next one
	if (isChannelActive(1))
		return;

	Common::String sndName = _fplayQueue.pop();
	if (sndName.equalsIgnoreCase("stop")) {
		stopSound(1);
		_currentSoundName = "";

		if (_fplayQueue.empty())
			return;
		else
			sndName = _fplayQueue.pop();
	}

	uint32 tag = MKTAG('s', 'n', 'd', ' ');
	uint id = 0xFFFF;
	Archive *archive = nullptr;

	// iterate opened ResFiles
	for (auto &it : g_director->_allOpenResFiles) {
		id = g_director->_allSeenResFiles[it]->findResourceID(tag, sndName, true);
		if (id != 0xFFFF) {
			archive = g_director->_allSeenResFiles[it].get();
			break;
		}
	}

	if (id == 0xFFFF) {
		warning("DirectorSound:playFPlaySound: can not find sound %s", sndName.c_str());
		return;
	}

	Common::SeekableReadStreamEndian *sndData = archive->getResource(tag, id);
	if (sndData != nullptr) {
		SNDDecoder ad;
		ad.loadStream(*sndData);
		delete sndData;

		Audio::AudioStream *as;
		bool looping = false;

		if (!_fplayQueue.empty() && _fplayQueue.front().equalsIgnoreCase("continuous")) {
			_fplayQueue.pop();
			looping = true;
		}

		// FPlay is controlled by Lingo, not the score, like a puppet,
		// so we'll get the puppet version of the stream.
		as = ad.getAudioStream(looping, true);

		if (!as) {
			warning("DirectorSound:playFPlaySound: failed to get audio stream");
			return;
		}

		// update current playing sound
		_currentSoundName = sndName;

		playStream(*as, 1);
	}

	// Set the last played sound so that cast member 0 in the sound channel doesn't stop this file.
	setLastPlayedSound(1, SoundID(), false);
}

void DirectorSound::playFPlaySound(const Common::Array<Common::String> &fplayList) {
	for (uint i = 0; i < fplayList.size(); i++)
		_fplayQueue.push(fplayList[i]);

	// stop the previous sound, because new one is coming
	if (isChannelActive(1))
		stopSound(1);

	playFPlaySound();
}

void DirectorSound::setChannelVolumeInternal(int soundChannel, uint8 volume) {
	if (!(_channels[soundChannel]) || volume == _channels[soundChannel]->volume)
		return;

	cancelFade(soundChannel);

	_channels[soundChannel]->volume = volume;
	_channels[soundChannel]->preFadeVolume = -1;
	_volumes[soundChannel] = volume;

	if (_enable)
		_mixer->setChannelVolume(_channels[soundChannel]->handle, _channels[soundChannel]->volume);
}

// -1 represent all the sound channel
void DirectorSound::setChannelVolume(int channel, uint8 volume) {
	if (channel != -1) {
		if (!assertChannel(channel))
			return;
		debugC(5, kDebugSound, "DirectorSound::setChannelVolume: setting channel %d to volume %d", channel, volume);
		setChannelVolumeInternal(channel, volume);
	} else {
		debugC(5, kDebugSound, "DirectorSound::setChannelVolume: setting all channels to volume %d", volume);
			for (auto &it : _channels)
				setChannelVolumeInternal(it._key, volume);
	}
}

void DirectorSound::setChannelBalance(int channel, int8 balance) {
	if (!assertChannel(channel))
		return;
	_mixer->setChannelBalance(_channels[channel]->handle, balance);
}

int8 DirectorSound::getChannelBalance(int channel) {
	if (!assertChannel(channel))
		return 0;
	return _mixer->getChannelBalance(_channels[channel]->handle);
}

void DirectorSound::setChannelFaderL(int channel, uint8 faderL) {
	if (!assertChannel(channel))
		return;
	_mixer->setChannelFaderL(_channels[channel]->handle, faderL);
}

uint8 DirectorSound::getChannelFaderL(int channel) {
	if (!assertChannel(channel))
		return 0;
	return _mixer->getChannelFaderL(_channels[channel]->handle);
}

void DirectorSound::setChannelFaderR(int channel, uint8 faderR) {
	if (!assertChannel(channel))
		return;
	_mixer->setChannelFaderR(_channels[channel]->handle, faderR);
}

uint8 DirectorSound::getChannelFaderR(int channel) {
	if (!assertChannel(channel))
		return 0;
	return _mixer->getChannelFaderR(_channels[channel]->handle);
}

void DirectorSound::playNextInList(int soundChannel) {
	SoundChannel *channel = getChannel(soundChannel);
	if (!channel)
		return;

	if (channel->playList.empty()) {
		stopList(soundChannel);
		return;
	}

	playQueued(soundChannel, channel->playList.remove_at(0), -1);
}

// A part of a sound with a loop inside of it. The places are counted in frames
class SoundPartStream : public Audio::LoopableAudioStream {
public:
	SoundPartStream(Audio::SeekableAudioStream *parent, double rate, uint32 pos, uint32 end, uint32 loopStart, uint32 loopEnd, int loopCount)
		: _parent(parent), _step((int)(rate / kMaxRate) + 1), _rate(MAX((int)(rate / _step), 1)), _end(end), _loopStart(loopStart), _loopEnd(loopEnd), _loopCount(loopCount) {
		if (_loopEnd <= _loopStart)	// Shorter than a frame
			_loopCount = 1;
		seek(pos);
	}

	int readBuffer(int16 *buffer, const int numSamples) override {
		if (_step == 1)
			return readFrames(buffer, numSamples);

		const int channels = isStereo() ? 2 : 1;
		int total = 0;
		int16 frames[2048];
		while (total + channels <= numSamples) {
			const int count = readFrames(frames, (int)MIN<int64>(ARRAYSIZE(frames), ((int64)(numSamples - total) / channels - 1) * _step * channels + (_skipped + 1) * channels));
			if (!count)
				break;
			for (int i = 0; i < count; i += channels) {
				if (_skipped) {
					_skipped--;
					continue;
				}
				_skipped = _step - 1;
				for (int j = 0; j < channels; j++)
					buffer[total++] = frames[i + j];
			}
		}
		return total;
	}

	bool isStereo() const override { return _parent->isStereo(); }
	int getRate() const override { return _rate; }
	bool endOfData() const override { return _pos >= _end && !isLooping(); }
	uint getCompleteIterations() const override { return _loop; }
	void setRemainingIterations(uint loops) override { _loopCount = _loop + loops; }

private:
	enum { kMaxRate = 65535 };	// The mixer cannot do more, frames are left out

	bool isLooping() const { return !_loopCount || _loop + 1 < _loopCount; }
	void seek(uint32 pos) {
		_parent->seek(Audio::Timestamp(0, pos, _parent->getRate()));
		_pos = pos;
	}

	int readFrames(int16 *buffer, int numSamples) {
		const int channels = isStereo() ? 2 : 1;
		int total = 0;
		while (total + channels <= numSamples) {
			const uint32 limit = isLooping() ? _loopEnd : _end;
			if (_pos >= limit) {
				if (!isLooping())
					break;
				_loop++;
				seek(_loopStart);
				continue;
			}
			const int count = _parent->readBuffer(buffer + total, MIN<uint32>(numSamples - total, (limit - _pos) * channels));
			if (count <= 0) {
				// A loop without sound would never end
				if (_pos == _loopStart)
					_loopCount = _loop + 1;
				_pos = limit;
				continue;
			}
			total += count;
			_pos += count / channels;
		}
		return total;
	}

	Common::ScopedPtr<Audio::SeekableAudioStream> _parent;
	int _step;
	int _rate;
	int _skipped = 0;
	uint32 _pos = 0;
	uint32 _end;
	uint32 _loopStart;
	uint32 _loopEnd;
	int _loopCount;		// 0 is forever
	int _loop = 0;
};

// Without a time it begins at the start time
void DirectorSound::playQueued(int soundChannel, const QueuedSound &queued, int time) {
	SoundChannel *channel = _channels[soundChannel];
	QueuedSound next = queued;
	stopSound(soundChannel);
	disablePuppetSound(soundChannel);
	channel->window = next.window;

	CastMember *cast = getMovie(soundChannel)->getCastMember(next.member);
	if (!cast || cast->_type != kCastSound)
		return;
	SoundCastMember *sound = (SoundCastMember *)cast;
	sound->load();
	if (!sound->_audio) {
		warning("DirectorSound::playQueued(): no audio data attached to %s", next.member.asString().c_str());
		return;
	}

	if (next.endTime > 0 && next.endTime < next.startTime)
		return;
	if (next.loopCount < 0)
		next.loopCount = sound->isLooping() ? 0 : 1;

	const bool isPart = next.startTime > 0 || next.endTime > 0;
	bool hasOwnLoop = next.loopCount == 0 && sound->isLooping() && !isPart && next.loopStartTime < 0 && next.loopEndTime < 0 && !next.rateShift;
	Audio::AudioStream *stream = sound->_audio->getAudioStream(hasOwnLoop, true);
	if (!stream) {
		warning("DirectorSound::playQueued(): %s failed to load", next.member.asString().c_str());
		return;
	}

	Audio::SeekableAudioStream *seekable = dynamic_cast<Audio::SeekableAudioStream *>(stream);
	const int length = seekable ? seekable->getLength().msecs() : sound->_audio->getDuration();
	int start = 0, end = length;
	double pitch = pow(2.0, next.rateShift / 12);
	// Such a sound is silent and stays at its beginning
	const double kMaxPitchedRate = 44000000;
	const double pitchedRate = seekable ? seekable->getRate() * pitch : 0;
	const bool isStuck = seekable && !(pitchedRate >= 1 && pitchedRate <= kMaxPitchedRate);
	if (isStuck)
		pitch = 1;
	const bool isMoved = time >= 0 && seekable;
	const bool hasOwnPart = seekable && (isPart || next.loopStartTime >= 0 || next.loopEndTime >= 0 || next.rateShift || (sound->isLooping() && isMoved));
	int loopStart = 0, loopEnd = 0;
	if (hasOwnPart) {
		hasOwnLoop = false;
		start = MIN(next.startTime, length);
		end = next.endTime > 0 ? CLIP(next.endTime, start, length) : length;
		loopStart = start;
		loopEnd = end;
		if (sound->isLooping() && !sound->_audio->getLoopTimes(loopStart, loopEnd)) {
			loopStart = 0;
			loopEnd = length;
		}
		if (next.loopStartTime >= 0)
			loopStart = next.loopStartTime;
		if (next.loopEndTime >= 0)
			loopEnd = MIN(next.loopEndTime, length);
		if (loopEnd < loopStart)
			loopStart = loopEnd;
		if (loopEnd <= loopStart || loopEnd < start || end < loopStart)
			next.loopCount = 1;
		if (isMoved) {
			time = CLIP<int>(time * pitch, 0, end);
			if (time > loopEnd)
				next.loopCount = 1;
		}
		const int rate = seekable->getRate();
		stream = new SoundPartStream(seekable, rate * pitch, (uint64)(isMoved ? time : start) * rate / 1000, (uint64)end * rate / 1000,
			(uint64)loopStart * rate / 1000, (uint64)loopEnd * rate / 1000, next.loopCount);
	}

	if (hasOwnPart) {
		// Nothing more to do
	} else if (isMoved) {
		time = CLIP(time, start, end);
		seekable->seek(time - start);
	} else if (time >= 0) {
		warning("STUB: DirectorSound::playQueued(): Cannot set the time of a sound of this kind");
	}

	if (!hasOwnPart && !hasOwnLoop && next.loopCount != 1) {
		Audio::RewindableAudioStream *rewindable = dynamic_cast<Audio::RewindableAudioStream *>(stream);
		if (rewindable)
			stream = new Audio::LoopingAudioStream(rewindable, next.loopCount, DisposeAfterUse::YES, !isMoved);
	}

	channel->loopPtr = dynamic_cast<Audio::LoopableAudioStream *>(stream);
	playStream(*stream, soundChannel);
	if (isStuck)
		_mixer->pauseHandle(channel->handle, true);
	setPan(soundChannel, channel->pan);
	setLastPlayedSound(soundChannel, next.member);

	// The score does not change the sound of a puppet
	channel->puppet = next.member;
	channel->newPuppet = false;
	channel->current = next;
	channel->status = kSoundPlaying;

	// At another pitch all times are other ones
	Common::Array<CuePoint> cuePoints = sound->_cuePoints;
	for (auto &it : cuePoints)
		it.time /= pitch;
	setPlayedPart(soundChannel, cuePoints, start / pitch, end / pitch, next.loopCount);
	channel->part.exactEnd = end / pitch;
	if (hasOwnLoop)
		sound->_audio->getLoopTimes(channel->part.loopStart, channel->part.loopEnd);
	if (hasOwnPart) {
		channel->part.loopStart = loopStart / pitch;
		channel->part.loopEnd = loopEnd / pitch;
	}
	if (isMoved) {
		time /= pitch;
		channel->part.seekTime = time;
		while (channel->part.nextCuePoint < cuePoints.size() && cuePoints[channel->part.nextCuePoint].time < time)
			channel->part.nextCuePoint++;
	}
}

// shortcut: with a number of loops all of them begin again, count the ones before if a movie needs it
void DirectorSound::setCurrentTime(int soundChannel, int time) {
	SoundChannel *channel = getChannel(soundChannel);
	if (!channel || channel->status < kSoundPlaying) {
		if (isChannelActive(soundChannel))
			warning("STUB: DirectorSound::setCurrentTime(): Not supported for sounds which are not played with play()");
		return;
	}

	const SoundStatus status = channel->status;
	const QueuedSound current = channel->current;
	playQueued(soundChannel, current, MAX(time, 0));
	if (status != kSoundPlaying)
		pauseList(soundChannel, status);
}

void DirectorSound::playList(int soundChannel) {
	SoundChannel *channel = getChannel(soundChannel);
	if (!channel)
		return;

	if (channel->pauseStatus != kSoundIdle) {
		pauseStream(soundChannel, false);
		if (channel->status > kSoundPlaying)
			channel->status = kSoundPlaying;
	} else if (channel->status != kSoundPlaying && !channel->playList.empty()) {
		playNextInList(soundChannel);
	}
}

void DirectorSound::pauseList(int soundChannel, SoundStatus status) {
	SoundChannel *channel = getChannel(soundChannel);
	if (!channel || channel->pauseStatus != kSoundIdle || !isChannelActive(soundChannel))
		return;
	pauseStream(soundChannel, true);
	channel->pauseStatus = status;
	if (channel->status == kSoundPlaying)
		channel->status = status;
}

void DirectorSound::resumeList(int soundChannel) {
	SoundChannel *channel = getChannel(soundChannel);
	if (channel && channel->pauseStatus == kSoundSuspended)
		playList(soundChannel);
}

// The volume stays at 0 after a fade out. The next fade in or the end of the sound goes back to the one from before
void DirectorSound::fadeSound(int soundChannel, bool fadeIn, int ms) {
	SoundChannel *channel = getChannel(soundChannel);
	if (!channel)
		return;
	fadeChannels();
	const int volume = channel->fade || channel->preFadeVolume < 0 ? channel->volume : channel->preFadeVolume;
	fadeSoundTo(soundChannel, fadeIn ? 0 : channel->volume, fadeIn ? volume : 0, ms);
	if (!fadeIn)
		channel->preFadeVolume = volume;
}

void DirectorSound::fadeSoundTo(int soundChannel, int startVolume, int volume, int ms) {
	SoundChannel *channel = getChannel(soundChannel);
	if (!channel)
		return;
	registerFade(soundChannel, startVolume, volume, MAX(ms * 60 / 1000, 1), false, true);
	channel->preFadeVolume = -1;
	getMovie(soundChannel)->getScore()->_activeFade = true;
}

void DirectorSound::stopList(int soundChannel) {
	stopSound(soundChannel);
	disablePuppetSound(soundChannel);
	if (SoundChannel *channel = getChannel(soundChannel)) {
		channel->current = QueuedSound();
		channel->current.loopCount = 0;
	}
}

void DirectorSound::setPan(int soundChannel, int pan) {
	SoundChannel *channel = getChannel(soundChannel);
	if (!channel)
		return;

	channel->pan = CLIP(pan, -100, 100);
	_mixer->setChannelBalance(channel->handle, channel->pan * 127 / 100);
}

int DirectorSound::getLoopsRemaining(int soundChannel) {
	SoundChannel *channel = getChannel(soundChannel);
	// loopPtr is not valid anymore after the end of the sound
	if (!channel || channel->status < kSoundPlaying || channel->current.loopCount == 0 || !channel->loopPtr || !_mixer->isSoundHandleActive(channel->handle))
		return 0;
	int loop;
	const bool isBefore = getPlayedTime(soundChannel, loop) < channel->part.loopStart && loop == 0;
	return MAX<int>(channel->current.loopCount - (isBefore ? 0 : 1) - channel->loopPtr->getCompleteIterations(), 0);
}

void DirectorSound::breakLoop(int soundChannel) {
	SoundChannel *channel = getChannel(soundChannel);
	if (!channel || channel->status < kSoundPlaying || !channel->loopPtr)
		return;

	if (_mixer->isSoundHandleActive(channel->handle))
		endLoop(soundChannel);
	channel->loopPtr = nullptr;
	channel->current.loopCount = 1;
}

void DirectorSound::processPlayLists() {
	for (auto &it : _channels) {
		// The last cue points are sent first
		if (it._value->status == kSoundPlaying && !_mixer->isSoundHandleActive(it._value->handle) && it._value->part.cuePoints.empty())
			playNextInList(it._key);
	}
}

Datum getCuePointNames(const Common::Array<CuePoint> &cuePoints) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;
	for (const auto &it : cuePoints)
		result.u.farr->arr.push_back(Datum(it.name));
	return result;
}

Datum getCuePointTimes(const Common::Array<CuePoint> &cuePoints) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;
	for (const auto &it : cuePoints)
		result.u.farr->arr.push_back(Datum(it.time));
	return result;
}

int isPastCuePoint(const Common::Array<CuePoint> &cuePoints, const Datum &cuePoint, int start, int time, bool isSound) {
	if (cuePoint.type == INT) {
		const int index = cuePoint.u.i - 1;
		return index >= 0 && index < (int)cuePoints.size() && cuePoints[index].time >= start && cuePoints[index].time <= time;
	}
	if (cuePoint.type != STRING)
		return 0;

	// Several cue points can have the same name. Sprites count the ones which are passed, and so do
	// sounds in D6. Sounds in D7 also count names which are only the beginning of the string.
	// From D8 on only the first cue point of a sound with this name matters.
	const uint16 version = g_director->getVersion();
	int count = 0;
	for (const auto &it : cuePoints) {
		const bool isPassed = it.time >= start && it.time <= time;
		if (isSound && version >= 700 && version < 800) {
			count += isPassed && cuePoint.u.s->hasPrefix(it.name);
		} else if (*cuePoint.u.s == it.name) {
			if (isSound && version >= 800)
				return isPassed;
			count += isPassed;
		}
	}
	return count;
}

// Also for sounds which are not from the queue, these have no status of their own
SoundStatus DirectorSound::getStatus(int soundChannel) {
	const bool isActive = isChannelActive(soundChannel);
	const SoundChannel *channel = _channels[soundChannel];
	if (channel->part.isOfXtra && isActive)
		return kSoundIdle;
	if (channel->status == kSoundPlaying && !isActive && channel->playList.empty())
		return kSoundIdle;
	if (isActive && channel->status < kSoundPlaying)
		return channel->pauseStatus != kSoundIdle ? channel->pauseStatus : kSoundPlaying;
	return channel->status;
}

int DirectorSound::isPastCuePoint(int soundChannel, const Datum &cuePoint) {
	if (!isChannelActive(soundChannel))
		return 0;
	const PlayedPart &part = _channels[soundChannel]->part;
	int loop;
	return Director::isPastCuePoint(part.cuePoints, cuePoint, part.start, getPlayedTime(soundChannel, loop), true);
}

int DirectorSound::getMostRecentCuePoint(int soundChannel) {
	if (!isChannelActive(soundChannel))
		return 0;
	const PlayedPart &part = _channels[soundChannel]->part;
	if (g_director->getVersion() < 700 || g_director->getPlatform() != Common::kPlatformMacintosh) {
		// It also changes in a handler which takes long, shortly after the cue point.
		// On the Macintosh D7 to D8.5 only change it between the handlers
		const int number = getNextCuePoint(soundChannel, 50) - 1;
		if (number > (int)part.nextCuePoint)
			return number;
	}
	// From D8 on one at the start is known before its event
	if (!part.mostRecentCuePoint && g_director->getVersion() >= 800 && !part.cuePoints.empty() && !part.start && !part.cuePoints[0].time)
		return 1;
	return part.mostRecentCuePoint;
}

// The first one which is not passed yet, even if its event was not sent. After the last one it is a number too high
int DirectorSound::getNextCuePoint(int soundChannel, int delay) {
	if (!isChannelActive(soundChannel))
		return 1;
	const PlayedPart &part = _channels[soundChannel]->part;
	int loop, number = 1;
	const int time = getPlayedTime(soundChannel, loop) - delay;
	while (number <= (int)part.cuePoints.size() && part.cuePoints[number - 1].time <= time)
		number++;
	return number;
}

// Without sending the events
void DirectorSound::updateMostRecentCuePoint(int soundChannel) {
	const int number = getNextCuePoint(soundChannel) - 1;
	if (isChannelActive(soundChannel) && number > (int)_channels[soundChannel]->part.nextCuePoint)
		_channels[soundChannel]->part.mostRecentCuePoint = number;
}

// Returns false for sounds which were started by Lingo
bool DirectorSound::isScoreSound(int soundChannel) {
	return !isChannelPuppet(soundChannel) && !_channels[soundChannel]->lastPlayedSound.isZero();
}

void DirectorSound::endLoopOf(int soundChannel) {
	if (isChannelActive(soundChannel) && _channels[soundChannel]->loopPtr)
		endLoop(soundChannel);
}

void DirectorSound::setPlayedPart(int soundChannel, const Common::Array<CuePoint> &cuePoints, int start, int end, int loopCount) {
	PlayedPart &part = _channels[soundChannel]->part;
	part = PlayedPart();
	part.cuePoints = cuePoints;
	part.start = part.loopStart = part.seekTime = start;
	part.end = part.loopEnd = end;
	part.exactEnd = end;
	part.loopCount = loopCount;
	while (part.nextCuePoint < cuePoints.size() && cuePoints[part.nextCuePoint].time < start)
		part.nextCuePoint++;
}

// Returns the place in the file and how often the sound has started over
int DirectorSound::getPlayedTime(int soundChannel, int &loop) {
	SoundChannel *channel = _channels[soundChannel];
	const PlayedPart &part = channel->part;

	// The mixer counts what is heard, at another pitch it is another part of the file
	int64 time = _mixer->getSoundElapsedTime(channel->handle);
	if (channel->originalRate > 0)
		time = time * _mixer->getChannelRate(channel->handle) / channel->originalRate;
	time += part.seekTime;

	loop = 0;
	const int length = part.loopEnd - part.loopStart;
	if (part.loopCount != 1 && length > 0 && time >= part.loopEnd) {
		loop = 1 + (time - part.loopEnd) / length;
		if (part.loopCount)
			loop = MIN(loop, part.loopCount - 1);
		time -= (int64)loop * length;
	}
	return MIN<int64>(time, part.end);
}

int DirectorSound::getCurrentTime(int soundChannel) {
	int loop;
	return isChannelActive(soundChannel) ? getPlayedTime(soundChannel, loop) : 0;
}

// The loop which is played is the last one.
// The original fires no cue points anymore after breakLoop(), which seems to be an accident and is not copied.
void DirectorSound::endLoop(int soundChannel) {
	SoundChannel *channel = _channels[soundChannel];
	int loop;
	getPlayedTime(soundChannel, loop);
	channel->part.loopCount = loop + 1;
	channel->loopPtr->setRemainingIterations(1);
	channel->loopPtr = nullptr;
}

void DirectorSound::processCuePoints() {
	// The handlers can use other channels
	Common::Array<int> soundChannels;
	for (auto &it : _channels) {
		if (!it._value->part.cuePoints.empty())
			soundChannels.push_back(it._key);
	}

	for (int soundChannel : soundChannels) {
		SoundChannel *channel = _channels[soundChannel];
		PlayedPart &part = channel->part;
		const Common::Array<CuePoint> cuePoints = part.cuePoints;
		const bool isActive = _mixer->isSoundHandleActive(channel->handle);
		const int spriteId = part.spriteId;

		// At the end of the sound the rest is passed
		int loop = MAX(part.loopCount - 1, part.loop), time = part.loopEnd;
		if (isActive)
			time = getPlayedTime(soundChannel, loop);

		Common::Array<int> passed;
		while (true) {
			const int until = part.loop < loop ? part.loopEnd : time;
			while (part.nextCuePoint < cuePoints.size() && cuePoints[part.nextCuePoint].time <= until)
				passed.push_back(++part.nextCuePoint);
			if (part.loop >= loop)
				break;
			part.loop++;
			part.nextCuePoint = 0;
			while (part.nextCuePoint < cuePoints.size() && cuePoints[part.nextCuePoint].time < part.loopStart)
				part.nextCuePoint++;
		}
		if (!passed.empty())
			part.mostRecentCuePoint = passed.back();
		if (!isActive)
			part = PlayedPart();

		Datum symbol(Common::String::format(g_director->getVersion() < 800 ? "Sound%d" : "sound%d", soundChannel));
		symbol.type = SYMBOL;
		const Datum source = spriteId ? Datum(spriteId) : symbol;
		const uint playCount = channel->playCount;
		for (int number : passed) {
			debugC(5, kDebugSound, "DirectorSound::processCuePoints(): cue point %d reached on channel %d", number, soundChannel);
			getMovie(soundChannel)->sendCuePassed(source, number, cuePoints[number - 1].name);
			if (channel->playCount != playCount)	// The handler has changed the sound
				break;
		}
	}
}

int AudioDecoder::getChannelCount() {
	Common::ScopedPtr<Audio::AudioStream> stream(getAudioStream());
	return !stream ? 0 : stream->isStereo() ? 2 : 1;
}

int AudioDecoder::getSampleRate() {
	Common::ScopedPtr<Audio::AudioStream> stream(getAudioStream());
	return stream ? stream->getRate() : 0;
}

int AudioDecoder::getDuration() {
	Common::ScopedPtr<Audio::AudioStream> stream(getAudioStream());
	const Audio::SeekableAudioStream *seekable = dynamic_cast<Audio::SeekableAudioStream *>(stream.get());
	return seekable ? seekable->getLength().msecs() : 0;
}

SNDDecoder::SNDDecoder()
		: AudioDecoder() {
	_data = nullptr;
	_channels = 0;
	_size = 0;
	_rate = 0;
	_bits = 0;
	_flags = 0;
	_loopStart = _loopEnd = 0;
}

SNDDecoder::~SNDDecoder() {
	if (_data) {
		free(_data);
	}
}

bool SNDDecoder::loadStream(Common::SeekableReadStreamEndian &stream) {
	if (_data) {
		free(_data);
		_data = nullptr;
	}

	if (debugChannelSet(5, kDebugLoading)) {
		debugC(5, kDebugLoading, "snd header:");
		stream.hexdump(0x4e);
	}

	uint16 format = stream.readUint16();
	if (format == 1) {
		uint16 dataTypeCount = stream.readUint16();
		for (uint16 i = 0; i < dataTypeCount; i++) {
			uint16 dataType = stream.readUint16();
			if (dataType == 5) {
				// Sampled sound data
				uint32 options = stream.readUint32();
				_channels = (options & 0x80) ? 1 : 2;
				if (!processCommands(stream))
					return false;
			} else {
				warning("SNDDecoder: Unsupported data type: %d", dataType);
				return false;
			}
		}
	} else if (format == 2) {
		_channels = 1;
		/*uint16 refCount =*/stream.readUint16();
		if (!processCommands(stream))
			return false;
	} else {
		warning("SNDDecoder: Bad format: %d", format);
		return false;
	}

	return true;
}

bool SNDDecoder::processCommands(Common::SeekableReadStreamEndian &stream) {
	uint16 cmdCount = stream.readUint16();
	for (uint16 i = 0; i < cmdCount; i++) {
		uint16 cmd = stream.readUint16();
		if (cmd == 0x8050 || cmd == 0x8051) {
			if (!processBufferCommand(stream))
				return false;
		} else if (cmd == 0) {	// nullCmd
			stream.skip(6);
		} else {
			warning("SNDDecoder: Unsupported command: %d", cmd);
			return false;
		}
	}

	return true;
}

bool SNDDecoder::processBufferCommand(Common::SeekableReadStreamEndian &stream) {
	if (_data) {
		warning("SNDDecoder: Already read data");
		return false;
	}

	/*uint16 unk1 =*/stream.readUint16();
	int32 offset = stream.readUint32();
	if (offset != stream.pos()) {
		warning("SNDDecoder: Bad sound header offset. Expected: %d, read: %d", (int)stream.pos(), offset);
		return false;
	}
	/*uint32 dataPtr =*/stream.readUint32();
	uint32 param = stream.readUint32();
	const uint32 rate = stream.readUint32();
	_loopStart = stream.readUint32();
	_loopEnd = stream.readUint32();
	byte encoding = stream.readByte();
	byte baseFrequency = stream.readByte();
	if (baseFrequency != 0x3c) {
		warning("SNDDecoder: Unsupported base frequency: %d", baseFrequency);
		return false;
	}
	// Movies of Director 11.5 have the second kind of extended headers, with the rate as a whole number
	_rate = encoding == 0xfd ? rate : rate >> 16;
	uint32 frameCount = 0;
	_bits = 8;
	if (encoding == 0x00) {
		// Standard sound header
		frameCount = param / _channels;
	} else if (encoding == 0xff || encoding == 0xfd) {
		// Extended sound header
		_channels = param;
		if (!_channels) {
			warning("SNDDecoder::processBufferCommand(): Sound without channels");
			return false;
		}
		frameCount = stream.readUint32();
		for (uint32 i = 0; i < 0x0a; i++) {
			// aiff sample rate
			stream.readByte();
		}
		/*uint32 markerChunk =*/stream.readUint32();
		/*uint32 instrumentsChunk =*/stream.readUint32();
		/*uint32 aesRecording =*/stream.readUint32();
		_bits = stream.readUint16();

		// future use
		stream.readUint16();
		stream.readUint32();
		stream.readUint32();
		stream.readUint32();
	} else if (encoding == 0xfe) {
		// Compressed sound header
		warning("SNDDecoder: Compressed sound header not supported");
		return false;
	} else {
		warning("SNDDecoder: Bad encoding: %d", encoding);
		return false;
	}

	_flags = 0;
	_flags |= (_channels == 2) ? Audio::FLAG_STEREO : 0;
	_flags |= (_bits == 16) ? Audio::FLAG_16BITS : 0;
	_flags |= (_bits == 8) ? Audio::FLAG_UNSIGNED : 0;
	_size = frameCount * _channels * (_bits == 16 ? 2 : 1);

	_data = (byte *)malloc(_size);
	assert(_data);
	stream.read(_data, _size);

	return true;
}

Audio::AudioStream *SNDDecoder::getAudioStream(bool looping, bool forPuppet, DisposeAfterUse::Flag disposeAfterUse) {
	if (!_data)
		return nullptr;
	byte *buffer = (byte *)malloc(_size);
	memcpy(buffer, _data, _size);

	Audio::SeekableAudioStream *stream = Audio::makeRawStream(buffer, _size, _rate, _flags, disposeAfterUse);

	if (looping) {
		if (hasLoopBounds()) {
			// FIXME: determine the correct behaviour for non-consecutive loop bounds
			if (_loopEnd <= _loopStart) {
				warning("SNDDecoder::getAudioStream: Looping sound has non-consecutive bounds, using entire sample");
				return new Audio::LoopingAudioStream(stream, 0);
			} else {
				// Return an automatically looping stream.
				debugC(5, kDebugSound, "DirectorSound::getAudioStream(): returning a loop at positions start: %i, end: %i", _loopStart, _loopEnd);
				return new Audio::SubLoopingAudioStream(stream, 0, Audio::Timestamp(0, _loopStart, _rate), Audio::Timestamp(0, _loopEnd, _rate));
			}
		} else {
			// All of the sound
			return new Audio::LoopingAudioStream(stream, 0);
		}
	}

	return stream;
}

bool SNDDecoder::getLoopTimes(int &start, int &end) {
	if (_loopEnd <= _loopStart || !_rate)
		return false;
	start = (uint64)_loopStart * 1000 / _rate;
	end = (uint64)_loopEnd * 1000 / _rate;
	return true;
}

bool SNDDecoder::hasLoopBounds() {
	return _loopStart != 0 || _loopEnd != 0;
}

bool SNDDecoder::hasValidLoopBounds() {
	return _data && _loopStart < _loopEnd && _loopEnd <= _size / (_channels * (_bits == 16 ? 2 : 1));
}

bool SNDDecoder::cleanLoopBounds() {
	if (!_data)
		return true;

	// Up to Director 5 a wrong loop is no loop
	if (g_director->getVersion() < 600) {
		if (hasValidLoopBounds())
			return true;
		resetLoopBounds();
		return false;
	}

	// Later versions move the bounds into the sound, and repeat all of it if no loop is left.
	// Parts below 10 bytes are ignored
	const int frameSize = _channels * (_bits == 16 ? 2 : 1);
	const int32 frames = _size / frameSize;
	int32 start = CLIP<int32>(_loopStart, 0, frames);
	int32 end = CLIP<int32>(_loopEnd, 0, frames);
	if (start * frameSize < 10)
		start = 0;
	if ((end - start) * frameSize < 10)
		start = end = 0;
	else if ((frames - end) * frameSize < 10)
		end = frames;
	_loopStart = start;
	_loopEnd = end;
	return true;
}

// Director 1 and 2 ignore the short loop at the end of many sounds.
// Returns true if the sound plays to its end when its cell in the score is over.
bool SNDDecoder::checkEarlyLoop() {
	const bool loops = (int32)(_loopEnd - _loopStart) > 3;
	const bool goesOn = g_director->getVersion() < 200 ? (int32)(_size - _loopEnd) > 2 : loops;
	if (!loops)
		resetLoopBounds();
	return goesOn;
}

void SNDDecoder::resetLoopBounds() {
	_loopStart = _loopEnd = 0;
}

bool SWAHeader::load(Common::SeekableReadStream &stream) {
	enum {
		kMinSize = 32,
		kMaxSize = 0x10000,
		kFirstVersionWithCuePoints = 3,
		kCopyrightSize = 256,
		kCuePointSize = 36
	};
	*this = SWAHeader();
	stream.seek(0);
	const uint32 size = stream.readUint32BE();
	if (stream.eos() || size < kMinSize || size > kMaxSize) {
		stream.seek(0);
		return false;
	}

	dataStart = size + 4;
	const uint32 version = stream.readUint32BE();
	sampleRate = stream.readUint32BE();
	bitRate = stream.readUint32BE();
	delay = stream.readUint32BE();
	sampleCount = stream.readUint32BE();
	stream.skip(8);		// The loop, it is never played
	bytesPerSample = stream.readUint16BE();
	numChannels = stream.readUint16BE();
	if (version >= kFirstVersionWithCuePoints && stream.readUint32BE() == MKTAG('M', 'A', 'C', 'R')) {
		stream.skip(24);	// Kind of the compression and encryption
		copyrightInfo = Common::U32String(stream.readString(0, kCopyrightSize), g_director->getPlatformEncoding()).encode(Common::kUtf8);
		for (uint32 i = stream.readUint32BE(); i > 0 && stream.pos() + kCuePointSize <= stream.size(); i--) {
			CuePoint cuePoint;
			cuePoint.time = stream.readSint32BE();
			cuePoint.name = decodeCuePointName(stream.readString(0, kCuePointSize - 4));
			uint pos = cuePoints.size();
			while (pos > 0 && cuePoints[pos - 1].time > cuePoint.time)
				pos--;
			cuePoints.insert_at(pos, cuePoint);
		}
	}
	const bool isValid = !stream.err() && !stream.eos() && dataStart <= stream.size();
	stream.clearErr();
	stream.seek(0);
	return isValid;
}

#ifdef USE_MAD
// MP3 or Shockwave Audio
static Audio::RewindableAudioStream *makeMPEGStream(Common::SeekableReadStream *stream) {
	SWAHeader header;
	if (header.load(*stream))
		stream = new Common::SeekableSubReadStream(stream, header.dataStart, stream->size(), DisposeAfterUse::YES);
	return Audio::makeMP3Stream(stream, DisposeAfterUse::YES);
}
#endif

AudioFileDecoder::AudioFileDecoder(Common::String &path)
		: AudioDecoder() {
	_path = path;
}

AudioFileDecoder::~AudioFileDecoder() {
}

Common::String decodeCuePointName(const Common::String &name) {
	Common::String result = name.substr(0, 31);
	if (g_director->getVersion() < 1100)
		result.replace('\xca', ' ');	// The hard space of the Macintosh
	return Common::U32String(result, g_director->getPlatformEncoding()).encode(Common::kUtf8);
}

bool AudioFileDecoder::readCuePoints(Common::Array<CuePoint> &cuePoints) {
	struct Marker {
		uint32 id;
		uint32 frame;
		bool hasName;
		Common::String name;
	};

	cuePoints.clear();
	if (_path.empty())
		return true;
	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::MacResManager::openFileOrDataFork(findAudioPath(_path)));
	if (!stream)
		return true;

	const uint32 magic1 = stream->readUint32BE();
	stream->readUint32BE();
	const uint32 magic2 = stream->readUint32BE();
	const bool isWave = magic1 == MKTAG('R', 'I', 'F', 'F') && magic2 == MKTAG('W', 'A', 'V', 'E');
	const bool isAiff = magic1 == MKTAG('F', 'O', 'R', 'M') && (magic2 == MKTAG('A', 'I', 'F', 'F') || magic2 == MKTAG('A', 'I', 'F', 'C'));
	SWAHeader header;
	if (!isWave && !isAiff && header.load(*stream))
		cuePoints = header.cuePoints;
	if (!isWave && !isAiff)
		return true;

	Common::Array<Marker> markers;
	uint32 rate = 0;
	int loopMarkers[2] = { -1, -1 };	// These are no cue points
	while (stream->pos() + 8 <= stream->size()) {
		const uint32 tag = stream->readUint32BE();
		const uint32 size = isWave ? stream->readUint32LE() : stream->readUint32BE();
		const int64 start = stream->pos();
		if (size > stream->size() - start && tag != MKTAG('L', 'I', 'S', 'T'))
			break;

		switch (tag) {
		case MKTAG('L', 'I', 'S', 'T'):		// Its chunks follow like the others
			stream->skip(4);
			continue;
		case MKTAG('f', 'm', 't', ' '):
			stream->skip(4);
			rate = stream->readUint32LE();
			break;
		case MKTAG('c', 'u', 'e', ' '):
			for (uint32 i = stream->readUint32LE(); i > 0 && stream->pos() + 24 <= start + size; i--) {
				Marker marker;
				marker.id = stream->readUint32LE();
				marker.frame = stream->readUint32LE();
				marker.hasName = false;
				stream->skip(16);
				markers.push_back(marker);
			}
			break;
		case MKTAG('l', 'a', 'b', 'l'): {
			const uint32 id = stream->readUint32LE();
			for (auto &it : markers) {
				if (it.id == id && size >= 4) {
					it.name = stream->readString(0, size - 4);
					it.hasName = true;
					break;
				}
			}
			break;
		}
		case MKTAG('s', 'm', 'p', 'l'):
			stream->skip(28);
			if (stream->readUint32LE()) {
				stream->skip(4);
				loopMarkers[0] = stream->readUint32LE();
			}
			break;
		case MKTAG('C', 'O', 'M', 'M'): {
			// The rate is a floating point number with 80 bits
			stream->skip(8);
			const int shift = 0x401e - (stream->readUint16BE() & 0x7fff);
			rate = stream->readUint32BE();
			rate = shift >= 0 && shift < 32 ? rate >> shift : 0;
			break;
		}
		case MKTAG('M', 'A', 'R', 'K'):
			for (uint16 i = stream->readUint16BE(); i > 0 && stream->pos() + 7 <= start + size; i--) {
				Marker marker;
				marker.id = stream->readUint16BE();
				marker.frame = stream->readUint32BE();
				marker.name = stream->readPascalString(false);
				marker.hasName = true;
				if (!(marker.name.size() & 1))
					stream->skip(1);
				markers.push_back(marker);
			}
			break;
		case MKTAG('I', 'N', 'S', 'T'):
			stream->skip(8);
			if (stream->readUint16BE()) {
				loopMarkers[0] = stream->readUint16BE();
				loopMarkers[1] = stream->readUint16BE();
			}
			break;
		default:
			break;
		}
		stream->seek(start + size + (size & 1));
	}
	if (!rate)
		return true;

	const uint16 version = g_director->getVersion();
	for (const auto &it : markers) {
		if ((int)it.id == loopMarkers[0] || (int)it.id == loopMarkers[1])
			continue;
		if (!it.hasName && version >= 850) {
			warning("AudioFileDecoder::readCuePoints(): Cue point %d of %s has no name, so the file is not played", it.id, _path.c_str());
			cuePoints.clear();
			return false;
		}

		CuePoint cuePoint;
		cuePoint.time = (uint64)it.frame * 1000 / rate;
		// In 8.5 and 10 a rounded factor is a bit too small for these rates
		if (((version >= 850 && version < 900) || (version >= 1000 && version < 1100)) && rate % 11025 == 0 && it.frame && (uint64)it.frame * 1000 % rate == 0)
			cuePoint.time--;

		cuePoint.name = decodeCuePointName(it.name);

		// Sorted by time, equal ones stay in their order
		uint pos = cuePoints.size();
		while (pos > 0 && cuePoints[pos - 1].time > cuePoint.time)
			pos--;
		cuePoints.insert_at(pos, cuePoint);
	}
	return true;
}

int AudioFileDecoder::getSampleSize() {
	Common::ScopedPtr<Common::SeekableReadStream> stream(_path.empty() ? nullptr : Common::MacResManager::openFileOrDataFork(findAudioPath(_path)));
	if (!stream)
		return 16;

	const uint32 magic = stream->readUint32BE();
	const bool isWave = magic == MKTAG('R', 'I', 'F', 'F');
	stream->seek(12);
	while ((isWave || magic == MKTAG('F', 'O', 'R', 'M')) && stream->pos() + 8 <= stream->size()) {
		const uint32 tag = stream->readUint32BE();
		const uint32 size = isWave ? stream->readUint32LE() : stream->readUint32BE();
		if (tag == (isWave ? MKTAG('f', 'm', 't', ' ') : MKTAG('C', 'O', 'M', 'M'))) {
			// Compressed sounds are decoded to 16 bits
			if (isWave && stream->readUint16LE() != 1)
				return 16;
			stream->skip(isWave ? 12 : 6);
			const int bits = isWave ? stream->readUint16LE() : stream->readUint16BE();
			return bits ? bits : 16;
		}
		if (!stream->skip(size + (size & 1)))
			break;
	}
	return 16;
}

// ADPCM streams know no length and can't seek: decode them at once
static Audio::RewindableAudioStream *makeSeekable(Audio::RewindableAudioStream *stream) {
	Audio::SeekableAudioStream *seekable = dynamic_cast<Audio::SeekableAudioStream *>(stream);
	if (!seekable || seekable->getLength().msecs() || seekable->endOfData())
		return stream;

	Common::MemoryWriteStreamDynamic samples(DisposeAfterUse::NO);
	int16 buffer[4096];
	int count;
	while (!stream->endOfData() && (count = stream->readBuffer(buffer, ARRAYSIZE(buffer))) > 0)
		samples.write(buffer, count * sizeof(int16));

	byte flags = Audio::FLAG_16BITS | (stream->isStereo() ? Audio::FLAG_STEREO : 0);
#ifdef SCUMM_LITTLE_ENDIAN
	flags |= Audio::FLAG_LITTLE_ENDIAN;
#endif
	const int rate = stream->getRate();
	delete stream;
	return Audio::makeRawStream(samples.getData(), samples.size(), rate, flags, DisposeAfterUse::YES);
}

Audio::AudioStream *AudioFileDecoder::getAudioStream(bool looping, bool forPuppet, DisposeAfterUse::Flag disposeAfterUse) {
	if (_path.empty())
		return nullptr;

	Common::Path newPath = findAudioPath(_path);
	Common::SeekableReadStream *copiedStream = Common::MacResManager::openFileOrDataFork(newPath);
	if (!copiedStream) {
		warning("Failed to open %s", _path.c_str());
		return nullptr;
	}

	uint32 magic1 = copiedStream->readUint32BE();
	copiedStream->readUint32BE();
	uint32 magic2 = copiedStream->readUint32BE();
	copiedStream->seek(0);

	SWAHeader header;
	Audio::RewindableAudioStream *stream = nullptr;
	if (magic1 == MKTAG('R', 'I', 'F', 'F') &&
		magic2 == MKTAG('W', 'A', 'V', 'E')) {
		stream = makeSeekable(Audio::makeWAVStream(copiedStream, disposeAfterUse));
	} else if (magic1 == MKTAG('F', 'O', 'R', 'M') &&
				(magic2 == MKTAG('A', 'I', 'F', 'F') || magic2 == MKTAG('A', 'I', 'F', 'C'))) {
		stream = makeSeekable(Audio::makeAIFFStream(copiedStream, disposeAfterUse));
#ifdef USE_MAD
	} else if ((magic1 >> 8) == MKTAG('\0', 'I', 'D', '3') || (magic1 >> 21) == 0x7ff || header.load(*copiedStream)) {
		stream = makeMPEGStream(copiedStream);
#endif
	} else {
		warning("Unknown file type for %s", _path.c_str());
		delete copiedStream;
	}

	if (stream) {
		if (looping) {
			return new Audio::LoopingAudioStream(stream, 0);
		}
		return stream;
	}

	return nullptr;
}

MoaStreamDecoder::MoaStreamDecoder(Common::String &format, Common::SeekableReadStreamEndian *stream)
		: AudioDecoder() {
	_format = format;
	_stream = stream;
}

MoaStreamDecoder::~MoaStreamDecoder() {
	if (_stream) {
		delete _stream;
		_stream = nullptr;
	}
}

bool MoaStreamDecoder::isSupported(const Common::String &format) {
	return format.equalsIgnoreCase("kMoaCfFormat_AIFF") || format.equalsIgnoreCase("kMoaCfFormat_WAVE")
#ifdef USE_MAD
		|| format.equalsIgnoreCase("kMoaCfFormat_MPEG3") || format.equalsIgnoreCase("kMoaCfFormat_SWA")
#endif
		;
}

// Each player gets a stream of its own
Audio::RewindableAudioStream *MoaStreamDecoder::createStream() {
	if (!_stream)
		return nullptr;

	_stream->seek(0, SEEK_SET);

	if (_format.equalsIgnoreCase("kMoaCfFormat_AIFF"))
		return makeSeekable(Audio::makeAIFFStream(_stream->readStream(_stream->size()), DisposeAfterUse::YES));
	if (_format.equalsIgnoreCase("kMoaCfFormat_WAVE"))
		return makeSeekable(Audio::makeWAVStream(_stream->readStream(_stream->size()), DisposeAfterUse::YES));
#ifdef USE_MAD
	return makeMPEGStream(_stream->readStream(_stream->size()));
#else
	return nullptr;
#endif
}

Audio::AudioStream *MoaStreamDecoder::getAudioStream(bool looping, bool forPuppet, DisposeAfterUse::Flag disposeAfterUse) {
	Audio::RewindableAudioStream *stream = createStream();
	if (stream && looping)
		return new Audio::LoopingAudioStream(stream, 0);
	return stream;
}

MoaSoundFormatDecoder::MoaSoundFormatDecoder() {
}

MoaSoundFormatDecoder::~MoaSoundFormatDecoder() {
	if (_data) {
		free(_data);
		_data = nullptr;
	}
}

bool MoaSoundFormatDecoder::loadHeaderStream(Common::SeekableReadStreamEndian &stream) {
	_format.offset = stream.readSint32BE();
	_format.size = stream.readSint32BE();
	_format.playbackStart = stream.readSint32BE();
	_format.playbackStartFrame = stream.readSint32BE();
	_format.loopStart = stream.readSint32BE();
	_format.loopStartFrame = stream.readSint32BE();
	_format.loopEnd = stream.readSint32BE();
	_format.loopEndFrame = stream.readSint32BE();
	_format.playbackEnd = stream.readSint32BE();
	_format.playbackEndFrame = stream.readSint32BE();
	_format.numFrames = stream.readSint32BE();
	_format.frameRate = stream.readSint32BE();
	_format.byteRate = stream.readSint32BE();
	stream.read(_format.compressionType, 16);
	_format.bitsPerSample = stream.readSint32BE();
	_format.bytesPerSample = stream.readSint32BE();
	_format.numChannels = stream.readSint32BE();
	_format.bytesPerFrame = stream.readSint32BE();
	stream.read(_format.soundHeaderType, 16);
	for (int i = 0; i < 63; i++) {
		_format.platformData[i] = stream.readUint32BE();
	}
	_format.bytesPerBlock = stream.readSint32BE();

	if (debugChannelSet(5, kDebugLoading)) {
		debugC(5, kDebugLoading, "MoaSoundFormatDecoder: Loading header");
		debugC(5, kDebugLoading, "offset: %d, size: %d, playbackStart: %d, playbackStartFrame: %d",
		_format.offset, _format.size, _format.playbackStart, _format.playbackStartFrame);
		debugC(5, kDebugLoading, "loopStart: %d, loopStartEndFrame: %d, loopEnd: %d, loopEndFrame: %d",
		_format.loopStart, _format.loopStartFrame, _format.loopEnd, _format.loopEndFrame);
		debugC(5, kDebugLoading, "playbackEnd: %d, playbackEndFrame: %d, numFrames: %d, frameRate: %d, byteRate: %d",
		_format.playbackEnd, _format.playbackEndFrame, _format.numFrames, _format.frameRate, _format.byteRate);
		debugC(5, kDebugLoading, "bitsPerSample: %d, bytesPerSample: %d, numChannels: %d, bytesPerFrame: %d, bytesPerBlock: %d",
		_format.bitsPerSample, _format.bytesPerSample, _format.numChannels, _format.bytesPerFrame, _format.bytesPerBlock);

	}
	return false;
}

bool MoaSoundFormatDecoder::loadSampleStream(Common::SeekableReadStreamEndian &stream) {
	_size = stream.size();
	if (_data) {
		free(_data);
		_data = nullptr;
	}
	_data = (byte *)malloc(_size);
	stream.read(_data, _size);
	return false;
}

bool MoaSoundFormatDecoder::getLoopTimes(int &start, int &end) {
	if (_format.loopEndFrame <= _format.loopStartFrame || _format.frameRate <= 0)
		return false;
	start = (int64)_format.loopStartFrame * 1000 / _format.frameRate;
	end = (int64)_format.loopEndFrame * 1000 / _format.frameRate;
	return true;
}

bool MoaSoundFormatDecoder::cleanLoopBounds() {
	const int32 frames = _format.numFrames;
	int32 &start = _format.loopStartFrame;
	int32 &end = _format.loopEndFrame;
	end = MIN(end, frames);
	if (g_director->getVersion() < 800) {
		// All of the sound is repeated without a loop
		start = MAX<int32>(start, 0);
		if (end <= start)
			start = end = 0;
		return true;
	}

	if (end == 0)
		end = frames;
	if (end < 0 || end < start) {
		start = end = 0;
		return false;
	}
	start = MAX<int32>(start, 0);
	// An empty loop holds the sound at this place
	if (start == end) {
		start = MAX<int32>(start - 1, 0);
		end = start + 1;
	}
	return true;
}

Audio::AudioStream *MoaSoundFormatDecoder::getAudioStream(bool looping, bool forPuppet, DisposeAfterUse::Flag disposeAfterUse) {
	if (!_data)
		return nullptr;
	byte *buffer = (byte *)malloc(_size);
	memcpy(buffer, _data, _size);

	Audio::SeekableAudioStream *stream = Audio::makeRawStream(buffer,
			_size, _format.frameRate,
			((_format.bitsPerSample == 16) ? Audio::RawFlags::FLAG_16BITS : 0) |
			((_format.numChannels == 2) ? Audio::RawFlags::FLAG_STEREO : 0) |
			((_format.bitsPerSample == 8) ? Audio::RawFlags::FLAG_UNSIGNED : 0),
			disposeAfterUse);

	if (looping) {
		if (_format.loopEndFrame <= _format.loopStartFrame) {
			return new Audio::LoopingAudioStream(stream, 0);
		} else {
			return new Audio::SubLoopingAudioStream(stream, 0, Audio::Timestamp(0, _format.loopStartFrame, _format.frameRate), Audio::Timestamp(0, _format.loopEndFrame, _format.frameRate));
		}
	}
	return stream;
}

} // End of namespace Director

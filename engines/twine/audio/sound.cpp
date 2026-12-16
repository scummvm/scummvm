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

#include "twine/audio/sound.h"
#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "audio/decoders/voc.h"
#include "audio/decoders/wave.h"
#include "audio/mixer.h"
#include "common/config-manager.h"
#include "common/endian.h"
#include "common/memstream.h"
#include "common/system.h"
#include "common/text-to-speech.h"
#include "common/types.h"
#include "common/util.h"
#include "twine/parser/text.h"
#include "twine/scene/collision.h"
#include "twine/movies.h"
#include "twine/renderer/renderer.h"
#include "twine/scene/scene.h"
#include "twine/resources/hqr.h"
#include "twine/scene/movements.h"
#include "twine/resources/resources.h"
#include "twine/shared.h"
#include "twine/text.h"
#include "twine/twine.h"

namespace TwinE {

static int32 loopSoundId(int32 actorIdx, int32 sample) {
	return 0x10000 + actorIdx * NUM_SAMPLES + sample;
}

static int32 loopSampleIndex(int32 token) {
	return (token >> 8) & 0xFFFF;
}

Sound::Sound(TwinEEngine *engine) : _engine(engine) {
}

Sound::~Sound() {
	_engine->_system->getMixer()->stopAll();
}

void Sound::startRainSample() {
	if (_engine->isLBA2Demo1996() || !_engine->_cfgfile.Sound || isSamplePlaying(Samples::Lba2Rain)) {
		return;
	}
	const uint16 pitch = 0x1000 + _engine->getRandomNumber(300) - 150;
	mixSample(Samples::Lba2Rain, pitch, -1, 70 * 255 / 127);
}

void Sound::setChannelRate(int32 channelIdx, uint32 rate) {
	if (channelIdx < 0 || channelIdx >= NUM_CHANNELS) {
		return;
	}
	_engine->_system->getMixer()->setChannelRate(_samplesPlaying[channelIdx], rate);
}

void Sound::setChannelBalance(int32 channelIdx, uint8 volumeLeft, uint8 volumeRight) {
	if (channelIdx < 0 || channelIdx >= NUM_CHANNELS) {
		return;
	}
	Audio::Mixer *mixer = _engine->_system->getMixer();
	const Audio::SoundHandle &handle = _samplesPlaying[channelIdx];
	// balance value ranges from -127 to 127
	int8 balance = (int8)(((int16)volumeRight - (int16)volumeLeft) * 127 / 255);
	mixer->setChannelBalance(handle, balance);
}

void Sound::toggleReverseStereo() {
	_engine->_cfgfile.ReverseStereo = !_engine->_cfgfile.ReverseStereo;
	Audio::Mixer *mixer = _engine->_system->getMixer();
	for (const Audio::SoundHandle &handle : _samplesPlaying) {
		if (mixer->isSoundHandleActive(handle)) {
			mixer->setChannelBalance(handle, -mixer->getChannelBalance(handle));
		}
	}
}

// LBA1 uses sine and cosine gains. The mixer keeps the louder side at full volume.
static void balanceLba1(int x, int y, int width, int height, uint8 &volume, int8 &balance) {
	const int offY = MAX(-y, y - height);
	int gain = boundRuleThree(0, 128, height / 2, height / 2 - offY);
	if (x < 0 || x >= width) {
		gain = boundRuleThree(0, gain * 100 / 128, width / 2, x < 0 ? x + width / 2 : width + width / 2 - x);
		balance = x < 0 ? -127 : 127;
	} else {
		if (y < 0 || y >= height) {
			gain = gain * 100 / 128;
		}
		const int angle = x * LBAAngles::ANGLE_90 / width;
		const int left = (LBAAngles::sinTab[angle + LBAAngles::ANGLE_90] * gain) >> 14;
		const int right = (LBAAngles::sinTab[angle] * gain) >> 14;
		gain = MAX(left, right);
		balance = gain ? (right - left) * 127 / gain : 0;
	}
	volume = volume * gain / 128;
}

void Sound::positionSample(const IVec3 &pos, uint8 &volume, int8 &balance) const {
	const IVec3 screen = _engine->_renderer->projectScenePoint(pos);
	const int width = _engine->width();
	const int height = _engine->height();
	if (_engine->isLBA1()) {
		balanceLba1(screen.x, screen.y, width, height, volume, balance);
		return;
	}

	const bool exterior = _engine->_scene->isOutsideScene();
	if ((exterior && !screen.z) || screen.x < -width / 2 || screen.x >= width + width / 2 ||
	    screen.y < -height || screen.y > 2 * height) {
		volume = 0;
		return;
	}

	// LBA2 GiveBalance: the middle half of the screen spans pan 32..96.
	const int quarter = width / 4;
	int pan;
	if (screen.x < quarter) {
		pan = ruleThree32(0, 32, 3 * quarter - 1, screen.x + width / 2);
	} else if (screen.x > 3 * quarter) {
		pan = ruleThree32(96, 127, 3 * quarter - 1, screen.x - 3 * quarter);
	} else {
		pan = ruleThree32(32, 96, width / 2, screen.x - quarter);
	}
	balance = pan < 64 ? (pan - 64) * 127 / 64 : (pan - 64) * 127 / 63;
	if (_engine->_cfgfile.ReverseStereo) {
		balance = -balance;
	}

	int gain;
	if (exterior) {
		// Distant exterior positions can overflow the 32-bit squares in getDistance3D().
		const IVec3 delta = pos - _engine->_renderer->getCameraPosition();
		const int distance = (int)sqrt((double)delta.x * delta.x + (double)delta.y * delta.y + (double)delta.z * delta.z);
		gain = boundRuleThree(127, 0, 30000 - 5000, distance - 5000);
	} else {
		const int distance = getDistance2D(width / 2, height / 2, screen.x, screen.y);
		gain = boundRuleThree(127, 0, 700, distance);
	}
	volume = volume * gain / 127;
}

void Sound::playFlaSample(int32 index, int16 rate, int32 repeat, uint8 volumeLeft, uint8 volumeRight) {
	if (!_engine->_cfgfile.Sound) {
		return;
	}

	int channelIdx = getFreeSampleChannelIndex();
	if (channelIdx == -1) {
		warning("Failed to play fla sample for index: %i - no free channel", index);
		return;
	}

	uint8 *sampPtr = nullptr;
	const int32 sampSize = HQR::getAllocEntry(&sampPtr, Resources::HQR_FLASAMP_FILE, index);
	if (sampSize == 0) {
		warning("Failed to load %s", Resources::HQR_FLASAMP_FILE);
		return;
	}

	// Fix incorrect sample files first byte
	if (*sampPtr != 'C') {
		_engine->_text->_hasHiddenVox = *sampPtr != '\0';
		_engine->_text->_voxHiddenIndex++;
		*sampPtr = 'C';
	}

	Common::MemoryReadStream *stream = new Common::MemoryReadStream(sampPtr, sampSize, DisposeAfterUse::YES);
	Audio::SeekableAudioStream *audioStream = Audio::makeVOCStream(stream, Audio::FLAG_UNSIGNED, DisposeAfterUse::YES);
	if (playSample(channelIdx, index, audioStream, repeat, Resources::HQR_FLASAMP_FILE)) {
		setChannelRate(channelIdx, rate);
		setChannelBalance(channelIdx, volumeLeft, volumeRight);
	}
}

void Sound::mixSample(int32 index, uint16 pitchbend, int32 repeat, uint8 volumeLeft, uint8 volumeRight) {
	const int8 balance = ((int)volumeRight - volumeLeft) * 127 / 255;
	playEffect(index, pitchbend, repeat, 255, balance);
}

void Sound::mixSample(int32 index, uint16 pitchbend, int32 repeat, uint8 volume) {
	playEffect(index, pitchbend, repeat, volume, 0);
}

static Audio::SeekableAudioStream *makeSampleAudioStream(Common::SeekableReadStream *stream, const uint8 *data, uint32 size) {
	if (size >= 4 && READ_BE_UINT32(data) == MKTAG('R', 'I', 'F', 'F')) {
		return Audio::makeWAVStream(stream, DisposeAfterUse::YES);
	}
	return Audio::makeVOCStream(stream, Audio::FLAG_UNSIGNED, DisposeAfterUse::YES);
}

void Sound::mixSample3D(int32 index, uint16 pitchbend, int32 repeat, const IVec3 &pos, int32 actorIdx, uint8 volume, bool actorLoop) {
	playEffect(index, pitchbend, repeat, volume, 0, &pos, actorIdx, actorLoop);
}

void Sound::playEffect(int32 index, uint16 pitchbend, int32 repeat, uint8 volume, int8 balance, const IVec3 *pos, int32 actorIdx, bool actorLoop) {
	const bool lba2 = _engine->isLBA2();
	int32 randomPitch = 0;
	if (lba2) {
		volume = volume * CLIP<int32>(_parmSampleVolume, 0, 127) / 127;
		if (_parmSampleFrequence > 0) {
			pitchbend = _parmSampleFrequence;
		}
		randomPitch = _parmSampleDecalage;
		_parmSampleVolume = 127;
		_parmSampleFrequence = 0;
		_parmSampleDecalage = 0;
	}
	if (!_engine->_cfgfile.Sound || index < 0 || index >= NUM_SAMPLES) {
		return;
	}

	int channelIdx = getFreeSampleChannelIndex();
	if (channelIdx == -1) {
		warning("Failed to play sample for index: %i - no free channel", index);
		return;
	}

	uint8 *sampPtr = _engine->_resources->_samplesTable[index];
	uint32 sampSize = _engine->_resources->_samplesSizeTable[index];
	if (!sampPtr || sampSize == 0) {
		return;
	}
	if (randomPitch > 0) {
		pitchbend = CLIP<int32>(pitchbend + _engine->getRandomNumber(randomPitch) - randomPitch / 2, 1, 65535);
	}
	const uint8 baseVolume = volume;
	if (pos) {
		positionSample(*pos, volume, balance);
		// Script-started loops must survive until the actor moves into earshot.
		if (!volume && !(lba2 && repeat == 0 && actorIdx >= 0)) {
			return;
		}
	} else if (lba2 && _engine->_cfgfile.ReverseStereo) {
		balance = -balance;
	}

	Common::MemoryReadStream *stream = new Common::MemoryReadStream(sampPtr, sampSize, DisposeAfterUse::NO);
	Audio::SeekableAudioStream *audioStream = makeSampleAudioStream(stream, sampPtr, sampSize);
	const uint32 baseRate = audioStream ? audioStream->getRate() : 0;
	const uint32 rate = lba2 ? CLIP<int64>((int64(baseRate) * pitchbend) >> 12, 1, 131071) : 11025 + (pitchbend - 0x1000);
	const int32 soundId = actorLoop ? loopSoundId(actorIdx, index) : index;
	if (playSample(channelIdx, soundId, audioStream, repeat, Resources::HQR_SAMPLES_FILE, Audio::Mixer::kSFXSoundType, volume, balance)) {
		_samplesPlayingActors[channelIdx] = actorIdx;
		_sampleBaseRates[channelIdx] = baseRate;
		_sampleBaseVolumes[channelIdx] = baseVolume;
		setChannelRate(channelIdx, rate);
	}
}

void Sound::setSamplePitch(int32 index, uint16 pitch, int32 actorIdx) {
	const int32 channel = getSampleChannel(actorIdx != -1 ? loopSoundId(actorIdx, index) : index);
	if (channel >= 0 && _sampleBaseRates[channel]) {
		setChannelRate(channel, (uint64(_sampleBaseRates[channel]) * pitch) >> 12);
	}
}

void Sound::startActorLoop(int32 actorIdx, int32 index, int32 volume) {
	ActorStruct &actor = *_engine->_scene->getActor(actorIdx);
	if (actor.SampleAlways && loopSampleIndex(actor.SampleAlways) != index) {
		stopActorLoop(actorIdx);
	}
	if (index < 0 || index >= NUM_SAMPLES) {
		return;
	}
	if (!actor.SampleAlways) {
		actor.SampleAlways = 0x01000000 | (index << 8);
		actor.SampleVolume = CLIP<int32>(volume >= 0 ? volume : _parmSampleVolume, 0, 127);
		if (volume >= 0) {
			_parmSampleVolume = actor.SampleVolume;
		}
		mixSample3D(index, 0x1000, -1, actor.posObj(), actorIdx, 255, true);
	}
}

void Sound::stopActorLoop(int32 actorIdx) {
	ActorStruct &actor = *_engine->_scene->getActor(actorIdx);
	if (actor.SampleAlways) {
		stopSample(loopSoundId(actorIdx, loopSampleIndex(actor.SampleAlways)));
		actor.SampleAlways = 0;
	}
}

void Sound::stopActorSample(int32 actorIdx, int32 index) {
	const ActorStruct &actor = *_engine->_scene->getActor(actorIdx);
	if (actor.SampleAlways && loopSampleIndex(actor.SampleAlways) == index) {
		stopActorLoop(actorIdx);
	} else {
		stopSample(index);
	}
}

void Sound::updateActorSamples(int32 actorIdx) {
	const ActorStruct &actor = *_engine->_scene->getActor(actorIdx);
	const int32 index = loopSampleIndex(actor.SampleAlways);
	const int32 loopId = loopSoundId(actorIdx, index);
	if (actor.SampleAlways && !isSamplePlaying(loopId)) {
		const int32 volume = MIN<int32>(actor.SampleVolume, 127) * 255 / 127;
		mixSample3D(index, 0x1000, -1, actor.posObj(), actorIdx, volume, true);
	}
	for (int32 channel = 0; channel < NUM_CHANNELS; ++channel) {
		if (_samplesPlayingActors[channel] != actorIdx || !isChannelPlaying(channel)) {
			continue;
		}
		uint8 volume = _sampleBaseVolumes[channel];
		int8 balance = 0;
		positionSample(actor.posObj(), volume, balance);
		Audio::Mixer *mixer = _engine->_system->getMixer();
		const Audio::SoundHandle &handle = _samplesPlaying[channel];
		if (!volume && actor.SampleAlways && mixer->getSoundID(handle) == loopId) {
			mixer->stopHandle(handle);
			removeChannelWatch(channel);
			continue;
		}
		mixer->setChannelVolume(handle, volume);
		mixer->setChannelBalance(handle, balance);
	}
}

bool Sound::playVoxSample(const TextEntry *text) {
	if (!_engine->_cfgfile.Sound || text == nullptr) {
		return false;
	}
	if (_engine->isLBA2() && _engine->_system->getMixer()->isSoundTypeMuted(Audio::Mixer::kSpeechSoundType)) {
		return false;
	}

	int channelIdx = getFreeSampleChannelIndex();
	if (channelIdx == -1) {
		warning("Failed to play vox sample for index: %i - no free channel", text->index);
		return false;
	}

	if (_engine->isAndroid()) {
		Common::Path basename(Common::String::format("%s%03i", _engine->_text->_currentOggBaseFile.c_str(), text->index));
		Audio::SeekableAudioStream *audioStream = Audio::SeekableAudioStream::openStreamFile(basename);
		if (audioStream != nullptr) {
			return playSample(channelIdx, text->index, audioStream, 1, _engine->_text->_currentOggBaseFile.c_str(), Audio::Mixer::kSpeechSoundType);
		}
	}

	uint8 *sampPtr = nullptr;
	_engine->_text->_hasHiddenVox = false;
	int32 sampSize = HQR::getAllocVoxEntry(&sampPtr, _engine->_text->_currentVoxBankFile.c_str(), text->index, _engine->_text->_voxHiddenIndex);
	if (sampSize == 0) {
		if (ConfMan.hasKey("tts_narrator") && ConfMan.getBool("tts_narrator")) {
			Common::TextToSpeechManager *ttsMan = g_system->getTextToSpeechManager();
			if (ttsMan != nullptr) {
				ttsMan->stop();
				return ttsMan->say(text->string);
			}
		} else {
			debug(4, "TTS disabled");
		}
		warning("Failed to get vox sample for index: %i", text->index);
		return false;
	}

	const bool isWav = sampSize >= 4 && READ_BE_UINT32(sampPtr) == MKTAG('R', 'I', 'F', 'F');
	const bool wavWithContinuation = _engine->isLBA2() && sampSize >= 12 &&
		(READ_BE_UINT32(sampPtr) & 0x00ffffff) == MKTAG(0, 'I', 'F', 'F') &&
		READ_BE_UINT32(sampPtr + 8) == MKTAG('W', 'A', 'V', 'E');
	if (!isWav && (wavWithContinuation || *sampPtr != 'C')) {
		_engine->_text->_hasHiddenVox = *sampPtr != '\0';
		_engine->_text->_voxHiddenIndex++;
		*sampPtr = wavWithContinuation ? 'R' : 'C';
	}
	Common::MemoryReadStream *stream = new Common::MemoryReadStream(sampPtr, sampSize, DisposeAfterUse::YES);
	Audio::SeekableAudioStream *audioStream = makeSampleAudioStream(stream, sampPtr, sampSize);
	const int sample = _engine->isLBA2() ? (int)Samples::Lba2Speech : text->index;
	_samplesPlayingActors[channelIdx] = -1;
	return playSample(channelIdx, sample, audioStream, 1, _engine->_text->_currentVoxBankFile.c_str(), Audio::Mixer::kSpeechSoundType);
}

bool Sound::playSample(int32 channelIdx, int32 index, Audio::SeekableAudioStream *audioStream, int32 loop, const char *name, Audio::Mixer::SoundType soundType, uint8 volume, int8 balance) {
	if (audioStream == nullptr) {
		warning("Failed to create audio stream for %s: %i", name, index);
		return false;
	}

	// infinite loop
	if (loop == -1) {
		loop = 0;
	}
	Audio::AudioStream *loopStream = Audio::makeLoopingAudioStream(audioStream, loop);
	Audio::SoundHandle *handle = &_samplesPlaying[channelIdx];
	_engine->_system->getMixer()->playStream(soundType, handle, loopStream, index, volume, balance);
	return _engine->isLBA1() || _engine->_system->getMixer()->isSoundHandleActive(*handle);
}

void Sound::resumeSamples() {
	if (!_engine->_cfgfile.Sound) {
		return;
	}
	_engine->_system->getMixer()->pauseAll(false);
}

void Sound::pauseSamples() {
	if (!_engine->_cfgfile.Sound) {
		return;
	}
	_engine->_system->getMixer()->pauseAll(true);
}

void Sound::stopSamples() { // HQ_StopSample
	if (!_engine->_cfgfile.Sound) {
		return;
	}

	for (int channelIdx = 0; channelIdx < NUM_CHANNELS; channelIdx++) {
		_engine->_system->getMixer()->stopHandle(_samplesPlaying[channelIdx]);
	}
	memset(_samplesPlayingActors, -1, sizeof(_samplesPlayingActors));
}

int32 Sound::getSampleChannel(int32 index) {
	for (int32 channelIdx = 0; channelIdx < NUM_CHANNELS; channelIdx++) {
		if (_engine->_system->getMixer()->getSoundID(_samplesPlaying[channelIdx]) == index) {
			return channelIdx;
		}
	}
	return -1;
}

void Sound::removeChannelWatch(int32 channelIdx) {
	_samplesPlayingActors[channelIdx] = -1;
}

void Sound::stopSample(int32 index) {
	if (!_engine->_cfgfile.Sound) {
		return;
	}
	const int32 channelIdx = getSampleChannel(index);
	if (channelIdx != -1) {
		_engine->_system->getMixer()->stopID(index);
		removeChannelWatch(channelIdx);
	}
}

bool Sound::isChannelPlaying(int32 channelIdx) {
	if (channelIdx >= 0 && channelIdx < ARRAYSIZE(_samplesPlaying)) {
		if (_engine->_system->getMixer()->isSoundHandleActive(_samplesPlaying[channelIdx])) {
			return true;
		}
		removeChannelWatch(channelIdx);
	}
	return false;
}

int32 Sound::isSamplePlaying(int32 index) {
	const int32 channelIdx = getSampleChannel(index);
	return isChannelPlaying(channelIdx);
}

int32 Sound::getFreeSampleChannelIndex() {
	for (int channelIdx = 0; channelIdx < NUM_CHANNELS; channelIdx++) {
		if (!_engine->_system->getMixer()->isSoundHandleActive(_samplesPlaying[channelIdx])) {
			return channelIdx;
		}
	}
	return -1;
}

} // namespace TwinE

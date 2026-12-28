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

#include "audio/audiostream.h"
#include "audio/decoders/wave.h"

#include "backends/audiocd/audiocd.h"

#include "common/debug.h"
#include "common/file.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "magicturn/detection.h"
#include "magicturn/soundmanager.h"
#include "magicturn/world.h"

namespace MagicTurn {

SoundManager::SoundManager(World &world, Audio::Mixer &mixer) : _world(world), _mixer(mixer), _lipSyncInterval(1) {
	loadLipSync();
}

SoundManager::~SoundManager() {
	stopAllSounds();
	stopMusic();
}

void SoundManager::loadLipSync() {
	const uint kSampleRate = 22050;
	const uint kEntrySize = 6;
	Common::File file;
	if (!file.open("voices.dat"))
		error("Could not open voices.dat");

	const uint32 count = file.readUint32LE();
	if (count > file.size() / kEntrySize)
		error("Invalid voice count in voices.dat: %d", count);
	_lipSync.resize(count);
	_lipSyncInterval = MAX<uint>(file.readUint32LE() * 1000 / kSampleRate, 1);
	for (LipSync &lipSync : _lipSync)
		lipSync.voice = file.readUint16LE();
	Common::Array<uint32> offsets(count);
	for (uint32 &offset : offsets)
		offset = file.readUint32LE();
	for (uint i = 0; i < count; i++) {
		file.seek(offsets[i]);
		Common::Array<byte> &shapes = _lipSync[i].shapes;
		shapes.resize(file.readUint16LE());
		if (file.read(shapes.data(), shapes.size()) != shapes.size())
			error("voices.dat is too short");
	}
}

int SoundManager::findSound(int object, int channel) const {
	for (uint i = 0; i < _sounds.size(); i++) {
		if (_sounds[i].object == object && _sounds[i].channel == channel)
			return i;
	}
	return -1;
}

int SoundManager::allocateChannel(int object) {
	for (int channel = 0; channel < kChannelsPerObject; channel++) {
		if (findSound(object, channel) < 0)
			return channel;
	}
	// Replace a sound effect rather than a voice
	const int channel = _sounds[findSound(object, 0)].type == kSoundTypeEffect ? 0 : 1;
	removeSound(findSound(object, channel));
	return channel;
}

void SoundManager::removeSound(uint index) {
	_mixer.stopHandle(_sounds[index].handle);
	_sounds.remove_at(index);
}

void SoundManager::playSound(int number, int object, SoundType type, float minDistance, float maxDistance) {
	Sound sound;
	sound.object = object;
	sound.channel = allocateChannel(object);
	sound.number = number;
	sound.type = type;
	sound.minDistance = minDistance;
	sound.maxDistance = maxDistance;

	const Common::Path filename(Common::String::format(type == kSoundTypeVoice ? "voices/%04d.wav" : "sounds/a%03d.wav", number));
	debugC(kDebugSound, "Playing sound %s for object %d", filename.toString().c_str(), object);
	Common::SeekableReadStream *file = SearchMan.createReadStreamForMember(filename);
	if (!file) {
		warning("Could not open %s", filename.toString().c_str());
		return;
	}
	Audio::AudioStream *stream = Audio::makeWAVStream(file, DisposeAfterUse::YES);
	if (!stream) {
		warning("Could not decode %s", filename.toString().c_str());
		return;
	}

	byte volume;
	int8 balance;
	computeVolume(sound, volume, balance);
	const Audio::Mixer::SoundType mixerType = type == kSoundTypeVoice ? Audio::Mixer::kSpeechSoundType : Audio::Mixer::kSFXSoundType;
	_mixer.playStream(mixerType, &sound.handle, stream, -1, volume, balance);
	_sounds.push_back(sound);
}

bool SoundManager::isSpeaking(int object) const {
	for (const Sound &sound : _sounds) {
		if (sound.object == object && sound.type == kSoundTypeVoice)
			return true;
	}
	return false;
}

void SoundManager::stopSounds(int object) {
	for (uint i = _sounds.size(); i-- > 0;) {
		if (_sounds[i].object == object)
			removeSound(i);
	}
}

void SoundManager::stopAllSounds() {
	while (!_sounds.empty())
		removeSound(_sounds.size() - 1);
}

void SoundManager::update() {
	for (uint i = _sounds.size(); i-- > 0;) {
		if (!_mixer.isSoundHandleActive(_sounds[i].handle)) {
			removeSound(i);
			continue;
		}
		byte volume;
		int8 balance;
		computeVolume(_sounds[i], volume, balance);
		_mixer.setChannelVolume(_sounds[i].handle, volume);
		_mixer.setChannelBalance(_sounds[i].handle, balance);
		if (_sounds[i].type == kSoundTypeVoice)
			updateLipSync(_sounds[i]);
	}
}

// As in DirectSound, the volume is halved each time the distance doubles
void SoundManager::computeVolume(const Sound &sound, byte &volume, int8 &balance) const {
	const Object &camera = *_world.getObject(World::kCamera);
	Math::Vector3d direction = _world.getObject(sound.object)->position - camera.position;
	const float distance = direction.getMagnitude();
	direction.normalize();
	const float attenuation = distance > sound.maxDistance ? 0.0f : CLIP(sound.minDistance / MAX(distance, 1.0f), 0.0f, 1.0f);
	volume = (byte)(attenuation * Audio::Mixer::kMaxChannelVolume);
	balance = (int8)(camera.right.dotProduct(direction) * 127.0f);
}

void SoundManager::updateLipSync(const Sound &sound) {
	for (const LipSync &lipSync : _lipSync) {
		if (lipSync.voice != sound.number || lipSync.shapes.empty())
			continue;
		const uint index = _mixer.getSoundElapsedTime(sound.handle) / _lipSyncInterval;
		_world.getObject(sound.object)->mouth = lipSync.shapes[MIN(index, lipSync.shapes.size() - 1)];
		return;
	}
}

void SoundManager::playMusic(int track) {
	debugC(kDebugSound, "Playing CD track %d", track);
	// The first track of the disc contains the data
	g_system->getAudioCDManager()->play(track - 1, 1, 0, 0);
}

void SoundManager::stopMusic() {
	g_system->getAudioCDManager()->stop();
}

bool SoundManager::isMusicPlaying() const {
	return g_system->getAudioCDManager()->isPlaying();
}

} // End of namespace MagicTurn

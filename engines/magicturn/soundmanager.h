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

#ifndef MAGICTURN_SOUNDMANAGER_H
#define MAGICTURN_SOUNDMANAGER_H

#include "audio/mixer.h"

#include "common/array.h"

namespace MagicTurn {

class World;

/** Plays the music, and the voices and the sound effects of the objects */
class SoundManager {
public:
	enum SoundType {
		kSoundTypeVoice = 0,
		kSoundTypeEffect = 1
	};

	SoundManager(World &world, Audio::Mixer &mixer);
	~SoundManager();

	/**
	 * Play a sound at the position of an object
	 *
	 * @param minDistance	the volume is at its maximum up to this distance
	 * @param maxDistance	the sound can not be heard beyond this distance
	 */
	void playSound(int number, int object, SoundType type, float minDistance, float maxDistance);
	bool isSpeaking(int object) const;
	void stopSounds(int object);
	void stopAllSounds();

	void playMusic(int track);
	void stopMusic();
	bool isMusicPlaying() const;

	/** Update the volume and the balance of the sounds, and the mouths of the characters */
	void update();

private:
	enum {
		kChannelsPerObject = 2
	};

	struct Sound {
		int object;
		int channel;
		int number;
		SoundType type;
		float minDistance;
		float maxDistance;
		Audio::SoundHandle handle;
	};

	/** The mouth shapes of a voice, at regular intervals */
	struct LipSync {
		uint16 voice;
		Common::Array<byte> shapes;
	};

	void loadLipSync();
	void updateLipSync(const Sound &sound);
	void computeVolume(const Sound &sound, byte &volume, int8 &balance) const;
	int allocateChannel(int object);
	int findSound(int object, int channel) const;
	void removeSound(uint index);

	World &_world;
	Audio::Mixer &_mixer;
	Common::Array<Sound> _sounds;
	Common::Array<LipSync> _lipSync;
	uint _lipSyncInterval; // In milliseconds
};

} // End of namespace MagicTurn

#endif // MAGICTURN_SOUNDMANAGER_H

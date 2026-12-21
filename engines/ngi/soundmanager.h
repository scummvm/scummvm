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

#ifndef NGI_SOUNDMANAGER_H
#define NGI_SOUNDMANAGER_H

#include "common/array.h"

namespace NGI {

class Sound;

/** CSoundManager (NGIEngine::_soundManager): the sounds of XML projects by id, owned by it */
class SoundManager {
public:
	~SoundManager();
	/** false: the id is known already, the sound was deleted */
	bool addSound(Sound *sound);
	void removeSound(Sound *sound);

	/** the sounds in the order of their ids (the debug tools list them) */
	const Common::Array<Sound *> &getSounds() const { return _sounds; }
	/** the sound of the id (CSoundManager +8 is a map by id): null for an unknown one */
	Sound *getSound(int id) const;
	/** CSoundManager::Play (1253E8): CSound::Play of the sound, nothing for an unknown id */
	void play(int soundId, int loop, float volume, float pan, int creator);
	/** CSoundManager::PlayInScene (125428): CSound::Play for the scene */
	void playInScene(int sceneId, int soundId, int loop, float volume, float pan, int creator);
	/** CSoundManager::IsPlayed (12519E): runs or is paused, in the scene if given */
	bool isPlayed(int soundId, int sceneId) const;
	/** CSoundManager::IsPaused (1251D0) */
	bool isPaused(int soundId, int sceneId) const;
	/** CSoundManager::GetCurrentMusId (124F14): the playing music of the lowest id, or 0 */
	int getCurrentMusId() const;
	/** CSoundManager::Stop (125202), Pause (12522C), Resume (125256) */
	void stop(int soundId);
	void pause(int soundId);
	void resume(int soundId);
	/** CSoundManager::Update (124EA2): CSound::Update of every sound */
	void update();
	/** CSoundManager::PauseAll */
	void pauseAll();
	/** CSoundManager::PauseAllSounds (124F6E): non-music (flag 2), looped only with includeLooped */
	void pauseAllSounds(bool includeLooped);
	void resumeAll();
	void pauseInScene(int sceneId);
	void resumeInScene(int sceneId);
	void resumeMusicInScene(int sceneId);
	void stopInScene(int sceneId);
	void stopAll();
	void stopByCreator(int creator);
	/** CSoundManager::StopAllSoundsByFlag: the sounds whose flags equal `flags` */
	void stopAllSoundsByFlag(int flags);
	/** CSoundManager::Attenuate (12513C): the sounds that play get the volume of the settings again */
	void attenuate();
	/** CSoundManager::AttenuateByFlag (125116) */
	void attenuateByFlag(int flags);

private:
	Common::Array<Sound *> _sounds; // +8: the map by id, kept in id order
};

} // End of namespace NGI

#endif // NGI_SOUNDMANAGER_H

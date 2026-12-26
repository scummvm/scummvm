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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_SOUND_H
#define CBLOOD_SOUND_H

#include "audio/mixer.h"
#include "common/ptr.h"

namespace YM2149 {
class YM2149;
}

namespace CBlood {

class Resources;
class SoundStream;

class Sound {
public:
	enum Phrase {
		kGalaxyMapActivated,
		kDestroyPlanetActivated,
		kLandingActivated,
		kDisintegrateActivated,
		kTeleportActivated,
		kVisionPlanet,
		kVisionSpaceActivated,
		kUpcomActivated,
		kVisionOorxx,
		kHyperspaceActivated,
		kHyperspaceArrival,
		kPhraseCount
	};

	Sound(Audio::Mixer &mixer, Resources &resources);
	~Sound();

	bool setupTitleMusic();
	bool loadSpeech();
	void startSpeech(Phrase phrase);

	void startFlightCollision();
	void setFlightCrash();
	void resetFlightPsg();
	void setFlightIdle();
	void writeFlightPsg(const byte *pairs);

	bool startAlienWord(byte token, byte timerData);
	void stopTitleMusic();
	bool isPlaying();

private:
	void playStream();

	Audio::Mixer &_mixer;
	Resources &_resources;
	Common::ScopedPtr<YM2149::YM2149> _ym;
	Common::ScopedPtr<SoundStream> _stream;
	Audio::SoundHandle _handle;
};

} // namespace CBlood

#endif

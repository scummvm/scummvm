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

#include "audio/ym2149.h"
#include "cblood/atari_layout.h"
#include "cblood/resources.h"
#include "cblood/sound.h"
#include "cblood/sound_stream.h"
#include "common/textconsole.h"

namespace CBlood {

Sound::Sound(Audio::Mixer &mixer, Resources &resources)
	: _mixer(mixer), _resources(resources), _ym(YM2149::Config::create()) {
	if (!_ym || !_ym->init())
		error("CBlood: unable to initialize YM2149");

	_stream.reset(new SoundStream(resources, *_ym, mixer));
}

Sound::~Sound() {
	stopTitleMusic();
}

bool Sound::setupTitleMusic() {
	_mixer.stopHandle(_handle);

	if (!_resources.loadMusic())
		return false;

	_stream->startTitleMusic();
	playStream();
	return true;
}

bool Sound::loadSpeech() {
	return _resources.loadSpeech();
}

bool Sound::isPlaying() {
	return _stream->isPlaying();
}

void Sound::playStream() {
	_mixer.playStream(_stream->mixerType(), &_handle, _stream.get(), -1,
			Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
}

void Sound::startSpeech(Phrase phrase) {
	static const uint32 starts[] = {
		Atari::kGalaxyMapActivated,
		Atari::kDestroyPlanetActivated,
		Atari::kLandingActivated,
		Atari::kDisintegrateActivated,
		Atari::kTeleportActivated,
		Atari::kVisionPlanet,
		Atari::kVisionSpaceActivated,
		Atari::kUpcomActivated,
		Atari::kVisionOorxx,
		Atari::kHyperspaceActivated,
		Atari::kHyperspaceArrival
	};
	static_assert(ARRAYSIZE(starts) == kPhraseCount, "Missing speech address");
	assert((uint)phrase < kPhraseCount);

	_mixer.stopHandle(_handle);
	_stream->startSpeech(starts[phrase]);
	playStream();
}

void Sound::startFlightCollision() {
	_mixer.stopHandle(_handle);
	_stream->startFlightCollision();
	playStream();
}

void Sound::setFlightCrash() {
	_stream->setFlightCrash();
}

void Sound::resetFlightPsg() {
	_stream->resetFlightPsg();
}

void Sound::setFlightIdle() {
	const bool started = _stream->setFlightIdle();

	if (started)
		_mixer.stopHandle(_handle);

	if (!_stream->endOfData() && (started || !_mixer.isSoundHandleActive(_handle)))
		playStream();
}

void Sound::writeFlightPsg(const byte *pairs) {
	_stream->writeFlightPsg(pairs);
}

bool Sound::startAlienWord(byte token, byte timerData) {
	AlienWord word;
	if (!word.decode(_resources, token))
		return false;

	_mixer.stopHandle(_handle);
	_stream->startAlienWord(word, timerData);
	playStream();
	return true;
}

void Sound::stopTitleMusic() {
	_mixer.stopHandle(_handle);
	_stream->stop();
}

} // namespace CBlood

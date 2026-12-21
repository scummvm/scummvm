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

#include "ngi/ngi.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/anigames/ambient.h"
#include "ngi/adv/anigames/sound.h"

namespace NGI {

namespace AniGames {

namespace {

// the sets of the environments (46D7F8, 32 bytes each): sound gap in ms, music, sounds
struct AmbientSet {
	int _minDelay;
	int _maxDelay;
	int _music;
	int _count;
	int _sounds[4];
};

const AmbientSet kAmbientSets[AmbientMusic::kEnvironmentCount] = {
	{ 2000, 5000, 6, 4, { 7, 8, 9, 10 } },
	{ 2000, 5000, 1, 4, { 2, 3, 4, 5 } },
	{ 2000, 5000, 11, 3, { 12, 13, 14, -1 } },
	{ 0, 0, 15, 0, { -1, -1, -1, 0 } }
};

} // End of anonymous namespace

// AmbientPanel_ctor (414C80)
AmbientPanel::AmbientPanel(SoundBank *sounds, const HiResTimer *clock, int environment) : _sounds(sounds), _clock(clock), _environment(environment) {
	_sounds->setSoundVolume(kAmbientSets[_environment]._music, 0.0f);
}

double AmbientPanel::fadeTime() const {
	return static_cast<double>(static_cast<int64>(_clock->ticks() - _fadeStamp)) / _fadeLength * _clock->scale();
}

// AmbientPanel_show (414D20)
void AmbientPanel::show() {
	_state = kFadeIn;
	_fadeStamp = _clock->ticks();
}

// AmbientPanel_hide (414D40)
void AmbientPanel::hide(bool stop) {
	if (_state != kStopped)
		_state = kFadeOut;

	_fadeStamp = _clock->ticks();

	if (stop) {
		_state = kStopped;
		_sounds->stop(kAmbientSets[_environment]._music);
	}
}

// AmbientPanel_tick (414D90)
void AmbientPanel::tick() {
	const AmbientSet &set = kAmbientSets[_environment];

	switch (_state) {
	case kFadeIn: {
		const double fade = fadeTime();

		if (fade <= 1.0) {
			_sounds->setSoundVolume(set._music, static_cast<float>(fade));
		} else {
			_state = kPlaying;
			_soundStamp = _clock->ticks();
			_sounds->setSoundVolume(set._music, 1.0f);
		}

		_sounds->loop(set._music);
		break;
	}

	case kFadeOut: {
		const double fade = fadeTime();

		if (fade > 1.0) {
			_state = kStopped;
			_soundStamp = _clock->ticks();
			_sounds->stop(set._music);

			return;
		}

		_sounds->setSoundVolume(set._music, static_cast<float>(1.0 - fade));
		_sounds->loop(set._music);
		break;
	}

	case kPlaying: {
		const double seconds = static_cast<double>(static_cast<int64>(_clock->ticks() - _soundStamp)) * _clock->scale();

		if (set._count > 0 && seconds >= _soundDelay) {
			_sounds->play(set._sounds[Barmalei::randomNumber() % set._count], true);
			_soundDelay = static_cast<float>((set._minDelay + Barmalei::randomNumber() % (set._maxDelay - set._minDelay)) * 0.001);
			_soundStamp = _clock->ticks();
		}

		break;
	}

	default:
		break;
	}
}

// AmbientMusic_ctor (4139C0): the panels are made for the environments 3, 2, 0, 1
AmbientMusic::AmbientMusic(SoundBank *sounds, const HiResTimer *clock) {
	const int order[kEnvironmentCount] = { 3, 2, 0, 1 };

	for (int i = 0; i < kEnvironmentCount; i++)
		_panels[order[i]].reset(new AmbientPanel(sounds, clock, order[i]));
}

// the original makes a null panel for an environment that is not there and crashes
AmbientPanel *AmbientMusic::panel(int environment) const {
	if (environment < 0 || environment >= kEnvironmentCount)
		return nullptr;

	return _panels[environment].get();
}

// AmbientMusic_switch (413DF0)
void AmbientMusic::switchTo(int environment, bool stop) {
	if (_environment != kNoEnvironment && panel(_environment))
		panel(_environment)->hide(stop);

	if (environment != kNoEnvironment && panel(environment)) {
		panel(environment)->show();
		_environment = environment;
	}
}

// AmbientMusic_hide (413EF0)
void AmbientMusic::hide(bool stop) {
	if (_environment != kNoEnvironment && panel(_environment))
		panel(_environment)->hide(stop);
}

// AmbientMusic_refresh (414000)
void AmbientMusic::refresh() {
	const int environment = _environment;

	if (environment == kNoEnvironment || !panel(environment))
		return;

	panel(environment)->hide(false);
	panel(environment)->show();
	_environment = environment;
}

// AmbientMusic_update (414110)
void AmbientMusic::tick() {
	for (int i = 0; i < kEnvironmentCount; i++)
		_panels[i]->tick();
}

} // End of namespace AniGames

} // End of namespace NGI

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

#ifndef NGI_ANIGAMES_AMBIENT_H
#define NGI_ANIGAMES_AMBIENT_H

#include "common/ptr.h"
#include "common/scummsys.h"

#include "ngi/adv/anigames/timer.h"

namespace NGI {

namespace AniGames {

class SoundBank;

/** AmbientPanel (0x40 bytes, ctor 414C80): the music and the random sounds of an environment */
class AmbientPanel {
public:
	/** +60: the music fades in, fades out, plays with its sounds, or is stopped */
	enum State {
		kFadeIn = 0,
		kFadeOut = 1,
		kPlaying = 2,
		kStopped = 3
	};

	AmbientPanel(SoundBank *sounds, const HiResTimer *clock, int environment);

	/** AmbientPanel_show (414D20) */
	void show();
	/** AmbientPanel_hide (414D40): the music fades out, or stops at once */
	void hide(bool stop);
	/** AmbientPanel_tick (414D90) */
	void tick();

	State state() const { return _state; }
	int environment() const { return _environment; }
	/** +24: the seconds until the next random sound */
	float soundDelay() const { return _soundDelay; }

private:
	/** The seconds of the fade since it started, as the length of the fade (+48) is one second */
	double fadeTime() const;

	SoundBank *_sounds;
	const HiResTimer *_clock;
	/** +16: the ticks of the last random sound */
	uint64 _soundStamp = 0;
	float _soundDelay = 1.0f;
	/** +40: the ticks of the start of the fade */
	uint64 _fadeStamp = 0;
	float _fadeLength = 1.0f;
	int _environment;
	State _state = kStopped;
};

/** AmbientMusic (0x14 bytes, ctor 4139C0): the panels of the four environments of the map */
class AmbientMusic {
public:
	enum {
		kEnvironmentCount = 4,
		/** +16 while no environment has the music */
		kNoEnvironment = 5
	};

	AmbientMusic(SoundBank *sounds, const HiResTimer *clock);

	/** AmbientMusic_switch (413DF0): the music of the old environment fades out, the new one in */
	void switchTo(int environment, bool stop);
	/** AmbientMusic_hide (413EF0) */
	void hide(bool stop);
	/** AmbientMusic_refresh (414000): the music of the environment starts again */
	void refresh();
	/** AmbientMusic_update (414110): the panels work in the order of their environments */
	void tick();

	int environment() const { return _environment; }
	AmbientPanel *panel(int environment) const;

private:
	Common::ScopedPtr<AmbientPanel> _panels[kEnvironmentCount];
	int _environment = kNoEnvironment;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

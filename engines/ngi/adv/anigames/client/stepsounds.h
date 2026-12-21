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

#ifndef NGI_ANIGAMES_CLIENT_STEPSOUNDS_H
#define NGI_ANIGAMES_CLIENT_STEPSOUNDS_H

#include "common/ptr.h"

#include "ngi/adv/anigames/interface.h"

namespace NGI {

namespace AniGames {

/** The sounds of steps, jumps and leopards that a message of an animation asks for (0x28 bytes) */
class StepSounds {
public:
	enum {
		kCount = 9
	};

	/** StepSounds_ctor (100059E0): the waves are loaded by name */
	explicit StepSounds(IGameServer *server);

	/** StepSounds_getByMessage (10005B90): null when the sounds are off or the message has none */
	ISound *byMessage(int id) const;
	/** The byte at +36: the outro of the leopards switches the steps off */
	void setLoaded(bool loaded) { _loaded = loaded; }
	bool loaded() const { return _loaded; }

private:
	Common::ScopedPtr<ISound> _sounds[kCount];
	bool _loaded;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

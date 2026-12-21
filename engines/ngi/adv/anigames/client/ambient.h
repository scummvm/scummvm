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


#ifndef NGI_ANIGAMES_CLIENT_AMBIENT_H
#define NGI_ANIGAMES_CLIENT_AMBIENT_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"

#include "ngi/adv/anigames/interface.h"

namespace NGI {

namespace AniGames {

/** AmbientSounds (0x214 bytes, 10005410): waves that play at random times, a countdown in frames */
class AmbientSounds {
public:
	enum {
		kMaxSounds = 128
	};

	explicit AmbientSounds(IGameServer *server) : _server(server) {}

	/** AmbientSounds_add (10005580) */
	void add(const Common::String &name);
	/** AmbientSounds_clear (10005530): the sounds go, the interval stays */
	void clear() { _sounds.clear(); }
	/** AmbientSounds_setInterval (10005490) */
	void setInterval(int minimum, int maximum);
	void enable(bool enabled) { _enabled = enabled; }
	/** AmbientSounds_pulse (100054C0) */
	void pulse();

	uint size() const { return _sounds.size(); }

private:
	IGameServer *_server;
	/** +0 */
	int _countdown = 1;
	/** +8 and +12 */
	int _minimum = 0;
	int _maximum = 1;
	bool _enabled = false;
	Common::Array<Common::SharedPtr<ISound> > _sounds;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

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

#ifndef NGI_MDREAM_DISPATCH_IF_H
#define NGI_MDREAM_DISPATCH_IF_H

#include "ngi/messages.h"

namespace NGI {

namespace Mdream {

/** msg_tickTimersAndSounds (401FC0): the first step of the dispatcher, for every message */
bool tickTimersAndSounds(Message *msg);

/** msg_dispatch (41D4E0): the message goes to the dispatcher, true if handled, freed if owned */
inline int dispatch(Message *msg, bool ownsMsg) {
	tickTimersAndSounds(msg);

	if (ownsMsg)
		delete msg;

	return 0;
}

} // End of namespace Mdream

} // End of namespace NGI

#endif

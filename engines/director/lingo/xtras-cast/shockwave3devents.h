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
#ifndef DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DEVENTS_H
#define DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DEVENTS_H

#include "director/w3d/w3d.h"
#include "director/lingo/lingo.h"

namespace Director {

// A handler which is called for an event of a world
struct W3DEventHandler {
	Common::String event;
	Common::String handler;
	Datum script;		// The script instance, for others a handler of a movie script is called
	Common::SharedPtr<W3DItem> node;	// Only events of this model, nullptr for all
	bool isActive = true;

	// timeMS, in milliseconds
	uint32 start = 0;
	uint32 period = 0;
	uint32 repetitions = 0;	// 0 does not end
	uint32 count = 0;		// How often it was called
};

namespace W3DEvents {

// registerForEvent() and registerScript(), the arguments are the event, the
// handler, the script instance, and others which depend on the event
bool add(W3DWorld &world, const Common::SharedPtr<W3DItem> &node, const Common::Array<Datum> &args);
void removeAll(W3DWorld &world);
// Returns false if there is no handler for it
bool send(W3DWorld &world, const Common::String &event);
// Calls the handlers for motions which started or ended, and for the time
void run(W3DWorld &world);

} // End of namespace W3DEvents

} // End of namespace Director

#endif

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

#include "common/debug.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/mdream/dispatcher.h"

namespace NGI {

namespace Mdream {

// MSG_SET_Z_300 (42716B)
void Dispatcher::onSetZ300(Message *msg) {
	static bool warned = false;

	if (!warned)
		warning("STUB/untested: Dispatcher::onSetZ300");

	warned = true;
}

// MSG_TRY_RIGHT (4267B4)
void Dispatcher::onTryRight(Message *msg) {
	static bool warned = false;

	if (!warned)
		warning("STUB/untested: Dispatcher::onTryRight");

	warned = true;
}

// MSG_ENTER_COTTAGE (428B0A)
void Dispatcher::onEnterCottage(Message *msg) {
	static bool warned = false;

	if (!warned)
		warning("STUB/untested: Dispatcher::onEnterCottage");

	warned = true;
}

// MSG_CHECK_NOW (428AF3)
void Dispatcher::onCheckNow(Message *msg) {
	static bool warned = false;

	if (!warned)
		warning("STUB/untested: Dispatcher::onCheckNow");

	warned = true;
}

// the self test of the kinds of this part, the game data of the exe of 1999
bool selfTestCzechA() {
	int failures = 0;

	debug("DT czech a: %d failures", failures);

	return failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI

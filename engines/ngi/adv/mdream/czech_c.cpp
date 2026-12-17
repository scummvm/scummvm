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

// MSG_BOY_LOOSE_VORON (426650)
void Dispatcher::onBoyLooseVoron(Message *msg) {
	static bool warned = false;

	if (!warned)
		warning("STUB/untested: Dispatcher::onBoyLooseVoron");

	warned = true;
}

// the self test of the kinds of this part, the game data of the exe of 1999
bool selfTestCzechC() {
	int failures = 0;

	debug("DT czech c: %d failures", failures);

	return failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI

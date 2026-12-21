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

#include "common/scummsys.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

MessageQueueCallback g_finishCallback = nullptr; // the callback slot 495CB0

} // End of anonymous namespace

// messageQueue_setFinishCallback (43ABE0)
void messageQueue_setFinishCallback(MessageQueueCallback callback) {
	g_finishCallback = callback;
}

// MessageQueue_next (4289B0)
void messageQueueCallback1(MessageQueue *queue, int par) {
	if (g_finishCallback)
		g_finishCallback(queue, par);
}

} // End of namespace Dobrynya

} // End of namespace NGI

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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/debug-channels.h"
#include "common/str.h"
#include "common/tokenizer.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"

namespace NGI {

static uint32 g_updates = 0;
static uint32 g_freezeAfter = 0;

bool determinismActive() {
	return DebugMan.isDebugChannelEnabled(kDebugNoRandom);
}

void determinismStart() {
	g_ngi->_rnd.setSeed(0x4E4749);
	g_ngi->_mouseScreenPos = Common::Point(400, 300);
	g_updates = 0;
	g_freezeAfter = 0;
	if (!ConfMan.hasKey("start_movie"))
		return;
	Common::StringTokenizer actions(ConfMan.get("start_movie"), ";");
	while (!actions.empty()) {
		const Common::String action = actions.nextToken();
		if (action.hasPrefix("freeze="))
			g_freezeAfter = atoi(action.c_str() + 7);
	}
	if (g_freezeAfter)
		debug("NGI: noRandom, the updates stop after %u", g_freezeAfter);
}

bool determinismAllowUpdate() {
	if (g_freezeAfter && g_updates >= g_freezeAfter)
		return false;
	++g_updates;
	return true;
}

} // End of namespace NGI

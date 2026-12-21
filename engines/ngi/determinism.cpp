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

#include "common/array.h"
#include "common/compression/deflate.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/debug-channels.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/str.h"
#include "common/system.h"
#include "common/tokenizer.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/determinism.h"

namespace NGI {

static const uint32 kSeed = 0x4E4749;
static uint32 g_updates = 0;
static uint32 g_freezeAfter = 0;
// shot=N,M: screenshots after the N-th update (noRandom); shotms=N,M: N ms after the loop starts
static Common::Array<uint32> &shotUpdates() {
	static Common::Array<uint32> list;
	return list;
}
static Common::Array<uint32> &shotTimes() {
	static Common::Array<uint32> list;
	return list;
}
static uint32 g_nextShotUpdate = 0;
static uint32 g_nextShotTime = 0;
static uint32 g_shotStart = 0;
static bool g_shotQuit = false;
static bool g_shotSave = false;
static bool g_shotNext = false;
// gmmload=MS:FILE: at MS the save file is loaded as the global main menu does
static int32 g_gmmLoadAt = -1;
static Common::String &gmmLoadFile() {
	static Common::String file;
	return file;
}

static void parseList(const Common::String &list, Common::Array<uint32> &out) {
	Common::StringTokenizer tokens(list, ",");
	while (!tokens.empty())
		out.push_back(atoi(tokens.nextToken().c_str()));
}

bool determinismActive() {
	return DebugMan.isDebugChannelEnabled(kDebugNoRandom);
}

void determinismSeed() {
	g_ngi->_rnd.setSeed(kSeed);
}

void determinismStart() {
	determinismSeed();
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

void testShotsStart() {
	shotUpdates().clear();
	shotTimes().clear();
	g_nextShotUpdate = g_nextShotTime = 0;
	g_shotQuit = false;
	g_shotSave = false;
	g_shotNext = false;
	g_shotStart = g_system->getMillis();
	g_gmmLoadAt = -1;
	if (!ConfMan.hasKey("start_movie"))
		return;
	Common::StringTokenizer actions(ConfMan.get("start_movie"), ";");
	while (!actions.empty()) {
		const Common::String action = actions.nextToken();
		if (action.hasPrefix("shot="))
			parseList(action.substr(5), shotUpdates());
		else if (action.hasPrefix("shotms="))
			parseList(action.substr(7), shotTimes());
		else if (action.hasPrefix("gmmload=")) {
			g_gmmLoadAt = atoi(action.c_str() + 8);
			const int colon = action.findFirstOf(':');
			gmmLoadFile() = colon == (int)Common::String::npos ? Common::String() : action.substr(colon + 1);
		} else if (action == "shotquit")
			g_shotQuit = true;
		else if (action == "savequit")
			g_shotQuit = g_shotSave = true;
	}
}

void testShotsCheck() {
	if (g_gmmLoadAt >= 0 && g_system->getMillis() >= static_cast<uint32>(g_gmmLoadAt)) {
		g_gmmLoadAt = -1;
		warning("TESTMODE: load %s as the main menu does", gmmLoadFile().c_str());
		Common::ScopedPtr<Common::SeekableReadStream> stream(Common::wrapCompressedReadStream(Common::FSNode(Common::Path(gmmLoadFile())).createReadStream()));
		g_ngi->deleteModalObject();
		g_ngi->dismissOverlaysForLoad();
		if (!stream || !g_ngi->_gameLoader->readSavegame(*stream))
			warning("TESTMODE: the load failed");
		else
			g_ngi->endTutorialsAfterLoad();
	}
	bool taken = false;
	if (g_nextShotUpdate < shotUpdates().size() && g_updates >= shotUpdates()[g_nextShotUpdate]) {
		++g_nextShotUpdate;
		taken = true;
	}
	if (g_nextShotTime < shotTimes().size() && g_system->getMillis() - g_shotStart >= shotTimes()[g_nextShotTime]) {
		++g_nextShotTime;
		taken = true;
	}
	if (g_shotNext) {
		g_shotNext = false;
		taken = true;
	}
	if (!taken)
		return;
	g_system->saveScreenshot();
	if (g_shotQuit && g_nextShotUpdate >= shotUpdates().size() && g_nextShotTime >= shotTimes().size()) {
		// the synthetic quit does not poll the EVENT_QUIT that writes the quit save
		if (g_shotSave)
			g_ngi->autosaveOnQuit();
		g_ngi->quitGame();
	}
}

void testShotNow() {
	g_system->saveScreenshot();
}

void testShotNext() {
	g_shotNext = true;
}

} // End of namespace NGI

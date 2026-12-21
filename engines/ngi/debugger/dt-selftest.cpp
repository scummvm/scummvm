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
#include "common/tokenizer.h"

#include "ngi/ngi.h"
#include "ngi/debugger/debugtools.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/mdream/album.h"
#include "ngi/adv/mdream/dispatcher.h"
#include "ngi/adv/mdream/loose.h"

namespace NGI {
namespace DT {

static Common::String *g_what = nullptr;
static int g_frame = 0;
static bool g_scheduled = false;

static void scheduleSelfTest(const Common::String &what) {
	delete g_what;
	g_what = new Common::String(what);
	g_frame = 1;

	const int at = what.findLastOf('@');
	if (at != (int)Common::String::npos) {
		g_frame = atoi(what.c_str() + at + 1);
		*g_what = what.substr(0, at);
	}

	g_scheduled = true;
}

void updateSelfTest() {
	static int frame = 0;

	frame++;

	// --start-movie=dttest=...: read once, in the first pass of the main loop
	if (frame == 1 && ConfMan.hasKey("start_movie")) {
		Common::StringTokenizer actions(ConfMan.get("start_movie"), ";");

		while (!actions.empty()) {
			const Common::String action = actions.nextToken();

			if (action.hasPrefix("dttest="))
				scheduleSelfTest(action.substr(7));
		}
	}

	if (!g_scheduled || frame < g_frame)
		return;

	g_scheduled = false;

	const Common::String what = *g_what;
	const bool all = what == "all";

	delete g_what;
	g_what = nullptr;

	if (all || what == "archives")
		selfTestArchives();
	if (what == "archivemd5")
		selfTestArchiveMd5();
	if (all || what == "graphics")
		selfTestGraphics();
	if (all || what == "animations")
		selfTestAnimations();
	if (all || what == "sounds")
		selfTestSounds();
	if (all || what == "scenedesign")
		selfTestSceneDesign();
	if (all || what == "lostpilots")
		selfTestLostpilots();
	if (all || what == "engine2005")
		selfTestEngine2005();
	if (what.hasPrefix("mdream"))
		selfTestMdream(what);
	if (what.hasPrefix("nr"))
		selfTestNewrobinson(what);
	if (what.hasPrefix("nb"))
		selfTestNewbarmalei(what);
	if (what.hasPrefix("ag") || what.hasPrefix("anigames"))
		selfTestAniGames(what);
	if (what == "anigames" || what.hasPrefix("anigames_") || what == "agtools")
		selfTestAniGamesTools(what);
	if (what.hasPrefix("halge"))
		selfTestHalge(what);
	if (what == "agjoin")
		selfTestAnigamesJoin(what);
	else if (what.hasPrefix("agplay") || what.hasPrefix("agfuzz"))
		selfTestAnigamesPlay(what);
	else if (what.hasPrefix("agmodel"))
		selfTestAnigamesModel(what);
	else if (what.hasPrefix("ag"))
		selfTestAnigamesLeo(what);
	if (what.hasPrefix("b2k") && !selfTestB2kGame(what) && !selfTestB2k1673(what) && !selfTestB2k0568(what) && !selfTestB2k0135(what) && !selfTestB2k0183(what) && !selfTestB2k2917(what) && !selfTestB2k2860(what) && !selfTestB2k3180(what) && !selfTestB2k0842(what) && !selfTestB2k2835(what) && !selfTestB2kWays(what) && !selfTestB2k3404(what) && !selfTestB2k3330(what) && !selfTestB2k3104(what) && !selfTestB2k3105(what) && !selfTestB2k2805(what) && !selfTestB2k3106(what) && !selfTestB2kEnd(what))
		selfTestBarmalei2000(what);
	if (what.hasPrefix("b2k"))
		selfTestB2kFa(what);
	if (what == "b2kinv")
		selfTestB2kInventory();
	if (what == "b2kmenu")
		selfTestB2kMenu();
	if (what == "b2kpl")
		selfTestB2kPl();
	if (what == "b2kstagetools")
		selfTestB2kStageTools();
	if (what == "b2kboy")
		selfTestB2kBoy();
	if (what == "b2kunload")
		selfTestB2kUnload();
	if (what == "b2kparrot")
		selfTestBarmalei2000Parrot(what);
	if (what == "dispatch")
		Mdream::selfTestDispatch();
	if (what == "dispatch_a")
		Mdream::selfTestDispatchA();
	if (what == "dispatch_b")
		Mdream::selfTestDispatchB();
	if (what == "dispatch_c")
		Mdream::selfTestDispatchC();
	if (what == "czech_a")
		Mdream::selfTestCzechA();
	if (what == "czech_b")
		Mdream::selfTestCzechB();
	if (what == "czech_c")
		Mdream::selfTestCzechC();
	if (what == "album")
		Mdream::selfTestAlbum();
	if (what == "loose")
		Mdream::selfTestLoose();
	if (what == "looseload")
		Mdream::selfTestLoad();
	if (what == "fade")
		Mdream::selfTestFade();

	debug("DT selftest %s done", what.c_str());
	g_ngi->quitGame();
}

} // namespace DT
} // namespace NGI

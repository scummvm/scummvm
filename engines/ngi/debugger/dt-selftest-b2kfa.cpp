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
#include "common/debug.h"
#include "common/file.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/stagetools.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

// the ids of all scenes of the project
Common::Array<int> projectScenes() {
	Common::Array<int> ids;
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!loader || !loader->_gameProject)
		return ids;

	SceneTagList *tags = loader->_gameProject->_sceneTagList.get();

	for (SceneTagList::iterator it = tags->begin(); it != tags->end(); ++it)
		ids.push_back(it->_sceneId);

	return ids;
}

// the animation of an entry of a list: its scene must be in the project and have it
AniObject *entryAni(Game &game, const Fa::Entry &entry, bool &sceneThere) {
	Barmalei::Scene *scene = game.sceneById(entry._sceneId);

	sceneThere = scene != nullptr;

	return scene ? scene->aniById(entry._aniId, 0) : nullptr;
}

// the lists of the .FA files of every scene: what they name is in the data; the animations join
// the scene and leave it again
void testLists(Game &game, Check &check) {
	const Common::Array<int> ids = projectScenes();
	uint scenes = 0;
	uint lists = 0;
	uint entries = 0;
	uint noScene = 0;
	uint noAni = 0;

	for (uint s = 0; s < ids.size(); s++) {
		Barmalei::Scene *scene = game.sceneById(ids[s]);

		if (!scene || scene->_faObjects.empty())
			continue;

		scenes++;

		for (uint l = 0; l < scene->_faObjects.size(); l++) {
			const Fa *fa = scene->_faObjects[l];
			uint listNoScene = 0;
			uint listNoAni = 0;

			lists++;

			for (uint e = 0; e < fa->_entries.size(); e++) {
				bool sceneThere = false;
				AniObject *ani = entryAni(game, fa->_entries[e], sceneThere);

				entries++;

				if (!sceneThere)
					listNoScene++;
				else if (!ani)
					listNoAni++;
			}

			noScene += listNoScene;
			noAni += listNoAni;
			debug("DT b2kfa scene %d list %u (%d, \"%s\"): %u entries, %u without scene, %u without animation",
			      scene->_sceneId, l, fa->_id, fa->_title.c_str(), fa->_entries.size(), listNoScene, listNoAni);
		}
	}

	debug("DT b2kfa %u scenes with %u lists, %u entries, %u without scene, %u without animation", scenes, lists, entries, noScene, noAni);
	check.expect(noScene == 0, "every entry names a scene of the project", noScene);
	check.expect(noAni == 0, "every entry names an animation of its scene", noAni);
	check.expect(lists > 0, "the project has .FA lists", lists);
}

// Fa_addAnisToScene and Fa_removeAnisFromScene on every list of the project
void testRoundTrips(Game &game, Check &check) {
	const Common::Array<int> ids = projectScenes();
	uint trips = 0;

	for (uint s = 0; s < ids.size(); s++) {
		Barmalei::Scene *scene = game.sceneById(ids[s]);

		if (!scene)
			continue;

		for (uint l = 0; l < scene->_faObjects.size(); l++) {
			const Fa *fa = scene->_faObjects[l];

			game._scene = scene;
			addFaAnis(game, fa);

			for (uint e = 0; e < fa->_entries.size(); e++) {
				bool sceneThere = false;

				if (entryAni(game, fa->_entries[e], sceneThere))
					check.expect(scene->aniById(fa->_entries[e]._aniId, 0) != nullptr, "the animation of the list joined the scene", scene->_sceneId, fa->_entries[e]._aniId);
			}

			removeFaAnis(game, fa);

			for (uint e = 0; e < fa->_entries.size(); e++)
				check.expect(scene->aniById(fa->_entries[e]._aniId, 0) == nullptr, "the animation of the list left the scene", scene->_sceneId, fa->_entries[e]._aniId);

			check.expect(!g_ngi->_globalMessageQueueList->_deleteParent, "the removal ends the busy state of the scene", scene->_sceneId);
			trips++;
		}
	}

	debug("DT b2kfa round trips %u", trips);
	game._scene = nullptr;
}

// a list that was added is removed by the unload of the scene, and the pointer is gone
void testUnload(Game &game, Check &check) {
	static const int sceneIds[] = { 568, 1673, 2835 };

	for (uint i = 0; i < ARRAYSIZE(sceneIds); i++) {
		Barmalei::Scene *scene = game.sceneById(sceneIds[i]);

		if (!scene || scene->_faObjects.empty()) {
			debug("DT b2kfa scene %d has no list", sceneIds[i]);
			continue;
		}

		const Fa *fa = scene->_faObjects[0];
		const int stage = sceneIds[i] == 568 ? 1 : (sceneIds[i] == 1673 ? 0 : 6);

		game._stage = stage;
		game._prevStage = stage;
		game._scene = scene;
		game._faList = fa;
		addFaAnis(game, fa);
		game.unloadScene();

		check.expect(game._faList == nullptr, "the unload forgets the list", sceneIds[i]);

		if (game._scene == scene) {
			for (uint e = 0; e < fa->_entries.size(); e++)
				check.expect(scene->aniById(fa->_entries[e]._aniId, 0) == nullptr, "the unload took the animation out", sceneIds[i], fa->_entries[e]._aniId);
		}
	}

	// a scene without a list: nothing to remove
	game._faList = nullptr;
	game._scene = nullptr;
}

// WatchSea_enter, WatchSea_handleMessage and WatchSea_leave
void testSea(Game &game, Check &check) {
	Barmalei::Scene *scene = game.sceneById(1673);

	game._scene = scene;
	game._hero = Barmalei::takeFromScene(game, 429, 430);
	game._handler = Game::globalHandler;
	game._status = game.sceneById(965);
	game._menuAllowed = true;
	game._stageLoaded = true;
	g_ngi->_sceneRect = Common::Rect(10, 20, 810, 500);

	Barmalei::Scene *status = game._status;
	const Common::Rect view = g_ngi->_sceneRect;

	game.enterSea();

	check.expect(game._scene && game._scene->_sceneId == 3486, "the sea scene shows");
	check.expect(game._seaScene == scene && game._seaStatus == status, "the scene and the status scene are put aside");
	check.expect(game._seaHandler == Game::globalHandler && game._seaView == view, "the handler and the view are put aside");
	check.expect(game._handler == Game::seaHandler, "the sea handler runs");
	check.expect(game._status == nullptr, "no status scene");
	check.expect(!game._menuAllowed && game._seaMenuAllowed, "the menu flag is put aside and cleared");
	check.expect(!game._stageLoaded, "the stage is not loaded");

	// the mouse steers the view: the x is held between 165 and 635, the y in the picture
	static const int xs[] = { 100, 165, 300, 400, 500, 635, 700 };
	static const int ys[] = { 0, 60, 100, 200, 400 };
	PictureObject *picture = game._scene->findPictureObjectById(3487, 0);

	check.expect(picture != nullptr, "the sea picture is there");

	for (uint i = 0; picture && i < ARRAYSIZE(xs); i++) {
		for (uint j = 0; j < ARRAYSIZE(ys); j++) {
			game._mouse = Common::Point(xs[i], ys[j]);

			Message message(0, 1008, 0, 0, 0, 0, 0, 0, 0);
			Game::seaHandler(game, &message);

			// the expectation from the original: the view and the picture
			const int x = xs[i] < 165 ? 165 : (xs[i] > 635 ? 635 : xs[i]);
			const int left = static_cast<int>((x - 165) * 3.404255319149);
			int pictureX = static_cast<int>((x - 400) * 4.404255319149 + 565.0);
			int y = ys[j] - picture->getFullSize().y / 2;

			y = y < -150 ? -150 : (y > 0 ? 0 : y);

			if (pictureX > left - 3)
				pictureX = left - 3;

			check.expect(g_ngi->_sceneRect.left == left && g_ngi->_sceneRect.right == left + 800, "the view follows the mouse", xs[i], left);
			check.expect(static_cast<int>(picture->_x) == pictureX && static_cast<int>(picture->_y) == y, "the picture follows the mouse", xs[i], ys[j]);
			check.expect(game._mouse.x == x, "the cursor is held in the range", xs[i], x);
		}
	}

	// a message that is neither the mouse nor the click changes nothing
	const Common::Rect sea = g_ngi->_sceneRect;
	Message other(0, 1010, 0, 0, 0, 0, 0, 0, 0);

	Game::seaHandler(game, &other);
	check.expect(g_ngi->_sceneRect == sea && game._scene->_sceneId == 3486, "another message is not taken");

	// the click goes back: everything that was put aside is there again
	const uint queues = g_ngi->_globalMessageQueueList->size();
	Message click(0, 1001, 0, 0, 0, 0, 0, 0, 0);

	Game::seaHandler(game, &click);

	check.expect(game._scene == scene && game._status == status, "the scene and the status scene are back");
	check.expect(game._handler == Game::globalHandler && g_ngi->_sceneRect == view, "the handler and the view are back");
	check.expect(game._seaScene == nullptr && game._seaStatus == nullptr, "nothing is put aside any more");
	check.expect(game._menuAllowed && game._stageLoaded, "the flags are back");
	check.expect(g_ngi->_globalMessageQueueList->size() == queues + 1, "the hero runs a queue", g_ngi->_globalMessageQueueList->size());

	// the second click finds nothing to leave
	game._handler = Game::seaHandler;
	Game::seaHandler(game, &click);
	check.expect(game._scene == scene && game._handler == Game::seaHandler, "a second click leaves nothing");

	game.unloadScene();
	scene->removeAni(game._hero);
	game._hero = nullptr;
	game._handler = Game::globalHandler;
	game._scene = nullptr;
}

// the switches of the command line that the original reads
void testSwitches(Check &check) {
	Game game;

	check.expect(game._shadeRatio == 0.15f, "the shade ratio starts at 0.15 (floatParam)");
	game.parseSwitches("-f");
	check.expect(game._showFps && game._shadeRatio == 0.15f, "-f shows the rate and keeps the ratio");
	game.parseSwitches("-f0.25");
	check.expect(game._shadeRatio == 0.25f, "-f0.25 sets the ratio");
	game.parseSwitches("-f.5 -t");
	check.expect(game._shadeRatio == 0.5f && !game._frameLimiter, "-f.5 sets the ratio, the next switch is read");
	game.parseSwitches("-fx");
	check.expect(game._shadeRatio == 0.0f, "-fx is atof of a word: 0");
	game.parseSwitches("-f2.5e-1");
	check.expect(game._shadeRatio == 0.25f, "an exponent is read", 0);

	// -l, -b and -j: no effect on the game that is played
	Game other;

	other.parseSwitches("-l -b -j");
	check.expect(!other._switchM && !other._showFps && other._projectName == "b2000.gam" && other._startStage == 10, "-l -b -j are no project name or stage");
}

// Scene_initStaticANIObjects on every scene of the project
void testStaticAnis(Game &game, Check &check) {
	const Common::Array<int> ids = projectScenes();
	uint movements = 0;
	uint phases = 0;
	uint loaded = 0;

	for (uint s = 0; s < ids.size(); s++) {
		Barmalei::Scene *scene = game.sceneById(ids[s]);

		if (!scene)
			continue;

		scene->initStaticAnis();

		for (uint i = 0; i < scene->_aniObjects.size(); i++) {
			AniObject *ani = scene->_aniObjects[i];

			for (uint j = 0; j < ani->_movements.size(); j++) {
				Movement *movement = ani->_movements[j];

				while (movement->_currMovement)
					movement = movement->_currMovement;

				movements++;

				for (uint k = 0; k < movement->_phases.size(); k++) {
					phases++;

					if (movement->_phases[k]->isTextureLoaded())
						loaded++;
				}
			}
		}
	}

	debug("DT b2kswitch static animations: %u movements, %u phases, %u with pixels", movements, phases, loaded);
	check.expect(phases > 0 && loaded == phases, "every phase has its pixels", loaded, phases);
}

// the notify object of the music buffer and the event of the intro
void testNotify(Game &game, Check &check) {
	// the intro of the stage 10 made them with its first message
	check.expect(game._stage == 10, "the stage 10 runs", game._stage);

	send(game, 0, 2004);

	debug("DT b2knotify music %d buffer %d event %d object %d", game._sound._music != nullptr, game._sound._music && game._sound._music->buffer(), hasNotifyEvent(), hasNotifyObject());
	check.expect(hasNotifyEvent() && hasNotifyObject(), "the intro made the event and the object");

	// the unload releases the object, the event stays
	game._stage = 10;
	game._prevStage = 10;
	game.unloadScene();
	check.expect(!hasNotifyObject() && hasNotifyEvent(), "the unload released the object, the event stays");

	// with the event there, the next recreate does nothing
	recreateNotifyEvent(game);
	check.expect(!hasNotifyObject() && hasNotifyEvent(), "the event is there: no new object");

	// the event is forgotten, the next music gets an object
	clearNotifyEvent();
	check.expect(!hasNotifyEvent(), "the event is forgotten");
	recreateNotifyEvent(game);
	check.expect(!hasNotifyObject() && !hasNotifyEvent(), "no music: nothing is made");

	Barmalei::Scene *intro = game.sceneById(4747);
	Barmalei::Sound *music = Barmalei::sceneSound(game, intro, 4761);

	if (!music) {
		debug("DT b2knotify the music 4761 is not in the scene 4747");

		return;
	}

	music->load();
	game._sound._music = music;
	check.expect(music->buffer() != nullptr, "the music has a buffer");
	recreateNotifyEvent(game);
	check.expect(hasNotifyObject() && hasNotifyEvent(), "the next music gets its object and the event");

	game._scene = intro;
	game.unloadScene();
	check.expect(!hasNotifyObject() && hasNotifyEvent() && game._sound._music == nullptr, "the unload released the object again");
}

// the lines of a text file of the game as the file has them (CR LF), without the game's reader
bool rawLines(const char *name, Common::Array<Common::String> &lines) {
	Common::File file;

	if (!file.open(Common::Path(name)))
		return false;

	Common::String line;

	while (!file.eos()) {
		const byte c = file.readByte();

		if (file.eos())
			break;

		if (c == '\n') {
			lines.push_back(line);
			line.clear();
		} else if (c != '\r') {
			line += static_cast<char>(c);
		}
	}

	if (!line.empty())
		lines.push_back(line);

	return true;
}

// dlg.st (InterfaceTexts_loadDlgSt 40BFB0): five lines, the count, the credits
void testDialogTexts(Game &game, Check &check) {
	Common::Array<Common::String> lines;

	check.expect(rawLines("dlg.st", lines), "dlg.st is there");

	if (lines.size() < 6)
		return;

	const int count = MIN(atoi(lines[5].c_str()), 25);

	debug("DT b2ktexts dlg.st: %u lines, the count %d, \"%s\" \"%s\" \"%s\" \"%s\" \"%s\"", lines.size(), count, lines[0].c_str(), lines[1].c_str(), lines[2].c_str(), lines[3].c_str(), lines[4].c_str());

	for (int i = 0; i < 5; i++) {
		check.expect(game._dialogTexts[i] == lines[i], "a line of the dialogs", i);
		check.expect(!game._dialogTexts[i].empty(), "no line of the dialogs is empty", i);
	}

	check.expect(static_cast<int>(game._creditLines.size()) == count, "the credits have the count of the file", game._creditLines.size(), count);
	check.expect(lines.size() >= static_cast<uint>(6 + count), "the file has the lines of the count", lines.size(), count);

	for (int i = 0; i < count && 6 + i < static_cast<int>(lines.size()) && i < static_cast<int>(game._creditLines.size()); i++)
		check.expect(game._creditLines[i] == lines[6 + i], "a line of the credits", i);
}

// the font of the language (small.nft of the scene 1658) has a width for every letter of the texts
void testFont(Game &game, Check &check) {
	check.expect(!game._font.empty(), "the font is loaded");

	if (game._font.empty())
		return;

	uint letters = 0;
	uint missing = 0;
	Common::String sample;

	for (int i = 0; i < 5; i++)
		sample += game._dialogTexts[i];

	for (uint i = 0; i < game._creditLines.size(); i++)
		sample += game._creditLines[i];

	for (uint i = 0; i < sample.size(); i++) {
		if (sample[i] == ' ')
			continue;

		letters++;

		if (!ngiStrLength(game._font, &sample[i], 1)) {
			missing++;
			debug("DT b2ktexts the font has no width for the character %d", static_cast<byte>(sample[i]));
		}
	}

	debug("DT b2ktexts font %u bytes, %u letters of the dialog and credit lines, %u without width", game._font.size(), letters, missing);
	check.expect(missing == 0, "every letter of the texts has a width", missing);
}

// the help texts of the game folder (HELP\N.st): all 39 are there and none is empty
void testHelpFiles(Check &check) {
	uint present = 0;
	uint empty = 0;
	uint lineCount = 0;

	for (int id = 0; id <= 68; id++) {
		const Common::String name = Common::String::format("HELP/%d.st", id);
		Common::Array<Common::String> lines;

		if (!rawLines(name.c_str(), lines))
			continue;

		present++;
		lineCount += lines.size();

		if (lines.empty())
			empty++;
	}

	debug("DT b2ktexts help files %u, %u lines, %u empty", present, lineCount, empty);
	check.expect(present == 39 || g_ngi->isDemo(), "39 help files", present);
	check.expect(empty == 0, "no help file is empty", empty);
}

// every stage starts: the numbers of its scene (the lines are compared between the languages)
void testStageStarts(Game &game, Check &check) {
	for (int stage = 0; stage < Game::kStages; stage++) {
		if (stage == 27)
			continue;

		if (stage == 6)
			game._exitCode = 0;

		game.advance(stage);

		for (int i = 0; i < 3; i++)
			game.tick();

		Barmalei::Scene *scene = game._scene;
		uint anis = 0;
		uint pictures = 0;
		uint sounds = 0;

		if (scene) {
			anis = scene->_aniObjects.size();
			pictures = scene->_pictureObjects.size();
		}

		for (uint i = 0; i < game._sound._lists.size(); i++)
			sounds += game._sound._lists[i] ? 1 : 0;

		debug("DT b2kstages stage %d scene %d anis %u pictures %u sound lists %u hero %d status %d handler %d", stage, scene ? scene->_sceneId : -1, anis, pictures, sounds, game._hero != nullptr, game._status != nullptr, game._handler != nullptr);
		check.expect(scene != nullptr && scene->_sceneId == game._sceneOfStage, "the stage plays its scene", stage, scene ? scene->_sceneId : -1);
	}
}

} // namespace

bool selfTestB2kFa(const Common::String &tool) {
	if (tool != "b2kfa" && tool != "b2ksea" && tool != "b2kswitch" && tool != "b2knotify" && tool != "b2ktexts" && tool != "b2kstages")
		return false;

	Check check(tool.c_str());
	Game *game = activeGame();

	if (tool == "b2kswitch")
		testSwitches(check);

	if (!game) {
		debug("DT %s FAILED no game", tool.c_str());

		return true;
	}

	if (tool == "b2kfa") {
		testLists(*game, check);
		testRoundTrips(*game, check);
		testUnload(*game, check);
	} else if (tool == "b2ksea") {
		testSea(*game, check);
	} else if (tool == "b2kswitch") {
		debug("DT b2kswitch -m %s", game->_switchM ? "on" : "off");
		testStaticAnis(*game, check);
	} else if (tool == "b2ktexts") {
		testDialogTexts(*game, check);
		testFont(*game, check);
		testHelpFiles(check);
	} else if (tool == "b2kstages") {
		testStageStarts(*game, check);
	} else {
		testNotify(*game, check);
	}

	check.report();

	return true;
}

} // namespace DT
} // namespace NGI

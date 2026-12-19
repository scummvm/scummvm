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
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/ptr.h"
#include "common/stream.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/ngiarchive.h"
#include "ngi/gameloader.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"

namespace NGI {
namespace DT {

namespace {

// the advance of glyph c is 3 * c + 1
Common::Array<byte> makeFont() {
	Common::Array<byte> font(36 + 8 * 256);

	for (uint i = 0; i < font.size(); i++)
		font[i] = 0;

	for (int c = 0; c < 256; c++)
		WRITE_LE_UINT32(&font[36 + 8 * c], 3 * c + 1);

	return font;
}

// ngiStrLength: the sums of an independent calculation, and the font that ends inside the table
void testStrLength(uint &done, uint &failed) {
	const Common::Array<byte> font = makeFont();
	Common::Array<byte> shortFont(font);

	shortFont.resize(36 + 8 * 66 + 2);
	struct Case {
		const char *_text;
		int _len;
		int _sum;
		bool _short;
	} cases[] = {
		{ "ABBA", 4, 790, false },
		{ "ABBA", 2, 395, false },
		{ "ABBA", 0, 0, false },
		{ "\xff\x01", 2, 766 + 4, false },
		{ "ABBA", 4, 196, true }
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		const int sum = ngiStrLength(cases[i]._short ? shortFont : font, cases[i]._text, cases[i]._len);

		done++;

		if (sum != cases[i]._sum) {
			failed++;
			debug("DT b2kngi32 FAILED strlength case %u: %d instead of %d", i, sum, cases[i]._sum);
		}
	}
}

// ngiProcessError: the text of the message box is the text, clipped to the buffer of 511 characters
void testProcessError(uint &done, uint &failed) {
	const Common::String shortText = ngiProcessErrorText("Wrong nExit in startParrotWall:3");
	const Common::String longText = ngiProcessErrorText(Common::String(600, 'x').c_str());
	const Common::String empty = ngiProcessErrorText(nullptr);

	done += 3;

	if (shortText != "Wrong nExit in startParrotWall:3") {
		failed++;
		debug("DT b2kngi32 FAILED process error short text");
	}

	if (longText.size() != 511) {
		failed++;
		debug("DT b2kngi32 FAILED process error long text %u", longText.size());
	}

	if (!empty.empty()) {
		failed++;
		debug("DT b2kngi32 FAILED process error empty");
	}
}

// the fade tables: the first member of fade.nl and fadel.nl are tables of 256 bytes
void testFadeTables(uint &done, uint &failed) {
	for (int i = 0; i < 2; i++) {
		const char *name = i ? "fadel.nl" : "fade.nl";
		NlLibrary lib{Common::Path(name)};
		Common::Array<byte> data;
		FadeTable table;
		const bool ok = lib.isOpen() && lib.load(0, data) && table.load(data.data(), data.size());

		done++;
		debug("DT b2kload fade %s %s tables %d", name, ok ? "ok" : "FAILED", table.count());

		if (!ok)
			failed++;
	}
}

// 0000.st and tasks.000 of the project folder, hero.000
void testProjectFiles(uint &done, uint &failed) {
	Newbarmalei::ProjectTexts texts;
	Newbarmalei::Heroes heroes;

	texts.load();
	heroes.load();

	done++;
	debug("DT b2kload texts fixed %u riddles %u base %u heroes %u", texts.fixedCount(), texts.riddleCount(), texts.riddleBase(), heroes.count());

	if (!heroes.count()) {
		failed++;
		debug("DT b2kload FAILED hero.000 is empty");
	}
}

} // namespace

void selfTestBarmalei2000(const Common::String &tool) {
	uint done = 0;
	uint failed = 0;
	GameLoader *loader = g_ngi->_gameLoader.get();
	const bool all = tool == "b2k";

	if (tool != "b2k" && tool != "b2kload" && tool != "b2kngi32" && tool != "b2ktools")
		return;

	if (all || tool == "b2kngi32") {
		testStrLength(done, failed);
		testProcessError(done, failed);
		debug("DT b2kngi32 checks %u failed %u", done, failed);
	}

	if (!all && tool == "b2kngi32")
		return;

	if (!loader || !loader->_gameProject || !loader->_gameProject->_sceneTagList) {
		debug("DT %s FAILED: no project", tool.c_str());

		return;
	}

	done = 0;
	failed = 0;

	if (all || tool == "b2kload") {
		uint scenes = 0;
		uint faLists = 0;
		const bool ok = selfTestProjectScenes("b2kload", &scenes, &faLists);
		const uint expected = loader->_gameProject->_sceneTagList->size();

		done += 2;

		if (!ok) {
			failed++;
			debug("DT b2kload FAILED a scene, picture or file was not read to its last byte");
		}

		if (scenes != expected) {
			failed++;
			debug("DT b2kload FAILED scenes %u of %u", scenes, expected);
		}

		selfTestFlsFiles("b2kload");
		testFadeTables(done, failed);
		testProjectFiles(done, failed);
		debug("DT b2kload version %d scenes %u fa lists %u", g_ngi->_gameVersion, scenes, faLists);
		debug("DT b2kload checks %u failed %u", done, failed);
	}

	if (tool == "b2ktools") {
		// the debug tools: the animations first, they read the scenes that are not loaded
		selfTestAnimations();
		selfTestProjectScenes("b2ktools");
		selfTestArchives();
		selfTestGraphics();
		selfTestSounds();
		selfTestSceneDesign();
		debug("DT b2ktools done");
	}
}

} // namespace DT
} // namespace NGI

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
#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/menu.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {
namespace DT {

namespace {

using namespace Newbarmalei;

uint32 fnvAdd(uint32 hash, const byte *data, uint size) {
	for (uint i = 0; i < size; i++)
		hash = (hash ^ data[i]) * 0x01000193;

	return hash;
}

// the palettes of the test: edge cases, then 40 made by a generator that the model has too
void makePalette(int number, byte *palette) {
	uint32 state = 12345 + 7919 * number;

	for (int i = 0; i < 256; i++) {
		for (int c = 0; c < 3; c++) {
			state = state * 1103515245 + 12345;

			const int value = (state >> 16) & 0xFF;

			switch (number % 5) {
			case 0:
				palette[4 * i + c] = value;
				break;

			case 1:
				// grey ramps
				palette[4 * i + c] = i;
				break;

			case 2:
				// one component only
				palette[4 * i + c] = (c == i % 3) ? value : 0;
				break;

			case 3:
				// two equal components
				palette[4 * i + c] = (c == 1) ? palette[4 * i] : value;
				break;

			default:
				// few distinct levels
				palette[4 * i + c] = (value & 3) * 85;
				break;
			}
		}

		palette[4 * i + 3] = 0;
	}
}

uint32 runFade(const byte *palette, uint32 &last, int &steps) {
	byte lower[1024] = {};
	byte shown[1024] = {};
	uint32 hash = 0x811C9DC5;

	fadeInLower(palette, lower);

	for (int i = 255; i >= 0; i--) {
		fadeInStepOf(palette, lower, shown, i);
		hash = fnvAdd(hash, shown, 1024);
		steps++;
	}

	last = fnvAdd(0x811C9DC5, shown, 1024);

	return hash;
}

void testFade() {
	uint equal = 0;
	uint total = 0;

	for (int n = 0; n < 40; n++) {
		byte palette[1024];
		uint32 last = 0;
		int steps = 0;

		makePalette(n, palette);

		const uint32 hash = runFade(palette, last, steps);

		debug("DT nbfade synthetic %d steps %d target %08x hash %08x last %08x", n, steps, fnvAdd(0x811C9DC5, palette, 1024), hash, last);
		total++;
		equal += last == fnvAdd(0x811C9DC5, palette, 1024);
	}

	GameLoader *loader = g_ngi->_gameLoader.get();

	if (Newbarmalei::Game *game = Newbarmalei::activeGame())
		game->dropQueues();

	for (SceneTagList::iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		if (!loader->loadScene(it->_sceneId))
			continue;

		Newbarmalei::Scene *scene = static_cast<Newbarmalei::Scene *>(it->_scene);
		const byte *colors = scene ? scene->colors() : nullptr;

		if (colors) {
			byte palette[1024];
			uint32 last = 0;
			int steps = 0;

			memcpy(palette, colors, 1024);

			const uint32 hash = runFade(palette, last, steps);

			debug("DT nbfade scene %d steps %d target %08x hash %08x last %08x", it->_sceneId, steps, fnvAdd(0x811C9DC5, palette, 1024), hash, last);
			total++;
			equal += last == fnvAdd(0x811C9DC5, palette, 1024);
		}

		delete it->_scene;
		it->_scene = nullptr;
		it->_initialized = false;
	}

	// the loop freed the scenes of the game too
	if (Newbarmalei::Game *game = Newbarmalei::activeGame()) {
		game->_scene = nullptr;
		game->_status = nullptr;
	}

	debug("DT nbfade palettes %u ended at the target %u", total, equal);
}

// the scene that a sound list belongs to, 0 for none
int listOwner(Game &game, const Newbarmalei::SoundList *list) {
	if (!list)
		return 0;

	GameLoader *loader = g_ngi->_gameLoader.get();

	for (SceneTagList::iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		if (game._sound.list(it->_sceneId) == list)
			return it->_sceneId;
	}

	return -1;
}

// the sound lists of every entered stage: scene, step and the stack (0 without sounds)
void testStack() {
	Game *game = activeGame();

	if (!game) {
		debug("DT nbstack FAILED: no game");

		return;
	}

	for (int start = 1; start <= 23; start++) {
		game->_step = -1;
		game->advance(start);

		Common::String stack;

		for (uint i = 0; i < game->_sound._lists.size(); i++)
			stack += Common::String::format("%s%d", i ? "," : "", listOwner(*game, game->_sound._lists[i]));

		debug("DT nbstack start %d step %d stage %d scene %d lists %s hero %d %d", start, game->_step, game->_stage, game->_scene ? game->_scene->_sceneId : 0,
			stack.empty() ? "-" : stack.c_str(), listOwner(*game, game->_sound._heroLists[0]), listOwner(*game, game->_sound._heroLists[1]));
	}
}

// the menu: every panel with the three kinds of tracks opens, answers clicks, leaves the scene
void testMenu() {
	Game *game = activeGame();

	if (!game) {
		debug("DT nbmenu FAILED: no game");

		return;
	}

	game->_menuAllowed = true;
	game->advance(3);

	uint failed = 0;
	const int tracks[3] = {-1, 5, 60};

	for (int kind = 0; kind < 4; kind++) {
		for (int t = 0; t < 3; t++) {
			Newbarmalei::Scene *scene = game->_scene;
			const uint anis = scene->_aniObjects.size();
			const uint pictures = scene->_pictureObjects.size();
			const float x = scene->_x;

			game->_menu.reset(new InterfaceMenu(*game, kind, tracks[t]));

			int opened = -1;
			int sliders = 0;

			for (int i = 0; i < 400 && opened < 0; i++) {
				game->tick();

				AniObject *panel = scene->aniById(InterfaceMenu::kPanelIds[kind], 0);

				if (panel && panel->currStatics() && !(panel->_flags & 1) && !panel->currMovement())
					opened = i;
			}

			// the clicks at the middle of every rectangle of the hit test and one outside
			Common::String hits;
			const Common::Point top = game->_menu->origin();

			for (int r = 0; r < 8; r++) {
				const Common::Rect &rect = game->_menu->_rects[r];
				const int px = top.x - g_ngi->_sceneRect.left + (rect.left + rect.right) / 2;
				const int py = top.y - g_ngi->_sceneRect.top + (rect.top + rect.bottom) / 2;
				const int hit = game->_menu->hitTest(px, py);

				hits += Common::String::format(" %d", hit);
			}

			if (game->_menu->_music)
				sliders++;

			debug("DT nbmenu kind %d track %d opened at tick %d anis +%d pictures +%d sliders %d hits%s", kind, tracks[t], opened,
				static_cast<int>(scene->_aniObjects.size()) - static_cast<int>(anis), static_cast<int>(scene->_pictureObjects.size()) - static_cast<int>(pictures),
				sliders, hits.c_str());

			game->_menu->closeAnimation();

			int closed = -1;

			for (int i = 0; i < 400 && closed < 0; i++) {
				game->tick();

				if (!game->_menu)
					closed = i;
			}

			if (closed < 0) {
				game->dropMenu();

				if (tracks[t] != 60)
					failed++;
			}

			const bool same = scene->_aniObjects.size() == anis && scene->_pictureObjects.size() == pictures && scene->_x == x;

			debug("DT nbmenu kind %d track %d closed at tick %d, the scene is as before: %s", kind, tracks[t], closed, same ? "yes" : "NO");

			if (opened < 0 || !same)
				failed++;
		}
	}

	debug("DT nbmenu failed %u", failed);
}

} // End of anonymous namespace

bool selfTestNbShell(const Common::String &tool) {
	if (tool == "nbfade")
		testFade();
	else if (tool == "nbstack")
		testStack();
	else if (tool == "nbmenu")
		testMenu();
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI

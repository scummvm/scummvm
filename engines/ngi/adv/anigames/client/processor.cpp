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


#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/processor.h"

namespace NGI {

namespace AniGames {

namespace {

// the lists of the constructors (unk_1008EF68, unk_1008EF70, unk_1008EF74) or the id of the scene
const uint16 kOfficeScenes[] = { 55, 1, 0 };
const uint16 kTalksScenes[] = { 168, 448, 468, 0 };
const uint16 kPanoramaScenes[] = { 205, 0 };
const uint16 kZoneScenes[] = { 243, 251, 247, 241, 0 };
const uint16 kResultScenes[] = { 288, 0 };
const uint16 kSeaScenes[] = { 294, 0 };
const uint16 kRussiaScenes[] = { 324, 0 };
const uint16 kHasanScenes[] = { 325, 0 };
const uint16 kWinter1Scenes[] = { 337, 0 };
const uint16 kWinter2Scenes[] = { 338, 0 };
const uint16 kWinterPanoramaScenes[] = { 339, 0 };
const uint16 kSpringScenes[] = { 334, 0 };
const uint16 kAutumnScenes[] = { 335, 0 };
const uint16 kSummerScenes[] = { 336, 0 };
const uint16 kSchemeScenes[] = { 328, 0 };
const uint16 kOutroWinScenes[] = { 572, 0 };
const uint16 kOutroLoseScenes[] = { 575, 0 };

const uint16 *const kSceneLists[kSlotCount] = {
	kOfficeScenes, kTalksScenes, kPanoramaScenes, kZoneScenes, kResultScenes, kSeaScenes, kRussiaScenes, kHasanScenes,
	kWinter1Scenes, kWinter2Scenes, kWinterPanoramaScenes, kSpringScenes, kAutumnScenes, kSummerScenes, kSchemeScenes,
	kOutroWinScenes, kOutroLoseScenes
};

// the cases of Processor_startProcess: the scene and the data scene it is switched to (0 for none)
struct Process {
	int _code;
	SceneSlot _slot;
	uint16 _dataScene;
};

const Process kProcesses[] = {
	{ 2, kSlotOffice, 1 }, { 3, kSlotOffice, 55 }, { 4, kSlotFotoPanorama, 205 }, { 5, kSlotFotoResult, 0 },
	{ 9, kSlotSea, 0 }, { 10, kSlotTalks, 168 }, { 11, kSlotTalks, 448 }, { 12, kSlotTalks, 468 },
	{ 13, kSlotFotoZone, 243 }, { 14, kSlotFotoZone, 247 }, { 15, kSlotFotoZone, 241 }, { 16, kSlotFotoZone, 251 },
	{ 17, kSlotRussia, 0 }, { 18, kSlotAutumn, 0 }, { 19, kSlotHasan, 0 }, { 20, kSlotScheme, 0 },
	{ 21, kSlotScheme, 0 }, { 22, kSlotScheme, 0 }, { 23, kSlotScheme, 0 }, { 24, kSlotSpring, 0 },
	{ 25, kSlotSpring, 0 }, { 26, kSlotSummer, 0 }, { 27, kSlotWinter1, 0 }, { 28, kSlotWinter2, 0 },
	{ 29, kSlotWinterPanorama, 0 }, { 30, kSlotOutroWin, 0 }, { 31, kSlotOutroLose, 0 },
	// the code 32 reads the summer scene, not the second outro (checked in the original)
	{ 32, kSlotSummer, 0 }
};

} // End of anonymous namespace

const uint16 *sceneDataScenes(SceneSlot slot) {
	return kSceneLists[slot];
}

// Processor_ctor (100062F0)
Processor::Processor(GameSystem *system, SceneFactory *factory) : _system(system) {
	_system->createSounds();

	for (int i = 0; i < kSlotCount; i++)
		_scenes[i].reset(factory->create(static_cast<SceneSlot>(i), system));
}

// Processor_dtor (10006920)
Processor::~Processor() {
}

int Processor::processCode(int kind) {
	static const int codes[] = { 0, 2, 3, 4, 9, 10, 11, 12, 17, 30, 31, 32 };

	return kind >= 1 && kind < static_cast<int>(ARRAYSIZE(codes)) ? codes[kind] : 0;
}

// Processor_startGame (10006D90)
void Processor::startGame(int kind) {
	if (_kind)
		error("Game is already started");

	_kind = kind;

	const int code = processCode(kind);

	if (code)
		startProcess(code);
}

// Processor_endGame (10006E80)
void Processor::endGame() {
	if (_active)
		_active->stop();

	_active = nullptr;
	_kind = 0;
}

// Processor_startProcess (10006EC0)
void Processor::startProcess(int code) {
	_system->setScrollSpeed(10);

	if (code == 1) {
		_system->restoreCursor();

		_system->server()->finish(_kind, _active ? _active->result() : 0);
		_kind = 0;
		_active = nullptr;

		return;
	}

	for (uint i = 0; i < ARRAYSIZE(kProcesses); i++) {
		const Process &process = kProcesses[i];

		if (process._code != code)
			continue;

		ClientScene *scene = _scenes[process._slot].get();

		_active = scene;

		if (process._dataScene)
			scene->switchDataScene(process._dataScene);

		scene->start(code);

		return;
	}
}

// Processor_processMessage (10006CD0)
void Processor::processMessage(const Message *message) {
	if (!_active) {
		warning("No active game client");
		_system->server()->finish(0, 0);

		return;
	}

	_active->processMessage(message);

	if (_active->request()) {
		_active->stop();
		startProcess(_active->request());
	}
}

} // End of namespace AniGames

} // End of namespace NGI

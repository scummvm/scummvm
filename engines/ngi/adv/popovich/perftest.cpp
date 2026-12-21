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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_TEST = 301,
	ANI_ALESHA = 317,
	MV_AL_NEP_2 = 1094,
	PIC_TST_RLE = 10065,
	PIC_TST_RLE_SMALL = 10066,
	PIC_TST_CMP_SMALL = 10067
};

const char *const kLogName = "perftest.txt";

// 47E810 is the clocks per second that initTiming (40A090) measures, ngiGetClocks reads the
// performance counter: here both are the millisecond clock of the system
const double kClocksPerSecond = 1000.0;

int64 ngiGetClocks() {
	return g_system->getMillis();
}

// (unsigned int)(__int64)value as the x87 makes it: a value out of the 64 bit range is the
// integer indefinite 0x8000000000000000, which is 0 in the low word
uint32 toUint32Truncated(double value) {
	if (!(value > -9223372036854775808.0 && value < 9223372036854775808.0))
		return 0;

	return static_cast<uint32>(static_cast<int64>(value));
}

// Background_getBigPicture (42F590) of the scene, the grid is 1 x 1 in SC_TEST
Texture *background(Scene *scene) {
	// guard: the original does not test the scene or its grid
	if (!scene || !scene->getGridSize().x || !scene->getGridSize().y)
		return nullptr;

	return scene->getBigPicture(0, 0);
}

// Scene_findPictureObjectById (42CA90): the picture of the object
Texture *picture(Scene *scene, int pictureId) {
	// guard: the original does not test the scene or the object
	PictureObject *object = scene ? scene->findPictureObjectById(pictureId, 0) : nullptr;

	return object ? object->_picture : nullptr;
}

// the phase 4 of the movement MV_AL_NEP_2 of Alesha: Movement_getPhase (433BA0)
Texture *phase() {
	// guard: the original does not test the animation, the movement or the phase
	AniObject *ani = GameLoader_findGlobalAniById(g_ngi->_gameLoader.get(), ANI_ALESHA);
	Movement *movement = ani ? ani->getMovement(MV_AL_NEP_2) : nullptr;
	Phase *object = movement ? movement->getPhase(4) : nullptr;

	return object ? object->getTexture() : nullptr;
}

// the record of a case: the name is windows-1251, 100 frames
PerfCase makeCase(int count, const char *name) {
	PerfCase item = PerfCase();

	item._count = count;
	Common::strlcpy(item._name, name, sizeof(item._name));
	item._frames = 100;

	return item;
}

void place(PerfCase &item, int index, Texture *object, int x, int y) {
	item._objects[index] = object;
	item._positions[index] = Common::Point(x, y);
}

} // End of anonymous namespace

// perfTest_ctor (407420)
PerfTest::PerfTest() {
	_scene = GameLoader_getOrLoadScene(g_ngi->_gameLoader.get(), SC_TEST);

	// fopen("perftest.txt", "a+t"): the text that is there stays
	Common::SaveFileManager *saves = g_system->getSavefileManager();
	Common::String previous;

	Common::ScopedPtr<Common::InSaveFile> in(saves->openForLoading(kLogName));

	if (in) {
		const int32 size = in->size();

		for (int32 i = 0; i < size; i++)
			previous += static_cast<char>(in->readByte());
	}

	_log = saves->openForSaving(kLogName, false);

	// guard: the original writes to the file without a test
	if (!_log)
		warning("perfTest: cannot open %s", kLogName);
	else
		logText(previous);

	// "Пустота"
	_cases.push_back(makeCase(-1, "\xcf\xf3\xf1\xf2\xee\xf2\xe0"));

	// "Черный экран"
	_cases.push_back(makeCase(0, "\xd7\xe5\xf0\xed\xfb\xe9 \xfd\xea\xf0\xe0\xed"));

	// "фон"
	PerfCase item = makeCase(1, "\xf4\xee\xed");

	place(item, 0, background(_scene), 0, 0);
	_cases.push_back(item);

	// "Полупрозрачная картинка + фон"
	item = makeCase(2, "\xcf\xee\xeb\xf3\xef\xf0\xee\xe7\xf0\xe0\xf7\xed\xe0\xff \xea\xe0\xf0\xf2\xe8\xed\xea\xe0 + \xf4\xee\xed");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, picture(_scene, PIC_TST_RLE), 0, 0);
	_cases.push_back(item);

	// "2 картинки + фон"
	item = makeCase(3, "2 \xea\xe0\xf0\xf2\xe8\xed\xea\xe8 + \xf4\xee\xed");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, picture(_scene, PIC_TST_RLE), 0, 0);
	place(item, 2, picture(_scene, PIC_TST_RLE), 0, 0);
	_cases.push_back(item);

	// "перс + фон"
	item = makeCase(2, "\xef\xe5\xf0\xf1 + \xf4\xee\xed");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, phase(), 200, 100);
	_cases.push_back(item);

	// "2 перса + фон"
	item = makeCase(3, "2 \xef\xe5\xf0\xf1\xe0 + \xf4\xee\xed");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, phase(), 200, 100);
	place(item, 2, phase(), 600, 100);
	_cases.push_back(item);

	// "3 перса + фон"
	item = makeCase(4, "3 \xef\xe5\xf0\xf1\xe0 + \xf4\xee\xed");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, phase(), 200, 100);
	place(item, 2, phase(), 600, 100);
	place(item, 3, phase(), 200, 400);
	_cases.push_back(item);

	// "4 перса + фон"
	item = makeCase(5, "4 \xef\xe5\xf0\xf1\xe0 + \xf4\xee\xed");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, phase(), 200, 100);
	place(item, 2, phase(), 600, 100);
	place(item, 3, phase(), 200, 400);
	place(item, 4, phase(), 600, 400);
	_cases.push_back(item);

	// "перс + фон + картинка"
	item = makeCase(3, "\xef\xe5\xf0\xf1 + \xf4\xee\xed + \xea\xe0\xf0\xf2\xe8\xed\xea\xe0");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, phase(), 100, 100);
	place(item, 2, picture(_scene, PIC_TST_RLE_SMALL), 100, 150);
	_cases.push_back(item);

	// "перс + фон + 2 картинки"
	item = makeCase(4, "\xef\xe5\xf0\xf1 + \xf4\xee\xed + 2 \xea\xe0\xf0\xf2\xe8\xed\xea\xe8");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, phase(), 100, 100);
	place(item, 2, picture(_scene, PIC_TST_RLE_SMALL), 100, 150);
	place(item, 3, picture(_scene, PIC_TST_RLE_SMALL), 500, 150);
	_cases.push_back(item);

	// "перс + фон + 3 картинки"
	item = makeCase(5, "\xef\xe5\xf0\xf1 + \xf4\xee\xed + 3 \xea\xe0\xf0\xf2\xe8\xed\xea\xe8");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, phase(), 100, 100);
	place(item, 2, picture(_scene, PIC_TST_RLE_SMALL), 100, 150);
	place(item, 3, picture(_scene, PIC_TST_RLE_SMALL), 500, 150);
	place(item, 4, picture(_scene, PIC_TST_RLE_SMALL), 100, 400);
	_cases.push_back(item);

	// "перс + фон + 4 картинки"
	item = makeCase(6, "\xef\xe5\xf0\xf1 + \xf4\xee\xed + 4 \xea\xe0\xf0\xf2\xe8\xed\xea\xe8");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, phase(), 100, 100);
	place(item, 2, picture(_scene, PIC_TST_RLE_SMALL), 100, 150);
	place(item, 3, picture(_scene, PIC_TST_RLE_SMALL), 500, 150);
	place(item, 4, picture(_scene, PIC_TST_RLE_SMALL), 100, 400);
	place(item, 5, picture(_scene, PIC_TST_RLE_SMALL), 500, 400);
	_cases.push_back(item);

	// "перс + фон + 4 несжатые картинки"
	item = makeCase(6, "\xef\xe5\xf0\xf1 + \xf4\xee\xed + 4 \xed\xe5\xf1\xe6\xe0\xf2\xfb\xe5 \xea\xe0\xf0\xf2\xe8\xed\xea\xe8");
	place(item, 0, background(_scene), 0, 0);
	place(item, 1, phase(), 100, 100);
	place(item, 2, picture(_scene, PIC_TST_CMP_SMALL), 100, 150);
	place(item, 3, picture(_scene, PIC_TST_CMP_SMALL), 500, 150);
	place(item, 4, picture(_scene, PIC_TST_CMP_SMALL), 100, 400);
	place(item, 5, picture(_scene, PIC_TST_CMP_SMALL), 500, 400);
	_cases.push_back(item);

	_frames = _cases[_current]._frames;
	_end = ngiGetClocks();
	_start = _end;

	// 47AA14: no frame limit while the benchmark runs
	g_frameThrottle = false;

	logText("------------- test started -------------\n");
	logText(Common::String::format("--- pass %i ---\n", 3 - _passes));
}

// perfTest_dtor (408450)
PerfTest::~PerfTest() {
	if (_scene) {
		GameLoader_unloadScene(g_ngi->_gameLoader.get(), _scene->_sceneId);
		_scene = nullptr;
	}

	if (_log) {
		logText("------------- test finished ------------\n");
		_log->finalize();
		delete _log;
		_log = nullptr;
	}

	g_frameThrottle = true;
}

// fprintf(file, ...)
void PerfTest::logText(const Common::String &text) {
	if (_log)
		_log->writeString(text);
}

// perfTest_step (407260): a case is over after its frames, its frames per second go to the log
bool PerfTest::init(int counterdiff) {
	_frames--;

	if (_frames > 0)
		return true;

	_end = ngiGetClocks();

	const PerfCase &item = _cases[_current];
	const double rate = static_cast<double>(item._frames) * kClocksPerSecond / static_cast<double>(_end - _start);

	logText(Common::String::format("%s\t%i\n", item._name, toUint32Truncated(rate)));

	if (_current < static_cast<int>(_cases.size()) - 1) {
		_current++;
		_frames = _cases[_current]._frames;
	} else {
		_passes--;

		if (_passes < 0)
			return false;

		_current = 0;
		_frames = _cases[0]._frames;
		logText(Common::String::format("--- pass %i ---\n", 3 - _passes));
	}

	_start = _end;

	return true;
}

// perfTest_draw (407360): the objects of the case, the name of the case in red
void PerfTest::update() {
	const PerfCase &item = _cases[_current];

	if (item._count) {
		for (int i = 0; i < item._count; i++) {
			// guard: an object that is not there
			if (item._objects[i])
				item._objects[i]->render(item._positions[i].x, item._positions[i].y, 0, 0);
		}
	} else {
		vrtRectangle(0, 0, 0, 800, 600);
	}

	// guard: no font file
	if (g_debugFont._file)
		vrtPutText(&g_debugFont, item._name, 300, 200);
}

} // End of namespace Popovich

} // End of namespace NGI

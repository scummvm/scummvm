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
#include "common/savefile.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/ngiarchive.h"
#include "ngi/adv/newbarmalei/menu.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/movie.h"
#include "ngi/adv/newbarmalei/quiz.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

// dword_4CED10: the CD track of a step
const int kStepMusic[Game::kTable] = { 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 14, 13, 16, 17, 18, 9, 19, 1, 1 };
// dword_4CECB8: the stage a step is played in
const int kStepStage[Game::kTable] = { 1, 8, 2, 3, 19, 9, 5, 20, 11, 15, 21, 13, 12, 17, 16, 17, 12, 4, 6, 14, 22, 23, 0, 2 };
// aS: the scenes that stay in memory in a step and the one after it
const int kStepScenes[Game::kSteps][9] = {
	{ 9, 83, 0, 0, 0, 0, 0, 0, 0 },
	{ 208, 429, 0, 0, 0, 0, 0, 0, 0 },
	{ 106, 429, 0, 0, 0, 0, 0, 0, 0 },
	{ 135, 429, 0, 0, 0, 0, 0, 0, 0 },
	{ 1673, 135, 429, 441, 0, 0, 0, 0, 0 },
	{ 441, 429, 0, 0, 0, 0, 0, 0, 0 },
	{ 159, 429, 208, 0, 0, 0, 0, 0, 0 },
	{ 568, 429, 1673, 441, 135, 0, 0, 0, 0 },
	{ 568, 429, 135, 1828, 702, 1673, 106, 208, 159 },
	{ 842, 702, 429, 0, 0, 0, 0, 0, 0 },
	{ 702, 429, 842, 2060, 1828, 822, 0, 0, 0 },
	{ 9, 702, 2060, 429, 1673, 842, 0, 0, 0 },
	{ 2177, 702, 429, 1828, 1637, 0, 0, 0, 0 },
	{ 470, 702, 933, 842, 0, 0, 0, 0, 0 },
	{ 933, 702, 429, 842, 0, 0, 0, 0, 0 },
	{ 470, 702, 933, 842, 0, 0, 0, 0, 0 },
	{ 702, 429, 0, 0, 0, 0, 0, 0, 0 },
	{ 842, 702, 106, 0, 0, 0, 0, 0, 0 },
	{ 183, 9, 0, 0, 0, 0, 0, 0, 0 },
	{ 568, 429, 9, 135, 0, 0, 0, 0, 0 },
	{ 429, 568, 135, 0, 0, 0, 0, 0, 0 },
	{ 429, 568, 135, 9, 0, 0, 0, 0, 0 }
};
// dword_4CED68: the loading screen of a step
// (the two entries after the steps are other data in the original, not zero)
const int kStepLoadScreen[Game::kTable] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1 };

}

// Project_getSceneById (477290)
Scene *Game::sceneById(int sceneId) {
	GameLoader *loader = g_ngi->_gameLoader.get();
	SceneTag *tag = nullptr;

	if (!loader || loader->getSceneTagBySceneId(sceneId, &tag) < 0)
		return nullptr;

	if (!tag->_scene)
		tag->loadScene();

	return static_cast<Scene *>(tag->_scene);
}

// Game_start (45B3A0)
bool Game::start(int stage) {
	if (stage < 1 || stage > 23)
		stage = 1;

	_sound._music = nullptr;
	_step = 0;

	for (int i = 1; stage != 1 && i < kSteps; i++) {
		if (kStepStage[i] == stage) {
			_step = i;
			break;
		}
	}

	_progressState._lateGame = _step >= 13;
	_handler = globalHandler;
	_ctx = _play.get();
	_statusBar.reset(new StatusBar(*this));
	_quiz.reset(new Quiz(*this));
	_pool9.reset(new RandomPicker(9));
	_pool10.reset(new RandomPicker(10));
	initLevels();
	_status = sceneById(965);

	if (!_status)
		return false;

	_status->reset();
	changeStage(stage);

	return true;
}

// array_hasDuplicateAt (464760): another of the first count elements has the same value
static bool hasDuplicateAt(const int *array, int index, int count) {
	for (int i = 0; i < count; i++) {
		if (i != index && array[i] == array[index])
			return true;
	}

	return false;
}

// the random generator of the program
static int randomNumber() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// Game_initLevels (459E80)
void Game::initLevels() {
	Progress &progress = _progressState;

	for (int i = 0; i < Progress::kLevels; i++) {
		// the entries that are not set are 0 in the original: the first five variants are never 0
		do {
			progress._levelVariant[i] = randomNumber() % 6;
		} while (hasDuplicateAt(progress._levelVariant, i, Progress::kLevels));

		progress._levelQueue[i] = _pool10->pick() + 1978;
		progress._levelScroll[i] = 0;
		progress._levelState[i] = 0;
		progress._levelHero[i] = randomNumber() % 5;
	}

	for (int i = 0; i < Progress::kLevels; i++)
		progress._levelRiddle[i] = _pool10->pick();

	progress._extraQueue = progress._levelQueue[Progress::kLevels - 1];
	progress._levelQueue[Progress::kLevels - 1] = 0;
	progress._levelState[0] = !_fullGame;

	const int marker = randomNumber() % (Progress::kLevels - 1);

	progress._markers[marker + 1] = Common::Point(480, 570);
}

// Stage_change (45AC20): the scene of the stage
int Game::sceneOfStage(int stage) const {
	switch (stage) {
	case 0:
		return 1637;

	case 1:
	case 7:
		return 9;

	case 2:
		return 106;

	case 3:
		return 135;

	case 4:
	case 15:
		return 842;

	case 5:
		return 159;

	case 6:
		return 183;

	case 8:
		return 208;

	case 9:
		return 441;

	case 10:
		return 524;

	case 11:
	case 14:
	case 20:
	case 22:
	case 23:
		return 568;

	case 12:
	case 13:
	case 21:
		return 702;

	case 16:
		return 933;

	case 17:
		return 470;

	case 18:
		return 83;

	case 19:
		return 1673;

	default:
		return _sceneOfStage;
	}
}

// Stage_getMusicTrack (459E50)
int Game::musicTrack() const {
	const int track = kStepMusic[CLIP(_step, 0, kTable - 1)];

	return (!_step && _altStart) ? track + 1 : track;
}

void Game::registerStage(int stage, StageCode enter, StageCode unload) {
	if (stage < 0 || stage >= kStages)
		return;

	_stages[stage]._init = enter;
	_stages[stage]._unload = unload;
}

// Game_saveProgress (4609D0): the file of the game folder is written to the save folder
void Game::saveProgress() {
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving("game.lvl"));

	if (!file)
		return;

	const Common::String text = Common::String::format("%d\n%d\n", _difficulty, _progress);

	file->write(text.c_str(), text.size());
}

// the sounds of the stage scenes, the own list first (Stage_loadSceneThread 45A1A0)
void Game::buildSoundStack() {
	const int sceneId = _scene->_sceneId;
	SoundList *own = _sound.list(sceneId);

	_sound._lists.clear();

	if (own)
		_sound._lists.push_back(own);

	// the scene is loaded when it is asked for, a list that is not there stays out
	struct Pusher {
		Game &_game;

		void add(int id, bool always) {
			_game.sceneById(id);

			SoundList *list = _game._sound.list(id);

			if (list || always)
				_game._sound._lists.push_back(list);
		}
	} push = {*this};

	bool common = false;

	switch (sceneId) {
	case 135:
	case 106:
	case 183:
	case 159:
	case 441:
	case 208:
	case 1673:
		common = true;
		break;

	case 842:
		push.add(702, true);
		break;

	case 702:
		push.add(429, false);

		if (_step == 10 || _step == 12)
			push.add(1828, false);

		if (_step == 10 && (sceneById(822), _sound.list(822))) {
			push.add(822, false);
			_sound._heroLists[1] = _sound.list(822);
		} else if (_step == 12 && (sceneById(1637), _sound.list(1637))) {
			push.add(1637, false);
			_sound._heroLists[1] = _sound.list(1637);
		}

		break;

	case 568:
		if (_step == 8) {
			push.add(159, false);
			push.add(702, false);
		}

		if ((_step == 8 || _step == 20) && (sceneById(822), _sound.list(822))) {
			push.add(822, false);
			_sound._heroLists[1] = _sound.list(822);
		}

		common = true;
		break;

	case 470:
		push.add(933, true);
		push.add(842, true);
		push.add(702, true);
		break;

	case 933:
		push.add(842, true);
		push.add(702, true);
		break;

	default:
		break;
	}

	if (common)
		push.add(429, false);

	push.add(1658, true);
}

// Stage_loadSceneThread (45A1A0): the scenes of the stage, the fade tables, the code of the stage
void Game::loadStageScenes() {
	if (_scene)
		unloadScene();

	switch (_stage) {
	case 0:
	case 4:
		loadFadeTables(Common::String(), _loadingScreenShown);
		_scene = sceneById(_sceneOfStage);
		break;

	case 1:
		_scene = sceneById(9);
		sceneById(83);
		break;

	case 2:
		loadFadeTables("fadel.nl", _loadingScreenShown);
		_scene = sceneById(106);
		break;

	case 3:
		loadFadeTables("fade.nl", _loadingScreenShown);
		_scene = sceneById(135);
		break;

	case 7:
		_scene = sceneById(9);
		sceneById(204);
		break;

	case 8:
		loadFadeTables("fade.nl", _loadingScreenShown);
		_scene = sceneById(208);
		break;

	case 9:
		loadFadeTables("fade.nl", _loadingScreenShown);
		_scene = sceneById(441);
		break;

	case 11:
		loadFadeTables("fade.nl", _loadingScreenShown);
		sceneById(702);
		_scene = sceneById(_sceneOfStage);
		break;

	case 14:
	case 19:
	case 20:
	case 22:
	case 23:
		loadFadeTables("fade.nl", _loadingScreenShown);
		_scene = sceneById(_sceneOfStage);
		break;

	case 15:
		loadFadeTables("fadel.nl", _loadingScreenShown);
		_scene = sceneById(_sceneOfStage);
		break;

	default:
		_scene = sceneById(_sceneOfStage);
		break;
	}

	if (!_scene)
		return;

	_scene->reset();

	if (_sound.enabled())
		buildSoundStack();

	// Scene_selectLibHandle (46B9B0), the font of the texts
	_font.clear();

	if (_scene->_libHandle) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(_scene->_libHandle->createReadStreamForMember(Common::Path("small.nft")));

		if (stream) {
			_font.resize(stream->size());
			stream->read(_font.data(), _font.size());
		}
	}

	// the stage code counts its sounds from the start of the stack: they take the first places
	// and the count that the scenes made is back after it
	Common::Array<SoundList *> stack = _sound._lists;

	_sound._lists.clear();

	if (_stages[_stage]._init)
		_stages[_stage]._init(*this);
	else if (_stage)
		warning("STUB/untested: stage %d has no code (scene %d)", _stage, _sceneOfStage);

	for (uint i = 0; i < _sound._lists.size() && i < stack.size(); i++)
		stack[i] = _sound._lists[i];

	_sound._lists = stack;

	// the pictures of the scene 1658 wait above the view, the picture of the stage is at 5
	Scene *waiting = sceneById(1658);

	if (waiting) {
		for (uint i = 0; i < waiting->_pictureObjects.size(); i++)
			waiting->_pictureObjects[i]->_y = -100;
	}

	PictureObject *picture = _stagePictureId ? _scene->pictureById(_stagePictureId, 0) : nullptr;

	if (picture)
		picture->_y = 5;

	if (_sound.directSound()) {
		Sound *music = _sound._music;

		if (music) {
			if (!music->buffer() || !(music->buffer()->status() & SoundBuffer::kStatusPlaying))
				music->load();
		}

		if (_music2)
			_music2->load();
	}

	_sound._ticksPerSecond = 12;

	if (!_step || _step == 3 || _step == 19)
		_sound._ticksPerSecond = 24;
}

// The music of a stage starts when its scenes are in (Stage_change 45AC20): quiet or at volume
void Game::startStageMusic(bool silent) {
	Sound *music = _sound._music;
	int volume = _sound._musicVolume;
	bool play = true;

	if (!silent) {
		if (music) {
			const uint32 status = music->buffer() ? music->buffer()->status() : 0;

			if (status & SoundBuffer::kStatusPlaying)
				play = false;
		}
	}

	if (silent) {
		if (music) {
			music->load();

			if (music->buffer())
				music->buffer()->setVolume(SoundBuffer::kVolumeMin);
		}

		if (_music2) {
			_music2->load();

			if (_music2->buffer())
				_music2->buffer()->setVolume(volume);

			if (volume > _sound._minVolume)
				_music2->play(1);
		}

		if (music && volume > _sound._minVolume)
			music->play(1);

		return;
	}

	if (music && play) {
		music->load();

		if (music->buffer())
			music->buffer()->setVolume(volume);

		if (volume > _sound._minVolume)
			music->play(1);
	}

	if (_music2) {
		_music2->load();

		if (_music2->buffer())
			_music2->buffer()->setVolume(volume);

		if (volume > _sound._minVolume)
			_music2->play(1);
	}
}

// Stage_change (45AC20)
void Game::changeStage(int stage) {
	_sound._minVolume = -3000;
	_sceneOfStage = sceneOfStage(stage);

	bool loadingScreen = false;

	if (_scene && _loadScreen) {
		showCursor(false);
		drawLoadingScreen(stage && !_firstStage, _scene->_sceneId != 183);
		loadingScreen = true;
	}

	_loadingScreenShown = loadingScreen;
	_leftStage = _stage;
	_stage = stage;
	loadStageScenes();
	dropKeys();

	_prevStep = _step;

	if (_step > 0 && _step > _progress)
		_progress = _step;

	saveProgress();

	if (loadingScreen) {
		startStageMusic(true);

		if (_step == 12 && !_progressState._lateGame && _play) {
			byte zero[1024] = {};

			setPalette(zero);

			if (playMovie("isl2", true, true, true))
				return;
		} else {
			setScenePalette(true, true);
		}

		drawStatusBar();
	} else if (stage) {
		if (_sound.directSound())
			startStageMusic(false);

		setScenePalette(false, true);

		if (stage == 13 || stage == 21)
			_status = nullptr;

		drawStatusBar();
	}

	updateCursorVisibility();
	_hintCountdown = 0;
	_firstStage = false;
	_menuAllowed = true;

	if (_step >= 21 || _step == 15 || _step == 16)
		_menuAllowed = false;
}

// Stage_advance (45E130)
void Game::advance(int start) {
	_advancePending = false;

	if ((!_fullGame || _step == 21) && start <= -1) {
		if (_fullGame) {
			playEnding();
		} else {
			g_ngi->quitGame();
			_active = false;
			_cursorHookOn = false;
		}

		return;
	}

	_loadScreen = kStepLoadScreen[CLIP(_step, 0, kTable - 1)] != 0;
	_prevStep = _step;
	_handler = globalHandler;

	int step;

	if (start > -1) {
		int altStart = 0;

		step = start - 1;

		if (start == 1)
			altStart = 1;
		else if (step >= 0) {
			if (step > 14)
				step += 2;
		} else {
			step = 0;
		}

		if (step == _step && (step > 0 || _altStart == (altStart != 0))) {
			dropMenu();
			setScenePalette(false, true);

			return;
		}

		_altStart = altStart != 0;
		_step = step;

		for (int i = 0; i < Progress::kLevels; i++) {
			_progressState._levelScroll[i] = 0;
			_progressState._levelState[i] = 0;
		}

		_progressState._riddleResult = 1;
		_progressState._exitSide = 1;
		_progressState._extraRun = 0;
		_progressState._extraCount = 0;
		_progressState._creatureCaught = 0;
		_progressState._levelDone = 0;
		_progressState._bottleCaught = 0;
		_progressState._lateGame = false;
		_progressState._shipSkipIntro = 0;
		_progressState._ship = 1;
		_progressState._shipReturn = 0;
		_progressState._scrollLevel = 0;

		if (step >= 11) {
			_progressState._levelDone = Progress::kLevels - 1;

			for (int i = 0; i < Progress::kLevels; i++)
				_progressState._levelState[i] = 2;
		}

		if (step >= 13)
			_progressState._lateGame = true;

		if (step >= 14)
			_progressState._shipReturn = 1;

		_loadScreen = true;
		_firstStage = true;
		enterStep();

		return;
	}

	if (_step == 9 || _step == 17)
		_loadScreen = _progressState._creatureCaught != 0;

	switch (_step) {
	case 10:
		_step = 9;

		if (_progressState._riddleResult) {
			if (!_progressState._extraRun)
				_progressState._levelDone++;

			if (_progressState._riddleResult == 2)
				_progressState._extraRun = 1;
			else if (_progressState._riddleResult == 1)
				_progressState._extraRun = 0;
		}

		break;

	case 13:
		_step = _progressState._exitSide != 0 ? 14 : 12;
		break;

	case 17:
		_step = _progressState._exitSide != 0 ? 16 : 18;
		break;

	case 20:
		_step = 19;
		break;

	default:
		if (_step == 19 && _progressState._ship) {
			_step = 21;
			_loadScreen = false;
		} else {
			_step++;
		}

		break;
	}

	if (_step == 10) {
		if (!_progressState._exitSide)
			_progressState._levelDone--;

		if (!((_progressState._extraCount < 1 || !_progressState._exitSide) && _progressState._levelDone >= 0)) {
			// the riddles are over: the movie, then the first one again
			_status = nullptr;
			drawStatusBar();
			showCursor(false);
			stopSound2709();

			if (playMovie("obr2", false, true, true))
				return;

			_status = sceneById(965);
			_step--;
			_progressState._levelDone = 0;
			_progressState._riddleResult = 1;
			_progressState._extraRun = 0;
			_progressState._extraCount = 0;
		}

		const int done = _progressState._levelDone;

		// crash guard: the original reads the queue of the level without a test of the index
		if (done >= 0 && (done >= Progress::kSlots || !_progressState._levelQueue[done]) && !_progressState._extraRun) {
			_step++;

			if (_progressState._lateGame)
				_step++;
		}
	}

	enterStep();
}

// the last part of Stage_advance: the picture of the end, ten seconds or a key, the menu
void Game::playEnding() {
	warning("STUB/untested: the end of the game (the movie e_intro and its picture) has no test");

	Scene *credits = sceneById(2316);
	AniObject *ani = credits ? credits->aniById(2319, 0) : nullptr;
	PictureObject *source = credits ? credits->pictureById(2679, 0) : nullptr;

	// crash guard: the original takes the objects of the scene without a test
	if (!_scene || !ani || !source)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;

	_scene->addStaticAni(ani, true);
	Ani::setStaticsAt(ani, view.left + 400, view.top + 240, 2678, 0);
	Ani::startAnim(ani, 2678, 0);
	ani->_shadowsOn = 0;

	// crash guard: the original waits as long as the animation runs, the window can close meanwhile
	while ((ani->_flags & 1) && !g_ngi->shouldQuit()) {
		tick();
		present();
	}

	PictureObject *picture = new PictureObject(source);
	const Common::Point place = ani->getSomeXY();

	_scene->addPicture(picture);
	picture->setPos(ani->pivotX() - place.x, ani->pivotY() - place.y);
	Ani::hide(ani);
	tick();
	tick();
	present();

	const uint32 time = g_system->getMillis();
	NlLibrary library{Common::Path("e_intro.mv")};
	Common::Array<byte> header;
	Common::Array<byte> data;
	Ngb frame;
	bool haveFrame = false;

	// crash guard: the original takes the first frame of a library that did not open
	if (library.isOpen() && library.load(0, header) && header.size() >= 8) {
		_play->setFadeRatio(0.0f);

		const uint32 table = READ_LE_UINT32(&header[0]);

		if (table + 8 <= header.size()) {
			const uint32 index = READ_LE_UINT32(&header[table + 4]);

			if (index && library.load(index, data))
				haveFrame = !data.empty() && frame.load(data.data(), data.size());
		}
	}

	int key = 0;

	while (g_system->getMillis() - time < 10000) {
		if (peekKey(key)) {
			removeKey();

			break;
		}

		present();
		g_system->delayMillis(10);
	}

	fadePalette(0, 256, -1, false);
	_scene->removeAni(ani);
	_scene->removePicture(picture);
	delete picture;

	SoundList *list = _sound.list(_scene->_sceneId);

	if (list) {
		list->releaseAll();

		if (_sound._music)
			_sound._music->play(1);
	}

	if (haveFrame) {
		_play->putNgb(frame);
		flush(*_play);
	}

	setScenePalette(credits, false, false);

	const uint32 wait = g_system->getMillis();

	while (g_system->getMillis() - wait < 2000) {
		if (peekKey(key)) {
			removeKey();

			if (key == MoviePlayer::kKeyEscape)
				break;
		}

		present();
		g_system->delayMillis(10);
	}

	while (!runMenu()) {
		bool escape = false;

		while (!escape) {
			while (!peekKey(key)) {
				present();
				g_system->delayMillis(10);
			}

			removeKey();
			escape = key == MoviePlayer::kKeyEscape;
		}
	}
}

// Scene_end (45E0C0)
void Game::sceneEnd() {
	if (_menu && _menu->_state == 2) {
		_menu.reset();
		g_ngi->quitGame();
	} else {
		_advancePending = true;
	}
}

// Sound2709_stop (402190)
void Game::stopSound2709() {
	sceneById(842);

	SoundList *list = _sound.list(842);
	Sound *sound = list ? list->byId(2709) : nullptr;

	// crash guard: the original takes the buffer of the sound without a test
	if (sound && sound->buffer())
		sound->buffer()->stop();
}

// SetCursorPos: the place of the screen, the mouse of the game is the one of the play area
void Game::setCursorPos(int x, int y) {
	_mouse = Common::Point(x, y - 40);
	g_system->warpMouse(x, y);
}

// LABEL_63 of Stage_advance: the stage of the step
void Game::enterStep() {
	changeStage(kStepStage[CLIP(_step, 0, kTable - 1)]);

	if (kStepStage[CLIP(_step, 0, kTable - 1)] == 13 || kStepStage[CLIP(_step, 0, kTable - 1)] == 21)
		_status = nullptr;
}

// the sound of the music of a step (word_4CEDC0)
const int kStepMusicSound[Game::kTable] = { 1500, 1498, 1492, 1497, 1712, 1499, 0, 1507, 1498, 2111, 2111, 2111, 1712, 2111, 2111, 2111,
	2111, 1492, 1500, 1500, 1712, 1500, 0, 0 };

// Stage_unloadScene (45C130)
void Game::unloadScene() {
	dropMenu();

	if (!_scene)
		return;

	loadFadeTables(Common::String(), true);

	delete _startQueue;
	_startQueue = nullptr;
	_font.clear();
	warning("STUB/untested: Flock_clear, Parrot_release and the movements of the hero are left as they are");

	if (_quiz)
		_quiz->cancel();

	AniObject *ani = _scene->aniById(560, 0);

	if (ani)
		ani->_shadowsOn = 1;

	if (_statusBar)
		_statusBar->clear();

	const int step = CLIP(_step, 0, kTable - 1);

	if (_sound._music && _sound._music->id() != kStepMusicSound[step] && (_step != 16 || _prevStep != 17)) {
		_sound._music->release();
		_sound._music = nullptr;
	}

	if (_music2) {
		if (_music2->buffer())
			_music2->release();

		_music2 = nullptr;
	}

	// the command of the idle timer stays
	for (uint i = 0; i < _timedCommands.size();) {
		TimedCommand *command = _timedCommands[i];

		if (command == _idleTimer) {
			i++;

			continue;
		}

		delete command;
		_timedCommands.remove_at(i);
	}

	GlobalMessageQueueList *queues = g_ngi->_globalMessageQueueList.get();

	queues->_deleteParent = true;
	_scene->reset();
	queues->compact();
	queues->_deleteParent = false;

	if (_status)
		_status->reset();

	// the scene of the left stage frees its own animations and movements
	if (_leftStage >= 0 && _leftStage < kStages && _stages[_leftStage]._unload)
		_stages[_leftStage]._unload(*this);

	_sound._lists.clear();
	_sound._heroLists[1] = nullptr;
	unloadUnused();
}

// Scene_clearTempList (45BA80)
void Game::clearTempList() {
	while (!_tempAnis.empty()) {
		AniObject *ani = _tempAnis.front();

		_scene->removeAni(ani);
		Ani::queueMessageQueue(ani, nullptr);
		delete ani;
		_tempAnis.pop_front();
	}
}

// Scene_removeAniById (45BEF0)
void Game::removeAniById(int id) {
	AniObject *ani = _scene ? _scene->aniById(id, 0) : nullptr;

	if (ani) {
		_scene->removeAni(ani);
		Ani::reset(ani);
		ani->_initialCounter = 0;
	}
}

// Scene0568_resetScene (45BF60)
void Game::resetScene568() {
	Scene *saved = _scene;
	Scene *scene = sceneById(568);

	// crash guard: the original takes the scene without a test
	if (!scene)
		return;

	_scene = scene;

	static const int kRemoved[3] = {560, 1164, 1163};

	for (int i = 0; i < 3; i++) {
		AniObject *ani = scene->aniById(kRemoved[i], 0);

		if (ani) {
			scene->removeAni(ani);
			Ani::reset(ani);
			ani->_initialCounter = 0;
		}
	}

	static const int kOnlyRemoved[2] = {388, 136};

	for (int i = 0; i < 2; i++) {
		AniObject *ani = scene->aniById(kOnlyRemoved[i], 0);

		if (ani)
			scene->removeAni(ani);
	}

	scene->reset();
	_scene = saved;
}

// SceneTagList_unloadUnused (46C810) with the lists of Stage_unloadScene
void Game::unloadUnused() {
	Common::Array<int> keep;
	Common::Array<int> steps;
	bool current = true;

	for (int j = 0; j < 2; j++) {
		if (_step + j >= kSteps)
			continue;

		for (int i = 0; i < 9 && kStepScenes[_step + j][i]; i++) {
			steps.push_back(kStepScenes[_step + j][i]);

			if (kStepScenes[_step + j][i] == _scene->_sceneId)
				current = false;
		}
	}

	keep = steps;
	keep.push_back(2322);
	keep.push_back(2316);
	keep.push_back(1658);
	keep.push_back(965);

	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!loader || !loader->_gameProject)
		return;

	for (SceneTagList::iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		if (!it->_scene)
			continue;

		bool kept = false;

		for (uint i = 0; i < keep.size(); i++)
			kept = kept || keep[i] == it->_sceneId;

		if (!kept) {
			if (it->_scene == _status)
				_status = nullptr;

			delete it->_scene;
			it->_scene = nullptr;
			it->_initialized = false;
		} else {
			bool playing = false;

			for (uint i = 0; i < steps.size(); i++)
				playing = playing || steps[i] == it->_sceneId;

			SoundList *list = _sound.list(it->_sceneId);

			if (list && !playing)
				list->releaseAll();
		}
	}

	if (current)
		_scene = nullptr;
}

} // End of namespace Newbarmalei

} // End of namespace NGI

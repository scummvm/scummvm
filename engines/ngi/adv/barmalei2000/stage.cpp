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
#include "common/file.h"
#include "common/savefile.h"
#include "common/system.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngiarchive.h"
#include "ngi/adv/barmalei/movie.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/menu.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kBarBlue = 65687,
	kBarGreen = 65776
};

// dword_4E1BC0 of the Polish demo: the stages that it plays
const int kDemoStages[5] = { 5, 22, 23, 25, 26 };

// word_4CDE50, unk_4CE0A8, dword_4CDB28 and dword_4CDDD0 of every stage
const StageTable kStageTables[Game::kStages] = {
	// 0
	{ { 1673, 429, 4747, 0, 0, 0, 0, 0, 0 }, { 1673, 429, 4747, 0, 0, 0, 0, 0, 0 }, { -1, 1, -1, -1, -1 }, true },
	// 1
	{ { 568, 429, 2917, 135, 183, 0, 0, 0, 0 }, { 568, 429, 183, 135, 0, 0, 0, 0, 0 }, { 0, 2, 5, -1, -1 }, true },
	// 2
	{ { 135, 429, 568, 183, 0, 0, 0, 0, 0 }, { 135, 429, 568, 183, 0, 0, 0, 0, 0 }, { 1, 3, -1, -1, -1 }, true },
	// 3
	{ { 183, 429, 702, 3242, 842, 568, 135, 0, 0 }, { 183, 429, 702, 842, 568, 135, 0, 0, 0 }, { 2, 4, -1, -1, -1 }, true },
	// 4
	{ { 842, 702, 0, 0, 0, 0, 0, 0, 0 }, { 842, 702, 0, 0, 0, 0, 0, 0, 0 }, { 3, 6, 3, 28, -1 }, true },
	// 5
	{ { 2917, 429, 0, 0, 0, 0, 0, 0, 0 }, { 2917, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, 1, -1, -1 }, true },
	// 6
	{ { 2835, 842, 429, 0, 0, 0, 0, 0, 0 }, { 2835, 842, 0, 0, 0, 0, 0, 0, 0 }, { 4, 7, 7, 6, 8 }, true },
	// 7
	{ { 2860, 2805, 429, 3242, 0, 0, 0, 0, 0 }, { 2860, 429, 0, 0, 0, 0, 0, 0, 0 }, { 6, -1, 6, -1, -1 }, true },
	// 8
	{ { 3180, 429, 702, 0, 0, 0, 0, 0, 0 }, { 3180, 429, 702, 0, 0, 0, 0, 0, 0 }, { -1, 9, -1, -1, 6 }, true },
	// 9
	{ { 3229, 429, 0, 0, 0, 0, 0, 0, 0 }, { 3229, 429, 0, 0, 0, 0, 0, 0, 0 }, { 8, 12, -1, -1, -1 }, true },
	// 10
	{ { 4747, 0, 0, 0, 0, 0, 0, 0, 0 }, { 4747, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, 0, -1, -1, -1 }, true },
	// 11
	{ { 3403, 429, 183, 4747, 3330, 0, 0, 0, 0 }, { 3403, 429, 3331, 4747, 0, 0, 0, 0, 0 }, { -1, 17, -1, -1, -1 }, true },
	// 12
	{ { 2962, 429, 3331, 2950, 2937, 3229, 4747, 0, 0 }, { 2962, 429, 3229, 4747, 3331, 0, 0, 0, 0 }, { 9, 13, 15, -1, -1 }, true },
	// 13
	{ { 3331, 429, 2950, 2937, 4747, 0, 0, 0, 0 }, { 3331, 429, 4747, 0, 0, 0, 0, 0, 0 }, { 12, 14, 16, 17, -1 }, true },
	// 14
	{ { 2950, 429, 3331, 4747, 0, 0, 0, 0, 0 }, { 2950, 429, 4747, 3331, 0, 0, 0, 0, 0 }, { 13, -1, -1, -1, -1 }, true },
	// 15
	{ { 3418, 429, 2950, 4747, 0, 0, 0, 0, 0 }, { 3418, 429, 4747, 0, 0, 0, 0, 0, 0 }, { -1, 21, 12, -1, -1 }, true },
	// 16
	{ { 2937, 429, 3331, 4747, 0, 0, 0, 0, 0 }, { 2937, 429, 4747, 3331, 0, 0, 0, 0, 0 }, { -1, -1, 13, -1, -1 }, true },
	// 17
	{ { 3404, 429, 183, 3331, 4747, 3330, 0, 0, 0 }, { 3404, 429, 4747, 3331, 3330, 0, 0, 0, 0 }, { -1, 18, 11, 13, -1 }, true },
	// 18
	{ { 3330, 429, 3105, 3104, 4747, 0, 0, 0, 0 }, { 3330, 429, 4747, 0, 0, 0, 0, 0, 0 }, { 17, 20, 21, 19, -1 }, true },
	// 19
	{ { 3104, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { 3104, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { -1, -1, -1, 18, -1 }, true },
	// 20
	{ { 3105, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { 3105, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { 18, -1, -1, -1, -1 }, true },
	// 21
	{ { 3106, 429, 3105, 3330, 4747, 0, 0, 0, 0 }, { 3106, 429, 3330, 4747, 0, 0, 0, 0, 0 }, { 15, 22, 18, -1, -1 }, true },
	// 22
	{ { 106, 3927, 429, 0, 0, 0, 0, 0, 0 }, { 106, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, 23, -1, 22, -1 }, true },
	// 23
	{ { 2805, 0, 0, 0, 0, 0, 0, 0, 0 }, { 2805, 0, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, 25, 26, -1 }, true },
	// 24
	{ { 106, 3242, 429, 0, 0, 0, 0, 0, 0 }, { 106, 3242, 429, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, 3 }, true },
	// 25
	{ { 2887, 429, 0, 0, 0, 0, 0, 0, 0 }, { 2887, 429, 0, 0, 0, 0, 0, 0, 0 }, { 23, -1, -1, -1, -1 }, true },
	// 26
	{ { 2886, 429, 3106, 183, 0, 0, 0, 0, 0 }, { 2886, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, 24, 23, -1, -1 }, true },
	// 27
	{ { 0, 429, 0, 0, 0, 0, 0, 0, 0 }, { 0, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, -1, -1, -1, -1 }, true },
	// 28
	{ { 3242, 429, 0, 0, 0, 0, 0, 0, 0 }, { 3242, 429, 0, 0, 0, 0, 0, 0, 0 }, { -1, 29, 29, 29, -1 }, false },
	// 29
	{ { 3290, 429, 702, 183, 3242, 0, 0, 0, 0 }, { 3290, 429, 3242, 702, 0, 0, 0, 0, 0 }, { 28, -1, -1, -1, -1 }, false },
};

// the main scene of a stage (Stage_start 43AD00), 0 takes the first scene of the table
int mainSceneOf(int stage) {
	switch (stage) {
	case 0:
		return 1673;
	case 1:
		return 568;
	case 2:
		return 135;
	case 3:
		return 183;
	case 4:
		return 842;
	case 5:
		return 2917;
	case 6:
		return 2835;
	case 7:
		return 2860;
	case 8:
		return 3180;
	case 9:
		return 3229;
	case 12:
		return 2962;
	case 14:
		return 2950;
	case 16:
		return 2937;
	case 19:
		return 3104;
	case 20:
		return 3105;
	case 21:
		return 3106;
	case 22:
	case 24:
		return 106;
	case 23:
		return 2805;
	case 25:
		return 2887;
	case 26:
		return 2886;
	case 28:
		return 3242;
	case 29:
		return 3290;
	default:
		return 0;
	}
}

bool isPlaying(Sound *music) {
	return music && music->buffer() && (music->buffer()->status() & SoundBuffer::kStatusPlaying);
}

}

const StageTable &Game::table(int stage) {
	const int index = (stage >= 0 && stage < kStages) ? stage : 0;

	if (!g_ngi->isDemo())
		return kStageTables[index];

	// the table of the exits in the Polish demo (dword_4CDB28): the stage 5 goes to 22, the stage
	// 26 to 23, the stages 22, 23 and 25 as in the full game, all others have no exit
	static StageTable demoTables[kStages];
	static bool ready = false;

	if (!ready) {
		for (int i = 0; i < kStages; i++) {
			demoTables[i] = kStageTables[i];

			for (int e = 0; e < StageTable::kExits; e++)
				demoTables[i]._next[e] = -1;
		}

		for (int i = 0; i < 5; i++) {
			const int s = kDemoStages[i];

			for (int e = 0; e < StageTable::kExits; e++)
				demoTables[s]._next[e] = kStageTables[s]._next[e];
		}

		demoTables[5]._next[2] = 22;
		demoTables[26]._next[1] = -1;
		ready = true;
	}

	return demoTables[index];
}

void Game::registerStage(int stage, StageCode code) {
	if (stage < 0 || stage >= kStages)
		return;

	_stageInits[stage] = code;
}

// Game_start (43B690): the files of the game folder, the inventory, the first stage
bool Game::start(int stage) {
	_sound._music = nullptr;
	_volumeSaved = _sound._musicVolume;

	if (stage > 0 && stage != 10)
		_parrotPresent = true;

	loadDifficulty();

	// the Polish demo (43B200) plays the stages 5, 22, 23, 25 and 26 only
	if (g_ngi->isDemo()) {
		bool found = false;

		for (int i = 0; i < 5; i++)
			found |= kDemoStages[i] == stage;

		if (!found)
			stage = kDemoStages[0];
	} else if (static_cast<uint>(stage) >= 0x7C) {
		stage = 0;
	}

	_statusBar.reset(new StatusBar(*this));

	// the inventory of the stage is the file "<stage>.inv" when the folder has it
	Common::String file = _inventoryFile;

	if (file == "0000.inv") {
		const Common::String own = Common::String::format("%d.inv", stage);

		if (Common::File::exists(Common::Path(own)))
			file = own;
	}

	_statusBar->_inventory->load(file);
	_picker.reset(new RandomPicker(9));

	_status = sceneById(965);

	if (_status)
		_status->reset();

	// Scene_selectLibHandle (46B9B0) of the scene 1658, then small.nft
	loadFont();
	_stage = stage;
	loadDialogTexts();
	startStage();

	return true;
}

// the font of the texts: small.nft of the library of the scene 1658
void Game::loadFont() {
	Scene *top = sceneById(1658);

	_font.clear();

	if (!top || !top->_libHandle)
		return;

	Common::ScopedPtr<Common::SeekableReadStream> stream(top->_libHandle->createReadStreamForMember(Common::Path("small.nft")));

	if (stream) {
		_font.resize(stream->size());
		stream->read(_font.data(), _font.size());
	}
}

// the sounds of the scene and of the scenes that share theirs (Stage_loadScenes 43A4B0)
void Game::buildSoundStack() {
	const int sceneId = _scene->_sceneId;
	SoundList *own = _sound.list(sceneId);

	_sound._lists.clear();

	if (own)
		_sound._lists.push_back(own);

	struct Pusher {
		Game &_game;

		void add(int id) {
			_game.sceneById(id);
			_game._sound._lists.push_back(_game._sound.list(id));
		}
	} push = {*this};

	bool common = false;

	switch (sceneId) {
	case 183:
		push.add(702);
		common = true;
		break;

	case 135:
	case 106:
	case 568:
	case 702:
	case 1673:
	case 2860:
	case 2886:
	case 2887:
	case 2917:
	case 2937:
	case 2950:
	case 2962:
	case 3104:
	case 3105:
	case 3106:
	case 3180:
	case 3229:
	case 3242:
	case 3290:
	case 3330:
	case 3331:
	case 3403:
	case 3404:
	case 3418:
		common = true;
		break;

	case 842:
		push.add(702);
		break;

	case 2835:
		push.add(842);
		break;

	default:
		break;
	}

	if (common) {
		sceneById(429);

		if (_sound.list(429))
			push.add(429);
	}

	if (_stage == 24)
		push.add(3242);

	sceneById(1658);

	if (_sound.list(1658))
		push.add(1658);
}

// Fade_loadTables (440EF0): the tables of the library, none for an empty name
void Game::loadFadeTables(const Common::String &library, bool apply) {
	_fade.clear();

	if (library.empty()) {
		if (apply && _play)
			_play->setFadeTable(nullptr);

		return;
	}

	NlLibrary lib{Common::Path(library)};
	Common::Array<byte> data;

	if (!lib.isOpen() || !lib.load(0, data) || !_fade.load(data.data(), data.size()))
		return;

	if (apply && _play)
		_play->setFadeTable(&_fade);
}

// Stage_loadScenes (43A4B0): the scenes of the stage, the sound lists, the code of the stage
void Game::loadStageScenes() {
	if (_scene)
		unloadScene();

	if (!_sceneOfStage)
		_sceneOfStage = table(_stage)._scenes[0];

	switch (_stage) {
	case 0:
	case 1:
	case 2:
	case 3:
	case 5:
	case 8:
	case 9:
	case 11:
	case 12:
	case 13:
	case 14:
	case 15:
	case 16:
	case 17:
	case 18:
	case 19:
	case 20:
	case 21:
	case 23:
	case 25:
	case 26:
	case 28:
	case 29:
		loadFadeTables("fade.nl", _loadingActive);
		_scene = sceneById(_sceneOfStage);
		break;

	case 22:
		loadFadeTables("fadel.nl", _loadingActive);
		_scene = sceneById(_sceneOfStage);
		break;

	case 4:
	case 6:
	case 7:
	case 10:
	case 24:
		_scene = sceneById(_sceneOfStage);
		break;

	default:
		break;
	}

	if (!_scene)
		return;

	_scene->reset();

	if (_sound.enabled())
		buildSoundStack();

	if (_switchM)
		initStaticAnis(_scene);

	_status = sceneById(965);

	// dword_4E1924 and dword_4EF71C are set before the code of the stage
	resetAmbientMessages();
	if (_stageInits[_stage])
		_stageInits[_stage](*this);
	else if (_stage != 10 && _stage != 27)
		warning("STUB/untested: stage %d has no code (scene %d)", _stage, _sceneOfStage);

	// the pictures of the scene 1658 wait above the view, the picture of the stage is at 5
	Scene *waiting = sceneById(1658);

	if (waiting) {
		for (uint i = 0; i < waiting->_pictureObjects.size(); i++)
			waiting->_pictureObjects[i]->setPos(static_cast<int>(waiting->_pictureObjects[i]->_x), -100);

		PictureObject *picture = waiting->pictureById(_stagePictureId, 0);

		if (picture)
			picture->setPos(static_cast<int>(picture->_x), 5);
	}

	if (_sound.directSound()) {
		if (_sound._music && !isPlaying(_sound._music))
			_sound._music->load();

		if (_music2)
			_music2->load();
	}

	_sound._ticksPerSecond = 12;
}

// Stage_start (43AD00)
void Game::startStage() {
	_sound._minVolume = -3000;
	_sceneOfStage = mainSceneOf(_stage);

	bool loadingScreen = false;
	Sound *kept = nullptr;

	if (_keepMusic) {
		kept = _sound._music;
		_sound._music = nullptr;
	}

	if (_scene && _loadScreen) {
		showCursor(false);
		drawLoadingScreen(!_forced, true);
		loadingScreen = true;
	}

	_loadingActive = loadingScreen;

	// the loader of the original is a thread: here it runs to its end and the bar is drawn once
	loadStageScenes();

	if (loadingScreen && _loadingPicture) {
		drawLoadingBar(790);
	}

	dropKeys();

	// crash guard: the original restores the music even when its scene went with the unload
	if (_keepMusic && (!kept || _sound.owns(kept)))
		_sound._music = kept;

	Sound *music = _sound._music;

	if (loadingScreen) {
		if (music) {
			music->load();

			if (!_keepMusic && music->buffer())
				music->buffer()->setVolume(SoundBuffer::kVolumeMin);
		}

		if (_music2) {
			_music2->load();

			if (_music2->buffer()) {
				_music2->buffer()->setVolume(_sound._musicVolume);

				if (_sound._musicVolume > _sound._minVolume && !isPlaying(_music2))
					_music2->play(1);
			}
		}

		music = _sound._music;

		if (music && _sound._musicVolume > _sound._minVolume && !isPlaying(music))
			music->play(1);

		setScenePalette(_scene, true, true);
		renderStatusPanel();
		setWaitCursor();
	} else {
		if (_sound.directSound()) {
			if (music) {
				if (isPlaying(music)) {
					music->buffer()->setVolume(_sound._musicVolume);
				} else {
					music->load();

					if (music->buffer()) {
						music->buffer()->setVolume(_sound._musicVolume);

						if (_sound._musicVolume > _sound._minVolume)
							music->play(1);
					}
				}
			}

			if (_music2) {
				_music2->load();

				if (_music2->buffer()) {
					_music2->buffer()->setVolume(_sound._musicVolume);

					if (_sound._musicVolume > _sound._minVolume)
						_music2->play(1);
				}
			}
		}

		setScenePalette(_scene, false, true);
		renderStatusPanel();
	}

	updateCursorVisibility();
	_hintCountdown = 0;
	_forced = false;
	_loadingPicture = nullptr;
	_prevStage = _stage;
	_menuAllowed = _stage < 121;
	_stageLoaded = true;
	_keepMusic = false;
}

// the bar of the loading screen: the frame, the bar up to the position, the picture on it
void Game::drawLoadingBar(int position) {
	_play->rectangle(kColorBlack, 0, 0, 800, 600);
	_play->rectangle(kBarBlue, 7, 463, 793, 479);
	_play->rectangle(kColorBlack, 8, 464, 792, 478);
	_play->rectangle(kBarGreen, 10, 466, position, 476);

	if (_loadingPicture)
		drawTexture(*this, _loadingPicture->_picture, _loadingPicture->_x, _loadingPicture->_y, 0, 0);

	flush(*_play);
}

// Stage_drawLoadingScreen (43A300)
void Game::drawLoadingScreen(bool fade, bool fadeToBlack) {
	byte zero[1024] = {};

	if (fade)
		fadePalette(0, 256, -1, true);
	else if (fadeToBlack)
		fadePalette(0, 256, -1, false);
	else
		setPalette(zero);

	_play->rectangle(kColorBlack, 0, 0, 800, 600);
	_top->rectangle(kColorBlack, 0, 0, 800, 40);
	_bottom->rectangle(kColorBlack, 0, 0, 800, 600);
	flush(*_top);
	flush(*_bottom);

	Scene *waiting = sceneById(2316);
	PictureObject *picture = waiting ? waiting->pictureById(2454, 0) : nullptr;

	// crash guard: the original takes the picture without a test
	if (picture) {
		picture->setPos(g_ngi->_sceneRect.left + 380, g_ngi->_sceneRect.top + 220);
		drawTexture(*this, picture->_picture, picture->_x, picture->_y, 0, 0);
	}

	flush(*_play);

	if (waiting)
		setScenePalette(waiting, false, false);

	_loadingPicture = picture;
}

// Stage_updateCursorVisibility (43ACB0)
void Game::updateCursorVisibility() {
	showCursor(_stage != 22 && _stage != 24);
}

// Cursor_setWait (456F20)
void Game::setWaitCursor() {
	setCursor(kCursorTime);
}

// Stage_advance (43E420)
void Game::advance(int stage) {
	_advancePending = false;

	const int next = (_exitCode > -1) ? table(_stage)._next[_exitCode] : -1;

	if ((_autoAdvance && next > -1) || stage > -1) {
		_loadScreen = table(_stage)._loadScreen;
		_prevStage = _stage;
		_handler = globalHandler;

		if (stage <= -1) {
			_stage = next;

			// the Polish demo (43DFA0): two items of the inventory are spent after a stage
			if (g_ngi->isDemo()) {
				_statusBar->_inventory->setItemState(7, 2);
				_statusBar->_inventory->setItemState(1, 2);
			}
		} else {
			_stage = stage;
			_loadScreen = true;
			_forced = true;
		}

		startStage();

		if (_stage == 113 || _stage == 121)
			_status = nullptr;
	} else {
		if (_autoAdvance)
			fadePalette(0, 256, -1, false);

		postClose();
	}
}

// Scene_end (43E3B0)
void Game::sceneEnd() {
	if (_menu && _menu->_state == InterfaceMenu::kQuit) {
		_menu.reset();
		postWindowMessage(0x10, 0);
	} else {
		_advancePending = true;
	}
}

// off_4E1BD0: the flag that a stage reads for its help, the bits of the progress flags
// (dword_4EFA74 to 4EFA88)
bool Game::helpFlag(int stage) const {
	// per stage: -1 no flag, -2 the parrot is with the hero, else the bit of the progress flags
	static const int8 kBits[kStages] = {
		-2, -1, -1, 7, 7, -1, -1, -1, -1, -1,
		-1, -1, -1, -1, 0, -1, 1, 2, 2, 4,
		3, -1, -1, -1, -1, -1, -1, -1, -1, -1
	};

	if (stage < 0 || stage >= kStages || kBits[stage] == -1)
		return false;

	if (kBits[stage] == -2)
		return _parrotPresent;

	return (_progressFlags >> kBits[stage]) & 1;
}

// Help_getTopicId (43A220)
int Game::helpTopic() {
	int topic = _stage;

	if (helpFlag(_stage))
		topic += 40;

	if (_stage == 1) {
		if (_statusBar->_inventory->itemState(0) == 2)
			topic += 40;
	} else if (_stage == 28 && _statusBar->_inventory->itemState(14) == 2) {
		topic += 40;
	}

	return topic;
}

// Menu_getTypeForScene (440E00)
int Game::menuType() const {
	const int sceneId = _scene ? _scene->_sceneId : 0;

	switch (sceneId) {
	case 842:
	case 2835:
		return 3;

	case 106:
		return _menuVariant ? 2 : 1;

	case 2805:
	case 2860:
		return 0;

	case 4747:
	case 4860:
		return 4;

	default:
		return 2;
	}
}

// the exe writes game.lvl at the end of the run
void Game::saveProgress() {
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving("game.lvl"));

	if (!file)
		return;

	const Common::String text = Common::String::format("%d\n\n", _difficulty);

	file->write(text.c_str(), text.size());
}

// the first line of game.lvl: 1 to 3 (Game_start)
void Game::loadDifficulty() {
	Common::ScopedPtr<Common::SeekableReadStream> saved(g_system->getSavefileManager()->openForLoading("game.lvl"));
	Common::File file;
	Common::SeekableReadStream *stream = saved.get();
	Common::String line;

	if (!stream && file.open(Common::Path("game.lvl")))
		stream = &file;

	if (stream && readLine(*stream, line))
		_difficulty = CLIP(atoi(line.c_str()), 1, 3);
}

} // End of namespace Barmalei2000

} // End of namespace NGI

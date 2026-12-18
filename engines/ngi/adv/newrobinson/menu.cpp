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

#include "common/file.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

namespace {

// the rectangles of the menu, left, top, right and bottom (the globals 46D150 .. 46D2B0)
const int kNewGame[4] = { 214, 62, 449, 95 };
const int kContinue[4] = { 214, 104, 449, 137 };
const int kLoad[4] = { 214, 147, 449, 180 };
const int kSave[4] = { 214, 190, 449, 223 };
const int kExit[4] = { 214, 233, 449, 266 };
const int kSfxSlider[4] = { 234, 292, 429, 326 };
const int kMusicSlider[4] = { 234, 351, 429, 387 };
const int kSpeedSlider[4] = { 234, 413, 429, 449 };
const int kOk[4] = { 41, 436, 281, 471 };
const int kCancel[4] = { 362, 436, 600, 470 };
const int kSlots[12][4] = {
	{ 16, 50, 144, 146 }, { 176, 50, 304, 146 }, { 336, 50, 464, 146 }, { 496, 50, 624, 146 },
	{ 16, 180, 144, 276 }, { 176, 180, 304, 276 }, { 336, 180, 464, 276 }, { 496, 180, 624, 276 },
	{ 16, 310, 144, 406 }, { 176, 310, 304, 406 }, { 336, 310, 464, 406 }, { 496, 310, 624, 406 }
};

enum {
	kMain = 0,
	kSaving = 1,
	kLoading = 2
};

// the menu of the options: the main page, the 12 slots to save and the 12 to load
class OptionsMenu {
public:
	explicit OptionsMenu(Game &game) : _game(game) {}

	bool create();
	void run();
	void destroy();

private:
	bool inside(const int *box) const {
		return Game::containsPoint(_mouse.x, _mouse.y, box[0], box[1], box[2], box[3]);
	}

	void pump();
	void drawBackground();
	void draw();
	void present();
	void onLButtonDown();
	void onLButtonUp();
	void saveGame();
	void loadGame();
	void loadThumbnails();
	void putSlot(int slot, const NgbPtr &picture);

	Game &_game;
	Common::Point _mouse;
	NlLibrary *_lib = nullptr;

	NgbPtr _newPressed;
	NgbPtr _continuePressed;
	NgbPtr _loadPressed;
	NgbPtr _savePressed;
	NgbPtr _exitPressed;
	NgbPtr _knob;
	NgbPtr _saveOkPressed;
	NgbPtr _saveCancelPressed;
	NgbPtr _loadOkPressed;
	NgbPtr _loadCancelPressed;
	NgbPtr _mainBackground;
	NgbPtr _saveBackground;
	NgbPtr _loadBackground;
	NgbPtr _emptySlot;
	Common::Array<byte> _mainPalette;
	Common::Array<byte> _savePalette;
	Common::Array<byte> _loadPalette;
	Common::Array<byte> _emptyPalette;
	NgbPtr _shot;
	Common::Array<byte> _shotFrame;
	FadeTable _fade;
	Common::SharedPtr<Vrt> _full;
	Common::SharedPtr<Vrt> _strip;
	Common::SharedPtr<Vrt> _slotCtx[12];
	NgbPtr _thumb[12];
	SoundPtr _slider;

	int _state = kMain;
	int _sfxPos = 0;
	int _musicPos = 0;
	int _speedPos = 0;
	int _selected = 0;
	int _last = 0;
	uint32 _clickTime = 0;
	bool _down = false;
	bool _running = true;
	bool _redraw = true;
	bool _doubleClick = false;
	bool _redrawAll = true;
};

// OptionsMenu_create (405FC0)
bool OptionsMenu::create() {
	// the picture of the scene is the preview of the slot that is saved
	Common::Array<byte> screen;

	_game.scene()._ctx->getCmp(screen);

	NgbPtr full(new Ngb());

	full->load(screen.data(), screen.size());

	Vrt thumbCtx(0, 0, kSlots[0][2] - kSlots[0][0], kSlots[0][3] - kSlots[0][1], 256);

	thumbCtx.stretchNgb(*full, 0, 0, kSlots[0][2] - kSlots[0][0], kSlots[0][3] - kSlots[0][1]);
	thumbCtx.getCmp(_shotFrame);
	_shot.reset(new Ngb());
	_shot->load(_shotFrame.data(), _shotFrame.size());

	_lib = new NlLibrary(_game._dataDir.join("options.dat"));

	if (!_lib->isOpen()) {
		warning("OptionsMenu::create: no options.dat");

		return false;
	}

	Common::Array<byte> fade;

	_lib->load(18, fade);
	_fade.load(fade.data(), fade.size());

	for (int i = 0; i < 12; i++) {
		const int *box = kSlots[i];

		_slotCtx[i].reset(new Vrt(box[0], box[1], box[2] - box[0], box[3] - box[1], 768));
		_slotCtx[i]->setFadeTable(&_game.scene()._fade);
		_slotCtx[i]->setFadeRatio(0.4f);
	}

	if (_game._soundOn) {
		Common::File file;
		Common::Array<byte> wave;

		if (file.open(_game._dataDir.join("slider.wav"))) {
			wave.resize(file.size());
			file.read(wave.data(), wave.size());
			_slider.reset(new Sound(wave, 1, Audio::Mixer::kSFXSoundType));
			_slider->setParams(0, _game.musicVolume(), 0);
			_slider->play(Sound::kLoop);
		}
	}

	_newPressed = loadPicture(*_lib, 0);
	_continuePressed = loadPicture(*_lib, 1);
	_loadPressed = loadPicture(*_lib, 2);
	_savePressed = loadPicture(*_lib, 3);
	_exitPressed = loadPicture(*_lib, 4);
	_knob = loadPicture(*_lib, 5);
	_saveOkPressed = loadPicture(*_lib, 6);
	_saveCancelPressed = loadPicture(*_lib, 7);
	_loadOkPressed = loadPicture(*_lib, 8);
	_loadCancelPressed = loadPicture(*_lib, 9);
	_mainBackground = loadPicture(*_lib, 10);
	_lib->load(11, _mainPalette);
	_saveBackground = loadPicture(*_lib, 12);
	_lib->load(13, _savePalette);
	_loadBackground = loadPicture(*_lib, 14);
	_lib->load(15, _loadPalette);
	_emptySlot = loadPicture(*_lib, 16);
	_lib->load(17, _emptyPalette);

	_full.reset(new Vrt(0, 0, 640, 480, 768));
	_strip.reset(new Vrt(0, 420, 640, 480, 512));
	_state = kMain;
	_running = true;
	_down = false;
	_sfxPos = kSfxSlider[0] + (kSfxSlider[2] - kSfxSlider[0]) * _game._sfxVolume / 5000 - 14;
	_musicPos = kMusicSlider[0] + (kMusicSlider[2] - kMusicSlider[0]) * _game._musicVolume / 5000 - 14;
	_speedPos = kSpeedSlider[0] + (kSpeedSlider[2] - kSpeedSlider[0]) * _game._sliderThird / 10000 - 14;
	_game.setWaitCursor();
	loadThumbnails();
	_redraw = true;
	_selected = 0;
	_last = 0;
	_redrawAll = true;
	_doubleClick = false;
	_clickTime = _game.timeNow();

	return true;
}

// OptionsMenu_destroy (406830)
void OptionsMenu::destroy() {
	delete _lib;
	_lib = nullptr;
	_slider.reset();
	_game._menuActive = 0;

	for (int type = 0; type < 2; type++) {
		const Common::EventType kind = type == 0 ? Common::EVENT_LBUTTONDOWN : Common::EVENT_LBUTTONUP;

		for (Common::List<Common::Event>::iterator it = _game._events.begin(); it != _game._events.end();) {
			if (it->type == kind)
				it = _game._events.erase(it);
			else
				++it;
		}
	}
}

// OptionsMenu_run (406AE0)
void OptionsMenu::run() {
	while (_running && !g_ngi->shouldQuit()) {
		_mouse = g_system->getEventManager()->getMousePos();
		pump();

		if (!_running)
			return;

		if (_redraw || _down) {
			drawBackground();
			draw();
			present();
			_redraw = false;
		}

		g_system->updateScreen();
		g_system->delayMillis(10);
	}

	_game.adjustScriptSoundDelays();
	_game.applySoundVolume();
}

// OptionsMenu_drawBackground (406BA0)
void OptionsMenu::drawBackground() {
	if (_state == kMain) {
		if (_mainBackground)
			_full->putNgb(*_mainBackground);
	} else if (_state == kSaving) {
		if (_saveBackground)
			_strip->putNgb(*_saveBackground);
	} else if (_state == kLoading) {
		if (_loadBackground)
			_strip->putNgb(*_loadBackground);
	}
}

// OptionsMenu_pumpMessage (406C30): one message of the window
void OptionsMenu::pump() {
	_game.pumpEvents();

	if (_game._events.empty())
		return;

	const Common::Event event = _game._events.front();

	_game._events.pop_front();

	if (event.type == Common::EVENT_KEYDOWN) {
		_running = false;
	} else if (event.type == Common::EVENT_LBUTTONDOWN) {
		_mouse = event.mouse;

		if (_game.timeNow() - _clickTime < 300)
			_doubleClick = true;

		_clickTime = _game.timeNow();
		_down = true;
		_redraw = true;
		onLButtonDown();
	} else if (event.type == Common::EVENT_LBUTTONUP) {
		_mouse = event.mouse;
		_down = false;
		_redraw = true;
		onLButtonUp();
	}
}

// the picture of a slot goes to its context: the selected one as it is, the others shaded
void OptionsMenu::putSlot(int slot, const NgbPtr &picture) {
	if (!picture)
		return;

	picture->setOrigin(0, 0);

	if (slot == _selected)
		_slotCtx[slot]->putNgb(*picture);
	else
		_slotCtx[slot]->putShadedNgb(*picture);
}

// OptionsMenu_draw (406DC0)
void OptionsMenu::draw() {
	if (_state == kMain) {
		if (inside(kNewGame)) {
			if (_down && _newPressed)
				_full->putNgb(*_newPressed);
		} else if (inside(kContinue)) {
			if (_down && _continuePressed)
				_full->putNgb(*_continuePressed);
		} else if (inside(kLoad)) {
			if (_down && _loadPressed)
				_full->putNgb(*_loadPressed);
		} else if (inside(kSave)) {
			if (_down && !_game._firstRun && _savePressed)
				_full->putNgb(*_savePressed);
		} else if (inside(kExit)) {
			if (_down && _exitPressed)
				_full->putNgb(*_exitPressed);
		} else if (inside(kSfxSlider)) {
			if (_down) {
				_sfxPos = _mouse.x - 14;
				_game._sfxVolume = 5000 * (_sfxPos - kSfxSlider[0] + 14) / (kSfxSlider[2] - kSfxSlider[0]);
			}

			if (_game._soundOn && _slider)
				_slider->setParams(0, _game.sfxVolume(), 0);
		} else if (inside(kMusicSlider)) {
			if (_down) {
				_musicPos = _mouse.x - 14;
				_game._musicVolume = 5000 * (_musicPos - kMusicSlider[0] + 14) / (kMusicSlider[2] - kMusicSlider[0]);
			}

			// auto-accepted crash guard: the music is not tested in the original
			if (_game._soundOn && _game._music)
				_game._music->setParams(0, _game.musicVolume(), 0);
		} else if (inside(kSpeedSlider) && _down) {
			_speedPos = _mouse.x - 14;
			_game._sliderThird = 10000 * (_speedPos - kSpeedSlider[0] + 14) / (kSpeedSlider[2] - kSpeedSlider[0]);
			_game._speedIndex = _game._sliderThird / 1000;

			if (_game._speedIndex >= 1) {
				if (_game._speedIndex > 10)
					_game._speedIndex = 10;
			} else {
				_game._speedIndex = 1;
			}
		}

		if (_knob) {
			_knob->setOrigin(_sfxPos, 295);
			_full->putNgb(*_knob);
			_knob->setOrigin(_musicPos, 355);
			_full->putNgb(*_knob);
			_knob->setOrigin(_speedPos, 416);
			_full->putNgb(*_knob);
		}

		return;
	}

	const NgbPtr &okPressed = _state == kSaving ? _saveOkPressed : _loadOkPressed;
	const NgbPtr &cancelPressed = _state == kSaving ? _saveCancelPressed : _loadCancelPressed;

	if (inside(kOk)) {
		if (_down && okPressed)
			_strip->putNgb(*okPressed);
	} else if (inside(kCancel) && _down && cancelPressed) {
		_strip->putNgb(*cancelPressed);
	}

	if (_shot) {
		_shot->setOrigin(kSlots[_selected][0], kSlots[_selected][1]);
		_full->putNgb(*_shot);
	}

	for (int i = 0; i < 12; i++) {
		if (_thumb[i]) {
			putSlot(i, _thumb[i]);
		} else {
			_slotCtx[i]->setFadeTable(&_fade);
			_slotCtx[i]->setFadeRatio(0.4f);
			putSlot(i, _emptySlot);
			_slotCtx[i]->setFadeTable(&_game.scene()._fade);
			_slotCtx[i]->setFadeRatio(0.4f);
		}
	}
}

// OptionsMenu_present (408000)
void OptionsMenu::present() {
	if (_state == kMain) {
		_game.setPalette(_mainPalette);
		_game.flush(*_full);

		return;
	}

	_game.setPalette(_state == kSaving ? _savePalette : _loadPalette);
	_game.flush(*_strip);
	_game.setPalette(_game.scene()._palette);

	Common::Array<int> slots;

	if (_redrawAll) {
		for (int i = 0; i < 12; i++)
			slots.push_back(i);
	} else {
		slots.push_back(_selected);
		slots.push_back(_last);
	}

	for (uint k = 0; k < slots.size(); k++) {
		const int i = slots[k];

		if (_thumb[i]) {
			if (_redrawAll)
				_game.setPalette(_game.scene()._palette);

			_game.flush(*_slotCtx[i]);
		} else {
			_game.setPalette(_emptyPalette);
			_game.flush(*_slotCtx[i]);
			_game.setPalette(_game.scene()._palette);
		}
	}

	_redrawAll = false;
	_last = _selected;
}

// OptionsMenu_onLButtonDown (408590)
void OptionsMenu::onLButtonDown() {
	if (_state == kMain)
		return;

	for (int i = 0; i < 12; i++) {
		if (inside(kSlots[i]))
			_selected = i;
	}

	if (!_doubleClick)
		return;

	if (_state == kSaving) {
		saveGame();
		_doubleClick = false;
		_running = false;
	} else {
		if (_thumb[_selected]) {
			loadGame();
			_running = false;
		}

		_doubleClick = false;
	}
}

// the keys and the release of the button that wait are dropped
static void dropKeysAndRelease(Game &game) {
	game.pumpEvents();

	for (Common::List<Common::Event>::iterator it = game._events.begin(); it != game._events.end();) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP || it->type == Common::EVENT_LBUTTONUP)
			it = game._events.erase(it);
		else
			++it;
	}
}

// OptionsMenu_onLButtonUp (407A90)
void OptionsMenu::onLButtonUp() {
	if (_state == kSaving) {
		if (!_game._firstRun) {
			if (inside(kCancel)) {
				_state = kMain;
			} else if (inside(kOk)) {
				saveGame();
				_running = false;
			}
		}

		return;
	}

	if (_state == kLoading) {
		if (inside(kCancel)) {
			_state = kMain;
		} else if (inside(kOk)) {
			if (_thumb[_selected]) {
				loadGame();
				_running = false;
			}
		}

		return;
	}

	if (inside(kNewGame)) {
		if (!_game._firstRun)
			_game.loadBegin();

		_running = false;
		dropKeysAndRelease(_game);
	} else if (inside(kContinue)) {
		_running = false;
		dropKeysAndRelease(_game);
	} else if (inside(kLoad)) {
		_state = kLoading;

		if (_loadBackground)
			_full->putNgb(*_loadBackground);

		_game.setPalette(_loadPalette);
		_game.flush(*_full);
		_redrawAll = true;
		dropKeysAndRelease(_game);
	} else if (inside(kSave) && !_game._firstRun) {
		_state = kSaving;

		if (_saveBackground)
			_full->putNgb(*_saveBackground);

		_game.setPalette(_savePalette);
		_game.flush(*_full);
		_redrawAll = true;
		dropKeysAndRelease(_game);
	} else if (inside(kExit)) {
		_running = false;
		_game._endGame = 1;
	}
}

// OptionsMenu_saveGame (4087A0): the preview and the state go to the slot
void OptionsMenu::saveGame() {
	_game.scene().clearAndPresent(_game);
	_game.saveSlot(_selected, Common::String::format("Slot %d", _selected + 1), false, _shotFrame);
	dropKeysAndRelease(_game);
}

// OptionsMenu_loadGame (408940)
void OptionsMenu::loadGame() {
	_game.scene().clearAndPresent(_game);
	_game.loadSlot(_selected);
	dropKeysAndRelease(_game);
}

// OptionsMenu_loadThumbnails (408A10): the previews of the slots that have a save
void OptionsMenu::loadThumbnails() {
	for (int i = 0; i < 12; i++) {
		_thumb[i].reset();

		Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(i)));

		if (!file)
			continue;

		Common::Array<byte> frame;
		uint32 at;

		if (!Game::readSlot(*file, frame, at) || frame.empty())
			continue;

		NgbPtr picture(new Ngb());

		if (picture->load(frame.data(), frame.size()))
			_thumb[i] = picture;
	}
}

} // End of anonymous namespace

// OptionsMenu_create, OptionsMenu_run, OptionsMenu_destroy
void Game::runOptionsMenu() {
	OptionsMenu menu(*this);

	if (menu.create())
		menu.run();

	menu.destroy();
}

// OptionsMenu_show (4097A0)
void Game::showMenu() {
	OptionsMenu menu(*this);
	const bool created = menu.create();

	_menuPending = 0;
	CursorMan.showMouse(true);

	if (created)
		menu.run();

	_firstRun = 0;
	menu.destroy();
}

} // End of namespace Newrobinson

} // End of namespace NGI

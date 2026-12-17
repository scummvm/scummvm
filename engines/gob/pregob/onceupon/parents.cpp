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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "common/scummsys.h"

#ifdef USE_TTS
#include "common/system.h"
#endif

#include "gob/draw.h"
#include "gob/gob.h"
#include "gob/pregob/gctfile.h"
#include "gob/sound/sound.h"
#include "gob/surface.h"
#include "gob/util.h"
#include "gob/video.h"

#include "gob/pregob/onceupon/assets.h"
#include "gob/pregob/onceupon/dwelling.h"
#include "gob/pregob/onceupon/onceupon.h"
#include "gob/pregob/onceupon/parents.h"

namespace Gob {

namespace OnceUpon {

const char *Parents::Movie::kSound[kSoundCount] = {
	"rire.snd", // kSoundCackle
	"tonn.snd"  // kSoundThunder
};

// Both games rewind at these gates until 100 movie frames have elapsed.
// SEQFile increments the written frame before drawing the next frame.
const uint16 Parents::Movie::kHoldFrames[kHoldCount][2] = {
	{ 77,  72}, {109, 105}, {145, 141}, {454, 446},
	{464, 456}, {474, 466}, {484, 476}
};

// The cabin and castle movies have distinct cues in both titles.
// Thunder follows each flash by 15 movie frames.
const uint16 Parents::Movie::kLightningFrames[2][9] = {
	{188, 228, 237, 257, 275, 426, 0xFFFF, 0xFFFF, 0xFFFF},
	{209, 216, 237, 248, 272, 277, 403, 408, 417}
};

Parents::Movie::Movie(OnceUpon &game, const Common::String &seq, GCTFile &caption) :
	SEQFile(game._vm, seq), _game(game), _house(game._progress.house), _gct(&caption),
	_frameCounter(0), _finished(false),
	_textItem(0), _textStart(0),
	_sequenceUpdating(false), _textFramePending(false), _waitingText(false) {
	for (int i = 0; i < kSoundCount; i++)
		Assets::loadSample(_vm, _sounds[i], kSound[i]);
}

Parents::Movie::~Movie() {
	// The mixer borrows these samples until playback is stopped.
	for (uint i = 0; i < kSoundCount; ++i)
		_vm->_sound->blasterStop(0, &_sounds[i]);
}

void Parents::Movie::waitFrame() {
	_game.publishPreparedPage();
	if (isSuspended() || _game._pendingRestore || _vm->shouldQuit())
		return;
	_game.waitFrame();
}

void Parents::Movie::begin() {
	_frameCounter = 0;
	_sequenceUpdating = _textFramePending = false;
	_finished = false;
	_waitingText = false;
	_game._page.reset();
	_game.beginMovie(*this);
}

bool Parents::Movie::stepPlay() {
	if (isSuspended())
		return false;
	if (_finished)
		return false;
	if (!_waitingText || hasPublishedFrame()) {
		_sequenceUpdating = true;
		const bool playing = SEQFile::stepPlay();
		_sequenceUpdating = false;
		if (isSuspended())
			return false;
#ifdef USE_TTS
		if (isAborted() || _vm->shouldQuit())
			_game.cancelNarration();
		else
			_game.publishCaptionNarration();
		_game._narration.update(g_system->getMillis());
#endif
		return playing && !_finished;
	}
	if (_vm->shouldQuit() || isAborted())
		return false;

	// Native showTextItem finishes intermediate pages before the next SEQ frame.
	_vm->_util->processInput();
	if (isSuspended())
		return false;
	readMovieInput(0);
	if (isAborted())
		return false;
	if (_game.captionReady(_textStart))
		drawGCT(_textItem);
	_vm->_draw->blitInvalidated();
	_textFramePending = true;
	waitFrame();
	if (isSuspended())
		return false;
	_textFramePending = false;
#ifdef USE_TTS
	_game.publishCaptionNarration();
#endif
	return true;
}

void Parents::Movie::handleFrameEvent() {
	++_frameCounter;
	const uint16 frame = getFrame();
	const uint layout = (_house == 1 || _house == 2) ? 0 : 1;
	for (uint i = 0; i < ARRAYSIZE(kLightningFrames[0]); ++i) {
		const uint16 lightningFrame = kLightningFrames[layout][i];
		if (lightningFrame == 0xFFFF)
			break;
		if (frame == lightningFrame)
			lightningEffect();
		if (frame == lightningFrame + 15)
			playSound(kSoundThunder);
	}
	if (frame == (layout ? 332 : 340))
		playSound(kSoundCackle);
	switch (frame) {
	case 0:
		_vm->_draw->forceBlit();
		_game.fadeToTarget();
		break;

	case 4:
		drawGCT(0);
		break;

	case 55:
		drawGCT(3, true);
		break;

	case 79:
		_gct->selectLine(_house + 5, _vm->_rnd.getRandomNumber(2));
		drawGCT(_house + 5, true);
		break;

	case 110:
		_gct->selectLine(_house + 9, _vm->_rnd.getRandomNumber(1));
		drawGCT(_house + 9, true);
		break;

	case 146:
		drawGCT(17, true);
		break;

	case 198:
		drawGCT(13);
		break;

	case 445:
		drawGCT(14, true);
		break;

	case 455:
		drawGCT(18, true);
		break;

	case 465:
		drawGCT(19, true);
		break;

	case 475:
		drawGCT(20, true);
		break;

	default:
		break;
	}
}

void Parents::Movie::handleInput(int16 key, int16, int16, MouseButtons) {
	// SEQ forces its mouse sample up; reading uses down edges, never that level.
	_vm->_util->forceMouseButtonsSync();
	readMovieInput(key);
}

void Parents::Movie::readMovieInput(int16 key) {
	_game.readPagePresses(key);
	if (_game._page.menuRequested()) {
		_game._page.clearPress();
		abortPlay();
		return;
	}

	if (_waitingText)
		return;
	for (uint i = 0; i < kHoldCount; ++i) {
		if (getFrame() != kHoldFrames[i][0])
			continue;
		if (!_game.finishPage(_frameCounter >= 100))
			seekFrame(kHoldFrames[i][1]);
		return;
	}
	const uint16 lastFrame = (_house == 1 || _house == 2) ? 496 : 486;
	if (getFrame() > lastFrame && _game.finishPage(_frameCounter > 100))
		_finished = true;
}

void Parents::Movie::playSound(Sound sound) {
	_game.replaceSample(_sounds[sound], 0);
}

void Parents::Movie::lightningEffect() {
	const uint16 delay = _vm->getPlatform() == Common::kPlatformDOS ? 5 : 25;
	for (int i = 0; i < 5 && !_vm->shouldQuit(); i++) {
		_game.showTemporaryPalette(13);
		_vm->_video->retrace();
		_vm->_util->delay(delay);

		_game._palette.showTarget();
		_vm->_video->retrace();
		_vm->_util->delay(delay);
	}
}

void Parents::Movie::drawGCT(uint item, bool resetCounter) {
	int16 left, top, right, bottom;
	if (_gct->clear(*_vm->_draw->_backSurface, left, top, right, bottom))
		_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, left, top, right, bottom);
	const bool drawn = _gct->draw(*_vm->_draw->_backSurface, item, *_game._plettre, 10,
	                              left, top, right, bottom, _game._page.captionText());
	_game._page.prepareCaption(drawn);
	if (drawn) {
		_game._page.prepare(_gct->finished() ? ReadingPage::kReadingAny : ReadingPage::kReadingSpace);
		_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, left, top, right, bottom);
	}

	if (resetCounter)
		_frameCounter = 0;
	_textItem = item;
	_textStart = _game._clock.now();
	_waitingText = !_gct->finished();
}

Parents::Parents(OnceUpon &game) : _game(game), _cabin(false) {
}

Parents::~Parents() {
	if (_movie)
		releaseMovie(false);
	if (_dwelling)
		_game.setFrameRate(15);
}

void Parents::releaseMovie(bool fade) {
	_game.endMovie(*_movie);
	if (fade)
		_game.fadeOut();
	_movie.reset();
}

void OnceUpon::beginParents() {
	beginScene(kSceneParents);
	Parents *parents = new Parents(*this);
	_scene.reset(parents);
	parents->enter();
}

void Parents::enter() {
	_game.fadeOut();
	_game.hideCursor();
	_cabin = _game._progress.house == 1 || _game._progress.house == 2;
	_game._dwellingHotspots.enter(_cabin, _game._vm->getGameType() == kGameTypeAbracadabra);
	_game.setGamePalette(_cabin ? 14 : 15);
	_game.clearScreen();
	_text.reset(_game.loadStoryGCT(_game.getLocFile("mefait.gc")));
	_text->setText(1, _game._progress.name);
	_text->selectLine(2, _game._progress.house);
	_text->selectLine(4, _game._progress.house);
	_movie.reset(new Movie(_game, _cabin ? "parents.seq" : "parents2.seq", *_text));
	_movie->begin();
}

Section::Outcome Parents::step() {
	if (_dwelling)
		return _dwelling->step();
	const Outcome outcome = _movie->step();
	if (_game._pendingRestore)
		return kSectionRestore;
	if (outcome != kSectionComplete)
		return outcome;

	// The SEQ update has unwound. Release its captures, art and borrowed
	// samples before constructing the dwelling presentation.
	releaseMovie(true);
	if (_game._pendingRestore || _game._vm->shouldQuit())
		return _game._pendingRestore ? kSectionRestore : kSectionQuit;
	_game._page.reset();
	// GCTFile::reset() preserves the old background capture. Discard it
	// before the search caption captures its own background.
	_text->setArea(17, 18, 303, 41);
	_dwelling.reset(new DwellingSearch(_game, _cabin, *_text));
	_dwelling->begin();
	return kSectionContinue;
}

bool Parents::atSaveBoundary() const {
	return _movie && _movie->atSaveBoundary();
}

void Parents::suspendMovie() {
	if (_movie)
		_movie->suspendPlay();
}

bool Parents::activateMovie(MouseButtons buttons) {
	if (!_movie)
		return false;
	if (buttons == kMouseButtonsRight)
		_game._page.mouseDown(buttons);
	return true;
}

Section::Outcome Parents::Movie::step() {
	_game._yield = OnceUpon::kMovieYield;
	const bool playing = stepPlay();
	_game._yield = OnceUpon::kNotYielded;
	if (_game._pendingRestore)
		return kSectionRestore;
	if (playing)
		return kSectionContinue;
	if (_vm->shouldQuit())
		return kSectionQuit;
	if (isAborted()) {
		const Outcome outcome = _game.sceneMenu();
		if (outcome != kSectionContinue)
			return outcome;
		resumePlay();
		return kSectionContinue;
	}
	return kSectionComplete;
}

} // End of namespace OnceUpon

} // End of namespace Gob

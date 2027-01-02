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

#include "common/config-manager.h"
#include "common/endian.h"
#include "common/system.h"

#include "gob/anifile.h"
#include "gob/console.h"
#include "gob/dataio.h"
#include "gob/draw.h"
#include "gob/global.h"
#include "gob/gob.h"
#include "gob/pregob/gctfile.h"
#include "gob/pregob/seqfile.h"
#include "gob/pregob/txtfile.h"
#include "gob/sound/sound.h"
#include "gob/surface.h"
#include "gob/util.h"
#include "gob/video.h"

#include "gob/pregob/onceupon/onceupon.h"
#include "gob/pregob/onceupon/palette.h"
#include "gob/pregob/onceupon/text_corrections.h"

namespace Gob {

namespace OnceUpon {

const char *OnceUpon::kSound[kSoundCount] = {
	"diamant.snd", // kSoundClick
	"cigogne.snd", // kSoundCourier
	"saute.snd",  // kSoundJump
	"gagne.snd"   // kSoundReward
};

void OnceUpon::beginMovie(SEQFile &movie) {
	// Both games run the title and parents movies at 12 fps; their SEQs specify 10.
	if (movie.beginPlay(12))
		restartFrameTimer();
}

void OnceUpon::endMovie(SEQFile &movie) {
	if (movie.endPlay())
		restartFrameTimer();
}

OnceUpon::OnceUpon(GobEngine *vm) : PreGob(vm), _openedArchives(false), _protectionAnswer(-1),
	_plettre(nullptr), _glettre(nullptr), _palette(vm), _quit(false),
	_clock(vm), _frameStart(0), _menuFrameStart(g_system->getMillis()), _sceneKind(kSceneNone), _sceneFrameRate(15),
	_yield(kNotYielded),
	_introStage(kIntroLoading), _initialized(false),
	_paused(false),
	_selectionCursor(false), _actionCursorANI(nullptr),
	_actionCursorAnimation(0), _actionCursorFrame(0), _actionCursorX(0), _actionCursorY(0),
	_acceptActivations(false), _freshInput(true), _rightPress(kRightUnqueued),
	_menuInputActive(false),
	_menuHeld(kMouseButtonsNone), _menuIgnoredButtons(kMouseButtonsNone)
#ifdef USE_TTS
	, _menuNarrationPending(false)
#endif
{
	_vm->_console->registerCmd("cpsolve", WRAP_METHOD(OnceUpon, cmd_cpSolve));
}

void OnceUpon::drawFramedBackground(Surface &dest, bool ending) {
	const uint16 height = ending ? 138 : 176;
	const char *name = ending ? "fin.cmp" : _vm->getGameType() == kGameTypeBabaYaga ? "present2.cmp" : "present.cmp";
	_vm->_video->drawPackedSprite("cadre.cmp", dest);
	Surface scenery(320, height, 1);
	_vm->_video->drawPackedSprite(name, scenery);
	dest.blit(scenery, 0, 0, 288, height - 1, 16, ending ? 50 : 12);
}

void OnceUpon::loadSample(SoundDesc &sample, const char *name) {
	if (_vm->getPlatform() != Common::kPlatformDOS) {
		_vm->_sound->sampleLoad(&sample, SOUND_SND, name);
		return;
	}

	int32 size = 0;
	byte *data = _vm->_dataIO->getFile(name, size);
	if (data && size > 6) {
		const uint16 rate = READ_BE_UINT16(data + 4);
		if (sample.load(SOUND_SND, data, size)) {
			// DOS derives the sample timer divisor from the authored rate.
			if (rate && rate < sample._frequency)
				sample._frequency = rate;
			return;
		}
	}

	delete[] data;
	warning("Once Upon: Failed to load sample \"%s\"", name);
}

void OnceUpon::playSample(SoundDesc &sample, int16 repeats) {
	// Keep the current cue unless the caller requests replacement.
	if (sample.empty() || _vm->_sound->blasterPlayingSound())
		return;
	_vm->_sound->blasterPlay(&sample, repeats, 0);
}

void OnceUpon::replaceSample(SoundDesc &sample, int16 repeats) {
	stopSound();
	// Only the Atari ST helper inserts a fixed gap before the replacement cue.
	if (_vm->getPlatform() == Common::kPlatformAtariST)
		_vm->_util->delay(50);
	playSample(sample, repeats);
}

void OnceUpon::playSound(Sound sound) {
	playSample(_commonSounds[sound], 0);
}

OnceUpon::~OnceUpon() {
	deinit();
}

void OnceUpon::init() {
	deinit();
	_dwellingHotspots = DwellingHotspots();

	bool hasSTK1 = _vm->_dataIO->openArchive("stk1.stk", true);
	bool hasSTK2 = _vm->_dataIO->openArchive("stk2.stk", true);
	bool hasSTK3 = _vm->_dataIO->openArchive("stk3.stk", true);

	if (!hasSTK1 || !hasSTK2 || !hasSTK3)
		error("Once Upon a Time: failed to open %s", !hasSTK1 ? "stk1.stk" : !hasSTK2 ? "stk2.stk" : "stk3.stk");

	_openedArchives = true;

	_plettre = _vm->_draw->loadFont("plettre.let");
	_glettre = _vm->_draw->loadFont("glettre.let");

	if (!_plettre || !_glettre)
		error("Once Upon a Time: failed to load %s", !_plettre ? "plettre.let" : "glettre.let");

	if (_vm->_global->_language == kLanguageAmerican)
		_vm->_global->_language = kLanguageBritish;

	if (_vm->_global->_language >= kLanguageCount)
		error("Once Upon a Time: unsupported language %s", _vm->getLangDesc(_vm->_global->_language));

	for (uint i = 0; i < kSoundCount; ++i)
		loadSample(_commonSounds[i], kSound[i]);
	// Both games' courier cue has two isolated nonzero samples after silence.
	SoundDesc &courier = _commonSounds[kSoundCourier];
	if (!courier.empty() && courier.size() == 4634) {
		byte *tail = courier.getData() + courier.size() - 2;
		if (tail[0] == 23 && tail[1] == 16)
			tail[0] = tail[1] = 0;
	}
	initScreen();

	// Match the palette state to the black screen cleared by PreGob.
	_palette.reset(true);

	_quit = false;

	resetProgress();
	_introStage = kIntroLoading;
	_initialized = true;
	_keyboard.begin();
}

void OnceUpon::resetProgress() {
	_progress = Progress();
	_progress.difficulty = Progress::kDifficultyCount;
	_progress.name = "Nemo";
}

void OnceUpon::deinit() {
	_pendingRestore.reset();
	_yield = kNotYielded;
	_initialized = false;
	_checkpoint = Checkpoint();
#ifdef USE_TTS
	cancelNarration();
#endif
	_menuInputActive = false;
	_activations.clear();
	if (_vm->_sound)
		stopSound();
	finishScene();

	for (uint i = 0; i < kSoundCount; ++i)
		_commonSounds[i].free();

	delete _plettre;
	delete _glettre;

	_plettre = nullptr;
	_glettre = nullptr;

	if (_openedArchives) {
		_vm->_dataIO->closeArchive(true);
		_vm->_dataIO->closeArchive(true);
		_vm->_dataIO->closeArchive(true);
	}

	_openedArchives = false;
	_keyboard.end();
}

void OnceUpon::setGamePalette(uint palette) {
	if (palette < kPaletteCount)
		_palette.selectTarget(_palette.gamePalette(palette), kPaletteSize);
}

void OnceUpon::showTemporaryPalette(uint palette) {
	if (palette < kPaletteCount)
		_palette.showTemporary(_palette.gamePalette(palette));
}

void OnceUpon::fadeIn() {
	if (!_palette.holdingBlack() || _vm->shouldQuit() || _pendingRestore)
		return;
	_vm->_draw->blitInvalidated();
	const bool newPage = _page.hasPrepared() && !_menuInputActive && !_paused;
	fadeToTarget(newPage);
	if (_pendingRestore || _vm->shouldQuit())
		return;
	if (newPage) {
		openPreparedPage();
		_vm->_util->processInput();
		if (_page.blocksControls())
			readPagePresses();
	}
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 0, 0, 319, 199);
}

void OnceUpon::setGameCursor() {
	Surface icons(320, 16, 1);
	setGameCursor(icons);
}

void OnceUpon::setGameCursor(Surface &icons) {
	_vm->_video->drawPackedSprite("icon.cmp", icons);
	setCursor(icons, 105, 0, 120, 15, 0, 0);
}

void OnceUpon::showSelectionCursor(Surface &cursor) {
	addCursor();
	setCursor(cursor, 0, 0);
	_vm->_util->setMousePos(160, 100);
	showCursor();
	_selectionCursor = true;
}

void OnceUpon::removeSelectionCursor() {
	if (!_selectionCursor)
		return;
	hideCursor();
	removeCursor();
	_selectionCursor = false;
	_actionCursorANI = nullptr;
}

void OnceUpon::showActionCursor(const ANIFile &ani, uint16 animation, uint16 frame, int16 x, int16 y) {
	if (_actionCursorANI != &ani || _actionCursorAnimation != animation || _actionCursorFrame != frame) {
		const ANIFile::FrameArea &area = ani.getAnimationInfo(animation).frameAreas[frame];
		const int16 left = MIN<int16>(area.left, 0), top = MIN<int16>(area.top, 0);
		Surface cursor(MAX<int16>(area.right, 0) - left + 1, MAX<int16>(area.bottom, 0) - top + 1, 1);
		ani.draw(cursor, animation, frame, -left, -top);
		if (!_selectionCursor) {
			addCursor();
			_selectionCursor = true;
		}
		setCursor(cursor, -left, -top);
		showCursor();
		_actionCursorANI = &ani;
		_actionCursorAnimation = animation;
		_actionCursorFrame = frame;
	}
	_actionCursorX = x;
	_actionCursorY = y;
}

void OnceUpon::holdActionCursor() {
	if (!_actionCursorANI)
		return;
	const ANIFile::FrameArea &area = _actionCursorANI->getAnimationInfo(_actionCursorAnimation).frameAreas[_actionCursorFrame];
	_actionCursorANI->draw(*_vm->_draw->_backSurface, _actionCursorAnimation, _actionCursorFrame, _actionCursorX, _actionCursorY);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, _actionCursorX + area.left, _actionCursorY + area.top,
		_actionCursorX + area.right, _actionCursorY + area.bottom);
	removeSelectionCursor();
}

void OnceUpon::waitInputDelay(uint16 milliseconds) {
	// The gameplay clock is paused while a menu is open.
	RuntimeClock delayClock(_vm);
	do {
		_vm->_video->waitRetrace();
		_yield = kInputYield;
		_vm->_util->processInput();
		_yield = kNotYielded;
		if (_pendingRestore)
			return;
		_vm->_util->delay(15);
	} while (!_vm->shouldQuit() && delayClock.now() < milliseconds);
}

#ifdef USE_TTS
void OnceUpon::narrateText(const Common::String &text) {
	_narration.publishNew(text, _vm->_global->_language, g_system->getMillis());
}

void OnceUpon::cancelNarration() {
	_page.cancelCaption();
	_menuWords.clear();
	_menuNarrationPending = false;
	_narration.cancel();
}

void OnceUpon::publishCaptionNarration() {
	if (!_palette.holdingBlack())
		_page.publishCaption(_narration, _vm->_global->_language, g_system->getMillis());
}

#endif
#ifdef USE_TTS
void OnceUpon::publishMenuNarration() {
	if (!_menuInputActive || !_menuNarrationPending)
		return;
	if (OnceUponTTS::isEnabled())
		_vm->_video->retrace();
	narrateText(_menuWords);
	_menuWords.clear();
	_menuNarrationPending = false;
}

void OnceUpon::waitMenuNarration() {
	while (!_vm->shouldQuit() && !_pendingRestore && _narration.update(g_system->getMillis())) {
		endFrame();
		if (_pendingRestore)
			break;
		int16 x, y;
		MouseButtons buttons;
		const MenuInput key = checkMenuInput(x, y, buttons);
		if (key == kMenuBack || key == kMenuSelect || buttons == kMouseButtonsLeft)
			cancelNarration();
	}
}

#endif
bool OnceUpon::finishPage(bool timedOut) {
	if (_page.takeAdvance()) {
#ifdef USE_TTS
		cancelNarration();
#endif
		return true;
	}
#ifdef USE_TTS
	if (_narration.update(g_system->getMillis()))
		return false;
#endif
	return timedOut;
}

static void correctGCT(GCTFile &gct, const Common::String &name, GameType game,
		const BrokenGCTString *fixes, uint count, bool wholeChunk) {
	for (uint i = 0; i < count; ++i) {
		const BrokenGCTString &fix = fixes[i];
		if ((fix.game == kGameTypeNone || fix.game == game) && name.equalsIgnoreCase(fix.resource))
			gct.replaceTextChunk(fix.item, fix.line, fix.wrong, fix.correct, wholeChunk);
	}
}

GCTFile *OnceUpon::loadStoryGCT(const Common::String &name) const {
	GCTFile *gct = loadGCT(name);
	const GameType game = _vm->getGameType();
	correctGCT(*gct, name, game, kBrokenGCTChunks, ARRAYSIZE(kBrokenGCTChunks), true);
	correctGCT(*gct, name, game, kBrokenGCTPhrases, ARRAYSIZE(kBrokenGCTPhrases), false);
	gct->enableNativeLayout();
	gct->setArea(17, 18, 303, 41);
	return gct;
}

void OnceUpon::fixTXTStrings(TXTFile &txt) const {
	TXTFile::LineArray &lines = txt.getLines();
	for (uint i = 0; i < lines.size(); ++i) {
		for (uint j = 0; j < ARRAYSIZE(kBrokenTXTStrings); ++j) {
			const BrokenString &fix = kBrokenTXTStrings[j];
			if (lines[i].text == fix.wrong) {
				lines[i].text = fix.correct;
				break;
			}
		}
	}
}

void OnceUpon::showWait(uint palette) {
	fadeOut();
	clearScreen();
	setGamePalette(palette);

	Surface wait(320, 43, 1);

	_vm->_video->drawPackedSprite("wait.cmp", wait);
	_vm->_draw->_backSurface->blit(wait, 0, 0, 72, 33, 122, 84);

	_vm->_draw->forceBlit();

	fadeIn();
}

void OnceUpon::showByeBye() {
	fadeOut();
	hideCursor();
	clearScreen();
	setGamePalette(1);

	_plettre->drawString("Bye Bye....", 140, 80, 2, 0, true, *_vm->_draw->_backSurface);
	_vm->_draw->forceBlit();

	fadeIn();

	waitInputDelay(1000);

	fadeOut();
}

void OnceUpon::run() {
	init();
	if (!prepareStartupLoad()) {
		const bool correct = doCopyProtection();
		if (_vm->shouldQuit() || !correct)
			return;
	}
	runStory();
}

bool OnceUpon::prepareStartupLoad() {
	if (!ConfMan.hasKey("save_slot") || ConfMan.getInt("save_slot") < 0)
		return false;
	const Common::Error result = _vm->loadGameState(ConfMan.getInt("save_slot"));
	if (result.getCode() != Common::kNoError)
		warning("Once Upon a Time: startup load failed: %s", result.getDesc().c_str());
	return _pendingRestore.get() != nullptr;
}

void OnceUpon::drawScore(uint8 color) {
	drawScore(*_vm->_draw->_backSurface, _progress.score, color);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 119, 190, 185, 199);
}

void OnceUpon::drawScore(Surface &dest, int32 value, uint8 color) const {
	Common::String score = Common::String::format("%ld", (long)value);
	dest.fillRect(119, 190, 185, 197, 9);
	int16 x = 153 - 4 * score.size();
	// Baba Yaga's 12-pixel font extends past the screen. The native
	// renderer clips its rows; drawString would reject the whole glyph.
	for (uint i = 0; i < score.size(); ++i) {
		_plettre->drawLetter(dest, score[i], x, 190, color, 0, true);
		x += _plettre->getCharWidth(score[i]);
	}
}

void OnceUpon::changeScore(int16 amount) {
	const int32 delta = (amount / 100) * (_progress.difficulty + 1);
	_progress.score += CLIP<int32>(delta, -_progress.score, 0x7fffffff - _progress.score);
	drawScore(amount > 0 ? 12 : amount < 0 ? 14 : 10);
	_vm->_draw->blitInvalidated();
	_vm->_video->retrace();
	if (amount != 0) {
		_vm->_util->delay(100);
		drawScore();
		_vm->_draw->blitInvalidated();
		_vm->_video->retrace();
	}
}

Surface *OnceUpon::captureSceneTextBackground(const Surface &source) const {
	Surface *background = new Surface(287, 24, 1);
	background->blit(source, 17, 18, 303, 41, 0, 0);
	return background;
}

void OnceUpon::clearSceneCaption(const Surface &background) {
	_vm->_draw->_backSurface->blit(background, 0, 0, 286, 23, 17, 18);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 17, 18, 303, 41);
}

bool OnceUpon::keepActionCaption(const Surface &background, uint32 start) {
	if (!_page.actionCaption())
		return false;
	if (_page.advanceRequested()) {
		clearSceneCaption(background);
		_page.finishReading();
	}
	// The originals let comments replace fight introductions and the
	// Chapter 6 midpoint message immediately. Suppress comments during
	// play until dismissal or a seven-second timeout. The timeout
	// leaves the caption visible.
	return !finishPage(_clock.now() - start >= 7000);
}

bool OnceUpon::drawScenePage(GCTFile &text, const Surface &background, uint16 item, uint32 &captionStart, ReadingPage::Mode lastPage) {
	clearSceneCaption(background);
	int16 left, top, right, bottom;
	const bool drawn = text.draw(*_vm->_draw->_backSurface, item, *_plettre, 10, left, top, right, bottom, _page.captionText(), false);
	_page.prepareCaption(drawn);
	if (drawn) {
		_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, left, top, right, bottom);
		if (!text.finished())
			_page.prepare(ReadingPage::kReadingControls);
		else if (lastPage != ReadingPage::kNoReading || _page.isReading())
			_page.prepare(lastPage);
	}
	_vm->_draw->blitInvalidated();
	if (_page.hasPrepared() && !_palette.holdingBlack())
		publishPreparedPage();
	else
		_vm->_video->retrace();
	captionStart = _clock.now();
	return text.finished();
}

} // End of namespace OnceUpon

} // End of namespace Gob

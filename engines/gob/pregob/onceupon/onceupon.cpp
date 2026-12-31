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

#include "common/endian.h"
#include "common/system.h"

#include "gob/pregob/onceupon/onceupon.h"

#include "gob/anifile.h"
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

#include "gob/pregob/onceupon/character_creation.h"
#include "gob/pregob/onceupon/palette.h"
#include "gob/pregob/onceupon/parents.h"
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
	if (movie.beginPlay(true, 0xFFFF, 12))
		restartFrameTimer();
}

void OnceUpon::endMovie(SEQFile &movie) {
	if (movie.endPlay())
		restartFrameTimer();
}

OnceUpon::OnceUpon(GobEngine *vm) : PreGob(vm), _openedArchives(false),
	_plettre(nullptr), _glettre(nullptr), _palette(vm), _quit(false),
	_clock(vm), _frameStart(0), _menuFrameStart(g_system->getMillis()), _sceneKind(kSceneNone), _sceneFrameRate(15),
	_introStage(kIntroLoading),
	_paused(false),
	_selectionCursor(false), _actionCursorANI(nullptr),
	_actionCursorAnimation(0), _actionCursorFrame(0), _actionCursorX(0), _actionCursorY(0),
	_acceptActivations(false), _freshInput(true), _rightPress(kRightUnqueued),
	_menuInputActive(false), _menuIgnoreEscape(false), _menuEscapePending(0),
	_menuHeld(kMouseButtonsNone), _menuIgnoredButtons(kMouseButtonsNone)
{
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
	initScreen();

	// Match the palette state to the black screen cleared by PreGob.
	_palette.reset(true);

	_quit = false;

	resetProgress();
	_introStage = kIntroLoading;
	_keyboard.begin();
}

void OnceUpon::resetProgress() {
	_progress = Progress();
	_progress.difficulty = Progress::kDifficultyCount;
	_progress.name = "Nemo";
}

void OnceUpon::deinit() {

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
	if (!_palette.holdingBlack() || _vm->shouldQuit())
		return;
	_vm->_draw->blitInvalidated();
	const bool newPage = _page.hasPrepared() && !_menuInputActive && !_paused;
	fadeToTarget(newPage);
	if (_vm->shouldQuit())
		return;
	if (newPage) {
		openPreparedPage();
		_vm->_util->processInput();
		if (_page.isReading())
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
	// Keep the scaled timing and retrace order of Util::longDelay.
	const uint32 deadline = _vm->_util->getTimeKey() + milliseconds;
	do {
		_vm->_video->waitRetrace();

		_vm->_util->processInput();

		_vm->_util->delay(15);
	} while (!_vm->shouldQuit() && _vm->_util->getTimeKey() < deadline);
}

bool OnceUpon::finishPage(bool timedOut) {
	if (_page.takeAdvance()) {
		return true;
	}
	return timedOut;
}

GCTFile *OnceUpon::loadStoryGCT(const Common::String &name) const {
	GCTFile *gct = loadGCT(name);
	gct->enableNativeLayout();
	gct->setArea(17, 18, 303, 41);
	return gct;
}

void OnceUpon::fixTXTStrings(TXTFile &txt) const {
	TXTFile::LineArray &lines = txt.getLines();
	for (uint i = 0; i < lines.size(); i++)
		lines[i].text = fixString(lines[i].text);
}

Common::String OnceUpon::fixString(const Common::String &str) const {
	const BrokenStringLanguage &broken = kBrokenStrings[_vm->_global->_language];

	for (uint i = 0; i < broken.count; i++) {
		if (str == broken.strings[i].wrong)
			return broken.strings[i].correct;
	}

	return str;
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

	_vm->_util->longDelay(1000);

	fadeOut();
}

void OnceUpon::run() {
	init();
	const bool correct = doCopyProtection();
	if (_vm->shouldQuit() || !correct)
		return;
	runStory();
}

int16 OnceUpon::checkInput(int16 &x, int16 &y, MouseButtons &buttons) {
	const int16 key = PreGob::checkInput(x, y, buttons);
	if (!_activations.empty()) {
		const Activation &click = _activations.front();
		x = click.x;
		y = click.y;
		buttons = click.buttons;
		_activations.pop_front();
	}
	return key;
}

const PreGob::AnimProperties OnceUpon::kSectionStorkAnimations[] = {
	{ 0, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{ 1, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{ 2, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{ 3, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{ 4, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{ 5, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{ 6, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{ 7, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{ 8, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{17, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{16, 0, ANIObject::kModeContinuous, true, false, false, 0, 0},
	{15, 0, ANIObject::kModeContinuous, true, false, false, 0, 0}
};

enum StorkState {
	kStorkStateWaitUser,
	kStorkStateWaitBundle,
	kStorkStateFinish
};

bool OnceUpon::sectionStork() {
	fadeOut();
	hideCursor();
	setGamePalette(0);
	setGameCursor();

	const StorkParam &param = getStorkParameters();

	Surface backdrop(320, 200, 1);

	// Draw the frame
	_vm->_video->drawPackedSprite("cadre.cmp", *_vm->_draw->_backSurface);

	// Draw the backdrop
	_vm->_video->drawPackedSprite(param.backdrop, backdrop);
	_vm->_draw->_backSurface->blit(backdrop, 0, 0, 288, 175, 16, 12);

	// "Where does the stork go?"
	TXTFile *whereStork = loadTXT(getLocFile("ouva.tx"), TXTFile::kFormatStringPositionColor);
	whereStork->draw(*_vm->_draw->_backSurface, &_plettre, 1);

	// Where the stork actually goes
	GCTFile *thereStork = loadGCT(getLocFile("choix.gc"));
	thereStork->setArea(17, 18, 303, 41);

	ANIFile ani(_vm, "present.ani", 320);
	ANIList anims;

	Stork *stork = new Stork(_vm, ani);

	loadAnims(anims, ani, ARRAYSIZE(kSectionStorkAnimations), kSectionStorkAnimations);
	anims.push_back(stork);

	drawAnim(anims);

	_vm->_draw->forceBlit();

	int8 storkSoundWait = 0;

	StorkState state  = kStorkStateWaitUser;
	MenuAction action = kMenuActionNone;
	while (!_vm->shouldQuit() && (state != kStorkStateFinish)) {
		// Play the stork sound
		if (--storkSoundWait == 0)
			playSound(kSoundCourier);
		if (storkSoundWait <= 0)
			storkSoundWait = 50 - _vm->_util->getRandom(30);

		// Check if the bundle landed
		if ((state == kStorkStateWaitBundle) && stork->hasBundleLanded())
			state = kStorkStateFinish;

		// Check user input

		int16 mouseX, mouseY;
		MouseButtons mouseButtons;

		int16 key = checkInput(mouseX, mouseY, mouseButtons);

		action = doIngameMenu(key, mouseButtons);
		if (action != kMenuActionNone) {
			state = kStorkStateFinish;
			break;
		}

		clearAnim(anims);

		if (mouseButtons == kMouseButtonsLeft) {
			stopSound();
			playSound(kSoundClick);

			int house = checkButton(param.houses, param.houseCount, mouseX, mouseY);
			if ((state == kStorkStateWaitUser) && (house >= 0)) {

				_progress.house = house;

				stork->dropBundle(param.drops[house]);
				state = kStorkStateWaitBundle;

				// Remove the "Where does the stork go?" text
				int16 left, top, right, bottom;
				if (whereStork->clear(*_vm->_draw->_backSurface, left, top, right, bottom))
					_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, left, top, right, bottom);

				// Print the text where the stork actually goes
				thereStork->selectLine(3, house); // The house
				thereStork->selectLine(4, house); // The house's inhabitants
				if (thereStork->draw(*_vm->_draw->_backSurface, 2, *_plettre, 10, left, top, right, bottom))
					_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, left, top, right, bottom);
			}
		}

		drawAnim(anims);
		showCursor();
		fadeIn();

		PreGob::endFrame(true);
	}

	freeAnims(anims);
	delete thereStork;
	delete whereStork;

	fadeOut();
	hideCursor();

	// Didn't complete the section
	if (action != kMenuActionNone)
		return false;

	// Move on to the character generator

	CharGenAction charGenAction = kCharGenRestart;
	while (charGenAction == kCharGenRestart)
		charGenAction = characterGenerator();

	// Did we successfully create a character?
	return charGenAction == kCharGenDone;
}

const OnceUpon::MenuButton OnceUpon::kCharGenHeadButtons[] = {
	{true, 106, 146, 152, 180,   0,  0,  47, 34, 106, 146, 0},
	{true, 155, 146, 201, 180,  49,  0,  96, 34, 155, 146, 1},
	{true, 204, 146, 250, 180,  98,  0, 145, 34, 204, 146, 2},
	{true, 253, 146, 299, 180, 147,  0, 194, 34, 253, 146, 3}
};

const OnceUpon::MenuButton OnceUpon::kCharGenHeads[] = {
	{true,   0,   0,   0,   0,  29,  4,  68, 31,  40,  51, 0},
	{true,   0,   0,   0,   0,  83,  4, 113, 31,  45,  51, 1},
	{true,   0,   0,   0,   0, 132,  4, 162, 31,  45,  51, 2},
	{true,   0,   0,   0,   0, 182,  4, 211, 31,  45,  51, 3}
};

const OnceUpon::MenuButton OnceUpon::kCharGenHairButtons[] = {
	{true, 105,  55, 124,  70, 271,  1, 289, 15, 105,  55, 0x04},
	{true, 105,  74, 124,  89, 271, 20, 289, 34, 105,  74, 0x07}
};

const OnceUpon::MenuButton OnceUpon::kCharGenJacketButtons[] = {
	{true, 105,  90, 124, 105, 271, 39, 289, 53, 105,  90, 0x06},
	{true, 105, 109, 124, 124, 271, 58, 289, 72, 105, 109, 0x02}
};

const OnceUpon::MenuButton OnceUpon::kCharGenTrousersButtons[] = {
	{true, 105, 140, 124, 155, 271, 77, 289,  91, 105, 140, 0x01},
	{true, 105, 159, 124, 174, 271, 96, 289, 110, 105, 159, 0x03}
};

const OnceUpon::MenuButton OnceUpon::kCharGenNameEntry[] = {
	{true, 0, 0, 0, 0,   0,  38,  54,  48, 140, 145, 0},
	{true, 0, 0, 0, 0, 106,  38, 159,  48, 195, 145, 0},
	{true, 0, 0, 0, 0,   0, 105,  54, 121, 140, 156, 0},
	{true, 0, 0, 0, 0, 106, 105, 159, 121, 195, 156, 0}
};

enum CharGenState {
	kCharGenStateHead     = 0, // Choose a head
	kCharGenStateHair        , // Choose hair color
	kCharGenStateJacket      , // Choose jacket color
	kCharGenStateTrousers    , // Choose trousers color
	kCharGenStateName        , // Choose name
	kCharGenStateSure        , // "Are you sure?"
	kCharGenStateStoryName   , // "We're going to tell the story of $NAME"
	kCharGenStateFinish        // Finished
};

void OnceUpon::charGenSetup(uint stage) {
	Surface choix(320, 200, 1), elchoix(320, 200, 1), paperDoll(65, 137, 1);

	_vm->_video->drawPackedSprite("choix.cmp"  , choix);
	_vm->_video->drawPackedSprite("elchoix.cmp", elchoix);

	paperDoll.blit(choix, 200, 0, 264, 136, 0, 0);

	GCTFile *text = loadGCT(getLocFile("choix.gc"));
	text->setArea(17, 18, 303, 41);
	text->setText(9, _progress.name);

	// Background
	_vm->_video->drawPackedSprite("cadre.cmp", *_vm->_draw->_backSurface);
	_vm->_draw->_backSurface->fillRect(16, 50, 303, 187, 5);

	// Character sprite frame
	_vm->_draw->_backSurface->blit(choix, 0, 38, 159, 121, 140, 54);

	// Recolor the paper doll parts
	if (_progress.hair != 0xFF)
		elchoix.recolor(0x0C, _progress.hair);

	if (_progress.jacket != 0xFF)
		paperDoll.recolor(0x0A, _progress.jacket);

	if (_progress.trousers != 0xFF)
		paperDoll.recolor(0x09, _progress.trousers);

	_vm->_draw->_backSurface->blit(paperDoll, 32, 51);

	// Paper doll head
	if (_progress.head != 0xFF)
		drawButton(*_vm->_draw->_backSurface, elchoix, kCharGenHeads[_progress.head], 0);

	if (stage == kCharGenStateHead) {
		// Head buttons
		drawButtons(*_vm->_draw->_backSurface, choix, kCharGenHeadButtons, ARRAYSIZE(kCharGenHeadButtons));

		// "Choose a head"
		int16 left, top, right, bottom;
		text->draw(*_vm->_draw->_backSurface, 5, *_plettre, 10, left, top, right, bottom);

	} else if (stage == kCharGenStateHair) {
		// Hair color buttons
		drawButtons(*_vm->_draw->_backSurface, choix, kCharGenHairButtons, ARRAYSIZE(kCharGenHairButtons));

		// "What color is the hair?"
		int16 left, top, right, bottom;
		text->draw(*_vm->_draw->_backSurface, 6, *_plettre, 10, left, top, right, bottom);

	} else if (stage == kCharGenStateJacket) {
		// Jacket color buttons
		drawButtons(*_vm->_draw->_backSurface, choix, kCharGenJacketButtons, ARRAYSIZE(kCharGenJacketButtons));

		// "What color is the jacket?"
		int16 left, top, right, bottom;
		text->draw(*_vm->_draw->_backSurface, 7, *_plettre, 10, left, top, right, bottom);

	} else if (stage == kCharGenStateTrousers) {
		// Trousers color buttons
		drawButtons(*_vm->_draw->_backSurface, choix, kCharGenTrousersButtons, ARRAYSIZE(kCharGenTrousersButtons));

		// "What color are the trousers?"
		int16 left, top, right, bottom;
		text->draw(*_vm->_draw->_backSurface, 8, *_plettre, 10, left, top, right, bottom);

	} else if (stage == kCharGenStateName) {
		// Name entry field
		drawButtons(*_vm->_draw->_backSurface, choix, kCharGenNameEntry, ARRAYSIZE(kCharGenNameEntry));

		// "Enter name"
		int16 left, top, right, bottom;
		text->draw(*_vm->_draw->_backSurface, 10, *_plettre, 10, left, top, right, bottom);

		charGenDrawName();
	} else if (stage == kCharGenStateSure) {
		// Name entry field
		drawButtons(*_vm->_draw->_backSurface, choix, kCharGenNameEntry, ARRAYSIZE(kCharGenNameEntry));

		// "Are you sure?"
		TXTFile *sure = loadTXT(getLocFile("estu.tx"), TXTFile::kFormatStringPositionColor);
		sure->draw(*_vm->_draw->_backSurface, &_plettre, 1);
		delete sure;

		charGenDrawName();
	} else if (stage == kCharGenStateStoryName) {

		// "We're going to tell the story of $NAME"
		int16 left, top, right, bottom;
		text->draw(*_vm->_draw->_backSurface, 11, *_plettre, 10, left, top, right, bottom);
	}

	delete text;
}

bool OnceUpon::enterString(Common::String &name, int16 key, uint maxLength, const Font &font) {
	if (key == 0)
		return true;

	if (key == kKeyBackspace) {
		name.deleteLastChar();
		return true;
	}

	if (key == kKeySpace)
		key = ' ';

	if ((key >= ' ') && (key <= 0xFF)) {
		if (name.size() >= maxLength)
			return false;

		if (!font.hasChar(key))
			return false;

		name += (char) key;
		return true;
	}

	return false;
}

void OnceUpon::charGenDrawName() {
	_vm->_draw->_backSurface->fillRect(147, 151, 243, 166, 1);

	const int16 nameY = 151 + ((166 - 151 + 1 -       _plettre->getCharHeight())  / 2);
	const int16 nameX = 147 + ((243 - 147 + 1 - (15 * _plettre->getCharWidth ())) / 2);

	_plettre->drawString(_progress.name, nameX, nameY, 10, 0, true, *_vm->_draw->_backSurface);

	const int16 cursorLeft   = nameX + _progress.name.size() * _plettre->getCharWidth();
	const int16 cursorTop    = nameY;
	const int16 cursorRight  = cursorLeft + _plettre->getCharWidth() - 1;
	const int16 cursorBottom = cursorTop + _plettre->getCharHeight() - 1;

	_vm->_draw->_backSurface->fillRect(cursorLeft, cursorTop, cursorRight, cursorBottom, 10);

	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 147, 151, 243, 166);
}

OnceUpon::CharGenAction OnceUpon::characterGenerator() {
	fadeOut();
	hideCursor();
	setGameCursor();

	showWait(1);

	_progress.name.clear();

	_progress.head          = 0xFF;
	_progress.hair     = 0xFF;
	_progress.jacket   = 0xFF;
	_progress.trousers = 0xFF;

	CharGenState state = kCharGenStateHead;
	charGenSetup(state);

	ANIFile ani(_vm, "ba.ani", 320);

	ani.recolor(0x0F, 0x0C);
	ani.recolor(0x0E, 0x0A);
	ani.recolor(0x08, 0x09);

	CharGenChild *child = new CharGenChild(ani);

	ANIList anims;
	anims.push_back(child);

	fadeOut();
	_vm->_draw->forceBlit();

	CharGenAction action = kCharGenRestart;
	while (!_vm->shouldQuit() && (state != kCharGenStateFinish)) {
		// Check user input

		int16 mouseX, mouseY;
		MouseButtons mouseButtons;

		int16 key = checkInput(mouseX, mouseY, mouseButtons);

		MenuAction menuAction = doIngameMenu(key, mouseButtons);
		if (menuAction != kMenuActionNone) {
			state  = kCharGenStateFinish;
			action = kCharGenAbort;
			break;
		}

		clearAnim(anims);

		if (state == kCharGenStateStoryName) {
			if ((mouseButtons != kMouseButtonsNone) || (key != 0)) {
				state = kCharGenStateFinish;
				action = kCharGenDone;
				break;
			}
		}

		if (state == kCharGenStateSure) {
			// Not sure => restart
			if ((key == 'N') || (key == 'n')) { // No / Nein / Non
				state = kCharGenStateFinish;
				action = kCharGenRestart;
				break;
			}

			if ((key == 'Y') || (key == 'y') || // Yes
			    (key == 'J') || (key == 'j') || // Ja
			    (key == 'S') || (key == 's') || // Si
			    (key == 'O') || (key == 'o')) { // Oui

				state = kCharGenStateStoryName;
				charGenSetup(state);
				_vm->_draw->forceBlit();
			}
		}

		if (state == kCharGenStateName) {
			if (enterString(_progress.name, key, 14, *_plettre)) {
				_vm->_draw->_backSurface->fillRect(147, 151, 243, 166, 1);

				const int16 nameY = 151 + ((166 - 151 + 1 -       _plettre->getCharHeight())  / 2);
				const int16 nameX = 147 + ((243 - 147 + 1 - (15 * _plettre->getCharWidth ())) / 2);

				_plettre->drawString(_progress.name, nameX, nameY, 10, 0, true, *_vm->_draw->_backSurface);

				const int16 cursorLeft   = nameX + _progress.name.size() * _plettre->getCharWidth();
				const int16 cursorTop    = nameY;
				const int16 cursorRight  = cursorLeft + _plettre->getCharWidth() - 1;
				const int16 cursorBottom = cursorTop + _plettre->getCharHeight() - 1;

				_vm->_draw->_backSurface->fillRect(cursorLeft, cursorTop, cursorRight, cursorBottom, 10);

				_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 147, 151, 243, 166);
			}

			if ((key == kKeyReturn) && !_progress.name.empty()) {
				_progress.name.trim();
				_progress.name.setChar(Util::toCP850Upper(_progress.name[0]), 0);

				state = kCharGenStateSure;
				charGenSetup(state);
				_vm->_draw->forceBlit();
			}
		}

		if (mouseButtons == kMouseButtonsLeft) {
			stopSound();
			playSound(kSoundClick);

			int trousers = checkButton(kCharGenTrousersButtons, ARRAYSIZE(kCharGenTrousersButtons), mouseX, mouseY);
			if ((state == kCharGenStateTrousers) && (trousers >= 0)) {
				_progress.trousers = trousers;

				ani.recolor(0x09, _progress.trousers);

				state = kCharGenStateName;
				charGenSetup(state);
				_vm->_draw->forceBlit();
			}

			int jacket = checkButton(kCharGenJacketButtons, ARRAYSIZE(kCharGenJacketButtons), mouseX, mouseY);
			if ((state == kCharGenStateJacket) && (jacket >= 0)) {
				_progress.jacket = jacket;

				ani.recolor(0x0A, _progress.jacket);

				state = kCharGenStateTrousers;
				charGenSetup(state);
				_vm->_draw->forceBlit();
			}

			int hair = checkButton(kCharGenHairButtons, ARRAYSIZE(kCharGenHairButtons), mouseX, mouseY);
			if ((state == kCharGenStateHair) && (hair >= 0)) {
				_progress.hair = hair;

				ani.recolor(0x0C, _progress.hair);

				state = kCharGenStateJacket;
				charGenSetup(state);
				_vm->_draw->forceBlit();
			}

			int head = checkButton(kCharGenHeadButtons, ARRAYSIZE(kCharGenHeadButtons), mouseX, mouseY);
			if ((state == kCharGenStateHead) && (head >= 0)) {
				_progress.head = head;

				state = kCharGenStateHair;
				charGenSetup(state);
				_vm->_draw->forceBlit();
			}
		}

		drawAnim(anims);

		// Play the child sounds
		CharGenChild::Sound childSound = child->shouldPlaySound();
		if        (childSound == CharGenChild::kSoundWalk) {
			beep(50, 10);
		} else if (childSound == CharGenChild::kSoundJump) {
			stopSound();
			playSound(kSoundJump);
		}

		showCursor();
		fadeIn();

		PreGob::endFrame(true);
	}

	fadeOut();
	hideCursor();

	freeAnims(anims);

	if (_vm->shouldQuit())
		return kCharGenAbort;

	return action;
}

bool OnceUpon::sectionParents() {
	fadeOut();
	setGamePalette(14);
	clearScreen();

	const Common::String seq = ((_progress.house == 1) || (_progress.house == 2)) ? "parents.seq" : "parents2.seq";
	const Common::String gct = getLocFile("mefait.gc");

	Parents parents(_vm, seq, gct, _progress.name, _progress.house, *_plettre, _palette.gamePalette(14), _palette.gamePalette(13), kPaletteSize);
	parents.play();

	warning("OnceUpon::sectionParents(): TODO: Item search");
	return true;
}

bool OnceUpon::sectionForest0() {
	warning("OnceUpon::sectionForest0(): TODO");
	return true;
}

bool OnceUpon::sectionForest1() {
	warning("OnceUpon::sectionForest1(): TODO");
	return true;
}

bool OnceUpon::sectionForest2() {
	warning("OnceUpon::sectionForest2(): TODO");
	return true;
}

bool OnceUpon::sectionEvilCastle() {
	warning("OnceUpon::sectionEvilCastle(): TODO");
	return true;
}

bool OnceUpon::sectionBossFight() {
	warning("OnceUpon::sectionBossFight(): TODO");
	return true;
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

bool OnceUpon::drawScenePage(GCTFile &text, const Surface &background, uint16 item, uint32 &captionStart) {
	_vm->_draw->_backSurface->blit(background, 0, 0, 286, 23, 17, 18);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 17, 18, 303, 41);
	int16 left, top, right, bottom;
	const bool drawn = text.draw(*_vm->_draw->_backSurface, item, *_plettre, 10, left, top, right, bottom, false);
	if (drawn) {
		_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, left, top, right, bottom);
		if (!text.finished())
			_page.prepare(ReadingPage::kReadingControls);
		else if (_page.isReading())
			_page.prepare(ReadingPage::kNoReading);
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

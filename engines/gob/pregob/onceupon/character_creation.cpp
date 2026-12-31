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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "common/textconsole.h"
#include "common/util.h"

#include "gob/anifile.h"
#include "gob/draw.h"
#include "gob/gob.h"
#include "gob/pregob/gctfile.h"
#include "gob/pregob/txtfile.h"
#include "gob/sound/sound.h"
#include "gob/surface.h"
#include "gob/util.h"
#include "gob/video.h"

#include "gob/pregob/onceupon/character_creation.h"
#include "gob/pregob/onceupon/onceupon.h"

namespace Gob {

namespace OnceUpon {

enum {
	kChildWalkLeft  =  0,
	kChildWalkRight =  1,
	kChildJumpLeft  =  2,
	kChildJumpRight =  3,
	kChildTapFoot   = 14
};

const CharacterCreation::Head CharacterCreation::kHeads[4] = {
	{106, 146, 152, 180,  29, 4,  68, 31, 40, 51},
	{155, 146, 201, 180,  83, 4, 113, 31, 45, 51},
	{204, 146, 250, 180, 132, 4, 162, 31, 45, 51},
	{253, 146, 299, 180, 182, 4, 211, 31, 46, 51}
};

const int16 CharacterCreation::kColorAreas[3][2][4] = {
	{{106, 56, 122, 68}, {106, 75, 122, 87}},
	{{106, 91, 122, 103}, {106, 110, 122, 122}},
	{{106, 141, 122, 155}, {106, 160, 122, 173}}
};

CharacterCreation::CharacterCreation(OnceUpon &game) : _vm(game._vm),
	_game(game), _waitStart(0), _activityStart(0),
	_childAnimation(kChildWalkLeft), _childFrame(0), _childX(260), _childY(110),
	_progress(kHead), _head(-1), _hair(12), _jacket(10), _trousers(9), _revealFrame(0),
	_clickPending(false), _awaitNameRelease(false), _acceptNameRepeat(false) {
}

CharacterCreation::~CharacterCreation() {
}

ANIFile *OnceUpon::loadCharacterAnimation(byte hair, byte jacket, byte trousers) {
	ANIFile *child = new ANIFile(_vm, "ba.ani");
	// Normalize the alternate shades before applying the three choices.
	child->recolor(15, 12);
	child->recolor(14, 10);
	child->recolor(8, 9);
	child->recolor(12, hair);
	child->recolor(10, jacket);
	child->recolor(9, trousers);
	return child;
}

void CharacterCreation::prepare() {
	_ani.reset(_game.loadCharacterAnimation(_hair, _jacket, _trousers));
	const uint animations[] = {kChildWalkLeft, kChildWalkRight, kChildJumpLeft, kChildJumpRight, kChildTapFoot};
	for (uint i = 0; i < ARRAYSIZE(animations); ++i) {
		if (animations[i] >= _ani->getAnimationCount() || !_ani->getAnimationInfo(animations[i]).frameCount)
			error("Once Upon a Time: missing character animation %u", animations[i]);
	}
	_choices.reset(new Surface(320, 137, 1));
	_heads.reset(new Surface(320, 35, 1));
	_vm->_video->drawPackedSprite("choix.cmp", *_choices);
	_vm->_video->drawPackedSprite("elchoix.cmp", *_heads);
	_background.reset(new Surface(320, 200, 1));
	_frame.reset(new Surface(320, 200, 1));
	composeInitialInterface(*_background);
	_frame->blit(*_background);
}

void CharacterCreation::composeInitialInterface(Surface &dest) const {
	_vm->_video->drawPackedSprite("cadre.cmp", dest);
	dest.fillRect(16, 50, 303, 187, 5);
	dest.blit(*_choices, 0, 38, 159, 121, 140, 54);
	dest.blit(*_choices, 0, 0, 193, 34, 106, 146);
	dest.blit(*_choices, 200, 0, 264, 136, 32, 51);
}

void CharacterCreation::drawInterface() {
	_vm->_draw->_backSurface->blit(*_background);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 0, 0, 319, 199);
}

void CharacterCreation::drawPointer(Surface &cursor) const {
	cursor.blit(*_heads, 0, 0, 15, 15, 0, 0);
}

void CharacterCreation::syncCaption() {
	_vm->_draw->_backSurface->blit(*_background, 17, 18, 303, 43, 17, 18);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 17, 18, 303, 43);
}

void CharacterCreation::drawPortrait(const Surface &heads, uint head, Surface &dest) {
	assert(head < ARRAYSIZE(kHeads));
	const Head &item = kHeads[head];
	dest.blit(heads, item.sourceLeft, item.sourceTop, item.sourceRight, item.sourceBottom, 0, 0);
}

void CharacterCreation::render() {
	_ani->draw(*_frame, _childAnimation, _childFrame, _childX, _childY);
	_vm->_draw->_backSurface->blit(*_frame, 16, 50, 304, 187, 16, 50);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 16, 50, 304, 187);
	const ANIFile::FrameArea &area = _ani->getAnimationInfo(_childAnimation).frameAreas[_childFrame];
	const int16 left = _childX + area.left, top = _childY + area.top;
	_frame->blit(*_background, left, top, _childX + area.right, _childY + area.bottom, left, top);
}

void CharacterCreation::resetChild() {
	_childAnimation = kChildWalkLeft;
	_childFrame = 0;
	_childX = 260;
	_childY = 110;
}

void CharacterCreation::advanceChild() {
	const ANIFile::Animation &animation = _ani->getAnimationInfo(_childAnimation);
	if (++_childFrame >= animation.frameCount) {
		_childFrame = 0;
		// The walk threshold uses the cycle's base position before its delta.
		if (_childAnimation == kChildWalkLeft && _childX < 220) {
			_childAnimation = kChildWalkRight;
			_childX = 160;
			_childY = 110;
		} else if (_childAnimation == kChildWalkRight && _childX > 200) {
			_childAnimation = kChildJumpLeft;
			_childX = 260;
			_childY = 87;
		} else if (_childAnimation == kChildJumpLeft) {
			_childAnimation = kChildTapFoot;
			_childX = 155;
			_childY = 87;
		} else if (_childAnimation == kChildTapFoot) {
			_childAnimation = kChildJumpRight;
			_childX = 155;
			_childY = 87;
		} else if (_childAnimation == kChildJumpRight) {
			resetChild();
		} else {
			_childX += animation.deltaX;
			_childY += animation.deltaY;
		}
	}

	if ((_childAnimation == kChildWalkLeft || _childAnimation == kChildWalkRight) &&
			(_childFrame == 1 || _childFrame == 6)) {
		_game.beep(50, 10);
	} else if ((_childAnimation == kChildJumpLeft || _childAnimation == kChildJumpRight) && _childFrame == 0) {
		_game.stopSound();
		_game.playSound(OnceUpon::kSoundJump);
	}
}

bool CharacterCreation::chooseAppearance(int16 x, int16 y, bool pressed, bool timedOut) {
	if (_progress == kHead) {
		for (uint i = 0; i < ARRAYSIZE(kHeads); ++i) {
			const Head &item = kHeads[i];
			if (timedOut || (pressed && item.left < x && x < item.right && item.top < y && y < item.bottom)) {
				selectHead(i);
				return true;
			}
		}
		return false;
	}

	const uint part = _progress - kHair;
	// Both titles put the alternative jacket color in the upper box.
	const uint secondaryChoice = part == 1 ? 0 : 1;
	const bool secondary = pressed && colorHit(part, secondaryChoice, x, y);
	if (!timedOut && !secondary && !(pressed && colorHit(part, 1 - secondaryChoice, x, y)))
		return false;
	selectColor(part, secondary);
	return true;
}

void CharacterCreation::selectHead(int16 head) {
	_head = head;
	const Head &item = kHeads[head];
	_background->blit(*_heads, item.sourceLeft, item.sourceTop, item.sourceRight, item.sourceBottom, item.x, item.y, 0);
	_background->fillRect(106, 146, 299, 180, 5);
	_background->blit(*_choices, 271, 1, 289, 34, 105, 55);
	_progress = kHair;
}

void CharacterCreation::redrawPaperDoll() {
	assert(_head >= 0 && _head < 4);
	_background->blit(*_choices, 200, 0, 264, 136, 32, 51);
	const Head &item = kHeads[_head];
	_background->blit(*_heads, item.sourceLeft, item.sourceTop, item.sourceRight, item.sourceBottom, item.x, item.y, 0);
	resetChild();
}

void CharacterCreation::selectColor(uint part, bool secondary) {
	if (secondary) {
		const byte from[] = {12, 10, 9};
		const byte to[] = {7, 14, 8};
		if (part == 0) {
			_hair = to[part];
			_heads->recolor(12, _hair);
		} else if (part == 1) {
			_jacket = to[part];
		} else {
			_trousers = to[part];
		}

		// Pale hair is 7 on the paper doll and 15 on the animated child.
		_choices->recolor(from[part], to[part]);
		_ani->recolor(from[part], part == 0 ? 15 : to[part]);
		redrawPaperDoll();
	}
	const int16 tops[] = {55, 90, 140};
	const int16 bottoms[] = {90, 125, 175};
	_background->fillRect(105, tops[part], 123, bottoms[part], 5);
	if (part == 0)
		_background->blit(*_choices, 271, 39, 289, 72, 105, 90);
	else if (part == 1)
		_background->blit(*_choices, 271, 76, 289, 110, 105, 140);
	_progress = part == 0 ? kJacket : part == 1 ? kTrousers : kNameReveal;
}

bool CharacterCreation::colorHit(uint part, uint choice, int16 x, int16 y) const {
	const int16 *area = kColorAreas[part][choice];
	return area[0] <= x && x <= area[2] && area[1] <= y && y <= area[3];
}

void CharacterCreation::drawNameCursor(uint8 color) {
	int16 x = 150 + _name.size() * 6;
	_background->fillRect(x, 152, x + 6, 163, color);
	_frame->fillRect(x, 152, x + 6, 163, color);
}

void CharacterCreation::prepareName() {
	_name.clear();
	_background->blit(*_choices, 0, 38, 161, 47, 140, 145);
	_background->blit(*_choices, 0, 104, 161, 122, 140, 155);
	_frame->blit(*_background);
	drawNameCursor(10);
	_vm->_draw->_backSurface->blit(*_choices, 0, 38, 161, 47, 140, 145);
	_vm->_draw->_backSurface->blit(*_choices, 0, 104, 161, 122, 140, 155);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, 140, 145, 301, 173);
	_choices.reset();
	_heads.reset();
	_revealFrame = 0;
}

void CharacterCreation::revealName() {
	int16 x = 273 - _revealFrame * 3;
	_vm->_draw->_backSurface->blit(*_frame, 273, 144, 303, 175, x, 144);
	_vm->_draw->dirtiedRect(_vm->_draw->_backSurface, x, 144, x + 30, 175);
	_background->blit(*_frame, 273, 144, 303, 175, x, 144);
	++_revealFrame;
}

bool CharacterCreation::editName(int16 key) {
	if (key == kKeyBackspace && !_name.empty()) {
		drawNameCursor(1);
		_name.deleteLastChar();
		drawNameCursor(10);
		return true;
	}
	if (key == kKeySpace)
		key = ' ';
	if (key < ' ' || key > 0xFF || _name.size() >= 14)
		return false;
	drawNameCursor(1);
	Common::String letter;
	letter += (char)key;
	_game._plettre->drawString(letter, 150 + _name.size() * 6, 152, 10, 0, true, *_background);
	_game._plettre->drawString(letter, 150 + _name.size() * 6, 152, 10, 0, true, *_frame);
	_name += (char)key;
	drawNameCursor(10);
	return true;
}

static byte capitalizeInitial(byte c, GameType game) {
	// Both originals capitalize only a-z. Add the CP850 capitals present
	// in PLETTRE, keeping ç lowercase where Abracadabra's Ç is blank.
	switch (c) {
	case 0x81: return 0x9A; // ü
	case 0x82: return 0x90; // é
	case 0x84: return 0x8E; // ä
	case 0x86: return 0x8F; // å
	case 0x87: return game == kGameTypeBabaYaga ? 0x80 : c; // ç
	case 0x91: return 0x92; // æ
	case 0x94: return 0x99; // ö
	case 0xA4: return 0xA5; // ñ
	default:   return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c;
	}
}

void CharacterCreation::prepareNameConfirmation(bool timedOut) {
	if (timedOut)
		_name.clear();
	if (_name.empty())
		_name = "Nemo";

	_name.setChar(capitalizeInitial(_name[0], _vm->getGameType()), 0);

	_background->fillRect(139, 144, 301, 174, 5);
	_frame->blit(*_background);
	_progress = kConfirmName;
}

void OnceUpon::beginCharacterCreation() {
	beginScene(kSceneCharacter);
	CharacterCreation *character = new CharacterCreation(*this);
	_scene.reset(character);
	character->enter();
}

void CharacterCreation::leave() {
	// Both games retain the previous valid head until a new one is chosen.
	if (_head >= 0)
		_game._progress.head = _head;
	_game._progress.hair = _hair;
	_game._progress.jacket = _jacket;
	_game._progress.trousers = _trousers;
	_game.stopSound();
}

void CharacterCreation::enter() {
	_game.fadeOut();
	_game.hideCursor();
	_game.showWait(1);
	prepare();
	_text.reset(_game.loadStoryGCT(_game.getLocFile("choix.gc")));
	_prompt.reset(_game.loadTXT(_game.getLocFile("estu.tx"), TXTFile::kFormatStringPositionColor));
	_game.fadeOut();
	drawInterface();
	render();
	drawCaption(5);
	Surface cursor(16, 16, 1);
	drawPointer(cursor);
	_game.showSelectionCursor(cursor);
	_vm->_draw->forceBlit();
	_game.fadeIn();
#ifdef USE_TTS
	_game.publishCaptionNarration();
#endif
	_game.setFrameRate(12);
	_vm->_util->processInput();
	_game.pollFreshInput();
	_game._acceptActivations = true;
	_activityStart = _game._clock.now();
}

void CharacterCreation::drawCaption(uint item) {
	_text->reset();
	if (item != 11)
		_activityStart = _game._clock.now();

	Surface &background = captionBackground();
	int16 left, top, right, bottom;
	_text->clear(background, left, top, right, bottom);
	const bool drawn = _text->draw(background, item, *_game._plettre, 10, left, top, right, bottom, _game._page.captionText());
	_game._page.prepareCaption(drawn);
	syncCaption();
	if (item == 11)
		_game._page.prepare(ReadingPage::kReadingAny);
	if (item == 10)
		_game.discardTextBeforePrompt();
	if (_game._pendingRestore || _vm->shouldQuit())
		return;
	_vm->_draw->blitInvalidated();
	if (item == 11)
		_game.publishPreparedPage();
	else
		_vm->_video->retrace();
}

Section::Outcome CharacterCreation::stepNameReveal() {
	if (_revealFrame < 18) {
		revealName();
		_vm->_draw->blitInvalidated();
		_vm->_video->retrace();
		_vm->_util->delay(20);
		_game._yield = OnceUpon::kInputYield;
		_vm->_util->processInput();
		_game._yield = OnceUpon::kNotYielded;
		return _game._pendingRestore ? kSectionRestore : kSectionContinue;
	}

	_frame->blit(*_background);
	_progress = CharacterCreation::kName;
	_awaitNameRelease = true;
	drawCaption(10);
	if (_game._pendingRestore || _vm->shouldQuit())
		return _game._pendingRestore ? kSectionRestore : kSectionQuit;
	_acceptNameRepeat = true;
	return kSectionContinue;
}

bool CharacterCreation::acceptsKeyRepeat(const Common::KeyState &key) const {
	return _acceptNameRepeat &&
		(key.keycode == Common::KEYCODE_BACKSPACE || (key.ascii >= ' ' && key.ascii <= 0xFF));
}

Section::Outcome CharacterCreation::step() {
	// Remapped controls must leave the name and localized Yes/No letters available.
	_game._keyboard.setContext(_progress >= kNameReveal && _progress <= kConfirmName ? kTextInput : kPointerInput);
	const bool revealing = _progress == CharacterCreation::kNameReveal;
	const bool firstNameInput = _awaitNameRelease;
	OnceUpon::SceneInput input = _game.readSceneInput((firstNameInput ? OnceUpon::kWaitNameMouseRelease : 0) |
		(revealing ? OnceUpon::kFlushCharacters : 0));
	if (input.menu())
		return _game.sceneMenu();

	if (_progress == kFinished) {
		// After accepting the name, the originals wait up to 700 retraces
		// (14 s at 50 Hz). Use a three-second timeout for the closing caption.
		if (_game.finishPage(_game._clock.now() - _waitStart >= 3000))
			return kSectionComplete;
		_game.endFrame();
		return kSectionContinue;
	}

	if (revealing)
		return stepNameReveal();

	if (input.awaitingRelease) {
		_game.waitInputDelay(10);
		if (_game._pendingRestore)
			return kSectionRestore;
		_game._yield = OnceUpon::kInputYield;
		_vm->_util->processInput();
		_game._yield = OnceUpon::kNotYielded;
		return _game._pendingRestore ? kSectionRestore : kSectionContinue;
	}

	const bool timedOut = _game._clock.now() - _activityStart > 15000;
	if (_progress < CharacterCreation::kNameReveal && !input.activation && (input.keys & kActionDirections)) {
		KeyboardInput::moveActionPointer(input.x, input.y, input.keys);
		KeyboardInput::clampActionPointer(input.x, input.y);
		_vm->_util->setMousePos(input.x, input.y);
	}
	if (_game._pendingRestore)
		return kSectionRestore;
	_acceptNameRepeat = false;
	_awaitNameRelease = false;

	const bool selected = input.selected() || (_progress >= kName && input.key == kKeyReturn);
	// Handle the first name input immediately after release, before the
	// normal child animation and click cue resume.
	if (!firstNameInput) {
		render();
		advanceChild();
		if (_game._pendingRestore)
			return kSectionRestore;

		// A held press can play its click once the channel is free.
		if (selected)
			_clickPending = true;
		else if (!(input.buttons & kMouseButtonsLeft) && !(input.keys & kActionConfirm))
			_clickPending = false;
#ifdef USE_TTS
		if (selected)
			_game._narration.cancel();
#endif
		if (_clickPending && !_vm->_sound->blasterPlayingSound()) {
			_clickPending = false;
			_game.stopSound();
			_game.playSound(OnceUpon::kSoundClick);
			if (_game._pendingRestore)
				return kSectionRestore;
		}
	}

	if (_progress < CharacterCreation::kNameReveal &&
			chooseAppearance(input.x, input.y, selected, timedOut)) {
		if (_progress == CharacterCreation::kNameReveal) {
			_game.removeSelectionCursor();
#ifdef USE_TTS
			_game.cancelNarration();
#endif
			int16 left, top, right, bottom;
			_text->clear(captionBackground(), left, top, right, bottom);
			syncCaption();
			if (_game._pendingRestore)
				return kSectionRestore;
			prepareName();
			_game._keyboard.setContext(kTextInput);
			return stepNameReveal();
		}
		_frame->blit(*_background);
		// CHOIX items 5 to 8 label the four appearance choices.
		drawCaption(5 + _progress);
	}

	if (_progress == CharacterCreation::kName) {
		if (timedOut || selected) {
			prepareNameConfirmation(timedOut);
			_game._progress.name = _name;
			Surface &background = captionBackground();
			background.fillRect(17, 18, 303, 43, 9);
			_prompt->draw(background, &_game._plettre, 1, -1, _game._page.captionText());
			_game._page.prepareCaption(true);
			syncCaption();
			// A letter from the name must not answer the confirmation.
			_game.discardTextBeforePrompt();
			if (_game._pendingRestore || _vm->shouldQuit())
				return _game._pendingRestore ? kSectionRestore : kSectionQuit;
			input.key = 0;
			_vm->_draw->blitInvalidated();
			_vm->_video->retrace();
#ifdef USE_TTS
			_game.publishCaptionNarration();
#endif
			if (_game._pendingRestore)
				return kSectionRestore;
		} else if (editName(input.key)) {
#ifdef USE_TTS
			_game._narration.cancel();
#endif
			_activityStart = _game._clock.now();
		}
	}

	if (_progress == CharacterCreation::kConfirmName) {
		bool yes = timedOut, no = false;
		// A fresh Yes takes priority if both answers arrive in the same poll.
		do {
			if (input.key == kKeyEscape)
				return _game.sceneMenu();
			if (input.key == 'y' || input.key == 'Y' || input.key == 'j' || input.key == 'J' ||
					input.key == 's' || input.key == 'S' || input.key == 'o' || input.key == 'O')
				yes = true;
			if (input.key == 'n' || input.key == 'N')
				no = true;
		} while (_vm->_util->checkKey(input.key));
		if (yes) {
			_progress = CharacterCreation::kFinished;
			_game._keyboard.setContext(kPointerInput);
			_text->setText(9, _game._progress.name);
			drawCaption(11);
			_waitStart = _game._clock.now();
#ifdef USE_TTS
			_game.publishCaptionNarration();
#endif
			return kSectionContinue;
		}
		if (no)
			return kSectionRetry;
	}

	// Repeats belong to name input; the animation wait also polls the keyboard.
	_acceptNameRepeat = _progress == kName;
	_game.endFrame();
	return kSectionContinue;
}

} // End of namespace OnceUpon

} // End of namespace Gob

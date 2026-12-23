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

#include "common/debug.h"
#include "common/stream.h"
#include "common/system.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Original HA_THOUGHT: a character's thought page, then back to the room. Hotspot.clearFlag is the
// character, Hotspot.giveItem the page.
void BlueIceEngine::actionThought(const Hotspot &hs) {

	doThought(hs);

	// With setVar kVarThought, the thought gives the thought pointer and sets that var, until the flag of that value is set
	bool givesPointer = false;
	if (hs.setVar != kNone) {
		if (hs.setVar == kVarThought) {
			if (hs.setVarVal < kThoughtVarFlagCount && !_flags[kThoughtVarFlags[hs.setVarVal]]) {
				givesPointer = true;
				_curPointer = kPointerThought;
				_thoughtPointerGiven = true;
				ptrSelectCurrent();
				_vars[hs.setVar] = hs.setVarVal;
			}
		} else {
			_vars[hs.setVar] = hs.setVarVal;
		}
	}


	Common::String name = Common::String::format("screens\\scr%02d.fi1", _room);
	fi1LoadScreen(name.c_str(), 240, 0, 0, false, false);

	// The sound effect only plays when the pointer was given
	if (hs.sfx && givesPointer) {
		sfxPlay(hs.sfx - 1, hs.sfxPan, 100);
		_sfxPanMotion = kPanNone;
	}

	roomPlayFlic();
	roomStateSelect();

	paletteFade(0, 0x10000, 5, _fi1Palette);
	flushMouseClicks();

	screenUpdateAll();
}

// Original thought_showPage: the character's picture and the page's #THOUGHTS entry
void BlueIceEngine::thoughtShowPage(int16 character, int16 page, int16 shape, int16 xOffset) {
	fi1LoadScreen(kPictureNames[character], 240, 0, 0, false, false);
	textGetEntry(kTextThoughts, kThoughtFirstEntry[character] + page - 1);
	textPrint(_textBuf, 60, 35, 0, shape, xOffset);
}

// Original do_thought: shows the thought page with the character's name, and waits for a click.
// Meanwhile, every timer tick, one of the character's sprites (text\thNN) may be drawn at random.
void BlueIceEngine::doThought(const Hotspot &hs) {
	flushMouseClicks();

	int16 character = hs.clearFlag;
	if (character >= kThoughtCharCount) {
		warning("doThought: invalid character %d", character);
		return;
	}

	sparkHopStart();
	bool sparkDrawn = false;

	// The music of the character replaces the room music
	musicFadeOut();
	_thoughtChar = character;

	// The sprites are read as a whole, one IMG after the other
	Common::Array<const byte *> sprites;
	Common::Array<byte> spriteData;
	if (kThoughtSpriteCount[character]) {
		Common::String name = Common::String::format("text\\th%02d", character);
		// Not in the original: text\ files are looked for in the language folder first
		Common::SeekableReadStream *file = openTextInLang(name.c_str());
		if (!file)
			file = openEither(name.c_str());
		if (!file)
			error("Can't open file %s", name.c_str());
		spriteData.resize(file->size());
		file->read(spriteData.data(), spriteData.size());
		delete file;

		uint32 pos = 0;
		for (int i = 0; i < kThoughtSpriteCount[character]; i++) {
			if (pos + 6 > spriteData.size())
				error("doThought: %s is too short", name.c_str());
			const byte *img = spriteData.data() + pos;
			sprites.push_back(img);
			pos += 6 + READ_LE_INT16(img) * READ_LE_INT16(img + 2);
		}
	}

	// The original also builds the name "text\th00_00.txt" (room, page) but never uses it

	thoughtShowPage(character, hs.giveItem, kThoughtShape[character], 0);
	textGetEntry(kTextCharacters, character);
	textPrint(_textBuf, 60, 270, 0, 5, 165);
	screenUpdateAll();
	screenSetPalette(_fi1Palette, 240);

	screenUpdateAll();
	flushMouseClicks();

	do {
		handleEvents();

		if (_timerTicks > 2) {
			_timerTicks = 0;
			for (uint i = 0; i < sprites.size(); i++) {
				if (kThoughtSpriteChance[character][i] > (int16)_rnd.getRandomNumber(32767)) {
					imgDraw(sprites[i], kThoughtSpriteX[character][i], kThoughtSpriteY[character][i], false);
					screenUpdateRect(19, 275, 190, 460);
					break;
				}
			}

			// Character 1 has a spark hopping around. Like in the room, it is drawn, shown and
			// erased from the screen buffer at once.
			if (character == 1) {
				_batchScreenUpdates = true;
				sparkStepWrap(0);
				sparkDraw(0);
				sparkDrawn = true;
				sparkShow(0);
				sparkErase(0);
				_batchScreenUpdates = false;
			}
		}

		if (_mouseButtons & 2) {
			// Here the original only keeps the pointer at 50 and up
			_mouseX = MAX<int16>(_mouseX, 50);
			_system->warpMouse(_mouseX, _mouseY);
			inventorySelect();
			ptrSelectCurrent();
		}

		_system->updateScreen();
		_system->delayMillis(5);
	} while (!_mouseButtons && !shouldQuit());

	if (character == 1 && sparkDrawn) {
		sparkErase(0);
		sparkShow(0);
	}
	sparkHopEnd();
	musicFadeOut();
	screenUpdateAll();
	_thoughtChar = -1;
}

} // End of namespace BlueIce

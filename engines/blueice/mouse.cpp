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

#include "graphics/cursorman.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Original ptr_selectCurrent: the pointer sprite is frame _curPointer of ptrs.img.
// The original draws it in software (ptr_draw / ptr_erase, colour 0 transparent, hotspot at the
// top left corner), the ScummVM cursor is used instead.
void BlueIceEngine::ptrSelectCurrent() {
	_ptrAnimFrame = 0;
	ptrShowFrame(_curPointer);
}

// Original WinMain, room update: some held pointers are animated (the sun, the fish...), one frame
// per room update, while the flag they need is set. The frame stays until ptr_selectCurrent.
void BlueIceEngine::ptrAnimUpdate() {
	if (_curPointer < 0 || _curPointer >= kHeldAnimCount)
		return;
	int16 row = kHeldAnimRow[_curPointer];
	int16 flag = kHeldAnimFlag[_curPointer];
	if (!row || (flag != -1 && _flags[flag] != 1))
		return;

	_ptrAnimFrame++;
	if (_ptrAnimFrame >= 10 || !kPointerAnims[row][_ptrAnimFrame])
		_ptrAnimFrame = 0;
	ptrShowFrame(kPointerAnims[row][_ptrAnimFrame]);
}

// The original shows a frame of ptrs.img without changing the held pointer
// (pointer animations, drag start). The frame stays until ptr_selectCurrent is called.
void BlueIceEngine::ptrShowFrame(int16 frame) {
	CursorMan.replaceCursor(_ptrsImg + frame * kPointerSize * kPointerSize, kPointerSize, kPointerSize, 0, 0, 0);
}

// The original scans 100 inventory words although only 50 are saved. The 51st word is set when
// a thought gives pointer 9, so item 50 is offered from then on (no hotspot uses that pointer),
// and the 100th word is always 1, so the info pointer is always offered.
bool BlueIceEngine::inventoryHasItem(int16 item) const {
	if (item < kInventoryCount)
		return _inventory[item] != 0;
	if (item == kInventoryCount)
		return _thoughtPointerGiven;
	return item == kPointerInfo;
}

// Draws the selector row (the selected item only when blink is set), shows it, then puts the
// background back at once: what is on screen stays until the next update.
void BlueIceEngine::inventoryDrawRow(const int16 *items, int16 count, int16 sel, int16 originX, int16 originY, byte *saveBuf, bool blink) {
	for (int pass = 0; pass < 2; pass++) {
		for (int16 k = 0; k < count; k++) {
			int16 x = originX + (k - sel) * kPointerSize;
			if (x <= 0 || x >= kScreenWidth - kPointerSize || (k == sel && !blink))
				continue;
			byte *save = saveBuf + k * kPointerSize * kPointerSize;
			if (pass == 0)
				spriteDrawSaveBg(_ptrsImg + items[k] * kPointerSize * kPointerSize, x, originY, kPointerSize, kPointerSize, save);
			else
				blitRect(x, originY, x + kPointerSize, originY + kPointerSize, kPointerSize, save, 2);
		}
		if (pass == 0)
			screenUpdateRect(0, originY, kScreenWidth, kPointerSize);
	}
}

// The inventory selector, called while the right button is held. The owned items are drawn in a
// row at the pointer position, the selected one under the pointer and blinking. Moving the mouse
// sideways by more than 40 pixels selects the previous or next item, the pointer itself stays in
// place. A left click (right button released) takes the selected item as the new pointer.
void BlueIceEngine::inventorySelect() {
	static const int kMaxItems = 100;
	int16 items[kMaxItems];
	int16 count = 0;
	// If the held pointer is not owned, the selection starts on the next owned item, past the end
	// of the row when there is none
	int16 sel = 0;
	for (int16 i = 0; i < kMaxItems; i++) {
		if (_curPointer == i)
			sel = count;
		if (inventoryHasItem(i))
			items[count++] = i;
	}

	const int16 originX = _mouseX;
	const int16 originY = _mouseY;
	byte *saveBuf = new byte[kMaxItems * kPointerSize * kPointerSize];


	// The original erases its software pointer and does not draw it while the selector runs
	CursorMan.showMouse(false);
	inventoryDrawRow(items, count, sel, originX, originY, saveBuf, true);

	_menuDragX = 0;
	_ptrLockX = originX;
	_ptrLockY = originY;
	bool blink = false;
	do {
		blink = !blink;
		frameWait();
		_menuDragX += _mouseDX;
		if (_menuDragX < -40) {
			_menuDragX = 0;
			if (--sel < 0)
				sel = 0;
		}
		if (_menuDragX > 40) {
			_menuDragX = 0;
			if (++sel >= count)
				sel = count - 1;
		}
		inventoryDrawRow(items, count, sel, originX, originY, saveBuf, blink);
		handleEvents();
	} while ((_mouseButtons == 0 || (_mouseButtons & 2)) && !shouldQuit());

	screenUpdateAll();
	// Not in the original: when the selection is still past the end of the row (held pointer not
	// owned, mouse not moved), the original takes an unset entry as the pointer. The held pointer
	// is kept instead.
	if (sel >= 0 && sel < count)
		_curPointer = items[sel];

	while ((_mouseButtons & 1) && !shouldQuit())
		frameWait();

	_ptrLockX = _ptrLockY = -1;
	_system->warpMouse(originX, originY);
	_mouseX = originX;
	_mouseY = originY;
	CursorMan.showMouse(true);
	delete[] saveBuf;
}

} // End of namespace BlueIce

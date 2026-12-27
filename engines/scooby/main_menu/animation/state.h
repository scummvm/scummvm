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

#ifndef SCOOBY_MAIN_MENU_ANIMATION_STATE_H
#define SCOOBY_MAIN_MENU_ANIMATION_STATE_H

#include "common/scummsys.h"

// Retains the coupled sprite, reveal-mask, and row-wave phases

namespace Scooby {

class MenuAnimationState {
public:
	int16 animatedRowMaskOffset() const { return _animatedRowMaskOffset; }

	int rowShiftStartIndex() const { return _rowShiftByteOffset / static_cast<int>(sizeof(uint16)); }

	int verticalOffset() const { return _spritePhase >> 3; }

	void reset() {
		_animatedRowMaskOffset = 0;
		_descending = false;
		_rowShiftByteOffset = 0;
		_rowShiftCountdown = kRowShiftCadence;
		_spritePhase = 0;
	}

	// Advances every menu-animation output by one retrace.
	// copySpritePhaseToRowMask: whether original initialization flag bit 4 copies the current
	// sprite phase into the reveal row mask.
	void advance(bool copySpritePhaseToRowMask) {
		if (copySpritePhaseToRowMask) {
			_animatedRowMaskOffset = static_cast<int16>(_spritePhase);
		}

		_spritePhase += _descending ? -kPhaseStep : kPhaseStep;
		if (_spritePhase == kMaximumPhase) {
			_descending = true;
		} else if (_spritePhase == 0) {
			_descending = false;
		}

		_rowShiftCountdown--;
		if (_rowShiftCountdown >= 0) {
			return;
		}

		_rowShiftCountdown = kRowShiftCadence;

		_rowShiftByteOffset += static_cast<int>(sizeof(uint16));
		if (_rowShiftByteOffset >= kRowShiftByteLength) {
			_rowShiftByteOffset = 0;
		}
	}

private:
	static const int kMaximumPhase = 0x40;
	static const int kPhaseStep = 2;
	static const int kRowShiftByteLength = 0x4E;
	static const int kRowShiftCadence = 3;

	int16 _animatedRowMaskOffset{};
	bool _descending{};
	int _rowShiftByteOffset{};
	int _rowShiftCountdown{};
	int _spritePhase{};
};
} // namespace Scooby

#endif // SCOOBY_MAIN_MENU_ANIMATION_STATE_H

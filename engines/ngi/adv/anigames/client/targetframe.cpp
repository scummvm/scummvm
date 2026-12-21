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



#include "ngi/adv/anigames/client/targetframe.h"

namespace NGI {

namespace AniGames {

namespace {

// dword_10097E10, dword_10097E14 (10008BE0)
const int kScreenWidth = 1024;
const int kScreenHeight = 768;

} // End of anonymous namespace

// TargetFrame_ctor (10008840)
TargetFrame::TargetFrame(Core *core) : _core(core) {
}

// TargetFrame_init (10008890)
void TargetFrame::init(int x1, int y1, int x2, int y2, uint32 color, uint frames) {
	_x1 = x1;
	_y1 = y1;
	_x2 = x2;
	_y2 = y2;
	_duration = frames;
	_counter = 0;
	_state = kClosing;
	_color = color;
}

// TargetFrame_drawLines (100089F0)
void TargetFrame::drawLines(uint frame) {
	const int left = frame * static_cast<uint>(_x1) / _duration;
	const int right = kScreenWidth - frame * static_cast<uint>(kScreenWidth - _x2) / _duration;
	const int top = frame * static_cast<uint>(_y1) / _duration;
	const int bottom = kScreenHeight - frame * static_cast<uint>(kScreenHeight - _y2) / _duration;

	_core->drawLine(_color, 0xFFFFFFFF, left, 0, left, kScreenHeight);
	_core->drawLine(_color, 0xFFFFFFFF, left - 1, 0, left - 1, kScreenHeight);
	_core->drawLine(_color, 0xFFFFFFFF, right, 0, right, kScreenHeight);
	_core->drawLine(_color, 0xFFFFFFFF, right + 1, 0, right + 1, kScreenHeight);
	_core->drawLine(_color, 0xFFFFFFFF, 0, top, kScreenWidth, top);
	_core->drawLine(_color, 0xFFFFFFFF, 0, top - 1, kScreenWidth, top - 1);
	_core->drawLine(_color, 0xFFFFFFFF, 0, bottom, kScreenWidth, bottom);
	_core->drawLine(_color, 0xFFFFFFFF, 0, bottom + 1, kScreenWidth, bottom + 1);
}

// TargetFrame_update (100088E0)
void TargetFrame::update() {
	if (_state == kClosing) {
		drawLines(_counter);

		if (_counter == _duration) {
			_state = kHolding;
			_counter = 0;
		}
	} else if (_state == kHolding) {
		drawLines(_duration);

		if (_counter == 3) {
			_state = kBlinking;
			_counter = 1;

			return;
		}
	} else if (_state == kBlinking) {
		drawLines(_duration);

		_core->setAlphaBlend(1, 64);
		_core->fillRect(_color, _x1, _y1, _x2, _y2);
		_core->setAlphaBlend(0, 0);

		if (_counter == 3) {
			_state = kHolding;
			_counter = 0;
		}
	}

	_counter++;
}

} // End of namespace AniGames

} // End of namespace NGI

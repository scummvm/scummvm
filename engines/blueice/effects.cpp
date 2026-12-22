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


#include "common/system.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Particle effects drawn pixel by pixel over the room (original Effects.c). The pixels under them
// are restored from the copy of the room screen made by roomDraw.

// Original putPixel, clipped (the original writes anywhere in the screen buffer)
void BlueIceEngine::effectPutPixel(int16 x, int16 y, byte color) {
	if (x >= 0 && x < kScreenWidth && y >= 0 && y < kScreenHeight)
		*(byte *)_screen.getBasePtr(x, y) = color;
}

// The pixel of the room screen copy at x, y
void BlueIceEngine::effectRestorePixel(int16 x, int16 y) {
	if (x >= 0 && x < kScreenWidth && y >= 0 && y < kScreenHeight)
		*(byte *)_screen.getBasePtr(x, y) = *(const byte *)_screenCopy.getBasePtr(x, y);
}

// Number of bubbles of each wave in room 8
static const int16 kBubbleWaves[kBubbleWaveCount] = {
	4, 17, 14, 5, 6, 3, 20, 21, 23, 20, 14, 19, 12, 18, 13, 11
};

// Small bubble: a ring of 8 pixels in a 4x4 square
static const int8 kBubbleRing[8][2] = {
	{ 1, 0 }, { 2, 0 }, { 0, 1 }, { 0, 2 }, { 3, 1 }, { 3, 2 }, { 1, 3 }, { 2, 3 }
};

// Original bubbles_init (body shared with bubbles_update): a new wave of bubbles, each one with a
// random start near the bottom of the glass, size, speed and height where it bursts
void BlueIceEngine::bubblesNewWave() {
	int16 wave = _bubbleWave++;
	_bubbleCount = kBubbleWaves[wave];
	if (wave == kBubbleWaveCount - 1)
		_bubbleWave = 0;

	for (int i = 0; i < _bubbleCount; i++) {
		Bubble &b = _bubbles[i];
		// rand() is 0..32767 in the original
		b.x = _rnd.getRandomNumber(32767) / 63 + 60;
		b.y = ABS(260 - ABS(320 - b.x)) * (int)(_rnd.getRandomNumber(32767) / 364) / 260 + 330;
		b.size = _rnd.getRandomNumber(32767) >> 14;
		b.speed = (_rnd.getRandomNumber(32767) >> 14) + 3 - b.size;
		b.top = _rnd.getRandomNumber(32767) / 728 + 172;
	}
}

// Original bubbles_init, room 8 load
void BlueIceEngine::bubblesInit() {
	_bubbleWave = 0;
	bubblesNewWave();
}

// Original bubbles_update, room 8 update: the bubbles rise (size 1: ring, 0: pixel, 2: burst);
// once all of them have burst, a new wave starts
void BlueIceEngine::bubblesUpdate() {
	bool alive = false;
	for (int i = 0; i < _bubbleCount; i++) {
		Bubble &b = _bubbles[i];
		if (b.size != 2)
			alive = true;

		if (b.size == 1) {
			for (int j = 0; j < 8; j++)
				effectRestorePixel(b.x + kBubbleRing[j][0], b.y + kBubbleRing[j][1]);
		} else if (b.size == 0) {
			effectRestorePixel(b.x, b.y);
		}

		b.y -= b.speed;
		if (b.top > b.y)
			b.size = 2;

		if (b.size == 1) {
			for (int j = 0; j < 8; j++)
				effectPutPixel(b.x + kBubbleRing[j][0], b.y + kBubbleRing[j][1], 0xFF);
		} else if (b.size == 0) {
			effectPutPixel(b.x, b.y, 0xFF);
		}
	}

	if (!alive)
		bubblesNewWave();
	_screenDirty = true;
}

// Original soot_init, room 20 load: random soot positions (the original fills 1000, the update
// uses 400 and reads one more)
void BlueIceEngine::sootInit() {
	for (int i = 0; i <= kSootCount; i++) {
		_sootX[i] = _rnd.getRandomNumber(32767) / 52;
		_sootY[i] = _rnd.getRandomNumber(32767) / 87;
	}
}

// Original soot_update, room 20, at each pass of the main loop: the soot swirls around the point
// (558, 51), 50 pixels above the drawn position. Its direction depends on the octant it is in,
// with a wobble taken from the position of the next particle. Soot that comes too close to the
// centre or leaves the area starts again at the top left.
void BlueIceEngine::sootUpdate() {
	static const int16 kWobble[4] = { 0, 1, -1, 0 };
	static const byte kColors[5] = { 0x6A, 0xEE, 0xC9, 0x95, 0xAC };

	for (int i = 0; i < kSootCount; i++) {
		int16 dx = _sootX[i] - 558;
		int16 dy = _sootY[i] - 51;

		if (_sootX[i] < kScreenWidth && _sootY[i] > 0)
			effectRestorePixel(_sootX[i], _sootY[i] + 50);

		int dir;
		if (dy > 0) {
			if (dx > 0)
				dir = (dy < dx) ? 1 : 2;
			else
				dir = (ABS(dy) < ABS(dx)) ? 4 : 3;
		} else {
			if (dx < 0)
				dir = (ABS(dy) < ABS(dx)) ? 5 : 6;
			else
				dir = (ABS(dy) < ABS(dx)) ? 8 : 7;
		}

		int16 wobble = kWobble[(_sootY[i + 1] + _sootX[i + 1]) & 3];
		switch (dir) {
		case 1:
			_sootY[i]--;
			_sootX[i] -= wobble;
			break;
		case 2:
			_sootX[i]++;
			_sootY[i] -= wobble + 1;
			break;
		case 3:
			_sootX[i]++;
			_sootY[i] -= wobble;
			break;
		case 4:
			_sootY[i]++;
			_sootX[i] += wobble + 1;
			break;
		case 5:
			_sootY[i]++;
			_sootX[i] -= wobble;
			break;
		case 6:
			_sootX[i]--;
			_sootY[i] += wobble + 1;
			break;
		case 7:
			_sootX[i]--;
			_sootY[i] -= wobble;
			break;
		default:
			_sootY[i]--;
			_sootX[i] -= wobble + 1;
			break;
		}

		// Like the original, the distances from before the move are checked
		if (ABS(dy) + ABS(dx) < 10 || dx < -558 || dx > 121 || dy < -91 || dy > 328) {
			_sootX[i] = _rnd.getRandomNumber(32767) / 164;
			_sootY[i] = _rnd.getRandomNumber(32767) / 273;
		}

		if (_sootX[i] < kScreenWidth && _sootY[i] > 0)
			effectPutPixel(_sootX[i], _sootY[i] + 50, kColors[i / 80]);
	}

	_screenDirty = true;
}

} // End of namespace BlueIce

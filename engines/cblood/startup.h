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
 */

#ifndef CBLOOD_STARTUP_H
#define CBLOOD_STARTUP_H

#include "common/scummsys.h"

namespace CBlood {
namespace Startup {

static const int kFixedHeight = 31;

uint16 fadeColor(uint16 color, int level);

template<class Writer>
void visitRing(int size, Writer writer) {
	int x = 0, y = size - 1;

	if (!y)
		return;

	do {
		int distance = size * size - y * y;
		do {
			if (x <= 125 && y <= 160) {
				for (int swap = 0; swap < (y <= 125 ? 2 : 1); ++swap) {
					int horizontal = swap ? x : y;
					int vertical = (swap ? y : x) >> 1;
					writer(160 + horizontal, 81 + vertical);
					writer(159 - horizontal, 81 + vertical);
					writer(159 - horizontal, 81 - vertical);
					writer(160 + horizontal, 81 - vertical);
				}
			}

			++x;
		} while (x * x < distance);
		--x;
		--y;
	} while (y > x);
}

void ring(byte *screen, const byte *backup, int size, bool restore);

template<class Publisher>
void buttons(uint16 oldMask, uint16 requested, Publisher publish) {
	uint16 changed = oldMask ^ requested;

	for (int pass = 0; pass < 2; ++pass) {
		uint16 mask = changed & (pass ? requested : oldMask);
		for (int index = 9; index >= 0; --index) {
			if (!(mask & (1 << index)))
				continue;

			for (int step = 0; step < (pass ? 7 : 5); ++step)
				publish(index, (step & 1) == pass);
		}
	}
}

enum Language {
	kNoLanguage = -1,
	kFrench,
	kEnglish,
	kGerman
};

Language hitLanguage(int x, int y);

void selectLanguage(byte *dialogue, Language language);

void drawFlags(byte *screen, const byte *source);

void restoreHand(byte *screen, const byte *saved, int destination, int16 height);

void revealOorxx(byte *screen, const byte *source, uint16 &frame);

// Screen buffers need 32768 bytes because the hand extends below the visible rows.
void mergeHand(
		byte *screen, byte *saved, const byte *bloodM, int destination, int height, int shift, int topOffset);

void moveHand(int &x, int &y, int maxY, byte &held, byte &latch, int dx, int dy, byte buttons);

} // End of namespace Startup
} // End of namespace CBlood

#endif

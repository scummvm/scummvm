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
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

// a key or the left button was released: PeekMessage (0x100 .. 0x108) and (0x202) with the removal
bool Game::takeKeyOrButton() {
	pumpEvents();

	for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end(); ++it) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP || it->type == Common::EVENT_LBUTTONUP) {
			_events.erase(it);

			return true;
		}
	}

	return false;
}

// Sleep: the host is served while it waits
void Game::sleepMs(uint32 ms) {
	while (ms && !g_ngi->shouldQuit()) {
		const uint32 step = MIN<uint32>(ms, 10);

		g_system->delayMillis(step);
		ms -= step;
		pumpEvents();
	}
}

// palette_fadeOut (4097F0)
int Game::fadeOut(Vrt &ctx, byte *palette) {
	byte work[1024];

	memcpy(work, palette, sizeof(work));

	for (int i = 0; i < 256; i++) {
		if (takeKeyOrButton() || g_ngi->shouldQuit())
			return -1;

		for (int j = 0; j < 256; j++) {
			for (int channel = 0; channel < 3; channel++) {
				if (work[4 * j + channel])
					work[4 * j + channel]--;
			}
		}

		setPalette(work);

		if (i % 2) {
			redraw(ctx, 0, 0, 640, 480);
			flush(ctx);
		}
	}

	memcpy(palette, work, sizeof(work));

	return 0;
}

// palette_fadeIn (409A20): the colours rise from the dark by the level of their brightest channel
int Game::fadeIn(Vrt &ctx, const byte *palette) {
	byte current[1024] = {};
	byte chroma[1024];

	// what is left of a colour when its gray part, the least channel, is taken away
	for (int i = 0; i < 256; i++) {
		const byte least = MIN(MIN(palette[4 * i], palette[4 * i + 1]), palette[4 * i + 2]);

		chroma[4 * i + 2] = palette[4 * i + 2] - least;
		chroma[4 * i + 1] = palette[4 * i + 1] - least;
		chroma[4 * i] = palette[4 * i] - least;
	}

	for (int level = 255; level >= 0; level--) {
		if (takeKeyOrButton() || g_ngi->shouldQuit())
			return -1;

		for (int k = 0; k < 256; k++) {
			const byte *target = palette + 4 * k;
			const byte *ch = chroma + 4 * k;
			byte *cur = current + 4 * k;

			if (MAX(MAX(target[0], target[1]), target[2]) < level)
				continue;

			bool moved = false;
			const bool notStepA = ch[0] != 0 || cur[2] - cur[1] != ch[2] - ch[1];
			const bool notStepB = ch[1] != 0 || cur[2] - cur[0] != ch[2] - ch[0];
			const bool notStepC = ch[2] != 0 || cur[1] - cur[0] != ch[1] - ch[0];

			if (notStepA && notStepB && notStepC) {
				if (cur[2] < ch[2] || cur[1] < ch[1] || cur[0] < ch[0]) {
					if (ch[2] <= ch[1] || ch[2] <= ch[0]) {
						if (ch[1] <= ch[0])
							cur[0]++;
						else
							cur[1]++;
					} else {
						cur[2]++;
					}

					moved = true;
				}
			} else {
				if (cur[2] < ch[2]) {
					cur[2]++;
					moved = true;
				}

				if (cur[1] < ch[1]) {
					cur[1]++;
					moved = true;
				}

				if (cur[0] < ch[0]) {
					cur[0]++;
					moved = true;
				}
			}

			if (!moved && cur[2] < target[2]) {
				cur[2]++;
				cur[1]++;
				cur[0]++;
			}
		}

		setPalette(current);

		if (!(level % 2)) {
			redraw(ctx, 0, 0, 640, 480);
			flush(ctx);
		}
	}

	return 0;
}

// app_showLogo (40A1D0): two pictures that fade in and out, then the picture of the loading
void Game::showLogo() {
	NlLibrary lib(Common::Path("logo.dat"));

	if (!lib.isOpen()) {
		warning("Game::showLogo: logo.dat does not open");

		return;
	}

	Vrt ctx(0, 0, 640, 480, 0);
	Common::Array<byte> palettes[2];
	NgbPtr pictures[2];
	Common::Array<byte> loadingPalette;
	byte black[1024] = {};

	setPalette(black);

	for (int i = 0; i < 2; i++) {
		lib.load(2 * i, palettes[i]);
		pictures[i] = loadPicture(lib, 2 * i + 1);
	}

	lib.load(4, loadingPalette);

	NgbPtr loading = loadPicture(lib, 5);

	for (int i = 0; i < 2; i++) {
		if (pictures[i])
			ctx.putNgb(*pictures[i]);

		if (palettes[i].size() < 1024 || fadeIn(ctx, palettes[i].data()) == -1)
			break;

		sleepMs(3000);

		if (fadeOut(ctx, palettes[i].data()) == -1 || takeKeyOrButton())
			break;
	}

	setPalette(loadingPalette);

	if (loading)
		ctx.putNgb(*loading);

	flush(ctx);
}

} // End of namespace Newrobinson

} // End of namespace NGI

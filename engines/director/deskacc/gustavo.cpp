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

#include "common/macresman.h"

#include "graphics/managed_surface.h"
#include "graphics/paletteman.h"

#include "director/director.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/deskacc/deskacc.h"

namespace Director {

static const int kGustavoSteps = 30;

// A picture with 16 colors, 0 is white and 15 black. Each byte has an operation and a number of pixels
static bool loadPictureGustavo(int num, Graphics::Surface &picture) {
	Common::MacResManager player;
	if (!player.open(findPath(Common::Path(g_director->getCurrentWindow()->getCurrentPath() + "Tour Engine", g_director->_dirSeparator))))
		return false;
	Common::ScopedPtr<Common::SeekableReadStream> stream(player.getResource(MKTAG('g', 'c', 'm', 'p'), -16001 + num));
	if (!stream)
		return false;

	const uint32 width = stream->readUint32BE(), height = stream->readUint32BE();
	if (!width || !height || width > 1024 || height > 1024)
		return false;

	picture.create(width, height, Graphics::PixelFormat::createFormatCLUT8());

	for (uint y = 0; y < height; y++) {
		byte *row = (byte *)picture.getBasePtr(0, y);
		for (uint x = 0; x < width && !stream->eos();) {
			const byte op = stream->readByte();
			uint count = (op & 0x3f) + 1;
			byte data = stream->readByte(), color = data >> 4;
			if ((op & 0xc0) == 0x40)
				count += (data & 0xf) << 6;

			int shift = (op & 0xc0) == 0xc0 ? 4 : (op & 0xc0) == 0x80 ? 4 : 8;
			for (uint i = 0; i < count && x < width; i++, x++) {
				byte pixel = color;
				switch (op & 0xc0) {
				case 0x00:		// The colors themselves
					if (i && !(i & 1))
						data = stream->readByte();
					pixel = i & 1 ? data & 0xf : data >> 4;
					break;

				case 0x80:		// Differences to the pixel before, or the color of the row above
					if (i) {
						if (!shift) {
							data = stream->readByte();
							shift = 8;
						}

						shift -= 2;
						const int diff = (data >> shift) & 3;
						if (diff == 3)
							color = y ? row[(int)x - picture.pitch] : 0;
						else
							color = (color + (diff == 1 ? 1 : diff == 2 ? -1 : 0)) & 0xf;
					}

					pixel = color;
					break;

				case 0xc0:		// This color or the next one
					if (!shift) {
						data = stream->readByte();
						shift = 8;
					}

					shift--;
					pixel = (color + ((data >> shift) & 1)) & 0xf;
					break;

				default:		// A run
					break;
				}

				row[x] = pixel;
			}
		}
	}

	return true;
}

// The original animates the palette: black is there at once, the grays come and go
static void drawPictureGustavo(const Graphics::Surface &picture, const Common::Rect &rect, int step) {
	Graphics::MacWindowManager *wm = g_director->_wm;
	Window *window = g_director->getCurrentWindow();
	uint32 colors[16];
	for (int i = 0; i < 16; i++) {
		const byte gray = i == 15 ? 0 : 255 - 255 * i * step / (14 * kGustavoSteps);
		colors[i] = wm->findBestColor(gray, gray, gray);
	}

	Graphics::ManagedSurface *surface = window->getSurface();
	Common::Rect clip(rect);
	clip.clip(Common::Rect(surface->w, surface->h));
	for (int y = clip.top; y < clip.bottom; y++)
		for (int x = clip.left; x < clip.right; x++)
			surface->setPixel(x, y, colors[*(const byte *)picture.getBasePtr(x - rect.left, y - rect.top)]);

	window->setDirty(true);
}

// Only for the screen, the next pictures are still matched with the real palette
static void fadeScreen(bool in) {
	if (g_director->_pixelformat.bytesPerPixel != 1)
		return;

	byte full[768], pal[768];
	if (in)
		g_director->syncPalette();
	g_system->getPaletteManager()->grabPalette(full, 0, 256);

	for (int step = 0; step <= kGustavoSteps; step++) {
		for (int i = 0; i < 768; i++)
			pal[i] = full[i] * (in ? step : kGustavoSteps - step) / kGustavoSteps;
		g_system->getPaletteManager()->setPalette(pal, 0, 256);
		waitTicks(1);
	}
}

// Mac II Software Overview: the action is in w, the center of the picture in x and y
void openGustavo() {
	const int action = savedVarVW('w').asInt();
	int x = savedVarVW('x').asInt(), y = savedVarVW('y').asInt();

	switch (action) {
	case 1:		// Is this a Mac II? Then it changes to 16 colors
		savedVarVW('w') = 0;
		return;

	case 3:
	case 5:
		fadeScreen(false);
		return;

	case 4:
	case 6:
		fadeScreen(true);
		return;

	default:
		break;
	}

	const int kind = action / 10, first = action == 2 ? 1 : action % 10, last = action == 2 ? 9 : first;
	if ((action != 2 && (kind < 1 || kind > 5)) || !first) {
		warning("openGustavo(): Unhandled action %d of 'Gustavo'", action);
		return;
	}

	Window *window = g_director->getCurrentWindow();
	const bool fades = action == 2 || kind == 1 || kind == 2;
	for (int num = first; num <= last; num++) {
		Graphics::Surface picture;
		if (!loadPictureGustavo(num, picture)) {
			warning("openGustavo(): Picture %d of 'Gustavo' not found", num);
			picture.free();
			return;
		}

		if (action == 2) {		// The introduction shows all of them, left and right
			x = num & 1 ? 213 : 426;
			y = 270;
		}
		Common::Rect rect(picture.w, picture.h);
		rect.moveTo(x - picture.w / 2, y - picture.h / 2);

		bool stop = false;
		if (kind != 2 && kind != 4) {
			window->render(true);		// The one before is gone
			for (int step = fades ? 0 : kGustavoSteps; step <= kGustavoSteps && !stop; step++) {
				drawPictureGustavo(picture, rect, step);
				stop = waitTicks(1);
			}
		}

		if (action == 2 && !stop)
			stop = waitTicks(90);

		if (action == 2 || kind == 2 || kind == 4) {
			for (int step = fades ? kGustavoSteps : 0; step >= 0 && !stop; step--) {
				drawPictureGustavo(picture, rect, step);
				stop = waitTicks(1);
			}

			window->render(true);
			g_director->draw();
		}

		picture.free();
	}
}

} // End of namespace Director

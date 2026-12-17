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

#include "common/endian.h"
#include "common/textconsole.h"

#include "gob/anifile.h"
#include "gob/dataio.h"
#include "gob/decfile.h"
#include "gob/gob.h"
#include "gob/sound/sound.h"
#include "gob/surface.h"
#include "gob/video.h"

#include "gob/pregob/onceupon/assets.h"

namespace Gob {

namespace OnceUpon {

ColorMap::ColorMap() {
	for (uint i = 0; i < ARRAYSIZE(colors); ++i)
		colors[i] = i;
}

void ColorMap::replace(byte from, byte to) {
	if (from == to)
		return;
	for (uint i = 0; i < ARRAYSIZE(colors); ++i)
		if (colors[i] == from)
			colors[i] = to;
}

Assets::Assets(GobEngine *vm) : _vm(vm) {
}

bool Assets::loadSample(GobEngine *vm, SoundDesc &sample, const char *name) {
	if (vm->getPlatform() != Common::kPlatformDOS)
		return vm->_sound->sampleLoad(&sample, SOUND_SND, name);

	int32 size = 0;
	byte *data = vm->_dataIO->getFile(name, size);
	if (data && size > 6) {
		const uint16 rate = READ_BE_UINT16(data + 4);
		if (sample.load(SOUND_SND, data, size)) {
			// DOS derives the sample timer divisor from the authored rate.
			if (rate && rate < sample._frequency)
				sample._frequency = rate;
			return true;
		}
	}

	delete[] data;
	warning("Once Upon: Failed to load sample \"%s\"", name);
	return false;
}

void Assets::invalidate() {
	_sheets.clear();
}

Common::SharedPtr<const CMPFile> Assets::acquireSheet(const Common::String &name, uint16 width, uint16 height, uint8 bpp) {
	// Names resolve within this mounted game. Keep the requested dimensions
	// because a sheet without an RXY builds its rectangle from them.
	for (uint i = _sheets.size(); i > 0; --i) {
		if (_sheets[i - 1].value.expired())
			_sheets.remove_at(i - 1);
	}
	for (uint i = 0; i < _sheets.size(); ++i) {
		const SheetEntry &entry = _sheets[i];
		if (entry.width == width && entry.height == height && entry.bpp == bpp && entry.name.equalsIgnoreCase(name))
			return entry.value.lock();
	}

	Common::SharedPtr<const CMPFile> sheet(new CMPFile(_vm, name, width, height, bpp));
	if (!sheet->empty()) {
		SheetEntry entry;
		entry.name = name;
		entry.width = width;
		entry.height = height;
		entry.bpp = bpp;
		entry.value = sheet;
		_sheets.push_back(entry);
	}
	return sheet;
}

Assets::Animation Assets::animation(const Common::String &name) {
	return Animation(new ANIFile(_vm, name, 320, 1, this));
}

Assets::Animation Assets::characterAnimation(byte hair, byte jacket, byte trousers) {
	ColorMap colors;
	colors.replace(15, 12);
	colors.replace(14, 10);
	colors.replace(8, 9);
	colors.replace(12, hair);
	colors.replace(10, jacket);
	colors.replace(9, trousers);
	ANIFile source(_vm, "ba.ani", 320, 1, this);
	return Animation(source.cloneRecolored(colors.colors));
}

Assets::Terrain Assets::forestTerrain(const Common::String &name) {
	DECFile *decoded = new DECFile(_vm, name, 320, 200, 1, this);
	if (_vm->getPlatform() == Common::kPlatformAmiga &&
			_vm->getGameType() == kGameTypeAbracadabra && name.equalsIgnoreCase("foret1.dec")) {
		decoded->setPartX(2, 9, 320);
		decoded->setPartX(4, 15, 320);
	}
	return Terrain(decoded);
}

Assets::Image Assets::forestEnergyIcons(const Surface &atlas) {
	Surface *icons = new Surface(7, 15, 1);
	icons->blit(atlas, 16, 0, 22, 14, 0, 0);
	return Image(icons);
}

void Assets::drawFramedBackground(Surface &dest, bool ending) {
	const uint16 height = ending ? 138 : 176;
	const char *name = ending ? "fin.cmp" : _vm->getGameType() == kGameTypeBabaYaga ? "present2.cmp" : "present.cmp";
	_vm->_video->drawPackedSprite("cadre.cmp", dest);
	Image scenery = image(name, 320, height);
	dest.blit(*scenery, 0, 0, 288, height - 1, 16, ending ? 50 : 12);
}

Assets::Image Assets::image(const Common::String &name, uint16 width, uint16 height) {
	Surface *decoded = new Surface(width, height, 1);
	_vm->_video->drawPackedSprite(name.c_str(), *decoded);
	return Image(decoded);
}

} // End of namespace OnceUpon

} // End of namespace Gob

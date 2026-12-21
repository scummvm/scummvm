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
#include "common/endian.h"
#include "common/file.h"

#include "ngi/adv/anigames/resources.h"

namespace NGI {

namespace AniGames {

enum {
	kNgb16Magic = 0x01F0CD16
};

int Picture::width() const {
	return _isDib ? _dib._width : (_ngb16 ? _bounds.width() : _ngb.width());
}

int Picture::height() const {
	return _isDib ? _dib._height : (_ngb16 ? _bounds.height() : _ngb.height());
}

void Picture::setOriginX(int x) {
	if (_isDib)
		_dib._x = x;
	else
		_ngb.setOriginX(x);
}

void Picture::setOriginY(int y) {
	if (_isDib)
		_dib._y = y;
	else
		_ngb.setOriginY(y);
}

void Picture::setOrigin(int x, int y) {
	setOriginX(x);
	setOriginY(y);
}

int Picture::originX() const {
	return _isDib ? _dib._x : _ngb._x0;
}

int Picture::originY() const {
	return _isDib ? _dib._y : _ngb._y0;
}

// NgbImage_isTransparent (405F70) with ngiGetNgbPixel
bool Picture::isTransparent(int x, int y) const {
	if (_isDib)
		return false;

	const Ngb &ngb = _ngb;
	const int px = x - ngb._x0;
	const int py = y - ngb._y0;
	const int width = ngb._x1 - ngb._x0 + 1;
	const int height = ngb._y1 - ngb._y0 + 1;
	const byte *file = ngb._data.data();

	if (px < 0 || px >= width || py < 0 || py >= height)
		return true;

	if (ngb._is565)
		return false;

	if (ngb._raw)
		return file[16 + py * width + px] == ngb._key;

	// the run length lines: the offset of the line, then runs of the skip, the length and the bytes
	uint32 at = READ_LE_UINT32(file + 16 + 4 * py);
	int rest = px;

	for (;;) {
		const uint32 head = READ_LE_UINT32(file + at);

		if (head & 0x8000)
			break;

		const int offset = rest - (head & 0xFFFF);

		if (offset < 0)
			break;

		const int length = head >> 16;

		if (offset < length)
			return false;

		at += length + 4;
		rest = offset - length;
	}

	return true;
}

bool CursorImage::load(const byte *file, uint size) {
	// ICONDIR (type 2 is a cursor), one ICONDIRENTRY, then the BITMAPINFOHEADER of the 1 bit image
	if (size < 22 || READ_LE_UINT16(file + 2) != 2 || !READ_LE_UINT16(file + 4))
		return false;

	_width = file[6] ? file[6] : 256;
	_height = file[7] ? file[7] : 256;
	_hotX = READ_LE_UINT16(file + 10);
	_hotY = READ_LE_UINT16(file + 12);

	const uint offset = READ_LE_UINT32(file + 18);
	const uint stride = (_width + 31) / 32 * 4;
	const uint masks = offset + 48 + stride * _height;

	if (offset + 48 > size || READ_LE_UINT16(file + offset + 14) != 1 || masks + stride * _height > size)
		return false;

	for (uint i = 0; i < 2; i++)
		_colors[i] = READ_LE_UINT32(file + offset + 40 + i * 4) & 0xFFFFFF;

	_pixels.resize(_width * _height);

	// the rows are stored from the bottom, the AND mask is transparent where set
	for (int y = 0; y < _height; y++) {
		const uint row = (_height - 1 - y) * stride;

		for (int x = 0; x < _width; x++) {
			const byte bit = 0x80 >> (x & 7);
			const bool mask = file[masks + row + x / 8] & bit;
			const bool color = file[offset + 48 + row + x / 8] & bit;

			_pixels[y * _width + x] = mask ? kKey : (color ? 1 : 0);
		}
	}

	return true;
}

Resources::Resources() : _texts(&_folders) {
}

void Resources::loadFolders(const IniFile &ini) {
	Common::Array<Common::String> lines;

	ini.getSection("folders", lines);

	for (uint i = 0; i < lines.size(); i++)
		_folders.add(lines[i]);
}

NlLibrary *Resources::getLib(const char *name) {
	Common::HashMap<Common::String, Common::SharedPtr<NlLibrary> >::iterator found = _libs.find(name);

	if (found != _libs.end())
		return found->_value.get();

	Common::Path path;

	if (!_folders.find(name, path)) {
		warning("Resources: the pak %s is not in the folders", name);

		return nullptr;
	}

	Common::SharedPtr<NlLibrary> lib(new NlLibrary(path));

	if (!lib->isOpen()) {
		warning("Resources: the pak %s does not open", name);

		return nullptr;
	}

	_libs[name] = lib;

	return lib.get();
}

Common::SharedPtr<Common::Array<byte> > Resources::getPalette(const char *name) {
	Common::HashMap<Common::String, Common::SharedPtr<Common::Array<byte> > >::iterator found = _palettes.find(name);

	if (found != _palettes.end())
		return found->_value;

	Common::SharedPtr<Common::Array<byte> > palette(new Common::Array<byte>());
	NlLibrary *lib = getLib("gfx.pak");

	if (!lib || !lib->loadByName(name, *palette))
		warning("Resources: the palette %s is not in gfx.pak", name);

	_palettes[name] = palette;

	return palette;
}

bool Resources::loadGfxMember(const char *name, Common::Array<byte> &data) {
	NlLibrary *lib = getLib("gfx.pak");

	return lib && lib->loadByName(name, data);
}

Picture *Resources::loadPicture(const ImageRow &row) {
	NlLibrary *lib = getLib("gfx.pak");
	Common::ScopedPtr<Picture> picture(new Picture());

	picture->_id = row._id;

	if (!lib || !lib->loadByName(row._file, picture->_file)) {
		warning("Resources: the picture %s is not in gfx.pak", row._file);

		return nullptr;
	}

	picture->_isDib = strstr(row._file, ".dib") != nullptr;

	const Common::Array<byte> &file = picture->_file;

	if (picture->_isDib) {
		// rsLoadBitmap and rsLoad with ngiGetDibInfo give the same descriptor
		if (file.size() < 32) {
			warning("Resources: the picture %s is too short", row._file);

			return nullptr;
		}

		const byte *info = file.data() + file.size() - 32;
		Dib16 &dib = picture->_dib;

		dib._x = READ_LE_INT32(info);
		dib._y = READ_LE_INT32(info + 4);
		dib._width = READ_LE_INT32(info + 8);
		dib._height = READ_LE_INT32(info + 12);
		dib._data = file.data();
		dib._size = file.size() - 32;
		dib._type = READ_LE_UINT32(info + 20);
		dib._flags = READ_LE_UINT32(info + 28);
	} else if (file.size() >= 16 && READ_LE_UINT32(file.data() + 12) == kNgb16Magic) {
		picture->_ngb16 = true;
		picture->_ngb.load(file.data(), file.size());
		picture->_bounds = Common::Rect(READ_LE_INT16(file.data()), READ_LE_INT16(file.data() + 2), READ_LE_INT16(file.data() + 4) + 1, READ_LE_INT16(file.data() + 6) + 1);
	} else if (picture->_ngb.load(file.data(), file.size())) {
		picture->_file.clear();
	} else {
		warning("Resources: the picture %s is not an NGB", row._file);

		return nullptr;
	}

	if (row._palette)
		picture->_palette = getPalette(row._palette);

	return picture.release();
}

Picture *Resources::loadPictureByName(const char *file, const char *palette) {
	ImageRow row = {-1, file, palette};

	return loadPicture(row);
}

Picture *Resources::getImage(int id) {
	Picture *picture = _images.use(id);

	if (picture)
		return picture;

	for (uint i = 0; i < kImageTableSize; i++) {
		if (kImageTable[i]._id == id) {
			picture = loadPicture(kImageTable[i]);

			return picture ? _images.add(id, picture) : nullptr;
		}
	}

	warning("Resources: no picture %d", id);

	return nullptr;
}

FontData *Resources::getFont(int id) {
	FontData *font = _fonts.use(id);

	if (font)
		return font;

	for (uint i = 0; i < kFontTableSize; i++) {
		if (kFontTable[i]._id != id)
			continue;

		NlLibrary *lib = getLib("fnt.pak");
		Common::ScopedPtr<FontData> loaded(new FontData());

		if (!lib || !lib->loadByName(kFontTable[i]._name, loaded->_file)) {
			warning("Resources: the font %s is not in fnt.pak", kFontTable[i]._name);

			return nullptr;
		}

		ngiGetFntInfo(loaded->_file.data(), &loaded->_info);
		loaded->_id = id;

		return _fonts.add(id, loaded.release());
	}

	warning("Resources: no font %d", id);

	return nullptr;
}

FontData *Resources::getFontByName(const Common::String &name) {
	for (uint i = 0; i < kFontTableSize; i++) {
		if (name.equalsIgnoreCase(kFontTable[i]._name))
			return getFont(kFontTable[i]._id);
	}

	return nullptr;
}

SoundData *Resources::readSound(const Common::String &name, bool loop) {
	NlLibrary *lib = getLib("snd.pak");
	Common::ScopedPtr<SoundData> sound(new SoundData());

	if (!lib || !lib->loadByName(name, sound->_wave)) {
		warning("Resources: the sound %s is not in snd.pak", name.c_str());

		return nullptr;
	}

	sound->_loop = loop;

	return sound.release();
}

Common::SharedPtr<SoundData> Resources::loadSound(const Common::String &name, bool loop) {
	return Common::SharedPtr<SoundData>(readSound(name, loop));
}

SoundData *Resources::getSound(int id) {
	SoundData *sound = _sounds.use(id);

	if (sound)
		return sound;

	for (uint i = 0; i < kSoundTableSize; i++) {
		if (kSoundTable[i]._id == id) {
			sound = readSound(kSoundTable[i]._name, kSoundTable[i]._loop);

			return sound ? _sounds.add(id, sound) : nullptr;
		}
	}

	warning("Resources: no sound %d", id);

	return nullptr;
}

CursorImage *Resources::getCursor(int id) {
	CursorImage *cursor = _cursors.use(id);

	if (cursor)
		return cursor;

	for (uint i = 0; i < kCursorTableSize; i++) {
		if (kCursorTable[i]._id != id)
			continue;

		Common::Path path;
		Common::File file;
		Common::Array<byte> data;
		Common::ScopedPtr<CursorImage> loaded(new CursorImage());

		if (!_folders.find(kCursorTable[i]._file, path) || !file.open(path)) {
			warning("Resources: the cursor %s is not in the folders", kCursorTable[i]._file);

			return nullptr;
		}

		data.resize(file.size());
		file.read(data.data(), data.size());

		if (!loaded->load(data.data(), data.size())) {
			warning("Resources: the cursor %s is not a 1 bit cursor", kCursorTable[i]._file);

			return nullptr;
		}

		return _cursors.add(id, loaded.release());
	}

	warning("Resources: no cursor %d", id);

	return nullptr;
}

} // End of namespace AniGames

} // End of namespace NGI

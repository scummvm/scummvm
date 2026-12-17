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

#include "ngi/ngi.h"
#include "ngi/gfx.h"

#include "graphics/managed_surface.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

// MemoryObject_ctor (429EA0)
MemoryObject::MemoryObject(const Common::Path &name) : MemoryObject() {
	// the library is searched by the name after the last backslash (getFileInfo, 43AF70)
	Common::String fileName = name.toString();

	while (fileName.contains('\\'))
		fileName.deleteChar(0);

	_memfilename = Common::Path(fileName);

	if (g_ngi->_currArchive) {
		_fromFile = 0;
		_mflags = 1;
		_libHandle = g_ngi->_currArchive;
	} else {
		_mflags |= 1;
	}
}

// MemoryObject_setFlag1 (42A160)
void MemoryObject::setFlag1(bool on) {
	if (on)
		_mflags |= 1;
	else if (_mflags & 1)
		_mflags ^= 1;
}

// Texture_ctor (42A320)
Texture::Texture(const Common::Path &name, bool archive) : MemoryObject(name),
	_x(0),
	_y(0),
	_z(0),
	_hasMirroredBitmap(0),
	_alpha(-1),
	_width(0),
	_height(0) {
	if (archive && g_ngi->_currArchive)
		_mflags |= 1;
}

// Texture_ctorFromBitmap (42A270)
Texture::Texture(Bitmap *bitmap) :
	_x(0),
	_y(0),
	_z(0),
	_hasMirroredBitmap(0),
	_alpha(-1),
	_width(bitmap->_width),
	_height(bitmap->_height) {
	_bitmap.reset(bitmap);
	_dataSize = bitmap->_dataSize + 32;
}

// Texture_getDimensions (42AC60)
Dims Texture::getDimensions() const {
	// Texture_getDimensions (40C520, 199705) loads the picture as well
	if (!_bitmap && (g_ngi->usesEngine2005() || g_ngi->usesEngine1997()))
		const_cast<Texture *>(this)->init();

	return Dims(_width, _height);
}

// Texture_isPixelOpaqueAtPos (42AD70)
bool Texture::isPixelOpaqueAtPos(int x, int y) {
	if (x < _x || x >= _x + _width || y < _y || y >= _y + _height)
		return false;

	getPixelData();

	const Texture *self = this;

	return (self->getColor(static_cast<uint>(x - _x), static_cast<uint>(y - _y)) >> 24) != 0;
}

// Texture_renderAt (42B010)
void Texture::renderAt(int x, int y) {
	if (!_bitmap)
		init();

	if (!_bitmap)
		return;

	_bitmap->_flags &= ~0x1000000;

	int posX = _x;
	int posY = _y;

	if (x != -1)
		posX = x;

	if (y != -1)
		posY = y;

	_bitmap->putDib(posX, posY, Palette(), _alpha);
}

// AniObject_render (435910), Movement_draw (433C20): bitmap_scale (43C6E0) of the picture
Bitmap *Texture::getScaledBitmap(double factor, int mode, bool rebuild) {
	if (!rebuild && _scaledBitmap && _scaledFactor - factor <= 0.05 && _scaledFactor - factor >= -0.05)
		return _scaledBitmap.get();

	Popovich::Texture_toRaw(this);

	const Bitmap *source = getPixelData();
	Popovich::ScaledBitmap result;

	_scaledBitmap.reset();
	_scaledFactor = factor;

	// the decoded picture is the raw 32 bit form (Texture_toRaw) whatever the file had
	const int type = source && source->_type == MKTAG('C', 'B', 0x80, 0x08) ? Popovich::kBitmapTypeARGB32 : (source ? source->_type : 0);

	if (!source || !source->_surface)
		return nullptr;

	// the scaling works on the pixels in the order of the memory of a DIB, the bottom row first
	Common::Array<uint32> memory(MAX(source->_width * source->_height, 1));

	for (int y = 0; y < source->_height; y++)
		memcpy(memory.data() + source->_width * (source->_height - 1 - y), source->_surface->getBasePtr(0, y), 4 * source->_width);

	if (!Popovich::bitmap_scale(source->_x, source->_y, source->_width, source->_height, memory.data(), type, static_cast<float>(factor), mode, &result))
		return nullptr;

	Bitmap *scaled = new Bitmap();

	scaled->_x = result._x;
	scaled->_y = result._y;
	scaled->_width = result._width;
	scaled->_height = result._height;
	scaled->_type = result._type;
	scaled->_dataSize = result._dataSize;
	scaled->_surface = new Graphics::ManagedSurface();
	scaled->_surface->create(MAX(result._width, 1), MAX(result._height, 1), Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24));

	for (int y = 0; y < result._height; y++)
		memcpy(scaled->_surface->getBasePtr(0, y), result._pixels + result._width * (result._height - 1 - y), 4 * result._width);

	free(result._pixels);

	_scaledBitmap.reset(scaled);

	return _scaledBitmap.get();
}

// PictureObject_ctor (42BA50)
PictureObject::PictureObject(const Common::Path &name, bool archive) {
	_objtype = kObjTypePictureObject;
	_picture = new Texture(name, archive);
	_x = _picture->_x;
	_y = _picture->_y;
	_z = _picture->getZ();
	_ox2 = _x;
	_oy2 = _y;
}

// PictureObject_ctorFromBitmap (42BB10)
PictureObject::PictureObject(Bitmap *bitmap) {
	_objtype = kObjTypePictureObject;
	_picture = new Texture(bitmap);
	_x = 0;
	_y = 0;
	_ox2 = 0;
	_oy2 = 0;
}

// PictureObject_resetHome (42BD20)
void PictureObject::resetHome() {
	_x = _ox2;
	_y = _oy2;
}

// PictureObject_setHome (42BD30)
void PictureObject::setHome(int x, int y) {
	_ox2 = x;
	_oy2 = y;
}

// The 32 bit pictures of 200502 (Ngi32.dll): rows from the bottom, B G R A, DIB_8888_RLE commands
void Bitmap::decodeArgb(const byte *pixels) {
	_surface = new Graphics::ManagedSurface();
	_surface->create(_width, _height, Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24));
	_surface->clear(0);

	Common::Array<uint32> memory(MAX(_width * _height, 1));

	if (_type == MKTAG('C', 'B', 0x80, 0x08)) {
		_argbRle.resize(_dataSize);
		memcpy(_argbRle.data(), pixels, _dataSize);
		ngiDibRleTo8888(pixels, _dataSize, _width, _height, memory.data());
	} else {
		memcpy(memory.data(), pixels, 4 * _width * _height);
	}

	for (int y = 0; y < _height; y++)
		memcpy(_surface->getBasePtr(0, y), memory.data() + _width * (_height - 1 - y), 4 * _width);
}

// Texture_toRle (42AE70): a raw 32 bit picture becomes run length
void Texture::toRle() {
	getPixelData();

	if (!_bitmap || _bitmap->_type != MKTAG('C', 'B', 0x88, 0x88) || !_bitmap->_surface)
		return;

	Common::Array<uint32> memory(MAX(_bitmap->_width * _bitmap->_height, 1));

	for (int y = 0; y < _bitmap->_height; y++)
		memcpy(memory.data() + _bitmap->_width * (_bitmap->_height - 1 - y), _bitmap->_surface->getBasePtr(0, y), 4 * _bitmap->_width);

	ngiDib8888ToRle(memory.data(), _bitmap->_width, _bitmap->_height, _bitmap->_argbRle);
	_bitmap->_type = MKTAG('C', 'B', 0x80, 0x08);
	_bitmap->_dataSize = _bitmap->_argbRle.size();
}

// Texture_toRaw (42AEA0): a run length picture becomes raw, the surface has the pixels already
void Texture::toRaw() {
	getPixelData();

	if (!_bitmap || _bitmap->_type != MKTAG('C', 'B', 0x80, 0x08))
		return;

	_bitmap->_argbRle.clear();
	_bitmap->_type = MKTAG('C', 'B', 0x88, 0x88);
	_bitmap->_dataSize = 4 * _bitmap->_width * _bitmap->_height;
}

namespace Popovich {

Texture *Texture_ctorDefault() {
	return new Texture();
}

Texture *Texture_ctorFromBitmap(Bitmap *bitmap) {
	return new Texture(bitmap);
}

Texture *Texture_ctor(const Common::String &name, bool archive) {
	return new Texture(Common::Path(name), archive);
}

BigPicture *BigPicture_ctor(const Common::String &name) {
	return new BigPicture(Common::Path(name));
}

PictureObject *PictureObject_ctor(const Common::String &name, bool archive) {
	return new PictureObject(Common::Path(name), archive);
}

PictureObject *PictureObject_ctorFromBitmap(Bitmap *bitmap) {
	return new PictureObject(bitmap);
}

void Texture_toRle(Texture *texture) {
	texture->toRle();
}

void Texture_toRaw(Texture *texture) {
	texture->toRaw();
}

} // End of namespace Popovich

} // End of namespace NGI

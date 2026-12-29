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

#include "common/memstream.h"
#include "graphics/macgui/macwindowmanager.h"
#include "image/pict.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/score.h"
#include "director/window.h"
#include "director/castmember/picture.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"

namespace Director {

PictureCastMember::PictureCastMember(Cast *cast, uint16 castId) : BitmapCastMember(cast, castId) {
	_sourceType = kCastPicture;
}

Common::SeekableReadStream *PictureCastMember::openPict() {
	for (auto &it : _children) {
		if (it.tag == MKTAG('P', 'I', 'C', 'T'))
			return _cast->getResource(it.tag, it.index);
	}
	return nullptr;
}

static Common::Rect readPictFrame(Common::SeekableReadStream &stream) {
	stream.skip(2);	// Size
	Common::Rect frame;
	frame.top = stream.readSint16BE();
	frame.left = stream.readSint16BE();
	frame.bottom = stream.readSint16BE();
	frame.right = stream.readSint16BE();
	return frame.isValidRect() ? frame : Common::Rect();
}

void PictureCastMember::readFrame() {
	Common::ScopedPtr<Common::SeekableReadStream> pict(openPict());
	if (pict)
		_initialRect = readPictFrame(*pict);
	_loaded = false;
}

bool PictureCastMember::draw(Image::PICTDecoder &decoder) {
	const Common::Array<byte> &pict = *_picture->_pict;
	Common::MemoryReadStream stream(pict.data(), pict.size());
	decoder.setFontManager(g_director->_wm->_fontMan);
	return decoder.loadStream(stream) && decoder.getSurface()->w > 0 && decoder.getSurface()->h > 0;
}

void PictureCastMember::load() {
	if (_loaded)
		return;
	_loaded = true;

	Common::ScopedPtr<Common::SeekableReadStream> stream(openPict());
	if (!stream || stream->size() < 10) {
		warning("PictureCastMember::load(): No picture for cast member %d", _castId);
		return;
	}

	// For Lingo, in its own size
	delete _picture;
	_picture = new Picture();
	_picture->_pict = Common::SharedPtr<Common::Array<byte> >(new Common::Array<byte>(stream->size()));
	stream->read(_picture->_pict->data(), stream->size());

	Image::PICTDecoder decoder;
	decoder.setOutputRect(Common::Rect(_initialRect.width(), _initialRect.height()));
	if (_initialRect.isEmpty() || !draw(decoder)) {
		warning("PictureCastMember::load(): Cannot draw the picture of cast member %d", _castId);
		return;
	}

	Picture *picture = new Picture(decoder);
	picture->_pict = _picture->_pict;
	delete _picture;
	_picture = picture;
	convertToStage();
}

// The picture of a bitmap member becomes a PICT with this bitmap in 32 bits
void PictureCastMember::createPict(Picture &picture) {
	const Graphics::Surface &surface = picture._surface;
	if (surface.w <= 0 || surface.h <= 0)
		return;
	const byte *palette = picture.getPaletteCount() ? picture._palette : g_director->getPalette();

	Common::Rect frame(surface.w, surface.h);
	frame.translate(picture._origin.x, picture._origin.y);

	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	const auto writeRect = [&](const Common::Rect &rect) {
		stream.writeSint16BE(rect.top);
		stream.writeSint16BE(rect.left);
		stream.writeSint16BE(rect.bottom);
		stream.writeSint16BE(rect.right);
	};

	const uint32 resolution = 72 << 16;

	stream.writeUint16BE(0);	// Size, see below
	writeRect(frame);
	stream.writeUint32BE(0x001102ff);	// Version 2
	stream.writeUint16BE(0x0c00);
	stream.writeSint32BE(-1);
	stream.writeSint32BE(frame.left * 0x10000);
	stream.writeSint32BE(frame.top * 0x10000);
	stream.writeSint32BE(frame.right * 0x10000);
	stream.writeSint32BE(frame.bottom * 0x10000);
	stream.writeUint32BE(0);
	stream.writeUint16BE(0x0001);	// Clip
	stream.writeUint16BE(10);
	writeRect(frame);

	// A row has less than 0x4000 bytes
	for (int left = 0; left < surface.w; left += 4095) {
		Common::Rect strip(frame);
		strip.left += left;
		strip.right = MIN<int>(frame.right, strip.left + 4095);

		stream.writeUint16BE(0x009a);	// DirectBitsRect
		stream.writeUint32BE(0xff);
		stream.writeUint16BE(0x8000 | (strip.width() * 4));
		writeRect(strip);

		stream.writeUint16BE(0);
		stream.writeUint16BE(1);	// Not packed
		stream.writeUint32BE(0);
		stream.writeUint32BE(resolution);
		stream.writeUint32BE(resolution);
		stream.writeUint16BE(16);	// RGB
		stream.writeUint16BE(32);
		stream.writeUint16BE(3);
		stream.writeUint16BE(8);
		stream.writeUint32BE(0);
		stream.writeUint32BE(0);
		stream.writeUint32BE(0);

		writeRect(strip);
		writeRect(strip);
		stream.writeUint16BE(0);	// Copy

		for (int y = 0; y < surface.h; y++) {
			for (int x = strip.left - frame.left; x < strip.right - frame.left; x++) {
				const uint32 pixel = surface.getPixel(x, y);
				byte color[4] = { 0, 0, 0, 0 };
				if (surface.format.isCLUT8())
					memcpy(color + 1, palette + pixel * 3, 3);
				else
					surface.format.colorToRGB(pixel, color[1], color[2], color[3]);

				stream.write(color, 4);
			}
		}
	}

	stream.writeUint16BE(0x00ff);

	picture._pict = Common::SharedPtr<Common::Array<byte> >(new Common::Array<byte>(stream.getData(), stream.size()));
	WRITE_BE_UINT16(picture._pict->data(), stream.size() & 0xffff);
}

void PictureCastMember::setField(int field, const Datum &value) {
	if (field == kTheRegPoint || field == kTheRect)	// Ignored
		return;
	if (field == kThePicture && value.type == PICTUREREF && value.u.picture->_picture && !value.u.picture->_picture->_pict)
		createPict(*value.u.picture->_picture);

	BitmapCastMember::setField(field, value);
	if (field == kThePicture && _picture && _picture->_pict) {
		Common::MemoryReadStream stream(_picture->_pict->data(), _picture->_pict->size());
		_initialRect = readPictFrame(stream);
	}
}

void PictureCastMember::writeMedia(Common::Array<SavedChunk> &media) {
	if (!_isPictureChanged || !_picture || !_picture->_pict)
		return;
	SavedChunk chunk;
	chunk.tag = MKTAG('P', 'I', 'C', 'T');
	chunk.data = *_picture->_pict;
	media.push_back(chunk);
}

bool PictureCastMember::isModified() {
	// The colors are the ones of the palette when it was drawn
	return BitmapCastMember::isModified() || (_picture && _picture->_pict && g_director->_wm->_pixelformat.isCLUT8() &&
			!_ditheredTargetClut.isNull() && _ditheredTargetClut != g_director->getCurrentMovie()->getScore()->getCurrentPalette());
}

Graphics::MacWidget *PictureCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	load();
	if (!_picture || !_picture->_pict || bbox.isEmpty())
		return nullptr;

	Image::PICTDecoder decoder;
	decoder.setOutputRect(bbox);
	if (!draw(decoder))
		return nullptr;

	const Graphics::Surface &picture = *decoder.getSurface();
	const Graphics::Palette &palette = decoder.getPalette();
	const Graphics::Surface *mask = decoder.getMask();
	XtraWidget *widget = new XtraWidget(bbox);
	if (mask)
		widget->createMask();

	uint32 last = 0, color = 0;
	bool hasLast = false;
	for (int y = 0; y < bbox.height(); y++) {
		// Only pictures of QuickTime have another size
		const int srcY = y * picture.h / bbox.height();
		for (int x = 0; x < bbox.width(); x++) {
			const int srcX = x * picture.w / bbox.width();
			if (mask) {
				if (!mask->getPixel(srcX, srcY))
					continue;

				widget->_mask->setPixel(x, y, 255);
			}

			const uint32 pixel = picture.getPixel(srcX, srcY);
			if (!hasLast || pixel != last) {
				byte r, g, b;
				if (!picture.format.isCLUT8())
					picture.format.colorToRGB(pixel, r, g, b);
				else if (pixel < palette.size())
					palette.get(pixel, r, g, b);
				else
					r = g = b = pixel ? 0 : 0xff;	// Without a palette it is black and white

				color = g_director->_wm->findBestColor(r, g, b);
				last = pixel;
				hasLast = true;
			}

			widget->getSurface()->setPixel(x, y, color);
		}
	}

	_ditheredTargetClut = g_director->getCurrentMovie()->getScore()->getCurrentPalette();
	return widget;
}

} // End of namespace Director

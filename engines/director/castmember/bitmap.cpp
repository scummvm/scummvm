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

#include "common/config-manager.h"
#include "common/formats/iff_container.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/macresman.h"
#include "graphics/surface.h"
#include "graphics/macgui/macwidget.h"
#include "image/bmp.h"
#include "image/jpeg.h"
#include "image/pict.h"
#include "image/png.h"
#include "image/tga.h"
#include "video/qt_data.h"

#include "director/director.h"
#include "director/frame.h"
#include "director/cast.h"
#include "director/images.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/quad.h"
#include "director/score.h"
#include "director/util.h"
#include "director/sprite.h"
#include "director/types.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras-cast/animgifxtra.h"

namespace Director {

BitmapCastMember::BitmapCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint32 castTag, uint16 version, uint8 flags1)
		: CastMember(cast, castId, stream) {
	_type = kCastBitmap;
	_picture = new Picture();
	_ditheredImg = nullptr;
	_matte = nullptr;
	_noMatte = false;
	_bytes = 0;
	_pitch = 0;
	_flags2 = 0;
	_regX = _regY = 0;
	_clut = CastMemberID(0, 0);
	_ditheredTargetClut = CastMemberID(0, 0);
	_bitsPerPixel = 0;
	_external = false;
	_editVersion = 0;
	_updateFlags = 0;
	_version = version;

	if (debugChannelSet(5, kDebugLoading)) {
		stream.hexdump(stream.size());
	}

	if (version < kFileVer400) {
		_flags1 = flags1;	// region: 0 - auto, 1 - matte, 2 - disabled

		_updateFlags |= (_flags1 & kFlagCenterRegPointD4) ? kFlagCenterRegPoint : 0;
		_updateFlags |= (_flags1 & kFlagMatteD4) ? kFlagMatte : 0;

		_bytes = stream.readUint16();
		// A little context about how bitmap bounding boxes are stored.
		// In the Director editor, images can be edited on a big scrolling canvas with
		// the image in the middle. _initialRect describes the location on that virtual
		// canvas, with the top-left being the start position of the image.
		// _regX and _regY is the registration offset, in canvas space.
		// This means if a bitmap cast member is placed at (64, 64) on the score, the
		// registration offset of the image is placed at (64, 64).
		// By default the registration offset is the dead centre of the image.
		// _boundingRect I think is used internally by the editor and not elsewhere.
		_initialRect = Movie::readRect(stream);
		_boundingRect = Movie::readRect(stream);
		_regY = stream.readSint16();
		_regX = stream.readSint16();

		if (_bytes & 0x8000) {
			_bitsPerPixel = stream.readUint16();
			int clutId = stream.readSint16();

			if (clutId <= 0) // builtin palette
				_clut = CastMemberID(clutId - 1, -1);
			else
				_clut = CastMemberID(clutId, DEFAULT_CAST_LIB);
		} else {
			_bitsPerPixel = 1;
			_clut = CastMemberID(kClutSystemMac, -1);
		}

		_pitch = _initialRect.width();

		if (_bitsPerPixel == 1) {
			if (_pitch % 16)
				_pitch += 16 - (_initialRect.width() % 16);
		}

		_pitch = (_pitch * _bitsPerPixel + 7) >> 3;
		if (_pitch % 2)
			_pitch += 2 - (_pitch % 2);

		// The rows of VideoWorks bitmaps may have an odd size
		if (version < kFileVer100)
			_pitch = _bytes & 0x3fff;

	} else if (version >= kFileVer400 && version < kFileVer600) {
		_flags1 = flags1;

		_updateFlags |= (_flags1 & kFlagCenterRegPointD4) ? kFlagCenterRegPoint : 0;
		_updateFlags |= (_flags1 & kFlagMatteD4) ? kFlagMatte : 0;

		_pitch = stream.readUint16();
		_pitch &= 0x0fff;

		_initialRect = Movie::readRect(stream);
		_boundingRect = Movie::readRect(stream);
		_regY = stream.readUint16();
		_regX = stream.readUint16();

		_bitsPerPixel = 0;

		if (stream.pos() < stream.size()) {
			// castSize is > 22 bytes
			stream.readByte();
			_bitsPerPixel = stream.readByte();
			int clutCastLib = -1;
			if (version >= kFileVer500) {
				clutCastLib = stream.readSint16();
			}
			int clutId = stream.readSint16();

			if (clutId <= 0) // builtin palette
				_clut = CastMemberID(clutId - 1, -1);
			else if (clutId > 0) {
				const int castLib = _cast->castLibFromReference(clutCastLib);
				_clut = castLib ? CastMemberID(clutId, castLib) : CastMemberID();
			}
			if (stream.pos() < stream.size()) {
				// castSize > 26 bytes on D4, > 28 bytes on D5
				stream.readUint16();
				/* uint16 unk1 = */ stream.readUint16();
				stream.readUint16();

				stream.readUint32();
				stream.readUint32();

				_flags2 = stream.readUint16();
			}
		}

		if (_bitsPerPixel == 0)
			_bitsPerPixel = 1;

		int tail = stream.size() - stream.pos();
		if (tail > 0) {
			warning("BUILDBOT: BitmapCastMember: %d bytes left", tail);
			if (debugChannelSet(2, kDebugLoading)) {
				byte buf[256];
				tail = MIN(256, tail);
				stream.read(buf, tail);
				debug("BitmapCastMember: tail");
				Common::hexdump(buf, tail);
			}
		}
	} else if (version >= kFileVer600) {
		_flags1 = flags1;
		_pitch = stream.readUint16();

		_initialRect = Movie::readRect(stream);

		if (version >= kFileVer700) {
			_alphaThreshold = stream.readByte();
			stream.readByte(); // padding
		} else {
			stream.readUint16(); // padding
		}

		_editVersion = stream.readUint16();

		_scrollPoint.y = stream.readSint16();
		_scrollPoint.x = stream.readSint16();

		_regY = stream.readUint16();
		_regX = stream.readUint16();

		// Files of Director 6 leave this byte out when the bitmap has only one bit
		if (stream.pos() < stream.size())
			_updateFlags = stream.readByte();

		// This is color image flag
		if (_pitch & 0x8000) {
			_pitch &= 0x3fff;

			_bitsPerPixel = stream.readByte();

			int clutCastLib = -1;
			if (version >= kFileVer500) {
				clutCastLib = stream.readSint16();
			}
			int clutId = stream.readSint16();

			if (clutId <= 0) // builtin palette
				_clut = CastMemberID(clutId - 1, -1);
			else if (clutId > 0) {
				const int castLib = _cast->castLibFromReference(clutCastLib);
				_clut = castLib ? CastMemberID(clutId, castLib) : CastMemberID();
			}
		} else {
			_bitsPerPixel = 1;
		}

		int tail = stream.size() - stream.pos();
		if (tail > 0) {
			warning("BUILDBOT: BitmapCastMember: %d bytes left", tail);
			if (debugChannelSet(2, kDebugLoading)) {
				byte buf[256];
				tail = MIN(256, tail);
				stream.read(buf, tail);
				debug("BitmapCastMember: tail");
				Common::hexdump(buf, tail);
			}
		}
	}

	debugC(3, kDebugLoading, "  BitmapCastMember: %s", formatInfo().c_str());

	_tag = castTag;
}

BitmapCastMember::BitmapCastMember(Cast *cast, uint16 castId)
	: CastMember(cast, castId) {
	_type = kCastBitmap;
	_picture = new Picture();
	_ditheredImg = nullptr;
	_matte = nullptr;
	_noMatte = false;
	_bytes = 0;
	_pitch = 0;
	_flags1 = 0;
	_flags2 = 0;
	_regX = _regY = 0;

	_clut = g_director->getCurrentMovie()->_defaultPalette;
	_ditheredTargetClut = CastMemberID(0, 0);
	_bitsPerPixel = 32;
	_tag = 0;
	_external = false;
	_alphaThreshold = 1;
	_editVersion = 0;
	_updateFlags = kFlagCenterRegPoint | kFlagNoAutoCrop;
	_loaded = true;

	_version = g_director->getVersion();
}

BitmapCastMember::BitmapCastMember(Cast *cast, uint16 castId, Image::ImageDecoder *img, uint8 flags1)
	: CastMember(cast, castId) {
	_type = kCastBitmap;
	_matte = nullptr;
	_noMatte = false;
	_bytes = 0;
	if (img != nullptr) {
		_picture = new Picture(*img);
	}

	_isPictureChanged = true;
	_ditheredImg = nullptr;
	_clut = CastMemberID(0, 0);
	_ditheredTargetClut = CastMemberID(0, 0);
	_initialRect = Common::Rect(0, 0, img->getSurface()->w, img->getSurface()->h);
	_pitch = img->getSurface()->pitch;
	_bitsPerPixel = img->getSurface()->format.bytesPerPixel * 8;
	_regY = img->getSurface()->h / 2;
	_regX = img->getSurface()->w / 2;
	_flags1 = flags1;
	_flags2 = 0;
	_tag = 0;
	_external = false;
	_editVersion = 0;
	_updateFlags = 0;

	_version = g_director->getVersion();
}

BitmapCastMember::BitmapCastMember(Cast *cast, uint16 castId, BitmapCastMember &source)
	: CastMember(cast, castId) {
	_type = kCastBitmap;
	// force a load so we can copy the cast resource information
	source.load();
	_loaded = true;

	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	_sourceType = source._sourceType;
	if (cast == source._cast)
		_children = source._children;

	_picture = source._picture ? new Picture(*source._picture) : nullptr;
	_ditheredImg = nullptr;
	_matte = nullptr;

	_pitch = source._pitch;
	_regX = source._regX;
	_regY = source._regY;
	_flags2 = source._flags2;
	_bytes = source._bytes;
	_clut = source._clut;
	_ditheredTargetClut = source._ditheredTargetClut;
	_editVersion = source._editVersion;
	_updateFlags = source._updateFlags;
	_alphaThreshold = source._alphaThreshold;
	_scrollPoint = source._scrollPoint;

	_bitsPerPixel = source._bitsPerPixel;

	_tag = source._tag;
	_matte = nullptr;
	_noMatte = false;
	_external = source._external;
	_isPictureChanged = source._isPictureChanged;

	_version = source._version;

	warning("BitmapCastMember(): Duplicating source %d to target %d! This is unlikely to work properly, as the resource loader is based on the cast ID", source._castId, castId);
}

BitmapCastMember::~BitmapCastMember() {
	delete _picture;

	if (_ditheredImg) {
		_ditheredImg->free();
		delete _ditheredImg;
		_ditheredImg = nullptr;
	}

	if (_matte) {
		_matte->free();
		delete _matte;
		_matte = nullptr;
	}
}

// Copies a bitmap, stretched to the size of the sprite. The indexes are those of the member before any conversion
static void copyStretchBitmap(const Graphics::Surface *src, const Graphics::Surface &indexes, Graphics::Surface *target, const Common::Rect &srcRect, const Common::Rect &bbox, const byte *pal = nullptr, bool is1Bit = false) {
	const int w = bbox.width(), h = bbox.height();
	const int srcW = indexes.w, srcH = indexes.h;

	if (g_director->getPlatform() != Common::kPlatformMacintosh || g_director->getVersion() >= 700 ||
			(g_director->getVersion() < 500 && src == &indexes) ||	// copyStretchImg() does it
			indexes.format.bytesPerPixel != 1 || src->w != srcW || src->h != srcH ||
			w <= 0 || h <= 0 || srcW <= 0 || srcH <= 0 || (w >= srcW && h >= srcH)) {
		copyStretchImg(src, target, srcRect, bbox, pal, is1Bit);
		return;
	}

	// If several pixels become one, QuickDraw takes the one with the highest index, so thin lines stay
	Graphics::Surface shrunk;
	shrunk.create(w, h, src->format);
	const int bpp = src->format.bytesPerPixel;
	Common::Array<int> highest(w);

	const int steps = MAX(h, srcH);
	int lastY = -1;
	for (int i = 0; i < steps; i++) {
		const int srcY = h < srcH ? i : i * srcH / h;
		const int y = h < srcH ? MIN((2 * i * h + srcH) / (2 * srcH), h - 1) : i;
		if (y != lastY)
			Common::fill(highest.begin(), highest.end(), -1);
		lastY = y;

		for (int x = 0; x < w; x++) {
			const int start = w < srcW ? (2 * x * srcW + w) / (2 * w) : x * srcW / w;
			const int end = w < srcW ? (2 * (x + 1) * srcW + w) / (2 * w) : start + 1;
			for (int srcX = start; srcX < MIN(end, srcW); srcX++) {
				const int index = *(const byte *)indexes.getBasePtr(srcX, srcY);
				if (index > highest[x]) {
					highest[x] = index;
					memcpy(shrunk.getBasePtr(x, y), src->getBasePtr(srcX, srcY), bpp);
				}
			}
		}
	}

	copyStretchImg(&shrunk, target, Common::Rect(w, h), bbox, pal);
	shrunk.free();
}

// From D7 on, a smaller picture gets the average color of the pixels that become one
static void copyAveraged(const Graphics::Surface *src, Graphics::Surface *target, const Common::Rect &bbox) {
	const int w = bbox.width(), h = bbox.height();
	const Graphics::PixelFormat &format = g_director->_wm->_pixelformat;
	Graphics::Surface *source = src->convertTo(format, g_director->_wm->getPalette(), g_director->_wm->getPaletteSize());
	Graphics::Surface shrunk;
	shrunk.create(w, h, format);

	for (int y = 0; y < h; y++) {
		const int top = y * src->h / h, bottom = MAX(top + 1, (y + 1) * src->h / h);
		for (int x = 0; x < w; x++) {
			const int left = x * src->w / w, right = MAX(left + 1, (x + 1) * src->w / w);
			const uint count = (right - left) * (bottom - top);
			uint sumR = 0, sumG = 0, sumB = 0;
			for (int srcY = top; srcY < bottom; srcY++) {
				for (int srcX = left; srcX < right; srcX++) {
					byte r, g, b;
					format.colorToRGB(source->getPixel(srcX, srcY), r, g, b);
					sumR += r;
					sumG += g;
					sumB += b;
				}
			}

			shrunk.setPixel(x, y, format.RGBToColor(sumR / count, sumG / count, sumB / count));
		}
	}

	target->copyFrom(shrunk);
	shrunk.free();
	source->free();
	delete source;
}

Graphics::MacWidget *BitmapCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (!_picture) {
		warning("BitmapCastMember::createWidget: No picture");
		return nullptr;
	}

	// skip creating widget when the bbox is not available, maybe we should create it using initialRect
	if (!bbox.width() || !bbox.height())
		return nullptr;

	// Check if we need to dither the image
	const Graphics::PixelFormat &dstFmt = g_director->_wm->_pixelformat;
	const Graphics::PixelFormat &srcFmt = _picture->_surface.format;
	int dstBpp = dstFmt.bytesPerPixel;
	int srcBpp = srcFmt.bytesPerPixel;

	const byte *pal = _picture->_palette;
	bool previouslyDithered = _ditheredImg != nullptr;

	// The inks compare colors, so the alpha channel is only in the mask
	const bool isOpaque = g_director->getVersion() < 700 || _picture->_surface.detectAlpha() == Graphics::ALPHA_OPAQUE;

	// _ditheredImg should contain a cached copy of the bitmap after any expensive
	// colourspace transformations (e.g. palette remapping or dithering).

	if (isModified() || !previouslyDithered) {
		if (_ditheredImg) {
			_ditheredImg->free();
			delete _ditheredImg;
			_ditheredImg = nullptr;
			_ditheredTargetClut = CastMemberID(0, 0);
		}

		if (dstBpp == 1) {
			// ScummVM using 8-bit video

			_ditheredImg = getDitherImg();
			if (srcBpp > 1)
				pal = g_director->_wm->getPalette();
		} else {
			// ScummVM using RGB video
			if (srcBpp > 1 && srcFmt != dstFmt) {
				// non-indexed surface, convert to destination format.
				// it's important that we check the formats instead of the Bpp;
				// 16-bit can have 565 and 555 formatted images
				_ditheredImg = _picture->_surface.convertTo(g_director->_wm->_pixelformat, nullptr, 0, g_director->_wm->getPalette(), g_director->_wm->getPaletteSize());

			} else if (srcBpp == 1) {
				_ditheredImg = getDitherImg();
			} else if (!isOpaque) {
				_ditheredImg = new Graphics::Surface();
				_ditheredImg->copyFrom(_picture->_surface);
			}

			if (!isOpaque && _ditheredImg && dstFmt.aBits())
				_ditheredImg->setAlpha(255);
		}

		Movie *movie = g_director->getCurrentMovie();
		Score *score = movie->getScore();

		if (_ditheredImg) {
			debugC(4, kDebugImages, "BitmapCastMember::createWidget(): Dithering cast %d from source palette %s to target palette %s", _castId, _clut.asString().c_str(), score->getCurrentPalette().asString().c_str());
		} else if (previouslyDithered) {
			debugC(4, kDebugImages, "BitmapCastMember::createWidget(): Removed dithered image for cast %d, score palette %s matches cast member", _castId, score->getCurrentPalette().asString().c_str());

		}
	}

	Graphics::MacWidget *widget = new Graphics::MacWidget(g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, false);

	Graphics::Surface *srcSurface = _ditheredImg ? _ditheredImg : &_picture->_surface;
	Common::Rect place, maskedPart, mask;

	if ((srcSurface->w <= 0) || (srcSurface->h <= 0)) {
		// We're copying from a zero-sized surface; fill widget with white so transparent ink works
		Common::Rect dims = widget->getDimensions();
		widget->getSurface()->fillRect(Common::Rect(dims.width(), dims.height()), g_director->_wm->_colorWhite);
	} else if (channel && channel->_sprite->isDistorted()) {
		// The mask of the channel leaves out what is beside the quad
		double quad[8];
		channel->_sprite->getQuad(quad);

		Graphics::Surface picture;
		picture.create(_initialRect.width(), _initialRect.height(), dstFmt);
		copyStretchBitmap(srcSurface, _picture->_surface, &picture, _initialRect, _initialRect, pal);
		drawSurfaceQuad(&picture, *widget->getSurface()->surfacePtr(), quad, Common::Point(bbox.left, bbox.top), g_director->getCurrentMovie()->_useFastQuads);

		picture.free();
	} else if (g_director->getVersion() >= 700 && dstBpp > 1 && _bitsPerPixel >= 8 && channel && channel->_sprite->_ink == kInkTypeCopy &&
			(bbox.width() < srcSurface->w || bbox.height() < srcSurface->h)) {
		// The other inks take single pixels
		copyAveraged(srcSurface, widget->getSurface()->surfacePtr(), bbox);
	} else if (channel && channel->_sprite->_cast == this && channel->_sprite->placeMask(place, maskedPart, mask)) {
		// The picture only fills a part of the sprite
		widget->getSurface()->clear(g_director->_wm->_colorWhite);

		if (!maskedPart.isEmpty()) {
			Graphics::Surface scaled;
			copyStretchBitmap(srcSurface, _picture->_surface, &scaled, _initialRect, maskedPart, pal, _bitsPerPixel == 1);
			widget->getSurface()->copyRectToSurface(scaled, maskedPart.left, maskedPart.top, Common::Rect(maskedPart.width(), maskedPart.height()));
			scaled.free();
		}
	} else {
		// scale for drawing a different size sprite
		copyStretchBitmap(
			srcSurface,
			_picture->_surface,
			widget->getSurface()->surfacePtr(),
			_initialRect,
			bbox,
			pal,
			_bitsPerPixel == 1
		);
	}

	return widget;
}

Graphics::Surface *BitmapCastMember::getDitherImg() {
	if (!_picture->_surface.getPixels())
        return nullptr;
	Graphics::Surface *dither = nullptr;

	// Convert indexed image to indexed palette
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	int targetBpp = g_director->_wm->_pixelformat.bytesPerPixel;

	// Get the current score palette. Note that this is the ID of the palette in the list, not the cast member!
	CastMemberID currentPaletteId = score->getCurrentPalette();
	if (currentPaletteId.isNull())
		currentPaletteId = movie->_defaultPalette;
	PaletteV4 *currentPalette = g_director->getPalette(currentPaletteId);
	if (!currentPalette) {
		currentPaletteId = CastMemberID(kClutSystemMac, -1);
		currentPalette = g_director->getPalette(currentPaletteId);
	}
	CastMemberID castPaletteId = _clut;
	// It is possible for Director to have saved an invalid ID in _clut;
	// if this is the case, do no dithering.
	if (castPaletteId.isNull())
		castPaletteId = currentPaletteId;

	// Check if the palette is in the middle of a color fade event
	bool isColorCycling = score->isPaletteColorCycling();

	const byte *dstPalette = targetBpp == 1 ? currentPalette->palette : nullptr;
	int dstPaletteCount = targetBpp == 1 ? currentPalette->length : 0;

	const auto convert = [&](const byte *palette, int count) {
		if (targetBpp > 1)
			return _picture->_surface.convertTo(g_director->_wm->_pixelformat, palette, count);

		// Linked pictures are converted when they are loaded
		const bool isDithered = (_updateFlags & kFlagDither) && !_external && g_director->getVersion() >= 700;
		return g_director->mapToPalette(_picture->_surface, palette, count, dstPalette, dstPaletteCount, isDithered);
	};

	// First, check if the palettes are different
	switch (_bitsPerPixel) {
	// 1bpp - this is preconverted to 0x00 and 0xff, change nothing.
	case 1:
		break;

	// Convert to nearest using the fixed colors of these depths, there are no custom palettes for them
	case 2:
	case 4:
		{
			const PaletteV4 srcPal = g_director->getSmallPalette(_bitsPerPixel, castPaletteId);
			dither = convert(srcPal.palette, srcPal.length);
		}
		break;
	// 8bpp - if using a different palette, and we're not doing a color cycling operation, convert using nearest colour matching
	case 8:
		// "break" means falling back to the default of rendering the image with
		// the current 8-bit palette. The below is only about -redithering colours-;
		// i.e. redrawing the picture to use the current palette.
		// Only redither 8-bit images in 8-bit mode if we have the remap palette flag set, or it is external
		if (targetBpp == 1 && !movie->_remapPalettesWhenNeeded && !_external)
			break;
		if (targetBpp != 1 && score->_puppetPalette && !_external) {
			// we're in true colour mode, rendering a paletted image, and the puppet palette has been set
			// use the score palette
			const byte *palPtr = currentPalette->palette;
			int palCount = currentPalette->length;
			dither = convert(palPtr, palCount);
			break;
		}
		if (_external || (targetBpp != 1) || (castPaletteId != currentPaletteId && !isColorCycling)) {
			const auto pals = g_director->getLoadedPalettes();
			CastMemberID palIndex = pals.contains(castPaletteId) ? castPaletteId : CastMemberID(kClutSystemMac, -1);
			const PaletteV4 &srcPal = pals.getVal(palIndex);

			// If it is an external image, use the included palette.
			// For BMP images especially, they'll often have the right colors
			// but in the wrong palette order.
			const byte *palPtr = _external ? _picture->_palette : srcPal.palette;
			int palCount = _external ? _picture->getPaletteCount() : srcPal.length;
			dither = convert(palPtr, palCount);
		}
		break;
	default:
		if (targetBpp == 1)
			dither = convert(nullptr, 0);
		break;
	}

	if (dither) {
		// Save the palette ID so we can check if a redraw is required
		_ditheredTargetClut = currentPaletteId;

		if (!_external && targetBpp == 1 && _picture->_surface.format.bytesPerPixel == 1 && g_director->getVersion() < 700) {
			// Finally, before Director 7 the first and last colours in the palette are special. No matter what the palette remap
			// does, we need to scrub those to be the same.
			const Graphics::Surface *src = &_picture->_surface;
			for (int y = 0; y < src->h; y++) {
				for (int x = 0; x < src->w; x++) {
					const int test = *(const byte *)src->getBasePtr(x, y);
					if (test == 0 || test == (1 << _bitsPerPixel) - 1) {
						*(byte *)dither->getBasePtr(x, y) = test == 0 ? 0x00 : 0xff;
					}
				}
			}
		}
	}
	return dither;

}

bool BitmapCastMember::isModified() {
	if (CastMember::isModified()) {
		// Let's us use "setChanged" when changing the picture through Lingo
		return true;
	}
	// Check for palette changes.
	// If a bitmap has a custom palette assigned to it, createWidget()
	// will dither the image so that it fits within the current palette.
	// When the score palette changes, we need to flag that the widget needs
	// to be recreated.
	if (!_clut.isNull()) {
		Movie *movie = g_director->getCurrentMovie();
		Score *score = movie->getScore();
		CastMemberID currentPaletteId = score->getCurrentPalette();
		if (currentPaletteId.isNull())
			currentPaletteId = movie->_defaultPalette;
		PaletteV4 *currentPalette = g_director->getPalette(currentPaletteId);
		if (!currentPalette) {
			currentPaletteId = CastMemberID(kClutSystemMac, -1);
			currentPalette = g_director->getPalette(currentPaletteId);
		}
		CastMemberID castPaletteId = _clut;
		if (castPaletteId.isNull())
			castPaletteId = movie->_defaultPalette;

		return !_ditheredTargetClut.isNull() && _ditheredTargetClut != currentPaletteId;
	}
	return false;
}

bool BitmapCastMember::usesAlpha() const {
	return _bitsPerPixel == 32 && (_updateFlags & kFlagFollowAlpha) && g_director->getVersion() >= 700 && _picture && _picture->_surface.format.aBits();
}

const Graphics::Surface *BitmapCastMember::getAlphaMask(const Common::Rect &bbox, bool isAveraged) {
	const int w = bbox.width(), h = bbox.height();
	if (_alphaMask && _alphaMask->w == w && _alphaMask->h == h && _isAlphaAveraged == isAveraged)
		return _alphaMask.get();

	const Graphics::Surface &surface = _picture->_surface;
	_alphaMask = Common::SharedPtr<Graphics::Surface>(new Graphics::Surface(), Graphics::SurfaceDeleter());
	_alphaMask->create(w, h, Graphics::PixelFormat::createFormatCLUT8());
	_isAlphaAveraged = isAveraged;

	for (int y = 0; y < h; y++) {
		const int top = y * surface.h / h, bottom = isAveraged ? MAX(top + 1, (y + 1) * surface.h / h) : top + 1;
		for (int x = 0; x < w; x++) {
			const int left = x * surface.w / w, right = isAveraged ? MAX(left + 1, (x + 1) * surface.w / w) : left + 1;
			uint sum = 0;
			for (int srcY = top; srcY < bottom; srcY++) {
				for (int srcX = left; srcX < right; srcX++) {
					byte a, r, g, b;
					surface.format.colorToARGB(surface.getPixel(srcX, srcY), a, r, g, b);
					sum += a;
				}
			}

			_alphaMask->setPixel(x, y, sum / ((right - left) * (bottom - top)));
		}
	}

	return _alphaMask.get();
}

void BitmapCastMember::createMatte(const Common::Rect &bbox) {
	// Like background trans, but all white pixels NOT ENCLOSED by coloured pixels
	// are transparent
	if (usesAlpha()) {
		// Only the mouse needs it
		if (_matte) {
			_matte->free();
			delete _matte;
		}

		_matte = new Graphics::Surface();
		_matte->copyFrom(*getAlphaMask(bbox, false));
		for (int y = 0; y < _matte->h; y++) {
			for (int x = 0; x < _matte->w; x++)
				_matte->setPixel(x, y, _matte->getPixel(x, y) >= _alphaThreshold ? 0xff : 0x00);
		}

		return;
	}

	Graphics::Surface tmp;
	tmp.create(bbox.width(), bbox.height(), g_director->_pixelformat);

	copyStretchBitmap(&_picture->_surface, _picture->_surface, &tmp, _initialRect, bbox, nullptr, _bitsPerPixel == 1);

	if (tmp.format.aBits())
		tmp.setAlpha(255);

	_noMatte = true;

	// Searching white color in the corners
	uint32 whiteColor = 0;
	bool colorFound = false;
	const byte *palette = g_director->getPalette();

	if (tmp.format.isCLUT8()) {
		for (int y = 0; y < tmp.h; y++) {
			for (int x = 0; x < tmp.w; x++) {
				byte color = *(byte *)tmp.getBasePtr(x, y);

				if (palette[color * 3 + 0] == 0xff &&
						palette[color * 3 + 1] == 0xff &&
						palette[color * 3 + 2] == 0xff) {
					whiteColor = color;
					colorFound = true;
					break;
				}

				// Only skip interior pixels when the row has more than two columns.
				if (tmp.w > 2 && y > 0 && y < tmp.h - 1 && x == 0)
					x = tmp.w - 2;
			}
		}
	} else {
		whiteColor = tmp.format.RGBToColor(0xff, 0xff, 0xff);
		colorFound = true;
	}

	if (!colorFound) {
		debugC(1, kDebugImages, "BitmapCastMember::createMatte(): No white color for matte image cast %d, name %s", _castId, _name.c_str());
	} else {
		debugC(1, kDebugImages, "BitmapCastMember::createMatte(): Will create matte for cast %d, name %s, whiteColor: 0x%08x", _castId, _name.c_str(), whiteColor);
		if (_matte) {
			_matte->free();
			delete _matte;
			_matte = nullptr;
		}

		Graphics::FloodFill matteFill(&tmp, whiteColor, 0, true);

		for (int yy = 0; yy < tmp.h; yy++) {
			matteFill.addSeed(0, yy);
			matteFill.addSeed(tmp.w - 1, yy);
		}

		for (int xx = 0; xx < tmp.w; xx++) {
			matteFill.addSeed(xx, 0);
			matteFill.addSeed(xx, tmp.h - 1);
		}

		matteFill.fillMask();
		Graphics::Surface *matteSurf = matteFill.getMask();
		// convert the mask to the same surface format used for 1bpp bitmaps.
		// this uses the director palette scheme, so white is 0x00 and black is 0xff.
		_matte = new Graphics::Surface();
		_matte->create(matteSurf->w, matteSurf->h, Graphics::PixelFormat::createFormatCLUT8());
		for (int y = 0; y < matteSurf->h; y++) {
			for (int x = 0; x < matteSurf->w; x++) {
				_matte->setPixel(x, y, matteSurf->getPixel(x, y) ? 0x00 : 0xff);
			}
		}
		_noMatte = false;
	}

	tmp.free();
}

Graphics::Surface *BitmapCastMember::getMatte(const Common::Rect &bbox) {
	// Lazy loading of mattes
	if (!_matte && !_noMatte) {
		createMatte(bbox);

		if (ConfMan.getBool("dump_scripts") && _matte) {
			Common::String prepend = _cast->getMacName();
			Common::String filename = Common::String::format("./dumps/%s-%s-%d-matte.png", encodePathForDump(prepend).c_str(), tag2str(_tag), _castId);
			Common::DumpFile bitmapFile;

			bitmapFile.open(Common::Path(filename), true);
			Image::writePNG(bitmapFile, *_matte, Video::quickTimeDefaultPalette256);

			bitmapFile.close();
		}
	}

	// check for the scale matte
	if (_matte && (_matte->w != bbox.width() || _matte->h != bbox.height())) {
		createMatte(bbox);
	}

	return _matte;
}

Common::String BitmapCastMember::formatInfo() {
	if (_version < kFileVer600) {
		return Common::String::format(
			"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, foreColor: %d, backColor: %d, regX: %d, regY: %d, pitch: %d, bitsPerPixel: %d, palette: %s",
			_initialRect.width(), _initialRect.height(),
			_initialRect.left, _initialRect.top,
			_boundingRect.width(), _boundingRect.height(),
			_boundingRect.left, _boundingRect.top,
			getForeColor(), getBackColor(),
			_regX, _regY, _pitch, _bitsPerPixel, _clut.asString().c_str()
		);
	} else {
		return Common::String::format(
			"initialRect: %dx%d@%d,%d, scrollPoint: %d,%d, alphaThreshold: %d, foreColor: %d, backColor: %d, regX: %d, regY: %d, pitch: %d, bitsPerPixel: %d, palette: %s, editVersion: %d, updateFlags: 0x%02x",
			_initialRect.width(), _initialRect.height(),
			_initialRect.left, _initialRect.top,
			_scrollPoint.x, _scrollPoint.y,
			_alphaThreshold,
			getForeColor(), getBackColor(),
			_regX, _regY, _pitch, _bitsPerPixel, _clut.asString().c_str(),
			_editVersion, _updateFlags
		);
	}
}

// Movies for the web can have JPEG pictures, with the alpha channel in a resource of its own
bool BitmapCastMember::loadJPEG() {
	Common::ScopedPtr<Common::SeekableReadStream> jpeg, alpha;
	for (auto &it : _children) {
		if (it.tag == MKTAG('e', 'd', 'i', 'M'))
			jpeg.reset(_cast->getResource(it.tag, it.index));
		else if (it.tag == MKTAG('A', 'L', 'F', 'A'))
			alpha.reset(_cast->getResource(it.tag, it.index));
	}

	if (!jpeg || jpeg->size() < 2)
		return false;

	const bool isJPEG = jpeg->readUint16BE() == 0xffd8;
	jpeg->seek(0);
	if (!isJPEG) {
		warning("STUB: BitmapCastMember::loadJPEG(): Unknown format of the picture of cast member %d", _castId);
		return false;
	}

	Image::JPEGDecoder decoder;
	if (!decoder.loadStream(*jpeg)) {
		warning("BitmapCastMember::loadJPEG(): Unable to load the picture of cast member %d", _castId);
		return false;
	}

	const bool wasChanged = _isChanged, wasPictureChanged = _isPictureChanged;
	setPicture(decoder, true);
	_isChanged = wasChanged;
	_isPictureChanged = wasPictureChanged;
	trimToMember();

	Graphics::Surface &surface = _picture->_surface;
	surface.convertToInPlace(Graphics::PixelFormat::createFormatRGBA32());

	if (alpha && alpha->size()) {
		// The lines have an even length
		const int pitch = (surface.w + 1) & ~1;
		Common::Array<byte> levels(pitch * surface.h, 255);
		Common::PackBitsReadStream(*alpha).read(levels.data(), levels.size());

		for (int y = 0; y < surface.h; y++) {
			for (int x = 0; x < surface.w; x++) {
				byte r, g, b;
				surface.format.colorToRGB(surface.getPixel(x, y), r, g, b);
				surface.setPixel(x, y, surface.format.ARGBToColor(levels[y * pitch + x], r, g, b));
			}
		}
	}

	_loaded = true;

	return true;
}

void BitmapCastMember::load() {
	if (_loaded && !_needsReload)
		return;

	if (_ditheredImg) {
		_ditheredImg->free();
		delete _ditheredImg;
		_ditheredImg = nullptr;
	}

	const bool isNewFile = _needsReload;
	_needsReload = false;

	uint32 tag = _tag;
	uint32 imgId = _castId;
	uint32 realId = 0;

	Image::ImageDecoder *img = nullptr;
	Common::SeekableReadStream *pic = nullptr;

	if (_cast->_version >= kFileVer400) {
		for (auto &it : _children) {
			if (it.tag == MKTAG('B', 'I', 'T', 'D')) {
				imgId = it.index;
				tag = it.tag;

				pic = _cast->getResource(tag, imgId);
				break;
			}
		}

		if (!pic && loadJPEG())
			return;

		Common::String imageFilename = _cast->getLinkedPath(_castId);

		if ((pic == nullptr || pic->size() == 0)
				&& !imageFilename.empty()) {
			// image file is linked, load from the filesystem
			Common::Path location = findPath(imageFilename);
			Common::SeekableReadStream *file = Common::MacResManager::openFileOrDataFork(location);
			if (file) {
				debugC(2, kDebugLoading, "****** Loading file '%s', cast id: %d", imageFilename.c_str(), imgId);
				// Detect the filetype. Director will ignore file extensions, as do we.
				Image::ImageDecoder *decoder = nullptr;
				uint32 fileType = file->readUint32BE();
				file->seek(0);

				if ((fileType >> 16) == MKTAG16('B', 'M')) {
					// Windows Bitmap file
					decoder = new Image::BitmapDecoder();
				} else if ((fileType == 0xffd8ffe0) || (fileType == 0xffd8ffe1) || (fileType == 0xffd8ffe2)) {
					// JPEG file
					decoder = new Image::JPEGDecoder();
				} else if ((decoder = createWebDecoder(fileType, location)) == nullptr) {
					// Well... Director allowed someone to add it, so it must be a PICT. No further questions!
					Image::PICTDecoder *pict = new Image::PICTDecoder();
					setupPictDecoder(*pict);
					decoder = pict;
				}

				bool res = decoder->loadStream(*file);
				delete file;

				if (res) {
					const bool wasChanged = _isChanged, wasPictureChanged = _isPictureChanged;
					setPicture(*decoder, decoder->hasPalette());
					_isChanged = wasChanged;
					_isPictureChanged = wasPictureChanged;
					_external = true;

					const Graphics::Surface *surf = decoder->getSurface();
					if (isNewFile) {
						const int regX = _regX, regY = _regY;
						if (!keepsBorder(*surf, fileType) && (g_director->getVersion() < 700 || !(_updateFlags & kFlagNoAutoCrop)))
							trimPicture();
						fitToPicture();

						// The registration point stays, projectors since Director 7 can center it
						if (g_director->getVersion() < 700 || !(_updateFlags & kFlagCenterRegPoint)) {
							_regX = regX;
							_regY = regY;
						}
					} else {
						trimToMember();
					}

					if (decoder->hasPalette()) {
						// For BMPs this sometimes gets set to 16 in the cast record,
						// we should go with what the target image has.
						_bitsPerPixel = 8;
					}

					debugC(5, kDebugImages, "BitmapCastMember::load(): Bitmap: id: %d, w: %d, h: %d, flags1: %x, flags2: %x bytes: %x, bpp: %d clut: %s", imgId, surf->w, surf->h, _flags1, _flags2, _bytes, _bitsPerPixel, _clut.asString().c_str());

					if (ConfMan.getBool("dump_scripts")) {

						Common::String prepend = _cast->getMacName();
						Common::String filename = Common::String::format("./dumps/%s-%s-%d.png", encodePathForDump(prepend).c_str(), tag2str(tag), imgId);
						Common::DumpFile bitmapFile;

						bitmapFile.open(Common::Path(filename), true);
						Image::writePNG(bitmapFile, *decoder->getSurface(), decoder->getPalette().data());

						bitmapFile.close();
					}

					delete pic;
					delete decoder;
					_loaded = true;
					return;
				} else {
					delete decoder;
					warning("BUILDBOT: BitmapCastMember::load(): wrong format for external picture '%s'", location.toString(Common::Path::kNativeSeparator).c_str());
				}
			} else {
				warning("BitmapCastMember::load(): cannot open external picture '%s'", location.toString(Common::Path::kNativeSeparator).c_str());
			}
		} else if (_initialRect.width() == 0 && _initialRect.height() == 0) {
			// If an image is 0x0, it doesn't matter if we have any data. Some files keep the old ones.
			_picture->_surface.create(0, 0, g_director->_wm->_pixelformat);
			delete pic;
			_loaded = true;
			return;
		}
	} else {
		realId = imgId + _cast->_castIDoffset;
		pic = _cast->getResource(tag, realId);
	}

	if (pic == nullptr && _sourceType == kCastOLE) {
		// Only the object itself is in the file, its presentation is a metafile
		warning("STUB: BitmapCastMember::load(): The object of the OLE cast member %d is not drawn", _castId);
		_loaded = true;
		return;
	}

	if (pic == nullptr) {
		warning("BitmapCastMember::load(): Bitmap image %d not found", imgId);
		return;
	}

	int w = _initialRect.width();
	int h = _initialRect.height();

	switch (tag) {
	case MKTAG('D', 'I', 'B', ' '):
		debugC(2, kDebugLoading, "****** Loading 'DIB ' id: %d (%d), %d bytes", imgId, realId, (int)pic->size());
		img = new DIBDecoder();
		break;

	case MKTAG('B', 'I', 'T', 'D'):
		debugC(2, kDebugLoading, "****** Loading 'BITD' id: %d (%d), %d bytes", imgId, realId, (int)pic->size());

		if (w > 0 && h > 0) {
			img = new BITDDecoder(w, h, _bitsPerPixel, _pitch, g_director->getPalette(), _cast->_version);
		} else if (pic->size() == 0) {
			// zero-length bitmap
		} else {
			warning("BitmapCastMember::load(): Bitmap image %d has invalid size", imgId);
		}

		break;

	default:
		warning("BitmapCastMember::load(): Unknown Bitmap CastMember Tag: [%d] %s", tag, tag2str(tag));
		break;
	}

	if (debugChannelSet(7, kDebugLoading)) {
		debug("BitmapCastMember::load(): Bitmap data:");
		pic->hexdump(MIN((int)pic->size(), 512));
	}

	if (!img || !img->loadStream(*pic)) {
		warning("BitmapCastMember::load(): Unable to load id: %d", imgId);
		delete pic;
		delete img;
		return;
	}

	// setPicture() marks us dirty so the renderer refreshes, but loading
	// itself is not a runtime change: restore the change-tracking state
	const bool wasChanged = _isChanged, wasPictureChanged = _isPictureChanged;
	setPicture(*img, true);
	_isChanged = wasChanged;
	_isPictureChanged = wasPictureChanged;

	if (ConfMan.getBool("dump_scripts")) {

		Common::String prepend = _cast->getMacName();
		Common::String filename = Common::String::format("./dumps/%s-%s-%d.png", encodePathForDump(prepend).c_str(), tag2str(tag), imgId);
		Common::DumpFile bitmapFile;

		bitmapFile.open(Common::Path(filename), true);
		Image::writePNG(bitmapFile, *img->getSurface(), img->getPalette());

		bitmapFile.close();
	}

	delete img;
	delete pic;

	debugC(5, kDebugImages, "BitmapCastMember::load(): Bitmap: id: %d, w: %d, h: %d, flags1: %x, flags2: %x updateFlags: %x bytes: %x, bpp: %d clut: %s", imgId, w, h, _flags1, _flags2, _updateFlags, _bytes, _bitsPerPixel, _clut.asString().c_str());

	_loaded = true;
}

void BitmapCastMember::unload() {
	if (!_loaded)
		return;

	delete _picture;
	_picture = new Picture();

	if (_ditheredImg) {
		_ditheredImg->free();
		delete _ditheredImg;
		_ditheredImg = nullptr;
	}

	_loaded = false;
}

PictureReference *BitmapCastMember::getPicture() {
	load();
	auto picture = new PictureReference;

	// Not sure if we can make the assumption that the owning
	// BitmapCastMember will live as long as any reference,
	// so we'll make a copy of the Picture.
	picture->_picture = new Picture(*_picture);
	if (g_director->getVersion() < 700)
		picture->_picture->_origin = Common::Point(_initialRect.left, _initialRect.top);

	if (!_external && _picture->_surface.format.bytesPerPixel == 1) {
		const byte *colors;
		uint count;
		getPaletteColors(colors, count);
		picture->_picture->copyPalette(colors, count);
	}

	return picture;
}

Common::Rect BitmapCastMember::getNonWhiteRect(const Graphics::Surface &surface) {
	int left = surface.w, top = surface.h, right = 0, bottom = 0;
	for (int y = 0; y < surface.h; y++) {
		for (int x = 0; x < surface.w; x++) {
			const uint32 color = surface.getPixel(x, y);
			bool isWhite = color == 0;
			if (surface.format.bytesPerPixel > 1) {
				byte r, g, b;
				surface.format.colorToRGB(color, r, g, b);
				isWhite = r == 0xff && g == 0xff && b == 0xff;
			}

			if (!isWhite) {
				left = MIN(left, x);
				top = MIN(top, y);
				right = MAX(right, x + 1);
				bottom = y + 1;
			}
		}
	}

	return right ? Common::Rect(left, top, right, bottom) : Common::Rect();
}

// The dithering of imported pictures. A part of the error goes to the next pixel and a smaller part
// to the one below, which alternates in a grid of 4 x 4 pixels.
static void ditherToPalette(const Graphics::Surface &source, const byte *sourcePalette, Graphics::Surface &target, const byte *palette, Graphics::PaletteLookup &lookup) {
	static const int kGrid[16] = { 6, 0, -6, 0, 0, 0, 0, 0, -6, 0, 6, 0, 0, 0, 0, 0 };
	Common::Array<int> above(source.w * 3, 0);
	for (int y = 0; y < source.h; y++) {
		int left[3] = { 0, 0, 0 };

		for (int x = 0; x < source.w; x++) {
			byte color[3];
			const uint32 pixel = source.getPixel(x, y);
			if (source.format.bytesPerPixel == 1)
				memcpy(color, sourcePalette + pixel * 3, 3);
			else
				source.format.colorToRGB(pixel, color[0], color[1], color[2]);

			const int factor = kGrid[(g_director->_ditheredRows & 3) * 4 + (x & 3)];
			for (int i = 0; i < 3; i++) {
				const int error = (above[x * 3 + i] * 86 + left[i] * 170) >> 8;
				color[i] = CLIP(color[i] + error + error * factor / 10, 0, 255);
			}

			const byte index = lookup.findBestColor(color[0], color[1], color[2], Graphics::kColorDistanceEuclidean);
			target.setPixel(x, y, index);

			for (int i = 0; i < 3; i++) {
				const int error = color[i] - palette[index * 3 + i];
				left[i] = error - left[i] + left[i] / 2;
				if (ABS(error) < ABS(left[i]))
					left[i] = error;
				if (ABS(left[i]) < 2)
					left[i] = 0;

				above[x * 3 + i] = left[i];
			}
		}

		g_director->_ditheredRows++;
	}
}

// Assigned and imported pictures get the depth and the palette of the stage
void BitmapCastMember::convertToStage(bool isDithered) {
	Movie *movie = g_director->getCurrentMovie();
	const bool isIndexed = g_director->_pixelformat.bytesPerPixel == 1;
	_bitsPerPixel = isIndexed ? 8 : 32;
	_clut = isIndexed ? movie->getScore()->getCurrentPalette() : movie->_defaultPalette;
	if (_clut.isNull())
		_clut = movie->_defaultPalette;
	_external = false;
	_loaded = true;	// Nothing to read it from again

	Graphics::Surface &surface = _picture->_surface;
	if (!surface.getPixels())
		return;

	const byte *palette = g_director->getPalette();
	const int count = g_director->getPaletteColorCount();
	const bool hasPalette = _picture->getPaletteCount() > 0;
	const int sourceCount = MIN<int>(hasPalette ? _picture->getPaletteCount() : count, 256);
	byte sourcePalette[256 * 3] = {};	// Pictures can have pixels without a color
	memcpy(sourcePalette, hasPalette ? _picture->_palette : palette, sourceCount * 3);

	Graphics::Surface *converted;
	if (!isIndexed) {
		converted = surface.convertTo(Graphics::PixelFormat::createFormatRGBA32(), sourcePalette, sourceCount);
	} else {
		if (surface.format.bytesPerPixel == 1 && sourceCount <= count && !memcmp(sourcePalette, palette, sourceCount * 3))
			return;

		converted = new Graphics::Surface();
		converted->create(surface.w, surface.h, Graphics::PixelFormat::createFormatCLUT8());
		Graphics::PaletteLookup lookup(palette, count);
		if (isDithered) {
			ditherToPalette(surface, sourcePalette, *converted, palette, lookup);
		} else {
			for (int y = 0; y < surface.h; y++) {
				for (int x = 0; x < surface.w; x++) {
					byte r, g, b;
					const uint32 pixel = surface.getPixel(x, y);
					if (surface.format.bytesPerPixel == 1)
						r = sourcePalette[pixel * 3], g = sourcePalette[pixel * 3 + 1], b = sourcePalette[pixel * 3 + 2];
					else
						surface.format.colorToRGB(pixel, r, g, b);

					converted->setPixel(x, y, lookup.findBestColor(r, g, b, Graphics::kColorDistanceEuclidean));
				}
			}
		}
	}

	surface.free();
	surface = *converted;	// Takes the pixels
	delete converted;
}

// Director cuts off the white border of assigned and imported pictures
// The size of the member may be without the white border of the file
void BitmapCastMember::trimToMember() {
	const Common::Rect trimmed = getNonWhiteRect(_picture->_surface);
	if (trimmed.width() == _initialRect.width() && trimmed.height() == _initialRect.height())
		trimPicture(trimmed);
}

// Of pictures with a palette Director 7 cuts only GIFs and Targas, there the first color is the white
bool BitmapCastMember::keepsBorder(const Graphics::Surface &surface, uint32 fileType) {
	return g_director->getVersion() >= 700 && surface.format.isCLUT8() &&
		(fileType == MKTAG(0x89, 'P', 'N', 'G') || (fileType >> 16) == MKTAG16('B', 'M'));
}

void BitmapCastMember::trimPicture() {
	trimPicture(getNonWhiteRect(_picture->_surface));
}

void BitmapCastMember::trimPicture(const Common::Rect &rect) {
	if (rect != Common::Rect(_picture->_surface.w, _picture->_surface.h)) {
		Graphics::Surface trimmed;
		trimmed.copyFrom(_picture->_surface.getSubArea(rect));
		_picture->_surface.free();
		_picture->_surface = trimmed;
	}
}

Image::ImageDecoder *BitmapCastMember::createWebDecoder(uint32 fileType, const Common::Path &path) {
	// Xtras read these formats, the first ones came with Director 6
	if (g_director->getVersion() < 600)
		return nullptr;
	if ((fileType >> 16) == 0xffd8)
		return new Image::JPEGDecoder();
	if (fileType == MKTAG(0x89, 'P', 'N', 'G'))
		return new Image::PNGDecoder();
	if (fileType == MKTAG('G', 'I', 'F', '8'))
		return new AssetXtra::GifDecoder();

	// Nothing in the file itself tells that it is a Targa
	if (path.baseName().hasSuffixIgnoreCase(".tga"))
		return new Image::TGADecoder();

	return nullptr;
}

void BitmapCastMember::setPicture(PictureReference &picture) {
	delete _picture;
	_picture = new Picture(*picture._picture);
	_alphaMask.reset();
	convertToStage();

	if (_sourceType != kCastPicture) {
		_picture->_pict.reset();
		trimPicture();
	}

	// Force redither
	if (_ditheredImg) {
		_ditheredImg->free();
		delete _ditheredImg;
		_ditheredImg = nullptr;
	}

	_isPictureChanged = true;

	// Make sure we get redrawn
	setModified(true);
}

void BitmapCastMember::setPicture(Image::ImageDecoder &image, bool adjustSize) {
	delete _picture;
	_picture = new Picture(image);
	_alphaMask.reset();
	if (adjustSize) {
		auto surf = image.getSurface();
		_size = surf->pitch * surf->h + _picture->getPaletteSize();
	}

	_isPictureChanged = true;

	// Make sure we get redrawn
	setModified(true);
}

Common::Point BitmapCastMember::getRegistrationOffset() {
	return Common::Point(_regX - _initialRect.left, _regY - _initialRect.top);
}

Common::Point BitmapCastMember::getRegistrationOffset(int16 width, int16 height) {
	return scaleRegistrationOffset(width, height);
}


CollisionTest BitmapCastMember::isWithin(const Common::Rect &bbox, const Common::Point &pos, InkType ink) {
	if (!bbox.contains(pos))
		return kCollisionNo;

	if (ink == kInkTypeMatte) {
		Graphics::Surface *matte = getMatte(bbox);
		return (matte ? *(byte *)(matte->getBasePtr(pos.x - bbox.left, pos.y - bbox.top)) : true) ? kCollisionYes : kCollisionNo;
	}
	return kCollisionYes;
}

void BitmapCastMember::fitToPicture() {
	// Recenter the registration point on the new image, rounded down.
	_initialRect = Common::Rect(_picture->_surface.w, _picture->_surface.h);
	_regX = _picture->_surface.w / 2;
	_regY = _picture->_surface.h / 2;

	// The castId is unchanged, so resize the sprites showing this cast.
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie ? movie->getScore() : nullptr;
	if (score) {
		for (uint i = 0; i < score->_channels.size(); i++) {
			Channel *ch = score->_channels[i];
			if (ch && ch->_sprite && ch->_sprite->_cast == this && !ch->_sprite->_stretch) {
				ch->_sprite->_width = _initialRect.width();
				ch->_sprite->_height = _initialRect.height();
				ch->setDirty();
			}
		}

		// The channels are refreshed from the frame
		for (auto &sprite : score->_currentFrame->_sprites) {
			if (sprite->_cast == this && !sprite->_stretch) {
				sprite->_width = _initialRect.width();
				sprite->_height = _initialRect.height();
			}
		}
	}
}

Graphics::Surface *BitmapCastMember::getImageSurface() {
	load();
	if (!_picture || !_picture->_surface.format.bytesPerPixel)
		return nullptr;

	Graphics::Surface &surface = _picture->_surface;
	if (surface.format.bytesPerPixel > 1 && surface.format != Graphics::PixelFormat::createFormatRGBA32())
		surface.convertToInPlace(Graphics::PixelFormat::createFormatRGBA32());
	return &surface;
}

void BitmapCastMember::setImage(const ImageObject &image) {
	// It can be the one of this member
	Picture *picture = new Picture();
	picture->_surface.copyFrom(image.getSurface());
	delete _picture;
	_picture = picture;

	_loaded = true;
	_external = false;
	_clut = image.getClut();
	_bitsPerPixel = image.getDepth();
	_pitch = _picture->_surface.pitch;
	setProp("useAlpha", Datum((int)image.getUseAlpha()));
	fitToPicture();
	setImageModified();
}

void BitmapCastMember::setAlphaModified() {
	const bool wasPictureChanged = _isPictureChanged;
	setImageModified();
	_isPictureChanged = wasPictureChanged;
}

void BitmapCastMember::setImageModified() {
	// These were made from the old pixels
	if (_ditheredImg) {
		_ditheredImg->free();
		delete _ditheredImg;
		_ditheredImg = nullptr;
	}

	if (_matte) {
		_matte->free();
		delete _matte;
		_matte = nullptr;
	}

	_noMatte = false;
	_alphaMask.reset();
	_isPictureChanged = true;

	// The first sprite which is drawn resets the modified flag
	setModified(true);
	if (Movie *movie = g_director->getCurrentMovie())
		movie->getScore()->invalidateRectsForMember(this);
}

void BitmapCastMember::getPaletteColors(const byte *&colors, uint &count) {
	const PaletteV4 *palette = _clut.isNull() ? nullptr : g_director->getPalette(_clut);
	PaletteV4 smallPalette;
	if (_bitsPerPixel == 2 || _bitsPerPixel == 4) {
		// The same ones as for drawing
		smallPalette = g_director->getSmallPalette(_bitsPerPixel, _clut);
		palette = &smallPalette;
	}

	colors = palette ? palette->palette : g_director->_wm->getPalette();
	count = palette ? palette->length : g_director->_wm->getPaletteSize();
}

Graphics::Surface *BitmapCastMember::getRGBImage() {
	load();
	if (!_picture || !_picture->_surface.getPixels())
		return nullptr;

	const byte *colors;
	uint count;
	getPaletteColors(colors, count);
	return _picture->_surface.convertTo(Graphics::PixelFormat::createFormatRGBA32(), colors, count);
}

// Properties which are bits of _updateFlags, D7+
static const struct {
	const char *name;
	byte flag;
	bool isReversed;
} bitmapFlags[] = {
	{ "centerRegPoint",	BitmapCastMember::kFlagCenterRegPoint,	false },
	{ "dither",			BitmapCastMember::kFlagDither,			false },
	{ "trimWhiteSpace",	BitmapCastMember::kFlagNoAutoCrop,		true },
	{ "useAlpha",		BitmapCastMember::kFlagFollowAlpha,		false },
};

bool BitmapCastMember::hasProp(const Common::String &propName) {
	if (g_director->getVersion() >= 800 && (propName.equalsIgnoreCase("image") || propName.equalsIgnoreCase("imageCompression") || propName.equalsIgnoreCase("imageQuality")))
		return true;

	if (g_director->getVersion() >= 700) {
		if (propName.equalsIgnoreCase("alphaThreshold"))
			return true;
		for (auto &it : bitmapFlags)
			if (propName.equalsIgnoreCase(it.name))
				return true;
	}

	return CastMember::hasProp(propName);
}

Datum BitmapCastMember::getProp(const Common::String &propName) {
	if (g_director->getVersion() >= 800 && propName.equalsIgnoreCase("image"))
		return Datum(new ImageObject(CastMemberID(_castId, _cast->_castLibID)));

	if (g_director->getVersion() >= 800 && (propName.equalsIgnoreCase("imageCompression") || propName.equalsIgnoreCase("imageQuality"))) {
		const CastMemberInfo *info = getInfo();
		const uint32 value = info ? info->imageQuality : (uint32)CastMemberInfo::kDefaultImageQuality;
		if (propName.equalsIgnoreCase("imageQuality"))
			return Datum((int)(value >> 16 & 0xff));

		Datum d(Common::String(value >> 24 == kImageCompressionJpeg ? "jpeg" : value >> 24 == kImageCompressionStandard ? "standard" : "movieSetting"));
		d.type = SYMBOL;
		return d;
	}

	if (g_director->getVersion() >= 700) {
		if (propName.equalsIgnoreCase("alphaThreshold"))
			return Datum((int)_alphaThreshold);
		for (auto &it : bitmapFlags)
			if (propName.equalsIgnoreCase(it.name))
				return Datum((int)(((_updateFlags & it.flag) != 0) != it.isReversed));
	}

	return CastMember::getProp(propName);
}

// Only kept for saving
void BitmapCastMember::setImageQuality(bool isCompression, const Datum &value) {
	int number = value.type == INT || value.type == FLOAT ? value.asInt() : -1;
	bool isValid = number >= 0 && number <= 100;
	if (isCompression) {
		const Common::String name = value.type == SYMBOL ? *value.u.s : Common::String();
		number = name.equalsIgnoreCase("jpeg") ? kImageCompressionJpeg : name.equalsIgnoreCase("standard") ? kImageCompressionStandard : kImageCompressionMovie;
		isValid = number != kImageCompressionMovie || name.equalsIgnoreCase("movieSetting");
	}

	CastMemberInfo *info = getInfo();
	if (!isValid || !info) {
		g_lingo->lingoError("Value out of range");
		return;
	}

	info->imageQuality = isCompression ? (info->imageQuality & 0xffffff) | (uint32)number << 24 : (info->imageQuality & 0xff00ffff) | (uint32)number << 16;
	setEdited();
}

void BitmapCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (g_director->getVersion() >= 800 && propName.equalsIgnoreCase("image")) {
		if (const ImageObject *image = LingoValues::toImage(value))
			setImage(*image);
		else
			g_lingo->lingoError("Image expected");

		return;
	}

	if (g_director->getVersion() >= 800 && (propName.equalsIgnoreCase("imageCompression") || propName.equalsIgnoreCase("imageQuality"))) {
		setImageQuality(propName.equalsIgnoreCase("imageCompression"), value);
		return;
	}

	if (g_director->getVersion() >= 700) {
		if (propName.equalsIgnoreCase("alphaThreshold")) {
			_alphaThreshold = value.asInt();
			setAlphaModified();
			return;
		}

		for (auto &it : bitmapFlags) {
			if (propName.equalsIgnoreCase(it.name)) {
				if ((value.asInt() != 0) != it.isReversed)
					_updateFlags |= it.flag;
				else
					_updateFlags &= ~it.flag;
				if (it.flag == kFlagFollowAlpha)
					setAlphaModified();
				else
					setModified(true);

				if (it.flag == kFlagCenterRegPoint && (_updateFlags & kFlagCenterRegPoint)) {
					load();
					g_director->getCurrentMovie()->getScore()->invalidateRectsForMember(this);
					_regX = _initialRect.left + _initialRect.width() / 2;
					_regY = _initialRect.top + _initialRect.height() / 2;
				}

				return;
			}
		}
	}

	CastMember::setProp(propName, value, force);
}

bool BitmapCastMember::hasField(int field) {
	if (_sourceType == kCastPicture && (field == kTheDepth || field == kThePalette || field == kThePaletteRef))
		return false;

	switch (field) {
	case kTheDepth:
	case kTheRegPoint:
	case kThePalette:
	case kThePaletteRef:
	case kThePicture:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

// The file has the places in the paint window. Since D5 Lingo counts from the corner of the picture.
Common::Point BitmapCastMember::getLingoOrigin() const {
	return g_director->getVersion() >= 500 && _sourceType != kCastPicture ? Common::Point(_initialRect.left, _initialRect.top) : Common::Point();
}

Datum BitmapCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheDepth:
		d = _bitsPerPixel;
		break;
	case kTheRegPoint:
		d.type = POINT;
		d.u.farr = new FArray;
		d.u.farr->arr.push_back(_regX - getLingoOrigin().x);
		d.u.farr->arr.push_back(_regY - getLingoOrigin().y);
		break;

	case kTheRect: {
		Common::Rect rect = _initialRect;
		rect.translate(-getLingoOrigin().x, -getLingoOrigin().y);
		d = Datum(rect);
		break;
	}

	case kThePalette:
		// D5 and below return an integer for this field
		if (_clut.castLib > 0) {
			d = Datum(_clut.toMultiplex());
		} else {
			d = Datum(_clut.member);
		}
		break;
	case kThePaletteRef:
		d = getPaletteRef(_clut);
		break;

	case kTheCastType:
	case kTheType:
		// Pictures and OLE objects are shown like bitmaps
		d = Common::String(castType2str(_sourceType == kCastPicture || _sourceType == kCastOLE ? _sourceType : _type));
		d.type = SYMBOL;
		break;

	case kThePicture:
		if (g_director->getVersion() >= 850 && _picture && _picture->_surface.w == 0) {
			d = Datum(0);
			break;
		}

		d.type = PICTUREREF;
		d.u.picture = getPicture();
		break;
	default:
		d = CastMember::getField(field);
	}

	return d;
}

void BitmapCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheDepth:
		warning("BitmapCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->field2str(field), _castId);
		return;
	case kTheRegPoint:
		if (d.type == POINT || (d.type == ARRAY && d.u.farr->arr.size() >= 2)) {
			Score *score = g_director->getCurrentMovie()->getScore();
			score->invalidateRectsForMember(this);
			_regX = d.u.farr->arr[0].asInt() + getLingoOrigin().x;
			_regY = d.u.farr->arr[1].asInt() + getLingoOrigin().y;
			_updateFlags &= ~kFlagCenterRegPoint;
			_modified = true;
		} else {
			warning("BitmapCastMember::setField(): Wrong Datum type %d for kTheRegPoint", d.type);
		}
		return;
	case kThePalette:
		{
			CastMemberID newClut;
			if (d.isCastRef()) {
				newClut = *d.u.cast;
			} else {
				int id = d.asInt();
				if (id > 0) {
					// For palette IDs, D5 and above use multiples of 0x20000 to denote
					// the castLib in the integer representation
					newClut = CastMemberID().fromMultiplex(id);
				} else if (id < 0) {
					// Negative integer refers to one of the builtin palettes
					newClut = CastMemberID(id, -1);
				} else {
					// 0 indicates a fallback to the default palette settings
					newClut = CastMemberID(0, 0);
				}
			}
			if (newClut != _clut) {
				_clut = newClut;
				_modified = true;
			}
			return;
		}
	case kThePaletteRef:
		{
			CastMemberID newClut = _clut;
			if (d.isCastRef()) {
				newClut = *d.u.cast;
			} else if (d.type == SYMBOL) {
				getPaletteBySymbol(*d.u.s, newClut);
			}
			if (newClut != _clut) {
				_clut = newClut;
				_modified = true;
			}
		}
		return;
	case kThePicture:
		if (_sourceType == kCastOLE) {
			warning("STUB: BitmapCastMember::setField(): The picture of the OLE cast member %d cannot be set", _castId);
			return;
		}

		if (d.type == PICTUREREF && d.u.picture && !d.u.picture->_picture)
			return;	// An empty thumbnail changes nothing

		if (d.type == PICTUREREF && d.u.picture != nullptr) {
			setPicture(*d.u.picture);
			_pitch = _picture->_surface.pitch;
			fitToPicture();
			if (_sourceType == kCastPicture)
				_regX = _regY = 0;
		} else if (g_director->getVersion() >= 850) {
			g_lingo->lingoError("Picture expected");
		} else {
			warning("BitmapCastMember::setField(): Wrong Datum type %d for kThePicture (or nullptr)", d.type);
		}
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

bool BitmapCastMember::canWriteCastData() {
	// The pictures of the others are not bitmaps
	return _cast->_version >= kFileVer100 && (_sourceType == kCastTypeNull || _sourceType == kCastBitmap || !_isPictureChanged);
}

// Of the changed picture as it will be in the file
int BitmapCastMember::getSavedDepth() const {
	if (_picture->_surface.format.bytesPerPixel > 1)
		return _bitsPerPixel == 16 ? 16 : 32;
	return _bitsPerPixel >= 1 && _bitsPerPixel <= 8 ? _bitsPerPixel : 8;
}

int BitmapCastMember::getSavedPitch() const {
	return (_picture->_surface.w * getSavedDepth() + 15) / 16 * 2;
}

void BitmapCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	int depth = _bitsPerPixel, pitch = _pitch;
	Common::Rect rect = _initialRect;
	if (_isPictureChanged) {
		load();
		depth = getSavedDepth();
		pitch = getSavedPitch();
		rect.setWidth(_picture->_surface.w);
		rect.setHeight(_picture->_surface.h);
	}

	const bool isColor = depth != 1;
	writeStream->writeUint16BE(pitch | (isColor ? 0x8000 : 0));
	Movie::writeRect(writeStream, rect);

	if (_cast->_version < kFileVer600) {
		Movie::writeRect(writeStream, _boundingRect);
		writeStream->writeUint16BE(_regY);
		writeStream->writeUint16BE(_regX);
		if (!isColor)
			return;

		writeStream->writeByte(0);
	} else {
		if (_cast->_version >= kFileVer700) {
			writeStream->writeByte(_alphaThreshold);
			writeStream->writeByte(0);
		} else {
			writeStream->writeUint16BE(0);
		}

		writeStream->writeUint16BE(_editVersion);
		writeStream->writeSint16BE(_scrollPoint.y);
		writeStream->writeSint16BE(_scrollPoint.x);
		writeStream->writeUint16BE(_regY);
		writeStream->writeUint16BE(_regX);
		writeStream->writeByte(_updateFlags);

		if (!isColor)
			return;
	}

	writeStream->writeByte(depth);
	if (_cast->_version >= kFileVer500)
		writeStream->writeSint16BE(_clut.member > 0 ? _cast->castLibToReference(_clut.castLib) : -1);
	writeStream->writeSint16BE(_clut.member > 0 ? _clut.member : _clut.member + 1);	// Built-in ones
}

// Without compression, Director knows it by the size
// Windows movies before Director 4: a head, then the rows from the bottom with inverted colors
static SavedChunk makeDIB(const Graphics::Surface &surface, int depth) {
	const int pitch = depth == 1 ? (surface.w + 15) / 16 * 2 : (surface.w * depth + 31) / 32 * 4;
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	stream.writeUint32LE(40);
	stream.writeUint32LE(surface.w);
	stream.writeUint32LE(surface.h);
	stream.writeUint16LE(1);	// Planes
	stream.writeUint16LE(depth);
	stream.writeUint32LE(0);	// No compression
	stream.writeUint32LE(pitch * surface.h);
	stream.writeUint32LE(2580);	// Pixels per meter, always these in the files
	stream.writeUint32LE(1935);
	stream.writeUint32LE(0);
	stream.writeUint32LE(0);

	const uint32 mask = (1 << depth) - 1;
	for (int i = 0; i < surface.h; i++) {
		const int y = depth == 1 ? i : surface.h - 1 - i;	// Upside down unless black and white
		Common::Array<byte> row(pitch);
		for (int x = 0; x < surface.w; x++)
			row[x * depth / 8] |= (~surface.getPixel(x, y) & mask) << (8 - depth - x * depth % 8);
		stream.write(row.data(), pitch);
	}

	return SavedChunk(MKTAG('D', 'I', 'B', ' '), stream);
}

void BitmapCastMember::writeMedia(Common::Array<SavedChunk> &media) {
	if (!_isPictureChanged)
		return;
	load();

	const Graphics::Surface &surface = _picture->_surface;
	const int depth = getSavedDepth(), pitch = getSavedPitch();
	if (depth <= 8 && dynamic_cast<RIFFArchive *>(_cast->getArchive().get())) {
		media.push_back(makeDIB(surface, depth));
		return;
	}

	SavedChunk chunk;
	chunk.tag = MKTAG('B', 'I', 'T', 'D');
	chunk.data.resize(pitch * surface.h);

	for (int y = 0; y < surface.h; y++) {
		byte *row = &chunk.data[y * pitch];
		for (int x = 0; x < surface.w; x++) {
			const uint32 color = surface.getPixel(x, y);
			if (depth <= 8) {
				row[x * depth / 8] |= (color & ((1 << depth) - 1)) << (8 - depth - x * depth % 8);
				continue;
			}

			byte a, r, g, b;
			surface.format.colorToARGB(color, a, r, g, b);

			if (depth == 16) {
				WRITE_BE_UINT16(&row[x * 2], (r >> 3) << 10 | (g >> 3) << 5 | b >> 3);
			} else {
				WRITE_BE_UINT32(&row[x * 4], (uint32)a << 24 | r << 16 | g << 8 | b);
			}
		}
	}

	media.push_back(chunk);
}

} // End of namespace Director

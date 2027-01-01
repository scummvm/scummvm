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

#include "common/stream.h"
#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macwidget.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/images.h"
#include "director/movie.h"
#include "director/picture.h"
#include "director/rte.h"
#include "director/score.h"
#include "director/window.h"
#include "director/castmember/richtext.h"
#include "director/lingo/lingo-the.h"

namespace Director {

enum {
	kFramingScroll = 1,
	kScrollBarWidth = 16
};

RichTextCastMember::RichTextCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version)
		: CastMember(cast, castId, stream) {

	_pf32 = Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0);

	if (version >= kFileVer500) {
		if (debugChannelSet(5, kDebugLoading)) {
			debugC(5, kDebugLoading, "RichTextCastMember():");
			stream.hexdump(stream.size());
		}

		_initialRect = Movie::readRect(stream);
		_boundingRect = Movie::readRect(stream);
		_antialiasFlag = stream.readByte();
		_framing = stream.readByte();
		_scrollPos = stream.readSint16BE();
		_antialiasFontSize = stream.readUint16BE();
		_displayHeight = stream.readUint16BE();

		uint8 r = 0, g = 0, b = 0;
		stream.readByte(); // skip one byte
		r = stream.readByte();
		g = stream.readByte();
		b = stream.readByte();
		_foreColor = _pf32.RGBToColor(r, g, b);

		r = (stream.readUint16BE() >> 8);
		g = (stream.readUint16BE() >> 8);
		b = (stream.readUint16BE() >> 8);
		_bgColor = _pf32.RGBToColor(r, g, b);

		debugC(3, kDebugLoading, "  RichTextCastMember(): initialRect: [%s], boundingRect: [%s], antialiasFlag: 0x%02x, framing: 0x%02x, scrollPos: %d, antialiasFontSize: %d, displayHeight: %d",
			_initialRect.toString().c_str(),
			_boundingRect.toString().c_str(),
			_antialiasFlag,
			_framing,
			_scrollPos,
			_antialiasFontSize,
			_displayHeight);
		debugC(3, kDebugLoading, "  RichTextCastMember(): foreColor: 0x%08x, bgColor: 0x%08x", _foreColor, _bgColor);
	}

	_type = kCastRichText;
}

RichTextCastMember::RichTextCastMember(Cast *cast, uint16 castId)
		: CastMember(cast, castId) {
	_type = kCastRichText;
	_loaded = true;
	_initialRect = _boundingRect = Common::Rect(360, 20);
	_pf32 = Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0);
	_foreColor = _pf32.RGBToColor(0, 0, 0);

	_bgColor = _pf32.RGBToColor(255, 255, 255);
	_antialiasFlag = 0;
	_framing = 0;
	_scrollPos = 0;
	_antialiasFontSize = 0;
	_displayHeight = 20;
}

RichTextCastMember::RichTextCastMember(Cast *cast, uint16 castId, RichTextCastMember &source)
		: CastMember(cast, castId) {

	_type = kCastRichText;
	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	_pf32 = source._pf32;
	_foreColor = source._foreColor;
	_bgColor = source._bgColor;
	_antialiasFlag = source._antialiasFlag;
	_framing = source._framing;
	_scrollPos = source._scrollPos;
	_antialiasFontSize = source._antialiasFontSize;
	_displayHeight = source._displayHeight;

	if (cast == source._cast) {
		_children = source._children;
	} else {
		source.load();
		_plainText = source._plainText;

		if (source._picture)
			_picture = new Picture(*source._picture);
		if (source._pictureWithBg)
			_pictureWithBg = new Picture(*source._pictureWithBg);
		_loaded = true;
	}
}

RichTextCastMember::~RichTextCastMember() {
	if (_picture)
		delete _picture;

	if (_pictureWithBg)
		delete _pictureWithBg;
}

void RichTextCastMember::load() {
	if (_loaded)
		return;

	// RichText casts consist of 3 files:
	// RTE0: Editor data, used only by the Authoring Tool
	// RTE1: Plain text data
	// RTE2: Bitmap representation for rendering
	//
	// RTE0 is using Paige editor by Hermes, which was recently
	// open sourced. So, if anyone wants to look into internals,
	// https://github.com/nmatavka/Hermes-Paige/tree/main
	// the pgReadDoc() is the code entry:
	// https://github.com/nmatavka/Hermes-Paige/blob/main/PGSOURCE/PGREAD.C#L767
	uint rte0id = 0;
	uint rte1id = 0;
	uint rte2id = 0;
	for (auto &it : _children) {
		if (it.tag == MKTAG('R', 'T', 'E', '0')) {
			rte0id = it.index;
		} else if (it.tag == MKTAG('R', 'T', 'E', '1')) {
			rte1id = it.index;
		} else if (it.tag == MKTAG('R', 'T', 'E', '2')) {
			rte2id = it.index;
		}
	}

	if (_cast->_loadedRTE0s.contains(rte0id)) {
		// TODO: Copy the formatted text data
		// There doesn't appear to be a way of using it outside of the Director editor.
	} else {
		warning("RichTextCastMember::load(): rte0tid %i isn't loaded", rte0id);
	}
	if (_cast->_loadedRTE1s.contains(rte1id)) {
		const RTE1 *rte1 =  _cast->_loadedRTE1s.getVal(rte1id);
		if (!rte1->data.empty())
			_plainText = Common::U32String((const char *)&rte1->data[0], rte1->data.size(), g_director->getPlatformEncoding());
	} else {
		warning("RichTextCastMember::load(): rte1tid %i isn't loaded, no plain text!", rte1id);
	}
	if (_cast->_loadedRTE2s.contains(rte2id)) {
		// Without text there is no picture
		const RTE2 *rte2 = _cast->_loadedRTE2s.getVal(rte2id);
		Graphics::ManagedSurface *surface = rte2->createSurface(_foreColor, _bgColor, _pf32, false);
		if (surface) {
			_picture = new Picture();
			_picture->_surface.copyFrom(surface->rawSurface());
			surface->free();
			delete surface;
		}

		surface = rte2->createSurface(_foreColor, _bgColor, _pf32, true);
		if (surface) {
			_pictureWithBg = new Picture();
			_pictureWithBg->_surface.copyFrom(surface->rawSurface());
			surface->free();
			delete surface;
		}
	} else {
		warning("RichTextCastMember::load(): rte2tid %i isn't loaded, no bitmap text!", rte2id);
	}

	_loaded = true;
}


Graphics::MacWidget *RichTextCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (!_picture) {
		warning("RichTextCastMember::createWidget: No picture");
		return nullptr;
	}

	// skip creating widget when the bbox is not available
	if (!bbox.width() || !bbox.height())
		return nullptr;

	// Check if we need to dither the image
	int dstBpp = g_director->_wm->_pixelformat.bytesPerPixel;

	const bool isScrolling = _framing == kFramingScroll;
	const bool hasMask = isTransparent(channel->_sprite->_ink);
	const Graphics::Surface &picture = (hasMask ? _picture : _pictureWithBg)->_surface;

	// The part of the picture which is visible, it is never stretched
	const int top = isScrolling ? 0 : MIN<int>(ABS(_scrollPos), picture.h);
	Graphics::ManagedSurface visible(isScrolling ? picture.w : bbox.width(), isScrolling ? picture.h : bbox.height(), picture.format);
	visible.clear(hasMask ? 0 : _bgColor);
	visible.simpleBlitFrom(picture, Common::Rect(0, top, MIN<int>(picture.w, visible.w), MIN<int>(picture.h, top + visible.h)), Common::Point());

	if (hasMask) {
		// The mask makes the smooth edges
		const uint32 opaque = _pf32.ARGBToColor(255, 0, 0, 0);
		for (int y = 0; y < visible.h; y++)
			for (int x = 0; x < visible.w; x++)
				*(uint32 *)visible.getBasePtr(x, y) |= opaque;
	}

	Graphics::Surface *dithered = nullptr;
	if (dstBpp == 1)
		dithered = visible.surfacePtr()->convertTo(g_director->_wm->_pixelformat, nullptr, 0, g_director->_wm->getPalette(), g_director->_wm->getPaletteSize());

	Graphics::MacWindow *window = g_director->getCurrentWindow()->getMacWindow();
	Graphics::MacWidget *widget;
	if (isScrolling) {
		// A click on an arrow scrolls by 12 pixels, so there are lines of this height behind the picture
		const int lineHeight = 12;
		Common::U32String lines;
		for (int y = lineHeight; y < picture.h; y += lineHeight)
			lines += '\n';

		byte r, g, b;
		_pf32.colorToRGB(_bgColor, r, g, b);
		const Graphics::MacFont font(Graphics::kMacFontSystem, 9);
		Graphics::MacText *text = new Graphics::MacText(window, bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, lines, &font, g_director->_wm->_colorBlack, g_director->_wm->findBestColor(r, g, b), picture.w, Graphics::kTextAlignLeft, lineHeight, 0, 0, 0, 0, true, true);
		text->setWindowsScrollBar(g_director->getVersion() >= 700 && g_director->getPlatform() == Common::kPlatformWindows);
		text->setScrollOnRelease(g_director->getVersion() < 700 && g_director->getPlatform() == Common::kPlatformMacintosh);
		text->setPicture(dithered ? *dithered : *visible.surfacePtr());
		text->setScrollPos(_scrollPos);
		text->draw();

		widget = text;
	} else {
		widget = new Graphics::MacWidget(window, bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, false);
		copyStretchImg(dithered ? dithered : visible.surfacePtr(), widget->getSurface()->surfacePtr(), bbox, bbox, g_director->_wm->getPalette());
	}

	if (dithered) {
		dithered->free();
		delete dithered;
	}

	return widget;
}

Graphics::ManagedSurface *RichTextCastMember::createMask(Channel *channel) {
	if (!_picture || !channel->_widget || !isTransparent(channel->_sprite->_ink))
		return nullptr;

	const Common::Rect dims = channel->_widget->getDimensions();
	Graphics::ManagedSurface *mask = new Graphics::ManagedSurface(dims.width(), dims.height(), Graphics::PixelFormat::createFormatCLUT8());
	const bool isScrolling = _framing == kFramingScroll;
	const int top = isScrolling ? ((Graphics::MacText *)channel->_widget)->getScrollPos() : ABS(_scrollPos);
	const Graphics::Surface &picture = _picture->_surface;

	// The edges have 16 levels. A blend is subtracted from them, the lightest ones vanish first
	const int visible = channel->_sprite->_ink == kInkTypeBlend ? (255 - channel->_sprite->_blendAmount) >> 4 : 15;
	for (int y = 0; y < mask->h && y + top < picture.h; y++) {
		for (int x = 0; x < mask->w && x < picture.w; x++) {
			byte a, r, g, b;
			_pf32.colorToARGB(picture.getPixel(x, y + top), a, r, g, b);
			mask->setPixel(x, y, MAX(a / 17 - (15 - visible), 0) * 17);
		}
	}

	if (isScrolling)
		mask->fillRect(Common::Rect(dims.width() - kScrollBarWidth, 0, dims.width(), dims.height()), 255);

	return mask;
}

void RichTextCastMember::updateFromWidget(Graphics::MacWidget *widget, bool spriteEditable) {
	if (widget && _framing == kFramingScroll)
		_scrollPos = ((Graphics::MacText *)widget)->getScrollPos();
}

CollisionTest RichTextCastMember::isWithin(const Common::Rect &bbox, const Common::Point &pos, InkType ink) {
	if (!bbox.contains(pos))
		return kCollisionNo;
	return _framing == kFramingScroll && pos.x >= bbox.right - kScrollBarWidth ? kCollisionHole : kCollisionYes;
}

// The scroll bar is on the right side of the text
Common::Rect RichTextCastMember::getBbox() {
	return Common::Rect(_initialRect.width() + (_framing == kFramingScroll ? kScrollBarWidth : 0), _displayHeight ? _displayHeight : _boundingRect.height());
}

bool RichTextCastMember::hasField(int field) {
	switch (field) {
	case kTheText:
	case kThePageHeight:
	case kThePicture:
	case kTheScrollTop:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum RichTextCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheText:
		d = Datum(Common::String(_plainText));
		break;
	case kThePageHeight:
		d = _displayHeight;
		break;

	case kTheScrollTop:
		d = _scrollPos;
		break;

	case kThePicture:
		load();

		if (_pictureWithBg) {
			d.type = PICTUREREF;
			d.u.picture = new PictureReference;
			d.u.picture->_picture = new Picture(*_pictureWithBg);
		}
		break;

	default:
		d = CastMember::getField(field);
		break;
	}

	return d;
}

void RichTextCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheText:
		// Only Director itself could draw another text, projectors ignore it
		return;
	case kThePageHeight:
		warning("RichTextCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->field2str(field), _castId);
		return;
	case kTheScrollTop:
		_scrollPos = d.asInt();
		_modified = true;
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

Common::String RichTextCastMember::formatInfo() {
	// need to pull the data from the STXT resource before the
	// debug output will be visible
	load();
	Common::String format = formatStringForDump(_plainText.encode());

	return Common::String::format(
		"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, text: \"%s\"",
		_initialRect.width(), _initialRect.height(),
		_initialRect.left, _initialRect.top,
		_boundingRect.width(), _boundingRect.height(),
		_boundingRect.left, _boundingRect.top,
		format.c_str()
	);
}

void RichTextCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	if (_cast->_version >= kFileVer500) {
		Movie::writeRect(writeStream, _initialRect);
		Movie::writeRect(writeStream, _boundingRect);

		writeStream->writeByte(_antialiasFlag);
		writeStream->writeByte(_framing);
		writeStream->writeUint16BE(_scrollPos);
		writeStream->writeUint16BE(_antialiasFontSize);
		writeStream->writeUint16BE(_displayHeight);
		writeStream->writeByte(0); // skip byte

		uint8 r, g, b;
		_pf32.colorToRGB(_foreColor, r, g, b);
		writeStream->writeByte(r);
		writeStream->writeByte(g);
		writeStream->writeByte(b);

		_pf32.colorToRGB(_bgColor, r, g, b);
		writeStream->writeUint16BE(r << 8);
		writeStream->writeUint16BE(g << 8);
		writeStream->writeUint16BE(b << 8);
	} else {
		warning("RichTextCastMember()::writeCastData(): version v%d isn't handled", humanVersion(_cast->_version));
	}
}

bool RichTextCastMember::canWriteCastData() {
	return _cast->_version >= kFileVer500;
}

}	// End of namespace Director

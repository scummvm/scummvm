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
#include "common/system.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/quad.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/xtras-cast/animgifxtra.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
Cast member #animGif (since D7) and its sprites. Values stand as default (allowed values).

Member properties
- playbackMode #normal (#normal #fixed #lockStep): the times of the file, fixedRate, or one picture for each frame of the
  score. fixedRate 15 (1 to 1000, others are the error "Value out of range"), pictures in a second
- directToStage 0, any number is stored
- linked 1: FALSE puts the file into the movie. filename and internalPathName: the file
  shortcut: in Director a filename makes a #bitmap of a member which is not linked, here it stays an #animGif
- regPoint point(0, 0), centerRegPoint cannot be read. image, read only

Sprite methods, also as method(sprite n): pause(), resume(), rewind()

There are no sprite properties, events and error codes of its own. A picture of the file which waits for the user goes on
with a click on the sprite.
*/

namespace Director {

namespace AssetXtra {

AssetXtraCastMember *createAnimGif(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset) {
	return new AnimGifCastMember(cast, castId, source, asset);
}

static AnimGifState *popState(int nargs) {
	const Datum sprite = g_lingo->peek(nargs - 1);
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(sprite.u.i);
	return channel ? AnimGifCastMember::getState(channel) : nullptr;
}

void m_animGifPause(int nargs) {
	if (AnimGifState *state = popState(nargs))
		state->isPaused = true;
}

void m_animGifResume(int nargs) {
	if (AnimGifState *state = popState(nargs))
		state->isPaused = false;
}

void m_animGifRewind(int nargs) {
	if (AnimGifState *state = popState(nargs))
		state->frame = 0;
}

// The data of a block are in parts of up to 255 bytes, an empty one is the end
static Common::Array<byte> readParts(Common::SeekableReadStream &stream) {
	Common::Array<byte> data;
	for (byte size = stream.readByte(); size && !stream.eos(); size = stream.readByte()) {
		const uint pos = data.size();
		data.resize(pos + size);
		stream.read(data.data() + pos, size);
	}
	return data;
}

static bool decodeLZW(const Common::Array<byte> &data, int bits, Common::Array<byte> &pixels) {
	const uint kMaxCodes = 4096;
	if (bits < 1 || bits > 11)
		return false;

	uint16 prefix[kMaxCodes];
	byte suffix[kMaxCodes], first[kMaxCodes], stack[kMaxCodes];
	const uint clearCode = 1 << bits, endCode = clearCode + 1;
	uint codeSize = bits + 1, count = endCode + 1, previous = kMaxCodes, pos = 0, buffer = 0, bufferBits = 0;
	for (uint i = 0; i < clearCode; i++)
		suffix[i] = first[i] = i;

	for (uint i = 0; pos < pixels.size();) {
		while (bufferBits < codeSize) {
			if (i == data.size())
				return false;

			buffer |= data[i++] << bufferBits;
			bufferBits += 8;
		}

		const uint code = buffer & ((1 << codeSize) - 1);
		buffer >>= codeSize;
		bufferBits -= codeSize;

		if (code == clearCode) {
			codeSize = bits + 1;
			count = endCode + 1;
			previous = kMaxCodes;
			continue;
		}

		if (code == endCode)
			return false;
		if (code > count || (code == count && previous == kMaxCodes) || (previous == kMaxCodes && code > clearCode))
			return false;

		if (previous != kMaxCodes && count < kMaxCodes) {
			prefix[count] = previous;
			first[count] = first[previous];
			suffix[count] = code == count ? first[previous] : first[code];
			count++;
			if (count == 1u << codeSize && codeSize < 12)
				codeSize++;
		} else if (code == count) {
			return false;
		}

		uint length = 0;
		uint current = code;
		for (; current >= clearCode; current = prefix[current])
			stack[length++] = suffix[current];

		stack[length++] = suffix[current];
		while (length && pos < pixels.size())
			pixels[pos++] = stack[--length];
		previous = code;
	}

	return true;
}

static void deinterlace(GifFrame &frame) {
	static const int starts[] = { 0, 4, 2, 1 }, steps[] = { 8, 8, 4, 2 };
	const int w = frame.rect.width(), h = frame.rect.height();
	const Common::Array<byte> source = frame.pixels;
	int row = 0;
	for (int pass = 0; pass < 4; pass++)
		for (int y = starts[pass]; y < h; y += steps[pass], row++)
			memcpy(frame.pixels.data() + y * w, source.data() + row * w, w);
}

static Common::Array<byte> readColors(Common::SeekableReadStream &stream, byte flags) {
	Common::Array<byte> palette;
	if (flags & 0x80) {
		palette.resize(3 << ((flags & 7) + 1));
		stream.read(palette.data(), palette.size());
	}
	return palette;
}

static bool readGif(Common::SeekableReadStream &stream, GifPicture &gif) {
	if ((stream.readUint32BE() >> 8) != MKTAG(0, 'G', 'I', 'F'))
		return false;

	stream.skip(2);
	gif.width = stream.readUint16LE();
	gif.height = stream.readUint16LE();
	if (gif.width > 0x7fff || gif.height > 0x7fff || (uint)gif.width * gif.height > kMaxPixels) {
		warning("readGif(): The picture is too large, %d x %d", gif.width, gif.height);
		return false;
	}

	const byte screenFlags = stream.readByte();
	gif.backgroundIndex = stream.readByte();
	stream.skip(1);
	gif.palette = readColors(stream, screenFlags);

	GifFrame frame;
	uint pixelCount = 0;
	while (!stream.eos()) {
		const byte type = stream.readByte();
		if (type == 0x21) {
			const byte label = stream.readByte();
			const Common::Array<byte> data = readParts(stream);
			if (label == 0xf9 && data.size() >= 4) {
				// To go back to the picture before is not supported by the original
				frame.restoresBackground = ((data[0] >> 2) & 7) >= 2;
				frame.waitsForClick = data[0] & 2;
				frame.delay = READ_LE_UINT16(&data[1]) * 10;
				frame.transparentIndex = data[0] & 1 ? data[3] : -1;
			}
		} else if (type == 0x2c) {
			const int x = stream.readUint16LE(), y = stream.readUint16LE();
			const int w = stream.readUint16LE(), h = stream.readUint16LE();
			const byte flags = stream.readByte();
			frame.palette = readColors(stream, flags);

			const int bits = stream.readByte();
			const Common::Array<byte> data = readParts(stream);
			if (stream.err() || x + w > 0x7fff || y + h > 0x7fff || (uint)w * h > kMaxPixels - pixelCount) {
				warning("readGif(): The frame %u is damaged or too large", gif.frames.size() + 1);
				break;
			}

			pixelCount += w * h;
			frame.rect = Common::Rect(x, y, x + w, y + h);
			frame.pixels.clear();
			frame.pixels.resize(w * h);
			const bool isComplete = decodeLZW(data, bits, frame.pixels);
			if (flags & 0x40)
				deinterlace(frame);

			gif.frames.push_back(frame);
			if (!isComplete)
				break;

			frame = GifFrame();
		} else if (type) {
			break;
		}
	}

	return !gif.frames.empty();
}

bool GifDecoder::loadStream(Common::SeekableReadStream &stream) {
	destroy();
	GifPicture gif;
	if (!readGif(stream, gif))
		return false;

	const GifFrame &frame = gif.frames[0];
	const Common::Array<byte> &colors = frame.palette.empty() ? gif.palette : frame.palette;

	// Before Director 11, colors only of the frame are an error
	if (frame.pixels.empty() || (g_director->getVersion() < 1100 ? gif.palette : colors).empty())
		return false;

	_palette.resize(256, false);
	_palette.set(colors.data(), 0, colors.size() / 3);

	// Only the part which the file stores, not the whole picture
	_surface.create(frame.rect.width(), frame.rect.height(), Graphics::PixelFormat::createFormatCLUT8());
	_surface.copyRectToSurface(frame.pixels.data(), _surface.w, 0, 0, _surface.w, _surface.h);
	return true;
}

} // End of namespace AssetXtra

using namespace AssetXtra;

AnimGifState *AnimGifCastMember::getState(Channel *channel) {
	if (!channel->_xtraState)
		channel->_xtraState.reset(new AnimGifState());
	return static_cast<AnimGifState *>(channel->_xtraState.get());
}

void AnimGifCastMember::load() {
	if (_loaded && !_needsReload)
		return;

	Common::Array<byte> data;
	GifPicture gif;
	if (readMedia(data)) {
		Common::MemoryReadStream stream(data.data(), data.size());
		if (readGif(stream, gif)) {
			_gif = gif;
			_initialRect = Common::Rect(gif.width, gif.height);
		} else {
			warning("AnimGifCastMember::load(): The cast member %d is no GIF", _castId);
		}
	}

	_loaded = true;
	_needsReload = false;
}

// shortcut: the original goes on only with the frames of the movie if it is not direct to stage,
// here also while a video in another sprite plays
bool AnimGifCastMember::isModified() {
	return _gif.frames.size() > 1 || AssetXtraCastMember::isModified();
}

Datum AnimGifCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("internalPathName"))
		return getField(kTheFileName);
	return AssetXtraCastMember::getProp(propName);
}

void AnimGifCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("linked"))
		_isLinkWanted = value.asInt() != 0;

	if (!propName.equalsIgnoreCase("internalPathName")) {
		AssetXtraCastMember::setProp(propName, value, force);
	} else if (value.type == STRING) {
		const bool isLinked = _isLinkWanted || getProp("linked").asInt();
		setField(kTheFileName, value);
		if (!isLinked)
			setProp("linked", Datum(0));	// The picture becomes a part of the movie
	} else {
		g_lingo->lingoError("String expected: %s", propName.c_str());
	}
}

void AnimGifCastMember::setField(int field, const Datum &value) {
	AssetXtraCastMember::setField(field, value);
	if (field == kTheFileName)
		load();
}

bool AnimGifCastMember::isLockStep() {
	return _props["playbackMode"].asString().equalsIgnoreCase("lockStep");
}

void AnimGifCastMember::setNextTime(AnimGifState &state) {
	const bool isFixed = _props["playbackMode"].asString().equalsIgnoreCase("fixed");
	state.nextTime = g_system->getMillis() + (isFixed ? 1000 / MAX(_props["fixedRate"].asInt(), 1) : _gif.frames[state.frame].delay);
}

void AnimGifCastMember::advance(AnimGifState &state) {
	if (!state.isPaused)
		state.frame = (state.frame + 1) % _gif.frames.size();
}

void AnimGifCastMember::processMouseDown(Channel *channel) {
	AnimGifState &state = *getState(channel);
	if (state.frame >= _gif.frames.size() || !_gif.frames[state.frame].waitsForClick)
		return;
	advance(state);
	setNextTime(state);
}

void AnimGifCastMember::drawFrame(AnimGifState &state) {
	const GifFrame &frame = _gif.frames[state.frame];
	const byte background = frame.transparentIndex >= 0 ? frame.transparentIndex : _gif.backgroundIndex;
	const Common::Rect bounds(_gif.width, _gif.height);
	if (state.canvas.size() != (uint)_gif.width * _gif.height) {
		state.canvas.clear();
		state.canvas.resize(_gif.width * _gif.height, background);
	}

	if (frame.restoresBackground) {
		Common::Rect previous = _gif.frames[(state.frame ? state.frame : _gif.frames.size()) - 1].rect;
		previous.clip(bounds);
		for (int y = previous.top; y < previous.bottom; y++)
			memset(state.canvas.data() + y * _gif.width + previous.left, background, previous.width());
	}

	Common::Rect visible = frame.rect;
	visible.clip(bounds);

	for (int y = visible.top; y < visible.bottom; y++) {
		const byte *src = frame.pixels.data() + (y - frame.rect.top) * frame.rect.width() + visible.left - frame.rect.left;
		byte *dst = state.canvas.data() + y * _gif.width + visible.left;
		for (int x = visible.left; x < visible.right; x++, src++, dst++)
			if (*src != frame.transparentIndex)
				*dst = *src;
	}
}

// White which is connected with the border is transparent
static void createMatte(Graphics::Surface &picture, Graphics::Surface &mask) {
	Graphics::FloodFill fill(&picture, g_director->_wm->_colorWhite, 0, true);
	for (int y = 0; y < picture.h; y++) {
		fill.addSeed(0, y);
		fill.addSeed(picture.w - 1, y);
	}

	for (int x = 0; x < picture.w; x++) {
		fill.addSeed(x, 0);
		fill.addSeed(x, picture.h - 1);
	}

	fill.fillMask();
	mask.create(picture.w, picture.h, Graphics::PixelFormat::createFormatCLUT8());
	for (int y = 0; y < picture.h; y++)
		for (int x = 0; x < picture.w; x++)
			mask.setPixel(x, y, fill.getMask()->getPixel(x, y) ? 0 : 255);
}

// Fits the picture of the member into the sprite
static void placePicture(const Graphics::Surface &picture, Graphics::ManagedSurface &target, Channel *channel, const Common::Rect &bbox) {
	if (channel && channel->_sprite->isDistorted()) {
		double quad[8];
		channel->_sprite->getQuad(quad);
		drawSurfaceQuad(&picture, *target.surfacePtr(), quad, Common::Point(bbox.left, bbox.top), g_director->getCurrentMovie()->_useFastQuads);
	} else {
		Graphics::Surface *scaled = picture.scale(bbox.width(), bbox.height());
		target.copyRectToSurface(*scaled, 0, 0, Common::Rect(bbox.width(), bbox.height()));
		scaled->free();
		delete scaled;
	}
}

Graphics::MacWidget *AnimGifCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	load();
	// The original needs the colors of the file, also if all frames have their own
	if (bbox.isEmpty() || _gif.frames.empty() || _gif.palette.empty() || !_gif.width || !_gif.height)
		return nullptr;

	AnimGifState single;
	AnimGifState &state = channel ? *getState(channel) : single;
	if (state.frame >= _gif.frames.size())
		state.frame = 0;	// Another file

	if (!state.isStarted) {
		state.isStarted = true;
		state.step = _step;
		setNextTime(state);
	} else if (isLockStep()) {
		for (; state.step != _step; state.step++)
			advance(state);
	} else if (state.nextTime <= g_system->getMillis()) {
		advance(state);
		setNextTime(state);
	}

	state.step = _step;
	drawFrame(state);

	Graphics::MacWindowManager *wm = g_director->_wm;
	const GifFrame &frame = _gif.frames[state.frame];
	const Common::Array<byte> &palette = frame.palette.empty() ? _gif.palette : frame.palette;
	uint32 colors[256];
	for (uint i = 0; i < 256; i++)
		colors[i] = i * 3 < palette.size() ? wm->findBestColor(palette[i * 3], palette[i * 3 + 1], palette[i * 3 + 2]) : wm->_colorBlack;

	Graphics::Surface picture;
	picture.create(_gif.width, _gif.height, wm->_pixelformat);
	for (int y = 0; y < _gif.height; y++)
		for (int x = 0; x < _gif.width; x++)
			picture.setPixel(x, y, colors[state.canvas[y * _gif.width + x]]);

	XtraWidget *widget = new XtraWidget(bbox);
	placePicture(picture, *widget->getSurface(), channel, bbox);
	widget->_usesInk = !isDirectToStage();
	widget->_hasTransparentColor = frame.transparentIndex >= 0;
	if (widget->_hasTransparentColor)
		widget->_transparentColor = colors[frame.transparentIndex];

	if (widget->_usesInk && channel && channel->getBitmapInk().matte) {
		Graphics::Surface matte;
		createMatte(picture, matte);
		widget->createMask();
		placePicture(matte, *widget->_mask, channel, bbox);
		matte.free();
	}

	picture.free();

	return widget;
}

} // End of namespace Director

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

#include "image/pict.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/rte.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/xtras-cast/buttonxtra.h"

namespace Director {

namespace ButtonXtra {

// The first image of a state, the next one is for toggled buttons
enum {
	kImageNormal = 1,
	kImagePressed = 3,
	kImageRollover = 5,
	kImageDisabled = 7
};

static const char *const imageNames[] = {
	"imageNormal", "imageToggledNormal", "imagePressed", "imageToggledPressed",
	"imageRollover", "imageToggledRollover", "imageDisabled", "imageToggledDisabled"
};

static const uint kLabelSize = 256;	// Followed by four flags: toggle, enabled, toggled, and whether the label is drawn in advance

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new ButtonXtraCastMember(cast, castId, *xtra);
}

static bool isMemberProp(const Common::String &name) {
	return name.equalsIgnoreCase("labelString") || name.equalsIgnoreCase("behavesLikeToggle") ||
		name.equalsIgnoreCase("enabled") || name.equalsIgnoreCase("initialToggleState");
}

static void callImageMethod(int nargs, bool isSet) {
	const Datum other = g_lingo->pop();
	const Common::String name = g_lingo->pop().asString();
	ButtonXtraCastMember *me = static_cast<ButtonXtraCastMember *>(g_lingo->_state->me.u.obj);
	if (other.type != CASTREF)
		g_lingo->lingoError("Cast member expected");
	else if (!(isSet ? me->setImage(name, *other.u.cast) : me->getImage(name, *other.u.cast)))
		g_lingo->lingoError("Wrong image or cast member for the button: %s", name.c_str());

	g_lingo->pushVoid();
}

static void m_setButtonImageFromCastMember(int nargs) {
	callImageMethod(nargs, true);
}

static void m_putImageIntoCastMember(int nargs) {
	callImageMethod(nargs, false);
}

} // End of namespace ButtonXtra

using namespace ButtonXtra;

ButtonXtraCastMember::ButtonXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: XtraCastMember(cast, castId, source) {
	readData();
	const CastMemberInfo *info = getInfo();
	if (info && !info->xtraRect.isEmpty())
		_initialRect = Common::Rect(info->xtraRect.width(), info->xtraRect.height());
	else
		_initialRect = Common::Rect(128, 64);
}

ButtonXtraCastMember::ButtonXtraCastMember(Cast *cast, uint16 castId, ButtonXtraCastMember &source)
		: XtraCastMember(cast, castId, source) {
	source.load();
	_loaded = true;
	_initialRect = source._initialRect;
	_label = source._label;
	_behavesLikeToggle = source._behavesLikeToggle;
	_isEnabled = source._isEnabled;
	_initialToggleState = source._initialToggleState;
	_preRenderLabel = source._preRenderLabel;

	for (uint i = 0; i < kImageCount; i++)
		_images[i] = source._images[i];
	_labelPicture = source._labelPicture;
	memcpy(_labelColor, source._labelColor, sizeof(_labelColor));
}

void ButtonXtraCastMember::readData() {
	if (_xtraData.empty())
		return;

	if (_xtraData.size() < kLabelSize + 4) {
		warning("ButtonXtraCastMember: The data of cast member %d have only %d bytes", _castId, _xtraData.size());
		return;
	}

	for (uint i = 0; i < kLabelSize && _xtraData[i]; i++)
		_label += _xtraData[i];
	_behavesLikeToggle = _xtraData[kLabelSize] != 0;
	_isEnabled = _xtraData[kLabelSize + 1] != 0;
	_initialToggleState = _xtraData[kLabelSize + 2] != 0;
	_preRenderLabel = _xtraData[kLabelSize + 3] != 0;
}

void ButtonXtraCastMember::updateXtraData() {
	_xtraData.resize(kLabelSize + 4);	// The label cannot be changed from Lingo
	_xtraData[kLabelSize] = _behavesLikeToggle;
	_xtraData[kLabelSize + 1] = _isEnabled;
	_xtraData[kLabelSize + 2] = _initialToggleState;
	_xtraData[kLabelSize + 3] = _preRenderLabel;
}

// The media: 12 bytes, width, height and size of the picture of the label (big endian),
// this picture, its color, 6 bytes for a color, and the images: their size (little endian), a PICT, their number
void ButtonXtraCastMember::load() {
	if (_loaded)
		return;
	_loaded = true;

	Common::ScopedPtr<Common::SeekableReadStream> stream;
	for (auto &it : _children) {
		if (it.tag == MKTAG('X', 'M', 'E', 'D') && _cast->getArchive()->hasResource(it.tag, it.index)) {
			stream.reset(_cast->getArchive()->getResource(it.tag, it.index));
			break;
		}
	}

	if (!stream || stream->size() < 33)
		return;

	stream->skip(20);
	const uint32 labelSize = stream->readUint32BE();
	if (labelSize > stream->size() - stream->pos()) {
		warning("ButtonXtraCastMember: The label of cast member %d is damaged", _castId);
		return;
	}

	if (labelSize) {
		Common::Array<byte> data(labelSize);
		stream->read(data.data(), labelSize);
		Common::MemoryReadStreamEndian labelStream(data.data(), labelSize, true);
		_labelPicture.reset(new RTE2(_cast, labelStream, _castId));
	}

	stream->read(_labelColor, sizeof(_labelColor));
	stream->skip(6);

	while (stream->size() - stream->pos() >= 8) {
		const uint32 size = stream->readUint32LE();
		const int64 end = stream->pos() + (int64)size;
		if (end + 4 > stream->size()) {
			warning("ButtonXtraCastMember: An image of cast member %d is damaged", _castId);
			break;
		}

		Common::ScopedPtr<Common::SeekableReadStream> data(stream->readStream(size));
		const uint32 number = stream->readUint32LE();
		Image::PICTDecoder decoder;
		decoder.setFontManager(g_director->_wm->_fontMan);

		if (number >= 1 && number <= kImageCount && decoder.loadStream(*data) && decoder.getSurface())
			_images[number - 1].reset(new Picture(decoder));
		else
			warning("ButtonXtraCastMember: Cannot read image %d of cast member %d", number, _castId);
	}
}

// Images which are missing are replaced by the normal ones
Picture *ButtonXtraCastMember::findImage(int number) {
	load();
	Picture *picture = _images[number - 1].get();
	if (!picture && !(number & 1))
		picture = _images[1].get();
	return picture ? picture : _images[0].get();
}

// Keeps the proportions. In a sprite which is larger the image has its own size.
static Common::Rect fitImage(int imageWidth, int imageHeight, const Common::Rect &bbox) {
	const int width = bbox.width(), height = bbox.height();
	int fitWidth = imageWidth, fitHeight = imageHeight;
	if (width <= imageWidth && height <= imageHeight && width * imageHeight == height * imageWidth)
		return bbox;

	if (width < imageWidth || height < imageHeight) {
		fitWidth = imageWidth * height / imageHeight;
		fitHeight = height;
		if (fitWidth >= width) {
			fitWidth = width;
			fitHeight = MIN(imageHeight * width / imageWidth, height);
		}
	}

	const int x = bbox.left + (width - fitWidth) / 2;
	const int y = bbox.top + (height - fitHeight > 2 ? (height - fitHeight) / 2 : 0);

	return Common::Rect(x, y, x + fitWidth, y + fitHeight);
}

// The normal image is fitted into the sprite, the others into the place of the normal one
Common::Rect ButtonXtraCastMember::getImageRect(int number, const Common::Rect &bbox) {
	Common::Rect rect = bbox;
	const Picture *const pictures[] = { findImage(kImageNormal), findImage(number) };
	for (const Picture *picture : pictures)
		if (picture && picture->_surface.w && picture->_surface.h)
			rect = fitImage(picture->_surface.w, picture->_surface.h, rect);
	return rect;
}

ButtonState &ButtonXtraCastMember::getState(Channel *channel) {
	if (!channel->_xtraState) {
		ButtonState *state = new ButtonState();
		state->behavesLikeToggle = _behavesLikeToggle;
		state->isEnabled = _isEnabled;
		state->isToggled = _initialToggleState;
		state->image = _isEnabled ? kImageNormal : kImageDisabled;
		channel->_xtraState.reset(state);
	}

	return *static_cast<ButtonState *>(channel->_xtraState.get());
}

void ButtonXtraCastMember::show(Channel *channel, int firstImage) {
	getState(channel).image = firstImage;
	// Not for all sprites of the member
	const bool wasModified = isModified();
	channel->replaceWidget(CastMemberID(), true);
	channel->setDirty();
	if (wasModified)
		setModified(true);
}

Graphics::MacWidget *ButtonXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (bbox.isEmpty())
		return nullptr;
	load();

	int number = kImageNormal;
	bool isEnabled = _isEnabled;
	if (channel) {
		const ButtonState &state = getState(channel);
		number = state.image + (state.isToggled ? 1 : 0);
		isEnabled = state.isEnabled;
	}

	Graphics::MacWindowManager *wm = g_director->_wm;
	const Common::Rect bounds(bbox.width(), bbox.height());
	XtraWidget *widget = new XtraWidget(bbox);
	Graphics::ManagedSurface *surface = widget->getSurface();

	widget->createMask();
	widget->_usesInk = true;
	widget->_hasTransparentColor = true;
	widget->_transparentColor = channel ? channel->_sprite->getBackColor() : wm->_colorWhite;
	if (channel)
		widget->_ink = channel->_sprite->_ink;

	// The original does not draw anything with this ink, tested in Director 6.5 on the Mac
	if (widget->_ink == kInkTypeMatte)
		return widget;

	Picture *picture = findImage(number);
	if (picture && picture->_surface.w && picture->_surface.h) {
		const Common::Rect rect = getImageRect(number, bounds);
		Graphics::Surface *converted = picture->_surface.convertTo(wm->_pixelformat, picture->getPaletteCount() ? picture->_palette : nullptr,
			picture->getPaletteCount(), wm->getPalette(), wm->getPaletteSize());
		Graphics::Surface *scaled = converted->scale(rect.width(), rect.height());
		surface->copyRectToSurface(*scaled, rect.left, rect.top, Common::Rect(rect.width(), rect.height()));

		widget->_mask->fillRect(rect, 255);
		scaled->free();
		delete scaled;
		converted->free();
		delete converted;
	}

	if (_labelPicture && _labelPicture->_width && _labelPicture->_height) {
		// Gray while the button is disabled
		const byte *color = _labelColor;
		static const byte gray[] = { 0x80, 0x80, 0x80 };
		if (!isEnabled)
			color = gray;

		const Graphics::PixelFormat format = Graphics::PixelFormat::createFormatRGBA32();
		Common::ScopedPtr<Graphics::ManagedSurface> label(_labelPicture->createSurface(format.RGBToColor(color[0], color[1], color[2]), 0, format, false));
		const int left = (bounds.width() - label->w) / 2, top = MAX((bounds.height() - label->h) / 2, 0);
		for (int y = 0; y < label->h && y + top < bounds.height(); y++) {
			for (int x = MAX(-left, 0); x < label->w && x + left < bounds.width(); x++) {
				byte a, r, g, b, below[3];
				format.colorToARGB(label->getPixel(x, y), a, r, g, b);
				if (!a)
					continue;

				if (!widget->_mask->getPixel(x + left, y + top)) {
					surface->setPixel(x + left, y + top, wm->findBestColor(color[0], color[1], color[2]));
					widget->_mask->setPixel(x + left, y + top, a);
					continue;
				}

				const uint32 pixel = surface->getPixel(x + left, y + top);
				if (surface->format.isCLUT8())
					memcpy(below, wm->getPalette() + pixel * 3, 3);
				else
					surface->format.colorToRGB(pixel, below[0], below[1], below[2]);
				for (int i = 0; i < 3; i++)
					below[i] = (color[i] * a + below[i] * (255 - a)) / 255;

				surface->setPixel(x + left, y + top, wm->findBestColor(below[0], below[1], below[2]));
			}
		}
	}

	return widget;
}

bool ButtonXtraCastMember::handleMouse(Channel *channel, const Common::Point &pos, bool isDown) {
	ButtonState &state = getState(channel);
	if (!state.isEnabled)
		return true;

	const bool isInside = getImageRect(kImageNormal + state.isToggled, channel->getBbox()).contains(pos);
	if (isDown) {
		if (isInside) {
			state.isTracking = true;
			show(channel, kImagePressed);
		}

		return true;
	}

	state.isTracking = false;
	if (isInside && state.behavesLikeToggle)
		state.isToggled = !state.isToggled;
	show(channel, kImageRollover);

	if (isInside) {
		// Only for the scripts of the sprite and of the member
		const Common::Array<Channel *> &channels = g_director->getCurrentMovie()->getScore()->_channels;
		g_lingo->push(Datum((int)(Common::find(channels.begin(), channels.end(), channel) - channels.begin())));

		Datum message("buttonClicked");
		message.type = SYMBOL;
		g_lingo->push(message);
		g_lingo->push(Datum(0));
		LB::b_sendSprite(2);
	}

	return true;
}

// The mouse comes, leaves, or is released somewhere else
void ButtonXtraCastMember::runEvents() {
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	const bool isPressed = g_director->_wm->_mouseDown;
	for (uint i = 1; i < score->_channels.size(); i++) {
		Channel *channel = score->_channels[i];
		if (channel->_sprite->_cast != this)
			continue;

		ButtonState &state = getState(channel);
		if (!state.isEnabled)
			continue;

		const bool isInside = movie->_currentHoveredSpriteId == i;
		if (!isPressed && !isInside)
			state.isTracking = false;
		const int image = !isInside ? kImageNormal : state.isTracking ? kImagePressed : kImageRollover;
		if (image != state.image)
			show(channel, image);
	}
}

bool ButtonXtraCastMember::hasProp(const Common::String &propName) {
	return isMemberProp(propName) || propName.equalsIgnoreCase("regPoint") || XtraCastMember::hasProp(propName);
}

Datum ButtonXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("labelString"))
		return Datum(_label);
	if (propName.equalsIgnoreCase("behavesLikeToggle"))
		return Datum((int)_behavesLikeToggle);
	if (propName.equalsIgnoreCase("enabled"))
		return Datum((int)_isEnabled);
	if (propName.equalsIgnoreCase("initialToggleState"))
		return Datum((int)_initialToggleState);
	if (propName.equalsIgnoreCase("regPoint"))
		return Datum(getRegistrationOffset());

	return XtraCastMember::getProp(propName);
}

// The sprites on the stage keep their state
void ButtonXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (!isMemberProp(propName)) {
		XtraCastMember::setProp(propName, value, force);
		return;
	}

	const bool isSet = value.asInt() != 0;
	if (propName.equalsIgnoreCase("labelString")) {
		g_lingo->lingoError("Property cannot be set: %s", propName.c_str());
		return;
	} else if (propName.equalsIgnoreCase("behavesLikeToggle")) {
		_behavesLikeToggle = isSet;
		if (!isSet)
			_initialToggleState = false;
	} else if (propName.equalsIgnoreCase("enabled")) {
		_isEnabled = isSet;
	} else if (_behavesLikeToggle) {
		_initialToggleState = isSet;
	}

	setEdited();
}

bool ButtonXtraCastMember::hasField(int field) {
	return isMemberProp(g_lingo->field2str(field)) || XtraCastMember::hasField(field);
}

Datum ButtonXtraCastMember::getField(int field) {
	const char *propName = g_lingo->field2str(field);
	return isMemberProp(propName) ? getProp(propName) : XtraCastMember::getField(field);
}

void ButtonXtraCastMember::setField(int field, const Datum &value) {
	const char *propName = g_lingo->field2str(field);
	if (isMemberProp(propName))
		setProp(propName, value);
	else
		XtraCastMember::setField(field, value);
}

bool ButtonXtraCastMember::hasSpriteProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("behavesLikeToggle") || propName.equalsIgnoreCase("enabled") ||
		propName.equalsIgnoreCase("isToggled") || propName.equalsIgnoreCase("tracking");
}

Datum ButtonXtraCastMember::getSpriteProp(int spriteId, const Common::String &propName) {
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);
	if (!channel)
		return Datum();

	const ButtonState &state = getState(channel);
	if (propName.equalsIgnoreCase("behavesLikeToggle"))
		return Datum((int)state.behavesLikeToggle);
	if (propName.equalsIgnoreCase("enabled"))
		return Datum((int)state.isEnabled);

	return Datum((int)(propName.equalsIgnoreCase("isToggled") ? state.isToggled : state.isTracking));
}

void ButtonXtraCastMember::setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) {
	Channel *channel = g_director->getCurrentMovie()->getScore()->getChannelById(spriteId);
	if (!channel)
		return;

	ButtonState &state = getState(channel);
	const bool isSet = value.asInt() != 0;
	if (propName.equalsIgnoreCase("behavesLikeToggle")) {
		state.behavesLikeToggle = isSet;
		if (!isSet)
			state.isToggled = false;
	} else if (propName.equalsIgnoreCase("enabled")) {
		state.isEnabled = isSet;
	} else if (propName.equalsIgnoreCase("isToggled")) {
		if (state.behavesLikeToggle)
			state.isToggled = isSet;
	} else {
		g_lingo->lingoError("Property cannot be set: %s", propName.c_str());
		return;
	}

	show(channel, state.isEnabled ? kImageNormal : kImageDisabled);
}

Symbol ButtonXtraCastMember::getMethod(const Common::String &methodName) {
	const bool isSet = methodName.equalsIgnoreCase("setButtonImageFromCastMember");
	if (!isSet && !methodName.equalsIgnoreCase("putImageIntoCastMember"))
		return XtraCastMember::getMethod(methodName);

	Symbol sym;
	sym.name = new Common::String(methodName);
	sym.type = HBLTIN;
	sym.nargs = sym.maxArgs = 2;	// Without the member
	sym.u.bltin = isSet ? m_setButtonImageFromCastMember : m_putImageIntoCastMember;
	sym.target = this;

	return sym;
}

static int findImageName(const Common::String &name) {
	for (uint i = 0; i < ARRAYSIZE(imageNames); i++)
		if (name.equalsIgnoreCase(imageNames[i]))
			return i;
	return -1;
}

bool ButtonXtraCastMember::setImage(const Common::String &name, const CastMemberID &source) {
	const int index = findImageName(name);
	BitmapCastMember *bitmap = dynamic_cast<BitmapCastMember *>(g_director->getCurrentMovie()->getCastMember(source));
	if (index < 0 || !bitmap)
		return false;

	// A new bitmap has no picture yet. What Director does then was not tested.
	bitmap->load();
	if (!bitmap->_picture || !bitmap->_picture->_surface.getPixels())
		return false;

	load();
	Common::ScopedPtr<PictureReference> picture(bitmap->getPicture());
	_images[index].reset(new Picture(*picture->_picture));

	// shortcut: the PICT data for the file are not written, do it when a movie saves a button which it has changed
	warning("STUB: ButtonXtraCastMember::setImage(): The new image of cast member %d is not saved with the movie", _castId);
	setModified(true);

	return true;
}

bool ButtonXtraCastMember::getImage(const Common::String &name, const CastMemberID &target) {
	const int index = findImageName(name);
	Movie *movie = g_director->getCurrentMovie();
	Cast *cast = movie->getCast(target);
	if (index < 0 || !cast)
		return false;

	load();
	if (!_images[index])
		return false;

	CastMember *member = movie->getCastMember(target);
	if (!member || member->_type == kCastTypeNull)
		member = cast->createCastMember(target.member, "bitmap");
	BitmapCastMember *bitmap = dynamic_cast<BitmapCastMember *>(member);
	if (!bitmap)
		return false;

	PictureReference picture;
	picture._picture = new Picture(*_images[index]);
	bitmap->setPicture(picture);
	bitmap->fitToPicture();

	return true;
}

Common::Point ButtonXtraCastMember::getRegistrationOffset() {
	return Common::Point(_initialRect.width() / 2, _initialRect.height() / 2);
}

Common::String ButtonXtraCastMember::formatInfo() {
	return Common::String::format("custom button Xtra: label: \"%s\", toggle: %d, enabled: %d, toggled: %d",
		_label.c_str(), _behavesLikeToggle, _isEnabled, _initialToggleState);
}

} // End of namespace Director

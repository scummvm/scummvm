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

#include "director/director.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/images.h"
#include "director/picture.h"
#include "director/quad.h"
#include "director/sprite.h"
#include "director/types.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/xtra.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/filmloop.h"
#include "director/castmember/movie.h"
#include "director/castmember/richtext.h"
#include "director/castmember/text.h"
#include "director/lingo/lingo-filter.h"

#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macbutton.h"

namespace Director {

Channel::Channel(Score *sc, Sprite *sp, int priority) {
	_score = sc;
	if (!sp)
		_sprite = nullptr;
	else
		_sprite = new Sprite(*sp);

	_widget = nullptr;
	_constraint = 0;
	_mask = nullptr;

	_priority = priority;

	_movieRate = 0.0;
	_movieTime = 0;
	_startTime = 0;
	_stopTime = 0;

	_filmLoopFrame = 0;

	_visible = true;
	_widgetDirty = true;
	_isDirtyDrawn = false;
	_needsDraw = false;
	_isChanged = false;
	_hideFromStage = false;
	_lastTrail = false;

	if (sp) {
		_startFrame = sp->_spriteInfo.startFrame;
		_endFrame = sp->_spriteInfo.endFrame;
	} else {
		_startFrame = -1;
		_endFrame = -1;
	}
}

Channel::Channel(const Channel &channel) {
	*this = channel;
}

Channel& Channel::operator=(const Channel &channel) {
	_score = channel._score;
	_sprite = channel._sprite ? new Sprite(*channel._sprite) : nullptr;

	_widget = nullptr;
	_constraint = channel._constraint;
	_mask = nullptr;

	_priority = channel._priority;

	_movieRate = channel._movieRate;
	_movieTime = channel._movieTime;
	_startTime = channel._startTime;
	_stopTime = channel._stopTime;
	_lastPosition = channel._lastPosition;

	_filmLoopFrame = channel._filmLoopFrame;

	_visible = channel._visible;
	_widgetDirty = channel._widgetDirty;
	_isDirtyDrawn = channel._isDirtyDrawn;
	_hideFromStage = channel._hideFromStage;

	_startFrame = channel._startFrame;
	_endFrame = channel._endFrame;
	_filterList = channel._filterList;
	_xtraData = channel._xtraData;
	_xtraState = channel._xtraState;

	return *this;
}


Channel::~Channel() {
	// A digital video cast member can outlive this channel.
	if (_score && _sprite && _sprite->_cast && _sprite->_cast->_type == kCastDigitalVideo) {
		DigitalVideoCastMember *video = (DigitalVideoCastMember *)_sprite->_cast;
		if (video->_channel == this) {
			video->setChannel(nullptr);
		}
	}

	if (_widget) {
		delete _widget;
	}

	if (_mask)
		delete _mask;
	delete _quadMask;
	if (_sprite)
		delete _sprite;
}

// The rules for the inks of bitmaps. Movies up to Director 6 have the ink limitations,
// later ones can switch them on.
Channel::BitmapInk Channel::getBitmapInk() const {
	const bool isLimited = g_director->getCurrentMovie()->hasInkLimitations();
	const bool isOneBit = _sprite->_cast->_type == kCastBitmap && ((const BitmapCastMember *)_sprite->_cast)->_bitsPerPixel == 1;
	const Common::Rect bbox = _sprite->getBbox(false);
	// Until Director 6.5 the flag counts, even if the size is the one of the picture
	const bool isStretched = (g_director->getVersion() < 700 && _sprite->_stretch) || bbox.width() != _sprite->_cast->_initialRect.width() || bbox.height() != _sprite->_cast->_initialRect.height();
	const bool hasBlend = _sprite->_thickness & kTHasBlend;

	BitmapInk result = { _sprite->_ink, true, false };

	switch (_sprite->_ink) {
	case kInkTypeCopy:
		// With the blend flag, but a blend of 100%
		if (hasBlend && _sprite->_blendAmount == 0 && isLimited && !isOneBit && !isStretched) {
			result.ink = kInkTypeBlend;
			result.matte = true;
		}
		break;

	case kInkTypeTransparent:
	case kInkTypeReverse:
	case kInkTypeGhost:
	case kInkTypeBackgndTrans:
	case kInkTypeMask:
		break;

	case kInkTypeMatte:
	case kInkTypeLighten:
	case kInkTypeDarken:
		result.matte = true;
		break;

	default:
		result.matte = !isLimited || (!isOneBit && !isStretched);
		break;
	}

	if (!hasBlend || _sprite->_blendAmount == 0 || _sprite->_ink == kInkTypeBlend)
		return result;

	// A blend replaces the ink, but not everywhere
	if (isOneBit && _sprite->_ink == kInkTypeBackgndTrans) {
		result.blend = false;
	} else if (isLimited && (_sprite->_ink == kInkTypeMask || (isOneBit && (!isStretched || g_director->getVersion() < 700)))) {
		result.blend = false;
	} else if (_sprite->_ink == kInkTypeMask || (_sprite->_ink == kInkTypeBackgndTrans && !(isLimited && isStretched))) {
		result.matte = false;
	} else {
		result.matte = isLimited ? !isStretched : _sprite->_ink != kInkTypeCopy;
		result.ink = kInkTypeBlend;
	}

	return result;
}

static void splitColor(uint32 color, byte *rgb) {
	if (g_director->_pixelformat.bytesPerPixel == 1)
		memcpy(rgb, g_director->getPalette() + color * 3, 3);
	else
		g_director->_pixelformat.colorToRGB(color, rgb[0], rgb[1], rgb[2]);
}

// Black (0) or white (255) of a shape with the ink lighten or darken
static uint32 tintShapeColor(const Sprite *sprite, int src) {
	byte fore[3], back[3];
	splitColor(sprite->_foreColor, fore);
	splitColor(sprite->_backColor, back);
	for (int i = 0; i < 3; i++)
		fore[i] = tintColor(sprite->_ink, src, fore[i], back[i]);
	return g_director->_wm->findBestColor(fore[0], fore[1], fore[2]);
}

DirectorPlotData Channel::getPlotData() {
	int blend = (_sprite->_thickness & kTHasBlend) || _sprite->_ink == kInkTypeBlend ? _sprite->_blendAmount : 0;
	InkType ink = _sprite->_ink;
	const XtraWidget *xtraWidget = dynamic_cast<XtraWidget *>(_widget);
	const bool usesInk = xtraWidget && xtraWidget->_usesInk;
	const bool isRichText = _sprite->_cast && _sprite->_cast->_type == kCastRichText;
	const bool isPicture = _sprite->_cast && _sprite->_cast->_sourceType == kCastPicture;
	if (isRichText || isPicture) {
		// Background transparent and blend only need the mask of rich text, all other inks draw it on its background.
		// Pictures have no inks
		ink = kInkTypeCopy;
		blend = 0;
	} else if (_sprite->_cast && (_sprite->_cast->_type == kCastBitmap || usesInk)) {
		const BitmapInk bitmapInk = getBitmapInk();
		ink = bitmapInk.ink;
		if (!bitmapInk.blend)
			blend = 0;

		if (xtraWidget && xtraWidget->_ink >= 0 && ink != _sprite->_ink && ink == kInkTypeBlend &&
				_sprite->_ink != kInkTypeCopy && _sprite->_ink != kInkTypeMatte) {
			// Text is not blended with the other inks
			ink = _sprite->_ink;
			blend = 0;
		}

		// Only the mask decides what is drawn then, white parts of a text are visible
		if (usesInk && xtraWidget->_mask && !xtraWidget->_hasTransparentColor && ink == kInkTypeBackgndTrans)
			ink = kInkTypeCopy;
	} else if (xtraWidget && xtraWidget->_ignoresBlend) {
		blend = 0;
	} else if (_sprite->hasTintInk()) {
		ink = kInkTypeMatte;
	}

	uint32 foreColor = _sprite->getForeColor();
	uint32 backColor = _sprite->getBackColor();
	if (_sprite->hasTintInk() && ink != _sprite->_ink) {
		// Not a bitmap, or a blend replaces the ink. The colors have no effect then
		foreColor = g_director->getColorBlack();
		backColor = g_director->getColorWhite();
	}

	if (usesInk && xtraWidget->_hasTransparentColor && ink == kInkTypeBackgndTrans)
		backColor = xtraWidget->_transparentColor;
	DirectorPlotData pd(g_director, usesInk ? kBitmapSprite : _sprite->_spriteType, ink, blend, backColor, foreColor);
	if (g_director->getVersion() < 400 && _sprite->_ink == kInkTypeBlend && !isPicture)
		pd.alpha = 127;	// Always 50%
	pd.colorWhite = g_director->getColorWhite();
	pd.colorBlack = g_director->getColorBlack();
	pd.dst = nullptr;

	pd.srf = getSurface();
	if (_sprite->_spriteType == kBitmapSprite &&
		_sprite->_cast && _sprite->_cast->_type == kCastBitmap &&
		((BitmapCastMember *)_sprite->_cast)->_bitsPerPixel == 1) {
		// Add override flag for 1-bit images
		pd.oneBitImage = true;
	}

	pd.isMaskAlpha = isRichText || (xtraWidget && xtraWidget->_mask) ||
		(_sprite->_cast && _sprite->_cast->_type == kCastBitmap && ((BitmapCastMember *)_sprite->_cast)->usesAlpha());
	if (xtraWidget && xtraWidget->_isShape)
		pd.alpha = 0;
	pd.inkLimitations = g_director->getCurrentMovie()->hasInkLimitations();

	// Videos and 3D worlds are rendered as an overlay, ink doesn't affect them.
	bool isOverlay = _sprite->_cast && (_sprite->_cast->_type == kCastDigitalVideo || _sprite->_cast->_type == kCastXtra) && !usesInk;
	if (isOverlay) {
		pd.ink = kInkTypeCopy;
	}

	if (!pd.srf && _sprite->_spriteType != kBitmapSprite) {
		// Shapes come colourized from macDrawPixel
		pd.ms = _sprite->getShape();
		pd.applyColor = false;

		if (g_director->getCurrentMovie()->hasInkLimitations()) {
			// Shapes need the ink for a blend, and patterns are not colorized
			if (pd.ink != kInkTypeBlend)
				pd.alpha = 0;
			else if (pd.ms)
				pd.ms->backColor = pd.colorWhite;
		} else if (pd.alpha) {
			pd.ink = kInkTypeBlend;
		}

		if (pd.ms && _sprite->hasTintInk() && pd.ink != kInkTypeBlend && g_director->getPlatform() == Common::kPlatformWindows) {
			// Only Windows tints shapes, too. They are black on white before
			pd.ms->foreColor = tintShapeColor(_sprite, 0);
			pd.ms->backColor = tintShapeColor(_sprite, 255);
		}

	// Disable custom fgColor/bgColor blits for them
	} else if (isOverlay || isRichText || isPicture) {
		pd.applyColor = false;
	} else {
		pd.setApplyColor();
	}

	pd.srfMask = nullptr;
	// The frames of buttons are not a part of the text, so the masks do not have them
	if (_sprite->_cast && _sprite->_cast->_type == kCastText && !isButtonSprite(_sprite->_spriteType)) {
		// kInkTypeCopy -- no mask, default rendering

		if (_sprite->_ink == kInkTypeMatte || _sprite->_ink == kInkTypeNotCopy
			|| _sprite->_ink == kInkTypeNotTrans || _sprite->_ink == kInkTypeNotReverse
			|| _sprite->_ink == kInkTypeNotGhost || _sprite->_ink == kInkTypeAdd
			|| _sprite->_ink == kInkTypeAddPin || _sprite->_ink == kInkTypeSub
			|| _sprite->_ink == kInkTypeSubPin || _sprite->_ink == kInkTypeLight
			|| _sprite->_ink == kInkTypeBlend || _sprite->hasTintInk()) {
			Graphics::MacText *widget = ((TextCastMember *)_sprite->_cast)->getWidget();
			if (widget)
				pd.srfMask = widget->getCharBoxMask();
		} else if (_sprite->_ink == kInkTypeTransparent || _sprite->_ink == kInkTypeBackgndTrans
				|| _sprite->_ink == kInkTypeReverse || _sprite->_ink == kInkTypeGhost
				|| _sprite->_ink == kInkTypeMask || _sprite->_ink == kInkTypeDark) {
			Graphics::MacText *widget = ((TextCastMember *)_sprite->_cast)->getWidget();
			if (widget)
				pd.srfMask = widget->getGlyphMask();
		}
	}

	// The corners of push buttons are never drawn. These two inks have their own way to leave out pixels
	Graphics::MacButton *button = dynamic_cast<Graphics::MacButton *>(_widget);
	if (button && !pd.srfMask && _sprite->_ink != kInkTypeBackgndTrans && _sprite->_ink != kInkTypeMask)
		pd.srfMask = button->getOutlineMask();

	return pd;
}

Graphics::ManagedSurface *Channel::getSurface() {
	if (_widget) {
		return _widget->getSurface();
	} else {
		return nullptr;
	}
}

// 0 shows nothing of the picture, 255 all of it. Black is opaque, each channel on its own in 32 bits
static void convertMaskToLevels(Graphics::ManagedSurface *mask, const Common::Rect &rect, int depth) {
	for (int y = rect.top; y < rect.bottom; y++) {
		for (int x = rect.left; x < rect.right; x++) {
			const uint32 pixel = mask->getPixel(x, y);
			if (depth == 32) {
				byte r, g, b;
				mask->format.colorToRGB(pixel, r, g, b);
				mask->setPixel(x, y, mask->format.RGBToColor(255 - r, 255 - g, 255 - b));
			} else if (depth == 1) {
				mask->setPixel(x, y, pixel ? 255 : 0);
			} else {
				mask->setPixel(x, y, pixel * 255 / ((1 << depth) - 1));
			}
		}
	}
}

// Of the pixels in a row that become one, a smaller mask gets the lowest level on Windows,
// the highest on the Mac. In 32 bits it is the average.
static Graphics::Surface *scaleMaskLevels(const Graphics::ManagedSurface &mask, int w, int h, int depth) {
	const bool useLowest = g_director->getPlatform() == Common::kPlatformWindows;
	const int extra = depth < 8 && w < mask.w ? 1 : 0;	// Director looks at one pixel more
	Graphics::Surface *result = new Graphics::Surface();
	result->create(w, h, mask.format);

	for (int y = 0; y < h; y++) {
		const int srcY = y * mask.h / h;
		for (int x = 0; x < w; x++) {
			const int left = x * mask.w / w, right = MIN<int>(MAX(left + 1, (x + 1) * mask.w / w) + extra, mask.w);
			const uint count = right - left;
			uint sumR = 0, sumG = 0, sumB = 0;
			uint32 value = mask.getPixel(left, srcY);
			for (int srcX = left; srcX < right; srcX++) {
				const uint32 level = mask.getPixel(srcX, srcY);
				if (mask.format.bytesPerPixel == 1) {
					value = useLowest ? MIN(value, level) : MAX(value, level);
				} else {
					byte r, g, b;
					mask.format.colorToRGB(level, r, g, b);
					sumR += r;
					sumG += g;
					sumB += b;
				}
			}

			if (mask.format.bytesPerPixel > 1)
				value = mask.format.RGBToColor((sumR + count - 1) / count, (sumG + count - 1) / count, (sumB + count - 1) / count);
			result->setPixel(x, y, value);
		}
	}

	return result;
}

const Graphics::Surface *Channel::getMask(bool forceMatte) {
	const XtraWidget *xtraWidget = dynamic_cast<XtraWidget *>(_widget);
	if (xtraWidget && (xtraWidget->_mask || !xtraWidget->_usesInk))
		return xtraWidget->_mask ? &xtraWidget->_mask->rawSurface() : nullptr;

	if (_sprite->_cast && _sprite->_cast->_sourceType == kCastPicture)
		return nullptr;

	if (_sprite->_cast && _sprite->_cast->_type == kCastRichText) {
		delete _mask;
		_mask = ((RichTextCastMember *)_sprite->_cast)->createMask(this);
		return _mask ? &_mask->rawSurface() : nullptr;
	}

	if (!_sprite->isDistorted())
		return getUndistortedMask(getBbox(), forceMatte);

	// The size of the member, the quad stretches it
	Common::Rect bbox = _sprite->_cast->getBbox();
	bbox.translate(getPosition().x, getPosition().y);
	double quad[8];
	_sprite->getQuad(quad);
	const Graphics::Surface *mask = getUndistortedMask(bbox, forceMatte);
	const Common::Rect box = getBbox();

	// Other sprites ask for it again when they are drawn over this one
	const bool useFastQuads = g_director->getCurrentMovie()->_useFastQuads;
	if (!mask && _plainQuadMask && _isPlainFast == useFastQuads && _quadMask->w == box.width() && _quadMask->h == box.height() && !memcmp(_plainQuad, quad, sizeof(quad)))
		return &_quadMask->rawSurface();

	getQuadMask(mask, quad, box);
	_plainQuadMask = !mask;
	_isPlainFast = useFastQuads;
	memcpy(_plainQuad, quad, sizeof(quad));
	return &_quadMask->rawSurface();
}

const Graphics::Surface *Channel::getQuadMask(const Graphics::Surface *mask, const double *quad, const Common::Rect &bbox) {
	_plainQuadMask = false;
	delete _quadMask;
	_quadMask = new Graphics::ManagedSurface(bbox.width(), bbox.height(), mask ? mask->format : Graphics::PixelFormat::createFormatCLUT8());
	drawSurfaceQuad(mask, *_quadMask->surfacePtr(), quad, Common::Point(bbox.left, bbox.top), g_director->getCurrentMovie()->_useFastQuads);
	return &_quadMask->rawSurface();
}

const Graphics::Surface *Channel::getUndistortedMask(Common::Rect bbox, bool forceMatte) {
	if (!_sprite->_cast || _sprite->_spriteType == kTextSprite)
		return nullptr;

	const bool isBitmap = _sprite->_cast->_type == kCastBitmap;
	const bool needsMatte = isBitmap && getBitmapInk().matte;

	// shortcut: it also replaces the mask of the Mask ink, measure what Director does with both
	if (isBitmap && !forceMatte && ((BitmapCastMember *)_sprite->_cast)->usesAlpha())
		return ((BitmapCastMember *)_sprite->_cast)->getAlphaMask(bbox, _sprite->_ink == kInkTypeCopy);

	if (needsMatte || forceMatte) {
		// Mattes are only supported in bitmaps for now. Shapes don't need mattes,
		// as they already have all non-enclosed white pixels transparent.
		// Matte on text has a trivial enough effect to not worry about implementing.
		if (!isBitmap)
			return nullptr;

		BitmapCastMember *bitmap = (BitmapCastMember *)_sprite->_cast;

		// 1-bit images only have a matte when the ink asks for it
		if (bitmap->_bitsPerPixel == 1 && !needsMatte)
			return nullptr;

		return bitmap->getMatte(bbox);
	} else if (_sprite->_ink == kInkTypeMask) {
		// Without a usable mask the ink is a matte since Director 7
		const bool useMatte = isBitmap && g_director->getVersion() >= 700;
		const Graphics::Surface *noMask = useMatte ? ((BitmapCastMember *)_sprite->_cast)->getMatte(bbox) : nullptr;
		CastMemberID maskID(_sprite->_castId.member + 1, _sprite->_castId.castLib);

		// Several movies may play on the stage at the same time
		Movie *movie = _sprite->_movie ? _sprite->_movie : g_director->getCurrentMovie();
		CastMember *member = movie->getCastMember(maskID);

		if (member) {
			if (member->_type != kCastBitmap) {
				warning("Channel::getMask(): Requested cast mask %s, but type is %s, not bitmap", maskID.asString().c_str(), castType2str(member->_type));
				return noMask;
			}
			BitmapCastMember *bitmap = (BitmapCastMember *)member;
			const int depth = bitmap->_bitsPerPixel;

			// Deeper masks blend the picture. They came with Director 7, but not for older movies
			if (depth != 1 && (g_director->getVersion() < 700 || g_director->getCurrentMovie()->hasInkLimitations() || depth == 16)) {
				debugC(3, kDebugImages, "Channel::getMask(): Requested cast mask %s, but bitmap has %d bpp", maskID.asString().c_str(), depth);
				return noMask;
			}

			if (_mask) {
				delete _mask;
				_mask = nullptr;
			}
			if (bitmap->_picture) {
				Common::Rect place, picture, maskRect;
				if (_sprite->placeMask(place, picture, maskRect)) {
					_mask = new Graphics::ManagedSurface(bbox.width(), bbox.height());

					if (!maskRect.isEmpty()) {
						Graphics::Surface *scaled = scaleQuickDraw(bitmap->_picture->_surface, maskRect.width(), maskRect.height(), true);
						_mask->copyRectToSurface(*scaled, maskRect.left, maskRect.top, Common::Rect(maskRect.width(), maskRect.height()));
						scaled->free();
						delete scaled;
					}

					return &_mask->rawSurface();
				}

				// reposition channel bounding box, so origin is at registration offset
				Common::Point originPos = getPosition();
				bbox.translate(-originPos.x, -originPos.y);

				// the mask gets the size of the picture first, and is stretched together with it
				const Common::Rect stretchedRect(bbox.width(), bbox.height());
				if (isBitmap)
					bbox = _sprite->_cast->getBbox();

				// create new mask surface
				const Graphics::Surface &maskSurface = bitmap->_picture->_surface;
				_mask = new Graphics::ManagedSurface(bbox.width(), bbox.height(), maskSurface.format);

				// get the bounding box of the mask image (origin at registration offset)
				Common::Rect destRect = bitmap->getBbox();
				// get position of channel's registration offset (origin at top left)
				Common::Point channelRegOffset(-bbox.left, -bbox.top);
				// move destination rect to sit at the channel's registration offset
				destRect.translate(channelRegOffset.x, channelRegOffset.y);
				Common::Point destOrigin(destRect.left, destRect.top);
				// clip the destination rect so it is contained within the mask bounds
				destRect.clip(_mask->getBounds());
				// make a copy of the destination rect with the origin at the top left of the mask bitmap
				Common::Rect srcRect = destRect;
				srcRect.translate(-destOrigin.x, -destOrigin.y);
				debugC(8, kDebugImages, "Channel::getMask(): cast mask %s, orig %dx%d, dest %dx%d, crop %d,%d %dx%d",  maskID.asString().c_str(), bitmap->_picture->_surface.w, bitmap->_picture->_surface.h, bbox.width(), bbox.height(), destRect.left, destRect.top, destRect.width(), destRect.height());

				if (maskSurface.getPixels() && !srcRect.isEmpty())
					_mask->copyRectToSurface(maskSurface, destRect.left, destRect.top, srcRect);
				else if (bitmap->getBbox().isEmpty())	// Hides the sprite, some titles do that all the time
					debugC(3, kDebugImages, "Channel::getUndistortedMask(): The mask %s is empty", maskID.asString().c_str());
				else
					warning("Channel::getUndistortedMask(): Nothing of the mask %s covers the picture", maskID.asString().c_str());

				convertMaskToLevels(_mask, destRect, depth);

				if (!stretchedRect.isEmpty() && _mask->getBounds() != stretchedRect) {
					Graphics::Surface *stretched = depth == 1 ? _mask->rawSurface().scale(stretchedRect.width(), stretchedRect.height()) : scaleMaskLevels(*_mask, stretchedRect.width(), stretchedRect.height(), depth);
					_mask->copyFrom(*stretched);
					stretched->free();
					delete stretched;
				}

				return &_mask->rawSurface();
			} else {
				warning("Channel::getMask(): Requested cast mask %s, but no picture found", maskID.asString().c_str());
				return noMask;
			}
		} else {
			debugC(3, kDebugImages, "Channel::getMask(): Requested cast mask %s, but was not found", maskID.asString().c_str());
			return noMask;
		}
	}

	return nullptr;
}

// TODO: eliminate this function when we got the correct method to deal with sprite size
// since we didn't handle sprites very well for text cast members. thus we don't replace our text castmembers when only size changes
// for explicitly changing, we have isModified to check
bool hasTextCastMember(Sprite *sprite) {
	// VideoWorks fits texts into the sprite
	if (sprite && sprite->_cast && g_director->getVersion() >= 100)
		return sprite->_cast->_type == kCastText || sprite->_cast->_type == kCastButton;
	return false;
}

bool Channel::isDirty(Sprite *nextSprite) {
	// When a sprite is puppeted setTheSprite ensures that the dirty flag here is
	// set. Otherwise, we need to rerender when the position, bounding box, or
	// cast of the sprite changes.
	if (!nextSprite)
		return false;

	bool isDirtyFlag = _widgetDirty ||
		(_sprite->_cast && _sprite->_cast->isModified());

	if (_sprite && !_sprite->_puppet) {
		// When puppet is set, the overall dirty flag should be set when sprite is
		// modified. The same goes for each property which Lingo has set in D6+.
		auto isFree = [this](AutoPuppetProperty property) { return !_sprite->getAutoPuppet(property); };

		isDirtyFlag |= (isFree(kAPCast) && isFree(kAPPattern) && _sprite->getMemberOrPattern() != nextSprite->getMemberOrPattern()) ||
			(isFree(kAPInk) && _sprite->_ink != nextSprite->_ink) ||
			(isFree(kAPBackColor) && _sprite->_backColor != nextSprite->_backColor) ||
			(isFree(kAPForeColor) && _sprite->_foreColor != nextSprite->_foreColor) ||
			(isFree(kAPEditable) && _sprite->_editable != nextSprite->_editable) ||
			(isFree(kAPMoveable) && _sprite->_moveable != nextSprite->_moveable) ||
			(isFree(kAPBlend) && _sprite->_blendAmount != nextSprite->_blendAmount) ||
			(isFree(kAPThickness) && (_sprite->_thickness & (kTThickness | kTFlip)) != (nextSprite->_thickness & (kTThickness | kTFlip))) ||
			(isFree(kAPRotation) && _sprite->_angleRot != nextSprite->_angleRot) ||
			(isFree(kAPSkew) && _sprite->_angleSkew != nextSprite->_angleSkew) ||
			(_sprite->_hasQuad && isFree(kAPRotation));

		if (isFree(kAPLoc) && !_sprite->keepsPosition(nextSprite))
			isDirtyFlag |= _sprite->getPosition() != nextSprite->getPosition();
		if ((isStretched() && !hasTextCastMember(_sprite)) || _sprite->isQDShape())
			isDirtyFlag |= (isFree(kAPWidth) && _sprite->_width != nextSprite->_width) ||
				(isFree(kAPHeight) && _sprite->_height != nextSprite->_height);
	}

	return isDirtyFlag;
}

Common::Rect Channel::getBbox(bool unstretched) {
	Common::Rect bbox = _sprite->getBbox(unstretched);
	if (_score)
		bbox.translate(_score->_offset.x, _score->_offset.y);
	return bbox;
}

const Datum &Channel::getFilterList() {
	if (_filterList.type != ARRAY) {
		_filterList.type = ARRAY;
		_filterList.u.farr = new FArray;
		_filterList.u.farr->_isFilterList = true;
	}
	return _filterList;
}

Common::Rect Channel::getDrawRect() {
	Common::Rect rect = getBbox();
	if (hasFilters())
		rect = Common::Rect(rect.left + _filterGrowth.left, rect.top + _filterGrowth.top, rect.right + _filterGrowth.right, rect.bottom + _filterGrowth.bottom);
	return rect;
}

// Scripts change the filters in the list without the sprite. As in Director, the area does not
// grow then, only once the list or the sprite changes.
void Channel::updateFilters() {
	Common::String state;
	Common::Array<Datum> filters;
	const Common::Rect bbox = getBbox();
	Common::Rect rect = bbox;
	if (hasFilters()) {
		for (auto &it : _filterList.u.farr->arr) {
			if (const FilterObject *filter = LingoFilter::toFilter(it)) {
				state += filter->getState() + ";";
				filters.push_back(it);
				rect = filter->growRect(rect);
			}
		}
	}

	bool isChanged = filters.size() != _drawnFilters.size();
	for (uint i = 0; i < filters.size() && !isChanged; i++)
		isChanged = filters[i].u.obj != _drawnFilters[i].u.obj;
	if (_needsDraw || isChanged)
		_filterGrowth = Common::Rect(rect.left - bbox.left, rect.top - bbox.top, rect.right - bbox.right, rect.bottom - bbox.bottom);
	_drawnFilters = filters;
	if (state == _filterState)
		return;

	_filterState = state;
	setNeedsDraw();
	if (!state.empty() && hasSubChannels())
		warning("STUB: Channel::updateFilters(): The filters of film loops are not drawn");
}

// The filters get the picture of the sprite with its size and rotation on the stage, and what
// the matte or the alpha channel leaves of it. The result is drawn with the ink and the blend.
void Channel::drawFiltered(const Common::Rect &rect, Graphics::ManagedSurface *dst) {
	const Common::Rect bbox = getBbox(), area = getDrawRect();
	Common::Rect local(bbox.width(), bbox.height());
	if (local.isEmpty())
		return;

	const Graphics::PixelFormat &format = dst->format;
	DirectorPlotData pd = getPlotData();
	pd.dst = dst;

	const Graphics::Surface *mask = nullptr;
	Graphics::ManagedSurface shape[2];
	if (pd.ms) {
		// Where the background does not matter there is the shape
		for (int i = 0; i < 2; i++) {
			DirectorPlotData shapeData = getPlotData();

			shape[i].create(local.width(), local.height(), format);
			shape[i].fillRect(local, i ? pd.colorWhite : pd.colorBlack);
			shapeData.ink = kInkTypeCopy;
			shapeData.alpha = 0;
			shapeData.dst = &shape[i];
			shapeData.destRect = local;
			shapeData.inkBlitShape(local);
		}

		pd.srf = &shape[0];
		pd.sprite = kBitmapSprite;
	} else if (pd.srf) {
		mask = getMask();
	} else {
		return;
	}

	FilterImage image(area.width(), area.height());
	const int left = bbox.left - area.left, top = bbox.top - area.top;
	for (int y = 0; y < MIN<int>(local.bottom, pd.srf->h); y++) {
		for (int x = 0; x < MIN<int>(local.right, pd.srf->w); x++) {
			const uint32 pixel = pd.srf->getPixel(x, y);
			uint32 alpha = 255;
			if (pd.ms) {
				alpha = pixel == shape[1].getPixel(x, y) ? 255 : 0;
			} else if (pd.srfMask) {
				alpha = x < pd.srfMask->w && y < pd.srfMask->h && pd.srfMask->getPixel(x, y) ? 255 : 0;
			} else if (mask && x < mask->w && y < mask->h) {
				byte level = mask->getPixel(x, y), g, b;
				if (mask->format.bytesPerPixel != 1)
					mask->format.colorToRGB(mask->getPixel(x, y), level, g, b);
				alpha = pd.isMaskAlpha || pd.ink == kInkTypeMask ? level : level ? 255 : 0;
			}

			byte rgb[3];
			splitColor(pixel, rgb);
			image.at(left + x, image.h - 1 - top - y) = alpha << 24 | rgb[0] << 16 | rgb[1] << 8 | rgb[2];
		}
	}

	Common::Rect filtered(left, top, left + bbox.width(), top + bbox.height());
	for (auto &it : _filterList.u.farr->arr) {
		if (const FilterObject *filter = LingoFilter::toFilter(it)) {
			filter->apply(image, filtered);
			filtered = filter->growRect(filtered);
		}
	}

	Graphics::ManagedSurface picture(image.w, image.h, format), levels(image.w, image.h, Graphics::PixelFormat::createFormatCLUT8());
	for (int y = 0; y < image.h; y++) {
		for (int x = 0; x < image.w; x++) {
			const uint32 pixel = image.at(x, image.h - 1 - y);
			picture.setPixel(x, y, pd.findColor(pixel >> 16, pixel >> 8, pixel));
			levels.setPixel(x, y, pixel >> 24);
		}
	}

	pd.srf = &picture;
	pd.srfMask = nullptr;
	delete pd.ms;
	pd.ms = nullptr;
	pd.isMaskAlpha = true;
	pd.destRect = area.findIntersectingRect(rect);
	Common::Rect source = area;
	pd.inkBlitSurface(source, levels.surfacePtr());
}

bool Channel::isStretched() {
	return _sprite->_stretch;
}

bool Channel::isEmpty() {
	return (_sprite->_spriteType == kInactiveSprite);
}

bool Channel::isActiveText() {
	if (_sprite->_spriteType != kTextSprite)
		return false;

	if (_widget && _widget->hasAllFocus())
		return true;

	return false;
}

static bool isInQuad(const double *quad, const Common::Point &pos) {
	bool result = false;
	for (int i = 0; i < 4; i++) {
		const double *from = quad + i * 2, *to = quad + (i + 1) % 4 * 2;
		if ((from[1] > pos.y) != (to[1] > pos.y) && pos.x < from[0] + (to[0] - from[0]) * (pos.y - from[1]) / (to[1] - from[1]))
			result = !result;
	}
	return result;
}

CollisionTest Channel::isMouseIn(const Common::Point &pos) {
	if (!_visible)
		return kCollisionNo;

	// A sprite that was moved is still found at the old place until it is drawn
	const Common::Rect bbox = _drawnEmpty ? getBbox() : _drawnBbox;

	bool isInside = false;
	if (_sprite->_cast && bbox.contains(pos) && _sprite->_cast->getMouseTest(this, pos, isInside))
		return isInside ? kCollisionYes : kCollisionNo;

	const XtraWidget *xtraWidget = dynamic_cast<XtraWidget *>(_widget);
	if (!_drawnEmpty && xtraWidget && xtraWidget->_isShape && xtraWidget->_mask && bbox == _drawnBbox && bbox.contains(pos)) {
		const Common::Point point(pos.x - bbox.left, pos.y - bbox.top);
		if (point.x < xtraWidget->_mask->w && point.y < xtraWidget->_mask->h)
			return xtraWidget->_mask->getPixel(point.x, point.y) ? kCollisionYes : kCollisionNo;
	}

	if (!_drawnEmpty && _drawnDistorted && _sprite->_cast && (_sprite->_cast->_type == kCastBitmap || _sprite->_cast->canBeTurned())) {
		// The outline counts, even where a folded quad is not drawn
		if (!bbox.contains(pos) || !isInQuad(_drawnQuad, pos))
			return kCollisionNo;
		if (_sprite->_ink != kInkTypeMatte || _sprite->_cast->_type != kCastBitmap)
			return kCollisionYes;

		return getDrawnQuadMask(true)->getPixel(pos.x - bbox.left, pos.y - bbox.top) ? kCollisionYes : kCollisionNo;
	} else if (_sprite->_cast) {
		return _sprite->_cast->isWithin(bbox, pos, _sprite->_ink);
	} else if (!bbox.contains(pos)) {
		return kCollisionNo;
	}

	return kCollisionYes;
}

// A text which was changed since then has its new size, still at the old place
Common::Rect Channel::getDrawnBbox() {
	CastMember *cast = _sprite->_cast;
	if (_drawnEmpty || !cast || !cast->isTextMember() || (!cast->isModified() && !_sprite->_hasTextDims))
		return _drawnBbox;
	Common::Rect bbox = getBbox();
	if (_sprite->_hasTextDims)	// Of the old text
		bbox.bottom += cast->_initialRect.height() - _sprite->_textMemberHeight;
	return Common::Rect(_drawnBbox.left, _drawnBbox.top, _drawnBbox.left + bbox.width(), _drawnBbox.top + bbox.height());
}

void Channel::updateDrawnBbox() {
	_drawnType = _sprite->_cast ? _sprite->_cast->_type : kCastTypeNull;
	_drawnInk = _sprite->_ink;

	// It stays when the sprite is gone
	if (!isEmpty() && (_sprite->_cast || _sprite->isQDShape())) {
		Common::Rect dims(_sprite->_width, _sprite->_height);
		if (!_sprite->_cast)
			dims = Common::Rect();
		else if (_sprite->_stretch && _sprite->_cast->_type != kCastShape)
			dims = _sprite->_cast->getInitialRect();

		_drawnSize = Common::Point(dims.width(), dims.height());
	}

	_drawnEmpty = (!_sprite->_cast && !_sprite->isQDShape()) || (g_director->getVersion() < 500 && isEmpty());

	if (!_drawnEmpty) {
		_drawnBbox = _rollOverBbox = getBbox();
		_drawnDistorted = _sprite->isDistorted();
		_sprite->getQuad(_drawnQuad);
	} else if (g_director->getVersion() < 500 && !isEmpty())
		// Up to D4 rollOver keeps the place only if the type of the sprite is 0 too
		_rollOverBbox = Common::Rect();
}

// Only for bitmaps
const Graphics::Surface *Channel::getDrawnQuadMask(bool useMatte) {
	BitmapCastMember *bitmap = (BitmapCastMember *)_sprite->_cast;
	return getQuadMask(useMatte ? bitmap->getMatte(bitmap->getInitialRect()) : nullptr, _drawnQuad, _drawnBbox);
}

// Where the sprite was drawn last
const Graphics::Surface *Channel::getDrawnMatte() {
	if (!_sprite->_cast || _sprite->_cast->_type != kCastBitmap)
		return nullptr;
	return _drawnDistorted ? getDrawnQuadMask(true) : ((BitmapCastMember *)_sprite->_cast)->getMatte(_drawnBbox);
}

bool Channel::isMatteIntersect(Channel *channel) {
	Common::Rect myBbox = _drawnBbox;
	Common::Rect yourBbox = channel->_drawnBbox;
	Common::Rect intersectRect = myBbox.findIntersectingRect(yourBbox);

	if (intersectRect.isEmpty())
		return false;
	const Graphics::Surface *myMatte = getDrawnMatte();
	const Graphics::Surface *yourMatte = channel->getDrawnMatte();


	if (myMatte && yourMatte) {
		for (int i = intersectRect.top; i < intersectRect.bottom; i++) {
			const byte *my = (const byte *)myMatte->getBasePtr(intersectRect.left - myBbox.left, i - myBbox.top);
			const byte *your = (const byte *)yourMatte->getBasePtr(intersectRect.left - yourBbox.left, i - yourBbox.top);

			for (int j = intersectRect.left; j < intersectRect.right; j++, my++, your++)
				if (*my && *your)
					return true;
		}
	}

	return false;
}

bool Channel::isMatteBoxIntersect(Channel *channel) {
	Common::Rect myBbox = _drawnBbox;
	Common::Rect yourBbox = channel->_drawnBbox;
	Common::Rect intersectRect = myBbox.findIntersectingRect(yourBbox);

	if (intersectRect.isEmpty())
		return false;
	const Graphics::Surface *myMatte = getDrawnMatte();


	if (myMatte) {
		for (int i = intersectRect.top; i < intersectRect.bottom; i++) {
			const byte *my = (const byte *)myMatte->getBasePtr(intersectRect.left - myBbox.left, i - myBbox.top);

			for (int j = intersectRect.left; j < intersectRect.right; j++, my++)
				if (*my)
					return true;
		}
	}

	return false;
}


// this contains channel. i.e. myBox contain yourBox
bool Channel::isMatteWithin(Channel *channel) {
	Common::Rect myBbox = _drawnBbox;
	Common::Rect yourBbox = channel->_drawnBbox;
	Common::Rect intersectRect = myBbox.findIntersectingRect(yourBbox);

	if (!myBbox.contains(yourBbox))
		return false;
	const Graphics::Surface *myMatte = getDrawnMatte();
	const Graphics::Surface *yourMatte = channel->getDrawnMatte();


	if (myMatte && yourMatte) {
		for (int i = intersectRect.top; i < intersectRect.bottom; i++) {
			const byte *my = (const byte *)myMatte->getBasePtr(intersectRect.left - myBbox.left, i - myBbox.top);
			const byte *your = (const byte *)yourMatte->getBasePtr(intersectRect.left - yourBbox.left, i - yourBbox.top);

			for (int j = intersectRect.left; j < intersectRect.right; j++, my++, your++)
				if (!*my && *your)
					return false;
		}

		return true;
	}

	return false;
}

bool Channel::isActiveVideo() {
	if (_sprite && (!_sprite->_cast || _sprite->_cast->_type != kCastDigitalVideo))
		return false;

	return true;
}

void Channel::updateVideoTime() {
	if (isActiveVideo())
		_movieTime = ((DigitalVideoCastMember *)_sprite->_cast)->getMovieCurrentTime();
}

bool Channel::isDirectToStage() {
	return _sprite->_cast && _sprite->_cast->isDirectToStage();
}

// The size stored in the member can be outdated, the one of the file is only known after loading it
static void updateVideoSize(Sprite *sprite) {
	if (sprite->_stretch)
		return;
	((DigitalVideoCastMember *)sprite->_cast)->getSpriteSize(sprite->_width, sprite->_height);
}

void Channel::setCast(CastMemberID memberID) {
	// Of a shape without a member this is the pattern. Director 4 leaves it at that, since D5 the sprite
	// shows the member if there is one with this number.
	if (_sprite->isQDShape()) {
		if (g_director->getVersion() < 500 || !g_director->getCurrentMovie()->getCastMember(memberID)) {
			_sprite->_pattern = MAX(memberID.member, 0);
			_sprite->setAutoPuppet(kAPCast, true);
			setDirty();
			return;
		}

		_sprite->setType(kCastMemberSprite);
	}

	_drawnBbox = getDrawnBbox();

	// release previous widget
	if (_sprite->_cast)
		_sprite->_cast->releaseWidget();

	bool hasChanged = _sprite->_castId != memberID;
	if (hasChanged || !_sprite->_cast)	// Or another member has replaced it
		_xtraState.reset();

	// Since D7, a sprite made in an empty channel is black on white, unless
	// a color has been set before. Until then both colors are white. Of an RGB
	// foreColor only the first byte counts: green becomes yellow.
	if (g_director->getVersion() >= 700 && !_sprite->_castId.member && _sprite->_spriteType == kInactiveSprite &&
			!_sprite->_fgColorR && !_sprite->_bgColorR && !(_sprite->_colorcode & kBackColorIsRGB) && g_director->getCurrentMovie()->getCastMember(memberID)) {
		_sprite->_fgColorR = 255;
		_sprite->updateForeColor();
	}

	// Replace the cast member in the sprite.
	// Only change the dimensions if the "stretch" flag is set,
	// indicating that the sprite has already been warped away from cast
	// dimensions. In puppet mode Lingo can first change the
	// dimensions of the sprite, -then- change the cast ID, and expect
	// those custom dimensions to stick around.
	const bool wasEmpty = !_sprite->_castId.member;
	const bool keepsSetDims = !_sprite->_stretch && !(_score && _score->isRecording());
	if (keepsSetDims)
		_sprite->restoreSetDims();
	const Common::Rect setDims(_sprite->_width, _sprite->_height);
	_sprite->setCast(memberID, !_sprite->_stretch);

	// The size in the score stays, it returns with the stretch
	if (keepsSetDims && _sprite->_cast && _sprite->_cast->_type != kCastShape && _sprite->_cast->_type != kCastText) {
		_sprite->_setDims = setDims;
		_sprite->_hasSetDims = true;
	}

	// Until D6 a sprite recorded into an empty channel is black on white and at the place of the last one
	if (wasEmpty && _sprite->_castId.member && _score && _score->isRecording() && g_director->getVersion() < 700) {
		if (_sprite->getPosition() == Common::Point())
			_sprite->setPosition(_lastPosition.x, _lastPosition.y);
		if (_sprite->_foreColor == g_director->_wm->_colorWhite && _sprite->_backColor == g_director->_wm->_colorWhite)
			_sprite->_foreColor = g_director->_wm->_colorBlack;
	}

	// Duplicate of the special cases in setClean.
	// Maybe it makes sense to force setClean to use setCast instead?
	if (hasChanged && _sprite->_cast) {
		if (_sprite->_cast->_type == kCastDigitalVideo) {
			DigitalVideoCastMember *dv = (DigitalVideoCastMember *)_sprite->_cast;
			if (dv->loadVideoFromCast()) {
				updateVideoSize(_sprite);
				dv->setVolume(255);
				_movieTime = 0;

				// The times of the video before do not apply to this one
				_startTime = 0;
				_stopTime = 0;

				dv->setChannel(this);
				dv->startVideo();
			}
		} else if (_sprite->_cast->_type == kCastFilmLoop ||
					_sprite->_cast->_type == kCastMovie) {
			// brand new film loop, reset the frame counter.
			_filmLoopFrame = 1;
		}
	}

	replaceWidget();
	updateTextCast();	// The size of a text comes from the member

	// Based on Director in a Nutshell, page 15
	_sprite->setAutoPuppet(kAPCast, true);
	setNeedsDraw();
}

// The type of a sprite is never auto-puppeted. If the score has nothing in this
// channel, a sprite made by Lingo is gone as soon as the score starts over,
// unless it is a real puppet.
void Channel::clearAutoPuppet(Sprite *nextSprite) {
	if (!_sprite->_autoPuppet || _sprite->_puppet || !nextSprite ||
			nextSprite->_spriteType != kInactiveSprite || nextSprite->_castId.member)
		return;

	// D7+ keeps the properties which have been set
	if (g_director->getVersion() < 700)
		_sprite->_autoPuppet = 0;
	else if (isEmpty())
		return;

	// The score did not change here, so take all of it
	const uint32 copyBackMask = nextSprite->_copyBackMask;
	nextSprite->_copyBackMask = static_cast<uint32>(kSCBNoMask);
	replaceSprite(nextSprite);
	nextSprite->_copyBackMask = copyBackMask;
	setDirty();
}

// What Lingo has set lasts until the span of the sprite in the score ends or,
// in an empty channel, until one begins or the score starts over. The score
// does not change it before.
void Channel::endAutoPuppet(const Sprite *nextSprite, int frameNum, bool startsOver) {
	if (!_sprite->_autoPuppet)
		return;

	const SpriteInfo &span = _sprite->_spriteInfo;
	if (span.startFrame > 0 ? frameNum < span.startFrame || frameNum > span.endFrame :
			!_sprite->_puppet && ((startsOver && g_director->getVersion() < 700) || nextSprite->_spriteInfo.startFrame > 0)) {
		// Director 6 keeps the place as long as the sprite is moveable
		const bool keepsLoc = g_director->getVersion() < 700 && _sprite->_moveable && nextSprite->_moveable && _sprite->getAutoPuppet(kAPLoc);
		_sprite->_autoPuppet = 0;
		_sprite->setAutoPuppet(kAPLoc, keepsLoc);
		setDirty();
	}
}

void Channel::replaceSpan(Sprite *nextSprite) {
	// A list which Lingo gave to a sprite without a span stays
	if (g_director->getVersion() >= 600 && (_scriptInstanceList.isVoid() || nextSprite->_spriteInfo.startFrame > 0)) {
		_startFrame = nextSprite->_spriteInfo.startFrame;
		_endFrame = nextSprite->_spriteInfo.endFrame;
	}
}

void Channel::setClean(Sprite *nextSprite, bool partial) {
	if (!nextSprite)
		return;

	CastMemberID previousCastId(0, 0);
	bool replace = isDirty(nextSprite);

	// for dirty situation that we need to replace widget.
	// if cast are modified, then we need to replace it
	// if cast size are changed, and we may need to replace it, because we may having the scaled bitmap castmember
	// other situation, e.g. position changing, we will let channel to handle it. So we don't have to replace widget
	bool dimsChanged = !hasTextCastMember(_sprite) && (_sprite->_width != nextSprite->_width || _sprite->_height != nextSprite->_height);

	// if spriteType is changing, then we may need to re-create the widget since spriteType will guide when we creating widget
	bool spriteTypeChanged = _sprite->_spriteType != nextSprite->_spriteType;
	const bool wasDistorted = _sprite->isDistorted();

	if (nextSprite) {
		// for the non-puppet QDShape, since we won't use isDirty to check whether the QDShape is changed.
		// so we may always keep the sprite info because we need it to draw QDShape.
		if (_sprite->_puppet || (!nextSprite->isQDShape() && partial)) {
			// Updating scripts, etc. does not require a full re-render
			_sprite->_scriptId = nextSprite->_scriptId;
			_sprite->replaceSpan(nextSprite);
			replaceSpan(nextSprite);
		} else {
			previousCastId = _sprite->_castId;
			replaceSprite(nextSprite);
		}

		_sprite->updateOwnPosition();
	}

	// FIXME: organize the logic here.
	// for the dirty puppet sprites, we will always replaceWidget since previousCastId is 0, but we shouldn't replace the widget of there are only position changing
	// e.g. we won't want a puppet editable text sprite changing because that will cause the loss of text.
	if (replace) {
		replaceWidget(previousCastId, dimsChanged || spriteTypeChanged || wasDistorted || _sprite->isDistorted());
	}

	// The first widget of a video has the size of the score, the real one is known since the file was opened
	if (_widget && _sprite->_cast && _sprite->_cast->_type == kCastDigitalVideo) {
		const Common::Rect bbox = getBbox(true);
		if (_widget->_dims.width() != bbox.width() || _widget->_dims.height() != bbox.height())
			replaceWidget(CastMemberID(), true);
	}

	updateTextCast();
	updateGlobalAttr();

	// reset the stop time when we are not playing video
	if (_stopTime && (!_sprite->_cast || (_sprite->_cast && _sprite->_cast->_type != kCastDigitalVideo)))
		_stopTime = 0;

	_widgetDirty = false;
}

void Channel::setStretch(bool enabled) {
	// Until Director 6.5 the flag also changes the look, see getBitmapInk()
	if (enabled && !_sprite->_stretch) {
		_sprite->restoreSetDims();
		setDirty();
	}

	if (!enabled) {
		// when the stretch flag is manually disabled,
		// revert whatever dimensions the sprite has to
		// the default in the cast
		setDirty();

		if (_sprite->_cast && !_sprite->_hasTextDims) {
			const bool hasSetDims = _sprite->_stretch || _sprite->_hasSetDims;
			const Common::Rect setDims = _sprite->_stretch ? Common::Rect(_sprite->_width, _sprite->_height) : _sprite->_setDims;
			Common::Rect bbox = _sprite->_cast->getBbox();
			_sprite->setWidth(bbox.width());
			_sprite->setHeight(bbox.height());
			_sprite->_setDims = setDims;
			_sprite->_hasSetDims = hasSetDims;
		}
	}
	_sprite->_stretch = enabled;
}

// The sprite gets the size of its text. In Director 1 and 2 the size of the widget is fixed, but it still comes from the text
static bool isSizedByText(CastMember *member, Graphics::MacText *text) {
	return !text->getFixDims() || (g_director->getVersion() < 300 && member->getCast()->_version >= kFileVer100);
}

// this is used to for setting and updating text castmember
// e.g. set editable, update dims for auto expanding
void Channel::updateTextCast() {
	if (!_sprite->_cast || _sprite->_cast->_type != kCastText)
		return;

	setEditable(_sprite->getEditable());

	if (_widget) {
		Graphics::MacText *textWidget = (Graphics::MacText *)_widget;

		// if we got auto expand text, then we update dims to sprite. From D4 on the size of
		// other fields also comes from the cast member
		if (g_director->getVersion() >= 400) {
			const Common::Rect dims(_widget->_dims.width(), _widget->_dims.height());
			if (!_sprite->_hasTextDims || _sprite->_textDims != dims) {
				_sprite->_textDims = dims;
				_sprite->_hasTextDims = true;
				setDirty();
			}

			_sprite->_textMemberHeight = _sprite->_cast->_initialRect.height();
		} else if (isSizedByText(_sprite->_cast, textWidget) && (_sprite->_width != _widget->_dims.width() || _sprite->_height != _widget->_dims.height())) {
			_sprite->_width = _widget->_dims.width();
			_sprite->_height = _widget->_dims.height();
			setDirty();
		}
	}
}

bool Channel::getEditable() {
	if (_sprite->_cast && _sprite->_cast->_type == kCastText) {
		if (_widget && (Graphics::MacText *)_widget->isEditable()) {
			return true;
		}
	}
	return false;
}

void Channel::setEditable(bool editable) {
	if (_sprite->_cast && _sprite->_cast->_type == kCastText) {
		// if the sprite is editable, then we refresh the selEnd and setStart
		if (_widget) {
			((Graphics::MacText *)_widget)->setEditable(editable);
			// we only set the first editable text member in score active
			if (editable) {
				Graphics::MacWidget *activewidget = g_director->_wm->getActiveWidget();
				if (activewidget == nullptr || !activewidget->isEditable())
					g_director->_wm->setActiveWidget(_widget);
			}
		}
	}
}

// we may optimize this by only update those attributes when we are changing them
// but not to pass them to widgets every time
void Channel::updateGlobalAttr() {
	if (!_sprite->_cast)
		return;

	// update text info, including selEnd and selStart
	if (_sprite->_cast->_type == kCastText && _sprite->_editable && _widget)
		((Graphics::MacText *)_widget)->setSelRange(g_director->getCurrentMovie()->_selStart, g_director->getCurrentMovie()->_selEnd);

	// update button info, including checkBoxType
	if ((_sprite->_cast->_type == kCastButton || isButtonSprite(_sprite->_spriteType)) && _widget) {
		((Graphics::MacButton *)_widget)->setCheckBoxType(g_director->getCurrentMovie()->_checkBoxType);
		((Graphics::MacButton *)_widget)->setCheckBoxAccess(g_director->getCurrentMovie()->_checkBoxAccess);
	}
}

DigitalVideoCastMember *Channel::getControlBar(Common::Rect &bar) {
	if (!_visible || !_sprite || !_sprite->_cast || _sprite->_cast->_type != kCastDigitalVideo)
		return nullptr;

	DigitalVideoCastMember *video = (DigitalVideoCastMember *)_sprite->_cast;
	if (!video->hasControlBar())
		return nullptr;
	bar = video->getControlBarRect(getBbox());
	return video;
}

void Channel::startVideo(Sprite *sprite) {
	if (!sprite || !sprite->_cast || sprite->_cast->_type != kCastDigitalVideo)
		return;

	DigitalVideoCastMember *video = (DigitalVideoCastMember *)sprite->_cast;
	if (video->loadVideoFromCast()) {
		updateVideoSize(sprite);

		// shortcut: the preferred volume of the file is not read, all known ones have 255
		video->setVolume(255);
		_movieTime = 0;
		_movieRate = 1.0;
		video->setChannel(this);
		_startTime = 0;

		_stopTime = video->getMovieTotalTime();
		video->rewindVideo();
		video->startVideo();
	}
}

void Channel::replaceSprite(Sprite *nextSprite) {
	if (!nextSprite)
		return;

	bool hasWidget = _sprite->_cast && _widget;
	// release the widget, because we may having the new one
	if (_sprite->_cast && !canKeepWidget(_sprite, nextSprite)) {
		_sprite->_cast->releaseWidget();
		hasWidget = false;
	}
	int16 width = _sprite->_width;
	int16 height = _sprite->_height;

	if (!(_sprite->_puppet || _sprite->getAutoPuppet(kAPCast)) && (_sprite->_castId != nextSprite->_castId)) {
		// if there's a video in the old sprite that's different, stop it before we continue
		if (_sprite->_cast && _sprite->_cast->_type == kCastDigitalVideo) {
			((DigitalVideoCastMember *)_sprite->_cast)->stopVideo();
			((DigitalVideoCastMember *)_sprite->_cast)->seekMovie(0);
			((DigitalVideoCastMember *)_sprite->_cast)->setChannel(nullptr);
		}
		// if there's a video in the new sprite that's different, start it before we continue
		startVideo(nextSprite);

		// if there's a brand new film loop in the new sprite, reset the frame counter
		if (nextSprite->_cast && nextSprite->_cast->_type == kCastFilmLoop) {
			_filmLoopFrame = 1;
		}
	}

	if (_startFrame != nextSprite->_spriteInfo.startFrame)
		_filterList = Datum();
	const CastMemberID oldCastId = _sprite->_castId;
	if (_sprite->_castId.member && !nextSprite->_castId.member)
		_lastPosition = _sprite->getPosition();

	_sprite->replaceFrom(nextSprite);

	// The member may be the one of a script, which stays
	if (_startFrame != nextSprite->_spriteInfo.startFrame || _sprite->_castId != oldCastId) {
		_xtraData = Datum();
		_xtraState.reset();
		if (_sprite->_cast)
			_sprite->_cast->startSprite(this);
	}

	// TODO: auto expand text size is meaning less for us, not all text
	// since we are using initialRect for the text cast member now, then the sprite size is meaning less for us.
	// thus, we keep the _sprite size here
	if (hasTextCastMember(_sprite) && hasWidget && g_director->getVersion() < 400) {
		_sprite->_width = width;
		_sprite->_height = height;
	}

	replaceSpan(nextSprite);
}

const Common::Array<Datum> &Channel::getScriptInstances() const {
	static const Common::Array<Datum> none;
	return _scriptInstanceList.type == ARRAY ? _scriptInstanceList.u.farr->arr : none;
}

bool Channel::hasMouseBehavior(bool isRollover) const {
	if (_isImpliedActive && _visible)
		return true;

	if (_scriptInstanceList.isVoid()) {
		for (auto &it : _sprite->_behaviors)
			if (Sprite::hasMouseHandler(_sprite->_movie->getScriptContext(kScoreScript, it.memberID), isRollover))
				return true;
	}

	for (auto &it : getScriptInstances())
		if (it.type == OBJECT && it.u.obj->getObjType() == kScriptObj && Sprite::hasMouseHandler(static_cast<ScriptContext *>(it.u.obj), isRollover))
			return true;

	return false;
}

void Channel::setScriptInstances(const Datum &list) {
	_scriptInstanceList = list;
	_isImpliedActive = g_director->getVersion() >= 700 && !getScriptInstances().empty();
	if (_startFrame <= 0)
		_startFrame = 1;
	if (_endFrame < _startFrame)
		_endFrame = 0x7fff;
}

// The quad set by Lingo is only for puppets
void Channel::clearQuad() {
	if (!_sprite->_hasQuad)
		return;

	_sprite->_hasQuad = false;
	replaceWidget();
	setNeedsDraw();
}

void Channel::setDirty() {
	_widgetDirty = true;
	_isDirtyDrawn = false;
}

Common::Point Channel::constrainPosition(const Common::Point &pos) const {
	if (_constraint == 0 || !_score || _constraint >= _score->_channels.size())
		return pos;

	const Common::Rect &bbox = _score->_channels[_constraint]->_drawnBbox;
	return Common::Point(CLIP(pos.x, bbox.left, bbox.right), CLIP(pos.y, bbox.top, bbox.bottom));
}

void Channel::setLocZ(int locZ) {
	if (locZ == _priority)
		return;
	_priority = locZ;
	if (_widget)
		_widget->_priority = locZ;
	setNeedsDraw();
}

void Channel::setPosition(int x, int y) {
	_sprite->setPosition(x, y);
	// Update the dimensons on the widget
	if (_widget) {
		Common::Rect dims = _widget->getDimensions();
		dims.translate(x - dims.left, y - dims.top);
		_widget->setDimensions(dims);
	}
}

bool Channel::hasOldShape() const {
	const XtraWidget *xtraWidget = dynamic_cast<XtraWidget *>(_widget);
	return _widgetDirty && xtraWidget && xtraWidget->_isShape;
}

// here is the place for deciding whether the widget can be keep or not
// here's the definition, we first need to have widgets to keep, and the cast is not modified(modified means we need to re-create the widget)
// and the castId should be same while castId should not be zero
bool Channel::canKeepWidget(CastMemberID castId) {
	if (hasOldShape())
		return false;

	if (_widget && _sprite && _sprite->_cast && !_sprite->_cast->isModified() && castId.member && castId == _sprite->_castId) {
		return true;
	}
	return false;
}

bool Channel::canKeepWidget(Sprite *currentSprite, Sprite *nextSprite) {
	if (_widget && currentSprite && currentSprite->_cast && nextSprite && nextSprite->_cast && !currentSprite->_cast->isModified() && currentSprite->_castId == nextSprite->_castId && currentSprite->_castId.member) {
		return true;
	}
	return false;
}

// currently, when we are setting hilite, we delete the widget and the re-create it
// so we may optimize this if this operation takes much time
void Channel::replaceWidget(CastMemberID previousCastId, bool force) {
	// An embedded movie is composited via getSubChannels(); its own channels
	// must not create widgets, or the shared window would draw them at the
	// embedded movie's native position.
	if (_score && _score->getMovie() && _score->getMovie()->_isEmbedded && !_score->getMovie()->_isClip) {
		if (_widget) {
			delete _widget;
			_widget = nullptr;
		}
		return;
	}

	// if the castmember is the same, and we are not modifying anything which cannot be handle by channel. Then we don't replace the widget
	if (!force && canKeepWidget(previousCastId)) {
		debug(5, "Channel::replaceWidget(): skip deleting %s", _sprite->_castId.asString().c_str());
		return;
	}

	int cursor = -1;
	if (_widget) {
		// The cursor stays where it is when a script changes the text, only Director 5 and 6 select everything
		const int version = g_director->getVersion();
		if ((version < 500 || version >= 700 || _isTyped) && _sprite && _sprite->_castId == previousCastId && _widget->isEditable())
			if (Graphics::MacText *text = dynamic_cast<Graphics::MacText *>(_widget))
				cursor = text->getCursorIndex();

		delete _widget;
		_widget = nullptr;
	}

	_isTyped = false;

	if (_sprite && _sprite->_cast) {
		// use sprite type to guide us how to draw the cast
		// if the type don't match, then we will set it as transparent. i.e. don't create widget
		if (!_sprite->checkSpriteType())
			return;

		if (_sprite->_cast->needsReload()) {
			_sprite->_cast->load();
		}
		// always use the unstretched dims.
		// because only the stretched sprite will have different channel size and sprite size
		// we need the original image to scale the sprite.
		// for the scaled bitmap castmember, it has scaled dims on sprite size, so we don't have to worry about it.
		Common::Rect bbox(getBbox(true));
		_sprite->_cast->setModified(false);

		_widget = _sprite->_cast->createWidget(bbox, this, _sprite->_spriteType);
		if (_widget) {
			_widget->_priority = _priority;
			if (cursor != -1 && _sprite->_cast->_type == kCastText && _widget->_active)
				((Graphics::MacText *)_widget)->setCursorIndex(cursor);
			_widget->draw();

			updateWidgetDims();
		}
	}
}

// The sprite gets the size of its text or button
void Channel::updateWidgetDims() {
	const bool isText = _sprite->_cast->_type == kCastText;
	if (g_director->getVersion() >= 400 && (isText || _sprite->_cast->_type == kCastButton)) {
		_sprite->_textDims = Common::Rect(_widget->_dims.width(), _widget->_dims.height());
		_sprite->_hasTextDims = true;
		_sprite->_textMemberHeight = _sprite->_cast->_initialRect.height();
	} else if (_sprite->_cast->_type == kCastButton || (g_director->getVersion() >= 100 && isButtonSprite(_sprite->_spriteType)) ||
			(isText && isSizedByText(_sprite->_cast, (Graphics::MacText *)_widget))) {
		// Below Director 4 text members become buttons by the type of the sprite
		// Fixed text would re-add its shadow chrome each rebuild and creep larger.
		_sprite->_width = _widget->_dims.width();
		_sprite->_height = _widget->_dims.height();
	}
}

// Whether the sprite looks different although its member is the same
bool Channel::needsNewWidget() {
	// A quad set by Lingo ends when the member gets another type
	if (_sprite->_hasQuad && _sprite->_cast && _sprite->_cast->_type != _drawnType) {
		_sprite->_hasQuad = false;
		return true;
	}

	// Text is drawn differently for some inks
	if (_widget && _sprite->_cast && _sprite->_cast->_type == kCastRichText)
		return RichTextCastMember::isTransparent(_sprite->_ink) != RichTextCastMember::isTransparent(_drawnInk);

	// The patterns of a picture stay where they are when it moves
	if (_widget && _sprite->_cast && _sprite->_cast->_sourceType == kCastPicture) {
		const Common::Rect bbox = getBbox(true);
		return ((bbox.left ^ _widget->_dims.left) | (bbox.top ^ _widget->_dims.top)) & 7;
	}

	const XtraWidget *xtraWidget = dynamic_cast<XtraWidget *>(_widget);
	return xtraWidget && xtraWidget->_ink >= 0 && xtraWidget->_ink != _sprite->_ink;
}

bool Channel::updateWidget() {
	if (_sprite->_cast && (_sprite->_cast->_type == kCastDigitalVideo) && _sprite->_cast->isModified()) {
		replaceWidget();
		return true;
	}

	if (needsNewWidget()) {
		replaceWidget();
		return true;
	}

	if (_sprite->_cast && (_sprite->_cast->_type == kCastText) && _sprite->getEditable()) {
		if (_widget && _widget->_active) {
			// small hack: update the castID/scriptID used for keyDown events.
			// typing happens at the WM level, and this is one of the few places we can intercept it
			Movie *movie = g_director->getCurrentMovie();
			movie->_currentKeyDownCastID = _sprite->_castId;
			movie->_currentKeyDownSpriteScriptID = _sprite->_scriptId;
		}
	}

	if (_widget && _widget->needsRedraw()) {
		if (_sprite->isButton())
			updateGlobalAttr();

		if (_sprite->_cast) {
			const bool wasModified = _sprite->_cast->isModified();
			_sprite->_cast->updateFromWidget(_widget, _sprite->_editable);
			if (!wasModified && _sprite->_cast->isModified())
				_isTyped = true;
		}
		_widget->draw();

		// A field grows with the typed text
		if (_sprite->_cast && _sprite->_cast->_type == kCastText)
			updateWidgetDims();
		return true;
	}
	return false;
}

bool Channel::isShowing(const CastMember *member) const {
	return _visible && _sprite->_cast == member && _lastRenderedCastId == _sprite->_castId && !_lastRenderedBbox.isEmpty();
}

bool Channel::isTrail() {
	return _sprite->_trails;
}

// The characters begin one pixel further left for the mouse before Director 7
static int getMouseTextX(int x) {
	return g_director->getVersion() < 700 ? x + 1 : x;
}

int Channel::getMouseChar(int x, int y) {
	if (_sprite->_spriteType != kTextSprite)
		return -1;

	if (!_widget) {
		warning("Channel::getMouseChar getting mouse char on a non-existing widget");
		return -1;
	}

	return ((Graphics::MacText *)_widget)->getMouseChar(getMouseTextX(x), y);
}

int Channel::getMouseWord(int x, int y) {
	if (_sprite->_spriteType != kTextSprite)
		return -1;

	if (!_widget) {
		warning("Channel::getMouseWord getting mouse word on a non-existing widget");
		return -1;
	}

	return ((Graphics::MacText *)_widget)->getMouseWord(getMouseTextX(x), y);
}

int Channel::getMouseItem(int x, int y) {
	if (_sprite->_spriteType != kTextSprite)
		return -1;

	if (!_widget) {
		warning("Channel::getMouseItem getting mouse item on a non-existing widget");
		return -1;
	}

	return ((Graphics::MacText *)_widget)->getMouseItem(getMouseTextX(x), y, g_lingo->_itemDelimiter);
}

int Channel::getMouseLine(int x, int y) {
	if (_sprite->_spriteType != kTextSprite)
		return -1;

	if (!_widget) {
		warning("Channel::getMouseLine getting mouse line on a non-existing widget");
		return -1;
	}

	return ((Graphics::MacText *)_widget)->getMouseLine(x, y);
}

bool Channel::hasSubChannels() {
	if ((_sprite->_cast) && (_sprite->_cast->_type == kCastFilmLoop || _sprite->_cast->_type == kCastMovie)) {
		return true;
	}
	return false;
}

Common::Array<Channel> *Channel::getSubChannels() {
	if (_sprite->_cast) {
		Common::Rect bbox = getBbox();
		if (_sprite->_cast->_type == kCastFilmLoop)
			return ((FilmLoopCastMember *)_sprite->_cast)->getSubChannels(bbox, _filmLoopFrame);
		else if (_sprite->_cast->_type == kCastMovie)
			return ((MovieCastMember *)_sprite->_cast)->getSubChannels(bbox, _filmLoopFrame);
	}
	warning("Channel doesn't have any sub-channels");
	return nullptr;
}

CastMemberID Channel::getSubChannelSound1() {
	if (_sprite->_cast) {
		if (_sprite->_cast->_type == kCastFilmLoop)
			return ((FilmLoopCastMember *)_sprite->_cast)->getSubChannelSound1(_filmLoopFrame);
		else if (_sprite->_cast->_type == kCastMovie)
			return ((MovieCastMember *)_sprite->_cast)->getSubChannelSound2(_filmLoopFrame);
	}
	warning("Channel doesn't have any sub-channels");
	return CastMemberID();
}

CastMemberID Channel::getSubChannelSound2() {
	if (_sprite->_cast) {
		if (_sprite->_cast->_type == kCastFilmLoop)
			return ((FilmLoopCastMember *)_sprite->_cast)->getSubChannelSound1(_filmLoopFrame);
		else if (_sprite->_cast->_type == kCastMovie)
			return ((MovieCastMember *)_sprite->_cast)->getSubChannelSound2(_filmLoopFrame);
	}
	warning("Channel doesn't have any sub-channels");
	return CastMemberID();
}

Common::String Channel::formatInfo() {
	return Common::String::format("[sprite: %s], visible: %d, constraint: %d, movieRate: %f, movieTime: %d (%f), filmLoopFrame: %d, startTime: %d, stopTime: %d",
		_sprite->formatInfo().c_str(), _visible,
		_constraint, _movieRate, _movieTime, (float)(_movieTime/60.0f), _filmLoopFrame, _startTime, _stopTime);
}

} // End of namespace Director

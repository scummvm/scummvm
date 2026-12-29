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

#include "common/events.h"
#include "common/memstream.h"

#include "graphics/macgui/macbutton.h"
#include "graphics/macgui/macwindow.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"
#include "director/castmember/text.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"

namespace Director {

// The symbols of the boxType, in the order of TextType
static const char *const boxTypes[] = { "adjust", "scroll", "fixed", "limit" };

TextCastMember::TextCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version, uint8 flags1, bool asButton)
		: CastMember(cast, castId, stream) {
	_type = kCastText;

	_borderSize = 0;
	_gutterSize = 0;
	_boxShadow = 0;
	_buttonType = kTypeButton;
	_editable = false;
	_maxHeight = _textHeight = 0;

	_bgcolor = 0;
	_fgcolor = g_director->transformColor(0xff);
	_bgColorSet = false;

	_textFlags = 0;
	_scroll = 0;
	_fontId = 1;
	_fontSize = 12;
	_textType = kTextTypeFixed;
	_textAlign = kTextAlignLeft;
	_textShadow = 0;
	_textSlant = 0;
	_bgpalinfo1 = _bgpalinfo2 = _bgpalinfo3 = 0;
	_fgpalinfo1 = _fgpalinfo2 = _fgpalinfo3 = 0;

	// seems like the line spacing is default to 1 in D4
	_lineSpacing = g_director->getVersion() >= 400 ? 1 : 0;

	if (debugChannelSet(4, kDebugLoading)) {
		stream.hexdump(stream.size());
	}

	if (version < kFileVer400) {
		_flags1 = flags1; // region: 0 - auto, 1 - matte, 2 - disabled
		_borderSize = stream.readByte();
		_gutterSize = stream.readByte();
		_boxShadow = stream.readByte();
		_textType = static_cast<TextType>(stream.readByte());
		if (version < kFileVer300) // Not used yet, there are font sizes in some movies
			_textType = kTextTypeAdjustToFit;

		_textAlign = static_cast<TextAlignType>(stream.readSint16());
		_bgpalinfo1 = stream.readUint16();
		_bgpalinfo2 = stream.readUint16();
		_bgpalinfo3 = stream.readUint16();

		uint32 pad2;
		uint16 pad3;
		uint16 pad4 = 0;
		uint16 totalTextHeight;

		if (version < kFileVer300) {
			pad2 = stream.readUint16();
			if (pad2 != 0) { // In D2 there are values
				warning("TextCastMember: pad2: %x", pad2);
			}

			_initialRect = Movie::readRect(stream);
			pad3 = stream.readUint16();

			_textShadow = stream.readByte();
			_textFlags = stream.readByte();
			if (_textFlags & 0xf8)
				warning("Unprocessed text cast flags: %x", _textFlags & 0xf8);

			totalTextHeight = stream.readUint16();
		} else {
			pad2 = stream.readUint16();
			_initialRect = Movie::readRect(stream);
			pad3 = stream.readUint16();
			_textFlags = stream.readUint16(); // 1: editable, 2: auto tab, 4: don't wrap
			_editable = _textFlags & 0x1;
			totalTextHeight = stream.readUint16();
		}

		debugC(2, kDebugLoading, "TextCastMember(): flags1: %d, border: %d gutter: %d shadow: %d textType: %d align: %04x",
				_flags1, _borderSize, _gutterSize, _boxShadow, _textType, _textAlign);
		debugC(2, kDebugLoading, "TextCastMember(): background rgb: 0x%04x 0x%04x 0x%04x, pad2: %x pad3: %d pad4: %d shadow: %d flags: %d totHeight: %d",
				_bgpalinfo1, _bgpalinfo2, _bgpalinfo3, pad2, pad3, pad4, _textShadow, _textFlags, totalTextHeight);
		if (debugChannelSet(2, kDebugLoading)) {
			_initialRect.debugPrint(2, "TextCastMember(): rect:");
		}
	} else if (version >= kFileVer400) {
		_flags1 = flags1;
		_borderSize = stream.readByte();
		_gutterSize = stream.readByte();
		_boxShadow = stream.readByte();
		_textType = static_cast<TextType>(stream.readByte());
		_textAlign = static_cast<TextAlignType>(stream.readSint16()); // this is because 'right' is -1? or should that be 255?
		_bgpalinfo1 = stream.readUint16();
		_bgpalinfo2 = stream.readUint16();
		_bgpalinfo3 = stream.readUint16();
		_scroll = stream.readSint16();

		_fontId = 1; // this is in STXT

		_initialRect = Movie::readRect(stream);
		_maxHeight = stream.readUint16();
		_textShadow = stream.readByte();
		_textFlags = stream.readByte(); // 1: editable, 2: auto tab 4: don't wrap
		_editable = _textFlags & 0x1;

		_textHeight = stream.readUint16();
		_textSlant = 0;
		debugC(2, kDebugLoading, "TextCastMember(): flags1: %d, border: %d gutter: %d shadow: %d textType: %d align: %04x",
				_flags1, _borderSize, _gutterSize, _boxShadow, _textType, _textAlign);
		debugC(2, kDebugLoading, "TextCastMember(): background rgb: 0x%04x 0x%04x 0x%04x, shadow: %d flags: %d textHeight: %d",
				_bgpalinfo1, _bgpalinfo2, _bgpalinfo3, _textShadow, _textFlags, _textHeight);
		debugC(2, kDebugLoading, "TextCastMember(): rect: [%s]", _initialRect.toString().c_str());
	}

	if (asButton) {
		_type = kCastButton;
		_buttonType = static_cast<ButtonType>(stream.readUint16BE() - 1);
	}

	// _bgcolor is derived lazily in getBackColor(); keep only _bgpalinfo here.

	_modified = true;
}

TextCastMember::TextCastMember(Cast *cast, uint16 castId, TextCastMember &source)
	: CastMember(cast, castId) {
	_type = source._type;	// kCastText or kCastButton
	// force a load so we can copy the cast resource information
	source.load();
	_loaded = true;

	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	if (cast == source._cast)
		_children = source._children;

	_borderSize = source._borderSize;
	_gutterSize = source._gutterSize;
	_boxShadow = source._boxShadow;
	_maxHeight = source._maxHeight;
	_loadedTextHeight = source._loadedTextHeight;
	_textHeight = source._textHeight;

	_fontId = source._fontId;
	_emptyFontId = source._emptyFontId;
	_fontSize = source._fontSize;
	_textType = source._textType;
	_textAlign = source._textAlign;
	_textShadow = source._textShadow;
	_scroll = source._scroll;
	_textSlant = source._textSlant;
	_textFlags = source._textFlags;
	_bgpalinfo1 = source._bgpalinfo1;
	_bgpalinfo2 = source._bgpalinfo2;
	_bgpalinfo3 = source._bgpalinfo3;
	_fgpalinfo1 = source._fgpalinfo1;
	_fgpalinfo2 = source._fgpalinfo2;
	_fgpalinfo3 = source._fgpalinfo3;
	_buttonType = source._buttonType;
	_editable = source._editable;
	_lineSpacing = source._lineSpacing;

	_ftext = source._ftext;
	_ptext = source._ptext;
	_rtext = source._rtext;

	_bgcolor = source._bgcolor;
	_bgColorSet = source._bgColorSet;
	_fgcolor = source._fgcolor;
	for (int i = 0; i < 2; i++)
		_exactColors[i] = source._exactColors[i];
}

static Datum decomposeColor(uint32 color) {
	if (g_director->_wm->_pixelformat.bytesPerPixel == 1) {
		const byte *rgb = g_director->getPalette() + 3 * color;
		return Datum(new ColorObject(rgb[0], rgb[1], rgb[2]));
	}
	byte r, g, b;
	g_director->_wm->_pixelformat.colorToRGB(color, r, g, b);
	return Datum(new ColorObject(r, g, b));
}

Datum TextCastMember::getColor(bool isBack) {
	const ExactColor &exact = _exactColors[isBack];
	if (exact.isSet)
		return Datum(new ColorObject(exact.r, exact.g, exact.b));
	return decomposeColor(isBack ? getBackColor() : getForeColor(0, 1));
}

void TextCastMember::setColor(bool isBack, const Datum &value) {
	const ColorObject *color = LingoValues::toColor(value);
	if (!color) {
		g_lingo->lingoError("Color expected");
		return;
	}

	if (color->getPaletteIndex() >= 0) {
		setField(isBack ? kTheBackColor : kTheForeColor, color->getPaletteIndex());
		return;
	}

	ExactColor exact;
	exact.isSet = true;
	color->getRGB(exact.r, exact.g, exact.b);
	uint32 nearest = g_director->_wm->findBestColor(exact.r, exact.g, exact.b);
	setColors(isBack ? nullptr : &nearest, isBack ? &nearest : nullptr);
	_exactColors[isBack] = exact;
}

void TextCastMember::setColors(uint32 *fgcolor, uint32 *bgcolor) {
	if (fgcolor) {
		_fgcolor = *fgcolor;
		_exactColors[0].isSet = false;
	}

	if (bgcolor) {
		_bgcolor = *bgcolor;
		_bgColorSet = true;
		_exactColors[1].isSet = false;
	}

	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	if (!layout || fgcolor)
		target->setColors(_fgcolor, _bgcolor);
	if (fgcolor)
		storeStyles(target);
	else if (layout)
		_modified = true;
}

Graphics::TextAlign TextCastMember::getAlignment() {
	switch (_textAlign) {
	case kTextAlignRight:
		return Graphics::kTextAlignRight;
	case kTextAlignCenter:
		return Graphics::kTextAlignCenter;
	case kTextAlignLeft:
	default:
		return Graphics::kTextAlignLeft;
	}
}

void TextCastMember::setBackColor(uint32 bgCol) {
	_exactColors[1].isSet = false;
	_bgcolor = bgCol;
	_bgColorSet = true;
	_modified = true;
}

uint32 TextCastMember::getBackColor() {
	if (!_bgColorSet)
		_bgcolor = g_director->_wm->findBestColor(_bgpalinfo1 & 0xff, _bgpalinfo2 & 0xff, _bgpalinfo3 & 0xff);
	return _bgcolor;
}

uint32 TextCastMember::getForeColor(int start, int end) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	return target->getTextColor(start, end);
}

void TextCastMember::setForeColor(uint32 fgCol) {
	_exactColors[0].isSet = false;
	_fgcolor = fgCol;
	_modified = true;
}

void TextCastMember::setForeColor(uint32 fgCol, int start, int end) {
	_exactColors[0].isSet = false;
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	if (target->_wm->_pixelformat.isCLUT8()) {
		byte r, g, b;
		target->_wm->getPaletteEntry(fgCol, r, g, b);
		fgCol = target->_wm->findBestColor(r, g, b);
	}

	target->setTextColor(fgCol, start, end);
	storeStyles(target);
}


void TextCastMember::importStxt(const Stxt *stxt) {
	_fontId = stxt->_style.fontId;
	_height = stxt->_style.height;
	_ascent = stxt->_style.ascent;
	_textSlant = stxt->_style.textSlant;
	_fontSize = stxt->_style.fontSize;
	_fgpalinfo1 = stxt->_style.r;
	_fgpalinfo2 = stxt->_style.g;
	_fgpalinfo3 = stxt->_style.b;
	// The default color in the Stxt will override the fgcolor,
	// e.g. empty editable text boxes will use the Stxt color
	_fgcolor = g_director->_wm->findBestColor(_fgpalinfo1 >> 8, _fgpalinfo2 >> 8, _fgpalinfo3 >> 8);
	_ftext = stxt->_ftext;
	_ptext = stxt->_ptext;
	_rtext = stxt->_rtext;

	// Director 4 and 5 ignore the stored style when there is no text
	const bool isDefault = _type == kCastText && _ptext.empty() && g_director->getVersion() >= 400 && g_director->getVersion() < 600;
	if (isDefault) {
		if (g_director->getPlatform() == Common::kPlatformMacintosh)
			_fontId = Graphics::kMacFontGeneva;
		else {
			// Typed text is always Arial, only text set by Lingo gets the mapped font
			_fontId = _emptyFontId = _cast->getMappedFont(1);
			int arial = g_director->_wm->_fontMan->registerWindowsFont("Arial");
			if (arial != -1)
				_fontId = arial;
		}

		_fontSize = 12;
		_textSlant = 0;
		_ftext = Common::String::format("\001\016%04x%02x%04x%04x%04x%04x", _fontId, _textSlant, _fontSize, _fgpalinfo1, _fgpalinfo2, _fgpalinfo3);
	}

	// Rectifying _fontId in case of a fallback font
	Graphics::MacFont macFont(_fontId, _fontSize, _textSlant);
	g_director->_wm->_fontMan->getFont(&macFont);
	_fontId = macFont.getId();

	if (isDefault) {
		if (_textType == kTextTypeAdjustToFit)
			_initialRect.setHeight(16);
		return;
	}

	const bool isWindows = g_director->_wm->_fontMan->isWindowsFont(_fontId);
	if (_textType == kTextTypeAdjustToFit && (isWindows || (g_director->getVersion() >= 400 && !_ptext.empty()))) {
		// The file has the height of the text on the computer where the movie was made,
		// or that of an earlier text, which stays when there is no text
		if (!_ptext.empty()) {
			Graphics::MacText text(_ftext, g_director->_wm, &macFont, 0, 0, _initialRect.width(), getAlignment());
			text.setWordWrap(!(_textFlags & kTextFlagDoNotWrap));
			_initialRect.setHeight(text.getTextHeight());
		}

		return;
	}

	// If the text is empty, that means we ignored the font and now
	// set the text height to a minimal one.
	//
	// This fixes `number of chars` in Lingo Workshop
	if (_textType == kTextTypeAdjustToFit && _ftext.empty())
		_initialRect.setHeight(macFont.getSize() + (2 * _borderSize) + _gutterSize / 2 * 2 + _boxShadow);
}

bool textWindowCallback(Graphics::WindowClick click, Common::Event &event, void *ptr) {
	return g_director->getCurrentMovie()->processSysEvent(event);
}

Graphics::MacWidget *TextCastMember::createWindowOrWidget(Common::Rect &bbox, Common::Rect dims, Graphics::MacFont *macFont) {
	Graphics::MacText *widget = nullptr;

	// VideoWorks fits the text into the sprite and clips the rest
	const bool isVideoWorks = _cast->_version < kFileVer100;

	// Scripts can set a negative size, which shows nothing
	const int width = MAX<int>(dims.width(), 0), height = MAX<int>(dims.height(), 0);
	const int textWidth = isVideoWorks ? width : _initialRect.width();
	int lineSpacing = _lineSpacing;
	if (isVideoWorks) {
		// Without the style: outlines and shadows do not make the lines higher
		lineSpacing = g_director->_wm->_fontMan->getFont(Graphics::MacFont(_fontId, _fontSize))->getFontHeight();
	}

	int maxWidth = textWidth + _borderSize * 2 + _gutterSize * 2 + _boxShadow;
	const bool fixedDims = isVideoWorks || (hasFixedHeight() && _type == kCastText) || _textType == kTextTypeFixed || _textType == kTextTypeScrolling || (_textType == kTextTypeLimit && g_director->getVersion() >= 400);
	widget = new Graphics::MacText(g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, width, height, g_director->_wm, _ftext, macFont, getForeColor(), getBackColor(), maxWidth, getAlignment(), lineSpacing, _borderSize, _gutterSize, _boxShadow, _textShadow, fixedDims, _textType == kTextTypeScrolling);
	widget->setWordWrap(!(_textFlags & kTextFlagDoNotWrap));

	// Director 2 does not make a field higher while something is typed
	if (g_director->getVersion() < 300)
		widget->setFixDims(true);

	widget->setSelRange(g_director->getCurrentMovie()->_selStart, g_director->getCurrentMovie()->_selEnd);
	widget->setScrollToLastLine(g_director->getVersion() < 700);
	widget->setWindowsScrollBar(g_director->getVersion() >= 700 && g_director->getPlatform() == Common::kPlatformWindows);
	widget->setScrollOnRelease(g_director->getVersion() < 700 && g_director->getPlatform() == Common::kPlatformMacintosh);
	widget->setCursorBehindBlank(g_director->getVersion() < 700 && g_director->getPlatform() == Common::kPlatformMacintosh);
	if (_textType != kTextTypeAdjustToFit)
		widget->setScrollPos(_scroll);
	widget->draw();

	return widget;
}

Graphics::MacWidget *TextCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	Graphics::MacFont *macFont = new Graphics::MacFont(_fontId, _fontSize, _textSlant);
	Graphics::MacWidget *widget = nullptr;
	Common::Rect dims(bbox);

	CastType type = _type;
	ButtonType buttonType = _buttonType;

	// WORKAROUND: In D2/D3 there can be text casts that have button
	// information set in the sprite.
	if (type == kCastText && isButtonSprite(spriteType)) {
		type = kCastButton;
		buttonType = ButtonType(spriteType - 8);
	} else if (type == kCastButton && spriteType == kTextSprite && g_director->getVersion() >= 400) {
		type = kCastText;	// Without a frame
	}

	switch (type) {
	case kCastText:
		// for mactext, we can expand now, but we can't shrink. so we may pass the small size when we have adjustToFit text style
		if (_cast->_version < kFileVer100) {
			// The size of the sprite, but only where there is text
			if (_ptext.empty())
				break;
		} else if (_textType == kTextTypeAdjustToFit) {
			if (hasFixedHeight() || g_director->getVersion() >= 400) {	// The place in the score does not count
				dims.setWidth(_initialRect.width());
				dims.setHeight(_initialRect.height());
			} else {
				dims.right = MIN<int>(dims.right, dims.left + _initialRect.width());
				dims.bottom = MIN<int>(dims.bottom, dims.top + _initialRect.height());
			}
		} else if (g_director->getVersion() >= 400) {
			// The place in the score does not count. The scroll bar is not a part of the text, the widget adds the frame
			dims.setWidth(_initialRect.width() + (_textType == kTextTypeScrolling ? 16 : 0));
			dims.setHeight(_maxHeight ? _maxHeight : _initialRect.height());
		} else if (_textType == kTextTypeFixed || _textType == kTextTypeScrolling) {
			// use initialRect to create widget for fixed style text, this maybe related to version.
			dims.right = MAX<int>(dims.right, dims.left + _initialRect.width());
			dims.bottom = MAX<int>(dims.bottom, dims.top + MAX<int>(_initialRect.height(), _maxHeight));
		}
		widget = createWindowOrWidget(bbox, dims, macFont);
		if (_textType != kTextTypeScrolling) {
			((Graphics::MacText *)widget)->setEditable(channel->_sprite->_editable || _editable);
		}

		// shortcut: the cursor starts at 0 again, even if something was typed into the field before
		if (_editable && !channel->_sprite->isAutoTab() && g_director->getCurrentMovie()->_selEnd == -1)
			((Graphics::MacText *)widget)->setSelRange(0, 0);

		// since we disable the ability of setActive in setEdtiable, then we need to set active widget manually
		if (channel->_sprite->_editable || _editable) {
			Graphics::MacWidget *activeWidget = g_director->_wm->getActiveWidget();
			if (activeWidget == nullptr || !activeWidget->isEditable())
				g_director->_wm->setActiveWidget(widget);
		}
		break;

	case kCastButton:
		// note that we use _initialRect for the dimensions of the button;
		// the values provided in the sprite bounding box are ignored
		dims = _initialRect;

		if (_cast->_version < kFileVer100) {
			// VideoWorks uses the sprite, the widget adds the space for the box or the frame
			dims = bbox;
			if (buttonType == kTypeButton)
				dims.grow(-2);
			else
				dims.left = MIN<int>(dims.left + 16, dims.right);
		}

		widget = new Graphics::MacButton(Graphics::MacButtonType(buttonType), getAlignment(), g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, MAX<int>(dims.width(), 0), MAX<int>(dims.height(), 0), g_director->_wm, _ftext, macFont, getForeColor(), getBackColor());
		widget->_focusable = true;

		((Graphics::MacButton *)widget)->setHilite(_cast->_version < kFileVer100 ? g_director->getCurrentMovie()->getScore()->isCheckedVW(channel->_sprite->_castId.member) : _hilite);
		((Graphics::MacButton *)widget)->setCheckBoxType(g_director->getCurrentMovie()->_checkBoxType);
		((Graphics::MacButton *)widget)->setOldStyle(_cast->_version < kFileVer200);

		// VideoWorks also keeps push buttons inverted
		if (_cast->_version < kFileVer100 && buttonType == kTypeButton && ((Graphics::MacButton *)widget)->isHilited())
			widget->setActive(true);
		((Graphics::MacButton *)widget)->draw();
		break;

	default:
		break;
	}

	delete macFont;
	return widget;
}

Graphics::MacText *TextCastMember::getWidget() {
	// FIXME: The cast member should be the source of truth for the widget.
	// You don't have the issue you have with e.g. bitmaps where the channel
	// can stretch: all sprites of the cast member have the same dimensions.
	// There is technically a small window between typing something in and hitting
	// enter/defocusing where other copies of the widget are out of sync,
	// but they will resync pretty quickly.
	Channel *toEdit = nullptr;
	Common::Array<Channel *> channels = g_director->getCurrentMovie()->getScore()->_channels;
	for (uint i = 0; i < channels.size(); i++) {
		if (channels[i]->_sprite->_cast == this && channels[i]->_sprite->checkSpriteType()) {
			toEdit = channels[i];
			break;
		}
	}
	if (toEdit) {
		Common::Rect bbox = toEdit->getBbox();
		if (!toEdit->_widget)
			toEdit->_widget = createWidget(bbox, toEdit, toEdit->_sprite->_spriteType);
		return (Graphics::MacText *)toEdit->_widget;
	}
	return (Graphics::MacText *)_widget;
}

// The text in the sprite, or one laid out for this if no sprite shows the member
Graphics::MacText *TextCastMember::getStyledText(Common::SharedPtr<Graphics::MacText> &layout) {
	Graphics::MacText *text = getWidget();
	if (!text) {
		layout = layoutText(getAlignment());
		text = layout.get();
	}
	return text;
}

void TextCastMember::storeStyles(Graphics::MacText *text) {
	_ftext = text->getTextChunk(0, 0, -1, -1, true);
	updateHeight();
	_modified = true;
}

CollisionTest TextCastMember::isWithin(const Common::Rect &bbox, const Common::Point &pos, InkType ink) {
	if (!bbox.contains(pos))
		return kCollisionNo;

	Graphics::MacText *target = getWidget();
	if (!target)
		return kCollisionYes;

	if (target->isInScrollBar(pos.x, pos.y))
		return kCollisionHole;

	return kCollisionYes;
}

void TextCastMember::importRTE(byte *text) {
	//assert(rteList.size() == 3);
	//child0 is probably font data.
	//child1 is the raw text.
	_rtext = _ptext = _ftext = Common::String((char*)text);
	//child2 is positional?
}

void TextCastMember::setRawText(const Common::String &text) {
	setEdited();
	// Do nothing if text did not change
	if (_ptext.equals(Common::U32String(text)))
		return;

	// Director 2 makes the field as high as the text it had at first, not as the new one
	if (hasFixedHeight() && _type == kCastText && !_loadedTextHeight) {
		_loadedTextHeight = getFullHeight();
		_initialRect.setHeight(_loadedTextHeight);
	}

	const Common::U32String oldText = _ptext;
	_ptext = Common::U32String(text);
	_rtext = _ptext.encode(g_director->getPlatformEncoding());

	if (_emptyFontId && !text.empty()) {
		_fontId = _emptyFontId;
		_emptyFontId = 0;
	}

	// If text has changed, use the cached formatting from first STXT in this castmember.
	_ftext = getFormatting() + _ptext;
	updateHeight();
	_modified = true;

	Graphics::MacText *target = getWidget();
	if (target)
		target->setText(_ftext);

	// A scrolling field shows the end of the change, other ones their first line
	int scroll = 0;
	if (_textType == kTextTypeScrolling && target) {
		if (g_director->getVersion() >= 700) {
			uint end = _ptext.size(), oldEnd = oldText.size();
			while (end && oldEnd && _ptext[end - 1] == oldText[oldEnd - 1]) {
				end--;
				oldEnd--;
			}

			scroll = target->getPosForChar(_scroll, end);
		} else if (_ptext.size() > oldText.size() && _ptext.substr(0, oldText.size()) == oldText) {
			scroll = MAX<int>(0, target->getTextHeight() - _maxHeight);
		}
	}

	setScroll(scroll);
}

void TextCastMember::setScroll(int scroll) {
	_scroll = scroll;
	Graphics::MacText *target = getWidget();
	if (target && _textType != kTextTypeAdjustToFit)
		target->setScrollPos(scroll);
}

int TextCastMember::getLineCount() {
	Graphics::MacText *target = getWidget();
	if (target) {
		return target->getRowCount();
	}
	warning("TextCastMember::getLineCount(): no widget available, returning 0");
	return 0;
}

int TextCastMember::getLineHeight(int line) {
	Graphics::MacText *target = getWidget();
	if (target) {
		return target->getLineHeight(line);
	}
	warning("TextCastMember::getLineHeight(): no widget available, returning 0");
	return 0;
}

// D4 dictionary book said this is line spacing
int TextCastMember::getTextHeight() {
	// D5 and D6 tell a 0 which was set, later versions the height of the letters
	const int version = g_director->getVersion();
	if (_lineSpacing > 1 || (_lineSpacing == 0 && version >= 500 && version < 700))
		return _lineSpacing;
	return getTextHeight(0);
}

int TextCastMember::getTextHeight(int start) {
	Common::SharedPtr<Graphics::MacText> layout;
	return getStyledText(layout)->getTextLineHeight(start, start + 1);
}

Common::String TextCastMember::getTextFont() {
	Graphics::MacText *target = getWidget();
	if (target) {
		int fontId = target->getTextFont(0, 0);
		return g_director->_wm->_fontMan->getFontName(fontId);
	}
	return g_director->_wm->_fontMan->getFontName(_fontId);
}

Common::String TextCastMember::getTextFont(int start, int end) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	return g_director->_wm->_fontMan->getFontName(target->getTextFont(start, end));
}

uint16 getTextFontId(const Cast *cast, const Common::String &fontName) {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	if (g_director->getVersion() < 400)
		return fontMan->getFontIdByName(fontName);

	// Only the name is mapped, not the size and the letters
	FontMapEntry entry;
	const Common::String name = g_director->getVersion() >= 700 ? cast->mapFontName(Common::kPlatformUnknown, fontName, entry) : fontName;
	const bool isJapanese = g_director->getLanguage() == Common::JA_JPN;
	if (g_director->getPlatform() == Common::kPlatformWindows) {
		// There are no fonts of Windows with Japanese letters, those of the Mac are the nearest
		if (isJapanese && !fontMan->hasFont(fontName, true) && (name.equalsIgnoreCase("System") || !fontMan->hasFont(name, true))) {
			// MS Gothic and MS Mincho have a fixed width, the ones with a P in the name do not
			const bool isMono = fontName == "\xef\xbc\xad\xef\xbc\xb3 \xe3\x82\xb4\xe3\x82\xb7\xe3\x83\x83\xe3\x82\xaf" || fontName == "\xef\xbc\xad\xef\xbc\xb3 \xe6\x98\x8e\xe6\x9c\x9d";
			return isMono ? Graphics::kMacFontOsakaMono : Graphics::kMacFontOsaka;
		}

		int id = fontMan->registerWindowsFont(name, "System");	// Unlike in the font map
		return id != -1 ? id : fontMan->getFontIdByName(name);
	}

	if (fontMan->hasEmbeddedFont(name))
		return fontMan->registerFontName(name);

	const int macFont = getMacFont(name);

	return macFont != -1 ? macFont : isJapanese ? Graphics::kMacFontOsaka : Graphics::kMacFontChicago;
}

void TextCastMember::setTextFont(const Common::String &fontName) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	_fontId = getTextFontId(_cast, fontName);
	_emptyFontId = 0;
	target->enforceTextFont(_fontId);
	storeStyles(target);
}

void TextCastMember::setTextFont(const Common::String &fontName, int start, int end) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	target->setTextFont(getTextFontId(_cast, fontName), start, end);
	storeStyles(target);
}

Common::U32String TextCastMember::getText() {
	return _ptext;
}

Common::String TextCastMember::getRawText() {
	return _rtext;
}

int TextCastMember::getTextSize() {
	Graphics::MacText *target = getWidget();
	if (target) {
		return target->getTextSize(0, 0);
	}

	return _fontSize;
}

int TextCastMember::getTextSize(int start, int end) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	return target->getTextSize(start, end);
}

void TextCastMember::setTextSize(int textSize) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	target->setTextSize(textSize);
	_fontSize = textSize;
	storeStyles(target);
	if (!layout)
		target->draw();
}

void TextCastMember::setTextSize(int textSize, int start, int end) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	target->setTextSize(textSize, start, end);
	storeStyles(target);
	if (!layout)
		target->draw();
}

Common::String TextCastMember::getTextStyle() {
	int slantVal = _textSlant;
	Graphics::MacText *target = getWidget();
	if (target) {
		slantVal = target->getTextSlant(0, 0);
	}
	return g_director->_wm->_fontMan->getNameFromSlant(slantVal);
}

Common::String TextCastMember::getTextStyle(int start, int end) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	return g_director->_wm->_fontMan->getNameFromSlant(target->getTextSlant(start, end));
}

void TextCastMember::setTextStyle(const Common::String &textStyle) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	target->enforceTextSlant(g_director->_wm->_fontMan->parseSlantFromName(textStyle));
	_textSlant = target->getTextSlant(0, 0);
	storeStyles(target);
	if (!layout)
		target->draw();
}

void TextCastMember::scrollByLine(int count) {
	Graphics::MacText *target = getWidget();
	if (target)
		setScroll(target->getScrolledPos(_scroll, count, false));
}

void TextCastMember::scrollByPage(int count) {
	Graphics::MacText *target = getWidget();
	if (target)
		setScroll(target->getScrolledPos(_scroll, count, true));
}

// The height of the text itself, which can be higher than its box
// The text without its frame and not scrolled
Common::U32String TextCastMember::getFormatting() const {
	return Common::String::format("\001\016%04x%02x%04x%04x%04x%04x", _fontId, _textSlant, _fontSize, _fgpalinfo1, _fgpalinfo2, _fgpalinfo3);
}

Common::SharedPtr<Graphics::MacText> TextCastMember::layoutText(Graphics::TextAlign align) {
	load();
	Graphics::MacFont macFont(_fontId, _fontSize, _textSlant);
	// A new field has no formatting yet, but also one line
	Common::SharedPtr<Graphics::MacText> text(new Graphics::MacText(_ftext.empty() ? getFormatting() : _ftext, g_director->_wm, &macFont, 0, 0, _initialRect.width(), align, _lineSpacing));
	text->setWordWrap(!(_textFlags & kTextFlagDoNotWrap));
	return text;
}

int TextCastMember::getFullHeight() {
	return layoutText(getAlignment())->getTextHeight();
}

// Director 2 never makes a field higher to show its text, the rest of it is cut off
bool TextCastMember::hasFixedHeight() const {
	return _textType == kTextTypeAdjustToFit && g_director->getVersion() >= 200 && g_director->getVersion() < 300;
}

// shortcut: not measured before Director 4
void TextCastMember::updateHeight() {
	// A new button has no height before D7
	if ((_type == kCastText || !_initialRect.height()) && _textType == kTextTypeAdjustToFit && g_director->getVersion() >= 400) {
		_initialRect.setHeight(getFullHeight());
		_maxHeight = _initialRect.height();	// Stays when the type of the box changes
	}
}

// Before Director 7 it is the last pixel row of the line and depends on the alignment, later the base line
Common::Point TextCastMember::getCharLocation(int pos) {
	const int size = _ptext.size(), version = g_director->getVersion();
	if (version < 700 && g_director->getPlatform() != Common::kPlatformWindows) {
		Common::SharedPtr<Graphics::MacText> text = layoutText(getAlignment());
		const Common::Point point = text->getCharPos(pos < 1 || pos > size ? size : pos - 1);
		const int line = text->getLineAt(point.y);
		return Common::Point(point.x + 1, text->getLineY(line) + text->getLineHeight(line) - 1);
	}

	if (version < 800 && pos > size + 1)
		return Common::Point();

	Common::Point point = layoutText(Graphics::kTextAlignLeft)->getCharPos(CLIP(pos - 1, 0, size));
	if (version < 700)
		point.y--;

	return point;
}

int TextCastMember::getLineLocation(int line) {
	Common::SharedPtr<Graphics::MacText> text = layoutText(getAlignment());
	if (line < 1 || line > text->getLineCount())
		return g_director->getVersion() < 700 ? -1 : 0;
	return text->getLineY(line - 1);
}

int TextCastMember::getCharAt(const Common::Point &pos) {
	Common::SharedPtr<Graphics::MacText> text = layoutText(getAlignment());
	const int size = _ptext.size();

	if (g_director->getVersion() >= 700) {
		const Common::Point point(pos.x - _borderSize - _gutterSize, pos.y - _borderSize - _gutterSize / 2);
		if (point.y < 0)
			return 1;
		return point.y < text->getTextHeight() ? text->getMouseChar(point.x, point.y) : size + 1;
	}

	// Earlier versions ignore the border and the margin, the positions are those of getCharLocation()
	const int x = pos.x - 1;
	if (pos.y >= text->getTextHeight())
		return text->getCharPos(size).x > x ? MAX(size, 1) : size + 1;

	// Left of a line is the end of the previous one, behind a wrapped line the start of the next one
	const int index = text->getMouseChar(x, pos.y);
	const Common::Point point = text->getCharPos(index - 1);
	if (point.x > x)
		return MAX(index - 1, 1);

	const bool isWrapped = index < size && _ptext[index - 1] == ' ' && text->getCharPos(index).y != point.y;
	const Graphics::MacFont macFont(text->getTextFont(index - 1, index), text->getTextSize(index - 1, index), text->getTextSlant(index - 1, index));

	return isWrapped && x >= point.x + g_director->_wm->_fontMan->getFont(macFont)->getCharWidth(' ') ? index + 1 : index;
}

int TextCastMember::getLineAt(int y) {
	Common::SharedPtr<Graphics::MacText> text = layoutText(getAlignment());
	if (g_director->getVersion() < 700 && y >= text->getTextHeight())
		return text->getLineCount() + 1;
	return text->getLineAt(y) + 1;
}

void TextCastMember::setTextStyle(const Common::String &textStyle, int start, int end) {
	Common::SharedPtr<Graphics::MacText> layout;
	Graphics::MacText *target = getStyledText(layout);
	target->setTextSlant(g_director->_wm->_fontMan->parseSlantFromName(textStyle), start, end);
	storeStyles(target);
	if (!layout)
		target->draw();
}

void TextCastMember::updateFromWidget(Graphics::MacWidget *widget, bool spriteEditable) {
	if (widget && _textType == kTextTypeScrolling)
		_scroll = ((Graphics::MacText *)widget)->getScrollPos();

	if (widget && (spriteEditable || _editable)) {
		Common::String content = ((Graphics::MacText *)widget)->getEditedString();
		content.replace('\n', '\r');
		if (_ptext == Common::U32String(content))
			return;

		_ptext = content;
		setEdited();

		// This string will be formatted with the default formatting
		Common::String format = Common::String::format("\001\016%04x%02x%04x%04x%04x%04x", _fontId, _textSlant, _fontSize, _fgpalinfo1, _fgpalinfo2, _fgpalinfo3);
		_ftext = format;
		_ftext += _ptext;

		// The widget grows, but does not shrink
		const int oldHeight = _initialRect.height();
		updateHeight();
		if (_initialRect.height() < oldHeight)
			_modified = true;
	}
}

Common::String TextCastMember::formatInfo() {
	// need to pull the data from the STXT resource before the
	// debug output will be visible
	load();
	Common::String format = formatStringForDump(_ptext.encode());

	return Common::String::format(
		"initialRect: %dx%d@%d,%d, boundingRect: %dx%d@%d,%d, foreColor: %d, backColor: %d, editable: %d, text: \"%s\"",
		_initialRect.width(), _initialRect.height(),
		_initialRect.left, _initialRect.top,
		_boundingRect.width(), _boundingRect.height(),
		_boundingRect.left, _boundingRect.top,
		getForeColor(), getBackColor(),
		_editable, formatStringForDump(format).c_str()
	);
}

void TextCastMember::load() {
	if (_loaded)
		return;

	uint stxtid = 0;
	if (_cast->_version >= kFileVer400) {
		for (auto &it : _children) {
			if (it.tag == MKTAG('S', 'T', 'X', 'T')) {
				stxtid = it.index;
				break;
			}
		}
		if (!stxtid) {
			warning("TextCastMember::load(): No STXT resource found in %d children", _children.size());
		}
	} else {
		stxtid = _castId;
	}

	if (_cast->_loadedStxts.contains(stxtid)) {
		const Stxt *stxt = _cast->_loadedStxts.getVal(stxtid);
		importStxt(stxt);
		_size = stxt->_size;
	} else {
		warning("TextCastMember::load(): stxtid %i isn't loaded", stxtid);
	}

	_loaded = true;
}

void TextCastMember::unload() {
	// No unload necessary.
}

bool TextCastMember::hasField(int field) {
	switch (field) {
	case kTheBgColor:
	case kTheColor:
		return g_director->getVersion() >= 700;
	case kTheText:
	case kTheTextAlign:
	case kTheTextFont:
	case kTheTextHeight:
	case kTheTextSize:
	case kTheTextStyle:
		return true;
	case kTheAutoTab:
	case kTheBorder:
	case kTheBoxDropShadow:
	case kTheBoxType:
	case kTheDropShadow:
	case kTheEditable:
	case kTheLineCount:
	case kTheMargin:
	case kThePageHeight:
	case kTheScrollTop:
	case kTheWordWrap:
		return _type == kCastText;
	case kTheButtonType:
		return _type == kCastButton;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum TextCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheBgColor:
	case kTheColor:
		d = getColor(field == kTheBgColor);
		break;

	case kTheForeColor:
		if (_exactColors[0].isSet) {
			d = g_director->findColorIndex(_exactColors[0].r, _exactColors[0].g, _exactColors[0].b);
			break;
		}

		// D6+ tells the color of the first character
		d = g_director->getColorIndex(g_director->getVersion() >= 600 ? getForeColor(0, 1) : getForeColor());
		break;

	case kTheText:
		d = getText().encode(Common::kUtf8);
		break;
	case kTheTextAlign:
		d.type = STRING;
		switch (_textAlign) {
		case kTextAlignLeft:
			d.u.s = new Common::String("left");
			break;
		case kTextAlignCenter:
			d.u.s = new Common::String("center");
			break;
		case kTextAlignRight:
			d.u.s = new Common::String("right");
			break;
		default:
			warning("TextCastMember::getField(): Invalid text align spec");
			break;
		}
		break;
	case kTheTextFont:
		d = getTextFont();
		break;
	case kTheTextHeight:
		d = getTextHeight();
		break;
	case kTheTextSize:
		d = getTextSize();
		break;
	case kTheTextStyle:
		d = getTextStyle();
		break;
	case kTheAutoTab:
		d = isAutoTab() ? 1 : 0;
		break;
	case kTheBorder:
		d = _borderSize;
		break;
	case kTheBoxDropShadow:
		d = _boxShadow;
		break;

	case kTheBoxType:
		if ((int)_textType < ARRAYSIZE(boxTypes)) {
			d = Datum(boxTypes[_textType]);
			d.type = SYMBOL;
		}
		break;
	case kTheDropShadow:
		d = _textShadow;
		break;
	case kTheEditable:
		d = (int)_editable;
		break;
	case kTheLineCount:
		d = getLineCount();
		break;
	case kTheMargin:
		d = _gutterSize;
		break;

	case kTheHeight:
	case kTheRect:
		d = CastMember::getField(field);

		// The box is only a part of the text
		if (_type == kCastText && _textType != kTextTypeAdjustToFit && g_director->getVersion() >= 500) {
			if (field == kTheHeight) {
				d = getFullHeight();
			} else {
				// The width can be negative, not every constructor takes that
				Common::Rect rect(_initialRect);
				rect.bottom = rect.top + getFullHeight();
				d = Datum(rect);
			}
		}
		break;

	case kThePageHeight:
		d = _textType == kTextTypeAdjustToFit || !_maxHeight ? _initialRect.height() : _maxHeight;
		break;
	case kTheScrollTop:
		d = _scroll;
		break;
	case kTheWordWrap:
		d = (int)!(_textFlags & kTextFlagDoNotWrap);
		break;
	case kTheButtonType:
		switch (_buttonType) {
		case kTypeCheckBox:
			d = Datum("checkBox");
			d.type = SYMBOL;
			break;
		case kTypeRadio:
			d = Datum("radioButton");
			d.type = SYMBOL;
			break;
		case kTypeButton:
		default:
			d = Datum("pushButton");
			d.type = SYMBOL;
			break;
		}
		break;
	default:
		d = CastMember::getField(field);
	}

	return d;
}

void TextCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheBgColor:
	case kTheColor:
		setColor(field == kTheBgColor, d);
		return;

	case kTheBackColor:
		{
			uint32 color = g_director->transformColor(d.asInt());
			setColors(nullptr, &color);
		}
		return;
	case kTheForeColor:
		{
			uint32 color = g_director->transformColor(d.asInt());
			setColors(&color, nullptr);
		}
		return;
	case kTheText:
		if (!d.isText())
			g_lingo->lingoError("String expected");
		else
			setRawText(d.asString());

		return;
	case kTheTextAlign:
		{
			Common::String select = d.asString();
			TextAlignType align;
			if (select.equalsIgnoreCase("left")) {
				align = kTextAlignLeft;
			} else if (select.equalsIgnoreCase("center")) {
				align = kTextAlignCenter;
			} else if (select.equalsIgnoreCase("right")) {
				align = kTextAlignRight;
			} else {
				warning("TextCastMember::setField(): Unknown text align spec: %s", d.asString(true).c_str());
				break;
			}

			_textAlign = align;
			_modified = true;
		}
		return;
	case kTheTextFont:
		setTextFont(d.asString());
		return;
	case kTheTextHeight:
		_lineSpacing = d.asInt();
		updateHeight();
		_modified = true;
		return;
	case kTheTextSize:
		setTextSize(d.asInt());
		return;
	case kTheTextStyle:
		setTextStyle(d.asString());
		return;
	case kTheAutoTab:
		if (d.asInt())
			_textFlags |= kTextFlagAutoTab;
		else
			_textFlags &= ~kTextFlagAutoTab;

		return;
	case kTheBorder:
		_borderSize = d.asInt();
		setModified(true);
		return;
	case kTheBoxDropShadow:
		_boxShadow = d.asInt();
		setModified(true);
		return;
	case kTheBoxType:
		for (int i = 0; i < ARRAYSIZE(boxTypes); i++) {
			if (d.asString().equalsIgnoreCase(boxTypes[i])) {
				_textType = (TextType)i;
				if (g_director->getVersion() >= 700)	// Before, only a new text changes the height
					updateHeight();
				setModified(true);
				return;
			}
		}

		warning("TextCastMember::setField(): Unknown boxType %s", d.asString(true).c_str());
		return;
	case kTheDropShadow:
		_textShadow = d.asInt();
		setModified(true);
		return;
	case kTheEditable:
		_editable = d.asInt();
		setModified(true);
		return;
	case kTheLineCount:
		warning("BUILDBOT: TextCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheMargin:
		_gutterSize = d.asInt();
		setModified(true);
		return;
	case kThePageHeight:
		warning("BUILDBOT: TextCastMember::setField(): Attempt to set read-only field %s of cast %d", g_lingo->entity2str(field), _castId);
		return;
	case kTheScrollTop:
		setScroll(d.asInt());
		_isChanged = true;
		return;

	case kTheRect:
		if (d.type != RECT)
			break;

		// Text that adjusts to its contents only takes the width
		_initialRect.setWidth(d.u.farr->arr[2].asInt() - d.u.farr->arr[0].asInt());

		if (_textType == kTextTypeAdjustToFit || _type == kCastButton) {
			_initialRect.setHeight(getFullHeight());
		} else {
			_maxHeight = d.u.farr->arr[3].asInt() - d.u.farr->arr[1].asInt();
			_initialRect.setHeight(_maxHeight);
		}

		setModified(true);
		return;
	case kTheWordWrap:
		if (d.asInt())
			_textFlags &= ~kTextFlagDoNotWrap;
		else
			_textFlags |= kTextFlagDoNotWrap;

		setModified(true);
		return;
	case kTheButtonType:
		if (d.type == SYMBOL) {
			if (d.u.s->equalsIgnoreCase("pushButton")) {
				_buttonType = kTypeButton;
				setModified(true);
				return;
			} else if (d.u.s->equalsIgnoreCase("radioButton")) {
				_buttonType = kTypeRadio;
				setModified(true);
				return;
			} else if (d.u.s->equalsIgnoreCase("checkBox")) {
				_buttonType = kTypeCheckBox;
				setModified(true);
				return;
			}
		}
		warning("TextCastMember: invalid button type %s", d.asString(true).c_str());
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

// This isn't documented particularly well by the Lingo Dictionary;
// as well as letting you read/write properties on the cast member,
// Director allows you to read/write some properties to a subset of the text
// within the cast member defined by a chunk expression, e.g.:
//
// set the textStyle of char 2 to 4 of field "Pudge" to "bold"

bool TextCastMember::hasChunkField(int field) {
	switch (field) {
	case kTheColor:
	case kTheForeColor:
	case kTheTextFont:
	case kTheTextHeight:
	case kTheTextSize:
	case kTheTextStyle:
		return true;
	default:
		break;
	}
	return false;
}

Datum TextCastMember::getChunkField(int field, int start, int end) {
	Datum d;

	switch (field) {
	case kTheColor:
		d = decomposeColor(getForeColor(start, end));
		break;
	case kTheForeColor:
		d = g_director->getColorIndex(getForeColor(start, end));
		break;
	case kTheTextFont:
		d = getTextFont(start, end);
		break;
	case kTheTextHeight:
		d = getTextHeight(start);
		break;
	case kTheTextSize:
		d = getTextSize(start, end);
		break;
	case kTheTextStyle:
		d = getTextStyle(start, end);
		break;
	default:
		break;
	}

	return d;
}

bool TextCastMember::setChunkField(int field, int start, int end, const Datum &d) {
	setEdited();

	switch (field) {
	case kTheColor:
		if (const ColorObject *color = LingoValues::toColor(d)) {
			// shortcut: an rgb() is only kept as the nearest color of the palette
			byte r, g, b;
			color->getRGB(r, g, b);
			setForeColor(g_director->_wm->findBestColor(r, g, b), start, end);
		} else {
			g_lingo->lingoError("Color expected");
		}

		return true;

	case kTheForeColor:
		setForeColor(g_director->transformColor(d.asInt()), start, end);
		return true;
	case kTheTextFont:
		setTextFont(d.asString(), start, end);
		return true;
	case kTheTextHeight:
		warning("TextCastMember::setChunkField(): setting text height(line spacing) is not implemented yet");
		return false;
	case kTheTextSize:
		setTextSize(d.asInt(), start, end);
		return true;
	case kTheTextStyle:
		setTextStyle(d.asString(), start, end);
		return true;
	default:
		break;
	}

	return false;
}

void TextCastMember::writeCastData(Common::SeekableWriteStream *writeStream) {
	if (_index == -1 && !_textHeight) {
		// A new one
		if (!_initialRect.height())
			_initialRect.setHeight(getFullHeight());
		_textHeight = _initialRect.height();
		if (!_maxHeight && _cast->_version >= kFileVer300)
			_maxHeight = _textHeight;
	}

	writeStream->writeByte(_borderSize);	// 1 byte
	writeStream->writeByte(_gutterSize);	// 2 bytes
	writeStream->writeByte(_boxShadow);		// 3 bytes
	writeStream->writeByte(_textType);		// 4 bytes
	writeStream->writeSint16BE(_textAlign);		// 6 bytes

	if (_exactColors[1].isSet || _bgColorSet) {
		byte r, g, b;
		LingoValues::toColor(getColor(true))->getRGB(r, g, b);
		writeStream->writeUint16BE(r * 0x101);	// 8 bytes
		writeStream->writeUint16BE(g * 0x101);	// 10 bytes
		writeStream->writeUint16BE(b * 0x101);	// 12 bytes
	} else {
		writeStream->writeUint16BE(_bgpalinfo1);
		writeStream->writeUint16BE(_bgpalinfo2);
		writeStream->writeUint16BE(_bgpalinfo3);
	}

	writeStream->writeUint16BE(_scroll);		// 14 bytes

	Movie::writeRect(writeStream, _initialRect);	// (+8) 22 bytes
	writeStream->writeUint16BE(_maxHeight);			// 24 bytes
	writeStream->writeByte(_textShadow);			// 25 bytes
	writeStream->writeByte((_textFlags & ~1) | (_editable ? 1 : 0));				// 26 bytes

	writeStream->writeUint16BE(_textHeight);		// 28 bytes

	if (_type == kCastButton) {
		writeStream->writeUint16BE(_buttonType + 1);		// 30 bytes
	}
}

bool TextCastMember::canWriteCastData() {
	return _cast->_version >= kFileVer100;
}

bool TextCastMember::isMediaChanged() {
	if (!_loaded)
		return false;
	if (_lineSpacing != (g_director->getVersion() >= 400 ? 1 : 0))
		return true;

	for (const auto &it : _children) {
		const int stxtId = _cast->_version < kFileVer400 ? _castId : it.index;
		if (it.tag != MKTAG('S', 'T', 'X', 'T') || !_cast->_loadedStxts.contains(stxtId))
			continue;

		const Stxt *stxt = _cast->_loadedStxts.getVal(stxtId);
		return _ftext != stxt->_ftext && !(_ptext.empty() && stxt->_ptext.empty());
	}
	return isEdited() || _index == -1;
}

static Common::Array<FontStyle> readFileStyles(Cast *cast, const Common::Array<Resource> &children) {
	Common::Array<FontStyle> styles;
	for (const auto &it : children) {
		if (it.tag != MKTAG('S', 'T', 'X', 'T'))
			continue;

		Common::SeekableReadStreamEndian *stream = cast->getResource(it.tag, it.index);
		if (!stream)
			continue;

		stream->skip(4);
		stream->seek(12 + stream->readUint32BE());

		for (int i = stream->readUint16BE(); i > 0 && stream->pos() + 20 <= stream->size(); i--) {
			FontStyle style;
			style.read(*stream, cast);
			styles.push_back(style);
		}

		delete stream;
	}

	return styles;
}

void TextCastMember::setSavedFont(FontStyle &style, const Common::Array<FontStyle> &fileStyles) {
	int oldId = -1;
	for (const auto &it : fileStyles) {
		if (it.fontId != style.fontId)
			continue;
		if (oldId == -1)
			oldId = it.fileFontId;

		if (it.fontSize == style.fontSize && it.textSlant == style.textSlant) {
			oldId = it.fileFontId;
			style.height = it.height;
			style.ascent = it.ascent;
			break;
		}
	}

	if (!style.height) {
		Graphics::MacFont macFont(style.fontId, style.fontSize, style.textSlant);
		if (const Graphics::Font *font = g_director->_wm->_fontMan->getFont(&macFont)) {
			style.height = font->getFontHeight();
			style.ascent = font->getFontAscent();
		}
	}

	if (_lineSpacing > 1)
		style.height = _lineSpacing;
	style.fileFontId = _cast->getFileFont(style.fontId, style.fontSize, oldId);
}

void TextCastMember::writeMedia(Common::Array<SavedChunk> &media) {
	load();

	const Common::Array<FontStyle> fileStyles = readFileStyles(_cast, _children);
	Common::Array<FontStyle> styles;
	Common::String text;
	Common::U32String part;
	FontStyle style;

	for (uint i = 0; i < _ftext.size(); i++) {
		if (_ftext[i] != '\001' || i + 1 >= _ftext.size()) {
			part += _ftext[i] == '\n' ? '\r' : _ftext[i];
			continue;
		}

		if (_ftext[i + 1] != '\016' || i + 24 > _ftext.size()) {
			// Two of them stand for the character
			part += _ftext[i++];
			continue;
		}

		text += _cast->encodeFontText(part, style.fileFontId, style.fontId);
		part.clear();

		uint16 slant;
		const Common::U32String data = _ftext.substr(i + 2, 22);
		const Common::u32char_type_t *s = data.c_str();
		s = Graphics::readHex(&style.fontId, s, 4);
		s = Graphics::readHex(&slant, s, 2);
		s = Graphics::readHex(&style.fontSize, s, 4);
		s = Graphics::readHex(&style.r, s, 4);
		s = Graphics::readHex(&style.g, s, 4);
		s = Graphics::readHex(&style.b, s, 4);
		style.textSlant = slant;
		style.formatStartOffset = text.size();

		FontStyle saved = style;
		saved.height = saved.ascent = 0;
		setSavedFont(saved, fileStyles);
		style.fileFontId = saved.fileFontId;

		// Director does not read a text with two styles at the same position
		if (!styles.empty() && styles.back().formatStartOffset == saved.formatStartOffset)
			styles.pop_back();
		styles.push_back(saved);
		i += 23;
	}

	text += _cast->encodeFontText(part, style.fileFontId, style.fontId);

	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	stream.writeUint32BE(12);	// Size of the header
	stream.writeUint32BE(text.size());
	stream.writeUint32BE(styles.size() * 20 + 2);
	stream.writeString(text);
	stream.writeUint16BE(styles.size());

	for (auto &it : styles)
		it.write(&stream);
	media.push_back(SavedChunk(MKTAG('S', 'T', 'X', 'T'), stream));
}

}	// End of namespace Director

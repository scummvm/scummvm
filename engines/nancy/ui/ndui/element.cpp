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

#include "graphics/font.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/font.h"
#include "engines/nancy/util.h"

#include "engines/nancy/misc/hypertext.h"

#include "engines/nancy/ui/ndui/element.h"

namespace Nancy {
namespace UI {
namespace NDUI {

static const uint32 kDefaultColor = 0xFFFFFFFF;
static const uint32 kDefaultDisabledColor = 0xC8808080;

// How wide a line of text that doesn't get wrapped can be laid out
static const int kSingleLineWidth = 1024;

// Lays out text, with its markup, in the font and color of an element. The
// games draw it with DrawText, which keeps the spaces a line starts with: the
// ingredients in the orders of Nancy21's snack bar (scene 4210) are indented.
class ElementText : public Misc::HypertextParser {
public:
	enum Alignment {
		kAlignLeft		= 0,
		kAlignRight		= 1,
		kAlignCenter	= 2
	};

	ElementText() {
		_keepsLeadingSpaces = true;
	}

	const Graphics::ManagedSurface &render(const Common::String &text, int width, int height, uint fontID, byte r, byte g, byte b, int32 alignment, ControlState state) {
		_fullSurface.create(width, height, g_nancy->_graphics->getTransparentPixelFormat());
		_fullSurface.clear(0);

		// The control states and the font color states come in the same order
		_fontColorState = (FontColorState)state;

		if (alignment == kAlignCenter) {
			_defaultJustification = kJustifyCenter;
		} else if (alignment == kAlignRight) {
			_defaultJustification = kJustifyRight;
		}

		setDefaultTextRGB(r, g, b);
		addTextLine(text);
		drawAllText(Common::Rect(width, height), 0, fontID, fontID);
		return _fullSurface;
	}

	// How wide the text drawn by render() is
	int getDrawnWidth() const {
		for (int x = _fullSurface.w - 1; x >= 0; --x) {
			for (int y = 0; y < _fullSurface.h; ++y) {
				byte a, r, g, b;
				_fullSurface.format.colorToARGB(_fullSurface.getPixel(x, y), a, r, g, b);
				if (a) {
					return x + 1;
				}
			}
		}

		return 0;
	}

	// The height of the text when it gets wrapped to a width
	int measureHeight(const Common::String &text, int width, uint fontID) {
		_fullSurface.create(width, 1, g_nancy->_graphics->getTransparentPixelFormat());
		addTextLine(text);
		drawAllText(Common::Rect(width, 1), 0, fontID, fontID);

		// Every text gets an empty line after it
		return (_numDrawnLines - 1) * _lastLineStep;
	}
};

void Element::read(Common::SeekableReadStream &stream) {
	Common::String textureName;
	Common::Rect src;
	readFilename(stream, textureName);
	readExclusiveRect(stream, src);
	setTexture(textureName, src);

	_colors[kStateNormal] = stream.readUint32BE();
	_colors[kStateDisabled] = stream.readUint32BE();
	_colors[kStateMouseOver] = stream.readUint32BE();
	_colors[kStatePressed] = stream.readUint32BE();

	readFilename(stream, _fontName);
	if (stream.readByte()) {
		_fontName += "_Bold";
	}

	_horizontalAlignment = stream.readSint32LE();
	_verticalAlignment = stream.readSint32LE();
	_wordWrap = stream.readByte();

	setFontColors(stream.readUint32BE());
	_fontColors[kStateDisabled] = stream.readUint32BE();
	_fontColors[kStateMouseOver] = stream.readUint32BE();
	_fontColors[kStatePressed] = stream.readUint32BE();

	if (g_nancy->getGameType() >= kGameTypeNancy17) {
		_hasTextShadow = stream.readByte();
	}
}

void Element::setTexture(const Common::String &textureName, const Common::Rect &src) {
	_textureName = textureName;
	_src = src;

	for (uint i = 0; i < kNumStates; ++i) {
		_colors[i] = kDefaultColor;
	}

	_colors[kStateDisabled] = kDefaultDisabledColor;
	_colors[kStateHidden] = 0;
}

void Element::setFontColors(uint32 normalColor) {
	for (uint i = 0; i < kNumStates; ++i) {
		_fontColors[i] = normalColor;
	}

	_fontColors[kStateDisabled] = kDefaultDisabledColor;
	_fontColors[kStateHidden] = 0;
}

void Element::moveFontTo(Element &other) {
	other._fontName = _fontName;
	other._horizontalAlignment = _horizontalAlignment;
	other._verticalAlignment = _verticalAlignment;
	other._wordWrap = _wordWrap;
	for (uint i = 0; i < kNumStates; ++i) {
		other._fontColors[i] = _fontColors[i];
	}

	setFontColors(0);
}

bool Element::blend(ControlState state, float seconds, float rate) {
	_state = state;
	float amount = getBlendAmount(seconds, rate);
	bool changed = blendColor(_current, _colors[state], amount);
	changed |= blendColor(_currentFont, _fontColors[state], amount);
	return changed;
}

bool Element::hasReached(ControlState state) const {
	const uint32 current = ((uint32)colorChannelToByte(_current[0]) << 24) | ((uint32)colorChannelToByte(_current[1]) << 16) |
		((uint32)colorChannelToByte(_current[2]) << 8) | colorChannelToByte(_current[3]);
	return current == _colors[state];
}

// Samples a texture between its four nearest pixels, like a Direct3D sampler with
// linear filtering does, at a position in pixels where pixel centers are at .5
static void sampleBilinear(const Graphics::ManagedSurface &texture, double x, double y, byte &a, byte &r, byte &g, byte &b) {
	x -= 0.5;
	y -= 0.5;
	const int x0 = (int)floor(x);
	const int y0 = (int)floor(y);
	const double fx = x - x0;
	const double fy = y - y0;

	double channels[4] = { 0.0, 0.0, 0.0, 0.0 };
	for (int i = 0; i < 4; ++i) {
		const int px = CLIP<int>(x0 + (i & 1), 0, texture.w - 1);
		const int py = CLIP<int>(y0 + (i >> 1), 0, texture.h - 1);
		const double weight = ((i & 1) ? fx : 1.0 - fx) * ((i >> 1) ? fy : 1.0 - fy);

		byte pa, pr, pg, pb;
		texture.format.colorToARGB(texture.getPixel(px, py), pa, pr, pg, pb);
		channels[0] += pa * weight;
		channels[1] += pr * weight;
		channels[2] += pg * weight;
		channels[3] += pb * weight;
	}

	a = (byte)CLIP<int>((int)(channels[0] + 0.5), 0, 255);
	r = (byte)CLIP<int>((int)(channels[1] + 0.5), 0, 255);
	g = (byte)CLIP<int>((int)(channels[2] + 0.5), 0, 255);
	b = (byte)CLIP<int>((int)(channels[3] + 0.5), 0, 255);
}

// The texture is stretched to fill the destination, and tinted by the current color.
// Nancy16 to Nancy21 draw it through a D3DX sprite, whose Begin sets linear
// filtering, so a texture drawn at another size is smoothed.
void Element::drawSprite(Graphics::ManagedSurface &surface, const Common::Rect &src, const Common::Rect &dest, const Graphics::ManagedSurface &texture) const {
	byte tintA = colorChannelToByte(_current[0]);
	if (tintA == 0 || src.isEmpty() || dest.isEmpty()) {
		return;
	}

	byte tintR = colorChannelToByte(_current[1]);
	byte tintG = colorChannelToByte(_current[2]);
	byte tintB = colorChannelToByte(_current[3]);

	Common::Rect clipped = dest.findIntersectingRect(Common::Rect(surface.w, surface.h));

	const bool isFiltered = g_nancy->getGameType() <= kGameTypeNancy21 &&
		(src.width() != dest.width() || src.height() != dest.height());
	if (isFiltered) {
		const double scaleX = (double)src.width() / dest.width();
		const double scaleY = (double)src.height() / dest.height();
		for (int y = clipped.top; y < clipped.bottom; ++y) {
			const double srcY = src.top + (y - dest.top + 0.5) * scaleY;
			for (int x = clipped.left; x < clipped.right; ++x) {
				const double srcX = src.left + (x - dest.left + 0.5) * scaleX;

				byte a, r, g, b;
				sampleBilinear(texture, srcX, srcY, a, r, g, b);
				a = a * tintA / 255;
				if (a != 0) {
					blendPixel(surface, x, y, a, r * tintR / 255, g * tintG / 255, b * tintB / 255);
				}
			}
		}

		return;
	}

	for (int y = clipped.top; y < clipped.bottom; ++y) {
		int srcY = src.top + (y - dest.top) * src.height() / dest.height();
		for (int x = clipped.left; x < clipped.right; ++x) {
			int srcX = src.left + (x - dest.left) * src.width() / dest.width();
			if (srcX < 0 || srcY < 0 || srcX >= texture.w || srcY >= texture.h) {
				continue;
			}

			byte a, r, g, b;
			texture.format.colorToARGB(texture.getPixel(srcX, srcY), a, r, g, b);
			a = a * tintA / 255;
			if (a != 0) {
				blendPixel(surface, x, y, a, r * tintR / 255, g * tintG / 255, b * tintB / 255);
			}
		}
	}
}

int Element::measureTextHeight(const Common::String &text, int width) const {
	int fontID = g_nancy->_graphics->getFontID(_fontName);
	if (text.empty() || width <= 0 || fontID < 0 || !g_nancy->_graphics->getFont((uint)fontID)->getSystemFont()) {
		return 0;
	}

	ElementText layout;
	return layout.measureHeight(text, width, (uint)fontID);
}

int Element::getDrawnTextHeight(const Common::String &text, int width) const {
	if (_wordWrap) {
		return measureTextHeight(text, width);
	}

	return text.contains("<n>") ? measureTextHeight(text, kSingleLineWidth) : getFontHeight();
}

const Graphics::Font *Element::getSystemFont() const {
	const Font *font = g_nancy->_graphics->getFont(_fontName);
	return font ? font->getSystemFont() : nullptr;
}

int Element::getFontHeight() const {
	const Font *font = g_nancy->_graphics->getFont(_fontName);
	return font && font->getSystemFont() ? font->getSystemFont()->getFontHeight() : 0;
}

void Element::drawText(Graphics::ManagedSurface &surface, const Common::String &text, const Common::Rect &dest, bool shadow) const {
	drawText(surface, text, dest, _currentFont, _state, shadow);
}

void Element::drawText(Graphics::ManagedSurface &surface, const Common::String &text, const Common::Rect &dest, const float *color, ControlState state, bool shadow) const {
	byte alpha = colorChannelToByte(color[0]);
	int fontID = g_nancy->_graphics->getFontID(_fontName);
	if (text.empty() || alpha == 0 || dest.isEmpty() || fontID < 0 || !g_nancy->_graphics->getFont((uint)fontID)->getSystemFont()) {
		return;
	}

	// Text kept on a single line is laid out as wide as it gets, and then aligned
	// in the rect. Wrapped text is aligned up and down in the rect like it. Text
	// isn't cut off by a rect that is too low for it: the goal of Lights, Camera,
	// Curses has two lines in the height of one.
	const int textHeight = getDrawnTextHeight(text, dest.width());
	const bool hasSeveralLines = !_wordWrap && text.contains("<n>");
	ElementText layout;
	const int renderHeight = MAX<int>(dest.height(), textHeight);
	const Graphics::ManagedSurface &rendered = layout.render(text, _wordWrap ? dest.width() : kSingleLineWidth, renderHeight, (uint)fontID,
		colorChannelToByte(color[1]), colorChannelToByte(color[2]), colorChannelToByte(color[3]),
		_wordWrap || hasSeveralLines ? _horizontalAlignment : (int32)ElementText::kAlignLeft, state);

	int left = dest.left;
	int width = rendered.w;
	int top = dest.top;
	if (!_wordWrap) {
		// Each of several lines is aligned by itself, in the whole width laid out
		if (!hasSeveralLines) {
			width = layout.getDrawnWidth();
		}

		if (_horizontalAlignment == ElementText::kAlignCenter) {
			left += (dest.width() - width) / 2;
		} else if (_horizontalAlignment == ElementText::kAlignRight) {
			left = dest.right - width;
		}
	}

	if (_verticalAlignment == kAlignVCenter) {
		top += (dest.height() - textHeight) / 2;
	} else if (_verticalAlignment == kAlignBottom) {
		top += dest.height() - textHeight;
	}

	// The text gets blended in with the color's alpha. The shadow is the same shape
	// in black, one pixel down and to the right.
	for (uint pass = shadow ? 0 : 1; pass < 2; ++pass) {
		int offset = pass == 0 ? 1 : 0;
		for (int y = 0; y < rendered.h; ++y) {
			int destY = top + y + offset;
			if (destY < 0 || destY >= surface.h) {
				continue;
			}

			const int firstX = MAX<int>(0, -(left + offset));
			const int endX = MIN<int>(width, surface.w - (left + offset));
			for (int x = firstX; x < endX; ++x) {
				int destX = left + x + offset;

				byte a, r, g, b;
				rendered.format.colorToARGB(rendered.getPixel(x, y), a, r, g, b);
				a = a * alpha / 255;
				if (a == 0) {
					continue;
				}

				if (pass == 0) {
					blendPixel(surface, destX, destY, a, 0, 0, 0);
				} else {
					blendPixel(surface, destX, destY, a, r, g, b);
				}
			}
		}
	}
}

} // End of namespace NDUI
} // End of namespace UI
} // End of namespace Nancy

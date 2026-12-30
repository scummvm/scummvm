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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/debug.h"
#include "common/file.h"
#include "common/ustr.h"

#include "graphics/fontman.h"
#include "graphics/fonts/ttf.h"

#include "engines/nancy/font.h"
#include "engines/nancy/nancy.h"
#include "engines/nancy/resource/resource.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/util.h"
#include "engines/nancy/enginedata.h"

namespace Nancy {

void Font::read(Common::SeekableReadStream &stream) {
	_transColor = g_nancy->_graphics->getTransColor();
	_maxCharWidth = 0;
	_fontHeight = 0;
	uint16 numCharacters = 78;

	Common::Path imageName;
	readFilename(stream, imageName);

	g_nancy->_resource->loadImage(imageName, _image);
	_image.setTransparentColor(g_nancy->_graphics->getTransColor());

	char desc[31];
	stream.read(desc, 30);
	desc[30] = '\0';
	_description = desc;

	_color0CoordsOffset.x = stream.readUint32LE();
	_color0CoordsOffset.y = stream.readUint32LE();
	_color1CoordsOffset.x = stream.readUint32LE();
	_color1CoordsOffset.y = stream.readUint32LE();

	_spaceWidth = stream.readUint16LE();
	_charSpace = stream.readSint16LE();

	_uppercaseOffset					= stream.readUint16LE();
	_lowercaseOffset					= stream.readUint16LE();
	_digitOffset						= stream.readUint16LE();
	_periodOffset						= stream.readUint16LE();
	_commaOffset						= stream.readUint16LE();
	_equalitySignOffset					= stream.readUint16LE();
	_colonOffset						= stream.readUint16LE();
	_dashOffset							= stream.readUint16LE();
	_questionMarkOffset					= stream.readUint16LE();
	_exclamationMarkOffset				= stream.readUint16LE();
	_percentOffset						= stream.readUint16LE();
	_ampersandOffset					= stream.readUint16LE();
	_asteriskOffset						= stream.readUint16LE();
	_leftBracketOffset					= stream.readUint16LE();
	_rightBracketOffset					= stream.readUint16LE();
	_plusOffset							= stream.readUint16LE();
	_apostropheOffset					= stream.readUint16LE();
	_semicolonOffset					= stream.readUint16LE();
	_slashOffset						= stream.readUint16LE();

	if (isCyrillicGame()) {
		// Only extract the uppercase offset, since the letters are in order in the FONT data,
		// with lowercase directly following uppercase. The first offset can't be used for
		// lowercase letters: in nancy8 it still points to a Latin glyph
		stream.skip(74);
		_cyrillicUppercaseOffset 		= stream.readUint16LE();
		_cyrillicLowercaseOffset 		= _cyrillicUppercaseOffset + 32;
		stream.skip(2);

		numCharacters = 179;
	} else {
		if (g_nancy->getGameType() >= kGameTypeNancy6) {
			// Nancy6 added more characters to its fonts
			_aWithGraveOffset 					= stream.readUint16LE();
			_cWithCedillaOffset					= stream.readUint16LE();
			_eWithGraveOffset 					= stream.readUint16LE();
			_eWithAcuteOffset 					= stream.readUint16LE();
			_eWithCircumflexOffset				= stream.readUint16LE();
			_eWithDiaeresisOffset				= stream.readUint16LE();
			_oWithCircumflexOffset				= stream.readUint16LE();
			_uppercaseAWithGraveOffset			= stream.readUint16LE();
			_aWithCircumflexOffset				= stream.readUint16LE();
			_iWithCircumflexOffset				= stream.readUint16LE();
			_uWithGraveOffset 					= stream.readUint16LE();
			if (g_nancy->getGameLanguage() == Common::FR_FRA)
				_uppercaseCWithCedillaOffset	= stream.readUint16LE();
			else
				_uppercaseAWithDiaeresisOffset	= stream.readUint16LE();
			_aWithDiaeresisOffset				= stream.readUint16LE();
			if (g_nancy->getGameLanguage() == Common::FR_FRA)
				_uWithCircumflexOffset			= stream.readUint16LE();
			else
				_uppercaseOWithDiaeresisOffset 	= stream.readUint16LE();
			_oWithDiaeresisOffset				= stream.readUint16LE();
			_uppercaseUWithDiaeresisOffset		= stream.readUint16LE();
			_uWithDiaeresisOffset				= stream.readUint16LE();
			_invertedExclamationMarkOffset		= stream.readUint16LE();
			_invertedQuestionMarkOffset			= stream.readUint16LE();
			_uppercaseNWithTildeOffset			= stream.readUint16LE();
			_nWithTildeOffset					= stream.readUint16LE();
			_uppercaseEWithAcuteOffset			= stream.readUint16LE();
			_aWithAcuteOffset					= stream.readUint16LE();
			_iWithAcuteOffset					= stream.readUint16LE();
			_oWithAcuteOffset					= stream.readUint16LE();
			_uWithAcuteOffset					= stream.readUint16LE();
			_eszettOffset						= stream.readUint16LE();

			numCharacters = 105;
		}

		if (g_nancy->getGameType() >= kGameTypeNancy10) {
			// Nancy10 added even more characters to its fonts
			_underscoreOffset				= stream.readUint16LE();
			if (g_nancy->getGameLanguage() == Common::FR_FRA) {
				_oeLigatureOffset			= stream.readUint16LE();
				_iWithDiaeresisOffset		= stream.readUint16LE();
			} else {
				_uppercaseAWithDotOffset	= stream.readUint16LE();
				_aWithDotOffset				= stream.readUint16LE();
			}
			_hashOffset						= stream.readUint16LE();
			_dollarOffset					= stream.readUint16LE();
			_lessThanOffset					= stream.readUint16LE();
			_greaterThanOffset				= stream.readUint16LE();
			_leftCurlyBracketOffset			= stream.readUint16LE();
			_rightCurlyBracketOffset		= stream.readUint16LE();
			_euroOffset						= stream.readUint16LE();

			numCharacters = 115;
		}

		if (g_nancy->getGameType() >= kGameTypeNancy15) {
			// Nancy15 added two more characters. Their glyphs are only present in a few of the fonts
			_caretOffset					= stream.readUint16LE();
			_atSignOffset					= stream.readUint16LE();

			numCharacters = 117;
		}
	}

	_characterRects.resize(numCharacters);
	for (uint i = 0; i < numCharacters; ++i) {
		Common::Rect &cur = _characterRects[i];
		readRect(stream, cur);

		if (g_nancy->getGameType() == kGameTypeVampire) {
			++cur.bottom;
			++cur.right;
		}

		_maxCharWidth = MAX<int>(cur.width(), _maxCharWidth);
		_fontHeight = MAX<int>(cur.height(), _fontHeight);
	}

	if (g_nancy->getGameType() >= kGameTypeNancy6) {
		_fontHeight = (getCharWidth('o') - 1) * 2;
	}

	_textboxData = GetEngineData(TBOX);
	assert(_textboxData);
}

void Font::setSystemFont(const Common::String &name, const Common::String &faceName, int32 height, int32 weight, const Common::Path &fileName) {
	_description = name;
	_widthScale = 1.0f;

#ifdef USE_FREETYPE2
	// Snapping the strokes to whole pixels, like Windows does, keeps small text from looking thin and faint
	const Graphics::TTFRenderMode kRenderMode = Graphics::kTTFRenderModeNormalWithGridFitting;

	// The font takes every byte of the text as a Latin-1 character, unless told
	// otherwise. The Russian games keep their text in Windows-1251.
	uint32 codePageMapping[256];
	const uint32 *mapping = nullptr;
	if (isCyrillicGame()) {
		codePageMapping[0] = 0;
		for (uint i = 1; i < 256; ++i) {
			const char chr[2] = { (char)i, '\0' };
			codePageMapping[i] = Common::U32String(chr, Common::kWindows1251)[0];
		}
		mapping = codePageMapping;
	}

	// A font file that comes with the game takes the place of the Windows font
	if (!fileName.empty()) {
		Common::File *file = new Common::File();
		if (file->open(fileName)) {
			_systemFont.reset(Graphics::loadTTFFont(file, DisposeAfterUse::YES, height, Graphics::kTTFSizeModeCell, 0, 0, kRenderMode, mapping), DisposeAfterUse::YES);
		} else {
			delete file;
		}

		if (_systemFont) {
			return;
		}

		// Nancy24 asks for Digital Display2.ttf, which doesn't come with it
		debugC(1, kDebugEngine, "Could not load font file %s", fileName.toString().c_str());
	}

	// None of the Windows fonts the game asks for (Tahoma, Arial, Courier, Lucida
	// Handwriting) ship with ScummVM. Courier gets a font of the same fixed width,
	// and the rest the same sans-serif font, italic when the name says so.
	const int32 kBoldWeight = 700;
	const bool isBold = weight >= kBoldWeight;
	const bool isItalic = faceName.hasSuffixIgnoreCase("Italic");
	const char *style = isBold ? (isItalic ? "BoldItalic" : "Bold") : (isItalic ? "Italic" : "Regular");
	const Common::String substitute = Common::String::format("Liberation%s-%s.ttf",
		faceName.hasPrefixIgnoreCase("Courier") ? "Mono" : "Sans", style);
	_systemFont.reset(Graphics::loadTTFFontFromArchive(substitute, height, Graphics::kTTFSizeModeCell, 0, 0, kRenderMode, mapping), DisposeAfterUse::YES);

	// The width of text in Tahoma, against Liberation Sans of the same height. Both
	// round their letters to whole pixels, so this changes a lot between heights.
	if (_systemFont && faceName.hasPrefixIgnoreCase("Tahoma")) {
		const int32 kFirstHeight = 8;
		const float kRegularScales[] = {
			0.98f, 0.94f, 0.84f, 0.89f, 0.94f, 0.88f, 0.95f, 0.95f, 0.90f, 0.94f,
			0.96f, 0.97f, 0.89f, 0.88f, 0.90f, 0.90f, 0.95f, 0.98f, 0.94f, 0.91f,
			0.90f, 0.94f, 0.92f, 0.93f, 0.90f, 0.90f, 0.94f, 0.94f, 0.94f
		};
		const float kBoldScales[] = {
			1.03f, 0.92f, 0.86f, 1.02f, 0.92f, 0.99f, 0.97f, 0.97f, 0.93f, 0.98f,
			0.98f, 1.03f, 0.93f, 0.93f, 0.94f, 0.95f, 1.00f, 1.02f, 0.95f, 0.96f,
			0.98f, 0.96f, 0.95f, 0.97f, 0.94f, 0.95f, 0.99f, 1.00f, 0.99f
		};

		const int32 index = height - kFirstHeight;
		if (index >= 0 && index < (int32)ARRAYSIZE(kRegularScales)) {
			_widthScale = isBold ? kBoldScales[index] : kRegularScales[index];
		} else {
			_widthScale = isBold ? 0.97f : 0.92f;
		}
	}
#endif

	if (!_systemFont) {
		warning("Could not load a substitute for font %s (%s, height %d, weight %d)", _description.c_str(), faceName.c_str(), height, weight);
		_systemFont.reset(FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont), DisposeAfterUse::NO);
	}
}

int Font::getCharWidth(uint32 chr) const {
	if (_systemFont) {
		return _systemFont->getCharWidth(chr);
	}

	return getCharacterSourceRect(chr).width() + _charSpace;
}

int Font::getLineHeight() const {
	if (_systemFont) {
		return _systemFont->getFontHeight();
	}

	return _characterRects.empty() ? getFontHeight() : _characterRects[0].height();
}

void Font::drawChar(Graphics::Surface *dst, uint32 chr, int x, int y, uint32 color) const {
	if (_systemFont) {
		_systemFont->drawChar(dst, chr, x, y, g_nancy->_graphics->getFontColor(color, dst->format));
		return;
	}

	Common::Rect srcRect = getCharacterSourceRect(chr);
	if (color == 0) {
		srcRect.translate(_color0CoordsOffset.x, _color0CoordsOffset.y);
	} else if (color == 1) {
		srcRect.translate(_color1CoordsOffset.x, _color1CoordsOffset.y);
	}

	uint vampireAdjust = g_nancy->getGameType() == kGameTypeVampire ? 1 : 0;
	srcRect.setWidth(MAX<int>(srcRect.width() - vampireAdjust, 0));
	uint height = srcRect.height();
	uint yOffset = getFontHeight() - height;
	srcRect.setHeight(MAX<int>(height - vampireAdjust, 0));

	// Create a wrapper ManagedSurface to handle blitting/format differences
	Graphics::ManagedSurface dest;
	dest.w = dst->w;
	dest.h = dst->h;
	dest.pitch = dst->pitch;
	dest.setPixels(dst->getPixels());
	dest.format = dst->format;

	dest.blitFrom(_image, srcRect, Common::Point(x, y + yOffset));
}

uint32 Font::getColorPixel(uint color) const {
	if (_systemFont) {
		return g_nancy->_graphics->getFontColor(color, g_nancy->_graphics->getInputPixelFormat());
	}

	// The glyphs are pre-colored in the atlas (two color variants selected by
	// the color-coordinate offsets, mirroring drawChar). Scan a solid glyph for
	// the first non-transparent pixel to recover the color an underline should
	// use to match the text.
	Common::Rect src = getCharacterSourceRect('l');
	if (color == 0) {
		src.translate(_color0CoordsOffset.x, _color0CoordsOffset.y);
	} else if (color == 1) {
		src.translate(_color1CoordsOffset.x, _color1CoordsOffset.y);
	}

	const Graphics::Surface &surf = _image.rawSurface();
	for (int yy = src.top; yy < src.bottom; ++yy) {
		for (int xx = src.left; xx < src.right; ++xx) {
			if (xx < 0 || yy < 0 || xx >= surf.w || yy >= surf.h) {
				continue;
			}
			const void *p = surf.getBasePtr(xx, yy);
			const uint32 px = surf.format.bytesPerPixel == 2 ? *(const uint16 *)p : *(const uint32 *)p;
			if (px != _transColor) {
				return px;
			}
		}
	}

	return _transColor;
}

void Font::wordWrap(const Common::String &str, int maxWidth, Common::Array<Common::String> &lines, int initWidth) const {
	Common::String temp;
	for (const char *c = str.begin(); c != str.end(); ++c) {
		if (*c == '\n') {
			lines.push_back(temp);
			temp.clear();
			continue;
		}

		temp += *c;
		int size = getStringWidth(temp) + (lines.size() == 0 ? initWidth : 0);
		if (size > maxWidth) {
			// Roll back to the previous space so the wrap falls on a word
			// boundary. The character that overflowed is dropped from temp
			// and `c` is rewound so the outer ++c re-reads it on the next
			// line.
			temp.deleteLastChar();
			--c;
			int rewound = 1;
			while (temp.size() && temp.lastChar() != ' ') {
				temp.deleteLastChar();
				--c;
				++rewound;
			}

			if (temp.empty()) {
				// Word longer than the line width — break at the character
				// before the overflow so we make forward progress instead
				// of looping forever on the same char.
				for (int i = 0; i < rewound; ++i) {
					++c;
					temp += *c;
				}
				temp.deleteLastChar();
				--c;
			}

			lines.push_back(temp);
			temp.clear();
		}
	}

	if (temp.size()) {
		lines.push_back(temp);
	}
}

Common::Rect Font::getCharacterSourceRect(char chr) const {
	// Map a character to its source rect inside the font data.
	// The original engine devs had some _interesting_ ideas on how to store font data,
	// which makes the ridiculous switch statements below a necessity
	using namespace Common;
	int offset = -1;
	Common::Rect ret;

	if ((uint8)chr > 127) {
		bool selectedRussian = false;
		if (isCyrillicGame()) {
			// Handle Russian strings in nancy5 and up, which use Windows-1251 encoding
			// (except for nancy6, which goes back to latinizing russian)
			// We cannot rely on isUpper/isLower, since they use the C locale settings
			if ((uint8)chr >= 0xC0 && (uint8)chr <= 0xDF) {
				// capital letters
				offset = (uint8)chr + _cyrillicUppercaseOffset - 0xC0;
				selectedRussian = true;
			} else if ((uint8)chr >= 0xE0) {
				offset = (uint8)chr + _cyrillicLowercaseOffset - 0xE0;
				selectedRussian = true;
			}
		}

		if (!selectedRussian) {
			// Nancy6 introduced extended ASCII characters
			switch (chr) {
			case '\xe0':
				offset = _aWithGraveOffset;
				break;
			case '\xe7':
				offset = _cWithCedillaOffset;
				break;
			case '\xe8':
				offset = _eWithGraveOffset;
				break;
			case '\xe9':
				offset = _eWithAcuteOffset;
				break;
			case '\xea':
				offset = _eWithCircumflexOffset;
				break;
			case '\xeb':
				offset = _eWithDiaeresisOffset;
				break;
			case '\xf4':
				offset = _oWithCircumflexOffset;
				break;
			case '\xc0':
				offset = _uppercaseAWithGraveOffset;
				break;
			case '\xe2':
				offset = _aWithCircumflexOffset;
				break;
			case '\xee':
				offset = _iWithCircumflexOffset;
				break;
			case '\xf9':
				offset = _uWithGraveOffset;
				break;
			case '\xc4':
				offset = _uppercaseAWithDiaeresisOffset;
				break;
			case '\xe4':
				offset = _aWithDiaeresisOffset;
				break;
			case '\xd6':
				offset = _uppercaseOWithDiaeresisOffset;
				break;
			case '\xf6':
				offset = _oWithDiaeresisOffset;
				break;
			case '\xdc':
				offset = _uppercaseUWithDiaeresisOffset;
				break;
			case '\xfc':
				offset = _uWithDiaeresisOffset;
				break;
			case '\xa1':
				offset = _invertedExclamationMarkOffset;
				break;
			case '\xbf':
				offset = _invertedQuestionMarkOffset;
				break;
			case '\xd1':
				offset = _uppercaseNWithTildeOffset;
				break;
			case '\xf1':
				offset = _nWithTildeOffset;
				break;
			case '\xc9':
				offset = _uppercaseEWithAcuteOffset;
				break;
			case '\xe1':
				offset = _aWithAcuteOffset;
				break;
			case '\xed':
				offset = _iWithAcuteOffset;
				break;
			case '\xf3':
				offset = _oWithAcuteOffset;
				break;
			case '\xfa':
				offset = _uWithAcuteOffset;
				break;
			case '\xdf':
				offset = _eszettOffset;
				break;
			case '\x92':
				if (g_nancy->getGameType() == kGameTypeNancy4) {
					// Improvement: we fix a specific broken string in nancy4 ("It's too dark..." when entering a dark staircase)
					offset = _apostropheOffset;
				} else {
					offset = -1;
				}
				break;
			case '\xc7':
				offset = _uppercaseCWithCedillaOffset;
				break;
			case '\xfb':
				offset = _uWithCircumflexOffset;
				break;
			case '\xef':
				offset = _iWithDiaeresisOffset;
				break;
			case '\x80':
				offset = _euroOffset;
				break;
			case '\xc5':
				offset = _uppercaseAWithDotOffset;
				break;
			case '\xe5':
				offset = _aWithDotOffset;
				break;
			case '\x9c':
				offset = _oeLigatureOffset;
				break;
			default:
				offset = -1;
				break;
			}
		}
	} else if (isUpper(chr)) {
		offset = chr + _uppercaseOffset - 0x41;
	} else if (isLower(chr)) {
		offset = chr + _lowercaseOffset - 0x61;
	} else if (isDigit(chr)) {
		offset = chr + _digitOffset - 0x30;
	} else if (chr == '\t') {
		ret.setWidth((_spaceWidth - 1) * _textboxData->tabWidth);
		return ret;
	} else if (isSpace(chr)) {
		ret.setWidth(_spaceWidth - 1);
		return ret;
	} else if (isPunct(chr)) {
		switch (chr) {
		case '.':
			offset = _periodOffset;
			break;
		case ',':
			offset = _commaOffset;
			break;
		case '=':
			offset = _equalitySignOffset;
			break;
		case ':':
			offset = _colonOffset;
			break;
		case '-':
			offset = _dashOffset;
			break;
		case '?':
			offset = _questionMarkOffset;
			break;
		case '!':
			offset = _exclamationMarkOffset;
			break;
		case '%':
			offset = _percentOffset;
			break;
		case '&':
			offset = _ampersandOffset;
			break;
		case '*':
			offset = _asteriskOffset;
			break;
		case '(':
			offset = _leftBracketOffset;
			break;
		case ')':
			offset = _rightBracketOffset;
			break;
		case '+':
			offset = _plusOffset;
			break;
		case '\'':
			offset = _apostropheOffset;
			break;
		case ';':
			offset = _semicolonOffset;
			break;
		case '/':
			offset = _slashOffset;
			break;
		// ASCII punctuation whose glyphs were added in nancy10. These are < 128,
		// so they belong here rather than in the extended-ASCII switch above.
		case '_':
			offset = _underscoreOffset;
			break;
		case '#':
			offset = _hashOffset;
			break;
		case '$':
			offset = _dollarOffset;
			break;
		case '<':
			offset = _lessThanOffset;
			break;
		case '>':
			offset = _greaterThanOffset;
			break;
		case '{':
			offset = _leftCurlyBracketOffset;
			break;
		case '}':
			offset = _rightCurlyBracketOffset;
			break;
		// ASCII punctuation whose glyphs were added in nancy15
		case '^':
			offset = _caretOffset;
			break;
		case '@':
			offset = _atSignOffset;
			break;
		default:
			break;
		}
	}

	if (offset == -1) {
		// There is at least one malformed string in nancy4 that will reach this.
		// Also, this helps support displaying saves that were originally made in the GMM
		// inside the in-game load/save menu, since those _may_ contain characters not present in the font

		// When reaching an invalid char, the original engine repeated the last printed character,
		// but we print a question mark instead.
		offset = _questionMarkOffset;
	}

	ret = _characterRects[offset];
	return ret;
}

} // End of namespace Nancy

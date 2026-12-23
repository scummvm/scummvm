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
#include "common/tokenizer.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/graphics.h"
#include "engines/nancy/resource/resource.h"
#include "engines/nancy/font.h"

#include "engines/nancy/misc/hypertext.h"

namespace Nancy {
namespace Misc {

struct MetaInfo {
	enum Type { kColor, kFont, kMark, kHotspot, kUnderline, kJustify, kImage };

	Type type;
	uint numChars;
	byte index;
};

void HypertextParser::initSurfaces(uint width, uint height, const Graphics::PixelFormat &format, uint32 backgroundColor, uint32 highlightBackgroundColor) {
	_backgroundColor = backgroundColor;
	_highlightBackgroundColor = highlightBackgroundColor;
	_fullSurface.create(width, height, format);
	_fullSurface.clear(backgroundColor);
	_textHighlightSurface.create(width, height, format);
	_textHighlightSurface.clear(highlightBackgroundColor);
}

void HypertextParser::addTextLine(const Common::String &text) {
	_textLines.push_back(text);
	_needsTextRedraw = true;
}

void HypertextParser::addImage(uint16 lineID, const Common::Rect &src) {
	_imageLineIDs.push_back(lineID);
	_imageSrcs.push_back(src);
}

void HypertextParser::setImageName(const Common::Path &name) {
	_imageName = name;
}

void HypertextParser::setDefaultTextRGB(byte r, byte g, byte b) {
	_defaultTextRGB[0] = r;
	_defaultTextRGB[1] = g;
	_defaultTextRGB[2] = b;
	_hasDefaultTextRGB = true;
}

void HypertextParser::drawTextRun(Graphics::ManagedSurface &surface, const Font *font, const Common::String &text, int x, int y, int width, int colorID, float scale) const {
	const Graphics::Font *systemFont = font->getSystemFont();
	if (systemFont && scale < 1.0f) {
		// Drawn at its own width over a copy of what is under it, then squeezed in place
		const int textWidth = systemFont->getStringWidth(text);
		const int textHeight = font->getFontHeight();
		Common::Rect area(x, y, x + textWidth, y + textHeight);
		area.clip(Common::Rect(surface.w, surface.h));
		if (area.isEmpty()) {
			return;
		}

		Graphics::ManagedSurface unscaled(area.width(), area.height(), surface.format);
		unscaled.blitFrom(surface, area, Common::Point());
		systemFont->drawString(&unscaled, text, 0, 0, area.width(), getColorPixel(font, colorID));

		const int scaledWidth = MAX<int>((int)(area.width() * scale), 1);
		surface.blitFrom(unscaled, Common::Rect(area.width(), area.height()),
			Common::Rect(area.left, area.top, area.left + scaledWidth, area.bottom));
	} else if (systemFont) {
		systemFont->drawString(&surface, text, x, y, width, getColorPixel(font, colorID));
	} else {
		font->drawString(&surface, text, x, y, width, colorID);
	}
}

uint32 HypertextParser::getColorPixel(const Font *font, int colorID) const {
	if (colorID == kDefaultRGB) {
		return _fullSurface.format.ARGBToColor(255, _defaultTextRGB[0], _defaultTextRGB[1], _defaultTextRGB[2]);
	}

	if (font->getSystemFont()) {
		return g_nancy->_graphics->getFontColor(colorID, _fullSurface.format, _fontColorState);
	}

	return font->getColorPixel(colorID);
}

static uint lineStep(const Font *font) {
	// Nancy16+ system fonts put their lines right under each other
	if (font->getSystemFont()) {
		return font->getFontHeight();
	}

	if (g_nancy->getGameType() >= kGameTypeNancy10) {
		const uint h = font->getLineHeight();
		return h + h / 9;
	}
	return font->getFontHeight();
}

// Breaks the lines only between words; a word too long for the width stays whole
// and runs past it. The lines are measured in the widths of the font the game
// asked for, so they break where they do in the game.
static void wrapWholeWords(const Font *font, const Common::String &text, int maxWidth, Common::Array<Common::String> &lines) {
	Common::String line;
	uint pos = 0;
	while (pos < text.size()) {
		if (text[pos] == '\n') {
			lines.push_back(line);
			line.clear();
			++pos;
			continue;
		}

		// The spaces before a word go with it
		uint end = pos;
		while (end < text.size() && text[end] == ' ') {
			++end;
		}
		while (end < text.size() && text[end] != ' ' && text[end] != '\n') {
			++end;
		}

		Common::String word = text.substr(pos, end - pos);
		if (!line.empty() && font->getStringWidth(line + word) * font->getWidthScale() > maxWidth) {
			lines.push_back(line);
			line.clear();
		}

		line += word;
		pos = end;
	}

	lines.push_back(line);
}

void HypertextParser::drawAllText(const Common::Rect &textBounds, uint leftOffsetNonNewline, uint fontID, uint highlightFontID) {
	using namespace Common;

	const Font *font = nullptr;
	const Font *highlightFont = nullptr;
	Graphics::ManagedSurface image;

	_numDrawnLines = 0;

	if (_recordMarkHotspots) {
		_markHotspots.clear();
	}

	if (!_imageName.empty()) {
		g_nancy->_resource->loadImage(_imageName, image);
	}

	for (uint lineID = 0; lineID < _textLines.size(); ++lineID) {
		Common::String currentLine;
		bool hasHotspot = false;
		Rect hotspot;
		Common::Queue<MetaInfo> metaInfo;
		Common::Queue<uint16> newlineTokens;
		newlineTokens.push(0);
		int curFontID = fontID;
		uint numNonSpaceChars = 0;
		bool hasMark = false;
		Common::Array<InlineImage> inlineImages;

		// Token braces plus invalid characters that are known to appear in strings
		Common::StringTokenizer tokenizer(_textLines[lineID], "<>\"");

		Common::String curToken;
		bool reachedEndTag = false;
		while(!tokenizer.empty() && !reachedEndTag) {
			curToken = tokenizer.nextToken();

			if (tokenizer.delimitersAtTokenBegin().lastChar() == '<' && tokenizer.delimitersAtTokenEnd().firstChar() == '>') {
				switch (curToken.firstChar()) {
				case 'i' :
					if (curToken.size() > 1) {
						// Inline image: <iNAME,left,top,right,bottom>; a left of -1 means the whole image
						Common::StringTokenizer imageTokenizer(curToken.substr(1), ",");
						InlineImage inlineImage;
						inlineImage.name = Common::Path(imageTokenizer.nextToken());

						int coords[4];
						for (uint i = 0; i < 4; ++i) {
							coords[i] = atoi(imageTokenizer.nextToken().c_str());
						}

						if (coords[0] != -1) {
							inlineImage.src = Common::Rect(coords[0], coords[1], coords[2] + 1, coords[3] + 1);
						}

						metaInfo.push({MetaInfo::kImage, numNonSpaceChars, (byte)inlineImages.size()});
						inlineImages.push_back(inlineImage);
						continue;
					}

					// CC begin
					// fall through
				case 'o' :
					// CC end
					if (curToken.size() != 1) {
						break;
					}

					continue;
				case 'e' :
					// End conversation. Originally used for quickly ending dialogue when debugging, but
					// also marks the ending of the current text line.
					if (curToken.size() != 1) {
						break;
					}

					// Ignore the rest of the text. This fixes nancy7 scene 5770
					reachedEndTag = true;
					continue;
				case 'h' :
					// Hotspot
					if (curToken.size() != 1) {
						break;
					}

					if (hasHotspot) {
						// Replace duplicate hotspot token with a newline to copy the original behavior
						currentLine += '\n';
					}

					hasHotspot = true;
					continue;
				case 'H' :
					// Hotspot inside list, begin
					if (curToken.size() != 1) {
						break;
					}

					metaInfo.push({MetaInfo::kHotspot, numNonSpaceChars, 1});
					continue;
				case 'L' :
					// Hotspot inside list, end
					if (curToken.size() != 1) {
						break;
					}

					metaInfo.push({MetaInfo::kHotspot, numNonSpaceChars, 0});
					continue;
				case 'n' :
					// Newline
					if (curToken.size() != 1) {
						break;
					}

					currentLine += '\n';
					newlineTokens.push(numNonSpaceChars);
					continue;
				case 't' :
					// Tab
					if (curToken.size() != 1) {
						break;
					}

					currentLine += '\t';
					continue;
				case 'u' :
					// Underline toggle. Paired <u> tags bracket underlined text
					// (e.g. journal cross-references).
					if (curToken.size() != 1) {
						break;
					}

					metaInfo.push({MetaInfo::kUnderline, numNonSpaceChars, 0});
					continue;
				case 'c' :
					// Color tokens
					// We keep the positions (excluding spaces) and colors of the color tokens in a queue.
					// Colors can have two digits: Nancy25 has Bess, George and Ned in <c10>-<c12>.
					if (curToken.size() != 2 && !(curToken.size() == 3 && Common::isDigit(curToken[2]))) {
						break;
					}

					metaInfo.push({MetaInfo::kColor, numNonSpaceChars, (byte)atoi(curToken.c_str() + 1)});
					continue;
				case 'f' : {
					// Font token
					// This selects a specific font ID for the following text. The credits
					// of Dossier1 are in font 27.
					if (curToken.size() != 2 && !(curToken.size() == 3 && Common::isDigit(curToken[2]))) {
						break;
					}

					const uint newFontID = atoi(curToken.c_str() + 1);
					if (!g_nancy->_graphics->getFont(newFontID)) {
						warning("Text tag <%s> selects a font that doesn't exist", curToken.c_str());
						continue;
					}

					// A font set before any text also applies to word wrapping
					if (numNonSpaceChars == 0) {
						curFontID = newFontID;
					}

					metaInfo.push({MetaInfo::kFont, numNonSpaceChars, (byte)newFontID});
					continue;
				}
				case 'j' : {
					// Justification: <jl>, <jr> or <jc>
					if (curToken.size() != 2) {
						break;
					}

					byte justification = kJustifyLeft;
					if (curToken[1] == 'r') {
						justification = kJustifyRight;
					} else if (curToken[1] == 'c') {
						justification = kJustifyCenter;
					}

					metaInfo.push({MetaInfo::kJustify, numNonSpaceChars, justification});
					continue;
				}
				case '1':
				case '2':
				case '3':
				case '4':
				case '5':
					if (curToken.size() != 1) {
						break;
					}

					// Mark token for Nancy 8 and later games. Treated as newline in earlier games
					if (g_nancy->getGameType() <= kGameTypeNancy7) {
						currentLine += '\n';
						newlineTokens.push(numNonSpaceChars);
					} else {
						metaInfo.push({MetaInfo::kMark, numNonSpaceChars, (byte)(curToken[0] - '1')});
						hasMark = true;
					}
					continue;
				default:
					break;
				}

				// Ignore non-tokens when they're between braces. This fixes nancy6 scenes 1953 & 1954,
				// where some sound names slipped through into the text data.
				debugC(kDebugHypertext, "Unrecognized hypertext tag <%s>", curToken.c_str());
				continue;
			}

			// Count the number of non-space characters. We use this to keep track
			// of where color changes should happen, since including whitespaces
			// presents a lot of edge cases when combined with word wrapping
			for (uint i = 0; i < curToken.size(); ++i) {
				if (curToken[i] != ' ') {
					++numNonSpaceChars;
				}
			}

			currentLine += curToken;
		}

		font = g_nancy->_graphics->getFont(curFontID);
		highlightFont = g_nancy->_graphics->getFont(highlightFontID);
		assert(font && highlightFont);

		// Do word wrapping on the text, sans tokens. This assumes
		// all text uses fonts of the same width
		Array<Common::String> wrappedLines;
		int maxWidth = textBounds.width();
		if (hasMark) {
			auto *mark = GetEngineData(MARK);
			assert(mark);
			maxWidth -= mark->_markSrcs[0].width();
		}

		if (_keepsWordsWhole) {
			wrapWholeWords(font, currentLine, maxWidth, wrappedLines);
		} else {
			font->wordWrap(currentLine, maxWidth, wrappedLines, 0);
		}

		// Setup most of the hotspot; textbox
		if (hasHotspot) {
			hotspot.left = textBounds.left;
			hotspot.top = textBounds.top + (_numDrawnLines * lineStep(font)) - 1;
			hotspot.setHeight(0);
			// Conversation responses are clickable across the whole width of the
			// text area, not only where the glyphs are, so the player can click
			// (and highlight) anywhere on the line. The MAX() width accumulation
			// below preserves this since no wrapped line is wider than the area.
			hotspot.setWidth(textBounds.width());
		}

		// Go through the wrapped lines and draw them, making sure to
		// respect color tokens
		uint totalCharsDrawn = 0;
		int colorID = _hasDefaultTextRGB ? kDefaultRGB : (int)_defaultTextColor;
		uint justification = _defaultJustification;
		bool underline = false;
		uint numNewlineTokens = 0;
		uint horizontalOffset = 0;
		bool newLineStart = false;
		for (uint lineNumber = 0; lineNumber < wrappedLines.size(); ++lineNumber) {
			Common::String &line = wrappedLines[lineNumber];
			horizontalOffset = 0;
			newLineStart = false;

			// Draw images. Lines wrapped past the last newline token don't start a new line.
			if (!newlineTokens.empty() && newlineTokens.front() <= totalCharsDrawn) {
				newlineTokens.pop();
				newLineStart = true;

				for (uint i = 0; i < _imageLineIDs.size(); ++i) {
					if (numNewlineTokens == _imageLineIDs[i]) {
						// A lot of magic numbers that make sure we draw pixel-perfect. This is a mess for three reasons:
						// - The original engine draws strings with a bottom-left anchor, while ScummVM uses top-left
						// - The original engine uses inclusive rects, while ScummVM uses non-includive
						// - The original engine does some stupid stuff with spacing
						// This works correctly in nancy7, but might fail with different games/fonts
						if (lineNumber != 0) {
							_imageVerticalOffset += (font->getFontHeight() + 1) / 2 + 1;
						}

						_fullSurface.blitFrom(image, _imageSrcs[i],
							Common::Point(	textBounds.left + horizontalOffset + 1,
											textBounds.top + _numDrawnLines * lineStep(highlightFont) + _imageVerticalOffset));
						_imageVerticalOffset += _imageSrcs[i].height() - 1;

						if (lineNumber == 0) {
							_imageVerticalOffset += font->getFontHeight() / 2 - 1;
						} else {
							_imageVerticalOffset += (font->getFontHeight() + 1) / 2 + 3;
						}
					}
				}

				++numNewlineTokens;
			}

			// Trim whitespaces (only) at beginning and end of wrapped lines
			while (line.lastChar() == ' ') {
				line.deleteLastChar();
			}

			while (!_keepsLeadingSpaces && line.firstChar() == ' ') {
				line.deleteChar(0);
			}

			// Justification changes and inline images may sit on otherwise empty lines
			while (metaInfo.size() && totalCharsDrawn >= metaInfo.front().numChars &&
					(metaInfo.front().type == MetaInfo::kJustify || metaInfo.front().type == MetaInfo::kImage)) {
				MetaInfo change = metaInfo.pop();
				if (change.type == MetaInfo::kJustify) {
					justification = change.index;
				} else {
					drawInlineImage(inlineImages[change.index], textBounds, horizontalOffset, justification, font);
				}
			}

			bool newWrappedLine = true; // Used to ensure color/font changes don't mess up hotspots
			float lineScale = 1.0f;
			while (!line.empty()) {
				Common::String subLine;

				while (metaInfo.size() && totalCharsDrawn >= metaInfo.front().numChars) {
					// We have a color/font change token, a hyperlink, or a mark at begginning of (what's left of) the current line
					MetaInfo change = metaInfo.pop();
					switch (change.type) {
					case MetaInfo::kFont:
						curFontID = change.index;
						font = g_nancy->_graphics->getFont(curFontID);
						break;
					case MetaInfo::kColor:
						colorID = change.index;
						break;
					case MetaInfo::kUnderline:
						underline = !underline;
						break;
					case MetaInfo::kJustify:
						justification = change.index;
						break;
					case MetaInfo::kImage:
						drawInlineImage(inlineImages[change.index], textBounds, horizontalOffset, justification, font);
						break;
					case MetaInfo::kMark: {
						auto *mark = GetEngineData(MARK);
						assert(mark);

						const bool useLineAlignedMark = g_nancy->getGameType() >= kGameTypeNancy10;

						if (!useLineAlignedMark && lineNumber == 0) {
							// A mark on the first line pushes up all text
							if (textBounds.top - _imageVerticalOffset > 3) {
								_imageVerticalOffset -= 3;
							} else {
								_imageVerticalOffset = -textBounds.top;
							}
						}

						Common::Rect markSrc = mark->_markSrcs[change.index];
						Common::Rect markDest = markSrc;
						if (useLineAlignedMark) {
							// Nancy 10+: bottom-anchor the mark to the current line,
							// matching the original engine. The mark's baseline stays
							// fixed while sprites of different heights (e.g. an unchecked
							// box vs. a checked one) grow upward, so toggling a checkbox
							// does not shift it vertically.
							const int lineTop = textBounds.top + _numDrawnLines * lineStep(font) + _imageVerticalOffset;
							markDest.moveTo(textBounds.left + horizontalOffset + (newLineStart ? 0 : leftOffsetNonNewline) + 1,
								lineTop + font->getFontHeight() - markSrc.height());
						} else {
							markDest.moveTo(textBounds.left + horizontalOffset + (newLineStart ? 0 : leftOffsetNonNewline) + 1,
								lineNumber == 0 ?
									textBounds.top - ((font->getFontHeight() + 1) / 2) + _imageVerticalOffset + 4 :
									textBounds.top + _numDrawnLines * lineStep(font) + _imageVerticalOffset - 4);
						}

						// For now we do not check if we need to go to new line; neither does the original
						_fullSurface.blitFrom(g_nancy->_graphics->_object0, markSrc, markDest);

						if (_recordMarkHotspots) {
							_markHotspots.push_back(markDest);
						}

						horizontalOffset += markDest.width() + 2;
						break;
					}
					case MetaInfo::kHotspot:
						// List only
						hasHotspot = change.index;

						if (hasHotspot) {
							hotspot.left = textBounds.left + (newLineStart ? 0 : horizontalOffset + leftOffsetNonNewline);
							hotspot.top = textBounds.top + _numDrawnLines * lineStep(font) + _imageVerticalOffset - 1;
							hotspot.setHeight(0);
							hotspot.setWidth(0);
						} else {
							_hotspots.push_back(hotspot);
							hotspot = { 0, 0, 0, 0 };
						}

						break;
					}
				}

				if (newWrappedLine && justification != kJustifyLeft) {
					int freeSpace = textBounds.width() - (int)horizontalOffset - font->getStringWidth(line);
					if (freeSpace > 0) {
						horizontalOffset += justification == kJustifyCenter ? freeSpace / 2 : freeSpace;
					}
				}

				// The lines are broken where they would end in the narrower font of the
				// original, so one that is too wide in the substitute font gets squeezed
				if (newWrappedLine && _keepsWordsWhole && font->getWidthScale() < 1.0f) {
					const int lineWidth = font->getStringWidth(line);
					const int roomLeft = textBounds.width() - (int)horizontalOffset;
					if (lineWidth > roomLeft && roomLeft > 0 && lineWidth * font->getWidthScale() <= roomLeft) {
						lineScale = (float)roomLeft / lineWidth;
					}
				}

				uint lineSizeNoSpace = 0;
				for (uint i = 0; i < line.size(); ++i) {
					if (!isSpace(line[i])) {
						++lineSizeNoSpace;
					}
				}

				if (metaInfo.size() && totalCharsDrawn < metaInfo.front().numChars && metaInfo.front().numChars <= (totalCharsDrawn + lineSizeNoSpace)) {
					// There's a token inside the current line, so split off the part before it
					uint subSize = metaInfo.front().numChars - totalCharsDrawn;
					for (uint i = 0; i < subSize; ++i) {
						if (isSpace(line[i])) {
							++subSize;
						}
					}
					subLine = line.substr(0, subSize);
					line = line.substr(subLine.size());
				}

				// Choose whether to draw the subLine, or the full line
				Common::String &stringToDraw = subLine.size() ? subLine : line;

				// Draw the normal text
				const int drawX = textBounds.left + horizontalOffset + (newLineStart ? 0 : leftOffsetNonNewline);
				const int drawY = textBounds.top + _numDrawnLines * lineStep(font) + _imageVerticalOffset;
				drawTextRun(_fullSurface, font, stringToDraw, drawX, drawY, _keepsWordsWhole ? _fullSurface.w - drawX : textBounds.width(), colorID, lineScale);

				// Underline the segment (the <u> markup toggle) in the text color.
				if (underline && !stringToDraw.empty()) {
					const int underlineWidth = (int)(font->getStringWidth(stringToDraw) * lineScale);
					const int underlineY = drawY + font->getFontHeight() - 1;
					_fullSurface.fillRect(Common::Rect(drawX, underlineY, drawX + underlineWidth, underlineY + 1),
											getColorPixel(font, colorID));
				}

				// Then, draw the highlight
				if (hasHotspot && !_textHighlightSurface.empty()) {
					drawTextRun(_textHighlightSurface, highlightFont, stringToDraw,
								textBounds.left + horizontalOffset + (newLineStart ? leftOffsetNonNewline : 0),
								textBounds.top + _numDrawnLines * lineStep(highlightFont) + _imageVerticalOffset,
								textBounds.width(), colorID);
				}

				// Count number of non-space characters drawn. Used for color.
				// Note that we use isSpace() specifically to exclude the tab character
				for (uint i = 0; i < stringToDraw.size(); ++i) {
					if (!isSpace(stringToDraw[i])) {
						++totalCharsDrawn;
					}
				}

				// Add to the width/height of the hotspot
				if (hasHotspot) {
					hotspot.setWidth(MAX<int16>(hotspot.width(), font->getStringWidth(stringToDraw)));

					if (!stringToDraw.empty() && newWrappedLine) {
						hotspot.setHeight(hotspot.height() + lineStep(font));
					}
				}

				newWrappedLine = false;

				if (subLine.size()) {
					horizontalOffset += (uint)(font->getStringWidth(subLine) * lineScale);
				} else {
					break;
				}
			}

			++_numDrawnLines;

			// Record the height of the text currently drawn. Used for textbox scrolling
			_drawnTextHeight = (_numDrawnLines - 1) * lineStep(font) + _imageVerticalOffset;
			_lastLineStep = lineStep(font);
		}

		// Draw the footer image(s)
		for (uint i = 0; i < _imageLineIDs.size(); ++i) {
			if (numNewlineTokens <= _imageLineIDs[i]) {
				_imageVerticalOffset += (font->getFontHeight() + 1) / 2 + 1;

				_fullSurface.blitFrom(image, _imageSrcs[i],
					Common::Point(	textBounds.left + horizontalOffset + 1,
									textBounds.top + _numDrawnLines * lineStep(highlightFont) + _imageVerticalOffset));
				_imageVerticalOffset += _imageSrcs[i].height() - 1;

				if (i < _imageLineIDs.size() - 1) {
					_imageVerticalOffset += (font->getFontHeight() + 1) / 2 + 3;
				}

				_drawnTextHeight = (_numDrawnLines - 1) * lineStep(font) + _imageVerticalOffset;
			}
		}

		// Add the hotspot to the list
		if (hasHotspot) {
			_hotspots.push_back(hotspot);
		}

		// Note: disabled since it was most likely a bug, and is behavior exclusive to the textbox
		/*
		// Simulate a bug in the original engine where player text longer than
		// a single line gets a double newline afterwards
		if (wrappedLines.size() > 1 && hasHotspot) {
			++_numLines;

			if (lineID == _textLines.size() - 1) {
				_lastResponseisMultiline = true;
			}
		}
		*/

		// Add a newline after every full piece of text
		++_numDrawnLines;
		_drawnTextHeight += lineStep(font);
	}

	// Add a line's height at end of text to replicate original behavior
	if (font) {
		_drawnTextHeight += lineStep(font);
	}

	_needsTextRedraw = false;
}

void HypertextParser::drawInlineImage(const InlineImage &inlineImage, const Common::Rect &textBounds, uint horizontalOffset, uint justification, const Font *font) {
	Graphics::ManagedSurface image;
	if (!g_nancy->_resource->loadImage(inlineImage.name, image)) {
		return;
	}

	Common::Rect src = inlineImage.src.isEmpty() ? Common::Rect(image.w, image.h) : inlineImage.src;
	src.clip(Common::Rect(image.w, image.h));

	int x = textBounds.left + horizontalOffset;
	if (justification == kJustifyCenter) {
		x = textBounds.left + (textBounds.width() - src.width()) / 2;
	} else if (justification == kJustifyRight) {
		x = textBounds.right - src.width();
	}

	int y = textBounds.top + _numDrawnLines * lineStep(font) + _imageVerticalOffset;
	_fullSurface.blitFrom(image, src, Common::Point(x, y));
	_imageVerticalOffset += src.height() + font->getFontHeight();
}

void HypertextParser::clear() {
	if (_textLines.size()) {
		_fullSurface.clear(_backgroundColor);
		_textHighlightSurface.clear(_highlightBackgroundColor);
		_textLines.clear();
		_hotspots.clear();
		_numDrawnLines = 0;
		_drawnTextHeight = 0;
	}
}

} // End of namespace Misc
} // End of namespace Nancy

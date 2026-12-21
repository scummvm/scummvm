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

#include "ngi/ngi.h"
#include "ngi/font.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/pathmanager.h"
#include "common/algorithm.h"
#include "common/file.h"
#include "common/ptr.h"

namespace NGI {

// CSingleton<CTextContainer>::GetInst and CTextContainer::Load (CGame::Create)
void NGIEngine::loadTexts() {
	if (_textContainer)
		return;
	_textContainer.reset(new TextContainer());
	if (!_textContainer->load(Common::Path(Common::String("data/res_") + getResourceLocale())))
		warning("Could not load the texts of the game");
}

// CTextContainer::GetText (125834)
Common::String NGIEngine::getText(const Common::String &id) {
	loadTexts(); // loaded by CGame::Create from 201501 on, else at first use
	return _textContainer->getText(id);
}

// CTextContainer::GetTextNode (1255D8)
const XmlNode *NGIEngine::getTextNode(const Common::String &id) {
	loadTexts();
	return _textContainer->getTextNode(id);
}

// CFontController::GetFont (FC030): reads the font file, the pages come with loadFonts
BitmapFont *NGIEngine::getFont(const Common::String &name) {
	if (!_fonts.contains(name)) {
		Common::SharedPtr<BitmapFont> font(new BitmapFont());
		font->create(Common::Path(Common::String("data/res_") + getResourceLocale()).join("Fonts").join(name));
		_fonts[name] = font;
		_fontList.push_back(font.get()); // CFontController::AddFont (FB6E4)
		if (_gameVersion < 201501) // no CPreloadManager::LoadFonts there
			font->loadPages();
	}
	return _fonts[name].get();
}

// CFontController::Load (FAB48): the pages of the fonts asked for so far
uint NGIEngine::loadFonts() {
	uint size = 0;
	for (BitmapFont *font : _fontList)
		font->loadPages(&size);
	return size;
}

// D6516: what a text of this language is in the other one, for the strings that the managers keep
void TextContainer::retranslation(const TextContainer &other, Common::StringMap &map) const {
	for (const auto &entry : _strings) {
		const Common::String &text = other._strings.getValOrDefault(entry._key, entry._value);
		if (text != entry._value && !entry._value.empty() && !map.contains(entry._value))
			map[entry._value] = text;
	}
}

namespace {

// the escapes of CTextContainer::Load: \n, \t, \0 and \^ (a backslash)
Common::String unescapeText(const Common::String &text) {
	const Common::String source = text + " ";
	Common::String result;
	for (uint k = 1; k < source.size(); ++k) {
		const char c = source[k - 1];
		const char next = source[k];
		if (c == '\\') {
			bool escape = true;
			switch (next) {
			case 'n':
				result += '\n';
				break;
			case '0':
				result += '\0';
				break;
			case 't':
				result += '\t';
				break;
			case '^':
				result += '\\';
				break;
			default:
				escape = false;
				break;
			}
			if (escape) {
				++k;
				continue;
			}
		}
		result += c;
	}
	return result;
}

} // End of anonymous namespace

// PP_Wcstombs (125722)
byte TextContainer::wcstombs(uint16 c) const {
	if (c <= 0x7F)
		return static_cast<byte>(c);
	if (_codes.contains(c))
		return _codes.getVal(c);
	return static_cast<byte>(_codes.size() + (c & 0xFF) - 128 - _codes.getVal(0));
}

bool TextContainer::load(const Common::Path &directory) {
	Common::File encoding, texts;
	if (!encoding.open(directory.join("enc.dat")) || encoding.size() < 2 || (encoding.size() & 1) ||
			!texts.open(directory.join("texts.xml")) || texts.readUint16LE() != 0xfeff)
		return false;

	// std::map insert: the first entry of a character stays, key 0 is the last number
	_codes.clear();
	for (int i = 128; encoding.pos() + 2 < encoding.size(); ++i) {
		const uint16 c = encoding.readUint16LE();
		if (!_codes.contains(c))
			_codes[c] = i;
	}
	const uint16 first = encoding.readUint16LE();
	if (!_codes.contains(0))
		_codes[0] = static_cast<byte>(first);
	// The UTF-16 resource starts with a code page line and ends with </TEXTCONTAINER>.
	const int64 size = texts.size();
	Common::String codePage;
	bool digits = true;
	while (texts.pos() + 2 <= size) {
		const uint16 c = texts.readUint16LE();
		if (c == '\n')
			break;
		if (digits && c >= '0' && c <= '8')
			codePage += static_cast<char>(c);
		else
			digits = false;
	}
	_codePage = atoi(codePage.c_str());
	Common::String xml("<?xml version=\"1.0\"?><TEXTCONTAINER>");
	while (texts.pos() + 2 <= size)
		xml += wcstombs(texts.readUint16LE());
	Common::ScopedPtr<XmlNode> document(parseXmlDocument(xml, "texts.xml"));
	if (!document)
		return false;

	// std::map insert: the first TEXT of an id stays
	Common::StringMap strings;
	const XmlNode &container = (*document)["TEXTCONTAINER"];
	for (uint i = 0; i < container.childCount(); i++) {
		const XmlNode &text = container[i];
		if (text.name() != "TEXT")
			continue;
		const Common::String id = text.attrStr("id", "");
		if (!strings.contains(id))
			strings[id] = unescapeText(text.attrStr("text", ""));
	}
	_strings = strings;
	_document.reset(document.release());
	return true;
}

// CTextContainer::GetTextNode (1255D8): the first TEXT child of TEXTCONTAINER with the id
const XmlNode *TextContainer::getTextNode(const Common::String &id) const {
	if (!_document)
		return nullptr;
	const XmlNode &container = (*_document)["TEXTCONTAINER"];
	for (uint i = 0; i < container.childCount(); i++) {
		const XmlNode &text = container[i];
		if (text.name() == "TEXT" && id == text.attrStr("id", ""))
			return &text;
	}
	return nullptr;
}

namespace {

// PP_Split (EBF98): an empty text has no part, else every part, the empty ones too
Common::Array<Common::String> splitBy(const Common::String &text, char separator) {
	Common::Array<Common::String> parts;
	if (text.empty())
		return parts;
	uint start = 0;
	for (uint i = 0; i < text.size(); i++) {
		if (text[i] == separator) {
			parts.push_back(Common::String(text.c_str() + start, i - start));
			start = i + 1;
		}
	}
	parts.push_back(Common::String(text.c_str() + start, text.size() - start));
	return parts;
}

static int roundAwayFromZero(float value) {
	return (int)(value + (value < 0.0f ? -0.5f : 0.5f));
}

// CFont::Load (FAA08): the page of the cache; it stays loaded, the glyphs are blitted from it
Texture *loadPage(const Common::Path &path) {
	Texture *page = createTexture(path);
	page->loadTexture();
	return page;
}

} // End of anonymous namespace

// CFont::CFont (FB720): the two formats, a "font" node or the older "Font" node with one texture
bool BitmapFont::init(const XmlNode &document, const Common::Path &path) {
	const Common::Path directory = path.getParent();
	if (document.checkChild("font")) {
		const XmlNode &font = document.child("font");
		const XmlNode &info = font.child("info");
		_size = info.attrInt("size", 0);
		_strokeThickness = info.attrInt("srokeThickness", 2);
		_strokeColor = info.attrColor("srokeColor", 0, 0, 0, 1);
		_strokeHeight = info.attrFloat("srokeHeight", 0.3f);
		_noScale = info.attrBool("noScale", false);
		_outline = info.attrFloat("outline", 0.0f);
		_extraLineSpacing = info.attrFloat("add_spacing", 0.0f);
		const Common::Array<Common::String> spacing = splitBy(info.attrStr("spacing", "0,0"), ',');
		_spacing = Vector2();
		if (spacing.size() == 2) {
			_spacing.x = static_cast<float>(atoi(spacing[0].c_str()));
			_spacing.y = static_cast<float>(atoi(spacing[1].c_str()));
		}

		const XmlNode &pages = font.child("pages");
		for (uint i = 0; i < pages.childCount(); i++) {
			if (pages[i].name() == "page")
				_pagePaths.push_back(directory.join(pages[i].attrStr("file", "")));
		}

		const XmlNode &chars = font.child("chars");
		for (uint i = 0; i < chars.childCount(); i++) {
			const XmlNode &node = chars[i];
			if (node.name() != "char")
				continue;
			// std::map<char, CharRect *>: the key is the id cut to a byte, the first glyph of a key stays
			const int id = static_cast<byte>(node.attrInt("id", 0));
			if (_glyphs.contains(id))
				continue;
			Glyph &g = _glyphs[id];
			g.source.left = node.attrFloat("x", 0.0f);
			g.source.top = node.attrFloat("y", 0.0f);
			g.source.w = node.attrFloat("width", 0.0f);
			g.source.h = node.attrFloat("height", 0.0f);
			g.offset.x = node.attrFloat("xoffset", 0.0f);
			g.offset.y = node.attrFloat("yoffset", 0.0f);
			g.advance = node.attrFloat("xadvance", 0.0f);
			if (g.advance == 0.0f)
				g.advance = g.source.w;
			g.page = static_cast<int>(node.attrFloat("page", 0.0f));
		}

		// std::map insert: the first amount of a pair stays
		const XmlNode &kernings = font.child("kernings");
		for (uint i = 0; i < kernings.childCount(); i++) {
			const XmlNode &node = kernings[i];
			if (node.name() != "kerning")
				continue;
			const int key = static_cast<byte>(node.attrInt("first", 0)) * 256 + static_cast<byte>(node.attrInt("second", 0));
			if (!_kerning.contains(key))
				_kerning[key] = node.attrFloat("amount", 0.0f);
		}
		return true;
	}

	const XmlNode &font = document.child("Font");
	_pagePaths.push_back(directory.join(font.attrStr("texture", "")));

	for (uint i = 0; i < font.childCount(); i++) {
		const XmlNode &node = font[i];
		if (node.name() != "Char")
			continue;
		const int id = static_cast<byte>(node.attrInt("char", 0));
		if (_glyphs.contains(id))
			continue;
		Glyph &g = _glyphs[id];
		g.page = 0;
		g.source.left = node.attrFloat("tu", 0.0f);
		g.source.top = node.attrFloat("tv", 0.0f);
		g.source.w = node.attrFloat("tw", 0.0f);
		g.source.h = node.attrFloat("th", 0.0f);
		g.advance = g.source.w;
	}
	return true;
}

// CFont::Load (FAA08): a unit per page, per glyph, and per page unloaded
bool BitmapFont::loadPages(uint *size) {
	const bool first = _pages.empty(); // CharRect::Load (F939E) counts a glyph once
	_pages.clear();
	for (uint i = 0; i < _pagePaths.size(); i++) {
		Texture *page = loadPage(_pagePaths[i]);
		if (page->getDimensions().x == 0) {
			warning("Missing bitmap font page");
			clearGlyphs();
			return false;
		}
		_pages.push_back(page);
		g_ngi->incrementLoadingPercent(1);
	}

	// std::map order of the characters
	Common::Array<int> ids;
	for (const auto &entry : _glyphs)
		ids.push_back(entry._key);
	Common::sort(ids.begin(), ids.end());
	for (const int id : ids) {
		const Glyph &g = _glyphs[id];
		if (g.page < 0 || static_cast<uint>(g.page) >= _pages.size()) {
			warning("Unknown bitmap font page");
			clearGlyphs();
			return false;
		}
		const Dims dims = _pages[g.page]->getDimensions();
		const GlyphRect &r = g.source;
		if (r.left < 0 || r.top < 0 || r.w < 0 || r.h < 0 || r.left > dims.x - r.w || r.top > dims.y - r.h) {
			warning("Glyph outside bitmap font page");
			clearGlyphs();
			return false;
		}
		if (size && first) // CTexture::GetSizeInMemory of the glyph
			*size += 4 * roundAwayFromZero(r.w) * roundAwayFromZero(r.h);
		g_ngi->incrementLoadingPercent(1);
	}

	for (uint i = 0; i < _pages.size(); i++)
		g_ngi->incrementLoadingPercent(1);
	return true;
}

void BitmapFont::clearGlyphs() {
	_glyphs.clear();
	_pages.clear();
}

// CFont::CFont (FB720)
bool BitmapFont::create(const Common::Path &path) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	if (!document || !init(*document, path)) {
		warning("Could not read bitmap font %s", transCyrillic(path.toString()));
		return false;
	}
	return true;
}

bool BitmapFont::load(const Common::Path &path) {
	BitmapFont font;
	if (!font.create(path) || !font.loadPages() || font._glyphs.empty()) {
		warning("Could not load bitmap font %s", transCyrillic(path.toString()));
		return false;
	}
	*this = Common::move(font);
	return true;
}

const BitmapFont::Glyph &BitmapFont::glyph(uint32 chr) const {
	return _glyphs.getValOrDefault(chr, _glyphs.getValOrDefault('*'));
}

float BitmapFont::getCharAdvance(uint32 chr) const {
	const Glyph &g = glyph(chr);
	return g.advance + g.offset.x + 2 * _outline + _spacing.x;
}

int BitmapFont::getMaxCharWidth() const {
	int width = 0;
	for (const auto &entry : _glyphs)
		width = MAX(width, getCharWidth(entry._key));
	return width;
}

int BitmapFont::getCharWidth(uint32 chr) const {
	return (int)roundf(getCharAdvance(chr));
}

int BitmapFont::getKerningOffset(uint32 left, uint32 right) const {
	return static_cast<int>(_kerning.getValOrDefault(left * 256 + right));
}

float BitmapFont::getKerning(byte first, byte second) const {
	return _kerning.getValOrDefault(first * 256 + second);
}

Common::Rect BitmapFont::getBoundingBox(uint32 chr) const {
	const Glyph &g = glyph(chr);
	return Common::Rect(Common::Point(static_cast<int>(g.offset.x), static_cast<int>(g.offset.y)), static_cast<int>(g.source.width()), static_cast<int>(g.source.height()));
}

void BitmapFont::drawChar(Graphics::Surface *target, uint32 chr, int x, int y, uint32 color) const {
	Graphics::ManagedSurface view;
	view.surfacePtr()->init(target->w, target->h, target->pitch, target->getPixels(), target->format);
	drawChar(&view, chr, x, y, color);
}

void BitmapFont::drawChar(Graphics::ManagedSurface *target, uint32 chr, int x, int y, uint32 color) const {
	const Glyph &g = glyph(chr);
	if (!g.source.isEmpty())
		_pages[g.page]->blitTo(*target, g.source.rect(), Common::Point(x + static_cast<int>(g.offset.x), y + static_cast<int>(g.offset.y)));
}

// the height of CFont::GetTextSize, which Print, PrintPart and HitPart add up
float BitmapFont::lineHeight(const Common::String &line) const {
	float width;
	float height;
	getTextSize(line, width, height);
	return height;
}

// CFont::DivideString: breaks at "%n" and at the last space before the line gets too wide
Common::Array<Common::String> BitmapFont::divideString(const Common::String &text, float width) const {
	Common::Array<Common::String> lines;
	uint start = 0;
	float lineSize = 0;
	for (uint i = 0; i < text.size(); ++i) {
		if (text[i] == '%' && i + 1 < text.size() && text[i + 1] == 'n') {
			lines.push_back(text.substr(start, i - start));
			++i;
			start = i + 1;
			lineSize = 0;
			continue;
		}
		lineSize += getCharAdvance((byte)text[i]);
		if (lineSize >= width) {
			// DivideString breaks at a preceding space and resumes measuring after the next letter.
			for (uint j = i; j > start; --j) {
				if (text[j - 1] == ' ' && text[j] != 'n') {
					lines.push_back(text.substr(start, j - 1 - start));
					start = j;
					i = j;
					lineSize = 0;
					break;
				}
			}
		}
	}
	lines.push_back(text.substr(start));
	return lines;
}

// CFont::GetTextSize (F9CCC): sizes, kerning to the next letter and spacing; the tallest height
void BitmapFont::getTextSize(const Common::String &text, float &width, float &height, float spacing) const {
	width = 0;
	height = 0;
	for (uint i = 0; i < text.size(); i++) {
		const Vector2 size = getSize(text[i]);
		width = ((size.x + getKerning(text[i], text.c_str()[i + 1])) + spacing) + width;
		if (size.y > height)
			height = size.y;
	}
}

// CFont::GetTextSize (FACE2): the width is cut to whole pixels for DivideString
Vector2 BitmapFont::getWrappedTextSize(const Common::String &text, float width, float spacing) const {
	const Common::Array<Common::String> lines = divideString(text, static_cast<float>(static_cast<uint>(width)));
	Vector2 size;
	size.x = 0;
	size.y = 0;
	for (const Common::String &line : lines) {
		float lineWidth;
		float lineHeight;
		getTextSize(line, lineWidth, lineHeight, spacing);
		size.y += lineHeight;
		if (size.x < lineWidth)
			size.x = lineWidth;
	}
	return size;
}

// CFont::PrintRotate (FA358), PrintCharRotate (F9880), CRender::DrawFontQuadRotate (11E16C):
// glyph quad corners turned about the text start (CalcRotatePoints), plain 2D rotation + pivot
Vector2 BitmapFont::printRotate(Graphics::ManagedSurface &target, const Common::String &text, float x, float y, float angle, const XmlColor &color, float z) const {
	// no colour, no stroke line: no data has a text colour, CFont +100 is never set
	(void)color;
	(void)z;
	const float cosine = cosf(angle);
	const float sine = sinf(angle);
	const Common::Point wide = &target == &g_ngi->_backgroundSurface ? Common::Point(g_ngi->_wideOfs, 0) : Common::Point();
	float advance = 0;
	for (uint i = 0; i < text.size(); i++) {
		const float kerning = i ? getKerning(text[i - 1], text[i]) : 0.0f;
		const Glyph &g = glyph((byte)text[i]);
		const Bitmap *bitmap = g.source.isEmpty() ? nullptr : _pages[g.page]->getPixelData();
		if (bitmap && bitmap->_surface) {
			const Graphics::ManagedSurface &page = *bitmap->_surface;
			const int left = roundAwayFromZero(x + advance + g.offset.x + kerning);
			const int top = roundAwayFromZero(y + g.offset.y);
			const int width = static_cast<int>(g.source.width());
			const int height = static_cast<int>(g.source.height());

			// the bounding box of the turned quad
			float minX = 1e9f;
			float minY = 1e9f;
			float maxX = -1e9f;
			float maxY = -1e9f;
			for (int corner = 0; corner < 4; corner++) {
				const float dx = left + (corner & 1 ? width : 0) - x;
				const float dy = top + (corner & 2 ? height : 0) - y;
				const float rx = dx * cosine - dy * sine + x;
				const float ry = dx * sine + dy * cosine + y;
				minX = MIN(minX, rx);
				maxX = MAX(maxX, rx);
				minY = MIN(minY, ry);
				maxY = MAX(maxY, ry);
			}
			const int boxLeft = (int)floorf(minX);
			const int boxTop = (int)floorf(minY);
			const int boxWidth = (int)ceilf(maxX) - boxLeft;
			const int boxHeight = (int)ceilf(maxY) - boxTop;
			if (boxWidth > 0 && boxHeight > 0) {
				Graphics::ManagedSurface turned(boxWidth, boxHeight, Graphics::PixelFormat::createFormatARGB32());
				turned.fillRect(Common::Rect(boxWidth, boxHeight), 0);
				byte palette[256 * 3];
				if (page.format.isCLUT8())
					page.grabPalette(palette, 0, 256);
				for (int v = 0; v < boxHeight; v++) {
					for (int u = 0; u < boxWidth; u++) {
						// the pixel of the glyph that lands on the center of this one
						const float dx = boxLeft + u + 0.5f - x;
						const float dy = boxTop + v + 0.5f - y;
						const int sx = (int)floorf(dx * cosine + dy * sine + x - left);
						const int sy = (int)floorf(-dx * sine + dy * cosine + y - top);
						if (sx < 0 || sy < 0 || sx >= width || sy >= height)
							continue;
						const int px = static_cast<int>(g.source.left) + sx;
						const int py = static_cast<int>(g.source.top) + sy;
						byte a = 255, r, gr, b;
						if (page.format.isCLUT8()) {
							const byte index = *(const byte *)page.getBasePtr(px, py);
							if (page.hasTransparentColor() && index == page.getTransparentColor())
								continue;
							r = palette[index * 3];
							gr = palette[index * 3 + 1];
							b = palette[index * 3 + 2];
						} else {
							uint32 pixel = page.format.bytesPerPixel == 4 ? *(const uint32 *)page.getBasePtr(px, py) : *(const uint16 *)page.getBasePtr(px, py);
							page.format.colorToARGB(pixel, a, r, gr, b);
						}
						if (!a)
							continue;
						*(uint32 *)turned.getBasePtr(u, v) = turned.format.ARGBToColor(a, r, gr, b);
					}
				}
				target.blitFrom(turned, Common::Point(boxLeft, boxTop) + wide);
			}
		}
		advance += getCharAdvance((byte)text[i]) + kerning;
	}
	Vector2 size;
	size.x = advance;
	size.y = 0;
	return size;
}

// CFont::Print (F9E40): the line without alignment, every character
Vector2 BitmapFont::print(Graphics::ManagedSurface &target, const Common::String &line, const XmlColor &color, float x, float y, float z) const {
	return printPart(target, line, color, x, y, z, 0, 0x7FFFFFFF);
}

// CFont::PrintAligned (F9EC8): the same as PrintAlignedPart with every character
void BitmapFont::printAligned(Graphics::ManagedSurface &target, const Common::String &line, float x, float y, int align, float width, const XmlColor &color, float z) const {
	printAlignedPart(target, line, color, x, y, z, align, width, 0, 0x7FFFFFFF);
}

// CFont::Print (FB0D2)
void BitmapFont::print(Graphics::ManagedSurface &target, const Common::String &text, float x, float y, float width, float height, int align, int verticalAlign, const XmlColor &color, float z) const {
	const Common::Array<Common::String> lines = divideString(text, static_cast<float>(static_cast<uint>(width)));
	if (align == kAlignRight)
		x += width;
	else if (align == kAlignCenter)
		x += width * 0.5f;

	float totalHeight = 0;
	for (const Common::String &line : lines)
		totalHeight += lineHeight(line);
	if (verticalAlign == kVerticalCenter)
		y += (height - totalHeight) * 0.5f;
	else if (verticalAlign == kVerticalBottom)
		y += height - totalHeight;

	float lineTop = 0;
	for (const Common::String &line : lines) {
		printAligned(target, line, x, y + lineTop, align, width, color, z);
		lineTop += totalHeight / lines.size();
		if (line == " ")
			lineTop += _extraLineSpacing;
	}
}

// CFont::GetSize (F96B0)
Vector2 BitmapFont::getSize(byte chr) const {
	const Glyph &g = glyph(chr); // CFont::GetCharRect (F95C8)
	Vector2 size;
	size.x = g.advance + g.offset.x + 2 * _outline + _spacing.x;
	size.y = g.source.height() + g.offset.y + 2 * _outline + _spacing.y;
	return size;
}

// CFont::PrintChar (F9700): z is the depth of the quad, there is none here
Vector2 BitmapFont::printChar(Graphics::ManagedSurface &target, const XmlColor &color, float x, float y, float z, byte chr, float kerning) const {
	// the colour is not applied: the text colours of the data of every build are white
	(void)color;
	(void)z;
	const Glyph &g = glyph(chr);
	if (!g.source.isEmpty())
		_pages[g.page]->blitTo(target, g.source.rect(), Common::Point(roundAwayFromZero(x + g.offset.x + kerning), roundAwayFromZero(y + g.offset.y)));
	Vector2 size;
	size.x = g.advance + g.offset.x + kerning + 2 * _outline + _spacing.x;
	size.y = g.source.height() + g.offset.y + 2 * _outline + _spacing.y;
	if (_stroke) { // CFont +100 is only ever set to 0 (the constructor)
		const Common::Point wide = &target == &g_ngi->_backgroundSurface ? Common::Point(g_ngi->_wideOfs, 0) : Common::Point();
		const int lineY = roundAwayFromZero(y + _size * (1.0f - _strokeHeight));
		const Common::Rect bar(roundAwayFromZero(x), lineY, roundAwayFromZero(x + size.x), lineY + _strokeThickness);
		target.fillRect(Common::Rect(bar.left + wide.x, bar.top, bar.right + wide.x, bar.bottom),
			target.format.ARGBToColor(static_cast<byte>(_strokeColor.a * 255), static_cast<byte>(_strokeColor.r * 255), static_cast<byte>(_strokeColor.g * 255), static_cast<byte>(_strokeColor.b * 255)));
	}
	return size;
}

// CFont::CharHit (F9A08): the kerning moves the next character, not the tested rectangle
Vector2 BitmapFont::charHit(float x, float y, int pointX, int pointY, uint minAlpha, byte chr, float kerning, bool &hit) const {
	hit = false;
	const Glyph &g = glyph(chr);
	const float px = pointX;
	const float py = pointY;
	if (px >= x + g.offset.x && px < x + g.source.width() + g.offset.x && py >= y + g.offset.y && py < y + g.source.height() + g.offset.y) {
		// CTexture::Hit (11B480) on the texture of the glyph: no pixel outside it, every alpha is >= 0
		const int column = roundAwayFromZero(px - x - g.offset.x);
		const int row = roundAwayFromZero(py - y - g.offset.y);
		const bool inside = column >= 0 && row >= 0 && column < g.source.width() && row < g.source.height();
		hit = !minAlpha || (inside && _pages[g.page]->hit(g.source.left + column, g.source.top + row, minAlpha));
	}
	Vector2 size;
	size.x = g.advance + g.offset.x + kerning + 2 * _outline + _spacing.x;
	size.y = g.source.height() + g.offset.y + 2 * _outline + _spacing.y;
	return size;
}

// CFont::PrintPart (F9FE4): one line; the characters outside start .. end - 1 only take their room
Vector2 BitmapFont::printPart(Graphics::ManagedSurface &target, const Common::String &line, const XmlColor &color, float x, float y, float z, int start, int end) const {
	Vector2 size;
	size.x = 0;
	size.y = 0;
	float kerning = 0;
	for (uint i = 0; i < line.size(); i++) {
		const byte chr = line[i];
		Vector2 step;
		if (start > static_cast<int>(i) || end <= static_cast<int>(i)) {
			step = getSize(chr);
			step.x += kerning;
		} else {
			step = printChar(target, color, x + size.x, y, z, chr, kerning);
		}
		size.x += step.x;
		if (size.y < step.y)
			size.y = step.y;
		kerning = getKerning(chr, line.c_str()[i + 1]);
	}
	return size;
}

// CFont::PrintAlignedPart (FA094)
Vector2 BitmapFont::printAlignedPart(Graphics::ManagedSurface &target, const Common::String &line, const XmlColor &color, float x, float y, float z, int align, float width, int start, int end) const {
	const Glyph &space = glyph(' ');
	const float spaceAdvance = space.advance;
	float textWidth;
	float textHeight;
	getTextSize(line, textWidth, textHeight);
	float left = x;
	float wideAdvance = spaceAdvance;
	switch (align) {
	case kAlignCenter:
		left = x - textWidth * 0.5f;
		y -= textHeight * 0.5f;
		break;
	case kAlignJustify: {
		uint spaces = 0;
		for (uint i = 0; i < line.size(); i++)
			spaces += line[i] == ' ';
		if (spaces) {
			// the spaces get wider, but not more than five times
			wideAdvance = spaceAdvance + (width - textWidth) / spaces;
			if (wideAdvance > spaceAdvance * 5.0f)
				wideAdvance = spaceAdvance;
		}
		break;
	}
	case kAlignRight:
		left = x - textWidth;
		break;
	default:
		break;
	}
	space.advance = wideAdvance;
	Vector2 size = printPart(target, line, color, left, y, z, start, end);
	space.advance = spaceAdvance;
	size.x += left - x;
	return size;
}

// CFont::IsChar (F95AA)
bool BitmapFont::isChar(char chr) const {
	return _glyphs.contains((byte)chr);
}

// CFont::PrintSpacing (FA1B8): every character is followed by the extra spacing
Vector2 BitmapFont::printSpacing(Graphics::ManagedSurface &target, const Common::String &line, const XmlColor &color, float x, float y, float z, float spacing) const {
	Vector2 size;
	size.x = 0;
	size.y = 0;
	float kerning = 0;
	for (uint i = 0; i < line.size(); i++) {
		const byte chr = line[i];
		const Vector2 step = printChar(target, color, x + size.x, y, z, chr, kerning);
		size.x = (spacing + step.x) + size.x;
		if (size.y < step.y)
			size.y = step.y;
		kerning = getKerning(chr, line.c_str()[i + 1]);
	}
	return size;
}

// CFont::PrintAlignedSpacing (FA24C): the justified space is widened as PrintAlignedPart does
Vector2 BitmapFont::printAlignedSpacing(Graphics::ManagedSurface &target, const Common::String &line, float x, float y, int align, float width, float spacing, const XmlColor &color, float z) const {
	const Glyph &space = glyph(' ');
	const float spaceAdvance = space.advance;
	float textWidth;
	float textHeight;
	getTextSize(line, textWidth, textHeight, spacing);
	float wideAdvance = spaceAdvance;
	switch (align) {
	case kAlignRight:
		x = x - textWidth;
		break;
	case kAlignCenter:
		x = x - textWidth * 0.5f;
		y = y - textHeight * 0.5f;
		break;
	case kAlignJustify: {
		uint spaces = 0;
		for (uint i = 0; i < line.size(); i++)
			spaces += line[i] == ' ';
		if (spaces) {
			wideAdvance = spaceAdvance + (width - textWidth) / spaces;
			if (wideAdvance > spaceAdvance * 5.0f)
				wideAdvance = spaceAdvance;
		}
		break;
	}
	default:
		break;
	}
	space.advance = wideAdvance;
	const Vector2 size = printSpacing(target, line, color, x, y, z, spacing);
	space.advance = spaceAdvance;
	return size;
}

// CFont::PrintPart (FB264): the bottom alignment uses the first line only (CFont::Print: all)
Vector2 BitmapFont::printPart(Graphics::ManagedSurface &target, const Common::String &text, float x, float y, float width, float height, int align, int verticalAlign, int start, int end,
		const XmlColor &color, float z) const {
	const Common::Array<Common::String> lines = divideString(text, static_cast<float>(static_cast<uint>(width)));
	if (align == kAlignRight)
		x += width;
	else if (align == kAlignCenter)
		x += width * 0.5f;

	float totalHeight = 0;
	for (const Common::String &line : lines)
		totalHeight += lineHeight(line);
	if (verticalAlign == kVerticalCenter)
		y += (height - totalHeight) * 0.5f;
	else if (verticalAlign == kVerticalBottom)
		y += height - lineHeight(lines[0]);

	// start and end count in the text: a line takes its length and one (also after "%n")
	int consumed = 0;
	float lineTop = 0;
	for (const Common::String &line : lines) {
		printAlignedPart(target, line, color, x, y + lineTop, z, align, width, start - consumed, end - consumed);
		lineTop += totalHeight / lines.size();
		if (line == " ")
			lineTop += _extraLineSpacing;
		consumed += line.size() + 1;
	}
	Vector2 size;
	size.x = width;
	size.y = lineTop;
	return size;
}

// CFont::HitPart (FA468): one line; stops at the first character that is hit
Vector2 BitmapFont::hitPart(const Common::String &line, float x, float y, int pointX, int pointY, uint minAlpha, int start, int end, bool &hit) const {
	Vector2 size;
	size.x = 0;
	size.y = 0;
	float kerning = 0;
	for (uint i = 0; i < line.size(); i++) {
		const byte chr = line[i];
		Vector2 step;
		if (start > static_cast<int>(i) || end <= static_cast<int>(i)) {
			step = getSize(chr);
			step.x += kerning;
		} else {
			bool charIsHit = false;
			step = charHit(x + size.x, y, pointX, pointY, minAlpha, chr, kerning, charIsHit);
			if (charIsHit) {
				hit = true;
				return size;
			}
		}
		size.x += step.x;
		if (size.y < step.y)
			size.y = step.y;
		kerning = getKerning(chr, line.c_str()[i + 1]);
	}
	return size;
}

// CFont::HitAlignedPart (FA530)
Vector2 BitmapFont::hitAlignedPart(const Common::String &line, float x, float y, int pointX, int pointY, uint minAlpha, int align, float width, int start, int end, bool &hit) const {
	const Glyph &space = glyph(' ');
	const float spaceAdvance = space.advance;
	float textWidth;
	float textHeight;
	getTextSize(line, textWidth, textHeight);
	float left = x;
	float wideAdvance = spaceAdvance;
	switch (align) {
	case kAlignCenter:
		left = x - textWidth * 0.5f;
		y -= textHeight * 0.5f;
		break;
	case kAlignJustify: {
		uint spaces = 0;
		for (uint i = 0; i < line.size(); i++)
			spaces += line[i] == ' ';
		if (spaces) {
			wideAdvance = spaceAdvance + (width - textWidth) / spaces;
			if (wideAdvance > spaceAdvance * 5.0f)
				wideAdvance = spaceAdvance;
		}
		break;
	}
	case kAlignRight:
		left = x - textWidth;
		break;
	default:
		break;
	}
	space.advance = wideAdvance;
	Vector2 size = hitPart(line, left, y, pointX, pointY, minAlpha, start, end, hit);
	space.advance = spaceAdvance;
	size.x += left - x;
	return size;
}

// CFont::HitPart (FADA4): the lines and their places as PrintPart (FB264)
Vector2 BitmapFont::hitPart(const Common::String &text, float x, float y, int pointX, int pointY, uint minAlpha, float width, float height, int align, int verticalAlign, int start, int end, bool &hit) const {
	const Common::Array<Common::String> lines = divideString(text, static_cast<float>(static_cast<uint>(width)));
	if (align == kAlignRight)
		x += width;
	else if (align == kAlignCenter)
		x += width * 0.5f;

	float totalHeight = 0;
	for (const Common::String &line : lines)
		totalHeight += lineHeight(line);
	if (verticalAlign == kVerticalCenter)
		y += (height - totalHeight) * 0.5f;
	else if (verticalAlign == kVerticalBottom)
		y += height - lineHeight(lines[0]);

	int consumed = 0;
	float lineTop = 0;
	bool lineHit = false;
	for (const Common::String &line : lines) {
		hitAlignedPart(line, x, y + lineTop, pointX, pointY, minAlpha, align, width, start - consumed, end - consumed, lineHit);
		lineTop += totalHeight / lines.size();
		if (line == " ")
			lineTop += _extraLineSpacing;
		if (lineHit)
			hit = true;
		consumed += line.size() + 1;
	}
	Vector2 size;
	size.x = width;
	size.y = lineTop;
	return size;
}

void BitmapFont::drawCentered(Graphics::ManagedSurface &target, const Common::Rect &bounds, const Common::String &text) const {
	print(target, text, bounds.left, bounds.top, bounds.width(), bounds.height(), kAlignCenter, kVerticalCenter);
}

} // End of namespace NGI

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
#include "common/file.h"
#include "common/formats/xmlparser.h"
#include "common/ptr.h"

namespace NGI {

Common::String NGIEngine::getText(const Common::String &id) {
	if (!_textContainer) {
		_textContainer.reset(new TextContainer());
		if (!_textContainer->load(Common::Path(Common::String("data/res_") + getResourceLocale())))
			warning("Could not load the texts of the game");
	}
	return _textContainer->getText(id);
}

const TextContainer::NodeList &NGIEngine::getTextNode(const Common::String &id) {
	getText(id);
	return _textContainer->getTextNode(id);
}

const BitmapFont *NGIEngine::getFont(const Common::String &name) {
	if (!_fonts.contains(name)) {
		Common::SharedPtr<BitmapFont> font(new BitmapFont());
		if (!font->load(Common::Path(Common::String("data/res_") + getResourceLocale()).join("Fonts").join(name)))
			font.reset();
		_fonts[name] = font;
	}
	return _fonts[name].get();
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

bool TextContainer::load(const Common::Path &directory) {
	Common::File encoding, texts;
	if (!encoding.open(directory.join("enc.dat")) || encoding.size() < 2 || (encoding.size() & 1) ||
			!texts.open(directory.join("texts.xml")) || texts.readUint16LE() != 0xfeff)
		return false;

	Common::HashMap<uint16, byte> codes;
	for (int i = 128; encoding.pos() + 2 < encoding.size(); ++i) {
		const uint16 c = encoding.readUint16LE();
		if (!codes.contains(c))
			codes[c] = i;
	}
	const uint16 first = encoding.readUint16LE();
	const int base = codes.size() + 1 - 128 - first;
	// The UTF-16 resource starts with a code page line and ends with </TEXTCONTAINER>.
	const int64 size = texts.size();
	while (texts.pos() + 2 <= size) {
		if (texts.readUint16LE() == '\n')
			break;
	}
	Common::String xml("<?xml version=\"1.0\"?><TEXTCONTAINER>");
	while (texts.pos() + 2 <= size) {
		const uint16 c = texts.readUint16LE();
		xml += c < 128 ? (byte)c : codes.getValOrDefault(c, (byte)(base + c));
	}
	Common::ScopedPtr<XmlNode> document(parseXmlDocument(xml, "texts.xml"));
	if (!document)
		return false;

	// std::map insert: the first TEXT of an id stays; CTextContainer::GetTextNode takes its children
	Common::StringMap strings;
	Common::HashMap<Common::String, NodeList> nodes;
	const XmlNode &container = document->child("TEXTCONTAINER");
	for (uint i = 0; i < container.childCount(); i++) {
		const XmlNode &text = container[i];
		if (text.name() != "TEXT")
			continue;
		const Common::String id = text.attrStr("id", "");
		if (strings.contains(id))
			continue;
		strings[id] = unescapeText(text.attrStr("text", ""));
		NodeList &list = nodes[id];
		for (uint j = 0; j < text.childCount(); j++) {
			Common::StringMap attributes;
			for (uint k = 0; k < text[j].attrCount(); k++)
				attributes[text[j].attrName(k)] = text[j].attrValue(k);
			list.push_back(attributes);
		}
	}
	_strings = strings;
	_nodes = nodes;
	return true;
}

const TextContainer::NodeList &TextContainer::getTextNode(const Common::String &id) const {
	static const NodeList empty;
	const Common::HashMap<Common::String, NodeList>::const_iterator it = _nodes.find(id);
	return it == _nodes.end() ? empty : it->_value;
}

class BitmapFont::Loader : public Common::XMLParser {
public:
	Loader(BitmapFont &font, const Common::Path &path) : _font(font), _directory(path.getParent()) {}

private:
	BitmapFont &_font;
	Common::Path _directory;

	// CFont::Load (FAA08): the page of the cache; it stays loaded, the glyphs are blitted from it
	static Texture *loadPage(const Common::Path &path) {
		Texture *page = createTexture(path);
		page->loadTexture();
		return page;
	}

	CUSTOM_XML_PARSER(Loader) {
		XML_KEY(font)
			// older CFont::CFont format (dlg.xml, dbg.xml, root Font): one texture, glyphs by rectangles
			XML_PROP(texture, false)
			XML_PROP(width, false)
			XML_PROP(height, false)
			XML_KEY(Char)
				XML_PROP(char, true)
				XML_PROP(tu, false)
				XML_PROP(tv, false)
				XML_PROP(tw, false)
				XML_PROP(th, false)
				XML_PROP(a, false)
				XML_PROP(c, false)
			KEY_END()
			XML_KEY(info)
				XML_PROP(face, false)
				XML_PROP(size, false)
				XML_PROP(bold, false)
				XML_PROP(italic, false)
				XML_PROP(charset, false)
				XML_PROP(unicode, false)
				XML_PROP(stretchH, false)
				XML_PROP(smooth, false)
				XML_PROP(aa, false)
				XML_PROP(padding, false)
				XML_PROP(spacing, false)
				XML_PROP(outline, false)
				XML_PROP(add_spacing, false)
				XML_PROP(noScale, false)
				XML_PROP(srokeThickness, false)
				XML_PROP(srokeColor, false)
				XML_PROP(srokeHeight, false)
			KEY_END()
			XML_KEY(common)
				XML_PROP(lineHeight, false)
				XML_PROP(base, false)
				XML_PROP(scaleW, false)
				XML_PROP(scaleH, false)
				XML_PROP(pages, false)
				XML_PROP(packed, false)
				XML_PROP(alphaChnl, false)
				XML_PROP(redChnl, false)
				XML_PROP(greenChnl, false)
				XML_PROP(blueChnl, false)
			KEY_END()
			XML_KEY(pages)
				XML_KEY(page)
					XML_PROP(id, true)
					XML_PROP(file, true)
				KEY_END()
			KEY_END()
			XML_KEY(chars)
				XML_PROP(count, false)
				XML_KEY(char)
					XML_PROP(id, true)
					XML_PROP(x, true)
					XML_PROP(y, true)
					XML_PROP(width, true)
					XML_PROP(height, true)
					XML_PROP(xoffset, true)
					XML_PROP(yoffset, true)
					XML_PROP(xadvance, true)
					XML_PROP(page, true)
					XML_PROP(chnl, false)
				KEY_END()
			KEY_END()
			XML_KEY(kernings)
				XML_PROP(count, false)
				XML_KEY(kerning)
					XML_PROP(first, true)
					XML_PROP(second, true)
					XML_PROP(amount, true)
				KEY_END()
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_font(ParserNode *node) {
		if (!node->values.contains("texture"))
			return true;
		Texture *page = loadPage(_directory.join(node->values["texture"]));
		if (page->getDimensions().x == 0)
			return parserError("Missing bitmap font page");
		_font._pages.push_back(page);
		g_ngi->incrementLoadingPercent(1); // CFont::Load (FAA08): a unit per texture page
		return true;
	}

	// CFont::CFont: glyph rect is (tu, tv, tw, th), no offset, advances by width; "a", "c" unused
	bool parserCallback_Char(ParserNode *node) {
		const int id = atoi(node->values["char"].c_str());
		if (_font._glyphs.contains(id))
			return true;
		Glyph &g = _font._glyphs[id];
		g.page = 0;
		const int x = atoi(node->values.getValOrDefault("tu").c_str());
		const int y = atoi(node->values.getValOrDefault("tv").c_str());
		const int w = atoi(node->values.getValOrDefault("tw").c_str());
		const int h = atoi(node->values.getValOrDefault("th").c_str());
		const Dims size = _font._pages[0]->getDimensions();
		if (x < 0 || y < 0 || w < 0 || h < 0 || x > size.x - w || y > size.y - h)
			return parserError("Glyph outside bitmap font page");
		g.source = Common::Rect(x, y, x + w, y + h);
		g.advance = w;
		_font._lineHeight = MAX(_font._lineHeight, h);
		_font._maxWidth = MAX(_font._maxWidth, _font.getCharWidth(id));
		g_ngi->incrementLoadingPercent(1); // a unit per glyph
		return true;
	}
	bool parserCallback_pages(ParserNode *) { return true; }
	bool parserCallback_chars(ParserNode *) { return true; }
	bool parserCallback_kernings(ParserNode *) { return true; }

	bool parserCallback_info(ParserNode *node) {
		_font._outline = atof(node->values.getValOrDefault("outline").c_str());
		_font._extraLineSpacing = atoi(node->values.getValOrDefault("add_spacing").c_str());
		_font._size = atoi(node->values.getValOrDefault("size").c_str());
		_font._strokeThickness = atoi(node->values.getValOrDefault("srokeThickness", "2").c_str());
		_font._strokeHeight = static_cast<float>(atof(node->values.getValOrDefault("srokeHeight", "0.3").c_str()));
		XmlNode info("info");
		info.appendAttr("srokeColor", node->values.getValOrDefault("srokeColor"));
		_font._strokeColor = info.attrColor("srokeColor", 0, 0, 0, 1);
		int x = 0, y = 0;
		if (node->values.contains("spacing") && !parseIntegerKey(node->values["spacing"], 2, &x, &y))
			return parserError("Invalid bitmap font spacing");
		_font._spacing = Common::Point(x, y);
		return true;
	}

	bool parserCallback_common(ParserNode *node) {
		_font._lineHeight = atoi(node->values.getValOrDefault("lineHeight").c_str());
		return true;
	}

	bool parserCallback_page(ParserNode *node) {
		if (atoi(node->values["id"].c_str()) != (int)_font._pages.size())
			return parserError("Invalid bitmap font page index");
		Texture *page = loadPage(_directory.join(node->values["file"]));
		if (page->getDimensions().x == 0)
			return parserError("Missing bitmap font page");
		_font._pages.push_back(page);
		g_ngi->incrementLoadingPercent(1);
		return true;
	}

	bool parserCallback_char(ParserNode *node) {
		const int id = atoi(node->values["id"].c_str());
		if (_font._glyphs.contains(id))
			return true;

		Glyph &g = _font._glyphs[id];
		g.page = atoi(node->values["page"].c_str());
		if (g.page < 0 || (uint)g.page >= _font._pages.size())
			return parserError("Unknown bitmap font page");
		const Dims size = _font._pages[g.page]->getDimensions();
		int x = atoi(node->values["x"].c_str()), y = atoi(node->values["y"].c_str());
		int w = atoi(node->values["width"].c_str()), h = atoi(node->values["height"].c_str());
		if (x < 0 || y < 0 || w < 0 || h < 0 || x > size.x - w || y > size.y - h)
			return parserError("Glyph outside bitmap font page");
		g.source = Common::Rect(x, y, x + w, y + h);
		g.offset = Common::Point(atoi(node->values["xoffset"].c_str()), atoi(node->values["yoffset"].c_str()));
		g.advance = atoi(node->values["xadvance"].c_str());
		if (!g.advance)
			g.advance = w;
		_font._maxWidth = MAX(_font._maxWidth, _font.getCharWidth(id));
		g_ngi->incrementLoadingPercent(1);
		return true;
	}

	bool parserCallback_kerning(ParserNode *node) {
		const byte first = atoi(node->values["first"].c_str());
		const byte second = atoi(node->values["second"].c_str());
		_font._kerning[first * 256 + second] = atoi(node->values["amount"].c_str());
		return true;
	}
};

bool BitmapFont::load(const Common::Path &path) {
	BitmapFont font;
	Loader loader(font, path);
	if (!loader.loadFile(path) || !loader.parse() || font._glyphs.empty()) {
		warning("Could not load bitmap font %s", path.toString().c_str());
		return false;
	}
	// CFont::Load unloads every page again after the glyphs: a unit each
	for (uint i = 0; i < font._pages.size(); i++)
		g_ngi->incrementLoadingPercent(1);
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

int BitmapFont::getCharWidth(uint32 chr) const {
	return (int)roundf(getCharAdvance(chr));
}

int BitmapFont::getKerningOffset(uint32 left, uint32 right) const {
	return _kerning.getValOrDefault(left * 256 + right);
}

Common::Rect BitmapFont::getBoundingBox(uint32 chr) const {
	const Glyph &g = glyph(chr);
	return Common::Rect(g.offset, g.source.width(), g.source.height());
}

void BitmapFont::drawChar(Graphics::Surface *target, uint32 chr, int x, int y, uint32 color) const {
	Graphics::ManagedSurface view;
	view.surfacePtr()->init(target->w, target->h, target->pitch, target->getPixels(), target->format);
	drawChar(&view, chr, x, y, color);
}

void BitmapFont::drawChar(Graphics::ManagedSurface *target, uint32 chr, int x, int y, uint32 color) const {
	const Glyph &g = glyph(chr);
	if (!g.source.isEmpty())
		_pages[g.page]->blitTo(*target, g.source, Common::Point(x, y) + g.offset);
}

float BitmapFont::lineHeight(const Common::String &line) const {
	float height = 0;
	for (const char c : line)
		height = MAX<float>(height, getBoundingBox((byte)c).bottom + 2 * _outline + _spacing.y);
	return height;
}

float BitmapFont::lineWidth(const Common::String &line) const {
	float width = 0;
	for (uint i = 0; i < line.size(); i++)
		width += getCharAdvance((byte)line[i]) + (i ? getKerningOffset((byte)line[i - 1], (byte)line[i]) : 0);
	return width;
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

// CFont::GetTextSize (F9CCC): width = advances + kerning to the next letter, height = tallest
void BitmapFont::getTextSize(const Common::String &text, float &width, float &height, float spacing) const {
	width = 0;
	height = 0;
	for (uint i = 0; i < text.size(); i++) {
		width += getCharAdvance((byte)text[i]) + (i + 1 < text.size() ? getKerningOffset((byte)text[i], (byte)text[i + 1]) : 0) + spacing;
		height = MAX<float>(height, getBoundingBox((byte)text[i]).bottom + 2 * _outline + _spacing.y);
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

static int roundAwayFromZero(float value) {
	return (int)(value + (value < 0.0f ? -0.5f : 0.5f));
}

// CFont::PrintRotate (FA358), PrintCharRotate (F9880), CRender::DrawFontQuadRotate (11E16C):
// glyph quad corners turned about the text start (CalcRotatePoints), plain 2D rotation + pivot
void BitmapFont::printRotate(Graphics::ManagedSurface &target, const Common::String &text, float x, float y, float angle) const {
	const float cosine = cosf(angle);
	const float sine = sinf(angle);
	const Common::Point wide = &target == &g_ngi->_backgroundSurface ? Common::Point(g_ngi->_wideOfs, 0) : Common::Point();
	float advance = 0;
	for (uint i = 0; i < text.size(); i++) {
		const int kerning = i ? getKerningOffset((byte)text[i - 1], (byte)text[i]) : 0;
		const Glyph &g = glyph((byte)text[i]);
		const Bitmap *bitmap = g.source.isEmpty() ? nullptr : _pages[g.page]->getPixelData();
		if (bitmap && bitmap->_surface) {
			const Graphics::ManagedSurface &page = *bitmap->_surface;
			const int left = roundAwayFromZero(x + advance + g.offset.x + kerning);
			const int top = roundAwayFromZero(y + g.offset.y);
			const int width = g.source.width();
			const int height = g.source.height();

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
						const int px = g.source.left + sx;
						const int py = g.source.top + sy;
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

	for (const Common::String &line : lines) {
		printAligned(target, line, x, y, align, width, color, z);
		y += totalHeight / lines.size();
		if (line == " ")
			y += _extraLineSpacing;
	}
}

// CFont::GetSize (F96B0)
Vector2 BitmapFont::getSize(byte chr) const {
	Vector2 size;
	size.x = getCharAdvance(chr);
	size.y = getBoundingBox(chr).bottom + 2 * _outline + _spacing.y;
	return size;
}

// CFont::PrintChar (F9700): z is the depth of the quad, there is none here
Vector2 BitmapFont::printChar(Graphics::ManagedSurface &target, const XmlColor &color, float x, float y, float z, byte chr, float kerning) const {
	static bool warnedColor = false;
	if (!warnedColor && (color.r != 1.0f || color.g != 1.0f || color.b != 1.0f || color.a != 1.0f)) {
		warning("STUB/untested: CFont::PrintChar: the colour %g %g %g %g is not applied (the glyphs are drawn as they are)", color.r, color.g, color.b, color.a);
		warnedColor = true;
	}
	(void)z;
	const Glyph &g = glyph(chr);
	if (!g.source.isEmpty())
		_pages[g.page]->blitTo(target, g.source, Common::Point(roundAwayFromZero(x + g.offset.x + kerning), roundAwayFromZero(y + g.offset.y)));
	Vector2 size;
	size.x = g.advance + g.offset.x + kerning + 2 * _outline + _spacing.x;
	size.y = g.source.height() + g.offset.y + 2 * _outline + _spacing.y;
	if (_stroke) {
		warning("STUB/untested: CFont::PrintChar: the stroke line (CFont +100) is drawn as a filled bar");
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
		kerning = getKerningOffset(chr, (byte)line.c_str()[i + 1]);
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
		kerning = getKerningOffset(chr, (byte)line.c_str()[i + 1]);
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
		kerning = getKerningOffset(chr, (byte)line.c_str()[i + 1]);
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

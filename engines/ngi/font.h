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

#ifndef NGI_FONT_H
#define NGI_FONT_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/str.h"
#include "common/hash-str.h"
#include "common/ptr.h"
#include "graphics/font.h"

#include "ngi/ngi.h"
#include "ngi/gobject.h"
#include "ngi/vector2.h"
#include "ngi/xmlnode.h"

namespace NGI {

class Texture;

class TextContainer : public GObject {
	friend struct XmlCheck;

public:
	/** CTextContainer::CTextContainer (125588) */
	TextContainer() {}
	using GObject::load;
	/** CTextContainer::Load (1258E0) */
	bool load(const Common::Path &directory);
	/** PP_Wcstombs (125722): a wide character in the code page of the game */
	byte wcstombs(uint16 c) const;
	/** CTextContainer::GetText (125834): the id itself when the game has no such text */
	Common::String getText(const Common::String &id) const { return _strings.getValOrDefault(id, id); }
	/** CTextContainer::GetTextNode (1255D8): the first TEXT node of the id, or none */
	const XmlNode *getTextNode(const Common::String &id) const;
	/** Maps the texts of this container to those of the other one (D6516) */
	void retranslation(const TextContainer &other, Common::StringMap &map) const;

private:
	int _codePage = 0; // +8: the number in the first line of texts.xml
	Common::ScopedPtr<XmlNode> _document; // +12
	Common::HashMap<uint16, byte> _codes; // +16: wide character to byte, key 0 holds the last number of enc.dat
	Common::StringMap _strings; // +40
};

class BitmapFont : public Graphics::Font {
	friend struct XmlCheck;

public:
	// The values of the original (CGuiText "align" and "vertical_align")
	enum Align { kAlignLeft = 0, kAlignRight = 1, kAlignCenter = 2, kAlignJustify = 3 };
	enum VerticalAlign { kVerticalCenter = 2, kVerticalTop = 4, kVerticalBottom = 5 };

	bool load(const Common::Path &path);
	/** CFont::CFont (FB720): reads the file, no textures */
	bool create(const Common::Path &path);
	/** CFont::Load (FAA08): the page textures; adds the bytes of the glyphs loaded first now */
	bool loadPages(uint *size = nullptr);
	/** The textures of the pages are there (a font that was made but not loaded has none) */
	bool hasPages() const { return !_pages.empty(); }
	void drawCentered(Graphics::ManagedSurface &target, const Common::Rect &bounds, const Common::String &text) const;
	/** CFont::Print with the vertical alignment; color and z as the original (white, 0) */
	void print(Graphics::ManagedSurface &target, const Common::String &text, float x, float y, float width, float height, int align, int verticalAlign, const XmlColor &color = XmlColor(), float z = 0) const;
	/** CFont::GetTextSize (F9CCC): one line, the spacing is added to every character */
	void getTextSize(const Common::String &text, float &width, float &height, float spacing = 0) const;
	/** CFont::GetTextSize (FACE2): divided to the width, the widest line, the heights added */
	Vector2 getWrappedTextSize(const Common::String &text, float width, float spacing = 0) const;
	/** CFont::IsChar (F95AA): the font has the character */
	bool isChar(char chr) const;
	/** CFont::PrintAlignedSpacing (FA24C): one line with the spacing after every character */
	Vector2 printAlignedSpacing(Graphics::ManagedSurface &target, const Common::String &line, float x, float y, int align, float width, float spacing, const XmlColor &color = XmlColor(), float z = 0) const;
	/** CFont::PrintRotate (FA358): one line turned about (x, y), the angle in radians */
	Vector2 printRotate(Graphics::ManagedSurface &target, const Common::String &text, float x, float y, float angle, const XmlColor &color = XmlColor(), float z = 0) const;
	/** CFont::Print (F9E40): one line from (x, y), no alignment */
	Vector2 print(Graphics::ManagedSurface &target, const Common::String &line, const XmlColor &color, float x, float y, float z) const;
	/** CFont::PrintAligned: one line, x is its left, right or center */
	void printAligned(Graphics::ManagedSurface &target, const Common::String &line, float x, float y, int align, float width, const XmlColor &color = XmlColor(), float z = 0) const;
	/** CFont::PrintPart (FB264): the characters start .. end - 1, where the whole text has them */
	Vector2 printPart(Graphics::ManagedSurface &target, const Common::String &text, float x, float y, float width, float height, int align, int verticalAlign, int start, int end,
		const XmlColor &color = XmlColor(), float z = 0) const;
	/** CFont::HitPart (FADA4): sets hit when the point is on one of these characters */
	Vector2 hitPart(const Common::String &text, float x, float y, int pointX, int pointY, uint minAlpha, float width, float height, int align, int verticalAlign, int start, int end, bool &hit) const;

	// not in the original (CFont has no line height); the interface of Graphics::Font asks for one
	int getFontHeight() const override { return _size; }
	int getMaxCharWidth() const override;
	int getCharWidth(uint32 chr) const override;
	// CFont::GetSize: the outline makes the width fractional
	float getCharAdvance(uint32 chr) const;
	int getKerningOffset(uint32 left, uint32 right) const override;
	Common::Rect getBoundingBox(uint32 chr) const override;
	void drawChar(Graphics::Surface *target, uint32 chr, int x, int y, uint32 color) const override;
	void drawChar(Graphics::ManagedSurface *target, uint32 chr, int x, int y, uint32 color) const override;

private:
	friend class GuiTextField;
	// CharRect: x, y, w, h, xoffset, yoffset, advance, page (floats)
	struct GlyphRect {
		float left = 0;
		float top = 0;
		float w = 0;
		float h = 0;
		float width() const { return w; }
		float height() const { return h; }
		bool isEmpty() const { return w <= 0 || h <= 0; }
		/** the part of the page that is blitted: the original takes whole pixels */
		Common::Rect rect() const {
			const int x = static_cast<int>(left);
			const int y = static_cast<int>(top);
			return Common::Rect(x, y, x + static_cast<int>(w), y + static_cast<int>(h));
		}
	};
	struct Glyph {
		GlyphRect source;
		Vector2 offset = Vector2();
		// CharRect +24: the part methods widen the space of a justified line and put it back
		mutable float advance = 0;
		int page = 0;
	};
	bool init(const XmlNode &document, const Common::Path &path);
	void clearGlyphs();
	const Glyph &glyph(uint32 chr) const;
	Vector2 getSize(byte chr) const;
	Vector2 printChar(Graphics::ManagedSurface &target, const XmlColor &color, float x, float y, float z, byte chr, float kerning) const;
	Vector2 charHit(float x, float y, int pointX, int pointY, uint minAlpha, byte chr, float kerning, bool &hit) const;
	Vector2 printPart(Graphics::ManagedSurface &target, const Common::String &line, const XmlColor &color, float x, float y, float z, int start, int end) const;
	Vector2 printAlignedPart(Graphics::ManagedSurface &target, const Common::String &line, const XmlColor &color, float x, float y, float z, int align, float width, int start, int end) const;
	Vector2 printSpacing(Graphics::ManagedSurface &target, const Common::String &line, const XmlColor &color, float x, float y, float z, float spacing) const;
	Vector2 hitPart(const Common::String &line, float x, float y, int pointX, int pointY, uint minAlpha, int start, int end, bool &hit) const;
	Vector2 hitAlignedPart(const Common::String &line, float x, float y, int pointX, int pointY, uint minAlpha, int align, float width, int start, int end, bool &hit) const;
	/** CFont::GetKerning (F9BF4): the amount of a pair, else 0 */
	float getKerning(byte first, byte second) const;
	float lineHeight(const Common::String &line) const;
	Common::Array<Common::String> divideString(const Common::String &text, float width) const;
	Common::HashMap<int, Glyph> _glyphs;
	Common::HashMap<int, float> _kerning;
	Common::Array<Common::Path> _pagePaths; // +16
	Common::Array<Texture *> _pages; // the textures of the cache, not owned
	Vector2 _spacing = Vector2(); // +92, +96
	int _size = 0; // +12 (info size)
	bool _stroke = false; // +100: PrintChar draws the stroke line; nothing sets it
	int _strokeThickness = 2; // +104
	XmlColor _strokeColor; // +108
	float _strokeHeight = 0.3f; // +124
	float _outline = 0;
	float _extraLineSpacing = 0; // +128 (info add_spacing)
	bool _noScale = false; // +132, read by PrintCharRotate
};

} // End of namespace NGI

#endif

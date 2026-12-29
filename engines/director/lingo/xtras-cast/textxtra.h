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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_TEXTXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_TEXTXTRA_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/hash-str.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/str.h"
#include "common/ustr.h"

#include "graphics/macgui/macscrollbar.h"

#include "director/castmember/castmember.h"
#include "director/lingo/lingo.h"
#include "director/types.h"
#ifdef USE_DIRECTOR_3D
#include "director/w3d/w3d.h"
#endif

namespace Graphics {
class Font;
}

namespace Director {

class Shockwave3DXtraCastMember;
class XtraCastMember;

namespace TextXtra {

// As in the files, each is a bit of StyleRun::slant
enum {
	kStyleBold,
	kStyleItalic,
	kStyleUnderline,
	kStyleOutline,
	kStyleShadow,
	kStyleStrikeOut = 11,
	kStyleSuperScript,
	kStyleSubScript,
	kStyleAllCaps = 15,
	kStyleCount = 20
};

// The first character of a style, and what it looks like
struct StyleRun {
	uint start = 0;
	Common::String font;
	int size = 12;
	uint32 slant = 0;	// kStyle..., the first ones are the MacFont style bits
	uint16 color[3] = { 0, 0, 0 };
	int charSpacing = 0;
	int namedStyle = 0;	// Like "HTML Code", only kept for saving

	bool isSame(const StyleRun &other) const;
};

// As in the files
enum {
	kAlignLeft,
	kAlignCenter,
	kAlignRight,
	kAlignFull
};

enum {
	kTabLeft = 1,
	kTabCenter,
	kTabRight,
	kTabDecimal,
	kDefaultTabWidth = 24
};

struct Tab {
	int type = kTabLeft;
	int position = 0;
};

struct ParagraphStyle {
	int alignment = kAlignLeft;
	int topSpacing = 0, bottomSpacing = 0;
	int firstIndent = 0, leftIndent = 0, rightIndent = 0;	// The first one is added to the left one
	int lineHeight = 0;		// 0 if it depends on the font
	Common::Array<Tab> tabs;

	bool isSame(const ParagraphStyle &other) const;
};

enum {
	kLinkNormal,
	kLinkActive,	// While the mouse button is down
	kLinkVisited
};

struct Link {
	uint start, end;
	Common::String data;
	int state;
};

struct Document {
	Common::U32String text;
	Common::Array<StyleRun> styles;		// Sorted, at least one
	Common::Array<ParagraphStyle> paragraphs;	// One for each
	Common::Array<Link> links;		// Sorted
	StyleRun defaultStyle;			// Other styles are written as differences from it
	byte bgColor[3] = { 255, 255, 255 };
};

// The data of a member, in this order
enum {
	kEditable,
	kBoxType,
	kScrollTop,
	kAutoTab,
	kDirectToStage,
	kAntiAlias,
	kAntiAliasThreshold,
	kTextTop,
	kTextLeft,
	kTextBottom,
	kTextRight,
	kKerning,
	kKerningThreshold,
	kHypertextStyles,
	kRegPointY,
	kRegPointX,
	kCenterRegPoint,
	kPreRender,
	kSaveBitmap,
	kSettingCount
};

// The values of antiAlias. Before Director 11 there are only the first two
enum {
	kAliasNone,
	kAliasLargerThan,	// Smooth from the threshold on
	kAliasAuto,			// Smooth where the font asks for it
	kAliasSubpixel = 9,
	kAliasGrayscale
};

enum {
	kBoxAdjust,		// The height follows the text
	kBoxScroll,
	kBoxFixed
};

// The 3D mode in the data of a member (D8.5+)
enum {
	k3DDataStart = 76,
	k3DDisplayMode = 112,
	k3DCameraFlags = 428,	// Which properties of the camera were changed
	k3DDataSize = 432
};

// The characters of a line without its line break, and where it is
struct Line {
	uint start, end;
	Common::Array<int> positions;	// Of each character, and of the end
	int top, baseline, baseline3D, bottom;
};

// From the stage to the text of a sprite, which can be turned. Negative outside of a turned one
Common::Point getTextLocation(Channel *channel, const Common::Point &location);

// For the left button. The message hyperlinkClicked is sent when it is released.
void handleMouse(uint16 spriteId, const Common::Point &location, bool isDown);
void dragMouse(uint16 spriteId, const Common::Point &location);

// The sprite which gets the keys, 0 if they are switched off. Without one, the
// first sprite which can use them gets them, or it is -1.
int getKeyboardFocus();
void setKeyboardFocus(int spriteId, bool isAllSelected);

inline bool isLineBreak(uint32 c) { return c == '\r' || c == '\n'; }

// Text without the mark of the format at its start is plain text
void readHTML(const Common::U32String &html, Document &document);
void readRTF(const Common::U32String &rtf, Document &document);
void readFile(const Common::Array<byte> &data, Document &document);
Common::String writeHTML(const Document &document);
Common::String writeRTF(const Document &document);

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);
bool decodeXMED(const Common::Array<byte> &data, Document &document, Common::CodePage encoding);
Common::Array<byte> encodeXMED(const Common::Array<byte> &original, const Document &document, Common::CodePage encoding, bool isMac, int32 version);
void parseXtraData(const Common::Array<byte> &data, int32 (&settings)[kSettingCount]);

} // End of namespace TextXtra

// "Text" Asset Xtra cast member (D7+), display-only in the Projector.
// Successor of the RTE rich text pipeline: both serialize Hermes-Paige
// documents (https://github.com/nmatavka/Hermes-Paige), RTE as binary
// chunks, this one as an ASCII-hex encoded 'XMED' child resource.
class TextXtraCastMember : public CastMember {
public:
	TextXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	TextXtraCastMember(Cast *cast, uint16 castId, TextXtraCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new TextXtraCastMember(cast, castId, *this)); }

	~TextXtraCastMember() override;

	void load() override;
	void importFile(const Common::Array<byte> &data);

#ifdef USE_DIRECTOR_3D
	// Shows the text in the 3D mode, nullptr without it
	Shockwave3DXtraCastMember *get3DMember();
	// Also undoes all changes of the world
	void start3D();

	bool isModified() override { return _is3D || CastMember::isModified(); }
	bool isTextMember() const override { return !_is3D; }
	bool isDirectToStage() override;
#endif
	bool isEditable() override { return _settings[TextXtra::kEditable] && !_is3D; }
	bool canBeTurned() override { return !_is3D && !_settings[TextXtra::kDirectToStage]; }
	bool is3D() const { return _is3D; }
	// It is beside the text
	bool hasScrollBar() const { return _settings[TextXtra::kBoxType] == TextXtra::kBoxScroll && !_is3D; }
	Common::Rect getInitialRect() override;
	Common::Rect getBbox() override;
	Common::Rect getBbox(int16 currentWidth, int16 currentHeight) override;
	Common::Point getRegistrationOffset() override;
	Common::Point getRegistrationOffset(int16 width, int16 height) override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	Graphics::Surface *getRGBImage() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
#ifdef USE_DIRECTOR_3D
	bool hasSpriteProp(const Common::String &propName) override;
	Datum getSpriteProp(int spriteId, const Common::String &propName) override;
	void setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) override;
	Symbol getSpriteMethod(const Common::String &methodName) override;
#endif
	void runEvents() override;
	Symbol getMethod(const Common::String &methodName) override;
	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	Common::String formatInfo() override;

	bool canWriteCastData() override;
	void writeCastData(Common::SeekableWriteStream *writeStream) override;
	bool isMediaTag(uint32 tag) override { return tag == MKTAG('X', 'M', 'E', 'D'); }
	bool isMediaChanged() override { return _loaded && (isEdited() || _index == -1); }
	void writeMedia(Common::Array<SavedChunk> &media) override;

#ifdef USE_DIRECTOR_3D
	// The characters as they are placed in the member, y goes up from the bottom
	Common::Array<W3DGlyph> getGlyphs();

#endif
	// Parts of the text. The new text gets the style of what it replaces, or of
	// the character before it.
	void replaceText(uint start, uint end, const Common::U32String &text, bool useDefaultStyle = false);
	static bool isStyleProp(const Common::String &propName);
	Datum getStyleProp(uint start, uint end, const Common::String &propName) const;
	void setStyleProp(uint start, uint end, const Common::String &propName, const Datum &value);

	// Characters and lines are counted from 1
	Common::Point getCharLocation(int position);
	int getCharAt(const Common::Point &location);
	int getLineLocation(int number);
	int getLineAt(int y);

	enum PointPart {
		kPointChar,
		kPointWord,
		kPointItem,
		kPointLine,
		kPointHyperlink
	};
	// The number of the character and so on, for the pointTo... functions
	int getPartAt(const Common::Point &location, PointPart part);

	// The index of the link at a point, or -1
	int getLinkAt(const Common::Point &location);
	void setLinkState(int link, int state);

	void setSelection(int start, int end);
	void moveCaret(uint position, bool isExtended);
	uint getCaretAt(const Common::Point &location);
	// Returns false for keys which are not used
	bool handleKey(const Common::KeyState &key);

	int getScrollTop() const;	// Within the limits
	void setScrollTop(int top);
	void scrollByLine(int count);
	void scrollByPage(int count);
	// For the left button, the location is that in the sprite
	void clickText(const Common::Point &location, bool isEditable, bool isDoubleClick, bool isExtended);
	void dragText(const Common::Point &location);
	void releaseMouse(const Common::Point &location);

	Common::U32String _text;
	Common::Array<TextXtra::Link> _links;	// Sorted
	int _pressedLink = -1;

private:
	int getMaxScroll() const;
	int getLineDistance(int edge, bool isBottom, bool isInside) const;
	void scrollToCaret();
	void findWord(uint position, uint &start, uint &end) const;
	void drawCaret(Graphics::ManagedSurface &surface) const;
	void updateScrollBar();
	void dragThumb(const Common::Point &location, bool isReleased);

	void centerRegPoint();
	// All of the text, or its shape in black
	Datum getPicture(bool isShape);
	Datum getMissingFonts() const;
	void drawText(Graphics::ManagedSurface &surface, bool isBlack, bool showsSelection = false) const;
	const Graphics::Font *getOutlineFont(const TextXtra::StyleRun &style, bool isSmooth = true) const;
	const Graphics::Font *getSmoothFont(const TextXtra::StyleRun &style) const;
	uint getParagraph(uint position) const;

	uint findStyle(uint position) const;
	int findLink(uint position) const;
	// How the character is drawn, which is different for links
	TextXtra::StyleRun getDrawnStyle(uint position) const;
	uint splitStyle(uint position);
	void mergeStyles();
	int getTextHeight() const;
	// The height and the 3D model follow the text
	void setTextModified();
#ifdef USE_DIRECTOR_3D
	void read3DData();
	Shockwave3DXtraCastMember *make3DMember();
#endif
	// Also gets the font of each character
	Common::Array<TextXtra::Line> getLines(Common::Array<const Graphics::Font *> &fonts, bool hasOutlines) const;

	void setDocument(const TextXtra::Document &document);
	TextXtra::Document getDocument() const;

	Common::Array<TextXtra::StyleRun> _styles;
	Common::Array<TextXtra::ParagraphStyle> _paragraphs;	// One for each
	TextXtra::StyleRun _defaultStyle;
	TextXtra::StyleRun _appendedStyle;	// Of text put after the member: the style of the last text which was set as a whole
	byte _bgColor[3] = { 255, 255, 255 };
	int32 _settings[TextXtra::kSettingCount] = { 0, 0, 0, 0, 0, 1, 14, 0, 0, 0, 0, 1, 14, 1, 0, 0, 0, 0, 0 };
	// D11.5+: a number of its own behind the settings, without it the outlines of the letters are not fitted to the pixels
	bool _isHinted = true;
	bool _wordWrap = true;		// Not in the files
	Common::Rect _spriteRect;	// What the sprites know
	// The caret is one of the ends, the other one stays when it is extended
	uint _selectionStart = 0, _selectionEnd = 0, _caret = 0;
	bool _isCaretShown = false;
	enum MouseMode { kMouseNone, kMouseSelect, kMouseSelectWords };
	MouseMode _mouseMode = kMouseNone;
	uint _dragStart = 0, _dragEnd = 0;
	Graphics::MacScrollBar _scrollBar;
	mutable Common::HashMap<Common::String, Common::SharedPtr<Graphics::Font> > _smoothFonts;

	bool _is3D = false;				// Never without a renderer
	Common::Array<byte> _data3D;		// Used by read3DData(), kept for saving
	bool _isUndecoded = false;	// The text could not be read, so saving would lose it
#ifdef USE_DIRECTOR_3D
	bool _isNew3DText = false;
	bool _isAutoCamera = true;		// Only tells that the camera has not been changed
	W3DModelResource _extruder;		// The properties of the text model
	Datum _model3D;					// Its model resource
	// Only created once it is needed
	Shockwave3DXtraCastMember *_member3D = nullptr;
#endif
};

// If it comes with the system of the movie
bool hasSystemFont(const Common::String &name);
// With the names of Windows, also on the Mac. slant is a MacFont one
const Graphics::Font *getSystemFont(const Common::String &name, int size, int slant);
// nullptr if the system does not have it
Common::SeekableReadStream *openSystemFont(const Common::String &name, int slant);

} // End of namespace Director

#endif

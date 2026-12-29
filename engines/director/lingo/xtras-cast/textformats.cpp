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

#include "common/tokenizer.h"
#include "common/util.h"

#include "director/director.h"
#include "director/lingo/xtras-cast/textxtra.h"

// HTML and RTF of text cast members. Both follow the filters of Paige, also
// where these are unusual, as movies were made with their results.

namespace Director {

namespace TextXtra {

enum {
	kListIndent = 36,
	kTwipsPerPixel = 20,
	kMaxFontSizeLevel = 7
};

static const int fontSizeLevels[kMaxFontSizeLevel] = { 9, 10, 12, 14, 18, 24, 32 };

// The characters from 160 to 255
static const char *const latin1Names[96] = {
	"nbsp", "iexcl", "cent", "pound", "curren", "yen", "brvbar", "sect", "uml", "copy", "ordf", "laquo", "not", "shy", "reg", "macr",
	"deg", "plusmn", "sup2", "sup3", "acute", "micro", "para", "middot", "cedil", "sup1", "ordm", "raquo", "frac14", "frac12", "frac34", "iquest",
	"Agrave", "Aacute", "Acirc", "Atilde", "Auml", "Aring", "AElig", "Ccedil", "Egrave", "Eacute", "Ecirc", "Euml", "Igrave", "Iacute", "Icirc", "Iuml",
	"ETH", "Ntilde", "Ograve", "Oacute", "Ocirc", "Otilde", "Ouml", "times", "Oslash", "Ugrave", "Uacute", "Ucirc", "Uuml", "Yacute", "THORN", "szlig",
	"agrave", "aacute", "acirc", "atilde", "auml", "aring", "aelig", "ccedil", "egrave", "eacute", "ecirc", "euml", "igrave", "iacute", "icirc", "iuml",
	"eth", "ntilde", "ograve", "oacute", "ocirc", "otilde", "ouml", "divide", "oslash", "ugrave", "uacute", "ucirc", "uuml", "yacute", "thorn", "yuml"
};

static const struct {
	const char *name;
	uint32 character;
} characterNames[] = {
	{ "amp", '&' },
	{ "lt", '<' },
	{ "gt", '>' },
	{ "quot", '"' },
	{ "emdash", 0x2014 },
	{ "trade", 0x2122 }
};

static const struct {
	const char *name;
	uint32 color;
} colorNames[] = {
	{ "aliceblue", 0xf0f8ff }, { "antiquewhite", 0xfaebd7 }, { "aqua", 0x00ffff }, { "aquamarine", 0x7fffd4 },
	{ "azure", 0xf0ffff }, { "beige", 0xf5f5dc }, { "bisque", 0xffe4c4 }, { "black", 0x000000 },
	{ "blanchedalmond", 0xffebcd }, { "blue", 0x0000ff }, { "blueviolet", 0x8a2be2 }, { "brown", 0xa52a2a },
	{ "burlywood", 0xdeb887 }, { "cadetblue", 0x5f9ea0 }, { "chartreuse", 0x7fff00 }, { "chocolate", 0xd2691e },
	{ "coral", 0xff7f50 }, { "cornflowerblue", 0x6495ed }, { "cornsilk", 0xfff8dc }, { "crimson", 0xdc143c },
	{ "cyan", 0x00ffff }, { "darkblue", 0x00008b }, { "darkcyan", 0x008b8b }, { "darkgoldenrod", 0xb8860b },
	{ "darkgray", 0xa9a9a9 }, { "darkgreen", 0x006400 }, { "darkgrey", 0xa9a9a9 }, { "darkkhaki", 0xbdb76b },
	{ "darkmagenta", 0x8b008b }, { "darkolivegreen", 0x556b2f }, { "darkorange", 0xff8c00 }, { "darkorchid", 0x9932cc },
	{ "darkred", 0x8b0000 }, { "darksalmon", 0xe9967a }, { "darkseagreen", 0x8fbc8f }, { "darkslateblue", 0x483d8b },
	{ "darkslategray", 0x2f4f4f }, { "darkslategrey", 0x2f4f4f }, { "darkturquoise", 0x00ced1 }, { "darkviolet", 0x9400d3 },
	{ "deeppink", 0xff1493 }, { "deepskyblue", 0x00bfff }, { "dimgray", 0x696969 }, { "dimgrey", 0x696969 },
	{ "dodgerblue", 0x1e90ff }, { "firebrick", 0xb22222 }, { "floralwhite", 0xfffaf0 }, { "forestgreen", 0x228b22 },
	{ "fuchsia", 0xff00ff }, { "gainsboro", 0xdcdcdc }, { "ghostwhite", 0xf8f8ff }, { "gold", 0xffd700 },
	{ "goldenrod", 0xdaa520 }, { "gray", 0x808080 }, { "green", 0x008000 }, { "greenyellow", 0xadff2f },
	{ "grey", 0x808080 }, { "honeydew", 0xf0fff0 }, { "hotpink", 0xff69b4 }, { "indianred", 0xcd5c5c },
	{ "indigo", 0x4b0082 }, { "ivory", 0xfffff0 }, { "khaki", 0xf0e68c }, { "lavender", 0xe6e6fa },
	{ "lavenderblush", 0xfff0f5 }, { "lawngreen", 0x7cfc00 }, { "lemonchiffon", 0xfffacd }, { "lightblue", 0xadd8e6 },
	{ "lightcoral", 0xf08080 }, { "lightcyan", 0xe0ffff }, { "lightgoldenrodyellow", 0xfafad2 }, { "lightgray", 0xd3d3d3 },
	{ "lightgreen", 0x90ee90 }, { "lightgrey", 0xd3d3d3 }, { "lightpink", 0xffb6c1 }, { "lightsalmon", 0xffa07a },
	{ "lightseagreen", 0x20b2aa }, { "lightskyblue", 0x87cefa }, { "lightslategray", 0x778899 }, { "lightslategrey", 0x778899 },
	{ "lightsteelblue", 0xb0c4de }, { "lightyellow", 0xffffe0 }, { "lime", 0x00ff00 }, { "limegreen", 0x32cd32 },
	{ "linen", 0xfaf0e6 }, { "magenta", 0xff00ff }, { "maroon", 0x800000 }, { "mediumaquamarine", 0x66cdaa },
	{ "mediumblue", 0x0000cd }, { "mediumorchid", 0xba55d3 }, { "mediumpurple", 0x9370db }, { "mediumseagreen", 0x3cb371 },
	{ "mediumslateblue", 0x7b68ee }, { "mediumspringgreen", 0x00fa9a }, { "mediumturquoise", 0x48d1cc }, { "mediumvioletred", 0xc71585 },
	{ "midnightblue", 0x191970 }, { "mintcream", 0xf5fffa }, { "mistyrose", 0xffe4e1 }, { "moccasin", 0xffe4b5 },
	{ "navajowhite", 0xffdead }, { "navy", 0x000080 }, { "oldlace", 0xfdf5e6 }, { "olive", 0x808000 },
	{ "olivedrab", 0x6b8e23 }, { "orange", 0xffa500 }, { "orangered", 0xff4500 }, { "orchid", 0xda70d6 },
	{ "palegoldenrod", 0xeee8aa }, { "palegreen", 0x98fb98 }, { "paleturquoise", 0xafeeee }, { "palevioletred", 0xdb7093 },
	{ "papayawhip", 0xffefd5 }, { "peachpuff", 0xffdab9 }, { "peru", 0xcd853f }, { "pink", 0xffc0cb },
	{ "plum", 0xdda0dd }, { "powderblue", 0xb0e0e6 }, { "purple", 0x800080 }, { "red", 0xff0000 },
	{ "rosybrown", 0xbc8f8f }, { "royalblue", 0x4169e1 }, { "saddlebrown", 0x8b4513 }, { "salmon", 0xfa8072 },
	{ "sandybrown", 0xf4a460 }, { "seagreen", 0x2e8b57 }, { "seashell", 0xfff5ee }, { "sienna", 0xa0522d },
	{ "silver", 0xc0c0c0 }, { "skyblue", 0x87ceeb }, { "slateblue", 0x6a5acd }, { "slategray", 0x708090 },
	{ "slategrey", 0x708090 }, { "snow", 0xfffafa }, { "springgreen", 0x00ff7f }, { "steelblue", 0x4682b4 },
	{ "tan", 0xd2b48c }, { "teal", 0x008080 }, { "thistle", 0xd8bfd8 }, { "tomato", 0xff6347 },
	{ "turquoise", 0x40e0d0 }, { "violet", 0xee82ee }, { "wheat", 0xf5deb3 }, { "white", 0xffffff },
	{ "whitesmoke", 0xf5f5f5 }, { "yellow", 0xffff00 }, { "yellowgreen", 0x9acd32 }
};

bool ParagraphStyle::isSame(const ParagraphStyle &other) const {
	if (tabs.size() != other.tabs.size())
		return false;
	for (uint i = 0; i < tabs.size(); i++)
		if (tabs[i].type != other.tabs[i].type || tabs[i].position != other.tabs[i].position)
			return false;
	return alignment == other.alignment && topSpacing == other.topSpacing && bottomSpacing == other.bottomSpacing && firstIndent == other.firstIndent &&
		leftIndent == other.leftIndent && rightIndent == other.rightIndent && lineHeight == other.lineHeight;
}

static bool hasSameColor(const StyleRun &a, const StyleRun &b) {
	return a.color[0] == b.color[0] && a.color[1] == b.color[1] && a.color[2] == b.color[2];
}

// The style of characters which are added to a document
static void addStyle(Document &document, const StyleRun &style) {
	if (!document.styles.empty() && document.styles.back().isSame(style))
		return;
	document.styles.push_back(style);
	document.styles.back().start = document.text.size();
}

// Text of the same kind
struct Block {
	uint start, end;
	const StyleRun *style;
	const ParagraphStyle *paragraph;
	const Link *link;
};

static Common::Array<Block> getBlocks(const Document &document) {
	Common::Array<Block> blocks;
	uint style = 0, paragraph = 0, link = 0;
	for (uint i = 0; i < document.text.size() || !i; i++) {
		while (style + 1 < document.styles.size() && document.styles[style + 1].start <= i)
			style++;
		if (i && isLineBreak(document.text[i - 1]) && paragraph + 1 < document.paragraphs.size())
			paragraph++;
		while (link < document.links.size() && document.links[link].end <= i)
			link++;

		const Block block = { i, MIN<uint>(i + 1, document.text.size()), &document.styles[style], &document.paragraphs[paragraph],
			link < document.links.size() && document.links[link].start <= i ? &document.links[link] : nullptr };
		if (blocks.empty() || blocks.back().style != block.style || blocks.back().link != block.link || !blocks.back().paragraph->isSame(*block.paragraph))
			blocks.push_back(block);
		else
			blocks.back().end = block.end;
	}

	return blocks;
}

static bool isMac() {
	return g_director->getPlatform() == Common::kPlatformMacintosh;
}

// The one of texts without a format
static const char *getPlainFont() {
	return isMac() ? "Geneva" : "Arial";
}

// Its number for the original, which ignores \deff with it
static int getPlainFontId() {
	return isMac() ? 3 : 0;
}

static const char *getSerifFont() {
	return isMac() ? "Times" : "Times New Roman";
}

static const char *getMonospacedFont() {
	return isMac() ? "Monaco" : "Courier New";
}

static bool isKnownFont(const Common::String &name) {
	return hasSystemFont(name) || name.contains('*') || g_director->_wm->_fontMan->hasEmbeddedFont(name);
}

// What stands for a font of the one system on the other
static Common::String getOtherFont(const Common::String &name, bool isForMac) {
	static const struct {
		const char *pattern, *other;
	} macFonts[] = {
		{ "Arial*", "Helvetica" }, { "Book*", "Bookman" }, { "Century Gothic", "Avant Garde" }, { "Century Sch*", "New Century Schoolbook" },
		{ "Courie*", "Courier" }, { "FixedSys", "Chicago" }, { "Helvetic*", "Helvetica" }, { "Monotype Cors*", "Zapf Chancery" }, { "MS S*", "Geneva" },
		{ "Roman", "New York" }, { "Script", "Zapf Chancery" }, { "Small Fonts", "Monaco" }, { "Terminal", "Monaco" }, { "Times*", "Times" },
		{ "Tms Rmn", "Times" }, { "WingDings", "Zapf Dingbats" }, { nullptr, nullptr }
	}, windowsFonts[] = {
		{ "Avant Garde", "Arial" }, { "Bookman", "Times New Roman" }, { "Chicago", "FixedSys" }, { "Courier", "Courier New" }, { "Geneva", "MS Sans Serif" },
		{ "Helvetica", "Arial" }, { "Monaco", "Courier New" }, { "N Helvetic*", "Arial" }, { "New York", "MS Serif" }, { "Palatino", "Arial" },
		{ "Symbol", "WingDings" }, { "Times", "Times New Roman" }, { "Zapf Chancery", "Script" }, { "Zapf Dingbats", "WingDings" }, { nullptr, nullptr }
	};

	for (auto it = isForMac ? macFonts : windowsFonts; it->pattern; it++)
		if (name.matchString(it->pattern))
			return it->other;

	return Common::String();
}

class HTMLReader {
public:
	HTMLReader(const Common::U32String &html, Document &document) : _html(html), _document(document) {
		_style.font = getSerifFont();
		_document = Document();
		_document.defaultStyle = _style;
		for (auto &it : _document.bgColor)
			it = 204;
		_blockStyle = _style;
	}

	void read();

private:
	typedef Common::HashMap<Common::String, Common::String, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> Attributes;

	struct FormatRun {
		uint start;
		ParagraphStyle format;
	};

	struct SavedStyle {
		StyleRun style;
		int sizeLevel;
	};

	uint32 peek() const { return _position < _html.size() ? (uint32)_html[_position] : 0; }

	// Characters get the style which was current when their block began
	void beginBlock() {
		_blockStyle = _style;
		_isBlockEmpty = true;
	}

	void addChar(uint32 c) {
		if (c == ' ' && _lastChar <= ' ')
			return;
		addStyle(_document, _blockStyle);
		_document.text += (Common::u32char_type_t)c;
		_previousChar = _lastChar;
		_lastChar = c;
		_isBlockEmpty = false;
	}

	void breakLine(bool isAlways, bool isLarge) {
		int count = _lastChar != _lineBreak ? 0 : _previousChar != _lineBreak ? 1 : 2;
		if (isAlways)
			count = 0;
		for (; count < (isLarge ? 2 : 1); count++)
			addChar(_lineBreak);
	}

	// The current format is that of the text from here
	void applyFormat() {
		if (!_document.text.empty() && _document.text.lastChar() != '\r')
			addChar('\r');
		_formats.push_back({ _document.text.size(), _format });
	}

	void pushStyle() { _styleStack.push_back({ _style, _sizeLevel }); }
	void popStyle() {
		if (_styleStack.empty())
			return;
		_style = _styleStack.back().style;
		_sizeLevel = _styleStack.back().sizeLevel;
		_styleStack.pop_back();
	}
	void pushAlignment() { _alignmentStack.push_back(_format.alignment); }
	void popAlignment() {
		if (_alignmentStack.empty())
			return;
		_format.alignment = _alignmentStack.back();
		_alignmentStack.pop_back();
	}
	void pushIndent() { _indentStack.push_back(_format.leftIndent); }
	void popIndent() {
		if (_indentStack.empty())
			return;
		_format.leftIndent = _indentStack.back();
		_indentStack.pop_back();
	}
	void setItemIndent(int level) { _format.leftIndent = (_indentStack.empty() ? 0 : _indentStack.back()) + level * kListIndent; }

	void setSizeLevel(int level) {
		_sizeLevel = CLIP<int>(level, 1, kMaxFontSizeLevel);
		_style.size = fontSizeLevels[_sizeLevel - 1];
	}
	void setSlant(int style, bool isOn) {
		if (isOn)
			_style.slant |= 1 << style;
		else
			_style.slant &= ~(1 << style);
	}
	void setWholeStyle(const char *font, int size, uint32 slant) {
		_style.font = font;
		_style.size = size;
		_style.slant = slant;
	}

	void setAlignment(const Attributes &attributes) {
		if (!attributes.contains("align"))
			return;
		const Common::String &value = attributes.getVal("align");
		_format.alignment = value.equalsIgnoreCase("center") ? kAlignCenter : value.equalsIgnoreCase("right") ? kAlignRight : kAlignLeft;
	}

	static bool parseColor(const Common::String &value, uint32 &color);
	int parseSizeLevel(const Common::String &value) const;

	void readCharacter();
	void readTag();
	void skipTo(const char *endTag);
	void doTag(const Common::String &tag, bool isEnd, const Attributes &attributes);
	bool doStyleTag(const Common::String &tag, bool isEnd, const Attributes &attributes);
	void doTableTag(const Common::String &tag, bool isEnd);
	void endTableRow();
	void endLink();

	const Common::U32String &_html;
	uint _position = 0;
	Document &_document;

	StyleRun _style, _blockStyle;
	ParagraphStyle _format;
	Common::Array<FormatRun> _formats;
	Common::Array<SavedStyle> _styleStack;
	Common::Array<int> _alignmentStack, _indentStack;
	Common::Array<int> _tables;		// The number of cells in the current row of each
	Link _link = { 0, 0, Common::String(), kLinkNormal };
	uint32 _lineBreak = '\r', _lastChar = 0, _previousChar = 0;
	int _sizeLevel = 3, _baseSizeLevel = 3, _listLevel = 0, _definitionLevel = 0, _paragraphLevel = 0, _fontLevel = 0;
	bool _isBlockEmpty = true, _isPreformatted = false, _isInRow = false;
};

bool HTMLReader::parseColor(const Common::String &value, uint32 &color) {
	for (auto &it : colorNames) {
		if (value.equalsIgnoreCase(it.name)) {
			color = it.color;
			return true;
		}
	}

	const char *digits = value.c_str() + (value.hasPrefix("#") ? 1 : 0);
	char *end = nullptr;
	color = strtoul(digits, &end, 16) & 0xffffff;

	return end != digits && !*end;
}

int HTMLReader::parseSizeLevel(const Common::String &value) const {
	const int number = atoi(value.c_str());		// With its sign
	return value.hasPrefix("+") || value.hasPrefix("-") ? _baseSizeLevel + number : number;
}

void HTMLReader::read() {
	while (_position < _html.size()) {
		uint32 c = peek();
		if (c == '<') {
			readTag();
			continue;
		}

		if (c == '&') {
			readCharacter();
			continue;
		}

		_position++;

		if (_isPreformatted) {
			if (c == '\n' && _position > 1 && _html[_position - 2] == '\r')
				continue;

			_lastChar = '!';	// Keeps all spaces
			addChar(c == '\r' || c == '\n' ? _lineBreak : MAX<uint32>(c, ' '));
		} else if (_tables.empty() || _isInRow) {
			addChar(MAX<uint32>(c, ' '));
		}
	}

	endLink();

	if (_document.styles.empty())
		_document.styles.push_back(_style);
	uint format = 0;
	for (uint i = 0; i <= _document.text.size(); i++) {
		if (i && !isLineBreak(_document.text[i - 1]))
			continue;
		while (format < _formats.size() && _formats[format].start <= i)
			format++;
		_document.paragraphs.push_back(format ? _formats[format - 1].format : ParagraphStyle());
	}
}

void HTMLReader::readCharacter() {
	const uint start = _position++;
	Common::String name;
	while (name.size() < 31 && peek() < 128 && (Common::isAlnum(peek()) || (name.empty() && peek() == '#')))
		name += (char)_html[_position++];
	const bool hasEnd = peek() == ';';
	if (hasEnd)
		_position++;

	uint32 c = 0;
	if (name.hasPrefix("#")) {
		c = strtoul(name.c_str() + 1, nullptr, 10);
		if (c >= 128 && c < 160)
			c = Common::U32String(Common::String((char)c), Common::kWindows1252)[0];
		if (c > 0x10ffff)
			c = 0;
		c = MAX<uint32>(c, ' ');
	}

	for (auto &it : characterNames)
		if (name.equals(it.name))
			c = it.character;
	for (int i = 0; i < ARRAYSIZE(latin1Names); i++)
		if (name.equals(latin1Names[i]))
			c = i ? 160 + i : ' ';	// No difference to a space
	if (c) {
		addChar(c);
		return;
	}

	for (uint i = start; i < _position; i++)
		addChar(_html[i]);
}

void HTMLReader::readTag() {
	_position++;

	if (peek() == '!') {
		const bool isComment = _html.substr(_position, 3) == Common::U32String("!--");
		const size_t end = _html.find(isComment ? Common::U32String("-->") : Common::U32String(">"), _position);
		_position = end == Common::U32String::npos ? _html.size() : end + (isComment ? 3 : 1);
		return;
	}

	if (peek() != '/' && !(peek() < 128 && Common::isAlpha(peek()))) {
		addChar('<');
		return;
	}

	const bool isEnd = peek() == '/';
	if (isEnd)
		_position++;

	Common::String tag;
	while (_position < _html.size() && peek() > ' ' && peek() != '>' && peek() != '<')
		tag += (char)_html[_position++];
	if (tag.hasSuffix("/"))
		tag.deleteLastChar();
	tag.toLowercase();

	Attributes attributes;
	while (_position < _html.size() && peek() != '>' && peek() != '<') {
		if (peek() <= ' ' || peek() == '=' || peek() == '/') {
			_position++;
			continue;
		}

		Common::String name;
		Common::U32String value;
		while (_position < _html.size() && peek() > ' ' && peek() != '=' && peek() != '>')
			name += (char)_html[_position++];
		while (_position < _html.size() && peek() <= ' ')
			_position++;

		if (peek() == '=') {
			_position++;
			while (_position < _html.size() && peek() <= ' ')
				_position++;

			const uint32 quote = peek() == '"' || peek() == '\'' ? peek() : 0;
			if (quote)
				_position++;
			while (_position < _html.size() && (quote ? peek() != quote : peek() > ' ' && peek() != '>'))
				value += _html[_position++];
			if (quote && _position < _html.size())
				_position++;
		}

		attributes[name] = value.encode(Common::kUtf8);
	}

	if (peek() == '>')
		_position++;
	doTag(tag, isEnd, attributes);
}

void HTMLReader::skipTo(const char *endTag) {
	const Common::String tag(endTag);
	while (_position < _html.size() && !_html.substr(_position, tag.size()).encode().equalsIgnoreCase(tag))
		_position++;
}

void HTMLReader::endLink() {
	_link.end = _document.text.size();
	if (!_link.data.empty() && _link.start < _link.end)
		_document.links.push_back(_link);
	_link.data.clear();
}

void HTMLReader::endTableRow() {
	_isInRow = false;
	if (!_tables.back())
		return;
	addChar('\r');
	_tables.back() = 0;
	_format.alignment = kAlignLeft;
	_format.firstIndent = _format.leftIndent = _format.rightIndent = 0;
}

// shortcut: the cells are only separated by tabs, without the borders and
// widths of the columns
void HTMLReader::doTableTag(const Common::String &tag, bool isEnd) {
	const bool isHeader = tag == "th";
	if (tag == "table") {
		if (!isEnd) {
			breakLine(false, false);
			_tables.push_back(0);
			_lineBreak = '\n';
			_isInRow = false;
		} else if (!_tables.empty()) {
			endTableRow();
			_tables.pop_back();
			_isInRow = !_tables.empty();

			if (_tables.empty()) {
				_lineBreak = '\r';
				applyFormat();
				breakLine(true, false);
			}
		}
	} else if (_tables.empty()) {
		return;
	} else if (tag == "tr") {
		if (!isEnd)
			endTableRow();
		_isInRow = !isEnd;
	} else if (!isEnd) {
		_isInRow = true;
		if (_tables.back()++)
			addChar('\t');
		setSlant(kStyleBold, isHeader);
		beginBlock();
	}
}

// false if it is none
bool HTMLReader::doStyleTag(const Common::String &tag, bool isEnd, const Attributes &attributes) {
	const bool isInTable = !_tables.empty();
	bool isNewBlock = false;
	if (tag == "b" || tag == "strong") {
		setSlant(kStyleBold, !isEnd);
	} else if (tag == "i" || tag == "em") {
		setSlant(kStyleItalic, !isEnd);
	} else if (tag == "u") {
		setSlant(kStyleUnderline, !isEnd);
	} else if (tag == "s" || tag == "strike") {
		setSlant(kStyleStrikeOut, !isEnd);
	} else if (tag == "sub" || tag == "sup") {
		if (isEnd) {
			popStyle();
		} else {
			pushStyle();
			setSlant(kStyleSubScript, tag == "sub");
			setSlant(kStyleSuperScript, tag == "sup");
		}
	} else if (tag == "big" || tag == "small") {
		if (!isEnd)
			setSizeLevel(_sizeLevel + (tag == "big" ? 1 : -1));
	} else if (tag == "font") {
		if (!isEnd) {
			pushStyle();
			_fontLevel++;

			uint32 color;
			if (parseColor(attributes.getValOrDefault("color"), color))
				for (int i = 0; i < 3; i++)
					_style.color[i] = (color >> (16 - i * 8) & 0xff) * 0x101;

			Common::StringTokenizer faces(attributes.getValOrDefault("face"), ",");
			while (!faces.empty()) {
				Common::String face = faces.nextToken();
				face.trim();
				if (isKnownFont(face)) {
					_style.font = face;
					break;
				}
			}

			if (attributes.contains("size"))
				setSizeLevel(parseSizeLevel(attributes.getVal("size")));
		} else if (_fontLevel) {
			_fontLevel--;
			popStyle();
			isNewBlock = true;
		}
	} else if (tag == "tt" || tag == "code" || tag == "dfn" || tag == "var" || tag == "address" || tag == "cite") {
		if (isEnd) {
			popStyle();
			if (tag == "tt" || tag == "dfn")
				_format.alignment = kAlignLeft;
			if (tag == "dfn" && !isInTable)
				applyFormat();
		} else {
			pushStyle();
			_style.font = tag == "tt" || tag == "code" || tag == "dfn" ? getMonospacedFont() : getSerifFont();
		}
	} else if (tag == "pre" || tag == "listing") {
		if (isEnd && !_isPreformatted)
			return true;

		breakLine(true, false);
		_isPreformatted = !isEnd;

		if (isEnd) {
			popStyle();
		} else {
			pushStyle();
			setWholeStyle(getMonospacedFont(), 10, 0);
		}

		isNewBlock = true;
	} else if (tag.size() == 2 && tag[0] == 'h' && tag[1] >= '1' && tag[1] <= '6') {
		if (isEnd) {
			popAlignment();
			popStyle();
			beginBlock();
			breakLine(false, true);
			if (!isInTable)
				applyFormat();
		} else {
			if (!_document.text.empty())
				breakLine(false, true);
			pushStyle();
			pushAlignment();
			setWholeStyle(getSerifFont(), fontSizeLevels['6' - tag[1]], 1 << kStyleBold);
		}
	} else if (tag == "blockquote") {
		if (isEnd) {
			popStyle();
			_format.alignment = kAlignLeft;
			popIndent();
		} else {
			breakLine(false, false);
			pushStyle();
			if (!isInTable) {
				_format = ParagraphStyle();
				_format.leftIndent = kListIndent;	// It stays after the end
			}
		}

		if (!isInTable)
			applyFormat();
	} else if (tag == "center") {
		if (!isInTable) {
			if (isEnd) {
				popAlignment();
			} else {
				pushAlignment();
				_format.alignment = kAlignCenter;
			}

			applyFormat();
		} else if (isEnd) {
			breakLine(false, false);
		}
	} else if (tag == "dd" || tag == "dt") {
		if (!isEnd) {
			if (isInTable)
				breakLine(false, false);
			setItemIndent(tag == "dt" ? MAX(_definitionLevel - 1, 0) : MAX(_definitionLevel - 1, MIN(_definitionLevel, 1)));
			if (!isInTable)
				applyFormat();
		}
	} else {
		return false;
	}

	if (!isEnd && !isInTable && attributes.contains("align")) {
		setAlignment(attributes);
		applyFormat();
	}

	if (isNewBlock || _isBlockEmpty || !_style.isSame(_blockStyle))
		beginBlock();

	return true;
}

// Other ones are ignored
void HTMLReader::doTag(const Common::String &tag, bool isEnd, const Attributes &attributes) {
	const bool isInTable = !_tables.empty();
	if (doStyleTag(tag, isEnd, attributes))
		return;

	if (tag == "table" || tag == "tr" || tag == "td" || tag == "th") {
		doTableTag(tag, isEnd);
	} else if (tag == "title" || tag == "script") {
		if (!isEnd)
			skipTo(tag == "title" ? "</title" : "</script");
	} else if (tag == "body") {
		// The text gets its color from the next block on
		uint32 color = 0;
		if (!isEnd && parseColor(attributes.getValOrDefault("text"), color))
			for (int i = 0; i < 3; i++)
				_style.color[i] = (color >> (16 - i * 8) & 0xff) * 0x101;
		if (!isEnd && parseColor(attributes.getValOrDefault("bgcolor"), color))
			for (int i = 0; i < 3; i++)
				_document.bgColor[i] = color >> (16 - i * 8) & 0xff;
	} else if (tag == "basefont") {
		if (!isEnd && attributes.contains("size")) {
			setSizeLevel(parseSizeLevel(attributes.getVal("size")));
			_baseSizeLevel = _sizeLevel;
		}
	} else if (tag == "a") {
		endLink();
		if (!isEnd) {
			_link.start = _document.text.size();
			_link.data = attributes.getValOrDefault("href");
		}
	} else if (tag == "br") {
		if (!isEnd) {
			breakLine(true, false);
			beginBlock();
		}
	} else if (tag == "p") {
		if (_paragraphLevel) {
			popAlignment();
			_paragraphLevel--;
		}

		if (isEnd) {
			if (isInTable)
				return;

			// Text gets two line breaks, and the second one the next format
			const bool hasLine = !_document.text.empty() && _document.text.lastChar() != '\r';
			beginBlock();
			breakLine(false, false);

			if (hasLine) {
				applyFormat();
				addChar('\r');
				return;
			}
		} else {
			pushAlignment();
			_paragraphLevel++;
			breakLine(false, true);
			setAlignment(attributes);
			beginBlock();
		}

		if (!isInTable)
			applyFormat();
	} else if (tag == "ul" || tag == "ol" || tag == "dir" || tag == "menu") {
		if (isEnd && !_listLevel)
			return;

		if (isEnd) {
			_listLevel--;
			popIndent();
			if (!isInTable)
				applyFormat();
			breakLine(false, !_listLevel && !isInTable);
		} else {
			if (!_listLevel && !isInTable)
				breakLine(false, true);

			_listLevel++;
			pushIndent();
			_format.leftIndent += MAX(_listLevel - 1, 1) * kListIndent;
			if (!isInTable)
				applyFormat();
		}

		beginBlock();
	} else if (tag == "li") {
		if (isEnd || !_listLevel)
			return;

		beginBlock();
		if (isInTable)
			breakLine(false, false);

		setItemIndent(MAX(_listLevel - 1, 1));
		if (!isInTable)
			applyFormat();
	} else if (tag == "dl") {
		if (isEnd && !_definitionLevel)
			return;

		if (isEnd) {
			_definitionLevel--;
			popIndent();
			if (!isInTable)
				applyFormat();
			breakLine(false, !_definitionLevel && !isInTable);
		} else {
			breakLine(false, false);
			_definitionLevel++;
			pushIndent();
			if (!isInTable)
				applyFormat();
		}

		beginBlock();
	} else if (tag == "hr" && !isEnd) {
		// shortcut: Director draws a line there
		breakLine(false, false);
		beginBlock();
		addChar('-');
		addChar(_lineBreak);
		beginBlock();
	}
}

class RTFReader {
public:
	RTFReader(const Common::String &rtf, Document &document) : _rtf(rtf), _document(document) {
		_document = Document();
		_style.font = getPlainFont();
		_document.defaultStyle = _style;
	}

	void read();

private:
	enum Table {
		kTableNone,
		kTableFonts,
		kTableColors
	};

	struct Font {
		int id;
		Common::String name;
	};

	struct State {
		StyleRun style;
		bool isHidden;
	};

	void addChar(uint32 c);
	void addText(const Common::String &text);
	void readCommand();
	void doCommand(const Common::String &name, bool hasNumber, int number);
	void skipGroup();
	void endTableEntry();

	const Common::String &_rtf;
	uint _position = 0;
	Document &_document;

	StyleRun _style;
	bool _isHidden = false;
	ParagraphStyle _format;
	Common::Array<State> _states;
	Common::Array<Font> _fonts;
	Common::Array<uint32> _colors;
	Table _table = kTableNone;
	uint _tableLevel = 0;
	Font _font = { 0, Common::String() };
	uint32 _color = 0;
	int _defaultFont = getPlainFontId(), _tabType = kTabLeft;
};

void RTFReader::addChar(uint32 c) {
	if (_isHidden)
		return;
	addStyle(_document, _style);
	_document.text += (Common::u32char_type_t)c;
	if (isLineBreak(c))
		_document.paragraphs.push_back(_format);
}

void RTFReader::addText(const Common::String &text) {
	if (_table == kTableFonts) {
		_font.name += text;
	} else if (_table == kTableNone) {
		const Common::U32String characters(text, g_director->getPlatformEncoding());
		for (uint i = 0; i < characters.size(); i++)
			addChar(characters[i]);
	}
}

void RTFReader::endTableEntry() {
	if (_table == kTableColors) {
		_colors.push_back(_color);
		_color = 0;
	} else {
		_font.name.trim();

		if (!isKnownFont(_font.name)) {
			_font.name = getOtherFont(_font.name, isMac());
			if (!isKnownFont(_font.name))
				_font.name = getPlainFont();
		}

		_fonts.push_back(_font);
		_font.name.clear();
	}
}

// Up to the end of the innermost one
void RTFReader::skipGroup() {
	int level = 1;
	while (_position < _rtf.size()) {
		const char c = _rtf[_position];
		if (c == '}' && !--level)
			return;
		if (c == '{')
			level++;
		_position += c == '\\' ? 2 : 1;
	}
}

void RTFReader::read() {
	while (_position < _rtf.size()) {
		const char c = _rtf[_position++];
		if (c == '\\') {
			readCommand();
		} else if (c == '{') {
			_states.push_back({ _style, _isHidden });
		} else if (c == '}') {
			if (_states.empty())
				continue;

			_style = _states.back().style;
			_isHidden = _states.back().isHidden;
			_states.pop_back();
			if (_table == kTableNone || _states.size() >= _tableLevel)
				continue;

			if (_table == kTableFonts && _defaultFont != getPlainFontId()) {
				doCommand("f", true, _defaultFont);
				_document.defaultStyle.font = _style.font;
			}

			_table = kTableNone;
		} else if (c == ';' && _table != kTableNone) {
			endTableEntry();
		} else if ((byte)c >= ' ') {
			// Characters with several bytes belong together
			uint end = _position;
			while (end < _rtf.size() && (byte)_rtf[end] >= 128)
				end++;
			addText(_rtf.substr(_position - 1, end - _position + 1));
			_position = end;
		}
	}

	if (_document.styles.empty())
		_document.styles.push_back(_style);
	_document.paragraphs.push_back(_format);
}

void RTFReader::readCommand() {
	if (_position >= _rtf.size())
		return;

	char c = _rtf[_position];
	if (c == '\'') {
		Common::String text;
		while (_position + 2 < _rtf.size() && _rtf[_position] == '\'') {
			text += (char)strtoul(_rtf.substr(_position + 1, 2).c_str(), nullptr, 16);
			_position += 3;
			if (_position + 1 < _rtf.size() && _rtf[_position] == '\\' && _rtf[_position + 1] == '\'')
				_position++;
			else
				break;
		}

		if (text.empty())
			_position++;
		else
			addText(text);

		return;
	}

	if (c == '*') {
		skipGroup();
		return;
	}

	if (!Common::isAlpha((byte)c)) {
		_position++;
		if (c == '\\' || c == '{' || c == '}' || c == ':')
			addText(Common::String(c));
		return;
	}

	// The character after a command belongs to it, and so does what follows a
	// number without one
	Common::String command;
	while (_position < _rtf.size()) {
		c = _rtf[_position];
		if (c == '\\' || c == '{' || c == '}' || c == ';')
			break;

		_position++;
		if ((byte)c < '0' && c != '-')
			break;

		command += c;
	}

	uint end = 0;
	while (end < command.size() && Common::isAlpha((byte)command[end]))
		end++;
	char *rest = nullptr;
	const int number = strtol(command.c_str() + end, &rest, 10);
	if (!*rest)
		doCommand(command.substr(0, end), end < command.size(), CLIP(number, -0x8000, 0x7fff));
}

void RTFReader::doCommand(const Common::String &name, bool hasNumber, int number) {
	static const struct {
		const char *name;
		uint32 character;
	} characters[] = {
		{ "par", '\r' },
		{ "line", '\n' },
		{ "tab", '\t' },
		{ "cell", '\t' },
		{ "row", '\r' },
		{ "bullet", 0x2022 },
		{ "endash", 0x2013 },
		{ "emdash", 0x2014 },
		{ "lquote", 0x2018 },
		{ "rquote", 0x2019 },
		{ "ldblquote", 0x201c },
		{ "rdblquote", 0x201d }
	};
	static const struct {
		const char *name;
		int style;
		bool canEnd;
	} styles[] = {
		{ "b", kStyleBold, true },
		{ "i", kStyleItalic, true },
		{ "ul", kStyleUnderline, true },
		{ "outl", kStyleOutline, true },
		{ "shad", kStyleShadow, false },
		{ "strike", kStyleStrikeOut, false },
		{ "sub", kStyleSubScript, false },
		{ "super", kStyleSuperScript, false },
		{ "dn", kStyleSubScript, false },
		{ "up", kStyleSuperScript, false }
	};
	static const struct {
		const char *name;
		int alignment;
	} alignments[] = {
		{ "ql", kAlignLeft },
		{ "qc", kAlignCenter },
		{ "qr", kAlignRight },
		{ "qj", kAlignFull }
	};
	static const struct {
		const char *name;
		int ParagraphStyle::*field;
		bool isPositive;
	} numbers[] = {
		{ "li", &ParagraphStyle::leftIndent, false },
		{ "ri", &ParagraphStyle::rightIndent, false },
		{ "fi", &ParagraphStyle::firstIndent, false },
		{ "sb", &ParagraphStyle::topSpacing, true },
		{ "sa", &ParagraphStyle::bottomSpacing, true },
		{ "sl", &ParagraphStyle::lineHeight, true }
	};

	if (name == "fonttbl" || name == "colortbl") {
		_table = name == "fonttbl" ? kTableFonts : kTableColors;
		_tableLevel = _states.size();
		return;
	}

	if (_table != kTableNone) {
		if (name == "f")
			_font.id = number;

		const int shift = name == "red" ? 16 : name == "green" ? 8 : name == "blue" ? 0 : -1;
		if (shift >= 0)
			_color = (_color & ~(0xff << shift)) | (number & 0xff) << shift;
		if (!(_table == kTableFonts && _states.size() < _tableLevel))
			return;
	}

	// shortcut: styles with a name are not used, most writers repeat what they
	// are made of
	for (const char *group : { "stylesheet", "info", "pict", "object", "header", "headerl", "headerr", "headerf", "footer", "footerl", "footerr", "footerf", "footnote", "ftncn", "ftnsep", "ftnsepc", "comment", "rxe", "xe", "tc" }) {
		if (name == group) {
			skipGroup();
			return;
		}
	}

	const int pixels = number / kTwipsPerPixel;
	for (auto &it : characters)
		if (name == it.name)
			addChar(it.character);

	for (auto &it : styles) {
		if (name != it.name)
			continue;

		if ((it.canEnd && hasNumber && !number) || ((name == "up" || name == "dn") && number < 2))
			_style.slant &= ~(1 << it.style);
		else
			_style.slant |= 1 << it.style;
		if (name == "sub" || name == "super")
			_style.size = _style.size * 3 / 4;
	}

	for (auto &it : alignments)
		if (name == it.name)
			_format.alignment = it.alignment;
	for (auto &it : numbers)
		if (name == it.name)
			_format.*it.field = it.isPositive ? ABS(pixels) : pixels;

	if (name == "deff") {
		_defaultFont = number;
	} else if (name == "f") {
		for (auto &it : _fonts)
			if (it.id == number)
				_style.font = it.name;
	} else if (name == "fs") {
		_style.size = CLIP(number / 2, 1, 1000);
	} else if (name == "cf") {
		if (number >= 0 && number < (int)_colors.size())
			for (int i = 0; i < 3; i++)
				_style.color[i] = (_colors[number] >> (16 - i * 8) & 0xff) * 0x101;
	} else if (name == "expnd") {
		_style.charSpacing = number / 4;
	} else if (name == "v") {
		_isHidden = true;
	} else if (name == "plain") {
		const Common::String font = _style.font;
		_style = StyleRun();
		_style.font = font;
		_isHidden = false;
	} else if (name == "pard") {
		_format = ParagraphStyle();
		_tabType = kTabLeft;
	} else if (name == "tqc") {
		_tabType = kTabCenter;
	} else if (name == "tqr") {
		_tabType = kTabRight;
	} else if (name == "tqdec") {
		_tabType = kTabDecimal;
	} else if (name == "tx") {
		Tab tab;
		tab.type = _tabType;
		tab.position = pixels;
		_format.tabs.push_back(tab);
		_tabType = kTabLeft;
	}
}

class HTMLWriter {
public:
	explicit HTMLWriter(const Document &document) : _document(document), _style(document.defaultStyle) {}

	Common::String write();

private:
	void endStyles(const StyleRun &style);
	void beginStyles(const StyleRun &style);
	void endFont();
	void changeFormat(const ParagraphStyle &format);
	void beginLine();
	int countLineBreaks(const Block &block, uint position, const ParagraphStyle &nextFormat) const;
	void writeChar(uint32 c);

	// As definition lists have two levels for each indent
	static int getListIndent(const ParagraphStyle &format) {
		const int indent = format.leftIndent / kListIndent;
		return indent ? indent + 1 : 0;
	}

	const Document &_document;
	Common::String _html;
	StyleRun _style;
	ParagraphStyle _format, _previousFormat;
	int _listLevel = 0, _listIndent = 0;
	bool _hasFont = false, _hasText = false;
};

// In the order in which they are written
static const struct {
	int style;
	const char *tag;
} styleTags[] = {
	{ kStyleBold, "b" },
	{ kStyleItalic, "i" },
	{ kStyleUnderline, "u" },
	{ kStyleSubScript, "sub" },
	{ kStyleSuperScript, "sup" },
	{ kStyleStrikeOut, "s" }
};

void HTMLWriter::endFont() {
	if (_hasFont)
		_html += "</font>";
	_hasFont = false;
}

void HTMLWriter::endStyles(const StyleRun &style) {
	if (_style.font != style.font || _style.size != style.size || !hasSameColor(_style, style))
		endFont();
	for (auto &it : styleTags)
		if ((_style.slant & ~style.slant) & (1 << it.style))
			_html += Common::String::format("</%s>", it.tag);
}

void HTMLWriter::beginStyles(const StyleRun &style) {
	Common::String font;
	if (style.font != _style.font && style.font != _document.defaultStyle.font) {
		Common::String name = style.font;
		const Common::String other = getOtherFont(name, !isMac());
		if (!other.empty())
			name += ", " + other;
		font += Common::String::format(" face=\"%s\"", name.c_str());
	}

	if (style.size != _style.size) {
		int level = 0;
		for (int i = 1; i < kMaxFontSizeLevel; i++)
			if (ABS(fontSizeLevels[i] - style.size) < ABS(fontSizeLevels[level] - style.size))
				level = i;

		font += Common::String::format(" size=%d", level + 1);
	}

	if (!hasSameColor(style, _style))
		font += Common::String::format(" color=\"#%02X%02X%02X\"", style.color[0] >> 8, style.color[1] >> 8, style.color[2] >> 8);
	if (!font.empty()) {
		_html += "<font" + font + ">";
		_hasFont = true;
	}

	for (auto &it : styleTags)
		if ((style.slant & ~_style.slant) & (1 << it.style))
			_html += Common::String::format("<%s>", it.tag);

	_style = style;
}

void HTMLWriter::changeFormat(const ParagraphStyle &format) {
	const int oldIndent = getListIndent(_format), indent = getListIndent(format);
	if (oldIndent != indent) {
		_listIndent = indent;
		_listLevel = (indent + 1) / 2;
		for (int i = (oldIndent + 1) / 2; i > _listLevel; i--)
			_html += "\r</dl>";
		for (int i = (oldIndent + 1) / 2; i < _listLevel; i++)
			_html += "\r<dl>";
	}

	if (_format.alignment != format.alignment) {
		if (_hasText && (_format.alignment == kAlignCenter || _format.alignment == kAlignRight))
			_html += "</p>\r";
		if (format.alignment == kAlignCenter || format.alignment == kAlignRight)
			_html += Common::String::format("<p align=\"%s\">\r", format.alignment == kAlignCenter ? "center" : "right");
	}

	_format = format;
}

void HTMLWriter::beginLine() {
	if (_listLevel)
		_html += _listIndent < 2 ? "\r<dt>" : "\r<dd>";
}

// Some are already in the tags between paragraphs
int HTMLWriter::countLineBreaks(const Block &block, uint position, const ParagraphStyle &nextFormat) const {
	int count = position + 1 < block.end && _document.text[position + 1] == '\r' ? 2 : 1;
	if (block.paragraph->bottomSpacing >= 6)
		count += MAX(block.paragraph->bottomSpacing / 16, 1);

	if (count == (int)(block.end - position)) {
		if (block.paragraph->alignment != nextFormat.alignment && (nextFormat.alignment == kAlignCenter || nextFormat.alignment == kAlignRight))
			count -= 2;
		if (getListIndent(_format) != getListIndent(nextFormat))
			count--;
	}

	if (_listLevel || getListIndent(_previousFormat) != getListIndent(*block.paragraph))
		count--;

	return MAX(count, 0);
}

void HTMLWriter::writeChar(uint32 c) {
	_hasText = true;
	if (c >= 160 && c < 256) {
		_html += Common::String::format("&%s;", latin1Names[c - 160]);
		return;
	}

	for (auto &it : characterNames) {
		if (c == it.character) {
			_html += Common::String::format("&%s;", it.name);
			return;
		}
	}

	if (c >= 128 || c == '#' || c == '/' || c == ':')
		_html += Common::String::format("&#%u;", c);
	else
		_html += (char)MAX<uint32>(c, ' ');
}

Common::String HTMLWriter::write() {
	_html = Common::String::format("<html>\r<head>\r<title>Untitled</title>\r</head>\r<body bgcolor=\"#%02X%02X%02X\">\r", _document.bgColor[0], _document.bgColor[1], _document.bgColor[2]);
	const Common::Array<Block> blocks = getBlocks(_document);
	const Common::U32String &text = _document.text;
	bool isNewLine = true;

	for (uint i = 0; i < blocks.size(); i++) {
		const Block &block = blocks[i];
		const ParagraphStyle &nextFormat = *blocks[MIN(i + 1, blocks.size() - 1)].paragraph;
		const bool isEmptyLine = block.start < block.end && isLineBreak(text[block.start]);
		bool hasStyles = !isEmptyLine;

		// Only changed for text, a line break belongs to the tags before it
		if (hasStyles) {
			endStyles(*block.style);
			beginStyles(*block.style);
		}

		if (isNewLine) {
			changeFormat(*block.paragraph);
			if (!isEmptyLine && block.start < block.end)
				beginLine();
			isNewLine = false;
		}

		if (block.link)
			_html += Common::String::format("<a href=\"%s\">", block.link->data.c_str());

		for (uint j = block.start; j < block.end; j++) {
			if (isLineBreak(text[j])) {
				isNewLine = true;
				const int count = countLineBreaks(block, j, nextFormat);
				if (count)
					_html += count > 1 || _listLevel ? "<p>\r" : "<br>\r";

				j = MIN<uint>(j + MAX(count, 1), block.end) - 1;
				_previousFormat = _format;
				continue;
			}

			if (!hasStyles) {
				endStyles(*block.style);
				beginStyles(*block.style);
			}

			hasStyles = true;
			if (isNewLine)
				beginLine();
			isNewLine = false;
			writeChar(text[j]);
		}

		if (block.link)
			_html += "</a>";
	}

	endFont();
	for (; _listLevel; _listLevel--)
		_html += "\r</dl>";

	return _html + "</body>\r</html>\r";
}

class RTFWriter {
public:
	explicit RTFWriter(const Document &document) : _document(document) {}

	Common::String write();

private:
	// Lines are only broken before a command or a group
	void breakLine(bool isAlways = false) {
		if (!isAlways && _rtf.size() - _lineStart <= 128)
			return;
		_rtf += '\r';
		_lineStart = _rtf.size();
		_isAfterCommand = false;
	}
	void beginGroup() {
		breakLine();
		_rtf += '{';
		_isAfterCommand = false;
	}
	void endGroup() {
		_rtf += '}';
		_isAfterCommand = false;
		breakLine();
	}
	void writeCommand(const Common::String &command) {
		breakLine();
		_rtf += "\\" + command;
		_isAfterCommand = true;
	}
	void writeNumber(const char *command, int number) { writeCommand(Common::String::format("%s%d", command, number)); }
	// Not a command, but may follow one
	void writeText(const Common::String &text) {
		if (_isAfterCommand)
			_rtf += ' ';
		_isAfterCommand = false;
		_rtf += text;
	}

	void writeStyle(const StyleRun &style);
	void writeFormat(const ParagraphStyle &format);
	void writeChar(uint32 c);
	void writeFontTable();
	void writeColorTable();

	const Document &_document;
	Common::String _rtf;
	uint _lineStart = 0;
	bool _isAfterCommand = false, _isAfterBreak = false;
	Common::Array<Common::String> _fonts;
	Common::Array<StyleRun> _colors;
};

void RTFWriter::writeFontTable() {
	static const struct {
		const char *name, *family;
	} families[] = {
		{ "arial", "fswiss" },
		{ "book", "froman" },
		{ "century gothic", "fswiss" },
		{ "century sch", "froman" },
		{ "courie", "fmodern" },
		{ "helvetic", "fswiss" },
		{ "ms s", "fswiss" },
		{ "times", "froman" },
		{ "wingdings", "ftech" }
	};

	_fonts.push_back(_document.defaultStyle.font);
	for (auto &style : _document.styles)
		if (Common::find(_fonts.begin(), _fonts.end(), style.font) == _fonts.end())
			_fonts.push_back(style.font);

	beginGroup();
	writeCommand("fonttbl");

	for (uint i = 0; i < _fonts.size(); i++) {
		const char *family = "fnil";
		for (auto &it : families)
			if (_fonts[i].hasPrefixIgnoreCase(it.name))
				family = it.family;

		beginGroup();
		writeNumber("f", i);
		writeCommand(family);
		writeText(_fonts[i] + ";");
		endGroup();
	}

	endGroup();
}

void RTFWriter::writeColorTable() {
	_colors.push_back(_document.defaultStyle);
	_colors.push_back(_document.styles);

	for (uint32 link : { 0x0000e0, 0xe00000, 0xe000e0 }) {
		StyleRun style;
		for (int i = 0; i < 3; i++)
			style.color[i] = (link >> (16 - i * 8) & 0xff) * 0x101;
		_colors.push_back(style);
	}

	for (uint i = 0; i < _colors.size(); i++)
		for (uint j = _colors.size() - 1; j > i; j--)
			if (hasSameColor(_colors[i], _colors[j]))
				_colors.remove_at(j);

	beginGroup();
	writeCommand("colortbl");

	for (auto &color : _colors) {
		writeNumber("red", color.color[0] >> 8);
		writeNumber("green", color.color[1] >> 8);
		writeNumber("blue", color.color[2] >> 8);
		_rtf += ';';
	}

	endGroup();
}

// Only what is different from the default one
void RTFWriter::writeStyle(const StyleRun &style) {
	static const struct {
		int style;
		const char *command;
	} commands[] = {
		{ kStyleBold, "b" },
		{ kStyleSubScript, "dn6" },
		{ kStyleItalic, "i" },
		{ kStyleOutline, "outl" },
		{ kStyleStrikeOut, "strike" },
		{ kStyleShadow, "shad" },
		{ kStyleUnderline, "ul" },
		{ kStyleSuperScript, "up6" }
	};

	const StyleRun &normal = _document.defaultStyle;
	const bool isColored = !hasSameColor(style, normal), isPlain = !style.slant && !isColored && style.size == normal.size;
	if (isPlain)
		writeCommand("plain");
	for (auto &it : commands)
		if ((style.slant & ~normal.slant) & (1 << it.style))
			writeCommand(it.command);
	if (style.font != normal.font)
		writeNumber("f", Common::find(_fonts.begin(), _fonts.end(), style.font) - _fonts.begin());
	if (isPlain || style.size != normal.size)
		writeNumber("fs", style.size * 2);
	for (uint i = 0; isColored && i < _colors.size(); i++)
		if (hasSameColor(style, _colors[i]))
			writeNumber("cf", i);
	if (style.charSpacing)
		writeNumber("expnd", style.charSpacing * 4);
}

void RTFWriter::writeFormat(const ParagraphStyle &format) {
	static const char *const alignments[] = { "ql", "qc", "qr", "qj" };
	const struct {
		const char *command;
		int number;
	} numbers[] = {
		{ "li", format.leftIndent },
		{ "ri", format.rightIndent },
		{ "fi", format.firstIndent },
		{ "sb", format.topSpacing },
		{ "sa", format.bottomSpacing },
		{ "sl", format.lineHeight }
	};

	if (format.alignment)
		writeCommand(alignments[format.alignment]);
	for (auto &it : numbers)
		if (it.number)
			writeNumber(it.command, it.number * kTwipsPerPixel);

	for (auto &tab : format.tabs) {
		if (tab.type != kTabLeft)
			writeCommand(tab.type == kTabCenter ? "tqc" : tab.type == kTabRight ? "tqr" : "tqdec");
		writeNumber("tx", tab.position * kTwipsPerPixel);
	}
}

void RTFWriter::writeChar(uint32 c) {
	_isAfterBreak = false;

	if (c == '\r') {
		writeCommand("par");
		breakLine(true);
		_isAfterBreak = true;
	} else if (c == '\n' || c == '\t') {
		writeCommand(c == '\n' ? "line " : "tab ");
		_isAfterCommand = false;
	} else if (c == '\\' || c == '{' || c == '}' || c == ':') {
		_rtf += '\\';
		_rtf += (char)c;
		_isAfterCommand = false;
	} else if (c < 128) {
		writeText(Common::String((char)MAX<uint32>(c, ' ')));
	} else {
		writeText("");
		const Common::String bytes = Common::U32String((Common::u32char_type_t)c).encode(g_director->getPlatformEncoding());
		for (uint i = 0; i < bytes.size(); i++)
			_rtf += Common::String::format("\\'%02x", (byte)bytes[i]);
	}
}

Common::String RTFWriter::write() {
	const StyleRun &normal = _document.defaultStyle;
	beginGroup();
	writeCommand("rtf1");
	writeCommand("ansi");
	writeCommand("deff0 ");

	writeFontTable();
	writeColorTable();
	_rtf += Common::String::format("{\\stylesheet{\\s0\\fs%d Normal Text;}}", normal.size * 2);
	writeCommand("pard ");
	writeCommand("f0");
	writeNumber("fs", normal.size * 2);

	bool isInGroup = false;
	const ParagraphStyle normalFormat;
	const ParagraphStyle *format = &normalFormat;
	for (auto &block : getBlocks(_document)) {
		const bool isNewFormat = !block.paragraph->isSame(*format) || isInGroup;
		if (isInGroup)
			endGroup();

		isInGroup = !block.style->isSame(normal) || !block.paragraph->isSame(normalFormat);
		if (isInGroup)
			beginGroup();
		if (isNewFormat)
			writeCommand("pard ");
		if (isInGroup || isNewFormat)
			writeStyle(*block.style);
		if (isNewFormat)
			writeFormat(*block.paragraph);

		format = block.paragraph;
		for (uint i = block.start; i < block.end; i++)
			writeChar(_document.text[i]);
	}

	if (!_isAfterBreak)
		writeCommand("par");
	if (isInGroup)
		endGroup();
	endGroup();

	return _rtf;
}

static void readPlainText(const Common::U32String &text, Document &document) {
	document = Document();
	document.defaultStyle.font = getPlainFont();
	document.text = text;
	document.styles.push_back(document.defaultStyle);
	document.paragraphs.resize(1);
	for (uint i = 0; i < text.size(); i++)
		if (isLineBreak(text[i]))
			document.paragraphs.push_back(ParagraphStyle());
}

void readHTML(const Common::U32String &html, Document &document) {
	if (html.substr(0, 5).encode().equalsIgnoreCase("<html"))
		HTMLReader(html, document).read();
	else
		readPlainText(html, document);
}

void readRTF(const Common::U32String &rtf, Document &document) {
	const Common::String text = rtf.encode(g_director->getPlatformEncoding());
	if (text.hasPrefix("{\\rtf"))
		RTFReader(text, document).read();
	else
		readPlainText(rtf, document);
}

// The first tag has to be <html> or a comment, tags in front of it are skipped
static bool isHTMLFile(const Common::String &text) {
	uint pos = 0;
	while (true) {
		while (pos < text.size() && (byte)text[pos] <= ' ')
			pos++;
		if (pos >= text.size() || text[pos] != '<')
			return false;
		if (text.substr(pos, 4) == "<!--" || text.substr(pos, 5).equalsIgnoreCase("<html"))
			return true;
		while (pos < text.size() && text[pos] != '>')
			pos++;
		pos++;
	}
}

// Since D11 a file is UTF-8 if all of its characters are. One which is not complete at the end is always left out
static Common::U32String decodeFile(Common::String text) {
	if (g_director->getVersion() < 1100 || text.empty())
		return Common::U32String(text, g_director->getPlatformEncoding());

	uint pos = text.size() - 1;
	while (pos && ((byte)text[pos] & 0xC0) == 0x80)
		pos--;
	if (getUTF8Length(text[pos]) != text.size() - pos)
		text = text.substr(0, pos);

	const byte *data = (const byte *)text.c_str();
	for (pos = 0; pos < text.size(); pos += getUTF8Length(data[pos]))
		if (!isUTF8Char(data + pos, text.size() - pos))
			return Common::U32String(text, g_director->getPlatformEncoding());
	return Common::U32String(text.hasPrefix("\xEF\xBB\xBF") ? text.substr(3) : text, Common::kUtf8);
}

// The contents decide on the format, not the name of the file
void readFile(const Common::Array<byte> &data, Document &document) {
	const Common::String text = data.empty() ? Common::String() : Common::String((const char *)data.data(), data.size());
	if (text.hasPrefix("{\\rtf")) {
		RTFReader(text, document).read();
	} else if (g_director->getVersion() >= 700 && isHTMLFile(text.substr(0, 1024))) {
		HTMLReader(decodeFile(text), document).read();
	} else {
		Common::String lines;
		for (uint i = 0; i < text.size(); i++)
			if (text[i] != '\n')
				lines += text[i];
			else if (!i || text[i - 1] != '\r')
				lines += '\r';

		readPlainText(decodeFile(lines), document);
	}
}

Common::String writeHTML(const Document &document) {
	return HTMLWriter(document).write();
}

Common::String writeRTF(const Document &document) {
	return RTFWriter(document).write();
}

} // End of namespace TextXtra

} // End of namespace Director

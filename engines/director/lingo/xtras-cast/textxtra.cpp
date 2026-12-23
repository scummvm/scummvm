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

#include "common/endian.h"

#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras-cast/textxtra.h"
#include "director/window.h"

namespace Director {

namespace TextXtra {

// An XMED resource is a Paige document. Each of its records has a key (4 hex
// digits), the size of its data and a count (8 hex digits each). The data are
// packed numbers and strings.
enum {
	kXMEDText = 2,
	kXMEDStyleRuns = 4,
	kXMEDParagraphRuns = 5,
	kXMEDStyles = 6,
	kXMEDParagraphs = 7,
	kXMEDFonts = 8
};

class XMEDReader {
public:
	XMEDReader(const byte *data, uint size) : _data(data), _end(data + size) {}

	int32 readHex(int maxDigits = 8) {
		const bool isNegative = _data < _end && *_data == '-';
		if (isNegative)
			_data++;
		uint32 value = 0;
		for (; maxDigits > 0 && _data < _end && Common::isXDigit(*_data); maxDigits--, _data++)
			value = value << 4 | (*_data <= '9' ? *_data - '0' : (*_data & 0xf) + 9);
		return isNegative ? -(int32)value : (int32)value;
	}

	// The low bits of the first byte are the size of the number, which does not
	// matter here. The high ones repeat the last number, once or more often.
	int32 readNumber() {
		if (_repeat) {
			_repeat--;
			return _last;
		}
		if (_data >= _end || ((*_data & 0xf) != 1 && (*_data & 0xf) != 2))
			return 0;
		const byte code = *_data++;
		if (!(code & 0x80))
			_last = readHex();
		else if ((code & 0x40) && _data < _end)
			_repeat = MAX<int>(*_data++, 1) - 1;
		return _last;
	}

	void skipNumbers(int count) {
		while (count--)
			readNumber();
	}

	Common::String readString() {
		if (_data >= _end || *_data != 0)
			return Common::String();
		_data++;
		const uint32 size = readHex();
		if (_data >= _end || *_data != ',' || size > (uint32)(_end - _data - 1))
			return Common::String();
		_data += size + 1;
		return Common::String((const char *)_data - size, size);
	}

	const byte *_data, *_end;

private:
	int32 _last = 0;
	int _repeat = 0;
};

static StyleRun readStyle(XMEDReader &reader, const Common::Array<Common::String> &fonts) {
	StyleRun style;
	const uint font = reader.readNumber();
	if (font < fonts.size())
		style.font = fonts[font];
	reader.skipNumbers(8);		// metrics
	for (auto &it : style.color)
		it = reader.readNumber();
	reader.skipNumbers(1 + 4 + 1);	// background color, width
	style.size = reader.readNumber() >> 16;
	reader.skipNumbers(12 + 8);

	// Bold, italic, underline, outline, shadow, condense and extend, like the
	// bits of MacFont
	for (int i = 0; i < 32; i++)
		if (reader.readNumber() && i < 7)
			style.slant |= 1 << i;
	reader.skipNumbers(6);
	return style;
}

bool decodeXMED(const Common::Array<byte> &data, Document &document) {
	if (data.size() < 4 || memcmp(data.data(), "FFFF", 4) != 0)
		return false;

	// The runs are before the records they refer to
	XMEDReader records[kXMEDFonts + 1] = { {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0} };
	uint counts[kXMEDFonts + 1] = {};
	XMEDReader reader(data.data(), data.size());
	while (reader._end - reader._data >= 20) {
		const uint key = reader.readHex(4), size = reader.readHex(), count = reader.readHex();
		if (size > (uint)(reader._end - reader._data))
			return false;
		if (key <= kXMEDFonts && !records[key]._data) {
			records[key] = XMEDReader(reader._data, size);
			counts[key] = MIN(count, size);
		} else if (key == kXMEDText) {
			warning("STUB: TextXtra::decodeXMED(): Text in more than one block");
		}
		reader._data += size;
	}
	document.text = records[kXMEDText].readString();

	Common::Array<Common::String> fonts;
	for (uint i = 0; i < counts[kXMEDFonts]; i++) {
		// 64 bytes with the length and the name, and another name
		const Common::String name = records[kXMEDFonts].readString();
		records[kXMEDFonts].readString();
		records[kXMEDFonts].skipNumbers(7 + 8 + 2);
		fonts.push_back(name.empty() ? name : Common::String(name.c_str() + 1, MIN<uint>((byte)name[0], strlen(name.c_str() + 1))));
	}

	Common::Array<StyleRun> styles;
	records[kXMEDStyles].readNumber();
	for (uint i = 0; i < counts[kXMEDStyles]; i++)
		styles.push_back(readStyle(records[kXMEDStyles], fonts));

	document.styles.clear();
	for (uint i = 0; i < counts[kXMEDStyleRuns]; i++) {
		const uint start = records[kXMEDStyleRuns].readNumber(), index = records[kXMEDStyleRuns].readNumber();
		// The last one is only the end of the text
		if (index >= styles.size() || (i && start >= document.text.size()))
			continue;
		styles[index].start = start;
		document.styles.push_back(styles[index]);
	}
	if (document.styles.empty())
		document.styles.push_back(StyleRun());

	// shortcut: one alignment for all the text, that of its first paragraph
	records[kXMEDParagraphRuns].readNumber();
	const uint paragraph = records[kXMEDParagraphRuns].readNumber();
	for (uint i = 0; i < counts[kXMEDParagraphs]; i++) {
		XMEDReader &r = records[kXMEDParagraphs];
		const int justification = r.readNumber();
		r.skipNumbers(7);
		const int lineHeight = r.readNumber();
		r.skipNumbers(12 + 8);
		// shortcut: tabs are not used
		for (int tabs = r.readNumber(); tabs > 0 && r._data < r._end; tabs--)
			r.skipNumbers(4);
		r.skipNumbers(1 + 6 + 9 + 1 + 7);
		if (i == paragraph) {
			document.alignment = justification == 1 ? Graphics::kTextAlignCenter : justification == 2 ? Graphics::kTextAlignRight : Graphics::kTextAlignLeft;
			document.lineHeight = CLIP(lineHeight, 0, 1000);
		}
	}
	return true;
}

// 76-byte "text" payload observed in Physikus (D7): BE32 height at
// offset 36, width at offset 40, mirroring the authored xtraRect.
bool parseXtraData(const Common::Array<byte> &data, Common::Rect &rect) {
	if (data.size() < 44)
		return false;

	int32 h = READ_BE_INT32(&data[36]);
	int32 w = READ_BE_INT32(&data[40]);
	if (w <= 0 || h <= 0 || w > 0x4000 || h > 0x4000)
		return false;

	rect = Common::Rect((int16)w, (int16)h);
	return true;
}

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new TextXtraCastMember(cast, castId, *xtra);
}

} // End of namespace TextXtra

TextXtraCastMember::TextXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId) {
	// Not kCastText: the engine casts kCastText members to TextCastMember
	_type = kCastXtra;

	if (source.getXtraData().empty()) {
		_initialRect = Common::Rect(500, 15);
		_styles.resize(1);
		_styles[0].font = "Arial";
		_loaded = true;
		return;
	}

	Common::Rect rect;
	if (TextXtra::parseXtraData(source.getXtraData(), rect))
		_initialRect = rect;
}

TextXtraCastMember::TextXtraCastMember(Cast *cast, uint16 castId, TextXtraCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	_text = source._text;
	_styles = source._styles;
	_alignment = source._alignment;
	_lineHeight = source._lineHeight;
	_loaded = source._loaded;
	if (cast == source._cast)
		_children = source._children;
}

void TextXtraCastMember::load() {
	if (_loaded)
		return;

	for (auto &it : _children) {
		if (it.tag != MKTAG('X', 'M', 'E', 'D'))
			continue;

		if (!_cast->getArchive()->hasResource(it.tag, it.index)) {
			warning("TextXtraCastMember::load(): XMED %d not found", it.index);
			break;
		}
		Common::SeekableReadStreamEndian *r = _cast->getArchive()->getResource(it.tag, it.index);
		Common::Array<byte> data(r->size());
		r->read(data.data(), r->size());
		delete r;

		TextXtra::Document document;
		if (TextXtra::decodeXMED(data, document)) {
			_text = Common::U32String(document.text, g_director->getPlatformEncoding());
			_styles = document.styles;
			_alignment = document.alignment;
			_lineHeight = document.lineHeight;
			debugC(3, kDebugText, "TextXtraCastMember::load(): XMED %d: '%s', %s %d", it.index, document.text.c_str(), _styles[0].font.c_str(), _styles[0].size);
		} else {
			warning("TextXtraCastMember::load(): XMED %d not decoded", it.index);
		}
		break;
	}

	_loaded = true;
}

// The Liberation fonts are as wide as the usual ones of Windows
static int getFontId(const Common::String &name) {
	static const struct {
		const char *name;
		const char *file;
	} families[] = {
		{ "Arial", "Sans" },
		{ "Helvetica", "Sans" },
		{ "Tahoma", "Sans" },
		{ "Verdana", "Sans" },
		{ "Times New Roman", "Serif" },
		{ "Times", "Serif" },
		{ "Courier New", "Mono" },
		{ "Courier", "Mono" }
	};
	for (const auto &it : families) {
		if (!name.equalsIgnoreCase(it.name))
			continue;
		const Common::String prefix = Common::String("Liberation") + it.file;
		const Common::String regular = prefix + "-Regular.ttf", bold = prefix + "-Bold.ttf", italic = prefix + "-Italic.ttf", boldItalic = prefix + "-BoldItalic.ttf";
		const Graphics::TTFMap files[] = {
			{ regular.c_str(), Graphics::kMacFontRegular },
			{ bold.c_str(), Graphics::kMacFontBold },
			{ italic.c_str(), Graphics::kMacFontItalic },
			{ boldItalic.c_str(), Graphics::kMacFontBold | Graphics::kMacFontItalic },
			{ nullptr, Graphics::kMacFontRegular }
		};
		return g_director->_wm->_fontMan->registerTTFFont(files);
	}
	return g_director->_wm->_fontMan->registerFontName(name);
}

// The text with the codes MacText uses for its styles
Common::U32String TextXtraCastMember::getFormattedText(bool isBlack) const {
	Common::U32String result;
	uint run = 0;
	for (uint i = 0; i < _text.size(); i++) {
		while (run < _styles.size() && _styles[run].start <= i) {
			const TextXtra::StyleRun &style = _styles[run++];
			const int font = getFontId(style.font);
			result += Common::String::format("\001\016%04x%02x%04x%04x%04x%04x", (uint16)font, style.slant, (uint16)style.size,
				isBlack ? 0 : style.color[0], isBlack ? 0 : style.color[1], isBlack ? 0 : style.color[2]);
		}
		if (_text[i] == '\001')
			result += '\001';
		result += _text[i];
	}
	return result;
}

Graphics::MacWidget *TextXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (!bbox.width() || !bbox.height())
		return nullptr;

	load();
	Graphics::MacFont macFont(1, 12);
	Graphics::MacText *widget = new Graphics::MacText(g_director->getCurrentWindow()->getMacWindow(),
			bbox.left, bbox.top, bbox.width(), bbox.height(), g_director->_wm, getFormattedText(), &macFont,
			g_director->_wm->_colorBlack, g_director->_wm->_colorWhite, _initialRect.width(),
			(Graphics::TextAlign)_alignment, _lineHeight);
	widget->draw();
	return widget;
}

// The color of the text, with its shape in the alpha channel
Graphics::Surface *TextXtraCastMember::getRGBImage() {
	load();
	Graphics::MacWindowManager *wm = g_director->_wm;
	Graphics::MacFont macFont(1, 12);
	Graphics::MacText text(getFormattedText(true), wm, &macFont, wm->_colorBlack, wm->_colorWhite, MAX<int>(_initialRect.width(), 1),
			(Graphics::TextAlign)_alignment, _lineHeight);
	const int width = MAX<int>(_initialRect.width(), 1), height = MAX(text.getTextHeight(), 1);
	Graphics::ManagedSurface drawn(width, height, wm->_pixelformat);
	drawn.clear(wm->_colorWhite);
	text.drawToPoint(&drawn, Common::Point(0, 0));

	// shortcut: one color for all the text, that of its first character
	byte color[3] = { 0, 0, 0 };
	for (int i = 0; !_styles.empty() && i < 3; i++)
		color[i] = _styles[0].color[i] >> 8;

	Graphics::Surface *image = new Graphics::Surface();
	image->create(width, height, Graphics::PixelFormat::createFormatRGBA32());
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			const uint32 pixel = drawn.getPixel(x, y);
			byte r, g, b;
			if (drawn.format.bytesPerPixel == 1)
				g = pixel == wm->_colorWhite ? 255 : 0;
			else
				drawn.format.colorToRGB(pixel, r, g, b);
			image->setPixel(x, y, image->format.ARGBToColor(255 - g, color[0], color[1], color[2]));
		}
	}
	return image;
}

bool TextXtraCastMember::hasProp(const Common::String &propName) {
	return (g_director->getVersion() >= 800 && propName.equalsIgnoreCase("image")) || CastMember::hasProp(propName);
}

Datum TextXtraCastMember::getProp(const Common::String &propName) {
	if (g_director->getVersion() < 800 || !propName.equalsIgnoreCase("image"))
		return CastMember::getProp(propName);

	Graphics::Surface *image = getRGBImage();
	const Datum result(new ImageObject(*image, 32, nullptr, 0));
	image->free();
	delete image;
	return result;
}

bool TextXtraCastMember::hasField(int field) {
	switch (field) {
	case kTheText:
		return true;
	default:
		break;
	}
	return CastMember::hasField(field);
}

Datum TextXtraCastMember::getField(int field) {
	Datum d;

	switch (field) {
	case kTheCastType:
	case kTheType:
		d = Common::String("text");
		d.type = SYMBOL;
		break;
	case kTheText:
		load();
		d = _text.encode(Common::kUtf8);
		break;
	default:
		d = CastMember::getField(field);
		break;
	}

	return d;
}

void TextXtraCastMember::setField(int field, const Datum &d) {
	switch (field) {
	case kTheText:
		load();
		_text = Common::U32String(d.asString(), Common::kUtf8);
		// The first style is that of the new text
		if (_styles.size() > 1)
			_styles.resize(1);
		_loaded = true;
		setModified(true);
		return;
	default:
		break;
	}

	CastMember::setField(field, d);
}

Common::String TextXtraCastMember::formatInfo() {
	return Common::String::format("initialRect: %dx%d, text: \"%s\"",
		_initialRect.width(), _initialRect.height(), Common::toPrintable(_text.encode()).c_str());
}

} // End of namespace Director

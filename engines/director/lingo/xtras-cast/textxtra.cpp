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
#include "common/memstream.h"

#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"
#ifdef USE_DIRECTOR_3D
#include "director/lingo/xtras-cast/shockwave3dobject.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"
#endif
#include "director/lingo/xtras-cast/textxtra.h"
#include "director/movie.h"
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

bool StyleRun::isSame(const StyleRun &other) const {
	return font == other.font && size == other.size && slant == other.slant && color[0] == other.color[0] && color[1] == other.color[1] && color[2] == other.color[2];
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

struct SlantName {
	const char *name;
	byte slant;
};

static const SlantName fontStyles[] = {
	{ "plain",		Graphics::kMacFontRegular },
	{ "bold",		Graphics::kMacFontBold },
	{ "italic",		Graphics::kMacFontItalic },
	{ "underline",	Graphics::kMacFontUnderline },
	{ nullptr, 0 }
};

static const char *const boxTypeNames[] = { "adjust", "scroll", "fixed" };

static Datum getStyleNames(byte slant) {
	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	for (const SlantName *style = fontStyles; style->name; style++) {
		if (style->slant ? (slant & style->slant) != 0 : !slant) {
			Datum name{Common::String(style->name)};
			name.type = SYMBOL;
			d.u.farr->arr.push_back(name);
		}
	}
	return d;
}

// Unknown names are ignored
static byte parseStyleNames(const FArray &names) {
	byte slant = 0;
	for (auto &it : names.arr)
		for (const SlantName *style = fontStyles; style->name; style++)
			if (it.type == SYMBOL && it.u.s->equalsIgnoreCase(style->name))
				slant |= style->slant;
	return slant;
}

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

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
	if (source.getXtraData().size() >= 8)
		_boxType = MIN<uint32>(READ_BE_UINT32(&source.getXtraData()[4]), 2);
	const Common::Array<byte> &data = source.getXtraData();
	const bool is3D = data.size() >= TextXtra::k3DDataSize && READ_BE_UINT32(&data[TextXtra::k3DDataStart]) == MKTAG('3', 'T', 'E', 'X') &&
		READ_BE_UINT32(&data[TextXtra::k3DDisplayMode]) == 1;
#ifdef USE_DIRECTOR_3D
	_data3D = data;
	_is3D = is3D;
#else
	if (is3D)
		warning("TextXtraCastMember::TextXtraCastMember(): The text of member %d is shown without its 3D mode, this build has neither TinyGL nor OpenGL", castId);
#endif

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
	_boxType = source._boxType;
	_loaded = source._loaded;
	if (cast == source._cast)
		_children = source._children;

#ifdef USE_DIRECTOR_3D
	_is3D = source._is3D;
	_isAutoCamera = source._isAutoCamera;
	_data3D = source._data3D;
	_extruder = source._extruder;
	if (source._member3D) {
		_member3D = new Shockwave3DXtraCastMember(cast, castId, *source._member3D);
		_member3D->incRefCount();
	}
#endif
}

TextXtraCastMember::~TextXtraCastMember() {
#ifdef USE_DIRECTOR_3D
	if (_member3D)
		_member3D->decRefCount();
#endif
}

#ifdef USE_DIRECTOR_3D
// The part of the data which describes the 3D mode, all numbers have 32 bits
void TextXtraCastMember::read3DData() {
	if (_data3D.size() < TextXtra::k3DDataSize || READ_BE_UINT32(&_data3D[TextXtra::k3DDataStart]) != MKTAG('3', 'T', 'E', 'X'))
		return;

	Common::MemoryReadStream stream(&_data3D[0], _data3D.size());
	stream.seek(TextXtra::k3DDataStart + 8);
	const uint32 faces = stream.readUint32BE();
	_extruder.faces = (faces & 1 ? kW3DExtruderFront : 0) | (faces & 2 ? kW3DExtruderTunnel : 0) | (faces & 4 ? kW3DExtruderBack : 0);
	_extruder.tunnelDepth = stream.readSint32BE() / 65536.0f;
	_extruder.bevelType = (W3DBevelType)MIN<uint32>(stream.readUint32BE(), kW3DBevelRound);
	_extruder.bevelDepth = stream.readSint32BE() / 65536.0f;
	stream.readUint32BE();
	_extruder.smoothness = CLIP<int>(stream.readSint32BE(), 1, 10);
	stream.readUint32BE();
	stream.readUint32BE();	// The display mode
	static const char *const presets[] = {
		"none", "topLeft", "topCenter", "topRight", "middleLeft", "middleCenter", "middleRight", "bottomLeft", "bottomCenter", "bottomRight"
	};
	static const char *const textureTypes[] = { "none", "default", "member" };
	const uint32 preset = stream.readUint32BE(), textureType = stream.readUint32BE();
	_member3D->setProp("reflectivity", Datum((double)stream.readSint32BE()));
	for (const char *name : { "directionalColor", "ambientColor", "specularColor" }) {
		const byte red = stream.readByte(), green = stream.readByte(), blue = stream.readByte();
		stream.readByte();
		_member3D->setProp(name, Datum(new ColorObject(red, green, blue)));
	}
	for (const char *name : { "cameraPosition", "cameraRotation" }) {
		float xyz[4];
		for (float &f : xyz)
			f = stream.readFloatBE();
		_member3D->setProp(name, Datum(new VectorObject(Math::Vector3d(xyz[0], xyz[1], xyz[2]))));
	}
	_member3D->setProp("directionalPreset", makeSymbol(presets[preset < ARRAYSIZE(presets) ? preset : 0]));
	_member3D->setProp("textureMember", Datum(stream.readString(0, 256)));
	_member3D->setProp("textureType", makeSymbol(textureTypes[textureType < ARRAYSIZE(textureTypes) ? textureType : 0]));
	_isAutoCamera = !READ_BE_UINT32(&_data3D[TextXtra::k3DCameraFlags]);
	_member3D->setProp("directToStage", Datum((int)(READ_BE_UINT32(&_data3D[16]) != 0)));
}

Shockwave3DXtraCastMember *TextXtraCastMember::make3DMember() {
	if (_member3D)
		return _member3D;

	XtraCastMember source(_cast, _castId, "shockwave3d");
	_member3D = new Shockwave3DXtraCastMember(_cast, _castId, source);
	_member3D->incRefCount();
	_member3D->setProp("ambientColor", Datum(new ColorObject(255, 255, 255)));
	_member3D->setProp("bgColor", Datum(new ColorObject(255, 255, 255)));
	_member3D->setProp("reflectivity", Datum(30.0));
	_member3D->setProp("textureType", makeSymbol("none"));
	_member3D->setProp("directToStage", Datum(0));
	read3DData();
	load();
	_member3D->setProp("diffuseColor", getProp("color"));
	return _member3D;
}

Shockwave3DXtraCastMember *TextXtraCastMember::get3DMember() {
	if (!_is3D)
		return nullptr;
	load();
	if (_model3D.type == VOID)
		start3D();
	return _member3D;
}

void TextXtraCastMember::start3D() {
	if (_boxType == 1)
		_boxType = 2;	// There are no scroll bars in the 3D mode
	make3DMember()->resetWorld();
	_extruder.glyphs = getGlyphs();
	_isNew3DText = false;
	_model3D = Shockwave3DObject::createExtruder(_member3D->_world, _extruder);
	Common::Array<Datum> args;
	args.push_back(Datum(Common::String("Text")));
	args.push_back(_model3D);
	Shockwave3DObject::create(_member3D->_world, Shockwave3DObject::kModel, args);
}

bool TextXtraCastMember::isDirectToStage() {
	return _is3D && get3DMember()->isDirectToStage();
}
#endif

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
	if (_styles.empty())
		_styles.resize(1);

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
			result += Common::String::format("\001\016%04x%02x%04x%04x%04x%04x", (uint16)font, style.slant, (uint16)MAX(style.size, 1),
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

#ifdef USE_DIRECTOR_3D
	if (Shockwave3DXtraCastMember *member3D = get3DMember()) {
		// Director also waits until the text is drawn
		if (_isNew3DText)
			static_cast<Shockwave3DObject *>(_model3D.u.obj)->setGlyphs(getGlyphs());
		_isNew3DText = false;
		return member3D->createWidget(bbox, channel, spriteType);
	}
#endif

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

Common::Array<TextXtra::Line> TextXtraCastMember::getLines(Common::Array<const Graphics::Font *> &fonts, bool hasOutlines) const {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	const Graphics::Font *font = fontMan->getFont(Graphics::MacFont(1, 12));
	for (uint i = 0, run = 0; i <= _text.size(); i++) {
		for (; run < _styles.size() && _styles[run].start <= i; run++) {
			const TextXtra::StyleRun &style = _styles[run];
			font = fontMan->getFont(Graphics::MacFont(getFontId(style.font), MAX(style.size, 1), style.slant));
			Common::Array<Graphics::GlyphContour> outline;
			if (hasOutlines && !font->getGlyphOutline('A', outline))
				font = fontMan->getFont(Graphics::MacFont(getFontId("Arial"), MAX(style.size, 1), style.slant));
		}
		if (i < _text.size())
			fonts.push_back(font);
	}

	// The lines are broken at the last space which fits
	Common::Array<TextXtra::Line> lines;
	const float maxWidth = _initialRect.width();
	for (uint i = 0; i < _text.size();) {
		TextXtra::Line line = { i, i, 0, 0, 0 };
		float width = 0;
		uint next = i;
		for (; next < _text.size() && _text[next] != '\r' && _text[next] != '\n'; next++) {
			width += fonts[next]->getCharWidth(_text[next]);
			if (_text[next] == ' ' && next > i && _text[next - 1] != ' ') {
				line.end = next;
				line.width = width - fonts[next]->getCharWidth(' ');
			}
			if (_text[next] != ' ' && width > maxWidth && maxWidth > 0 && next > i)
				break;
		}
		if (next == _text.size() || _text[next] == '\r' || _text[next] == '\n') {
			line.end = next;
			line.width = width;
			i = next + 1;
		} else {
			if (line.end == line.start) {	// A single word
				line.end = next;
				line.width = width - fonts[next]->getCharWidth(_text[next]);
			}
			for (i = line.end; i < _text.size() && _text[i] == ' '; i++)
				;
		}
		for (uint j = line.start; j < MAX(line.end, MIN(line.start + 1, _text.size())); j++) {
			line.ascent = MAX(line.ascent, fonts[j]->getFontAscent());
			line.height = MAX(line.height, fonts[j]->getFontHeight());
		}
		if (_lineHeight)
			line.height = _lineHeight;
		lines.push_back(line);
	}
	// There is an empty one at the end
	if (_text.empty() || _text.lastChar() == '\r' || _text.lastChar() == '\n')
		lines.push_back({ _text.size(), _text.size(), 0, font->getFontAscent(), _lineHeight ? _lineHeight : font->getFontHeight() });
	return lines;
}

int TextXtraCastMember::getTextHeight() const {
	Common::Array<const Graphics::Font *> fonts;
	int height = 0;
	for (auto &line : getLines(fonts, false))
		height += line.height;
	return height;
}

uint TextXtraCastMember::findStyle(uint position) const {
	uint i = 0;
	while (i + 1 < _styles.size() && _styles[i + 1].start <= position)
		i++;
	return i;
}

// The index of the style which begins there
uint TextXtraCastMember::splitStyle(uint position) {
	const uint i = findStyle(position);
	if (_styles[i].start == position)
		return i;
	TextXtra::StyleRun style = _styles[i];
	style.start = position;
	_styles.insert_at(i + 1, style);
	return i + 1;
}

void TextXtraCastMember::replaceText(uint start, uint end, const Common::U32String &text) {
	load();
	start = MIN<uint>(start, _text.size());
	end = CLIP<uint>(end, start, _text.size());
	// shortcut: text after the whole member has the style of its last character,
	// in Director it gets the first one of the document
	TextXtra::StyleRun style = _styles[findStyle(end > start || !start ? start : start - 1)];
	style.start = start;

	Common::Array<TextXtra::StyleRun> styles;
	if (start) {
		const uint last = findStyle(start - 1);
		for (uint i = 0; i <= last; i++)
			styles.push_back(_styles[i]);
	}
	if (!text.empty() || (!start && end == _text.size()))
		styles.push_back(style);
	for (uint i = end < _text.size() ? findStyle(end) : _styles.size(); i < _styles.size(); i++) {
		styles.push_back(_styles[i]);
		styles.back().start = MAX(_styles[i].start, end) - end + start + text.size();
	}
	_styles = styles;
	_text = _text.substr(0, start) + text + _text.substr(end);
	mergeStyles();
	setTextModified();
}

void TextXtraCastMember::mergeStyles() {
	for (uint i = _styles.size() - 1; i > 0; i--)
		if (_styles[i].isSame(_styles[i - 1]))
			_styles.remove_at(i);
}

Datum TextXtraCastMember::getStyleProp(uint position, const Common::String &propName) const {
	const TextXtra::StyleRun &style = _styles[findStyle(position)];
	if (propName.equalsIgnoreCase("font"))
		return style.font;
	if (propName.equalsIgnoreCase("fontSize"))
		return style.size;
	if (propName.equalsIgnoreCase("fontStyle"))
		return getStyleNames(style.slant);
	if (propName.equalsIgnoreCase("color"))
		return Datum(new ColorObject(style.color[0] >> 8, style.color[1] >> 8, style.color[2] >> 8));
	g_lingo->lingoError("Property not found");
	return Datum();
}

void TextXtraCastMember::setStyleProp(uint start, uint end, const Common::String &propName, const Datum &value) {
	TextXtra::StyleRun style;
	const bool isFont = propName.equalsIgnoreCase("font") && value.type == STRING, isSize = propName.equalsIgnoreCase("fontSize") && value.isNumeric();
	const bool isStyle = propName.equalsIgnoreCase("fontStyle") && value.type == ARRAY, isColor = propName.equalsIgnoreCase("color") && LingoValues::toColor(value);
	if (isFont) {
		style.font = value.asString();
	} else if (isSize) {
		style.size = (int)floor(value.asFloat() + 0.5);
	} else if (isStyle) {
		style.slant = parseStyleNames(*value.u.farr);
	} else if (isColor) {
		byte rgb[3];
		LingoValues::toColor(value)->getRGB(rgb[0], rgb[1], rgb[2]);
		for (int i = 0; i < 3; i++)
			style.color[i] = rgb[i] * 0x101;
	} else {
		g_lingo->lingoError("Property not found");
		return;
	}
	end = MIN<uint>(end, _text.size());
	if (start >= end)
		return;

	const uint first = splitStyle(start), last = end < _text.size() ? splitStyle(end) : _styles.size();
	for (uint i = first; i < last; i++) {
		if (isFont)
			_styles[i].font = style.font;
		else if (isSize)
			_styles[i].size = style.size;
		else if (isStyle)
			_styles[i].slant = style.slant;
		else
			for (int j = 0; j < 3; j++)
				_styles[i].color[j] = style.color[j];
	}
	mergeStyles();
	setTextModified();
}

void TextXtraCastMember::setTextModified() {
	if (_boxType == 0)
		_initialRect.setHeight(getTextHeight());
#ifdef USE_DIRECTOR_3D
	_isNew3DText = true;
#endif
	setModified(true);
}

#ifdef USE_DIRECTOR_3D
Common::Array<W3DGlyph> TextXtraCastMember::getGlyphs() {
	load();

	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, true);
	int bottom = 0;
	for (auto &line : lines)
		bottom += line.height;

	Common::Array<W3DGlyph> result;
	const float maxWidth = _initialRect.width();
	for (auto &line : lines) {
		float x = _alignment == Graphics::kTextAlignCenter ? (maxWidth - line.width) / 2 : _alignment == Graphics::kTextAlignRight ? maxWidth - line.width : 0;
		for (uint i = line.start; i < line.end; i++) {
			W3DGlyph glyph;
			glyph.position = Math::Vector2d(floorf(x), bottom - line.ascent);
			if (!fonts[i]->getGlyphOutline(_text[i], glyph.outline))
				warning("TextXtraCastMember::getGlyphs(): No outline for character %d", _text[i]);
			result.push_back(glyph);
			x += fonts[i]->getCharWidth(_text[i]);
		}
		bottom -= line.height;
	}
	return result;
}

// member.extrude3D(member("3D")) returns the new model resource
static void m_extrude3D(int nargs) {
	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	TextXtraCastMember *text = static_cast<TextXtraCastMember *>(g_lingo->_state->me.u.obj);
	Shockwave3DXtraCastMember *world = nargs && args[0].isCastRef() ? Shockwave3DXtraCastMember::from(g_director->getCurrentMovie()->getCastMember(*args[0].u.cast)) : nullptr;
	W3DModelResource extruder;
	extruder.glyphs = text->getGlyphs();
	if (!world || extruder.glyphs.empty()) {
		g_lingo->lingoError("Cast member not found");
		g_lingo->pushVoid();
		return;
	}
	world->load();
	g_lingo->push(Shockwave3DObject::createExtruder(world->_world, extruder));
}

static void m_resetWorld(int nargs) {
	static_cast<TextXtraCastMember *>(g_lingo->_state->me.u.obj)->start3D();
	g_lingo->pushVoid();
}

static const MethodProto methods[] = {
	{ "extrude3D",		m_extrude3D,	0, 1, 850 },
	{ "resetWorld",		m_resetWorld,	0, 0, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol TextXtraCastMember::getMethod(const Common::String &methodName) {
	for (const MethodProto *p = methods; p->name; p++) {
		if (!methodName.equalsIgnoreCase(p->name) || g_director->getVersion() < p->version || (p->func == m_resetWorld && !_is3D))
			continue;
		Symbol sym;
		sym.name = new Common::String(p->name);
		sym.type = HBLTIN;
		sym.nargs = p->minArgs;
		sym.maxArgs = p->maxArgs;
		sym.u.bltin = p->func;
		sym.target = this;
		return sym;
	}
	if (Shockwave3DXtraCastMember *member3D = get3DMember())
		return member3D->getMethod(methodName);
	return CastMember::getMethod(methodName);
}

static bool isExtruderProp(const Common::String &propName) {
	for (const char *name : { "displayFace", "bevelType", "bevelDepth", "tunnelDepth", "smoothness" })
		if (propName.equalsIgnoreCase(name))
			return true;
	return false;
}

bool TextXtraCastMember::hasSpriteProp(const Common::String &propName) {
	return _is3D && get3DMember()->hasSpriteProp(propName);
}

Datum TextXtraCastMember::getSpriteProp(int spriteId, const Common::String &propName) {
	return get3DMember()->getSpriteProp(spriteId, propName);
}

void TextXtraCastMember::setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) {
	get3DMember()->setSpriteProp(spriteId, propName, value);
}

Symbol TextXtraCastMember::getSpriteMethod(const Common::String &methodName) {
	return _is3D ? get3DMember()->getSpriteMethod(methodName) : Symbol();
}

void TextXtraCastMember::runEvents() {
	if (_is3D && _model3D.type != VOID)
		_member3D->runEvents();
}
#endif

bool TextXtraCastMember::hasProp(const Common::String &propName) {
#ifdef USE_DIRECTOR_3D
	if ((g_director->getVersion() >= 850 && (propName.equalsIgnoreCase("autoCameraPosition") || isExtruderProp(propName) || Shockwave3DXtraCastMember::isWorldProp(propName))) ||
			(_is3D && propName.equalsIgnoreCase("state")))
		return true;
#endif
	return propName.equalsIgnoreCase("boxType") || propName.equalsIgnoreCase("pageHeight") || propName.equalsIgnoreCase("color") || propName.equalsIgnoreCase("fixedLineSpace") ||
		(g_director->getVersion() >= 800 && propName.equalsIgnoreCase("image")) || CastMember::hasProp(propName) ||
		(g_director->getVersion() >= 850 && propName.equalsIgnoreCase("displayMode"));
}

Datum TextXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("fixedLineSpace")) {
		load();
		return Datum(_lineHeight);
	}
	if (propName.equalsIgnoreCase("boxType"))
		return makeSymbol(boxTypeNames[_boxType]);
	if (propName.equalsIgnoreCase("pageHeight")) {
		load();
		return Datum(_initialRect.height());
	}
	if (propName.equalsIgnoreCase("color")) {
		load();
		return _styles.empty() ? Datum() : Datum(new ColorObject(_styles[0].color[0] >> 8, _styles[0].color[1] >> 8, _styles[0].color[2] >> 8));
	}
	if (propName.equalsIgnoreCase("displayMode"))
		return makeSymbol(_is3D ? "mode3D" : "modeNormal");
#ifdef USE_DIRECTOR_3D
	if (propName.equalsIgnoreCase("autoCameraPosition")) {
		make3DMember();
		return Datum((int)_isAutoCamera);
	}
	if (isExtruderProp(propName)) {
		make3DMember();
		_extruder.type = kW3DResourceExtruder;
		return Shockwave3DObject(_member3D->_world, Shockwave3DObject::kModelResource, Common::SharedPtr<W3DItem>(new W3DModelResource(_extruder))).getProp(propName);
	}
	if (Shockwave3DXtraCastMember::isWorldProp(propName) || propName.equalsIgnoreCase("state"))
		return (_is3D ? get3DMember() : make3DMember())->getProp(propName);
#endif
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
	case kTheTextAlign:
	case kTheTextFont:
	case kTheTextSize:
	case kTheTextStyle:
	case kTheHeight:
	case kTheRect:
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
	case kTheHeight:
	case kTheRect: {
		// Not of the box, this is the pageHeight
		load();
		const int height = _boxType == 0 ? _initialRect.height() : getTextHeight();
		if (field == kTheHeight)
			d = height;
		else
			d = Datum(Common::Rect(_initialRect.width(), height));
		break;
	}
	case kTheTextAlign:
		load();
		d = makeSymbol(_alignment == Graphics::kTextAlignCenter ? "center" : _alignment == Graphics::kTextAlignRight ? "right" : "left");
		break;
	case kTheTextFont:
		load();
		if (!_styles.empty())
			d = _styles[0].font;
		break;
	case kTheTextSize:
		load();
		if (!_styles.empty())
			d = _styles[0].size;
		break;
	case kTheTextStyle:
		load();
		d = getStyleNames(_styles.empty() ? 0 : _styles[0].slant);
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
		break;
	case kTheTextAlign:
		if (d.type != SYMBOL) {
			g_lingo->lingoError("Symbol expected");
			return;
		}
		load();
		// shortcut: #full is drawn like #left
		_alignment = d.u.s->equalsIgnoreCase("center") ? Graphics::kTextAlignCenter : d.u.s->equalsIgnoreCase("right") ? Graphics::kTextAlignRight : Graphics::kTextAlignLeft;
		break;
	case kTheTextFont:
		load();
		for (auto &style : _styles)
			style.font = d.asString();
		break;
	case kTheTextSize:
		load();
		for (auto &style : _styles)
			style.size = (int)floor(d.asFloat() + 0.5);
		break;
	case kTheTextStyle: {
		if (d.type != ARRAY) {
			g_lingo->lingoError("Value out of range");
			return;
		}
		load();
		for (auto &style : _styles)
			style.slant = parseStyleNames(*d.u.farr);
		break;
	}
	case kTheWidth:
		load();
		_initialRect.setWidth(CLIP(d.asInt(), 1, 0x4000));
		break;
	case kTheRect:
		if (d.type != RECT) {
			g_lingo->lingoError("Rect expected");
			return;
		}
		load();
		// Only the width can be changed with it
		_initialRect.setWidth(CLIP(d.u.farr->arr[2].asInt() - d.u.farr->arr[0].asInt(), 1, 0x4000));
		break;
	case kTheHeight:
		if (_boxType == 0)
			return;	// It follows the text
		load();
		_initialRect.setHeight(CLIP(d.asInt(), 1, 0x4000));
		break;
	default:
		CastMember::setField(field, d);
		return;
	}

	setTextModified();
}

void TextXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("displayMode")) {
		const bool is3D = value.type == SYMBOL && value.u.s->equalsIgnoreCase("mode3D");
		if (!is3D && !(value.type == SYMBOL && value.u.s->equalsIgnoreCase("modeNormal"))) {
			g_lingo->lingoError("Property not found");
			return;
		}
		load();
#ifdef USE_DIRECTOR_3D
		_is3D = is3D;
		if (_is3D)
			start3D();
		setModified(true);
#else
		if (is3D)
			warning("TextXtraCastMember::setProp(): No 3D mode, this build has neither TinyGL nor OpenGL");
#endif
		return;
	}
	if (propName.equalsIgnoreCase("pageHeight")) {
		g_lingo->lingoError("Cannot set this property");
		return;
	}
#ifdef USE_DIRECTOR_3D
	if (propName.equalsIgnoreCase("autoCameraPosition")) {
		make3DMember();
		_isAutoCamera = value.asInt() != 0;
		return;
	}
	if (isExtruderProp(propName)) {
		make3DMember();
		_extruder.type = kW3DResourceExtruder;
		Common::SharedPtr<W3DModelResource> changed(new W3DModelResource(_extruder));
		changed->glyphs.clear();
		Shockwave3DObject(_member3D->_world, Shockwave3DObject::kModelResource, changed).setProp(propName, value);
		_extruder = *changed;
		if (_is3D && _model3D.type == OBJECT)
			_model3D.u.obj->setProp(propName, value);
		return;
	}
	if (Shockwave3DXtraCastMember::isWorldProp(propName) && !CastMember::hasProp(propName)) {
		(_is3D ? get3DMember() : make3DMember())->setProp(propName, value, force);
		if (propName.equalsIgnoreCase("cameraPosition") || propName.equalsIgnoreCase("cameraRotation"))
			_isAutoCamera = false;
		if (!propName.equalsIgnoreCase("diffuseColor") || !LingoValues::toColor(value))
			return;
	}
#endif

	if (propName.equalsIgnoreCase("fixedLineSpace")) {
		load();
		_lineHeight = CLIP(value.asInt(), 0, 1000);
	} else if (propName.equalsIgnoreCase("boxType")) {
		load();
		int boxType = 0;
		while (boxType < ARRAYSIZE(boxTypeNames) && !(value.type == SYMBOL && value.u.s->equalsIgnoreCase(boxTypeNames[boxType])))
			boxType++;
		if (boxType == ARRAYSIZE(boxTypeNames)) {
			g_lingo->lingoError("Invalid parameter");
			return;
		}
		_boxType = boxType == 1 && _is3D ? 2 : boxType;	// See start3D()
	} else if ((propName.equalsIgnoreCase("color") || propName.equalsIgnoreCase("diffuseColor")) && LingoValues::toColor(value)) {
		load();
		byte rgb[3];
		LingoValues::toColor(value)->getRGB(rgb[0], rgb[1], rgb[2]);
		for (auto &style : _styles)
			for (int i = 0; i < 3; i++)
				style.color[i] = rgb[i] * 0x101;
#ifdef USE_DIRECTOR_3D
		if (_member3D)
			_member3D->setProp("diffuseColor", value);
#endif
	} else {
		CastMember::setProp(propName, value, force);
		return;
	}
	setTextModified();
}

Common::String TextXtraCastMember::formatInfo() {
	return Common::String::format("initialRect: %dx%d, text: \"%s\"",
		_initialRect.width(), _initialRect.height(), Common::toPrintable(_text.encode()).c_str());
}

} // End of namespace Director

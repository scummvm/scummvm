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

#include "graphics/fonts/ttf.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/mactext.h"
#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-values.h"
#ifdef USE_DIRECTOR_3D
#include "director/lingo/xtras-cast/shockwave3dobject.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"
#endif
#include "director/lingo/xtras-cast/textxtra.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"

namespace Director {

namespace TextXtra {

// An XMED resource is a Paige document. Each of its records has a key (4 hex
// digits), the size of its data and a count (8 hex digits each). The data are
// packed numbers and strings.
enum {
	kXMEDDocument = 0,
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
	reader.skipNumbers(5);
	style.charSpacing = reader.readNumber() >> 16;
	reader.skipNumbers(6 + 8);

	for (int i = 0; i < 32; i++)
		if (reader.readNumber() && i < kStyleCount)
			style.slant |= 1 << i;
	reader.skipNumbers(6);
	return style;
}

bool StyleRun::isSame(const StyleRun &other) const {
	return font == other.font && size == other.size && slant == other.slant && color[0] == other.color[0] && color[1] == other.color[1] && color[2] == other.color[2] && charSpacing == other.charSpacing;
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
	const Common::String text = records[kXMEDText].readString();
	document.text = Common::U32String(text, g_director->getPlatformEncoding());
	records[kXMEDDocument].skipNumbers(30);
	for (auto &it : document.bgColor)
		it = records[kXMEDDocument].readNumber() >> 8;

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
		if (index >= styles.size() || (i && start >= text.size()))
			continue;
		styles[index].start = start;
		document.styles.push_back(styles[index]);
	}
	if (document.styles.empty())
		document.styles.push_back(StyleRun());
	if (!styles.empty())
		document.defaultStyle = styles[0];

	Common::Array<ParagraphStyle> formats;
	for (uint i = 0; i < counts[kXMEDParagraphs]; i++) {
		XMEDReader &r = records[kXMEDParagraphs];
		ParagraphStyle format;
		format.alignment = CLIP<int>(r.readNumber(), 0, 3);
		r.skipNumbers(2);
		format.leftIndent = r.readNumber();
		format.rightIndent = r.readNumber();
		format.firstIndent = r.readNumber();
		r.skipNumbers(2);
		format.lineHeight = CLIP(r.readNumber(), 0, 1000);
		r.skipNumbers(1);
		format.topSpacing = r.readNumber();
		format.bottomSpacing = r.readNumber();
		r.skipNumbers(9 + 8);
		for (int tabs = MIN<int>(r.readNumber(), r._end - r._data); tabs > 0; tabs--) {
			Tab tab;
			tab.type = r.readNumber() & 7;
			tab.position = r.readNumber();
			r.skipNumbers(2);
			format.tabs.push_back(tab);
		}
		r.skipNumbers(1 + 6 + 9 + 1 + 7);
		formats.push_back(format);
	}

	// The format of a paragraph is that of its first character
	document.paragraphs.resize(1);
	Common::Array<uint> starts(1);
	for (uint i = 0; i < text.size(); i++) {
		if (isLineBreak(text[i])) {
			starts.push_back(i + 1);
			document.paragraphs.push_back(ParagraphStyle());
		}
	}
	for (uint i = 0, paragraph = 0; i < counts[kXMEDParagraphRuns]; i++) {
		const uint start = records[kXMEDParagraphRuns].readNumber(), index = records[kXMEDParagraphRuns].readNumber();
		if (index >= formats.size() || (i && start >= text.size()))
			continue;
		while (paragraph < starts.size() && starts[paragraph] < start)
			paragraph++;
		for (uint j = paragraph; j < starts.size(); j++)
			document.paragraphs[j] = formats[index];
	}
	return true;
}

// 19 numbers of 32 bits, older versions may have written fewer
void parseXtraData(const Common::Array<byte> &data, int32 (&settings)[kSettingCount]) {
	for (uint i = 0; i < kSettingCount && i * 4 + 4 <= data.size(); i++)
		settings[i] = READ_BE_INT32(&data[i * 4]);
	settings[kBoxType] = CLIP<int32>(settings[kBoxType], kBoxAdjust, kBoxFixed);
	settings[kAntiAliasThreshold] = CLIP<int32>(settings[kAntiAliasThreshold], 0, 1000);
	settings[kKerningThreshold] = CLIP<int32>(settings[kKerningThreshold], 0, 1000);
}

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new TextXtraCastMember(cast, castId, *xtra);
}

} // End of namespace TextXtra

// In the order of the bits
static const char *const fontStyles[TextXtra::kStyleCount] = {
	"bold", "italic", "underline", "outline", "shadow", "condense", "extend", "DoubleUnderline", "WordUnderline", "DottedUnderline",
	"HiddenText", "StrikeOut", "SuperScript", "SubScript", nullptr, "AllCaps", "AllLower", "SmallCaps", "Overline", "Boxed"
};

static const char *const alignmentNames[] = { "left", "center", "right", "Full" };

static const char *const boxTypeNames[] = { "adjust", "scroll", "fixed" };

static Datum makeSymbol(const char *name) {
	Datum d{Common::String(name)};
	d.type = SYMBOL;
	return d;
}

static Datum getStyleNames(uint32 slant) {
	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	if (!slant)
		d.u.farr->arr.push_back(makeSymbol("plain"));
	for (int i = 0; i < TextXtra::kStyleCount; i++)
		if ((slant & (1 << i)) && fontStyles[i])
			d.u.farr->arr.push_back(makeSymbol(fontStyles[i]));
	return d;
}

// Unknown names are ignored
static uint32 parseStyleNames(const FArray &names) {
	uint32 slant = 0;
	for (auto &it : names.arr) {
		if (it.type != SYMBOL)
			continue;
		if (it.u.s->equalsIgnoreCase("plain"))
			return 0;
		for (int i = 0; i < TextXtra::kStyleCount; i++)
			if (fontStyles[i] && it.u.s->equalsIgnoreCase(fontStyles[i]))
				slant |= 1 << i;
	}
	return slant;
}

TextXtraCastMember::TextXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId) {
	// Not kCastText: the engine casts kCastText members to TextCastMember
	_type = kCastXtra;

	if (source.getXtraData().empty()) {
		_initialRect = Common::Rect(500, 15);
		_styles.resize(1);
		_styles[0].font = "Arial";
		_defaultStyle = _styles[0];
		_paragraphs.resize(1);
		_loaded = true;
		return;
	}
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

	TextXtra::parseXtraData(source.getXtraData(), _settings);
	const int width = _settings[TextXtra::kTextRight] - _settings[TextXtra::kTextLeft], height = _settings[TextXtra::kTextBottom] - _settings[TextXtra::kTextTop];
	if (width > 0 && height > 0 && width <= 0x4000 && height <= 0x4000)
		_initialRect = Common::Rect(width, height);
}

TextXtraCastMember::TextXtraCastMember(Cast *cast, uint16 castId, TextXtraCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	_text = source._text;
	_styles = source._styles;
	_paragraphs = source._paragraphs;
	_links = source._links;
	_defaultStyle = source._defaultStyle;
	memcpy(_bgColor, source._bgColor, sizeof(_bgColor));
	for (int i = 0; i < TextXtra::kSettingCount; i++)
		_settings[i] = source._settings[i];
	_wordWrap = source._wordWrap;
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
	if (_settings[TextXtra::kBoxType] == TextXtra::kBoxScroll)
		_settings[TextXtra::kBoxType] = TextXtra::kBoxFixed;	// There are no scroll bars in the 3D mode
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
			setDocument(document);
			debugC(3, kDebugText, "TextXtraCastMember::load(): XMED %d: '%s', %s %d", it.index, document.text.encode().c_str(), _styles[0].font.c_str(), _styles[0].size);
		} else {
			warning("TextXtraCastMember::load(): XMED %d not decoded", it.index);
		}
		break;
	}
	if (_styles.empty())
		_styles.resize(1);
	_paragraphs.resize(getParagraph(_text.size()) + 1);

	_loaded = true;
}

void TextXtraCastMember::setDocument(const TextXtra::Document &document) {
	_text = document.text;
	_styles = document.styles;
	_paragraphs = document.paragraphs;
	_links = document.links;
	_pressedLink = -1;
	_defaultStyle = document.defaultStyle;
	memcpy(_bgColor, document.bgColor, sizeof(_bgColor));
}

TextXtra::Document TextXtraCastMember::getDocument() const {
	TextXtra::Document document;
	document.text = _text;
	document.styles = _styles;
	document.paragraphs = _paragraphs;
	document.links = _links;
	document.defaultStyle = _defaultStyle;
	memcpy(document.bgColor, _bgColor, sizeof(_bgColor));
	return document;
}

// The Liberation fonts are as wide as the usual ones of Windows
static const struct {
	const char *name;
	int family;
} fontFamilies[] = {
	{ "Times New Roman", 1 },
	{ "Times", 1 },
	{ "Courier New", 2 },
	{ "Courier", 2 }
};

// shortcut: other fonts look like Arial, also if the system has them
static int getFontFamily(const Common::String &name) {
	for (const auto &it : fontFamilies)
		if (name.equalsIgnoreCase(it.name))
			return it.family;
	return 0;
}

static Common::String getFontFile(const Common::String &name, bool isBold, bool isItalic) {
	static const char *const files[] = { "LiberationSans", "LiberationSerif", "LiberationMono" };
	return Common::String::format("%s-%s.ttf", files[getFontFamily(name)], isBold ? isItalic ? "BoldItalic" : "Bold" : isItalic ? "Italic" : "Regular");
}

static int getFontId(const Common::String &name) {
	const Common::String regular = getFontFile(name, false, false), bold = getFontFile(name, true, false), italic = getFontFile(name, false, true), boldItalic = getFontFile(name, true, true);
	const Graphics::TTFMap fonts[] = {
		{ regular.c_str(), Graphics::kMacFontRegular },
		{ bold.c_str(), Graphics::kMacFontBold },
		{ italic.c_str(), Graphics::kMacFontItalic },
		{ boldItalic.c_str(), Graphics::kMacFontBold | Graphics::kMacFontItalic },
		{ nullptr, Graphics::kMacFontRegular }
	};
	return g_director->_wm->_fontMan->registerTTFFont(fonts);
}

// The heights of lines in Windows, from size 4 to 72. They do not follow from
// the outlines, as each font has its own list for small sizes.
static const byte fontHeights[3][69] = {
	{	// Arial
		5, 6, 6, 7, 10, 12, 13, 14, 15, 16, 16, 17, 19, 20, 22, 23, 24, 25, 26, 27, 28, 29, 32,
		33, 33, 34, 36, 36, 37, 39, 40, 41, 42, 43, 44, 45, 46, 48, 48, 50, 51, 51, 54, 55, 57, 58,
		59, 60, 62, 62, 63, 65, 67, 67, 68, 68, 69, 70, 71, 73, 74, 75, 76, 77, 78, 79, 81, 82, 83
	}, {	// Times New Roman
		5, 5, 6, 8, 10, 12, 12, 14, 16, 16, 17, 18, 20, 20, 21, 22, 23, 24, 26, 27, 28, 30, 30,
		32, 34, 34, 35, 36, 37, 38, 40, 41, 43, 44, 45, 45, 48, 49, 50, 51, 53, 54, 55, 55, 57, 58,
		59, 59, 62, 63, 63, 64, 66, 67, 69, 70, 71, 72, 73, 74, 76, 77, 78, 79, 80, 81, 83, 84, 84
	}, {	// Courier New
		4, 6, 7, 8, 8, 12, 12, 14, 15, 16, 17, 17, 18, 20, 20, 21, 22, 23, 24, 25, 27, 29, 29,
		30, 31, 32, 33, 33, 36, 36, 37, 39, 39, 39, 40, 42, 42, 44, 45, 46, 47, 47, 49, 50, 50, 51,
		53, 56, 57, 58, 59, 60, 60, 62, 62, 63, 65, 66, 67, 68, 69, 70, 71, 71, 73, 74, 75, 76, 77
	}
};

static const byte fontDescents[3][69] = {
	{	// Arial
		1, 1, 1, 1, 2, 3, 3, 3, 3, 3, 3, 3, 4, 5, 5, 5, 5, 6, 6, 6, 7, 6, 7,
		7, 7, 7, 8, 8, 8, 8, 8, 9, 9, 9, 10, 10, 10, 10, 10, 11, 11, 11, 12, 12, 12, 13,
		13, 13, 14, 14, 14, 14, 15, 15, 15, 15, 15, 15, 15, 16, 16, 16, 16, 17, 17, 17, 18, 18, 18
	}, {	// Times New Roman
		1, 2, 1, 2, 2, 2, 2, 3, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7,
		8, 8, 8, 8, 8, 9, 9, 9, 9, 11, 11, 11, 11, 12, 12, 12, 12, 13, 13, 13, 13, 14, 14,
		14, 14, 15, 15, 15, 15, 16, 16, 16, 17, 17, 18, 18, 18, 18, 19, 19, 19, 19, 20, 20, 20, 20
	}, {	// Courier New
		1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7, 7,
		7, 8, 8, 8, 8, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11, 12, 12, 12, 12, 13, 13, 13, 13,
		14, 14, 14, 15, 15, 15, 15, 16, 16, 16, 16, 17, 17, 17, 18, 18, 18, 18, 19, 19, 19, 19, 20
	}
};

// The ascents of the outlines, in 2048ths of the size
static const int fontAscents[3] = { 1854, 1825, 1705 };

// How far the characters are moved down
static int getBaselineShift(const TextXtra::StyleRun &style) {
	const int distance = 3;
	return (style.slant & (1 << TextXtra::kStyleSubScript) ? distance : 0) - (style.slant & (1 << TextXtra::kStyleSuperScript) ? distance : 0);
}

static Common::u32char_type_t getDrawnChar(Common::u32char_type_t c, const TextXtra::StyleRun &style) {
	const bool isLower = (c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7);
	return isLower && (style.slant & (1 << TextXtra::kStyleAllCaps)) ? c - 0x20 : c;
}

static void getFontMetrics(const TextXtra::StyleRun &style, int &ascent, int &descent, int &descent3D) {
	const int family = getFontFamily(style.font), size = MAX(style.size, 1), entry = CLIP(size, 4, 72);
	descent = (fontDescents[family][entry - 4] * size + entry / 2) / entry;
	ascent = (fontHeights[family][entry - 4] * size + entry / 2) / entry - descent;
	// Director moves 3D text down by twice the ascent, but only the one of the
	// outlines was taken away before
	descent3D = descent - ascent - 1 + (size * fontAscents[family] + 1024) / 2048;
}

Graphics::MacWidget *TextXtraCastMember::createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) {
	if (bbox.width() <= 0 || bbox.height() <= 0)	// The space above the lines can be negative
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
	Graphics::MacWindowManager *wm = g_director->_wm;
	Graphics::MacWidget *widget = new Graphics::MacWidget(g_director->getCurrentWindow()->getMacWindow(), bbox.left, bbox.top, bbox.width(), bbox.height(), wm, false);
	const bool isCopy = !channel || channel->_sprite->_ink == kInkTypeCopy || _settings[TextXtra::kDirectToStage];
	widget->getSurface()->clear(isCopy ? wm->findBestColor(_bgColor[0], _bgColor[1], _bgColor[2]) : wm->_colorWhite);
	// shortcut: the inks do not know partly covered pixels, so smooth edges
	// would have a light border with others than copy
	drawText(*widget->getSurface(), false, isCopy);
	return widget;
}

// nullptr if it has no smooth edges
const Graphics::Font *TextXtraCastMember::getSmoothFont(const TextXtra::StyleRun &style) const {
#ifdef USE_FREETYPE2
	if (!_settings[TextXtra::kAntiAlias] || style.size < _settings[TextXtra::kAntiAliasThreshold] || style.size < 1)
		return nullptr;
	const Common::String file = getFontFile(style.font, style.slant & Graphics::kMacFontBold, style.slant & Graphics::kMacFontItalic);
	Common::SharedPtr<Graphics::Font> &font = _smoothFonts[Common::String::format("%s %d", file.c_str(), style.size)];
	if (!font)
		font.reset(Graphics::loadTTFFontFromArchive(file, style.size, Graphics::kTTFSizeModeCharacter, 0, 0, Graphics::kTTFRenderModeNormal));
	return font.get();
#else
	return nullptr;
#endif
}

void TextXtraCastMember::drawText(Graphics::ManagedSurface &surface, bool isBlack, bool isSmooth) const {
	Graphics::MacWindowManager *wm = g_director->_wm;
	Common::Array<const Graphics::Font *> fonts, smoothFonts;
	for (auto &style : _styles)
		smoothFonts.push_back(isSmooth ? getSmoothFont(style) : nullptr);
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	for (auto &line : lines) {
		for (uint i = line.start; i < line.end; i++) {
			const uint run = findStyle(i);
			const TextXtra::StyleRun style = getDrawnStyle(i);
			const Graphics::Font *font = smoothFonts[run] ? smoothFonts[run] : fonts[i];
			const uint32 color = isBlack ? surface.format.RGBToColor(0, 0, 0) : wm->findBestColor(style.color[0] >> 8, style.color[1] >> 8, style.color[2] >> 8);
			const int baseline = line.baseline + getBaselineShift(style);
			const int x = line.positions[i - line.start], right = MAX(x, line.positions[i - line.start + 1]);	// The spacing can be negative
			if (_text[i] >= ' ')
				font->drawChar(&surface, getDrawnChar(_text[i], style), x, baseline - font->getFontAscent(), color);
			if (style.slant & Graphics::kMacFontUnderline) {
				const int thickness = MAX(style.size / 14, 1), y = baseline + MAX(style.size / 10, 1);
				surface.fillRect(Common::Rect(x, y, right, y + thickness), color);
			}
			if (style.slant & (1 << TextXtra::kStyleStrikeOut)) {
				const int y = baseline - style.size * 7 / 32;
				surface.fillRect(Common::Rect(x, y, right, y + MAX(style.size / 14, 1)), color);
			}
		}
	}
}

// The color of the text, with its shape in the alpha channel
Graphics::Surface *TextXtraCastMember::getRGBImage() {
	load();
	const int width = MAX<int>(_initialRect.width(), 1), height = MAX(getTextHeight(), 1);
	Graphics::ManagedSurface drawn(width, height, Graphics::PixelFormat::createFormatRGBA32());
	drawn.clear(drawn.format.RGBToColor(255, 255, 255));
	drawText(drawn, true, true);

	Graphics::Surface *image = new Graphics::Surface();
	image->create(width, height, Graphics::PixelFormat::createFormatRGBA32());
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	for (int y = 0; y < height; y++) {
		uint line = 0;
		while (line + 1 < lines.size() && lines[line].bottom <= y)
			line++;
		uint i = lines[line].start;
		for (int x = 0; x < width; x++) {
			while (i + 1 < lines[line].end && lines[line].positions[i + 1 - lines[line].start] <= x)
				i++;
			const TextXtra::StyleRun style = getDrawnStyle(i);
			byte r, g, b;
			drawn.format.colorToRGB(drawn.getPixel(x, y), r, g, b);
			image->setPixel(x, y, image->format.ARGBToColor(255 - g, style.color[0] >> 8, style.color[1] >> 8, style.color[2] >> 8));
		}
	}
	return image;
}

uint TextXtraCastMember::getParagraph(uint position) const {
	uint result = 0;
	for (uint i = 0; i < MIN<uint>(position, _text.size()); i++)
		result += TextXtra::isLineBreak(_text[i]);
	return result;
}

// Where the text after a tab starts
static int getTabPosition(const TextXtra::ParagraphStyle &paragraph, int x, int width, int decimalWidth) {
	const TextXtra::Tab *next = nullptr;
	for (auto &tab : paragraph.tabs)
		if (tab.position > x && (!next || tab.position < next->position))
			next = &tab;
	if (!next)
		return (x / TextXtra::kDefaultTabWidth + 1) * TextXtra::kDefaultTabWidth;
	switch (next->type) {
	case TextXtra::kTabCenter:
		return MAX(next->position - width / 2, x);
	case TextXtra::kTabRight:
		return MAX(next->position - width, x);
	case TextXtra::kTabDecimal:
		return MAX(next->position - decimalWidth, x);
	default:
		return next->position;
	}
}

Common::Array<TextXtra::Line> TextXtraCastMember::getLines(Common::Array<const Graphics::Font *> &fonts, bool hasOutlines) const {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	Common::Array<const Graphics::Font *> runFonts, widthFonts;
	for (auto &style : _styles) {
		const int slant = style.slant & (Graphics::kMacFontBold | Graphics::kMacFontItalic);
		const Graphics::Font *font = fontMan->getFont(Graphics::MacFont(getFontId(style.font), MAX(style.size, 1), slant));
		Common::Array<Graphics::GlyphContour> outline;
		if (hasOutlines && !font->getGlyphOutline('A', outline))
			font = fontMan->getFont(Graphics::MacFont(getFontId("Arial"), MAX(style.size, 1), slant));
		runFonts.push_back(font);
		// Characters with smooth edges have other widths, also if they are drawn without
		const Graphics::Font *smoothFont = getSmoothFont(style);
		widthFonts.push_back(smoothFont ? smoothFont : font);
	}

	Common::Array<int> widths, runs;
	for (uint i = 0, run = 0; i < _text.size(); i++) {
		while (run + 1 < _styles.size() && _styles[run + 1].start <= i)
			run++;
		runs.push_back(run);
		fonts.push_back(runFonts[run]);
		int width = TextXtra::isLineBreak(_text[i]) ? 0 : widthFonts[run]->getCharWidth(getDrawnChar(_text[i], _styles[run])) + _styles[run].charSpacing;
		const bool isKerned = _settings[TextXtra::kKerning] && _styles[run].size >= _settings[TextXtra::kKerningThreshold];
		if (isKerned && i + 1 < _text.size() && (run + 1 == _styles.size() || _styles[run + 1].start > i + 1))
			width += widthFonts[run]->getKerningOffset(_text[i], _text[i + 1]);
		widths.push_back(width);
	}

	Common::Array<TextXtra::Line> lines;
	int bottom = 0;
	uint paragraph = 0;
	bool isFirst = true;	// In its paragraph
	for (uint i = 0; i <= _text.size();) {
		const TextXtra::ParagraphStyle &format = _paragraphs[MIN(paragraph, _paragraphs.size() - 1)];
		const int left = format.leftIndent + (isFirst ? format.firstIndent : 0), right = _initialRect.width() - format.rightIndent;
		TextXtra::Line line;
		line.start = i;

		// The lines are broken after the last space which fits, spaces may be outside
		uint next = i, lastSpace = i;
		int x = left;
		for (; next < _text.size() && !TextXtra::isLineBreak(_text[next]); next++) {
			line.positions.push_back(x);
			if (_text[next] == '\t') {
				int width = 0, decimalWidth = -1;
				for (uint j = next + 1; j < _text.size() && _text[j] != '\t' && !TextXtra::isLineBreak(_text[j]); j++) {
					if (_text[j] == '.' && decimalWidth < 0)
						decimalWidth = width;
					width += widths[j];
				}
				x = getTabPosition(format, x, width, decimalWidth < 0 ? width : decimalWidth);
				lastSpace = next + 1;
				continue;
			}
			if (_wordWrap && _text[next] != ' ' && x + widths[next] >= right && next > i) {
				line.positions.pop_back();
				break;
			}
			x += widths[next];
			if (_text[next] == ' ')
				lastSpace = next + 1;
		}
		const bool isLast = next == _text.size() || TextXtra::isLineBreak(_text[next]);
		if (!isLast && lastSpace > i)
			next = lastSpace;
		line.end = next;
		if (line.positions.size() > next - i)
			x = line.positions[next - i];
		line.positions.resize(next - i);
		line.positions.push_back(x);

		uint visible = next;
		while (visible > i && _text[visible - 1] == ' ' && !(isLast && format.alignment == TextXtra::kAlignLeft))
			visible--;
		const int space = MAX(right - line.positions[visible - i], 0);
		if (format.alignment == TextXtra::kAlignFull && !isLast) {
			int spaces = 0, count = 0;
			for (uint j = i; j < visible; j++)
				spaces += _text[j] == ' ';
			for (uint j = i; j <= next; j++) {
				line.positions[j - i] += spaces ? (int)((int64)space * 65536 / spaces * count >> 16) : 0;	// Rounds like Director
				count += j < visible && _text[j] == ' ';
			}
		} else if (format.alignment == TextXtra::kAlignCenter || format.alignment == TextXtra::kAlignRight) {
			for (auto &it : line.positions)
				it += format.alignment == TextXtra::kAlignRight ? space : space / 2;
		}

		int ascent = 0, descent = 0;
		int descent3D = -1;
		for (uint j = i; j < MAX(next, i + 1); j++) {
			int a, d, d3D;
			const uint run = j < _text.size() ? runs[j] : _styles.size() - 1;
			getFontMetrics(_styles[run], a, d, d3D);
			const int shift = getBaselineShift(_styles[run]);
			ascent = MAX(ascent, a - MIN(shift, 0));
			descent = MAX(descent, d + MAX(shift, 0));
			descent3D = MAX(descent3D, d3D + MAX(shift, 0));
		}
		line.top = bottom;
		if (isFirst)
			bottom += format.topSpacing;
		bottom += format.lineHeight ? format.lineHeight : ascent + descent;
		line.baseline = bottom - descent;
		line.baseline3D = bottom - descent3D;
		if (isLast)
			bottom += format.bottomSpacing;
		line.bottom = bottom;
		lines.push_back(line);

		if (next == _text.size() && isLast)
			break;
		i = next + isLast;
		paragraph += isLast;
		isFirst = isLast;
	}
	return lines;
}

int TextXtraCastMember::getTextHeight() const {
	Common::Array<const Graphics::Font *> fonts;
	return getLines(fonts, false).back().bottom;
}

// Characters and lines are counted from 1
Common::Point TextXtraCastMember::getCharLocation(int position) {
	load();
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	const uint i = CLIP<int>(position - 1, 0, _text.size());
	uint line = 0;
	while (line + 1 < lines.size() && lines[line + 1].start <= i)
		line++;
	return Common::Point(lines[line].positions[i - lines[line].start], lines[line].bottom - 1);
}

int TextXtraCastMember::getCharAt(const Common::Point &location) {
	load();
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	uint line = 0;
	while (line < lines.size() && lines[line].bottom <= location.y)
		line++;
	if (line == lines.size())
		return _text.size() + 1;
	if (location.y < 0)
		return 1;
	uint i = 0;
	while (i + 1 < lines[line].positions.size() && lines[line].positions[i + 1] <= location.x)
		i++;
	return lines[line].start + i + 1;
}

int TextXtraCastMember::getLineLocation(int number) {
	load();
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	return number < 1 ? 0 : lines[MIN<uint>(number, lines.size()) - 1].bottom;
}

int TextXtraCastMember::getLineAt(int y) {
	load();
	Common::Array<const Graphics::Font *> fonts;
	const Common::Array<TextXtra::Line> lines = getLines(fonts, false);
	uint line = 0;
	while (line + 1 < lines.size() && lines[line].bottom < y)
		line++;
	return line + 1;
}

uint TextXtraCastMember::findStyle(uint position) const {
	uint i = 0;
	while (i + 1 < _styles.size() && _styles[i + 1].start <= position)
		i++;
	return i;
}

int TextXtraCastMember::findLink(uint position) const {
	for (uint i = 0; i < _links.size(); i++)
		if (_links[i].start <= position && position < _links[i].end)
			return i;
	return -1;
}

TextXtra::StyleRun TextXtraCastMember::getDrawnStyle(uint position) const {
	TextXtra::StyleRun style = _styles[findStyle(position)];
	const int link = _settings[TextXtra::kHypertextStyles] ? findLink(position) : -1;
	if (link >= 0) {
		const int state = _links[link].state;
		style.slant |= Graphics::kMacFontUnderline;
		style.color[0] = state == TextXtra::kLinkNormal ? 0 : 0xe0e0;
		style.color[1] = 0;
		style.color[2] = state == TextXtra::kLinkActive ? 0 : 0xe0e0;
	}
	return style;
}

int TextXtraCastMember::getLinkAt(const Common::Point &location) {
	return findLink(getCharAt(location) - 1);
}

void TextXtraCastMember::setLinkState(int link, int state) {
	if (link >= 0 && link < (int)_links.size() && _links[link].state != state) {
		_links[link].state = state;
		setModified(true);
	}
}

int TextXtraCastMember::getPartAt(const Common::Point &location, PointPart part) {
	if (part == kPointHyperlink)
		return getLinkAt(location) >= 0;
	const int position = getCharAt(location);
	if (part == kPointChar)
		return position;

	int result = part != kPointWord;
	for (int i = 0; i < MIN<int>(position, _text.size()); i++) {
		if (part == kPointWord)
			result += !Common::isSpace(_text[i]) && (!i || Common::isSpace(_text[i - 1]));
		else if (i + 1 < position)
			result += part == kPointItem ? _text[i] == (uint32)g_lingo->_itemDelimiter : TextXtra::isLineBreak(_text[i]);
	}
	return result;
}

void TextXtra::clickHyperlink(uint16 spriteId, const Common::Point &location, bool isDown) {
	Channel *channel = spriteId ? g_director->getCurrentMovie()->getScore()->getChannelById(spriteId) : nullptr;
	TextXtraCastMember *member = channel ? dynamic_cast<TextXtraCastMember *>(channel->_sprite->_cast) : nullptr;
	if (!member || member->_links.empty())
		return;

	const Common::Rect bbox = channel->getBbox();
	const int link = bbox.contains(location) ? member->getLinkAt(location - Common::Point(bbox.left, bbox.top)) : -1;
	if (isDown) {
		member->_pressedLink = link;
		member->setLinkState(link, kLinkActive);
		return;
	}

	const int pressed = member->_pressedLink;
	member->_pressedLink = -1;
	member->setLinkState(pressed, kLinkNormal);
	if (link < 0 || link != pressed)
		return;

	Datum range;
	range.type = ARRAY;
	range.u.farr = new FArray;
	range.u.farr->arr.push_back((int)member->_links[link].start + 1);
	range.u.farr->arr.push_back((int)member->_links[link].end);
	g_lingo->push((int)spriteId);
	g_lingo->push(makeSymbol("hyperlinkClicked"));
	g_lingo->push(member->_links[link].data);
	g_lingo->push(range);
	g_lingo->push(0);	// Without a result
	LB::b_sendSprite(4);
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

	// Text at the start or end of a link does not belong to it
	Common::Array<TextXtra::Link> links;
	for (auto link : _links) {
		if (link.start >= start)
			link.start = MAX(link.start, end) - end + start + text.size();
		if (link.end > end)
			link.end = link.end - end + start + text.size();
		else if (link.end > start)
			link.end = start;
		if (link.start < link.end)
			links.push_back(link);
	}
	_links = links;
	_pressedLink = -1;

	// The format of a paragraph is that of its first character
	const uint first = getParagraph(start), last = getParagraph(end);
	const bool isAtStart = !start || TextXtra::isLineBreak(_text[start - 1]);
	const TextXtra::ParagraphStyle format = _paragraphs[first], nextFormat = _paragraphs[last];
	Common::Array<TextXtra::ParagraphStyle> paragraphs;
	for (uint i = 0; i < first; i++)
		paragraphs.push_back(_paragraphs[i]);
	paragraphs.push_back(isAtStart && text.empty() ? nextFormat : format);
	for (uint i = 0; i < text.size(); i++)
		if (TextXtra::isLineBreak(text[i]))
			paragraphs.push_back(i + 1 == text.size() && end < _text.size() ? nextFormat : format);
	for (uint i = last + 1; i < _paragraphs.size(); i++)
		paragraphs.push_back(_paragraphs[i]);
	_paragraphs = paragraphs;

	_text = _text.substr(0, start) + text + _text.substr(end);
	mergeStyles();
	setTextModified();
}

void TextXtraCastMember::mergeStyles() {
	for (uint i = _styles.size() - 1; i > 0; i--)
		if (_styles[i].isSame(_styles[i - 1]))
			_styles.remove_at(i);
}

static int TextXtra::ParagraphStyle::*findParagraphNumber(const Common::String &propName) {
	static const struct {
		const char *name;
		int TextXtra::ParagraphStyle::*value;
	} numbers[] = {
		{ "topSpacing", &TextXtra::ParagraphStyle::topSpacing },
		{ "bottomSpacing", &TextXtra::ParagraphStyle::bottomSpacing },
		{ "firstIndent", &TextXtra::ParagraphStyle::firstIndent },
		{ "leftIndent", &TextXtra::ParagraphStyle::leftIndent },
		{ "rightIndent", &TextXtra::ParagraphStyle::rightIndent },
		{ "fixedLineSpace", &TextXtra::ParagraphStyle::lineHeight }
	};
	for (auto &it : numbers)
		if (propName.equalsIgnoreCase(it.name))
			return it.value;
	return nullptr;
}

static const char *const linkStateNames[] = { "normal", "Active", "Visited" };

static const char *const tabTypeNames[] = { "none", "left", "center", "right", "Decimal" };

static bool parseTabs(const Datum &value, Common::Array<TextXtra::Tab> &tabs) {
	if (value.type != ARRAY)
		return false;
	for (auto &it : value.u.farr->arr) {
		if (it.type != PARRAY)
			return false;
		TextXtra::Tab tab;
		for (auto &cell : it.u.parr->arr) {
			const Common::String name = cell.p.asString();
			if (name.equalsIgnoreCase("position") && cell.v.isNumeric())
				tab.position = cell.v.asInt();
			for (int i = 1; i < ARRAYSIZE(tabTypeNames); i++)
				if (name.equalsIgnoreCase("type") && cell.v.type == SYMBOL && cell.v.u.s->equalsIgnoreCase(tabTypeNames[i]))
					tab.type = i;
		}
		tabs.push_back(tab);
	}
	return true;
}

static Datum getTabs(const Common::Array<TextXtra::Tab> &tabs) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;
	for (auto &tab : tabs) {
		Datum item;
		item.type = PARRAY;
		item.u.parr = new PArray;
		item.u.parr->arr.push_back(PCell(makeSymbol("type"), makeSymbol(tabTypeNames[tab.type < ARRAYSIZE(tabTypeNames) ? tab.type : 0])));
		item.u.parr->arr.push_back(PCell(makeSymbol("position"), Datum(tab.position)));
		result.u.farr->arr.push_back(item);
	}
	return result;
}

// shortcut: editable, autoTab, scrollTop, centerRegPoint, preRender and
// saveBitmap are only stored
static const struct {
	const char *name;
	int setting;
	int minimum, maximum;
} settingNames[] = {
	{ "editable",			TextXtra::kEditable,			0, 1 },
	{ "autoTab",			TextXtra::kAutoTab,				0, 1 },
	{ "scrollTop",			TextXtra::kScrollTop,			-0x8000, 0x7fff },
	{ "antiAlias",			TextXtra::kAntiAlias,			0, 1 },
	{ "antiAliasThreshold",	TextXtra::kAntiAliasThreshold,	0, 1000 },
	{ "kerning",			TextXtra::kKerning,				0, 1 },
	{ "kerningThreshold",	TextXtra::kKerningThreshold,	0, 1000 },
	{ "useHypertextStyles",	TextXtra::kHypertextStyles,		0, 1 },
	{ "centerRegPoint",		TextXtra::kCenterRegPoint,		0, 1 },
	{ "saveBitmap",			TextXtra::kSaveBitmap,			0, 1 }
};

static int findSetting(const Common::String &propName) {
	for (int i = 0; i < ARRAYSIZE(settingNames); i++)
		if (propName.equalsIgnoreCase(settingNames[i].name))
			return i;
	return -1;
}

static const char *const preRenderNames[] = { "none", "CopyInk", "OtherInk" };

bool TextXtraCastMember::isStyleProp(const Common::String &propName) {
	for (const char *name : { "font", "fontSize", "fontStyle", "color", "charSpacing", "alignment", "tabs", "tabCount", "hyperlink", "hyperlinkRange", "hyperlinkState" })
		if (propName.equalsIgnoreCase(name))
			return true;
	return findParagraphNumber(propName);
}

Datum TextXtraCastMember::getStyleProp(uint start, uint end, const Common::String &propName) const {
	const TextXtra::StyleRun &style = _styles[findStyle(start)];
	if (propName.equalsIgnoreCase("font"))
		return style.font;
	if (propName.equalsIgnoreCase("fontSize"))
		return style.size;
	if (propName.equalsIgnoreCase("fontStyle"))
		return getStyleNames(style.slant);
	if (propName.equalsIgnoreCase("color"))
		return Datum(new ColorObject(style.color[0] >> 8, style.color[1] >> 8, style.color[2] >> 8));
	if (propName.equalsIgnoreCase("charSpacing"))
		return style.charSpacing;

	const int link = findLink(start);
	if (propName.equalsIgnoreCase("hyperlink"))
		return link < 0 ? Common::String() : _links[link].data;
	if (propName.equalsIgnoreCase("hyperlinkState"))
		return makeSymbol(linkStateNames[link < 0 ? 0 : _links[link].state]);
	if (propName.equalsIgnoreCase("hyperlinkRange")) {
		Datum range;
		range.type = ARRAY;
		range.u.farr = new FArray;
		range.u.farr->arr.push_back(link < 0 ? 0 : (int)_links[link].start + 1);
		range.u.farr->arr.push_back(link < 0 ? 0 : (int)_links[link].end);
		return range;
	}

	const uint paragraph = getParagraph(start);
	const TextXtra::ParagraphStyle &format = _paragraphs[paragraph];
	if (propName.equalsIgnoreCase("alignment"))
		return makeSymbol(alignmentNames[format.alignment]);
	if (propName.equalsIgnoreCase("tabs"))
		return getTabs(format.tabs);
	if (propName.equalsIgnoreCase("tabCount"))
		return (int)format.tabs.size();
	if (int TextXtra::ParagraphStyle::*number = findParagraphNumber(propName)) {
		// Only this one tells that the paragraphs are different
		for (uint i = paragraph + 1; end > start && number == &TextXtra::ParagraphStyle::lineHeight && i <= getParagraph(end - 1); i++)
			if (_paragraphs[i].lineHeight != format.lineHeight)
				return 0;
		return format.*number;
	}
	g_lingo->lingoError("Property not found");
	return Datum();
}

void TextXtraCastMember::setStyleProp(uint start, uint end, const Common::String &propName, const Datum &value) {
	end = MIN<uint>(end, _text.size());
	const bool isWhole = !start && end == _text.size();
	if (start >= end && !isWhole)
		return;

	if (propName.equalsIgnoreCase("hyperlink") && value.type == STRING) {
		// It replaces all links it touches, also outside of the part
		TextXtra::Link link = { start, end, value.asString(), TextXtra::kLinkNormal };
		Common::Array<TextXtra::Link> links;
		uint index = 0;
		for (auto &it : _links) {
			if (it.end <= start || it.start >= end) {
				links.push_back(it);
				index += it.end <= start;
			} else {
				link.start = MIN(link.start, it.start);
				link.end = MAX(link.end, it.end);
			}
		}
		if (!link.data.empty() && link.start < link.end)
			links.insert_at(index, link);
		_links = links;
		_pressedLink = -1;
		setTextModified();
		return;
	}
	if (propName.equalsIgnoreCase("hyperlinkState") && value.type == SYMBOL) {
		int state = 0;
		for (int i = 0; i < ARRAYSIZE(linkStateNames); i++)
			if (value.u.s->equalsIgnoreCase(linkStateNames[i]))
				state = i;
		for (uint i = 0; i < _links.size(); i++)
			if (_links[i].end > start && _links[i].start < end)
				setLinkState(i, state);
		return;
	}

	const int number = value.isNumeric() ? (int)floor(value.asFloat() + 0.5) : 0;
	TextXtra::ParagraphStyle format;
	int TextXtra::ParagraphStyle::*field = value.isNumeric() ? findParagraphNumber(propName) : nullptr;
	const bool isAlignment = propName.equalsIgnoreCase("alignment") && value.type == SYMBOL;
	const bool isTabs = propName.equalsIgnoreCase("tabs") && parseTabs(value, format.tabs);
	if (field || isAlignment || isTabs) {
		for (int i = 0; isAlignment && i < ARRAYSIZE(alignmentNames); i++)
			if (value.u.s->equalsIgnoreCase(alignmentNames[i]))
				format.alignment = i;
		const bool isPositive = field == &TextXtra::ParagraphStyle::leftIndent || field == &TextXtra::ParagraphStyle::rightIndent || field == &TextXtra::ParagraphStyle::lineHeight;
		for (uint i = getParagraph(start); i <= getParagraph(isWhole ? end : end - 1); i++) {
			if (field)
				_paragraphs[i].*field = isPositive ? MAX(number, 0) : number;
			else if (isAlignment)
				_paragraphs[i].alignment = format.alignment;
			else
				_paragraphs[i].tabs = format.tabs;
		}
		setTextModified();
		return;
	}

	TextXtra::StyleRun style;
	const bool isFont = propName.equalsIgnoreCase("font") && value.type == STRING, isSize = propName.equalsIgnoreCase("fontSize") && value.isNumeric();
	const bool isStyle = propName.equalsIgnoreCase("fontStyle") && value.type == ARRAY, isColor = propName.equalsIgnoreCase("color") && LingoValues::toColor(value);
	const bool isSpacing = propName.equalsIgnoreCase("charSpacing") && value.isNumeric();
	if (isStyle) {
		style.slant = parseStyleNames(*value.u.farr);
	} else if (isColor) {
		byte rgb[3];
		LingoValues::toColor(value)->getRGB(rgb[0], rgb[1], rgb[2]);
		for (int i = 0; i < 3; i++)
			style.color[i] = rgb[i] * 0x101;
	} else if (!isFont && !isSize && !isSpacing) {
		g_lingo->lingoError("Property not found");
		return;
	}

	const uint first = splitStyle(start), last = end < _text.size() ? splitStyle(end) : _styles.size();
	for (uint i = first; i < last; i++) {
		if (isFont)
			_styles[i].font = value.asString();
		else if (isSize)
			_styles[i].size = number;
		else if (isSpacing)
			_styles[i].charSpacing = number;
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
	if (_settings[TextXtra::kBoxType] == TextXtra::kBoxAdjust)
		_initialRect.setHeight(MIN(getTextHeight(), 0x7fff));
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
	Common::Array<W3DGlyph> result;
	for (auto &line : lines) {
		for (uint i = line.start; i < line.end; i++) {
			W3DGlyph glyph;
			const TextXtra::StyleRun &style = _styles[findStyle(i)];
			const Common::u32char_type_t c = getDrawnChar(_text[i], style);
			glyph.position = Math::Vector2d(line.positions[i - line.start], lines.back().bottom - line.baseline3D - getBaselineShift(style));
			if (c >= ' ' && !fonts[i]->getGlyphOutline(c, glyph.outline))
				warning("TextXtraCastMember::getGlyphs(): No outline for character %d", _text[i]);
			result.push_back(glyph);
		}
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
	return propName.equalsIgnoreCase("boxType") || propName.equalsIgnoreCase("pageHeight") || isStyleProp(propName) || findSetting(propName) >= 0 || propName.equalsIgnoreCase("wordWrap") || propName.equalsIgnoreCase("preRender") || propName.equalsIgnoreCase("hyperlinks") ||
		propName.equalsIgnoreCase("bgColor") || propName.equalsIgnoreCase("html") || propName.equalsIgnoreCase("rtf") ||
		(g_director->getVersion() >= 800 && propName.equalsIgnoreCase("image")) || CastMember::hasProp(propName) ||
		(g_director->getVersion() >= 850 && propName.equalsIgnoreCase("displayMode"));
}

Datum TextXtraCastMember::getProp(const Common::String &propName) {
	if (isStyleProp(propName)) {
		load();
		return getStyleProp(0, _text.size(), propName);
	}
	if (propName.equalsIgnoreCase("hyperlinks")) {
		Datum result;
		result.type = ARRAY;
		result.u.farr = new FArray;
		for (auto &link : _links)
			result.u.farr->arr.push_back(getStyleProp(link.start, link.end, "hyperlinkRange"));
		return result;
	}
	if (propName.equalsIgnoreCase("html") || propName.equalsIgnoreCase("rtf")) {
		load();
		return propName.equalsIgnoreCase("html") ? TextXtra::writeHTML(getDocument()) : TextXtra::writeRTF(getDocument());
	}
	if (propName.equalsIgnoreCase("bgColor") && !_is3D) {
		load();
		return Datum(new ColorObject(_bgColor[0], _bgColor[1], _bgColor[2]));
	}
	const int setting = findSetting(propName);
	if (setting >= 0)
		return (int)_settings[settingNames[setting].setting];
	if (propName.equalsIgnoreCase("wordWrap"))
		return (int)_wordWrap;
	if (propName.equalsIgnoreCase("preRender"))
		return makeSymbol(preRenderNames[CLIP<int32>(_settings[TextXtra::kPreRender], 0, ARRAYSIZE(preRenderNames) - 1)]);
	if (propName.equalsIgnoreCase("boxType"))
		return makeSymbol(boxTypeNames[_settings[TextXtra::kBoxType]]);
	if (propName.equalsIgnoreCase("pageHeight")) {
		load();
		return Datum(_initialRect.height());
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
		const int height = _settings[TextXtra::kBoxType] == TextXtra::kBoxAdjust ? _initialRect.height() : getTextHeight();
		if (field == kTheHeight)
			d = height;
		else
			d = Datum(Common::Rect(_initialRect.width(), height));
		break;
	}
	case kTheTextAlign:
		load();
		d = getStyleProp(0, 0, "alignment");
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
		_links.clear();
		_pressedLink = -1;
		_paragraphs.resize(1);
		_paragraphs.resize(getParagraph(_text.size()) + 1, _paragraphs[0]);
		_loaded = true;
		break;
	case kTheTextAlign:
		if (d.type != SYMBOL) {
			g_lingo->lingoError("Symbol expected");
			return;
		}
		load();
		setStyleProp(0, _text.size(), "alignment", d);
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
		if (_settings[TextXtra::kBoxType] == TextXtra::kBoxAdjust)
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
	if (propName.equalsIgnoreCase("pageHeight") || propName.equalsIgnoreCase("hyperlinks")) {
		g_lingo->lingoError("Cannot set this property");
		return;
	}
	if (propName.equalsIgnoreCase("bgColor") && LingoValues::toColor(value)) {
		load();
		LingoValues::toColor(value)->getRGB(_bgColor[0], _bgColor[1], _bgColor[2]);
#ifdef USE_DIRECTOR_3D
		if (_member3D)
			_member3D->setProp(propName, value);
#endif
		setModified(true);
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

	if (isStyleProp(propName) && !propName.equalsIgnoreCase("color")) {
		load();
		setStyleProp(0, _text.size(), propName, value);
		return;
	}

	const bool isHTML = propName.equalsIgnoreCase("html");
	if (isHTML || propName.equalsIgnoreCase("rtf")) {
		if (value.type != STRING) {
			g_lingo->lingoError("String expected");
			return;
		}
		load();
		TextXtra::Document document;
		const Common::U32String text(value.asString(), Common::kUtf8);
		if (isHTML)
			TextXtra::readHTML(text, document);
		else
			TextXtra::readRTF(text, document);
		setDocument(document);
		setTextModified();
		return;
	}
	const int setting = findSetting(propName);
	const bool isPreRender = propName.equalsIgnoreCase("preRender");
	if (isPreRender ? value.type != SYMBOL : (setting >= 0 || propName.equalsIgnoreCase("wordWrap")) && !value.isNumeric()) {
		g_lingo->lingoError(isPreRender ? "Symbol expected" : "Integer expected");
		return;
	}
	if (setting >= 0) {
		load();
		_settings[settingNames[setting].setting] = CLIP((int)floor(value.asFloat() + 0.5), settingNames[setting].minimum, settingNames[setting].maximum);
	} else if (propName.equalsIgnoreCase("wordWrap")) {
		load();
		_wordWrap = value.asInt() != 0;
	} else if (isPreRender) {
		_settings[TextXtra::kPreRender] = 0;
		for (int i = 0; i < ARRAYSIZE(preRenderNames); i++)
			if (value.u.s->equalsIgnoreCase(preRenderNames[i]))
				_settings[TextXtra::kPreRender] = i;
		return;
	} else if (propName.equalsIgnoreCase("boxType")) {
		load();
		int boxType = 0;
		while (boxType < ARRAYSIZE(boxTypeNames) && !(value.type == SYMBOL && value.u.s->equalsIgnoreCase(boxTypeNames[boxType])))
			boxType++;
		if (boxType == ARRAYSIZE(boxTypeNames)) {
			g_lingo->lingoError("Invalid parameter");
			return;
		}
		_settings[TextXtra::kBoxType] = boxType == TextXtra::kBoxScroll && _is3D ? (int)TextXtra::kBoxFixed : boxType;	// See start3D()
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

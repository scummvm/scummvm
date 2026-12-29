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
 */

#include "common/archive.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/compression/unzip.h"
#include "common/macresman.h"
#include "common/tokenizer.h"
#include "graphics/fonts/bdf.h"
#include "graphics/fonts/macfont.h"
#include "graphics/fonts/winfont.h"
#include "graphics/fonts/ttf.h"

#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/macfontmanager.h"

namespace Graphics {

// Source: Apple IIGS Technical Note #41, "Font Family Numbers"
// https://web.archive.org/web/20221006211144/www.1000bit.it/support/manuali/apple/technotes/iigs/tn.iigs.041.html
static const struct FontProto {
	int id;
	Common::Language lang;
	Common::CodePage encoding;
	const char *name;
} defaultFonts[] = {
	{ kMacFontNewYork,		Common::UNK_LANG,	Common::kMacRoman,	"New York" },
	{ kMacFontGeneva,		Common::UNK_LANG,	Common::kMacRoman,	"Geneva" },
	{ kMacFontMonaco,		Common::UNK_LANG,	Common::kMacRoman,	"Monaco" },
	{ kMacFontVenice,		Common::UNK_LANG,	Common::kMacRoman,	"Venice" },
	{ kMacFontLondon,		Common::UNK_LANG,	Common::kMacRoman,	"London" },
	{ kMacFontAthens,		Common::UNK_LANG,	Common::kMacRoman,	"Athens" },
	{ kMacFontSanFrancisco,		Common::UNK_LANG,	Common::kMacRoman,	"San Francisco" },
	{ kMacFontToronto,		Common::UNK_LANG,	Common::kMacRoman,	"Toronto" },
	{ kMacFontCairo,		Common::UNK_LANG,	Common::kMacRoman,	"Cairo" },
	{ kMacFontLosAngeles,		Common::UNK_LANG,	Common::kMacRoman,	"Los Angeles" },
	{ kMacFontZapfDingbats,		Common::UNK_LANG,	Common::kMacRoman,	"Zapf Dingbats" },
	{ kMacFontBookman,		Common::UNK_LANG,	Common::kMacRoman,	"Bookman" },
	{ kMacFontHelveticaNarrow,	Common::UNK_LANG,	Common::kMacRoman,	"Helvetica Narrow" },
	{ kMacFontPalatino,		Common::UNK_LANG,	Common::kMacRoman,	"Palatino" },
	{ kMacFontZapfChancery,		Common::UNK_LANG,	Common::kMacRoman,	"Zapf Chancery" },
	{ kMacFontTimes,		Common::UNK_LANG,	Common::kMacRoman,	"Times" },
	{ kMacFontHelvetica,		Common::UNK_LANG,	Common::kMacRoman,	"Helvetica" },
	{ kMacFontCourier,		Common::UNK_LANG,	Common::kMacRoman,	"Courier" },
	{ kMacFontSymbol,		Common::UNK_LANG,	Common::kMacRoman,	"Symbol" },
	{ kMacFontTaliesin,		Common::UNK_LANG,	Common::kMacRoman,	"Taliesin" }, // mobile?
	{ kMacFontAvantGarde,		Common::UNK_LANG,	Common::kMacRoman,	"Avant Garde" },
	{ kMacFontNewCenturySchoolbook,	Common::UNK_LANG,	Common::kMacRoman,	"New Century Schoolbook" },
	{ kMacFontChicago,		Common::UNK_LANG,	Common::kMacRoman,	"Chicago" },

	// Japanese (names are Shift JIS encoded)
	{ kMacFontOsaka,		Common::JA_JPN,		Common::kUtf8,		"Osaka" },
	{ kMacFontOsakaMono,		Common::JA_JPN,		Common::kUtf8,		"Osaka\x81\x7C\x93\x99\x95\x9D" },

	{ kMacFontNonStandard,		Common::UNK_LANG,	Common::kCodePageInvalid,	NULL }
};

struct AliasProto {
	int id;
	int aliasForId;
	const char *name;
};

static const AliasProto defaultAliases[] = {
	// English names for Japanese fonts
	{ kMacFontOsakaMono,		kMacFontOsakaMono,	"OsakaMono" },

	// Missing Japanese fonts
	// These technically should be separate fonts, not just aliases for Osaka.
	// However, we don't have a free source for these right now.
	{ kMacFontBookMinchoM,		kMacFontOsaka,		"\x96\x7B\x96\xBE\x92\xA9\x81\x7C\x82\x6C" }, // Book Mincho - M
	{ kMacFontMonoGothic,		kMacFontOsakaMono,	"\x93\x99\x95\x9D\x83\x53\x83\x56\x83\x62\x83\x4E" }, // Mono Gothic
	{ kMacFontMonoMing,		kMacFontOsakaMono,	"\x93\x99\x95\x9D\x96\xBE\x92\xA9" }, // Mono Ming
	{ kMacFontMediumGothic,		kMacFontOsaka,		"\x92\x86\x83\x53\x83\x56\x83\x62\x83\x4E\x91\xCC" }, // Medium Gothic
	{ kMacFontMing,			kMacFontOsaka,		"\x8D\xD7\x96\xBE\x92\xA9\x91\xCC" }, // Ming
	{ kMacFontHeiseiMincho,		kMacFontOsaka,		"\x95\xBD\x90\xAC\x96\xBE\x92\xA9" }, // Heisei Mincho
	{ kMacFontHeiseiKakuGothic,	kMacFontOsaka,		"\x95\xBD\x90\xAC\x8A\x70\x83\x53\x83\x56\x83\x62\x83\x4E" }, // Heisei Kaku Gothic

	{ kMacFontNonStandard,		kMacFontNonStandard,	NULL }
};

static const AliasProto latinModeAliases[] = {
	{ kMacFontSystem,		kMacFontChicago,	"System" },
	{ kMacFontApplication,		kMacFontGeneva,		"Application" },

	{ kMacFontNonStandard,		kMacFontNonStandard,	NULL }
};

static const AliasProto japaneseModeAliases[] = {
	{ kMacFontSystem,		kMacFontOsaka,		"System" },
	{ kMacFontApplication,		kMacFontOsaka,		"Application" },

	{ kMacFontNonStandard,		kMacFontNonStandard,	NULL }
};

struct WindowsFontProto {
	const char *name;
	const char *file;       // Name of the bitmap font or beginning of the TrueType fonts, from Windows
	const char *substitute; // The same for the font in fonts.dat, or nullptr if there is none like it
};

static const WindowsFontProto windowsFonts[] = {
	{ "Arial",		"arial",	"LiberationSans" },
	{ "Courier",		"coure.fon",	"courier.fon" },
	{ "Courier New",	"cour",		"LiberationMono" },
	{ "Fixedsys",		"vgafix.fon",	"fixedsys.fon" },
	{ "MS Sans Serif",	"sserife.fon",	"ms_sans_serif.fon" },
	{ "MS Serif",		"serife.fon",	"LiberationSerif" },
	{ "Small Fonts",	"smalle.fon",	"small_fonts.fon" },
	{ "Symbol",		"symbol",	nullptr },
	{ "System",		"vgasys.fon",	"system.fon" },
	{ "Terminal",		"dosapp.fon",	"fixedsys.fon" },
	{ "Times New Roman",	"times",	"LiberationSerif" },
	{ "Webdings",		"webdings",	nullptr },
	{ "Wingdings",		"wingding",	nullptr },
	// Other names in WIN.INI
	{ "Helv",		"sserife.fon",	"ms_sans_serif.fon" },
	{ "Helvetica",		"arial",	"LiberationSans" },
	{ "Times",		"times",	"LiberationSerif" },
	{ "Tms Rmn",		"serife.fon",	"LiberationSerif" },
	{ nullptr,		nullptr,	nullptr }
};

// A family like "Geneva Bold" is not the bold style of "Geneva", only "-Regular" means nothing
static Common::String cleanFontName(const Common::String &fontname) {
	Common::String f = fontname;
	const size_t pos = f.find("-Regular");
	if (pos != Common::String::npos)
		f = f.substr(0, pos);
	f.trim();

	return f;
}

MacFontManager::MacFontManager(uint32 mode, Common::Language language) : _mode(mode),
	_language(language), _japaneseFontsLoaded(false) {
	for (const FontProto *font = defaultFonts; font->name; font++) {
		if (!_fontInfo.contains(font->id)) {
			FontInfo *info = new FontInfo;
			info->lang = font->lang;
			info->encoding = font->encoding;
			info->name = font->name;
			_fontInfo[font->id] = info;
		}
		if (!_fontIds.contains(font->name)) {
			_fontIds[font->name] = font->id;
		}
	}
	for (const AliasProto *alias = defaultAliases; alias->name; alias++) {
		if (!_fontInfo.contains(alias->id)) {
			FontInfo *info = new FontInfo;
			info->aliasForId = alias->aliasForId;
			info->name = alias->name;
			_fontInfo[alias->id] = info;
		}
		if (!_fontIds.contains(alias->name)) {
			_fontIds[alias->name] = alias->id;
		}
	}
	setLocalizedFonts();

	if (_mode & MacGUIConstants::kWMModeForceBuiltinFonts) {
		_builtInFonts = true;
	} else {
		loadFonts();
	}
}

MacFontManager::~MacFontManager() {
	for (auto &it: _fontInfo)
		delete it._value;
	for (auto &it: _uniFontRegistry)
		delete it._value;
	for (auto &it: _ttfData)
		delete it._value;
	for (auto &it: _fontRegistry)
		delete it._value;
	for (auto &it: _winFontRegistry)
		delete it._value;
	for (auto &it: _fontFamilies)
		delete it;
}

void MacFontManager::setLocalizedFonts() {
	const AliasProto *aliases = latinModeAliases;
	if (_language == Common::JA_JPN) {
		aliases = japaneseModeAliases;
		loadJapaneseFonts();
	}
	for (const AliasProto *alias = aliases; alias->name; alias++) {
		if (_fontInfo.contains(alias->id)) {
			// Overwrite the font info that's already registered in case
			// we're switching languages or something.
			delete _fontInfo[alias->id];
		}
		FontInfo *info = new FontInfo;
		info->aliasForId = alias->aliasForId;
		info->name = alias->name;
		_fontInfo[alias->id] = info;
		_fontIds[alias->name] = alias->id;
	}
}

void MacFontManager::loadFontsBDF() {
	Common::Archive *dat;

	dat = Common::makeZipArchive("classicmacfonts.dat");

	if (!dat) {
		warning("Could not find classicmacfonts.dat. Falling back to built-in fonts");
		_builtInFonts = true;

		return;
	}

	Common::ArchiveMemberList list;
	dat->listMembers(list);

	for (auto &archive : list) {
		Common::SeekableReadStream *stream = dat->createReadStreamForMember(archive->getPathInArchive());

		Graphics::BdfFont *font = Graphics::BdfFont::loadFont(*stream);

		delete stream;

		Common::String fontName;
		MacFont *macfont;

		if (font->getFamilyName() && *font->getFamilyName()) {
			fontName = Common::String::format("%s-%s-%d", font->getFamilyName(), font->getFontSlant(), font->getFontSize());

			macfont = new MacFont(_fontIds.getValOrDefault(font->getFamilyName(), kMacFontNonStandard), font->getFontSize(), parseFontSlant(font->getFontSlant()));
		} else { // Get it from the file name
			fontName = archive->getName();

			// Trim the .bdf extension
			for (int i = fontName.size() - 1; i >= 0; --i) {
				if (fontName[i] == '.') {
					while ((uint)i < fontName.size()) {
						fontName.deleteLastChar();
					}
					break;
				}
			}

			macfont = new MacFont(kMacFontNonStandard);
			macfont->setName(fontName);
		}

		FontMan.assignFontToName(fontName, font);
		//macfont->setFont(font);
		_fontRegistry.setVal(fontName, macfont);

		debugC(5, kDebugLevelMacGUI, " %s", fontName.c_str());
	}

	_builtInFonts = false;

	delete dat;
}

void MacFontManager::loadFonts() {
	Common::Archive *dat;

	dat = Common::makeZipArchive("classicmacfonts.dat");

	if (!dat) {
		warning("Could not find classicmacfonts.dat. Falling back to built-in fonts");
		_builtInFonts = true;

		return;
	}

	Common::ArchiveMemberList list;
	dat->listMembers(list);

	for (auto &archive : list) {
		Common::SeekableReadStream *stream = dat->createReadStreamForMember(archive->getPathInArchive());

		loadFonts(stream);
	}

	// Not in the archive, but the user can have a copy of it
	loadFonts(Common::Path("Zapf Dingbats"));

	_builtInFonts = false;

	delete dat;
}

void MacFontManager::loadJapaneseFonts() {
	if (_japaneseFontsLoaded)
		return;
	// Also when they or FreeType are missing, not to look for them with each text
	_japaneseFontsLoaded = true;

#ifdef USE_FREETYPE2
	Common::Archive *dat;

	dat = Common::makeZipArchive("japanesemacfonts.dat");

	if (!dat) {
		warning("Could not find japanesemacfonts.dat");
		return;
	}

	Common::ArchiveMemberList list;
	dat->listMembers(list);

	for (auto &archive : list) {
		Common::SeekableReadStream *stream = dat->createReadStreamForMember(archive->getPathInArchive());
		Common::String fontName = archive->getName();

		// Trim the .ttf extension
		for (int i = fontName.size() - 1; i >= 0; --i) {
			if (fontName[i] == '.') {
				while ((uint)i < fontName.size()) {
					fontName.deleteLastChar();
				}
				break;
			}
		}

		_ttfData[fontName + "-0-0"] = stream;
	}

	delete dat;
#else
	warning("Japanese fonts require FreeType");
#endif
}

void MacFontManager::loadFonts(Common::SeekableReadStream *stream) {
	Common::MacResManager fontFile;

	if (!fontFile.loadFromMacBinary(stream))
		return;

	loadFonts(&fontFile);
}

void MacFontManager::loadFonts(const Common::Path &fileName) {
	Common::MacResManager fontFile;

	if (!fontFile.open(fileName))
		return;

	loadFonts(&fontFile);
}

void MacFontManager::loadMacFont(Common::MacResManager *fontFile, const Common::String &family, Common::SeekableReadStream *fond) {
	Common::String familyName = cleanFontName(family);

	Graphics::MacFontFamily *fontFamily = new MacFontFamily(familyName);
	fontFamily->load(*fond);

	Common::Array<Graphics::MacFontFamily::AsscEntry> *assoc = fontFamily->getAssocTable();

	bool fontFamilyUsed = false;

	for (uint i = 0; i < assoc->size(); i++) {
		debugC(5, kDebugLevelMacGUI, "size: %d style: %d id: %d", (*assoc)[i]._fontSize, (*assoc)[i]._fontStyle,
								(*assoc)[i]._fontID);

		Common::SeekableReadStream *fontstream;
		MacFont *macfont;
		Graphics::MacFONTFont *font;

		fontstream = fontFile->getResource(MKTAG('N', 'F', 'N', 'T'), (*assoc)[i]._fontID);

		if (!fontstream)
			fontstream = fontFile->getResource(MKTAG('F', 'O', 'N', 'T'), (*assoc)[i]._fontID);

#ifdef USE_FREETYPE2
		if (!fontstream) {
			// The sfnt resource should be just a copy of a TTF
			fontstream = fontFile->getResource(MKTAG('s', 'f', 'n', 't'), (*assoc)[i]._fontID);
			Common::String fontName = Common::String::format("%s-%d-0", familyName.c_str(), (*assoc)[i]._fontStyle);
			_ttfData[fontName] = fontstream;
			continue;
		}
#endif

		if (!fontstream) {
			if ((*assoc)[i]._fontSize == 0) {
				warning("MacFontManager: Detected possible TrueType FontID %d, but no TrueType support detected", (*assoc)[i]._fontID);
			} else {
				warning("MacFontManager: Unknown FontId: %d", (*assoc)[i]._fontID);
			}
			continue;
		}

		fontFamilyUsed = true;

		font = new Graphics::MacFONTFont;
		font->loadFont(*fontstream, fontFamily, (*assoc)[i]._fontSize, (*assoc)[i]._fontStyle);

		delete fontstream;

		Common::String name = fontFamily->getName();

		if (!_fontIds.contains(name)) {
			int id = fontFamily->getFontFamilyId();

			FontInfo *info = new FontInfo;
			info->name = fontFamily->getName();
			if (id >= 0x4000) {
				info->lang = Common::JA_JPN;
				info->encoding = Common::kWindows932;
			} else {
				info->encoding = Common::kMacRoman;
			}

			_fontIds[name] = id;
			_fontInfo[id] = info;
		}

		Common::String fontName = Common::String::format("%s-%d-%d", familyName.c_str(), (*assoc)[i]._fontStyle, (*assoc)[i]._fontSize);

		macfont = new MacFont(_fontIds.getValOrDefault(familyName, kMacFontNonStandard), (*assoc)[i]._fontSize, (*assoc)[i]._fontStyle);
		macfont->setName(fontName);

		FontMan.assignFontToName(fontName, font);
		macfont->setFont(font, false);
		if (_fontRegistry.contains(fontName)) {
			warning("MacFontManager: Overwriting font %s", fontName.c_str());
			delete _fontRegistry.getVal(fontName);
		}
		_fontRegistry.setVal(fontName, macfont);

		debugC(5, kDebugLevelMacGUI, " %s", fontName.c_str());
	}

	if (fontFamilyUsed)
		_fontFamilies.push_back(fontFamily);
	else
		delete fontFamily;
}

void MacFontManager::loadFonts(Common::MacResManager *fontFile) {
	Common::MacResIDArray fonts = fontFile->getResIDArray(MKTAG('F', 'O', 'N', 'D'));
	if (fonts.size() > 0) {
		for (auto &curFont : fonts) {
			Common::SeekableReadStream *fond = fontFile->getResource(MKTAG('F', 'O', 'N', 'D'), curFont);

			Common::String family = fontFile->getResName(MKTAG('F', 'O', 'N', 'D'), curFont);
			loadMacFont(fontFile, family, fond);
			delete fond;
		}
	}
}

void MacFontManager::loadWindowsFont(const Common::Path &fileName) {
	Graphics::WinFont *winFont = new Graphics::WinFont();
	bool isLoaded = winFont->loadFromFON(fileName);

	if (!isLoaded) {
		warning("MacFontManager::loadWindowsFont(): Windows Font data from file %s not loaded",
				fileName.toString(Common::Path::kNativeSeparator).c_str());
		delete winFont;
		return;
	}

	Common::String fontName = winFont->getName();
	_winFontRegistry.setVal(fontName, winFont);
	MacFont *font = new MacFont();
	Common::String fullName = Common::String::format("%s-%d-%d", fontName.c_str(), winFont->getStyle(), winFont->getFontSizeInPointsAtDPI(72));
	font->setName(fullName);
	font->setFont(winFont, false);
	_fontRegistry.setVal(font->getName(), font);

	debugC(1, kDebugLevelMacGUI, "MacFontManager::loadWindowsFont(): Loaded font %s", fullName.c_str());
}

const Font *MacFontManager::getFont(MacFont *macFont) {
	Common::String name;
	const Font *font = 0;

	debugC(2, kDebugLevelMacGUI, "MacFontManager::getFont(%s), id: %d", getFontName(macFont->getId(), macFont->getSize(), macFont->getSlant(), 0).c_str(), macFont->getId());

	int aliasForId = getFontAliasForId(macFont->getId());
	if (aliasForId > -1) {
		const FontInfo *info = _fontInfo[macFont->getId()];
		if (info->keepsName) {
			// The text keeps its font
			MacFont replacement(aliasForId, macFont->getSize(), macFont->getSlant());
			return getFont(&replacement);
		}

		macFont->setId(aliasForId);
	}

	printFontRegistry(3, kDebugLevelMacGUI);

#ifdef USE_FREETYPE2
	if (!_embeddedFonts.empty() && _fontInfo.contains(macFont->getId())) {
		font = getEmbeddedFont(_fontInfo[macFont->getId()]->name, macFont->getSize(), macFont->getSlant(), _ttfRenderMode);
		if (font)
			return font;
	}
#endif

	if (isWindowsFont(macFont->getId())) {
		font = getWindowsFont(_fontInfo[macFont->getId()]->windowsFont, macFont->getSize(), macFont->getSlant());
		if (font)
			return font;
	}

	if (!_builtInFonts) {
		Common::Language lang = getFontLanguage(macFont->getId());
		if (lang == Common::JA_JPN && !_japaneseFontsLoaded) {
			loadJapaneseFonts();
		}
	}

	if (macFont->getName().empty()) {
		name = getFontName(macFont->getId(), macFont->getSize(), macFont->getSlant());
		macFont->setName(name);
	}

	if (_fontRegistry.contains(macFont->getName()))
		return _fontRegistry[macFont->getName()]->getFont();

	if (!_fontRegistry.contains(macFont->getName())) {
		int id = macFont->getId();

		if (_fontInfo.contains(id) && _winFontRegistry.contains(_fontInfo.getVal(id)->name)) {
			font = _winFontRegistry.getVal(_fontInfo.getVal(id)->name);
			const Graphics::WinFont *winfont = (const Graphics::WinFont *)font;

			if (winfont->getFontSizeInPointsAtDPI(72) != macFont->getSize()) {
				Common::String fullFontName = Common::String::format("%s-%d-%d", winfont->getName().c_str(), winfont->getStyle(), macFont->getSize());

				if (_winFontRegistry.contains(fullFontName)) {
					font = _winFontRegistry.getVal(fullFontName);
				} else {
					// Generate a scaledFont
					Graphics::WinFont *scaledWinFont = WinFont::scaleFont(winfont, macFont->getSize());
					if (scaledWinFont) {
						debugC(1, kDebugLevelMacGUI, "MacFontManager::getFont(): Generated scaled winFont %s", fullFontName.c_str());

						// register font generated for reuse
						_winFontRegistry.setVal(fullFontName, scaledWinFont);

						font = scaledWinFont;
					}
				}
			}
		}
	}

	if (!font) {
		if (!_fontRegistry.contains(macFont->getName())) {
			// Let's try to generate name
			if (macFont->getSlant() != kMacFontRegular) {
				name = getFontName(macFont->getId(), macFont->getSize(), macFont->getSlant(), true);
				macFont->setName(name);
			}

			if (!_fontRegistry.contains(macFont->getName()))
				generateFontSubstitute(*macFont);
		}

		font = FontMan.getFontByName(macFont->getName());
	}

	if (!font) {
		debugC(1, kDebugLevelMacGUI, "Cannot load font '%s'", macFont->getName().c_str());

		font = FontMan.getFontByName(MacFont(kMacFontSystem, 12).getName());
	}

#ifdef USE_FREETYPE2
	if (!font && !(_mode & MacGUIConstants::kWMModeForceMacFonts)) {

		if (_uniFontRegistry.contains(macFont->getName()) && _uniFontRegistry[macFont->getName()]) {
			return _uniFontRegistry[macFont->getName()];
		}

		// If font is not present in the registry, try to load and store it
		int newId = macFont->getId();
		int newSlant = macFont->getSlant();
		int familyId = getFamilyId(newId, newSlant);

		if (_uniFontRegistry.contains(macFont->getName())) {
			// It is nullptr, meaning that we did not find this font earlier,
			// So skip through all of this and go directly to fallback (next code block)
		} else if ((_mode & kWMModeUnicode) &&
				(((!_fontInfo.contains(familyId))) || (_mode & kWMModeForceMacFontsInWin95))) {
			if (macFont->getSize() <= 0) {
				debugC(1, kDebugLevelMacGUI, "MacFontManager::getFont() - Font size <= 0!");
			}
			font = Graphics::loadTTFFontFromArchive("LiberationSans-Regular.ttf", macFont->getSize(), Graphics::kTTFSizeModeCharacter, 0, 0, _ttfRenderMode);
			_uniFontRegistry.setVal(macFont->getName(), font);
		} else if (_fontInfo.contains(familyId)) {
			font = Graphics::loadTTFFontFromArchive(_fontInfo[familyId]->name, macFont->getSize(), Graphics::kTTFSizeModeCharacter, 0, 0, _ttfRenderMode);

			// We may get nullptr from here, so storing it to avoid multiple tries
			_uniFontRegistry.setVal(macFont->getName(), font);
		} else {
			font = Graphics::loadTTFFontFromArchive("LiberationSans-Regular.ttf", macFont->getSize(), Graphics::kTTFSizeModeCharacter, 0, 0, _ttfRenderMode);
			_uniFontRegistry.setVal(macFont->getName(), font);
		}
	}
#endif

	// We found no font, so switching to a safe fallback
	if (!font) {
		font = macFont->getFallback();

		for (auto &it : _fontInfo) {
			if (it._value->name == macFont->getFallbackName()) {
				macFont->setId(it._key);
			}
		}
	}

	return font;
}

const Font *MacFontManager::getFont(MacFont macFont) {
	return getFont(&macFont);
}

int MacFontManager::parseFontSlant(Common::String slant) {
	slant.toUppercase();
	int slantVal = 0;

	if (slant == "I")
		slantVal |= kMacFontItalic;
	if (slant == "B")
		slantVal |= kMacFontBold;
	if (slant == "R")
		slantVal |= kMacFontRegular;

	return slantVal;
}

int MacFontManager::parseSlantFromName(const Common::String &name) {
	int slantVal = kMacFontRegular; // 0

	Common::StringArray tokens = Common::StringTokenizer(name, " ,").split();
	while (tokens.size()) {
		Common::String subName = tokens.back();
		tokens.pop_back();
		if (subName.equalsIgnoreCase("bold"))
			slantVal |= kMacFontBold;
		if (subName.equalsIgnoreCase("italic"))
			slantVal |= kMacFontItalic;
		if (subName.equalsIgnoreCase("underline"))
			slantVal |= kMacFontUnderline;
		if (subName.equalsIgnoreCase("shadow"))
			slantVal |= kMacFontShadow;
		if (subName.equalsIgnoreCase("outline"))
			slantVal |= kMacFontOutline;
		if (subName.equalsIgnoreCase("condense"))
			slantVal |= kMacFontCondense;
		if (subName.equalsIgnoreCase("extend"))
			slantVal |= kMacFontExtend;
		// If plain is specified at any point, zero out the flags
		if (subName.equalsIgnoreCase("plain"))
			slantVal = kMacFontRegular;
	}
	return slantVal;
}

Common::String MacFontManager::getNameFromSlant(int slantVal) {

	Common::StringArray tokens;
	if (slantVal == kMacFontRegular)
		return Common::String("plain");

	if (slantVal & kMacFontBold)
		tokens.push_back("bold");
	if (slantVal & kMacFontItalic)
		tokens.push_back("italic");
	if (slantVal & kMacFontUnderline)
		tokens.push_back("underline");
	if (slantVal & kMacFontShadow)
		tokens.push_back("shadow");
	if (slantVal & kMacFontOutline)
		tokens.push_back("outline");
	if (slantVal & kMacFontCondense)
		tokens.push_back("condense");
	if (slantVal & kMacFontOutline)
		tokens.push_back("extend");

	if (tokens.begin() == tokens.end())
		return *tokens.begin();

	Common::String result = *tokens.begin();
	for (auto it = tokens.begin() + 1; it != tokens.end(); it++) {
		result += ",";
		result += *it;
	}

	return result;
}

int MacFontManager::registerFontName(Common::String name, int preferredId) {
	// Don't register an empty font name, just return Geneva's ID.
	if (name.empty())
		return 1;

	if (_fontIds.contains(name))
		return _fontIds[name];

	debugC(1, kDebugLevelMacGUI, "MacFontManager::registerFontName('%s', %d)", toPrintable(name).c_str(), preferredId);

	int id;
	if (preferredId > -1 && !_fontInfo.contains(preferredId)) {
		id = preferredId;
	} else {
		// Preferred ID is already registered, find an unused one.
		id = 100;
		while (_fontInfo.contains(id))
			id++;
	}

	FontInfo *info = new FontInfo;
	info->name = name;
	if (preferredId >= 0x4000) {
		info->lang = Common::JA_JPN;
		info->encoding = Common::kWindows932; // default to Shift JIS
	} else {
		// A Windows font of the game has its own characters above 127
		info->encoding = _winFontRegistry.contains(name) ? Common::kWindows1252 : Common::kMacRoman;
	}
	_fontInfo[id] = info;
	_fontIds[name] = id;
	return id;
}

static const WindowsFontProto *findWindowsFont(const Common::String &name) {
	for (const WindowsFontProto *proto = windowsFonts; proto->name; proto++)
		if (name.equalsIgnoreCase(proto->name))
			return proto;
	return nullptr;
}

int MacFontManager::registerWindowsFont(const Common::String &name, const Common::String &unknownFont) {
	const WindowsFontProto *proto = findWindowsFont(name);

	// Without its file such a font is an unknown one
	if (proto && !proto->substitute && !getWindowsFont(proto, 12, kMacFontRegular))
		proto = nullptr;
	const Common::String key = proto ? name : name + '\n' + unknownFont;
	if (_windowsFontIds.contains(key))
		return _windowsFontIds[key];

	if (!proto)
		proto = findWindowsFont(unknownFont);
	assert(proto);

	int id = -1;
	// Fonts of the game have precedence
	if (!_winFontRegistry.contains(name) && getWindowsFont(proto, 12, kMacFontRegular)) {
		id = 100;
		while (_fontInfo.contains(id))
			id++;

		FontInfo *info = new FontInfo;
		info->name = name;
		info->encoding = Common::kWindows1252;
		info->windowsFont = proto;
		_fontInfo[id] = info;
	}

	_windowsFontIds[key] = id;

	return id;
}

bool MacFontManager::hasFont(const Common::String &name, bool windows) {
	if (hasEmbeddedFont(name))
		return true;

	if (windows) {
		const WindowsFontProto *proto = findWindowsFont(name);
		return _winFontRegistry.contains(name) || (proto && (proto->substitute || getWindowsFont(proto, 12, kMacFontRegular)));
	}

	if (_builtInFonts)
		return true;

	for (auto &it : _fontIds) {
		if (!it._key.equalsIgnoreCase(name))
			continue;

		int id = it._value;
		if (id == kMacFontSystem || id == kMacFontApplication)	// Not names of fonts
			continue;
		while (_fontInfo.contains(id) && _fontInfo[id]->aliasForId > -1 && _fontInfo[id]->aliasForId != id)
			id = _fontInfo[id]->aliasForId;
		if (!_fontInfo.contains(id))
			continue;
		if (_fontInfo[id]->lang == Common::JA_JPN)	// Only loaded when they are used
			return true;

		const Common::String prefix = cleanFontName(_fontInfo[id]->name) + "-";
		for (auto &font : _fontRegistry)
			if (font._key.hasPrefix(prefix) && !font._value->isGenerated())
				return true;
		for (auto &font : _ttfData)
			if (font._key.hasPrefix(prefix))
				return true;
	}

	return false;
}

int MacFontManager::registerMissingFont(const Common::String &name, int replacementId, bool keepName) {
	const Common::String key = Common::String::format("%s\n%d", name.c_str(), replacementId);
	if (_fontIds.contains(key))
		return _fontIds[key];

	int id = 100;
	while (_fontInfo.contains(id))
		id++;

	FontInfo *info = new FontInfo;
	info->name = name;
	info->encoding = Common::kMacRoman;
	info->aliasForId = replacementId;
	info->isMissing = true;
	info->keepsName = keepName || name.empty();
	_fontInfo[id] = info;
	_fontIds[key] = id;

	return id;
}

const Font *MacFontManager::getWindowsFont(const WindowsFontProto *proto, int size, int slant) {
	// The other styles do not exist in Windows, and underlines are a part of the text
	const bool bold = slant & kMacFontBold, italic = slant & kMacFontItalic;
	const Common::String key = Common::String::format("%s-Windows-%d-%d", proto->name, slant & (kMacFontBold | kMacFontItalic), size);

	if (_winFontRegistry.contains(key))
		return _winFontRegistry[key];
	if (_uniFontRegistry.contains(key))
		return _uniFontRegistry[key];

	// These have one file for all styles
	const bool oneFile = !proto->substitute;

	Common::ScopedPtr<Common::Archive> dat;
	for (int i = 0; i < (oneFile ? 1 : 2); i++) {
		Common::String file = i ? proto->substitute : proto->file;
		const bool isBitmap = file.hasSuffix(".fon");
		if (!isBitmap) {
			if (i)
				file += bold ? (italic ? "-BoldItalic" : "-Bold") : (italic ? "-Italic" : "-Regular");
			else if (!oneFile)
				file += bold ? (italic ? "bi" : "bd") : (italic ? "i" : "");

			file += ".ttf";
		}

		Common::SeekableReadStream *stream = nullptr;
		if (i == 0) {
			stream = SearchMan.createReadStreamForMember(Common::Path(file));
		} else {
			dat.reset(Common::makeZipArchive("fonts.dat"));
			if (dat)
				stream = dat->createReadStreamForMember(Common::Path(file));
		}

		if (!stream)
			continue;

		if (isBitmap) {
			WinFont *font = new WinFont();
			bool loaded = font->loadFromFON(*stream, WinFontDirEntry(proto->name, 0, size));

			// Terminal can be replaced by another font
			if (!loaded) {
				stream->seek(0);
				loaded = font->loadFromFON(*stream);
			}

			delete stream;

			if (loaded) {
				font->addStyle(bold && !(font->getStyle() & kMacFontBold), italic);
				_winFontRegistry[key] = font;
				return font;
			}

			delete font;
		} else {
#ifdef USE_FREETYPE2
			const Font *font = loadTTFFont(stream, DisposeAfterUse::YES, size, kTTFSizeModeCharacterWindows, 0, 0, _ttfRenderMode, nullptr, false, oneFile && bold, oneFile && italic);
			if (font) {
				_uniFontRegistry[key] = font;
				return font;
			}
#endif
			delete stream;
		}
	}

	return nullptr;
}

int MacFontManager::addEmbeddedFont(const Common::String &name, const Common::String &originalName, int slant, const Common::Array<uint16> &bitmapSizes, Common::SeekableReadStream *ttf) {
	EmbeddedFont font = { name, originalName, slant, bitmapSizes, Common::Array<byte>(ttf->size()), 1 };
	ttf->read(font.ttf.data(), font.ttf.size());
	delete ttf;

	// Most movies of a game have the same fonts
	for (uint i = 0; i < _embeddedFonts.size(); i++) {
		EmbeddedFont &other = _embeddedFonts[i];
		if (other.name == name && other.originalName == originalName && other.slant == slant && other.ttf == font.ttf) {
			other.users++;
			return i;
		}
	}

	_embeddedFonts.push_back(font);

	return _embeddedFonts.size() - 1;
}

void MacFontManager::removeEmbeddedFont(int number) {
	_embeddedFonts[number].users--;
}

// The style is only a preference. -1 if there is none
int MacFontManager::findEmbeddedFont(const Common::String &name, int slant) const {
	int result = -1, best = 0;
	for (uint i = 0; i < _embeddedFonts.size(); i++) {
		const EmbeddedFont &font = _embeddedFonts[i];
		const int rating = font.slant == slant ? 3 : font.slant == kMacFontRegular ? 2 : 1;
		if (font.users && rating > best && font.name.equalsIgnoreCase(name)) {
			result = i;
			best = rating;
		}
	}

	return result;
}

bool MacFontManager::hasEmbeddedFont(const Common::String &name) const {
	return findEmbeddedFont(name, kMacFontRegular) != -1;
}

bool MacFontManager::getEmbeddedFontMetrics(const Common::String &name, int slant, int &unitsPerEm, int &ascent, int &descent, int &lineGap) const {
	const int number = findEmbeddedFont(name, slant);
	if (number == -1)
		return false;

	const Common::Array<byte> &ttf = _embeddedFonts[number].ttf;
	Common::MemoryReadStream stream(ttf.data(), ttf.size());
	stream.seek(4);

	const uint tables = stream.readUint16BE();
	bool hasHead = false, hasHhea = false;
	for (uint i = 0; i < tables; i++) {
		stream.seek(12 + i * 16);
		const uint32 tag = stream.readUint32BE();
		stream.skip(4);

		const uint32 offset = stream.readUint32BE();
		if (tag == MKTAG('h', 'e', 'a', 'd')) {
			stream.seek(offset + 18);
			unitsPerEm = stream.readUint16BE();
			hasHead = unitsPerEm > 0;
		} else if (tag == MKTAG('h', 'h', 'e', 'a')) {
			stream.seek(offset + 4);
			ascent = stream.readSint16BE();
			descent = -stream.readSint16BE();
			lineGap = stream.readSint16BE();
			hasHhea = true;
		}
	}

	return hasHead && hasHhea && !stream.err();
}

Common::String MacFontManager::getEmbeddedFontName(const Common::String &originalName) const {
	for (auto &font : _embeddedFonts)
		if (font.users && font.originalName.equalsIgnoreCase(originalName))
			return font.name;
	return Common::String();
}

#ifdef USE_FREETYPE2
const Font *MacFontManager::getEmbeddedFont(const Common::String &name, int size, int slant, TTFRenderMode renderMode, int flags) {
	slant &= kMacFontBold | kMacFontItalic;
	const int number = findEmbeddedFont(name, slant);
	if (number == -1 || ((flags & kEmbeddedFontMatchCase) && _embeddedFonts[number].name != name))
		return nullptr;

	const EmbeddedFont &font = _embeddedFonts[number];
	const bool isBold = (slant & ~font.slant & kMacFontBold) && renderMode == kTTFRenderModeMonochrome;
	const bool isItalic = (slant & ~font.slant) & kMacFontItalic;
	const bool useBitmaps = (flags & kEmbeddedFontBitmaps) && slant == font.slant && Common::find(font.bitmapSizes.begin(), font.bitmapSizes.end(), size) != font.bitmapSizes.end();
	const TTFSizeMode sizeMode = useBitmaps ? kTTFSizeModeCharacterMac : flags & kEmbeddedFontKerning ? kTTFSizeModeCharacterUnhintedKerned : kTTFSizeModeCharacterUnhinted;
	const Common::String key = Common::String::format("%d-Embedded-%d-%d-%d-%d-%d", number, isBold, isItalic, size, sizeMode, renderMode);
	if (!_uniFontRegistry.contains(key)) {
		// The font needs its data as long as it exists
		byte *data = (byte *)malloc(font.ttf.size());
		memcpy(data, font.ttf.data(), font.ttf.size());

		Common::SeekableReadStream *stream = new Common::MemoryReadStream(data, font.ttf.size(), DisposeAfterUse::YES);
		Font *loaded = loadTTFFont(stream, DisposeAfterUse::YES, size, sizeMode, 0, 0, renderMode, nullptr, false, isBold, isItalic);
		if (!loaded)
			delete stream;
		_uniFontRegistry[key] = loaded;
	}

	return _uniFontRegistry[key];
}
#endif

bool MacFontManager::isWindowsSymbolFont(uint16 id) const {
	return isWindowsFont(id) && !_fontInfo[id]->windowsFont->substitute;
}

int MacFontManager::registerTTFFont(const TTFMap ttfList[]) {
	int defaultValue = 1;
	int realId = 100;
	auto checkId = [&](int id) {
		for (const TTFMap *i = ttfList; i->ttfName; i++) {
			if (_fontInfo.contains(id + i->slant)) {
				return true;
			}
		}
		return false;
	};

	while (checkId(realId))
		realId++;

	for (const TTFMap *i = ttfList; i->ttfName; i++) {
		int id = realId;
		Common::String name = i->ttfName;

		if (name.empty()) {
			if (defaultValue == 1)
				defaultValue = id;
			continue;
		}

		if (_fontIds.contains(name)) {
			if (defaultValue == 1)
				defaultValue = _fontIds[name];
			continue;
		}

		int slant = 0;

		id += slant | i->slant;

		FontInfo *info = new FontInfo;
		info->name = name;
		_fontInfo[id] = info;
		_fontIds[name] = id;
		if (defaultValue == 1)
			defaultValue = id;
	}
	return defaultValue;
}

int MacFontManager::getFamilyId(int newId, int newSlant) {
	if (_fontInfo.contains(newId + newSlant)) {
		return newId + newSlant;
	}
	warning("MacFontManager::getFamilyId(): No font with slant %d found, setting to kMacFontRegular", newSlant);
	return newId;
}

void MacFont::setName(const char *name) {
	_name = name;
}

const Common::String MacFontManager::getFontName(uint16 id, int size, int slant, bool tryGen) {
	Common::String n = cleanFontName(getFontName(id));

	if (n.empty()) {
		warning("MacFontManager: Requested font ID %d not found. Falling back to Geneva", id);
		n = "Geneva";
	}

	return Common::String::format("%s-%d-%d", n.c_str(), slant, size);
}

const Common::String MacFontManager::getFontName(const MacFont &font) {
	return getFontName(font.getId(), font.getSize(), font.getSlant());
}

int MacFontManager::getFontIdByName(Common::String name) {
	if (_fontIds.contains(name))
		return _fontIds[name];

	for (auto &fontId : _fontIds) {
		if (fontId._key.equalsIgnoreCase(name)) {
			return fontId._value;
		}
	}
	return 1;
}

Common::Language MacFontManager::getFontLanguage(uint16 id) {
	if (!_fontInfo.contains(id)) {
		warning("MacFontManager::getFontLanguage: No _fontInfo entry for font ID %d", id);
		return Common::UNK_LANG;
	}
	if (_fontInfo[id]->aliasForId > -1) {
		return getFontLanguage(_fontInfo[id]->aliasForId);
	}
	return _fontInfo[id]->lang;
}

bool MacFontManager::isUnicodeFont(const Font *font) const {
	if (!font)
		return false;

	// TrueType fonts take Unicode code points, even when the requested
	// family normally uses a legacy bitmap encoding (e.g. Arial fallback).
	for (const auto &entry : _uniFontRegistry) {
		if (entry._value == font)
			return true;
	}
	for (const auto &entry : _fontRegistry) {
		if (entry._value->getFont() == font && entry._value->isTrueType())
			return true;
	}
	return false;
}

Common::CodePage MacFontManager::getFontEncoding(uint16 id) {
	if (!_fontInfo.contains(id)) {
		warning("MacFontManager::getFontEncoding: No _fontInfo entry for font ID %d", id);
		return Common::kMacRoman;	// getFontName() takes Geneva
	}
	if (_fontInfo[id]->aliasForId > -1) {
		return getFontEncoding(_fontInfo[id]->aliasForId);
	}
	return _fontInfo[id]->encoding;
}

int MacFontManager::getFontAliasForId(uint16 id) {
	if (!_fontInfo.contains(id)) {
		warning("MacFontManager::getFontAliasForId: No _fontInfo entry for font ID %d", id);
		return -1;
	}
	if (_fontInfo[id]->isMissing && hasEmbeddedFont(_fontInfo[id]->name))
		return -1;
	return _fontInfo[id]->aliasForId;
}

Common::String MacFontManager::getFontName(uint16 id) {
	if (!_fontInfo.contains(id)) {
		warning("MacFontManager::getFontName: No _fontInfo entry for font ID %d", id);
		return "";
	}

	if (_fontInfo[id]->keepsName)
		return _fontInfo[id]->name;

	const int aliasForId = getFontAliasForId(id);
	if (aliasForId > -1) {
		return getFontName(aliasForId);
	}

	// An unknown font has the name of its replacement
	const FontInfo *info = _fontInfo[id];
	if (info->windowsFont && !info->name.equalsIgnoreCase(info->windowsFont->name) && !hasEmbeddedFont(info->name))
		return info->windowsFont->name;

	return info->name;
}

void MacFontManager::generateFontSubstitute(MacFont &macFont) {
	Common::String name;

#ifdef USE_FREETYPE2
	if (!(_mode & MacGUIConstants::kWMModeForceMacFonts)) {
		// Check if we have TTF data for this font.
		name = getFontName(macFont.getId(), 0, macFont.getSlant());
		if (_ttfData.contains(name)) {
			generateTTFFont(macFont, _ttfData[name]);
			return;
		}
	}
#endif

	// Try to see if we have regular font
	if (macFont.getSlant() != kMacFontRegular) {
		name = getFontName(macFont.getId(), macFont.getSize(), kMacFontRegular);

		if (_fontRegistry.contains(name) && !_fontRegistry[name]->isGenerated()) {
			generateFONTFont(macFont, *_fontRegistry[name]);

			return;
		}
	}

#ifdef USE_FREETYPE2
	// Bold text is made from the outlines of the regular font
	if (!(_mode & MacGUIConstants::kWMModeForceMacFonts) && macFont.getSlant() == kMacFontBold) {
		name = getFontName(macFont.getId(), 0, kMacFontRegular);
		if (_ttfData.contains(name)) {
			generateTTFFont(macFont, _ttfData[name], true);
			return;
		}
	}
#endif

	// Now try twice size
	name = getFontName(macFont.getId(), macFont.getSize() * 2, macFont.getSlant());
	if (_fontRegistry.contains(name) && !_fontRegistry[name]->isGenerated()) {
		generateFONTFont(macFont, *_fontRegistry[name]);

		return;
	}

	// Now half size
	name = getFontName(macFont.getId(), macFont.getSize() / 2, macFont.getSlant());
	if (_fontRegistry.contains(name) && !_fontRegistry[name]->isGenerated()) {
		generateFONTFont(macFont, *_fontRegistry[name]);

		return;
	}

	// No simple substitute was found. Looking for neighborhood fonts

	// First we gather all font sizes for this font
	Common::Array<MacFont *> sizes;
	for (auto &font : _fontRegistry) {
		if (font._value->getId() == macFont.getId() && font._value->getSlant() == macFont.getSlant() && !font._value->isGenerated())
			sizes.push_back(font._value);
	}

	if (sizes.empty()) {
		if (macFont.getSlant() == kMacFontRegular) {
			debugC(1, kDebugLevelMacGUI, "No viable substitute found (1) for font %s", toPrintable(getFontName(macFont)).c_str());
			return;
		}

		// Now let's try to find a regular font
		for (auto &font : _fontRegistry) {
			if (font._value->getId() == macFont.getId() && font._value->getSlant() == kMacFontRegular && !font._value->isGenerated())
				sizes.push_back(font._value);
		}

		if (sizes.empty()) {
#ifdef USE_FREETYPE2
			// All styles are made from the regular outlines
			name = getFontName(macFont.getId(), 0, kMacFontRegular);
			if (!(_mode & MacGUIConstants::kWMModeForceMacFonts) && _ttfData.contains(name)) {
				generateTTFFont(macFont, _ttfData[name], macFont.getSlant() & kMacFontBold, macFont.getSlant() & kMacFontItalic);
				return;
			}
#endif
			debugC(1, kDebugLevelMacGUI, "No viable substitute found (2) for font %s", toPrintable(getFontName(macFont)).c_str());
			return;
		}
	}

	// Now looking for the next larger font, and store the largest one for next check
	MacFont *candidate = nullptr;
	MacFont *maxSize = sizes[0];
	for (uint i = 0; i < sizes.size(); i++) {
		if (sizes[i]->getSize() == macFont.getSize()) { // Same size but regular slant
			candidate = sizes[i];
			break;
		}

		if ((!candidate && sizes[i]->getSize() > macFont.getSize())
				|| (candidate && sizes[i]->getSize() < candidate->getSize()))
			candidate = sizes[i];

		if (sizes[i]->getSize() > maxSize->getSize())
			maxSize = sizes[i];
	}

	if (candidate) {
		generateFONTFont(macFont, *candidate);
		return;
	}

	// Now next smaller font, which is the biggest we have
	generateFONTFont(macFont, *maxSize);
}

#ifdef USE_FREETYPE2
void MacFontManager::generateTTFFont(MacFont &toFont, Common::SeekableReadStream *stream, bool fakeBold, bool fakeItalic) {
	debugC(1, kDebugLevelMacGUI, "Generating TTF font '%s'", toPrintable(getFontName(toFont)).c_str());

	// TODO: Handle getSlant() flags

	stream->seek(0);
	Font *font = Graphics::loadTTFFont(stream, DisposeAfterUse::NO, toFont.getSize(), Graphics::kTTFSizeModeCharacterMac, 0, 0, _ttfRenderMode, 0, false, fakeBold, fakeItalic);

	if (!font) {
		warning("Failed to generate font '%s'", toPrintable(getFontName(toFont)).c_str());
		return;
	}

	toFont.setGenerated(true);
	toFont.setFont(font, true);

	FontMan.assignFontToName(getFontName(toFont), font);
	_fontRegistry.setVal(getFontName(toFont), new MacFont(toFont));

	debugC(1, kDebugLevelMacGUI, "Generated font '%s'", toPrintable(getFontName(toFont)).c_str());
}
#endif

void MacFontManager::generateFONTFont(MacFont &toFont, MacFont &fromFont) {
	if (fromFont.isTrueType()) {
		warning("Cannot generate FONT font '%s' from TTF font '%s'", toPrintable(getFontName(toFont)).c_str(), toPrintable(getFontName(fromFont)).c_str());
		return;
	}

	debugC(1, kDebugLevelMacGUI, "Found font substitute for font '%s' as '%s'", toPrintable(getFontName(toFont)).c_str(), toPrintable(getFontName(fromFont)).c_str());

	int slant = kMacFontRegular;
	if (fromFont.getSlant() == kMacFontRegular)
		slant = toFont.getSlant();

	MacFONTFont *fromFONTFont = static_cast<MacFONTFont *>(fromFont.getFont());
	MacFONTFont *font = Graphics::MacFONTFont::scaleFont(fromFONTFont, toFont.getSize(), slant);

	if (!font) {
		warning("Failed to generate font '%s'", toPrintable(getFontName(toFont)).c_str());
		return;
	}

	toFont.setGenerated(true);
	toFont.setFont(font, false);

	FontMan.assignFontToName(getFontName(toFont), font);
	_fontRegistry.setVal(getFontName(toFont), new MacFont(toFont));

	debugC(1, kDebugLevelMacGUI, "Generated font '%s'", toPrintable(getFontName(toFont)).c_str());
}

void MacFont::setFallback(const Font *font, Common::String name) {
	_fallback = font;
	_fallbackName = name;
}

void MacFontManager::printFontRegistry(int debugLevel, uint32 channel) {
	if (!debugChannelSet(debugLevel, channel))
		return;

	debugC(debugLevel, channel, "Font Registry: %d items", _fontRegistry.size());

	for (auto &font : _fontRegistry) {
		MacFont *f = font._value;
		debugC(debugLevel, channel, "name: '%s' gen:%c ttf:%c ID: %d size: %d slant: %d fallback: '%s'",
			toPrintable(f->getName()).c_str(), f->isGenerated() ? 'y' : 'n', f->isTrueType() ? 'y' : 'n',
			f->getId(), f->getSize(), f->getSlant(), toPrintable(f->getFallbackName()).c_str());
	}
}

} // End of namespace Graphics

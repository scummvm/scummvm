/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/Engine/Localizer.h"

#include "gk3/GK3/Config.h"
#include "gk3/Engine/Platform/FileSystem.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Assets/TextAsset.h"

namespace GK3 {

Localizer *gLocalizer = nullptr;

namespace {
// A prefix added to the front of certain localized assets.
// Function-local statics avoid global constructors.
Common::String &LocalePrefix() {
	static Common::String localePrefix("E");
	return localePrefix;
}

// The ISO 639 name of the locale in use (en, fr, it, etc).
Common::String &LocaleName() {
	static Common::String localeName("en");
	return localeName;
}

// A few strings are not in the data files: the original executable hard-coded them in its string table.
// These are the translations from that string table, keyed by locale name. English is the fallback for other locales.
struct BuiltInText {
	const char *key;
	const char *locale;
	const char *text;
};

const BuiltInText kBuiltInText[] = {
	{"QuickSaveName", "en", "(Quick Save)"},
	{"QuickSaveName", "de", "(Schnellspeicherung)"},
	{"QuickSaveName", "es", "(Almacenamiento r\xC3\xA1pido)"},
	{"QuickSaveName", "fr", "(Sauvegarde Rapide)"},
	{"QuickSaveName", "it", "(Salvataggio Rapido)"},

	{"EmptySaveSlot", "en", "[Empty]"},
	{"EmptySaveSlot", "de", "[Leer]"},
	{"EmptySaveSlot", "es", "[Vac\xC3\xADo]"},
	{"EmptySaveSlot", "fr", "[Vide]"},
	{"EmptySaveSlot", "it", "[vuoto]"},

	// The English executable hard-codes the Sidney search history menu name.
	// The Italian one reads it from SIDNEY.TXT instead, so this key is only present in Italian data.
	{"HistoryMenuName", "en", "History"}};

// Looks up built-in text for a key in the given locale.
const char *FindBuiltInText(const Common::String &key, const Common::String &locale) {
	for (const BuiltInText &entry : kBuiltInText) {
		if (key.equals(entry.key) && locale.equals(entry.locale)) {
			return entry.text;
		}
	}
	return nullptr;
}

// Some localized text files misspell a key. Maps the expected key to the misspelled one.
struct MisspelledKey {
	const char *expected;
	const char *misspelled;
};

const MisspelledKey kMisspelledKeys[] = {
	// Italian STRINGS.TXT
	{"tb_advGraphOptFiltering", "ttb_advGraphOptFiltering"}};
} // namespace

void Localizer::SetLocale(const Common::String &name, char prefix) {
	LocaleName() = name;
	LocaleName().toLowercase();
	LocalePrefix() = Common::String(1, prefix);
}

/*static*/ const Common::String &Localizer::GetLocalePrefix() {
	return LocalePrefix();
}

Localizer::Localizer(const Common::String &fileName, const Common::String &sectionName) {
	Load(fileName, sectionName);
}

void Localizer::Load(const Common::String &fileName, const Common::String &sectionName) {
	// GK3 translations are stored in INI files with various sections.
	// Sometimes, we don't care about the sections - we just load the entire file into a single localizer.
	// However, sometimes sections have duplicate keys - in that case, it's better to treat each section as its own localizer.
	// NOTE: SIDNEY.TXT and SIDNEYEMAIL.TXT are always prefixed with an E even in other languages
	TextAsset *textFile = LoadLocalizedAsset<TextAsset>(fileName, AssetScope::Manual);
	if (textFile == nullptr) {
		return;
	}

	// Parse as INI file.
	// Ignore multiple key values per line b/c a comma is going to be part of the translation copy, rather than another key/value on the same line.
	IniReader parser(textFile->GetText(), textFile->GetTextLength());
	parser.SetMultipleKeyValuePairsPerLine(false);

	// Read one section at a time.
	// L10N files can have multiple sections. Depending on whether a section name is passed in, we might only care about one section.
	IniSection section;
	while (parser.ReadNextSection(section)) {
		// If section name was passed in, and this isn't the desired section, skip it!
		if (!sectionName.empty() && !section.name.equalsIgnoreCase(sectionName)) {
			continue;
		}

		// Each line represents a translation.
		for (IniLine &line : section.lines) {
			IniKeyValue &entry = line.entries.front();

			// GK3 has some inconsistent commenting styles. The vast majority of data files use "//".
			// However, very rarely (INVENTORYSPRITES.TXT & ESIDNEY.TXT), the style ";//" or "; //" is used.
			// So...let's just ignore any line starting with a semicolon.
			if (!entry.key.empty() && entry.key.firstChar() == ';') {
				continue;
			}

// We should not have any duplicate keys.
#if defined(DEBUG)
			assert(mKeyToText.find(entry.key) == mKeyToText.end());
#endif

			// Save key and text to the map.
			// "Unescape" the text too, since localized text is allowed to have line breaks and tab breaks and such in them.
			mKeyToText[entry.key] = StringUtil::Unescape(entry.value);
		}
	}

	// Make text under a misspelled key available under the expected key.
	for (const MisspelledKey &misspelled : kMisspelledKeys) {
		auto it = mKeyToText.find(misspelled.misspelled);
		if (it != mKeyToText.end() && !HasText(misspelled.expected)) {
			mKeyToText[misspelled.expected] = it->_value;
		}
	}

	// Done with text asset.
	delete textFile;
}

bool Localizer::HasText(const Common::String &key) const {
	return mKeyToText.find(key) != mKeyToText.end();
}

Common::String Localizer::GetText(const Common::String &key) const {
	// Return localized text, if we have it.
	auto it = mKeyToText.find(key);
	if (it != mKeyToText.end()) {
		return it->_value;
	}

	// Fall back on text the original executable hard-coded, in this locale if available, otherwise in English.
	const char *builtInText = FindBuiltInText(key, LocaleName());
	if (builtInText == nullptr) {
		builtInText = FindBuiltInText(key, "en");
	}
	if (builtInText != nullptr) {
		return builtInText;
	}

	// Return the key back if no localization exists.
	return key;
}

} // namespace GK3

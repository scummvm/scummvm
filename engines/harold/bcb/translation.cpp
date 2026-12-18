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

#include "common/archive.h"
#include "common/compression/unzip.h"
#include "common/config-manager.h"
#include "common/fs.h"
#include "common/language.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "harold/bcb/bcb.h"
#include "harold/bcb/text_renderer.h"
#include "harold/bcb/translation.h"

namespace BCB {

const char kExtraTranslationDirectory[] = "extra language translation";
const char kGameTranslationDirectory[] = "game language translation";
const char kTranslationArchive[] = "translation archive";

namespace {

bool getTranslationPackageCode(const Common::String &fileName, Common::String &code) {
	static const char *const prefix = "bcb-translation-";
	static const char *const suffix = ".dat";

	Common::String lowerFileName = fileName;
	lowerFileName.toLowercase();
	if (!lowerFileName.hasPrefix(prefix) || !lowerFileName.hasSuffix(suffix))
		return false;

	code = lowerFileName.substr(strlen(prefix), lowerFileName.size() - strlen(prefix) - strlen(suffix));
	return !code.empty();
}

Common::String getTranslationPackageDisplayName(const Common::String &code) {
	const Common::Language language = Common::parseLanguage(code);
	const char *description = Common::getLanguageDescription(language);
	return description ? Common::String(description) : code;
}

Common::Archive *openTranslationArchive(const Common::FSNode &packageNode) {
	Common::Archive *archive = Common::makeZipArchive(packageNode, false);
	if (archive && archive->hasFile(Common::Path("strings.yml")))
		return archive;
	delete archive;
	return nullptr;
}

int parseHexByte(const char *text) {
	uint value = 0;
	if (sscanf(text, "%02x", &value) != 1)
		return -1;
	return value & 0xff;
}

bool unescapeQuotedString(Common::String &value) {
	if (value.hasPrefix("\"")) {
		if (value.size() < 2 || !value.hasSuffix("\""))
			return false;
		value.deleteChar(0);
		value.deleteLastChar();
	}

	for (uint i = 0; i < value.size(); ++i) {
		if (value[i] != '\\' || i + 1 >= value.size())
			continue;

		const char escaped = value[i + 1];
		if (escaped == 'n' || escaped == 'r') {
			value.deleteChar(i);
			value.setChar('\n', i);
		} else if (escaped == 't') {
			value.deleteChar(i);
			value.setChar('\t', i);
		} else if (escaped == '\\' || escaped == '"') {
			value.deleteChar(i);
		} else if (escaped == 'x') {
			if (i + 3 >= value.size() || !Common::isXDigit(value[i + 2]) || !Common::isXDigit(value[i + 3]))
				return false;
			const int byteValue = parseHexByte(value.c_str() + i + 2);
			if (byteValue < 0)
				return false;
			value.deleteChar(i);
			value.deleteChar(i);
			value.deleteChar(i);
			value.setChar((char)byteValue, i);
		}
	}

	return true;
}

} // End of anonymous namespace

bool TextStringTable::load(Common::SeekableReadStream *stream, const char *filename) {
	Common::ScopedPtr<Common::SeekableReadStream> textStream(stream);
	if (!textStream)
		return false;

	clear();

	Common::Array<Common::String> prefixKeys;
	uint lineNumber = 0;
	auto reject = [&](const char *reason) {
		warning("BCB: %s:%u: %s", filename, lineNumber, reason);
		clear();
		return false;
	};
	while (!textStream->eos()) {
		++lineNumber;
		Common::String line = textStream->readLine();
		if (textStream->err())
			return reject("read error");
		Common::String lineTrimmed = line;
		lineTrimmed.trim();
		if (lineTrimmed.empty() || lineTrimmed.hasPrefix("#"))
			continue;

		size_t indent = 0;
		while (line.hasPrefix("\t")) {
			line.deleteChar(0);
			++indent;
		}

		const size_t separator = line.findFirstOf(":");
		if (separator == Common::String::npos)
			return reject("missing colon");

		Common::String key(line.c_str(), line.c_str() + separator);
		Common::String value(line.c_str() + separator + 1);
		key.trim();
		value.trim();

		if (indent > prefixKeys.size())
			return reject("incorrect indentation");
		prefixKeys.resize(indent);

		if (value.empty()) {
			prefixKeys.push_back(key);
			continue;
		}

		Common::String fullKey;
		for (uint i = 0; i < prefixKeys.size(); ++i) {
			fullKey += prefixKeys[i];
			fullKey += ".";
		}
		fullKey += key;

		if (!unescapeQuotedString(value))
			return reject("invalid quoted string or hex escape");
		(*this)[fullKey] = value;
	}

	return true;
}

const char *TextStringTable::getString(const Common::String &key) const {
	const_iterator entry = find(key);
	return entry == end() ? nullptr : entry->_value.c_str();
}

TextTranslationData::TextTranslationData()
	: packageArchive(nullptr) {
}

TextTranslationData::~TextTranslationData() {
	clear();
}

void TextTranslationData::clear() {
	for (auto &entry : imageFonts)
		delete entry._value;
	imageFonts.clear();
	strings.clear();
	delete packageArchive;
	packageArchive = nullptr;
}

HighQualityTextRenderer *TextTranslationData::getImageFont(const Common::String &name) const {
	HighQualityTextRenderer *renderer = imageFonts.getValOrDefault(name, nullptr);
	if (!renderer) {
		renderer = new HighQualityTextRenderer(name);
		imageFonts[name] = renderer;
		if (!renderer->isValid())
			warning("BCB: Could not load translation font '%s'", name.c_str());
	}
	return renderer;
}

Common::String makeTextStringKey(TextTranslationType type, uint primaryId, uint secondaryId) {
	switch (type) {
	case kTextTranslationSceneChoice:
		return Common::String::format("scene_choices.%u.%u", primaryId, secondaryId);
	case kTextTranslationMapButton:
		return Common::String::format("map.%u", primaryId);
	case kTextTranslationGameOver:
		return Common::String::format("game_over.%u", primaryId);
	}

	return "";
}

static TranslationPackageDefinition &findOrAddTranslation(Common::Array<TranslationPackageDefinition> &packages, const Common::String &code) {
	for (auto &package : packages)
		if (package.code.equalsIgnoreCase(code))
			return package;
	TranslationPackageDefinition definition;
	definition.code = code;
	definition.displayName = getTranslationPackageDisplayName(code);
	packages.push_back(definition);
	return packages.back();
}

static void findLooseTranslations(const Common::FSNode &dir, Common::Array<TranslationPackageDefinition> &packages) {
	Common::FSList children;
	if (!dir.isDirectory() || !dir.getChildren(children, Common::FSNode::kListFilesOnly))
		return;
	for (const auto &child : children) {
		if (child.getName().equalsIgnoreCase("strings.yml")) {
			Common::String code = dir.getName();
			code.toLowercase();
			findOrAddTranslation(packages, code);
			return;
		}
	}
}

static Common::FSNode findLanguageDirectory(const Common::FSNode &dir, const Common::String &code) {
	Common::FSList children;
	if (dir.isDirectory() && dir.getChildren(children, Common::FSNode::kListDirectoriesOnly))
		for (const auto &child : children)
			if (child.getName().equalsIgnoreCase(code))
				return child;
	return Common::FSNode();
}

static void findTranslationSources(const Common::FSNode &root, Common::Array<TranslationPackageDefinition> &packages) {
	Common::FSList children;
	if (root.isDirectory() && root.getChildren(children, Common::FSNode::kListFilesOnly)) {
		for (const auto &child : children) {
			Common::String code;
			if (getTranslationPackageCode(child.getName(), code)) {
				Common::ScopedPtr<Common::Archive> archive(openTranslationArchive(child));
				if (archive)
					findOrAddTranslation(packages, code);
			}
		}
	}
	const Common::FSNode dir = root.getChild("translations").getChild("bcb");
	children.clear();
	if (dir.isDirectory() && dir.getChildren(children, Common::FSNode::kListDirectoriesOnly))
		for (const auto &child : children)
			findLooseTranslations(child, packages);
}

void listAvailableTranslationPackages(const Common::FSNode &gameDataDir, Common::Array<TranslationPackageDefinition> &packages, const Common::String &target) {
	packages.clear();
	findTranslationSources(gameDataDir, packages);
	const Common::Path extraPath = ConfMan.getPath("extrapath", target);
	if (!extraPath.empty())
		findTranslationSources(Common::FSNode(extraPath), packages);
}

static Common::Archive *findTranslationArchive(const Common::FSNode &root, const Common::String &code) {
	Common::FSList files;
	if (root.getChildren(files, Common::FSNode::kListFilesOnly)) {
		for (const auto &file : files) {
			Common::String language;
			if (getTranslationPackageCode(file.getName(), language) && language.equalsIgnoreCase(code)) {
				Common::Archive *archive = openTranslationArchive(file);
				if (archive)
					return archive;
			}
		}
	}
	return nullptr;
}

void addTranslationDirectories(Common::SearchSet &sources, const Common::FSNode &gameDataDir, const Common::String &code) {
	const Common::FSNode looseDir = gameDataDir.getChild("translations").getChild("bcb");
	if (looseDir.isDirectory()) {
		const Common::FSNode languageDir = findLanguageDirectory(looseDir, code);
		if (languageDir.isDirectory())
			sources.addDirectory(kGameTranslationDirectory, languageDir, 1, 4);
	}
	if (ConfMan.hasKey("extrapath")) {
		const Common::FSNode extraDir = Common::FSNode(ConfMan.getPath("extrapath")).getChild("translations").getChild("bcb");
		if (extraDir.isDirectory()) {
			const Common::FSNode languageDir = findLanguageDirectory(extraDir, code);
			if (languageDir.isDirectory())
				sources.addDirectory(kExtraTranslationDirectory, languageDir, 2, 4);
		}
	}
}

bool loadTranslationPackage(const Common::FSNode &gameDataDir, const Common::String &code, TextTranslationData &translation) {
	translation.clear();

	Common::Archive *archive = findTranslationArchive(gameDataDir, code);
	const Common::Path extraPath = ConfMan.getPath("extrapath");
	if (!archive && !extraPath.empty())
		archive = findTranslationArchive(Common::FSNode(extraPath), code);

	Common::SearchSet *sources = new Common::SearchSet();
	translation.packageArchive = sources;
	if (archive)
		sources->add(kTranslationArchive, archive, 0);
	addTranslationDirectories(*sources, gameDataDir, code);

	Common::SeekableReadStream *strings = sources->createReadStreamForMember(Common::Path("strings.yml"));
	if (!translation.strings.load(strings, "strings.yml")) {
		translation.clear();
		return false;
	}
	static const char *const defaultFonts[] = {
		"LiberationSerif-BoldItalic.ttf",
		"LiberationSans-Regular.ttf",
		"LiberationSans-BoldItalic.ttf",
		"LiberationSerif-Regular.ttf"
	};
	for (const char *font : defaultFonts)
		translation.getImageFont(font);
	for (const auto &entry : translation.strings) {
		if (entry._key.hasSuffix(".font") && !entry._value.empty())
			translation.getImageFont(entry._value);
	}
	return true;
}

const char *getTextTranslation(const TextTranslationData &translation, TextTranslationType type, uint primaryId, uint secondaryId) {
	return translation.strings.getString(makeTextStringKey(type, primaryId, secondaryId));
}

Common::U32String BCBEngine::translateTextForDisplay(TextTranslationType type, uint primaryId, uint secondaryId, const Common::U32String &originalText, bool *translated) const {
	if (translated)
		*translated = false;

	if (!_textTranslation.packageArchive)
		return originalText;

	const char *translatedText = getTextTranslation(_textTranslation, type, primaryId, secondaryId);
	if (!translatedText || !translatedText[0])
		return originalText;

	if (translated)
		*translated = true;
	return Common::U32String(translatedText);
}

const Common::String &BCBEngine::displayString(const Common::String &key) const {
	const Common::String &translated = _textTranslation.strings.getValOrDefault(key);
	return translated.empty() ? _originalStrings.getValOrDefault(key) : translated;
}

Common::U32String BCBEngine::formatSystemTextForDisplay(const char *key, int slot) const {
	Common::String formatted = displayString(Common::String("system.") + key);
	Common::replace(formatted, "%d", Common::String::format("%d", slot));
	return formatted.decode();
}

Common::U32String BCBEngine::formatSystemClockTextForDisplay(const char *key, int slot, int savedDay, int savedClockTicks) const {
	Common::String formatted = displayString(Common::String("system.") + key);
	const int minute = savedClockTicks % 60;
	const int hour24 = savedClockTicks / 60 % 24;
	const int hour12 = hour24 % 12 == 0 ? 12 : hour24 % 12;
	Common::replace(formatted, "{slot}", Common::String::format("%d", slot));
	Common::replace(formatted, "{day}", Common::String::format("%d", 10 + savedDay));
	Common::replace(formatted, "{hour24}", Common::String::format("%d", hour24));
	Common::replace(formatted, "{hour24:2}", Common::String::format("%2d", hour24));
	Common::replace(formatted, "{hour12}", Common::String::format("%d", hour12));
	Common::replace(formatted, "{min}", Common::String::format("%02d", minute));
	Common::replace(formatted, "{min:2}", Common::String::format("%2d", minute));
	Common::replace(formatted, "{ampm}", hour24 < 12 ? "AM" : "PM");
	return formatted.decode();
}

} // End of namespace BCB

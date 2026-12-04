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

#include "common/algorithm.h"
#include "common/base64.h"
#include "common/config-manager.h"
#include "common/endian.h"
#include "common/language.h"
#include "common/savefile.h"
#include "common/str.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/plugin.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

static const byte kRegistryDecodeMasks[] = {
	0x08, 0x40, 0x20, 0x80, 0x04, 0x02, 0x10, 0x01
};

static const byte kRegistryEncodeMasks[] = {
	0x80, 0x20, 0x10, 0x01, 0x40, 0x04, 0x02, 0x08
};

Common::String TopgunEngine_v1_0::getReleaseName() const {
	Common::String releaseName = getGameId();

	if (_gameDescription->language != Common::EN_ANY)
		releaseName = releaseName + "-" + Common::getLanguageCode(_gameDescription->language);

	if ((getGameId() == "aceventura" || getGameId() == "greatmath") && (_gameDescription->flags & ADGF_DEMO))
		releaseName += "-demo";

	if (getGameId() == "greatword" && Common::String(_gameDescription->extra) == "1997")
		releaseName += "-1997";

	return releaseName;
}

Common::String TopgunEngine_v1_2::getPluginSaveFileName(const Common::String &fileName) const {
	Common::String releaseName = getReleaseName();
	if (releaseName == getGameId())
		return fileName;

	return releaseName + "-" + fileName;
}

Common::String TopgunEngine_v1_0::getIniFileName() const {
	// The profile lives in the save folder under the code name of the release
	return getReleaseName() + ".ini";
}

void TopgunEngine_v1_0::loadIniFile() {
	if (_iniFileLoaded)
		return;

	_iniFileLoaded = true;

	// Section and key names are not limited to the characters INIFile accepts by default
	_iniFile.allowNonEnglishCharacters();
	_iniFile.suppressValuelessLineWarning();

	Common::String fileName = getIniFileName();

	if (!g_system->getSavefileManager()->exists(fileName))
		return;

	if (!_iniFile.loadFromSaveFile(fileName)) {
		warning("TopgunEngine_v1_0::loadIniFile(): cannot read '%s', starting with an empty profile", fileName.c_str());
		_iniFile.clear();
	}
}

void TopgunEngine_v1_0::saveIniFile() {
	Common::String fileName = getIniFileName();

	Common::OutSaveFile *saveFile = g_system->getSavefileManager()->openForSaving(fileName, false);
	if (!saveFile) {
		warning("TopgunEngine_v1_0::saveIniFile(): cannot write '%s'", fileName.c_str());
		return;
	}

	if (!_iniFile.saveToStream(*saveFile))
		warning("TopgunEngine_v1_0::saveIniFile(): cannot write '%s'", fileName.c_str());

	delete saveFile;
}

uint16 TopgunEngine_v1_2::getPrivateProfileString(const char *section, const char *key, char *buffer, uint16 size) {
	loadIniFile();

	Common::String value;
	_iniFile.getKey(key, section, value);

	uint16 length = (uint16)MIN<uint32>(value.size(), size - 1);
	memcpy(buffer, value.c_str(), length);
	buffer[length] = '\0';

	return length;
}

uint16 TopgunEngine_v1_0::getPrivateProfileInt(const char *section, const char *key, uint16 defaultValue) {
	loadIniFile();

	Common::String value;
	if (!_iniFile.getKey(key, section, value))
		return defaultValue;

	return (uint16)parseIniInteger(value.c_str());
}

void TopgunEngine_v1_0::writePrivateProfileString(const char *section, const char *key, const char *value) {
	loadIniFile();

	if (!_iniFile.isValidName(section)) {
		warning("TopgunEngine_v1_0::writePrivateProfileString(): the section name '%s' cannot be stored (key '%s')", section, key ? key : "");
		return;
	}

	if (!key) {
		_iniFile.removeSection(section);
	} else {
		if (!_iniFile.isValidName(key)) {
			warning("TopgunEngine_v1_0::writePrivateProfileString(): the key name '%s' cannot be stored", key);
			return;
		}

		if (!value)
			_iniFile.removeKey(key, section);
		else
			_iniFile.setKey(key, section, value);
	}

	saveIniFile();
}

Common::String TopgunEngine_v1_2::makeUniqueBackupFileName() const {
	Common::String fileName;

	for (uint16 number = 1; number <= TG_INI_V1_2_BACKUP_LAST; number++) {
		fileName = Common::String::format("%s.%03d", getReleaseName().c_str(), number);

		if (!g_system->getSavefileManager()->exists(fileName))
			return fileName;
	}

	return fileName;
}

bool TopgunEngine_v1_2::copyFileBlocks(Common::SeekableReadStream *source, Common::WriteStream *destination) {
	byte buffer[TG_INI_V1_2_COPY_CHUNK];
	uint32 remaining = source->size();
	bool result = true;

	while (result && remaining != 0) {
		uint32 chunk = MIN<uint32>(remaining, TG_INI_V1_2_COPY_CHUNK);
		remaining -= chunk;

		result = (source->read(buffer, chunk) == chunk && destination->write(buffer, chunk) == chunk);
	}

	return result;
}

void TopgunEngine_v1_2::decodeIniString(byte key, char *string) const {
	char decoded[TG_INI_V2_0_7_DECODE_LIMIT + 1];
	uint16 limit = TG_INI_V1_2_BUFFER_SIZE;
	uint16 length = 0;

	if (_version >= kVersionV2_0_7)
		limit = TG_INI_V2_0_7_DECODE_LIMIT;

	const byte *source = (const byte *)string;

	if (*source != 0) {
		do {
			byte low = source[0];
			byte high = source[1];

			decoded[length] = (char)(byte)((byte)((byte)(low - TG_INI_V1_2_CIPHER_BASE) | (byte)(high << TG_INI_V1_2_CIPHER_SHIFT)) - key);
			length++;

			if (high == 0) {
				warning("TopgunEngine_v1_2::decodeIniString(): the string has an odd number of characters");
				break;
			}

			source += 2;
		} while (*source != 0 && length < limit);
	}

	decoded[length] = '\0';
	memcpy(string, decoded, length + 1);
}

void TopgunEngine_v1_2::encodeIniString(byte key, char *string) const {
	char encoded[TG_INI_V2_0_7_BUFFER_SIZE];
	uint16 capacity = 2 * TG_INI_V1_2_BUFFER_SIZE + 1;
	uint16 length = 0;

	if (_version >= kVersionV2_0_7)
		capacity = TG_INI_V2_0_7_BUFFER_SIZE;

	const byte *source = (const byte *)string;

	while (*source != 0 && length + 2 < capacity) {
		byte shifted = (byte)(*source + key);

		encoded[length] = (char)((shifted & 0x0F) + TG_INI_V1_2_CIPHER_BASE);

		// The shift is arithmetic
		int high = (shifted >> TG_INI_V1_2_CIPHER_SHIFT);
		if ((shifted & 0x80) != 0)
			high -= 16;

		encoded[length + 1] = (char)(high + TG_INI_V1_2_CIPHER_BASE);

		length += 2;
		source++;
	}

	encoded[length] = '\0';
	memcpy(string, encoded, length + 1);
}

uint32 TopgunEngine_v1_0::parseIniInteger(const char *text) {
	while (*text == ' ' || (*text >= '\t' && *text <= '\r'))
		text++;

	bool negative = false;

	if (*text == '-') {
		negative = true;
		text++;
	} else if (*text == '+') {
		text++;
	}

	uint32 total = 0;

	while (*text >= '0' && *text <= '9') {
		total = total * 10 + (*text - '0');
		text++;
	}

	return negative ? (uint32)0 - total : total;
}

bool TopgunEngine_v1_2::parseIniHexadecimal(const char *text, uint32 &value) {
	while (*text == ' ' || (*text >= '\t' && *text <= '\r'))
		text++;

	if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
		text += 2;

	bool found = false;
	uint32 total = 0;

	for (;;) {
		char character = *text;
		uint32 digit;

		if (character >= '0' && character <= '9')
			digit = character - '0';
		else if (character >= 'a' && character <= 'f')
			digit = character - 'a' + 10;
		else if (character >= 'A' && character <= 'F')
			digit = character - 'A' + 10;
		else
			break;

		total = (total << 4) | digit;
		found = true;
		text++;
	}

	if (found)
		value = total;

	return found;
}

void TopgunEngine_v1_2::unescapeIniString(char *destination, uint16 size, const char *source) {
	uint16 length = 0;

	while (*source != '\0') {
		char character = *source;
		source++;

		if (character == '\\') {
			character = *source;
			source++;

			if (character == '\0')
				break;

			if (character >= 'A' && character <= 'Z')
				character = (char)(character + ('a' - 'A'));

			if (character == 'n')
				character = '\n';
			else if (character == 'r')
				character = '\r';
			else if (character == 't')
				character = '\t';
		}

		if (length + 1 >= size) {
			warning("TopgunEngine_v1_2::unescapeIniString(): the string does not fit in the buffer");
			break;
		}

		destination[length] = character;
		length++;
	}

	destination[length] = '\0';
}

void TopgunEngine_v1_2::escapeIniString(char *destination, uint16 size, const char *source) {
	uint16 length = 0;

	while (*source != '\0') {
		char character = *source;
		source++;

		if (length + 3 > size) {
			warning("TopgunEngine_v1_2::escapeIniString(): the string does not fit in the buffer");
			break;
		}

		if (character == '\\') {
			destination[length] = character;
			length++;
			destination[length] = character;
			length++;
		} else if (character == '\t') {
			destination[length] = '\\';
			destination[length + 1] = 't';
			length += 2;
		} else if (character == '\n') {
			destination[length] = '\\';
			destination[length + 1] = 'n';
			length += 2;
		} else if (character == '\r') {
			destination[length] = '\\';
			destination[length + 1] = 'r';
			length += 2;
		} else if (character == '"') {
			destination[length] = '\\';
			destination[length + 1] = '"';
			length += 2;
		} else {
			destination[length] = character;
			length++;
		}
	}

	destination[length] = '\0';
}

void TopgunEngine_v1_2::iniReadString(byte obfuscation, int32 stringId, const char *key, const char *section) {
	char *destination = getStringFromId(stringId);
	if (!destination)
		return;

	char buffer[TG_INI_V2_0_7_BUFFER_SIZE];
	uint16 bufferSize = TG_INI_V1_2_BUFFER_SIZE;
	uint16 readSize = TG_INI_V1_2_BUFFER_SIZE;

	if (_version >= kVersionV2_0_7) {
		bufferSize = TG_INI_V2_0_7_BUFFER_SIZE;
		readSize = TG_INI_V2_0_7_READ_SIZE;
	} else if (is32Bit()) {
		bufferSize = TG_INI_V2_0_6_BUFFER_SIZE;
		readSize = TG_INI_V2_0_6_READ_SIZE;
	}

	if (getPrivateProfileString(section, key, buffer, readSize) == 0)
		return;

	// From 1.2.8 to 1.2.11 the stored string is copied as it is, although it is escaped when written; Djali Bowling
	// and the Game Shots edition of Upsy Daisy still unescape it
	bool gameShots = (getGameId() == "upsydaisy" && Common::String(_gameDescription->extra) == "Game Shots");

	if (_version >= kVersionV1_2_1 && (_version < kVersionV1_2_8 || _version >= kVersionV1_2_12 || getGameId() == "djalibowling" || gameShots)) {
		char unescaped[TG_INI_V2_0_7_BUFFER_SIZE];
		unescapeIniString(unescaped, bufferSize, buffer);
		Common::strlcpy(buffer, unescaped, bufferSize);
	}

	if (obfuscation != 0)
		decodeIniString((byte)key[0], buffer);

	uint32 size = TG_INI_V1_2_COPY_SIZE;

	if (_version >= kVersionV2_0_7)
		size = TG_INI_V2_0_7_COPY_SIZE;
	else if (is32Bit())
		size = TG_INI_V2_0_6_COPY_SIZE;

	if (isConstantString(stringId) && strlen(buffer) >= getStringRoom(stringId) && getStringRoom(stringId) < size) {
		warning("TopgunEngine_v1_2::iniReadString(): the value does not fit in the string %d", stringId);
		size = getStringRoom(stringId);
	}

	Common::strlcpy(destination, buffer, size);
}

bool TopgunEngine_v1_2::iniReadInt(byte obfuscation, int32 &number, const char *key, const char *section) {
	char buffer[TG_INI_V2_0_7_BUFFER_SIZE];
	uint16 readSize = is32Bit() ? TG_INI_V2_0_6_READ_SIZE : TG_INI_V1_2_BUFFER_SIZE;

	if (_version >= kVersionV2_0_7)
		readSize = TG_INI_V2_0_7_READ_SIZE;

	if (getPrivateProfileString(section, key, buffer, readSize) == 0)
		return false;

	if (obfuscation != 0)
		decodeIniString((byte)key[0], buffer);

	number = wrapValue((int32)parseIniInteger(buffer));
	return true;
}

void TopgunEngine_v1_2::iniWriteStringEncoded(byte obfuscation, int32 stringId, const char *key, const char *section) {
	const char *value = getStringFromId(stringId);
	if (!value)
		return;

	char escaped[TG_INI_V2_0_7_BUFFER_SIZE];
	uint16 escapedSize = is32Bit() ? TG_INI_V2_0_6_BUFFER_SIZE : TG_INI_V1_2_4_STRING_SIZE;
	uint16 copySize = is32Bit() ? TG_INI_V2_0_6_COPY_SIZE : TG_INI_V1_2_COPY_SIZE;

	if (_version >= kVersionV2_0_7) {
		escapedSize = TG_INI_V2_0_7_BUFFER_SIZE;
		copySize = TG_INI_V2_0_7_COPY_SIZE;
	}

	if (_version >= kVersionV1_2_1) {
		escapeIniString(escaped, escapedSize, value);
		value = escaped;
	}

	char buffer[TG_INI_V2_0_7_BUFFER_SIZE];

	if (obfuscation != 0) {
		Common::strlcpy(buffer, value, copySize);
		encodeIniString((byte)key[0], buffer);
		value = buffer;
	}

	// A value made only of spaces removes the key
	if (_version >= kVersionV1_2_7_2) {
		const char *first = value;

		while (*first == ' ')
			first++;

		if (*first == '\0')
			value = nullptr;
	}

	writePrivateProfileString(section, key, value);
}

void TopgunEngine_v1_2::iniWriteInt(byte obfuscation, int32 value, const char *key, const char *section) {
	Common::String number = Common::String::format("%d", signedValue(value));

	char buffer[TG_INI_V1_2_BUFFER_SIZE];
	Common::strlcpy(buffer, number.c_str(), TG_INI_V1_2_BUFFER_SIZE);

	if (obfuscation != 0)
		encodeIniString((byte)key[0], buffer);

	writePrivateProfileString(section, key, buffer);
}

void TopgunEngine_v1_2::o_iniAccess(const byte *record) {
	const char *section;
	uint16 keyOffset = TG_INI_V1_2_RECORD_KEY;
	uint16 sectionOffset = TG_INI_V1_2_RECORD_SECTION;
	uint16 obfuscationOffset = TG_INI_V1_2_RECORD_OBFUSCATION;
	uint16 stringModeOffset = TG_INI_V1_2_RECORD_STRING_MODE;

	if (is32Bit()) {
		keyOffset = TG_INI_V2_0_6_RECORD_KEY;
		sectionOffset = TG_INI_V2_0_6_RECORD_SECTION;
		obfuscationOffset = TG_INI_V2_0_6_RECORD_OBFUSCATION;
		stringModeOffset = TG_INI_V2_0_6_RECORD_STRING_MODE;
	}

	if (readResourceField(record + sectionOffset) != 0)
		section = getStringFromId(readResourceField(record + sectionOffset));
	else
		section = !_containerTitle.empty() ? _containerTitle.c_str() : _appTitle.c_str();

	const char *key = getStringFromId(readResourceField(record + keyOffset));
	if (!section || !key)
		return;

	byte obfuscation = record[obfuscationOffset];
	int32 value = readResourceField(record + TG_INI_V1_2_RECORD_VALUE);

	uint16 writeOpcode = kOpV1_2IniWrite;
	if (_version >= kVersionV2_0)
		writeOpcode = kOpV2_0IniWrite;

	if (scriptOpcode(record) == writeOpcode) {
		if (record[stringModeOffset] != 0)
			iniWriteStringEncoded(obfuscation, value, key, section);
		else {
			int32 number = readVariable(value);

			iniWriteInt(obfuscation, number, key, section);

			if (!_controlProfiles.empty() && obfuscation == 0)
				controlKeyWritten(section, key, signedValue(number));
		}
	} else if (record[stringModeOffset] == 0) {
		int32 number;

		if (iniReadInt(obfuscation, number, key, section))
			writeVariable(value, number);
	} else if (!isConstantString(value)) {
		iniReadString(obfuscation, value, key, section);
	}
}

void TopgunEngine_v1_2::o_flushIni(const byte *record) {
	const char *section;

	if (readResourceField(record + 2) != 0)
		section = getStringFromId(readResourceField(record + 2));
	else
		section = !_containerTitle.empty() ? _containerTitle.c_str() : _appTitle.c_str();

	if (section) {
		writePrivateProfileString(section, nullptr, nullptr);

		if (!_controlProfiles.empty() && controlsSupported())
			controlSectionFlushed(section);
	}
}

void TopgunEngine_v1_2::o_backupIni() {
	Common::SaveFileManager *saveFileManager = g_system->getSavefileManager();

	Common::InSaveFile *source = saveFileManager->openForLoading(getIniFileName());
	if (!source)
		return;

	Common::OutSaveFile *destination = saveFileManager->openForSaving(makeUniqueBackupFileName(), false);
	if (destination) {
		copyFileBlocks(source, destination);
		delete destination;
	}

	delete source;
}

void TopgunEngine_v1_2::saveScreenSaverTimes() {
	uint32 elapsed = (getEngineMillis() - _startTick) / 1000;

	char buffer[TG_INI_V1_2_BUFFER_SIZE];

	if (getPrivateProfileString(_appTitle.c_str(), "ScreenSaver2", buffer, TG_INI_V1_2_BUFFER_SIZE) != 0) {
		decodeIniString(TG_INI_V1_2_SCREEN_SAVER_KEY, buffer);

		uint32 previous = 0;
		if (parseIniHexadecimal(buffer, previous))
			elapsed += previous;
	}

	Common::String start = Common::String::format("%x", _startTick / 1000);
	writePrivateProfileString(_appTitle.c_str(), "ScreenSaver1", start.c_str());

	Common::String total = Common::String::format("%x", elapsed);
	Common::strlcpy(buffer, total.c_str(), TG_INI_V1_2_BUFFER_SIZE);
	encodeIniString(TG_INI_V1_2_SCREEN_SAVER_KEY, buffer);
	writePrivateProfileString(_appTitle.c_str(), "ScreenSaver2", buffer);
}

byte TopgunEngine_v1_2::decodeRegistryByte(byte value) {
	byte result = 0;

	for (int i = 0; i < ARRAYSIZE(kRegistryDecodeMasks); i++) {
		if ((value & (1 << i)) != 0)
			result |= kRegistryDecodeMasks[i];
	}

	return result;
}

byte TopgunEngine_v1_2::encodeRegistryByte(byte value) {
	byte result = 0;

	for (int i = 0; i < ARRAYSIZE(kRegistryEncodeMasks); i++) {
		if ((value & (1 << i)) != 0)
			result |= kRegistryEncodeMasks[i];
	}

	return result;
}

uint32 TopgunEngine_v1_2::decodeRegistryDword(uint32 value) {
	uint32 first = decodeRegistryByte((byte)value);
	uint32 second = decodeRegistryByte((byte)(value >> 8));
	uint32 third = decodeRegistryByte((byte)(value >> 16));
	uint32 fourth = decodeRegistryByte((byte)(value >> 24));

	return (third | (first << 8) | (fourth << 16) | (second << 24)) + TG_REGISTRY_V2_0_6_DWORD_BIAS;
}

uint32 TopgunEngine_v1_2::encodeRegistryDword(uint32 value) {
	uint32 biased = value - TG_REGISTRY_V2_0_6_DWORD_BIAS;

	uint32 first = encodeRegistryByte((byte)biased);
	uint32 second = encodeRegistryByte((byte)(biased >> 8));
	uint32 third = encodeRegistryByte((byte)(biased >> 16));
	uint32 fourth = encodeRegistryByte((byte)(biased >> 24));

	return second | (fourth << 8) | (first << 16) | (third << 24);
}

Common::String TopgunEngine_v1_2::escapeRegistryText(const char *text) {
	Common::String escaped;

	for (const byte *source = (const byte *)text; *source != 0; source++) {
		byte character = *source;
		bool reserved = (character < ' ' || character > '~' || character == '%' || character == '=' || character == '['
				|| character == '#');

		if (character == ' ' && (source == (const byte *)text || source[1] == 0))
			reserved = true;

		if (reserved)
			escaped += Common::String::format("%%%02X", character);
		else
			escaped += (char)character;
	}

	return escaped;
}

Common::String TopgunEngine_v1_2::unescapeRegistryText(const char *text) {
	Common::String result;

	while (*text != '\0') {
		if (text[0] == '%' && Common::isXDigit(text[1]) && Common::isXDigit(text[2])) {
			char digits[3] = { text[1], text[2], '\0' };
			uint32 character = 0;

			parseIniHexadecimal(digits, character);
			result += (char)character;
			text += 3;
		} else {
			result += *text;
			text++;
		}
	}

	return result;
}

Common::String TopgunEngine_v1_2::makeRegistryConfigName(const char *key, const char *valueName) const {
	Common::String name = TG_REGISTRY_CONFIG_PREFIX;
	const char *separator = nullptr;

	if (getGameId().hasPrefix("barney"))
		separator = strrchr(key, '\\');

	if (separator && separator[1] != '\0')
		name += escapeRegistryText(separator + 1) + "_";
	else if (scumm_stricmp(key, TG_REGISTRY_V2_0_6_MESSAGES_KEY) == 0)
		name += TG_REGISTRY_CONFIG_MESSAGES_PREFIX;
	else if (scumm_stricmp(key, TG_REGISTRY_PLUGIN_ACTIVE_KEY) == 0)
		name += TG_REGISTRY_CONFIG_ACTIVE_PREFIX;
	else if (scumm_stricmp(key, TG_REGISTRY_PLUGIN_SCRAPBOOK_KEY) == 0)
		name += TG_REGISTRY_CONFIG_SCRAPBOOK_PREFIX;

	return name + escapeRegistryText(valueName);
}

void TopgunEngine_v1_2::registryReadString(const char *subKey, const char *key, const char *valueName, char *destination, int32 obfuscation) {
	if (destination)
		destination[0] = '\0';

	if (!subKey || !key || !valueName || !destination)
		return;

	uint32 dataSize = (_version >= kVersionV2_0_7) ? TG_REGISTRY_V2_0_7_DATA_SIZE : TG_REGISTRY_V2_0_6_DATA_SIZE;

	Common::String stored;
	if (valueName[0] != '\0' && ConfMan.getActiveDomain()->tryGetVal(makeRegistryConfigName(key, valueName), stored)) {
		Common::String text = unescapeRegistryText(stored.c_str());

		if (text.size() < dataSize)
			Common::strlcpy(destination, text.c_str(), dataSize);
	}

	if (obfuscation != 0) {
		char buffer[TG_REGISTRY_V2_0_7_DATA_SIZE + 1];

		Common::strlcpy(buffer, destination, dataSize);
		decodeIniString((byte)key[0], buffer);
		Common::strlcpy(destination, buffer, dataSize);
	}
}

void TopgunEngine_v1_2::registryReadDword(const char *subKey, const char *key, const char *valueName, int32 address, int32 obfuscation) {
	if (!subKey || !key || !valueName)
		return;

	Common::String stored;
	bool found = (valueName[0] != '\0' && ConfMan.getActiveDomain()->tryGetVal(makeRegistryConfigName(key, valueName), stored));

	if (!found && obfuscation == 0)
		return;

	if (address == 0) {
		if (obfuscation != 0)
			warning("TopgunEngine_v1_2::registryReadDword(): there is no destination to decode");

		return;
	}

	uint32 number;

	if (found) {
		char *end = nullptr;
		number = (uint32)strtol(stored.c_str(), &end, 10);

		if (end == stored.c_str() || *end != '\0') {
			warning("TopgunEngine_v1_2::registryReadDword(): the stored value '%s' of '%s' is not a number", stored.c_str(), valueName);
			return;
		}
	} else {
		number = (uint32)readAddress(address);
	}

	if (obfuscation != 0)
		number = decodeRegistryDword(number);

	writeAddress(address, (int32)number);
}

void TopgunEngine_v1_2::registryWriteString(const char *subKey, const char *key, const char *valueName, const char *value, int32 obfuscation) {
	if (!subKey || !key || !valueName || !value)
		return;

	if (valueName[0] == '\0') {
		warning("TopgunEngine_v1_2::registryWriteString(): deleting the group '%s' is not supported", key);
		return;
	}

	Common::String name = makeRegistryConfigName(key, valueName);

	if (value[0] == '\0') {
		ConfMan.getActiveDomain()->erase(name);
	} else {
		char buffer[TG_REGISTRY_V2_0_7_ENCODED_SIZE];

		if (obfuscation != 0) {
			Common::strlcpy(buffer, value, (_version >= kVersionV2_0_7) ? TG_REGISTRY_V2_0_7_DATA_SIZE : TG_REGISTRY_V2_0_6_DATA_SIZE);
			encodeIniString((byte)key[0], buffer);
			value = buffer;
		}

		ConfMan.getActiveDomain()->setVal(name, escapeRegistryText(value));
	}

	ConfMan.flushToDisk();
}

void TopgunEngine_v1_2::registryWriteDword(const char *subKey, const char *key, const char *valueName, uint32 value, int32 removeValue, int32 obfuscation) {
	if (!subKey || !key || !valueName)
		return;

	if (valueName[0] == '\0') {
		warning("TopgunEngine_v1_2::registryWriteDword(): deleting the group '%s' is not supported", key);
		return;
	}

	Common::String name = makeRegistryConfigName(key, valueName);

	if (removeValue != 0) {
		ConfMan.getActiveDomain()->erase(name);
	} else {
		if (obfuscation != 0)
			value = encodeRegistryDword(value);

		ConfMan.getActiveDomain()->setVal(name, Common::String::format("%d", (int32)value));
	}

	ConfMan.flushToDisk();
}

bool TopgunEngine_v1_2::registryReadBinary(const char *key, const char *valueName, Common::Array<byte> &data) {
	data.clear();

	Common::String stored;
	if (!ConfMan.getActiveDomain()->tryGetVal(makeRegistryConfigName(key, valueName), stored))
		return false;

	if (!Common::b64Validate(stored)) {
		warning("TopgunEngine_v1_2::registryReadBinary(): the stored value of '%s' is not valid", valueName);
		return false;
	}

	uint32 characters = 0;
	for (uint32 i = 0; i < stored.size(); i++) {
		if (stored[i] != '=')
			characters++;
	}

	data.resize(characters * 3 / 4);

	if (!data.empty())
		Common::b64DecodeData(stored, &data[0]);

	return true;
}

void TopgunEngine_v1_2::registryWriteBinary(const char *key, const char *valueName, const byte *data, uint32 size) {
	Common::Array<byte> copy(data, size);

	ConfMan.getActiveDomain()->setVal(makeRegistryConfigName(key, valueName), Common::b64EncodeData(copy.data(), size));
	ConfMan.flushToDisk();
}

void TopgunEngine_v1_2::registryDeleteValue(const char *key, const char *valueName) {
	ConfMan.getActiveDomain()->erase(makeRegistryConfigName(key, valueName));
	ConfMan.flushToDisk();
}

bool TopgunEngine_v1_2::compareRegistryValueNames(const Common::String &first, const Common::String &second) {
	return first.compareToIgnoreCase(second) < 0;
}

void TopgunEngine_v1_2::registryListValueNames(const char *key, Common::StringArray &names) const {
	Common::String prefix = makeRegistryConfigName(key, "");
	const Common::ConfigManager::Domain *domain = ConfMan.getActiveDomain();

	names.clear();

	for (Common::ConfigManager::Domain::const_iterator entry = domain->begin(); entry != domain->end(); ++entry) {
		if (entry->_key.hasPrefixIgnoreCase(prefix))
			names.push_back(unescapeRegistryText(entry->_key.c_str() + prefix.size()));
	}

	Common::sort(names.begin(), names.end(), compareRegistryValueNames);
}

bool TopgunEngine_v1_2::registryEnumValue(const char *key, uint32 index, Common::String &valueName) {
	Common::StringArray names;
	registryListValueNames(key, names);

	if (index >= names.size())
		return false;

	valueName = names[index];

	return true;
}

uint32 TopgunEngine_v1_2::registryGetValueCount(const char *key) {
	Common::StringArray names;
	registryListValueNames(key, names);

	return names.size();
}

uint32 TopgunEngine_v1_2::registryGetMaxValueSize(const char *key) {
	Common::StringArray names;
	registryListValueNames(key, names);

	uint32 maxSize = 0;

	for (uint32 i = 0; i < names.size(); i++) {
		Common::Array<byte> data;

		if (registryReadBinary(key, names[i].c_str(), data))
			maxSize = MAX<uint32>(maxSize, data.size());
	}

	return maxSize;
}

} // End of namespace Topgun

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

#ifndef DIRECTOR_UTIL_H
#define DIRECTOR_UTIL_H

#include "common/fs.h"

namespace Graphics {
struct MacMenuItem;
}

namespace Image {
class PICTDecoder;
}

namespace Director {

int castNumToNum(const char *str);
char *numToCastNum(int num);

bool isAbsolutePath(const Common::String &path);

Common::Path toSafePath(const Common::String &path);
Common::String convertPath(const Common::String &path);

Common::String unixToMacPath(const Common::String &path);

Common::String getPath(const Common::String &path, const Common::String &cwd);

Common::Path resolveFSPath(const Common::String &path, const Common::Path &base, bool directory);
Common::Path resolvePathInner(const Common::String &path, const Common::Path &base, bool directory, const char *ext);
Common::Path resolvePath(const Common::String &path, const Common::Path &base, bool directory, const char **exts);
Common::Path resolvePartialPath(const Common::String &path, const Common::Path &base, bool directory, const char **exts);
Common::Path resolvePathWithFuzz(const Common::String &path, const Common::Path &base, bool directory, const char **exts);
Common::Path resolvePartialPathWithFuzz(const Common::String &path, const Common::Path &base, bool directory, const char **exts);
Common::Path findAbsolutePath(const Common::String &path, bool directory = false, const char **exts = nullptr);
// The sorted names in a folder with an absolute path, including saved files
Common::StringArray listFolder(const Common::String &folder, Common::FSNode::ListMode mode);
Common::Path findPath(const Common::Path &path, bool currentFolder = true, bool searchPaths = true, bool directory = false, const char **exts = nullptr);
Common::Path findPath(const Common::String &path, bool currentFolder = true, bool searchPaths = true, bool directory = false, const char **exts = nullptr, Common::String currentPath_ = "");
Common::Path findMoviePath(const Common::String &path, bool currentFolder = true, bool searchPaths = true, Common::String currentPath = "");
Common::Path findXLibPath(const Common::String &path, bool currentFolder = true, bool searchPaths = true);
Common::Path findAudioPath(const Common::String &path, bool currentFolder = true, bool searchPaths = true);

Common::String getFileNameFromModal(bool save, const Common::String &suggested, const Common::String &title, const char *ext = "txt");
Common::String savePrefix();
Common::String getSavedFileName(const Common::String &path);

// Returns the number of the button which was clicked
uint showMessageBox(const Common::String &message, const Common::StringArray &buttons);

// Keys by the numbers of Windows (VK_...), which are also the buttons of the mouse
bool isWindowsKeyDown(int vkCode);
// The movie gets these as if the user did it
void injectWindowsKey(int vkCode, bool down);
void injectMouse(Common::EventType type);

// The modes of the screen as Windows lists them, false after the last one. All have 60 Hz.
bool getDisplayMode(uint number, int &width, int &height, int &depth);

bool hasExtension(Common::String filename);

Common::String getFileName(Common::String path);

Common::String stripMacPath(const char *name);

Common::String convertMacFilename(const char *name);

Common::Path dumpScriptName(const char *prefix, int type, int id, const char *ext);
Common::Path dumpFactoryName(const char *prefix, const char *name, const char *ext);

bool isButtonSprite(SpriteType spriteType);

/** Takes the icon of the item from the open resource files */
void loadMenuIcon(Graphics::MacMenuItem *item);

uint32 macTimeSeed();

class RandomState {
public:
	uint32 _seed;
	uint32 _state;	///< Of the generator before Director 7, which leaves the seed alone
	uint32 _mask;
	uint32 _len;

	RandomState() {
		_seed = _state = _mask = _len = 0;
	}

	void setSeed(uint32 seed, bool runInit = true);
	uint32 getSeed() { return _seed; }
	int32 getRandom(int32 range);

private:
	void init(int len);
	int32 genNextRandom();
	int32 getOldRandom();
	int32 perlin(int32 val);
};

uint32 readVarInt(Common::SeekableReadStream &stream);

Common::SeekableReadStreamEndian *readZlibData(Common::SeekableReadStream &stream, uint32 len, uint32 *outLen, bool bigEndian);

uint16 humanVersion(uint16 ver);

// Of the built-in palettes, like #systemMac. The ID is not changed for unknown ones.
void getPaletteBySymbol(const Common::String &name, CastMemberID &id);
// The other way round, for paletteRef. Palettes in a cast are member references.
Datum getPaletteRef(const CastMemberID &id);

Common::Platform platformFromID(uint16 id);

Common::CodePage getEncoding(Common::Platform platform, Common::Language language);
Common::CodePage detectFontEncoding(Common::Platform platform, uint16 fontId);

int charToNum(Common::u32char_type_t ch);
// The character in UTF-8, some codes are two characters in Japanese
Common::String numToChar(int num);
// A string can end with the first half of a Japanese character and the next one start with the other
Common::String joinStrings(const Common::String &s1, const Common::String &s2);
int compareStringOrder(const Common::String &s1, const Common::String &s2);
// The ASCII character for full-width letters, digits and some signs, others are unchanged
Common::u32char_type_t foldFullWidth(Common::u32char_type_t ch);
// Characters which are equal in Lingo become the same one
// foldsWidth: also the full-width and half-width letters of Japanese
Common::U32String foldString(const Common::String &str, bool foldsWidth = true);
// The same for names of cast members, which differ in some versions
// isLoose: for the second search, which also finds other forms of kana
Common::String foldMemberName(const Common::String &name, bool isLoose = false);
// The position in characters, or U32String::npos
size_t findString(const Common::String &str, const Common::String &substr, bool foldsWidth = true);
bool compareStringEquality(const Common::String &s1, const Common::String &s2);

// Our implementation of strstr() with Director character order

Common::String encodePathForDump(const Common::String &path);

uint getUTF8Length(byte c);
bool isUTF8Char(const byte *data, uint size);
Common::String utf8ToPrintable(const Common::String &str);

Common::String decodePlatformEncoding(Common::String input);

Common::String formatStringForDump(const Common::String &str);

// Sets how this Director draws the pictures of members and files
void setupPictDecoder(Image::PICTDecoder &decoder);

inline byte lerpByte(byte a, byte b, int alpha, int span) {
	int ai = static_cast<int>(a);
	int bi = static_cast<int>(b);
	span = CLIP<int>(span, 1, span);
	alpha = CLIP<int>(alpha, 0, span);
	return static_cast<byte>((bi * alpha + ai * (span - alpha)) / span);
}

inline void lerpPalette(byte *target, const byte *palA, int palALength, const byte *palB, int palBLength, int alpha, int span) {
	for (int i = 0; i < 768; i++) {
		target[i] = lerpByte(
			i < palALength * 3 ? palA[i] : 0,
			i < palBLength * 3 ? palB[i] : 0,
			alpha,
			span
		);
	}
}

} // End of namespace Director

double readAppleFloat80(void *ptr);
void hexdumpIfNotZero(byte *data, int len, const char *prefix);

#endif

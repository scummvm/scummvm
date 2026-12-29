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

#ifndef DIRECTOR_CAST_H
#define DIRECTOR_CAST_H

#include "common/hash-str.h"

namespace Common {
	class ReadStreamEndian;
	class MemoryWriteStream;
	struct Rect;
	class SeekableReadStreamEndian;
}

namespace LingoDec {
	class ChunkResolver;
	struct ScriptContext;
}

namespace Director {

class Accelerator;
class Archive;
struct CastMemberInfo;
class CastMember;
class DirectorEngine;
class Lingo;
struct LingoArchive;
struct Resource;
class ScriptContext;
class Stxt;
class RTE0;
class RTE1;
class RTE2;
class BitmapCastMember;
class FilmLoopCastMember;
class ScriptCastMember;
class ShapeCastMember;
class TextCastMember;
class PaletteCastMember;
class SoundCastMember;
struct ConfigChunk;

typedef Common::HashMap<byte, byte> CharMap;
typedef Common::HashMap<uint16, uint16> FontSizeMap;
struct FontXPlatformInfo {
	Common::Platform fromPlatform; // kPlatformUnknown is for the font names which Lingo sets
	Common::String fromFont;
	Common::String toFont;
	bool remapChars;
	FontSizeMap sizeMap;

	FontXPlatformInfo() : fromPlatform(Common::kPlatformUnknown), remapChars(true) {}
};

// Cross-platform font map, only the lines for the platform of the player
struct FontXPlatformMap {
	Common::Array<FontXPlatformInfo> fonts;
	CharMap charMap; // Letters of the other platform

	// Director 4 to 6 are stricter
	void load(const Common::String &text, bool isOld);
	void loadStandard();

private:
	bool readLine(const Common::String &text, bool isOld);
};

struct FontMapEntry {
	uint16 toFont;
	Common::Platform platform; // Of the font in the file
	bool remapChars;
	FontSizeMap sizeMap;

	FontMapEntry() : toFont(0), platform(Common::kPlatformUnknown), remapChars(true) {}
};
typedef Common::HashMap<uint16, FontMapEntry *> FontMap;

#define NUMTILEPATTERNS 8
struct TilePatternEntry {
	CastMemberID bitmapId;
	Common::Rect rect;
};

int getFrameRateD2(byte rate);

int getMacFont(const Common::String &name);

class Cast {
public:
	Cast(Movie *movie, uint16 castLibID, bool isShared = false, bool isExternal = false, uint32 libResourceId = 1024);
	~Cast();

	void loadArchive();
	void setArchive(Common::SharedPtr<Archive> archive);
	Common::SharedPtr<Archive> getArchive() const { return _castArchive; };
	Movie *getMovie() const { return _movie; }
	void setMovie(Movie *movie);
	Common::String getMacName() const { return _macName; }
	Common::String getCastName() const { return _castName; }
	void setCastName(const Common::String &name) { _castName = name; }

	bool loadConfig();
	uint32 getStageColor() const;
	void loadCast();
	void loadCastDataVWCR(Common::SeekableReadStreamEndian &stream);

	// VideoWorks, in videoworks.cpp
	bool loadConfigVW();
	bool loadConfigAccelerator();
	void loadCastDataVW();
	void loadCastDataAccelerator();
	void loadMacroVW(const Common::U32String &text, int id);
	Common::String loadMenuLineVW(const Common::String &line, int &numCommands);
	Common::SeekableReadStreamEndian *getScoreVW();

	void loadCastData(Common::SeekableReadStreamEndian &stream, uint16 id, Resource *res);
	void loadCastInfo(Common::SeekableReadStreamEndian &stream, uint16 id);
	void loadCastLibInfo(Common::SeekableReadStreamEndian &stream, uint16 id);
	void loadCastReferences(Common::SeekableReadStreamEndian &stream);
	void loadLingoContext(Common::SeekableReadStreamEndian &stream);
	void loadExternalSound(Common::SeekableReadStreamEndian &stream);
	void loadSord(Common::SeekableReadStreamEndian &stream);
	bool importFileInto(int castId, const Common::Path &path, bool isTrimmed = true, bool isLinked = false, const CastMember *kept = nullptr, bool isDithered = false);
	// The content of a file. The type is a file name or only its ending
	bool importData(int castId, const Common::Array<byte> &data, const Common::String &type);
	bool setMemberFile(int castId, const Common::String &file);
	void unlinkMember(int castId);
	void setLinkedFile(int castId, const Common::String &file);

	// Saving
	void updateConfig(Common::Array<byte> &config, uint16 first, uint16 last);
	void updateSettings(Common::Array<byte> &config);
	bool isEdited() const;
	bool hasUnsavableChanges();
	bool hasUncompiledScripts();
	void writeCastInfo(Common::SeekableWriteStream *writeStream, uint32 castId);

	int getCastSize();
	int getCastMaxID();
	int getNextUnusedID();
	Common::Rect getCastMemberInitialRect(int castId);
	void setCastMemberModified(int castId);
	CastMember *setCastMember(int castId, CastMember *cast);
	// Replaces the slot by an empty member, returns nullptr for unknown types
	CastMember *createCastMember(int castId, const Common::String &type);
	uint16 getMappedFont(uint16 id) const;
	bool duplicateCastMember(CastMember *source, CastMemberInfo *info, int targetId);
	void setCastMemberMedia(CastMember *media, int castId);
	bool eraseCastMember(int castId);
	void removeMemberScript(int castId);
	void createTextMember(int castId, Common::SeekableReadStream &file);
	CastMember *getCastMember(int castId, bool load = true);
	int castLibFromReference(int reference) const;
	int castLibToReference(int castLib) const;
	CastMember *getCastMemberByNameAndType(const Common::String &name, CastType type);
	CastMember *getCastMemberByScriptId(int scriptId);
	int getCastIdByScriptId(uint32 scriptId) const;
	CastMemberInfo *getCastMemberInfo(int castId);
	CastMemberInfo *addCastMemberInfo(int castId);
	const Stxt *getStxt(int castId);
	Common::String getLinkedPath(int castId);
	Common::String getVideoPath(int castId);
	Common::SeekableReadStreamEndian *getResource(uint32 tag, uint32 id);
	void rebuildCastNameCache();

	// release all castmember's widget, should be called when we are changing movie.
	// because widget is handled by channel, thus we should clear all of those run-time info when we are switching the movie. (because we will create new widgets for cast)
	void releaseCastMemberWidget();

	void dumpScript(const char *script, ScriptType type, uint16 id);

	Common::CodePage getFileEncoding();
	Common::U32String decodeString(const Common::String &str);
	Common::String encodeString(const Common::String &str);	// From UTF-8

	// The name of a font on the platform of the player. The entry gets how to convert its sizes and letters
	Common::String mapFontName(Common::Platform platform, const Common::String &name, FontMapEntry &entry) const;
	// Text in a font of the file, toFont is what getMappedFont() returns for the font
	Common::U32String decodeFontText(const Common::String &text, uint16 id, uint16 toFont);
	Common::String encodeFontText(const Common::U32String &text, uint16 id, uint16 toFont);
	// The number and the size which a font has in the file, oldId is the number it had there
	uint16 getFileFont(uint16 toFont, uint16 &fontSize, int oldId = -1);

	// Script contexts keep a back-pointer to their owning cast.
	void registerScriptContext(ScriptContext *ctx) { _liveScriptContexts.setVal(ctx, true); }
	void unregisterScriptContext(ScriptContext *ctx) { _liveScriptContexts.erase(ctx); }

	Common::String formatCastSummary(int castId);
	PaletteV4 loadPalette(Common::SeekableReadStreamEndian &stream, int id);

private:
	void loadScriptV2(Common::SeekableReadStreamEndian &stream, uint16 id);
	void loadFontMap(Common::SeekableReadStreamEndian &stream);
	void loadFontMapV4(Common::SeekableReadStreamEndian &stream);
	void addFixedFonts();
	void loadFXmp();
	uint32 getFileLibResourceId() const;
	bool isForeignFont(uint16 id) const;
	bool mapsFontLetters(uint16 id, uint16 toFont) const;
	void loadVWTL(Common::SeekableReadStreamEndian &stream);

	uint32 computeChecksum();
	void setInfoString(Common::Array<Common::Array<byte> > &items, uint index, const Common::String &value, bool pascal = true);

public:
	Common::SharedPtr<Archive> _castArchive;
	Common::Platform _platform;
	uint16 _castLibID;
	uint32 _libResourceId;
	int _preLoadMode; // no-op, everything is always preloaded
	Common::Array<int> _castReferences;	// castLib numbers of the casts which members of this one refer to
	bool _isExternal;
	Common::String _fileName;	// As Lingo has set it, otherwise empty

	Common::HashMap<uint16, Common::String> _newFonts;	// To be added to the font table of the file
	FontXPlatformMap _fontXPlatformMap;
	FontXPlatformMap _defaultFontMap; // Of the player
	FontMap _fontMap;

	bool _isProtected;

	Common::HashMap<int, CastMember *> *_loadedCast;
	Common::HashMap<int, bool> _erasedMembers;	// Also if replaced
	Accelerator *_accelerator = nullptr;	// Has the pictures and the score, if the movie is compiled
	Common::HashMap<int, const Stxt *> _loadedStxts;
	Common::HashMap<uint, const RTE0 *> _loadedRTE0s;
	Common::HashMap<uint, const RTE1 *> _loadedRTE1s;
	Common::HashMap<uint, const RTE2 *> _loadedRTE2s;
	uint16 _castIDoffset;

	Common::Rect _movieRect;
	TilePatternEntry _tiles[kNumBuiltinTiles];

	LingoArchive *_lingoArchive;

	LingoDec::ScriptContext *_lingodec = nullptr;
	LingoDec::ChunkResolver *_chunkResolver = nullptr;

	uint16 _castArrayStartForChecksum;
	uint16 _castArrayEndForChecksum;

	/* Config Data to be saved */
	/*  0 */ uint16 _len;
	/*  2 */ uint16 _fileVersion;
	/*  4, 6, 8, 10 */ Common::Rect _checkRect;
	/* 12 */ uint16 _castArrayStart;
	/* 14 */ uint16 _castArrayEnd;
	/* 16 */ byte _readRate;	// Since D7: bit 0 keeps the ink limitations of D6
	/* 17 */ byte _lightswitch;

	// Director 6 and below
		/* 18 */ int16 _unk1;	// Mentioned in ProjectorRays as preD7field11

	// Director 7 and above: stageColorG at byte 18, stageColorB at byte 19;
	// _unk1 keeps the raw 16-bit value for the VWCF checksum and save.
		/* 18 */ uint8 _D7stageColorG = 0;
		/* 19 */ uint8 _D7stageColorB = 0;

	/* 20 */ uint16 _commentFont;
	/* 22 */ uint16 _commentSize;
	/* 24 */ uint16 _commentStyle;

	// Director 6 and below
		/* 26 */ uint16 _stageColor;
	// Director 7 and above: stageColorIsRGB at byte 26, stageColorR at
	// byte 27; _stageColor keeps the raw 16-bit value for checksum and save.
		/* 26 */ uint8 _D7stageColorIsRGB = 0;
		/* 27 */ uint8 _D7stageColorR = 0;

	/* 28 */ uint16 _bitdepth;
	/* 30 */ uint8 _field17;
	/* 31 */ uint8 _field18;
	/* 32 */ int32 _field19;
	/* 36 */ int16 _version;
	/* 38 */ int16 _movieDepth;
	/* 40 */ int32 _field22;
	/* 44 */ int32 _windowTemplateType;	// D10+
	/* 48 */ int32 _windowTemplateBorder;	// D10+, 1 is a line
	/* 52 */ int8 _field25;
	/* 53 */ uint8 _field26;
	/* 54 */ int16 _frameRate;
	byte _frameTicks; // Ticks per frame up to Director 2, 0 if not known
	/* 56 */ int16 _platformID;
	/* 58 */ int16 _protection;
	/* 60 */ int32 _field29;
	/* 64 */ uint32 _checksum;
	/* 68 */ uint16 _field30;	// Marked as remnants in ProjectorRays
	/* 70 */ uint16 _defPaletteNum = 0; // _defaultPalette before D5, unused later
	/* 72 */ uint32 _chunkBaseNum = 0;
	/* 76 */ CastMemberID _defaultPalette;

	/****** since D6.0 *******/
	/* 80 */ int8 _netUnk1 = 0;
	/* 81 */ int8 _netUnk2 = 0;
	/* 82 */ int16 _netPreloadNumFrames = 0;

	/****** post D9-D10 *******/
	/* 84 */ uint32 _windowFlags = kWindowFlagsDefault;
	/* 88 */ CastMemberID _windowIconId = CastMemberID(0, 0);
	/* 92 */ CastMemberID _windowMaskId = CastMemberID(0, 0);
	/* 96 */ CastMemberID _windowDragRegionMaskId = CastMemberID(0, 0);
	bool _hasChangedSettings = false;

	/* 100 */ // End of config

private:
	bool importStream(int castId, Common::SeekableReadStream &file, const Common::Path &path, bool isTrimmed, bool isLinked, const CastMember *kept, bool isDithered = false);

	DirectorEngine *_vm;
	Lingo *_lingo;
	Movie *_movie;

	bool _isShared;
	bool _loadMutex;
	Common::Array<CastMember *> _loadQueue;

	Common::String _macName;
	Common::String _castName;

	Common::HashMap<uint16, CastMemberInfo *> _castsInfo;
	Common::HashMap<Common::String, int, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _castsNames;
	Common::HashMap<uint16, int> _castsScriptIds;

	Common::HashMap<ScriptContext *, bool> _liveScriptContexts;

};

} // End of namespace Director

#endif

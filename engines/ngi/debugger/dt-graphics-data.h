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

#ifndef NGI_DT_GRAPHICS_DATA_H
#define NGI_DT_GRAPHICS_DATA_H

#include "common/array.h"
#include "common/str.h"

namespace Graphics {
class ManagedSurface;
}

// The data layer of the Graphics tool: no ImGui in here, everything is plain data (see
// docs/debugtools-graphics.md)

namespace NGI {

class Scene;
class Texture;
struct Palette;

namespace DT {

/** What a member of an NL archive is, as far as the Graphics tool is concerned */
enum GfxKind {
	kGfxOther,  // sound, movement table, queue, font ...
	kGfxBitmap, // pixels, then a 32 byte bitmap header at the end (Texture::getDibInfo): DIB, STA, phases
	kGfxTga,    // a TGA file (lostpilots, vladimir)
	kGfxPng,    // a PNG file (the XML engine, 201501 on)
	kGfxPalette // a .COL file: 256 words of 32 bit, the low 16 bit are RGB 565
};

/** A member of an NL archive: the file allocation table entry and what the header at its end
 * says */
struct GfxMember {
	Common::String name; // windows-1251
	uint32 pos = 0;
	uint32 size = 0;
	uint32 flags = 0;
	uint32 extVal = 0;
	GfxKind kind = kGfxOther;
	// the bitmap header of a kGfxBitmap
	uint32 type = 0;
	int width = 0;
	int height = 0;
};

/** One .nl (or .nls) archive of the game folder: the table is read when it is opened, the kinds
 * when asked for */
struct GfxArchive {
	Common::String name;
	uint32 fileSize = 0;
	bool valid = false;
	bool classified = false;
	Common::Array<GfxMember> members;
	/** the indexes of the members of a kind other than kGfxOther (after classify) */
	Common::Array<uint> pictures;
	Common::Array<uint> palettes;

	int findMember(const Common::String &member) const;
};

/** The names of the .nl and .nls files of the game folder, sorted */
Common::Array<Common::String> gfxListArchives();
/** The archive by its file name (opened and kept, the pointer stays valid until gfxCleanup) or
 * null */
GfxArchive *gfxOpenArchive(const Common::String &name);
/** Sorts the members of the archive into pictures, palettes and others (reads the last 32 bytes
 * of the possible pictures) */
void gfxClassify(GfxArchive &archive);
/** The bytes of a member (false: the archive cannot be read) */
bool gfxReadMember(const GfxArchive &archive, uint index, Common::Array<byte> &data);
/** The archive that has a member of that name; the archive of the scene is tried first */
GfxArchive *gfxFindMemberArchive(const Common::String &member, int sceneId, int &memberIndex);
/** The name of the archive of a scene in this game ("0301.nl", "00000301.nl") or an empty string */
Common::String gfxSceneArchiveName(int sceneId);
/** The PNG pictures that the XML engine finds (SearchMan), sorted */
Common::Array<Common::String> gfxListPngFiles();
/** Frees what the data layer holds: the archive tables and the open file */
void gfxCleanup();

/** A palette as the engine keeps it: 256 words, the low 16 bit RGB 565 (Palette::pal) */
struct GfxPalette {
	Common::String name;
	uint count = 0;
	uint32 words[256];
	/** The words hold 0x00RRGGBB (the games of the Ngi32 library), not RGB 565 */
	bool rgb888 = false;

	GfxPalette() {
		for (int i = 0; i < 256; i++)
			words[i] = 0;
	}

	/** 0xAARRGGBB of the entry, expanded like Bitmap::convertPalette */
	uint32 argb(uint index) const;
	void setGray();
};

/** The facts about a picture that the window lists and the self test logs */
struct GfxFacts {
	Common::String archive;
	Common::String member;
	Common::String format; // "NGI bitmap", "TGA", "PNG"
	uint32 fileSize = 0;
	uint32 pos = 0;
	uint32 fatFlags = 0;
	uint32 extVal = 0;
	// the header of an NGI bitmap
	bool hasHeader = false;
	int bitmapX = 0;
	int bitmapY = 0;
	int headerWidth = 0;
	int headerHeight = 0;
	uint32 type = 0;
	Common::String typeName; // "CB 80 08"
	uint32 dataSize = 0;
	uint32 bitmapFlags = 0;
	int flipping = 0; // the Bitmap of the engine after load: no flip, the engine flips at draw time
	// the pixels
	bool indexed = false;
	bool hasMask = false;
	bool hasAlpha = false;
	bool keyed = false; // the file says that a color is transparent
	int keyIndex = -1;
	Common::String palette; // where the colors came from
	Common::String note;
};

/** A decoded picture: 0xAARRGGBB, the top row first; indexed pictures keep their indexes and
 * palette */
struct GfxPicture {
	int width = 0;
	int height = 0;
	bool indexed = false;
	Common::Array<uint32> pixels;
	Common::Array<byte> indices;
	Common::Array<byte> mask;
	GfxPalette palette;
	GfxFacts facts;

	bool valid() const { return width > 0 && height > 0 && pixels.size() == (uint)(width * height); }
	/** FNV-1a of the pixels: a regression check */
	uint32 checksum() const;
};

/** Which palette an 8 bit picture is decoded with (a 16 bit or 32 bit picture has its own
 * colors) */
struct GfxPaletteChoice {
	enum Kind {
		kAuto,    // the own palette, else the one of the scene, else the first .COL of the archive, else gray
		kGray,
		kArchive, // the .COL member `member` of the archive `archive`
		kScene    // the palette in `scene`
	};

	Kind kind = kAuto;
	Common::String archive;
	Common::String member;
	GfxPalette scene;
};

/** Decodes the bytes of a member or file by its name: NGI bitmap, TGA or PNG. Returns false and
 * an error text when it cannot. `own` is the palette of the texture (size 0 = none) */
bool gfxDecode(const Common::String &archive, const Common::String &member, const byte *data, uint size,
	const GfxPalette *own, const GfxPaletteChoice &choice, GfxPicture &out, Common::String &error);
/** The same, reading the member from the archive (or from SearchMan when the archive name is
 * empty) */
bool gfxLoadPicture(const Common::String &archive, const Common::String &member, const GfxPalette *own,
	const GfxPaletteChoice &choice, GfxPicture &out, Common::String &error);
/** The palette of the .COL member */
bool gfxLoadPalette(const Common::String &archive, const Common::String &member, GfxPalette &out);
/** "CB 80 08": two letters and two hex bytes */
Common::String gfxTypeName(uint32 type);
/** The bit flags of a bitmap as words */
Common::String gfxFlagsText(uint32 flags);

/** A picture of the scene: where it is in the tree and where its pixels are */
struct GfxSceneEntry {
	Common::String group;  // "Pictures", "Big pictures", "Statics of 123 name", "Movements of 123 name"
	Common::String label;  // "Phase 3", "7 title"
	Common::String member; // the file in the archive (windows-1251), a PNG path of the XML engine
	int sceneId = 0;       // the archive of the scene the object came from
	int textureX = 0;
	int textureY = 0;
	int textureZ = 0;
	int alpha = -1;
	bool ownPalette = false;
	GfxPalette palette;
	Common::String info;   // short facts of the object (statics id, phase delay ...)
};

struct GfxSceneInfo {
	/** the archive of the scene when it is not found by the id of the scene (repositories) */
	int archiveId = 0;
	int sceneId = 0;
	Common::String name;
	GfxPalette palette; // the palette of the scene (Background::_palette), count 0 = none
	Common::Array<GfxSceneEntry> entries;
	uint sceneCount = 0; // size of the object lists, to see that the scene changed
};

/** The places that the scene pictures come from: 0 is the current scene, then the loaded
 * repositories of lostpilots and vladimir (their scenes are not the current scene of the
 * engine), then the scenes of the project of a game that keeps several of them */
Common::Array<Common::String> gfxSceneSources();
/** Reads a source: its pictures, big pictures and the statics and movement phases of every
 * animation. Returns false when there is nothing (no scene, repository gone). Nothing of the
 * scene is kept. */
bool gfxCollectScene(GfxSceneInfo &info, int source = 0);
/** The scene id and the object count of the source (cheap), false when there is none */
bool gfxSceneSignature(int &sceneId, uint &count, int source = 0);

/** Reads the pictures of a scene object into the info (dt-graphics-data.cpp); the arcade games
 * call it for their repositories */
void gfxCollectSceneObjects(Scene *scene, int archiveId, GfxSceneInfo &info);
void gfxAddSceneEntry(GfxSceneInfo &info, const GfxSceneEntry &entry);
/** dt-graphics-arcade.cpp: lostpilots and vladimir keep their scenes in repositories */
uint gfxArcadeRepositories(Common::Array<Common::String> &labels);
bool gfxArcadeCollect(GfxSceneInfo &info, uint index);
bool gfxArcadeSignature(uint index, int &sceneId, uint &count);
/** dt-graphics-project.cpp: the scenes the game keeps in memory (keepsLoadedScenes) */
uint gfxProjectScenes(Common::Array<Common::String> &labels);
bool gfxProjectCollect(GfxSceneInfo &info, uint index);
bool gfxProjectSignature(uint index, int &sceneId, uint &count);

/** A 1997 picture (199705) is drawn from its file data and has no decoded surface: it is read again
 * from the archive of the scene and decoded with the palette (null: gray) */
/** The member is a file of the game folder (the loose build, no archive of the scene) */
bool gfxHasLooseFile(const Common::String &member);
bool gfxDecodeTexture(Texture *texture, int sceneId, const Palette *palette, GfxPicture &out);
/** The picture as RGBA (key color and mask: alpha 0), mirrored from left to right if wanted */
void gfxPictureToSurface(const GfxPicture &picture, bool mirror, Graphics::ManagedSurface &out);

/** Writes the picture as RGBA PNG; false when it cannot be written */
bool gfxSavePng(const GfxPicture &picture, const Common::String &fileName);
/** The directory of the PNG files (the save path) as text */
Common::String gfxExportDir();

} // namespace DT
} // namespace NGI

#endif

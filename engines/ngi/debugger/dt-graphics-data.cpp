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
#include "common/archive.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/hashmap.h"
#include "common/memstream.h"
#include "common/system.h"

#include "graphics/managed_surface.h"
#include "graphics/surface.h"
#include "image/png.h"
#include "image/tga.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/ngiarchive.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-archives-data.h"
#include "ngi/debugger/dt-graphics-data.h"

namespace NGI {
namespace DT {

namespace {

// the bitmap types of the archives (Bitmap::decode)
const uint32 kTypeRB = MKTAG('R', 'B', 0, 0);
const uint32 kTypeCB8 = MKTAG('C', 'B', 0, 0);
const uint32 kTypeCB565 = MKTAG('C', 'B', 5, 0x65);
const uint32 kTypeArgbRle = MKTAG('C', 'B', 0x80, 0x08);
const uint32 kTypeArgbRaw = MKTAG('C', 'B', 0x88, 0x88);
const uint32 kTypeRgbRaw = MKTAG('C', 'B', 0x08, 0x88);
const uint32 kTypeNgb = MKTAG(0x4E, 0x47, 0x42, 0);

const uint32 kBitmapKeyFlag = 0x1000000;

const Graphics::PixelFormat kArgb(4, 8, 8, 8, 8, 16, 8, 0, 24);

typedef Common::HashMap<Common::String, GfxArchive *> ArchiveMap;

ArchiveMap *g_archives = nullptr;
Common::Array<Common::String> *g_archiveNames = nullptr;
Common::File *g_file = nullptr;
Common::String *g_fileName = nullptr;

bool knownType(uint32 type) {
	return type == kTypeRB || type == kTypeCB8 || type == kTypeCB565 || type == kTypeArgbRle || type == kTypeArgbRaw || type == kTypeRgbRaw;
}

Common::String extensionOf(const Common::String &name) {
	const int dot = name.findLastOf('.');

	if (dot == (int)Common::String::npos)
		return Common::String();

	Common::String ext = name.substr(dot + 1);
	ext.toUppercase();

	return ext;
}

bool isNonPictureExtension(const Common::String &ext) {
	static const char *const list[] = { "WAV", "MOV", "QU", "ANI", "SC", "NFT", "GGG", "SC2", "SHD", "SLS", "OGG", "MP3", "EFT", "XML", "AVI" };

	for (uint i = 0; i < ARRAYSIZE(list); i++) {
		if (ext == list[i])
			return true;
	}

	return false;
}

bool openFile(const Common::String &name) {
	if (g_file && g_fileName && *g_fileName == name)
		return true;

	delete g_file;
	delete g_fileName;
	g_fileName = nullptr;
	g_file = new Common::File();

	if (!g_file->open(Common::Path(name))) {
		delete g_file;
		g_file = nullptr;

		return false;
	}

	g_fileName = new Common::String(name);

	return true;
}

bool readAt(const Common::String &archive, uint32 pos, uint32 size, byte *dest) {
	if (!openFile(archive))
		return false;

	if (!g_file->seek(pos, SEEK_SET))
		return false;

	return g_file->read(dest, size) == size;
}

// the bytes of a member, unpacked as NGIArchive::createReadStreamForMember does
bool readMemberBytes(const Common::String &archive, const GfxMember &member, Common::Array<byte> &data) {
	Common::Array<byte> packed;

	packed.resize(member.size);

	if (member.size && !readAt(archive, member.pos, member.size, packed.data()))
		return false;

	if (member.flags & (kPackedLzss | kPackedMethod80)) {
		if (member.extVal > 64 * 1024 * 1024)
			return false;

		data.resize(member.extVal);

		if (member.flags & kPackedLzss)
			ngiUnpackLzss(packed.data(), packed.size(), data.data(), data.size());
		else
			ngiUnpackLzhuf(packed.data(), packed.size(), data.data(), data.size());

		return true;
	}

	data = packed;

	return true;
}

// the entries of the file allocation table (NGIArchive::NGIArchive), checked against the file size
void readTable(GfxArchive &archive) {
	if (!openFile(archive.name))
		return;

	archive.fileSize = g_file->size();

	if (archive.fileSize < 32)
		return;

	byte head[32];

	g_file->seek(0, SEEK_SET);
	g_file->read(head, 32);

	const uint count = READ_LE_UINT16(head + 4);
	const uint key = READ_LE_UINT16(head + 20);

	if (!count || 32 + count * 32 > archive.fileSize)
		return;

	byte key1 = key & 0xff;
	byte key2 = (key >> 8) & 0xff;

	Common::Array<byte> fat(count * 32);

	if (g_file->read(fat.data(), fat.size()) != fat.size())
		return;

	for (uint i = 0; i < fat.size(); i++) {
		key1 = (key1 << 1) ^ key2;
		key2 = (key2 >> 1) ^ key1;

		fat[i] ^= key1;
	}

	archive.members.reserve(count);

	for (uint i = 0; i < count; i++) {
		const byte *entry = fat.data() + i * 32;
		char name[13];

		memcpy(name, entry, 12);
		name[12] = 0;

		GfxMember member;

		member.name = name;
		member.flags = READ_LE_UINT32(entry + 16);
		member.extVal = READ_LE_UINT32(entry + 20);
		member.pos = READ_LE_UINT32(entry + 24);
		member.size = READ_LE_UINT32(entry + 28);

		archive.members.push_back(member);
	}

	archive.valid = true;
}

// the end of the pixels and the header of a picture: the 1997 files have no padding
uint pictureEnd(uint size) {
	return g_ngi->usesEngine1997() ? size : size & ~0xfu;
}

// the header at the end of a picture, as Texture::getDibInfo finds it
bool bitmapHeaderOf(const byte *data, uint size, uint32 &type, int &width, int &height) {
	const uint end = pictureEnd(size);

	if (end < 32)
		return false;

	const byte *head = data + end - 32;

	width = READ_LE_UINT32(head + 8);
	height = READ_LE_UINT32(head + 12);
	type = READ_LE_UINT32(head + 20);

	return knownType(type) && width > 0 && height > 0 && width <= 32768 && height <= 32768;
}

uint32 rgb565ToArgb(uint32 word) {
	static const Graphics::PixelFormat format565(2, 5, 6, 5, 0, 11, 5, 0, 0);
	byte r, g, b;

	format565.colorToRGB(word & 0xffff, r, g, b);

	return 0xff000000u | (r << 16) | (g << 8) | b;
}

Common::String formatName(uint32 value) {
	return Common::String::format("0x%08x", value);
}

// the pixels of a surface of any depth as 0xAARRGGBB; transparent is the color key (-1: none)
void convertSurface(const Graphics::Surface &input, const byte *palette, uint paletteCount, int64 transparent,
		const Graphics::Surface *mask, GfxPicture &out) {
	Graphics::Surface *converted = nullptr;
	const Graphics::Surface *source = &input;

	// 3 byte pixels are made 4 byte first
	if (input.format.bytesPerPixel == 3) {
		converted = input.convertTo(kArgb);
		source = converted;
	}

	const Graphics::Surface &surface = *source;

	out.width = surface.w;
	out.height = surface.h;
	out.pixels.resize(surface.w * surface.h);

	const int bpp = surface.format.bytesPerPixel;

	if (bpp == 1) {
		out.indexed = true;
		out.indices.resize(surface.w * surface.h);
	}

	for (int y = 0; y < surface.h; y++) {
		const byte *row = (const byte *)surface.getBasePtr(0, y);

		for (int x = 0; x < surface.w; x++) {
			uint32 raw;
			byte a = 255, r = 0, g = 0, b = 0;

			if (bpp == 1) {
				raw = row[x];

				out.indices[y * surface.w + x] = raw;

				if (palette && raw < paletteCount) {
					r = palette[raw * 3];
					g = palette[raw * 3 + 1];
					b = palette[raw * 3 + 2];
				} else {
					r = g = b = raw;
				}
			} else if (bpp == 2) {
				raw = ((const uint16 *)row)[x];

				surface.format.colorToARGB(raw, a, r, g, b);
			} else {
				raw = ((const uint32 *)row)[x];

				surface.format.colorToARGB(raw, a, r, g, b);
			}

			if (transparent >= 0 && raw == (uint32)transparent)
				a = 0;

			if (mask && !*((const byte *)mask->getBasePtr(x, y))) {
				a = 0;
				r = g = b = 0;
			}

			out.pixels[y * surface.w + x] = ((uint32)a << 24) | ((uint32)r << 16) | ((uint32)g << 8) | b;
		}
	}

	if (converted) {
		converted->free();
		delete converted;
	}
}

void finishFacts(GfxPicture &picture) {
	picture.facts.indexed = picture.indexed;
	picture.facts.hasAlpha = false;

	for (uint i = 0; i < picture.pixels.size(); i++) {
		if ((picture.pixels[i] >> 24) != 255) {
			picture.facts.hasAlpha = true;

			break;
		}
	}
}

bool decodeBitmap(const byte *data, uint size, const GfxPalette &palette, GfxPicture &out, Common::String &error) {
	const uint end = pictureEnd(size);

	if (end < 32) {
		error = "too small for a bitmap header";

		return false;
	}

	Bitmap bitmap;
	Common::MemoryReadStream header(data + end - 32, 32);

	bitmap.load(&header);

	GfxFacts &facts = out.facts;

	facts.format = "NGI bitmap";
	facts.hasHeader = true;
	facts.bitmapX = bitmap._x;
	facts.bitmapY = bitmap._y;
	facts.headerWidth = bitmap._width;
	facts.headerHeight = bitmap._height;
	facts.type = bitmap._type;
	facts.typeName = gfxTypeName(bitmap._type);
	facts.dataSize = bitmap._dataSize;
	facts.bitmapFlags = bitmap._flags;
	facts.flipping = bitmap._flipping;
	facts.keyed = (bitmap._flags & kBitmapKeyFlag) != 0;
	facts.keyIndex = bitmap._flags & 0xff;

	const uint32 type = bitmap._type;

	if (type == 0) {
		error = "an empty picture: the header has no pixels (type 0)";

		return false;
	}

	if (!knownType(type)) {
		error = "unknown bitmap type " + gfxTypeName(type);

		return false;
	}

	const int width = bitmap._width;
	const int height = bitmap._height;

	if (width <= 0 || height <= 0 || width > 32768 || height > 32768 || (uint64)width * height > 64 * 1024 * 1024) {
		error = Common::String::format("bad size %d x %d", width, height);

		return false;
	}

	const uint pixelBytes = end - 32;
	uint needed = 0;

	if (type == kTypeCB8)
		needed = ((width + 3) & ~3) * height;
	else if (type == kTypeCB565)
		needed = ((2 * width + 3) & ~3) * height;
	else if (type == kTypeArgbRaw || type == kTypeRgbRaw)
		needed = 4 * width * height;
	else if (type == kTypeArgbRle)
		needed = bitmap._dataSize > 0 ? bitmap._dataSize : 0;

	if (type == kTypeArgbRle && (bitmap._dataSize <= 0 || (uint)bitmap._dataSize > pixelBytes)) {
		error = Common::String::format("run length size %d does not fit in %u bytes", bitmap._dataSize, pixelBytes);

		return false;
	}

	if (needed > pixelBytes) {
		error = Common::String::format("%s needs %u bytes of pixels, the file has %u", facts.typeName.c_str(), needed, pixelBytes);

		return false;
	}

	// the zero padding stops an RB stream that has no end mark (the decoder reads words until a zero)
	Common::Array<byte> buffer(pixelBytes + 1024 + 4 * height);

	memcpy(buffer.data(), data, pixelBytes);

	Palette enginePalette;

	enginePalette.size = palette.count;

	for (uint i = 0; i < 256; i++)
		enginePalette.pal[i] = palette.words[i];

	bitmap.decode(buffer.data(), enginePalette);

	if (!bitmap._surface) {
		error = "the decoder made no pixels";

		return false;
	}

	const Graphics::ManagedSurface &surface = *bitmap._surface;
	byte rgb[256 * 3];
	uint rgbCount = 0;

	if (surface.hasPalette()) {
		rgbCount = 256;

		surface.grabPalette(rgb, 0, rgbCount);

		// the engine reads the words as RGB 565: a 0x00RRGGBB palette gives its colors itself
		for (uint i = 0; palette.rgb888 && i < rgbCount; i++) {
			rgb[i * 3] = (palette.words[i] >> 16) & 0xff;
			rgb[i * 3 + 1] = (palette.words[i] >> 8) & 0xff;
			rgb[i * 3 + 2] = palette.words[i] & 0xff;
		}
	}

	int64 transparent = -1;

	if (surface.hasTransparentColor())
		transparent = surface.getTransparentColor();

	convertSurface(surface.rawSurface(), rgb, rgbCount, transparent, bitmap._mask ? &bitmap._mask->rawSurface() : nullptr, out);

	facts.hasMask = bitmap._mask != nullptr;

	if (type == kTypeRgbRaw) {
		// Bitmap::putDib draws CB 08 88 without its alpha
		for (uint i = 0; i < out.pixels.size(); i++)
			out.pixels[i] |= 0xff000000u;

		facts.note = "the alpha byte is ignored by the engine (CB 08 88)";
	}

	if (type == kTypeArgbRle)
		facts.note = "run length coded, decoded to 32 bit";

	if (out.indexed) {
		out.palette = palette;
		facts.palette = palette.name;
	} else {
		facts.palette = "none (the picture has its own colors)";
	}

	return true;
}

// a frame of New Robinson (NGB): palette index pixels, the key colour and gaps are transparent
bool decodeNgb(const byte *data, uint size, const GfxPalette &palette, GfxPicture &out, Common::String &error) {
	Ngb ngb;

	if (!ngb.load(data, size)) {
		error = "not an NGB frame";

		return false;
	}

	const int width = ngb.width();
	const int height = ngb.height();

	if (width <= 0 || height <= 0 || width > 4096 || height > 4096) {
		error = "the corners of the frame are not a picture";

		return false;
	}

	out.width = width;
	out.height = height;

	if (ngb._is565) {
		// the frames of the 2002 DLL may hold the words of an RGB 565 picture
		out.pixels.resize(width * height);

		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				const uint32 value = ngiGetNgbPixel(ngb, ngb._x0 + x, ngb._y0 + y);

				out.pixels[y * width + x] = (value & 0x80000000u) ? 0 : rgb565ToArgb(value);
			}
		}
	} else {
		out.indexed = true;
		out.pixels.resize(width * height);
		out.indices.resize(width * height);

		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				const uint32 value = ngiGetNgbPixel(ngb, ngb._x0 + x, ngb._y0 + y);
				const uint at = y * width + x;

				if (value & 0x80000000u) {
					out.pixels[at] = 0;
					out.indices[at] = ngb._key;
				} else {
					out.pixels[at] = palette.argb(value & 0xff);
					out.indices[at] = value & 0xff;
				}
			}
		}

		out.palette = palette;
	}

	GfxFacts &facts = out.facts;

	facts.format = "NGB frame";
	facts.hasHeader = true;
	facts.bitmapX = ngb._x0;
	facts.bitmapY = ngb._y0;
	facts.headerWidth = width;
	facts.headerHeight = height;
	facts.type = kTypeNgb;
	facts.typeName = ngb._is565 ? "NGB 565" : (ngb._raw ? "NGB raw" : "NGB run length");
	facts.dataSize = size;
	facts.indexed = !ngb._is565;
	facts.keyed = ngb._keyed != 0;
	facts.keyIndex = ngb._key;
	facts.palette = ngb._is565 ? "none (the picture has its own colors)" : palette.name;

	return true;
}

bool decodeTga(const byte *data, uint size, GfxPicture &out, Common::String &error) {
	Common::MemoryReadStream stream(data, size);
	Image::TGADecoder decoder;

	if (!decoder.loadStream(stream)) {
		error = "not a TGA file";

		return false;
	}

	const Graphics::Surface *surface = decoder.getSurface();

	if (!surface) {
		error = "the TGA decoder made no pixels";

		return false;
	}

	const bool palette = decoder.hasPalette();
	int64 transparent = -1;

	if (decoder.hasTransparentColor())
		transparent = decoder.getTransparentColor();

	convertSurface(*surface, palette ? decoder.getPalette().data() : nullptr, palette ? decoder.getPalette().size() : 0, transparent, nullptr, out);

	out.facts.format = "TGA";
	out.facts.palette = palette ? "own (TGA color map)" : "none (true color)";

	if (palette) {
		out.palette.count = decoder.getPalette().size();

		for (uint i = 0; i < out.palette.count && i < 256; i++) {
			const byte *c = decoder.getPalette().data() + i * 3;

			// words are RGB 565 only for the NGI palettes: keep the colors in the words as 0xRRGGBB
			// marker free
			out.palette.words[i] = (c[0] << 16) | (c[1] << 8) | c[2];
		}

		out.palette.name = "TGA color map";
	}

	return true;
}

bool decodePng(const byte *data, uint size, GfxPicture &out, Common::String &error) {
	Common::MemoryReadStream stream(data, size);
	Image::PNGDecoder decoder;

	if (!decoder.loadStream(stream)) {
		error = "not a PNG file";

		return false;
	}

	const Graphics::Surface *surface = decoder.getSurface();

	if (!surface) {
		error = "the PNG decoder made no pixels";

		return false;
	}

	const bool palette = !decoder.getPalette().empty();
	int64 transparent = -1;

	if (decoder.hasTransparentColor())
		transparent = decoder.getTransparentColor();

	convertSurface(*surface, palette ? decoder.getPalette().data() : nullptr, palette ? decoder.getPalette().size() : 0, transparent, nullptr, out);

	out.facts.format = "PNG";
	out.facts.palette = palette ? "own (PNG palette)" : "none (true color)";

	if (palette) {
		out.palette.count = decoder.getPalette().size();

		for (uint i = 0; i < out.palette.count && i < 256; i++) {
			const byte *c = decoder.getPalette().data() + i * 3;

			out.palette.words[i] = (c[0] << 16) | (c[1] << 8) | c[2];
		}

		out.palette.name = "PNG palette";
	}

	return true;
}

} // End of anonymous namespace

int GfxArchive::findMember(const Common::String &member) const {
	for (uint i = 0; i < members.size(); i++) {
		if (members[i].name.equalsIgnoreCase(member))
			return i;
	}

	return -1;
}

Common::Array<Common::String> gfxListArchives() {
	// the folder does not change while the game runs
	if (g_archiveNames)
		return *g_archiveNames;

	Common::Array<Common::String> names;
	Common::ArchiveMemberList list;

	// the games that keep their libraries in folders: the index of the Archives tool knows them
	if (g_ngi->_game->archiveFolderDepth() > 0) {
		ArchiveIndex &index = sharedArchiveIndex();

		for (uint i = 0; i < index.size(); i++)
			names.push_back(index.at(i)._name);

		g_archiveNames = new Common::Array<Common::String>(names);

		return names;
	}

	SearchMan.listMatchingMembers(list, "*.nl");
	SearchMan.listMatchingMembers(list, "*.nls");

	// the movies of New Barmalei are NL files too
	if (g_ngi->_game->isArchiveName("x.mv"))
		SearchMan.listMatchingMembers(list, "*.mv");

	for (Common::ArchiveMemberList::const_iterator it = list.begin(); it != list.end(); ++it) {
		const Common::String name = (*it)->getName();

		bool known = false;

		for (uint i = 0; i < names.size(); i++) {
			if (names[i].equalsIgnoreCase(name))
				known = true;
		}

		if (!known)
			names.push_back(name);
	}

	Common::sort(names.begin(), names.end());

	g_archiveNames = new Common::Array<Common::String>(names);

	return names;
}

GfxArchive *gfxOpenArchive(const Common::String &name) {
	if (!g_archives)
		g_archives = new ArchiveMap();

	ArchiveMap::iterator it = g_archives->find(name);

	if (it != g_archives->end())
		return it->_value;

	GfxArchive *archive = new GfxArchive();

	archive->name = name;

	readTable(*archive);

	(*g_archives)[name] = archive;

	return archive;
}

void gfxClassify(GfxArchive &archive) {
	if (archive.classified)
		return;

	archive.classified = true;
	archive.pictures.clear();
	archive.palettes.clear();

	for (uint i = 0; i < archive.members.size(); i++) {
		GfxMember &member = archive.members[i];
		const Common::String ext = extensionOf(member.name);

		member.kind = kGfxOther;

		if (member.pos > archive.fileSize || member.size > archive.fileSize - member.pos)
			continue;

		if ((ext == "COL" || (ext == "PAL" && g_ngi->usesEngine2002())) && member.size == 1024) {
			member.kind = kGfxPalette;
			archive.palettes.push_back(i);

			continue;
		}

		if (ext == "TGA" || ext == "TG") {
			member.kind = kGfxTga;
			archive.pictures.push_back(i);

			continue;
		}

		// the frames of New Robinson: the head has the corners of the frame
		if (ext == "NGB" && member.size >= 16) {
			Common::Array<byte> whole;

			if (!readMemberBytes(archive.name, member, whole) || whole.size() < 16)
				continue;

			Ngb ngb;

			if (!ngb.load(whole.data(), whole.size()))
				continue;

			member.kind = kGfxBitmap;
			member.type = kTypeNgb;
			member.width = ngb.width();
			member.height = ngb.height();
			archive.pictures.push_back(i);

			continue;
		}

		if (ext == "PNG") {
			member.kind = kGfxPng;
			archive.pictures.push_back(i);

			continue;
		}

		if (isNonPictureExtension(ext) || member.size < 48)
			continue;

		byte head[32];

		if (member.flags & (kPackedLzss | kPackedMethod80)) {
			Common::Array<byte> whole;

			if (!readMemberBytes(archive.name, member, whole) || whole.size() < 48)
				continue;

			memcpy(head, whole.data() + pictureEnd(whole.size()) - 32, 32);
		} else {
			const uint end = pictureEnd(member.size);

			if (!readAt(archive.name, member.pos + end - 32, 32, head))
				continue;
		}

		uint32 type;
		int width;
		int height;

		if (bitmapHeaderOf(head, 32, type, width, height)) {
			member.kind = kGfxBitmap;
			member.type = type;
			member.width = width;
			member.height = height;

			archive.pictures.push_back(i);
		}
	}
}

bool gfxReadMember(const GfxArchive &archive, uint index, Common::Array<byte> &data) {
	if (index >= archive.members.size())
		return false;

	const GfxMember &member = archive.members[index];

	if (member.pos > archive.fileSize || member.size > archive.fileSize - member.pos)
		return false;

	return readMemberBytes(archive.name, member, data);
}

Common::String gfxSceneArchiveName(int sceneId) {
	const Common::String candidates[2] = {
		Common::String::format("%04d.nl", sceneId),
		Common::String::format("%08d.nl", sceneId)
	};
	const Common::Array<Common::String> names = gfxListArchives();

	for (int c = 0; c < 2; c++) {
		for (uint i = 0; i < names.size(); i++) {
			// the archives of a subfolder are listed with it
			if (names[i].equalsIgnoreCase(candidates[c]) || names[i].hasSuffixIgnoreCase("/" + candidates[c]))
				return names[i];
		}
	}

	return Common::String();
}

bool gfxHasLooseFile(const Common::String &member) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(g_ngi->_game->openLooseFile(Common::Path(member)));

	return stream != nullptr;
}

GfxArchive *gfxFindMemberArchive(const Common::String &member, int sceneId, int &memberIndex) {
	const Common::String sceneArchive = gfxSceneArchiveName(sceneId);

	if (!sceneArchive.empty()) {
		GfxArchive *archive = gfxOpenArchive(sceneArchive);

		memberIndex = archive->findMember(member);

		if (memberIndex >= 0)
			return archive;
	}

	const Common::Array<Common::String> names = gfxListArchives();

	for (uint i = 0; i < names.size(); i++) {
		if (!names[i].hasSuffixIgnoreCase(".nl"))
			continue;

		GfxArchive *archive = gfxOpenArchive(names[i]);

		memberIndex = archive->findMember(member);

		if (memberIndex >= 0)
			return archive;
	}

	memberIndex = -1;

	return nullptr;
}

Common::Array<Common::String> gfxListPngFiles() {
	Common::Array<Common::String> names;
	Common::ArchiveMemberList list;

	SearchMan.listMatchingMembers(list, "*.png", true);

	for (Common::ArchiveMemberList::const_iterator it = list.begin(); it != list.end(); ++it) {
		const Common::String path = (*it)->getPathInArchive().toString();

		// the pictures of ScummVM itself (the dists folder of its data) are not the game's
		if (!path.hasPrefix("dists/"))
			names.push_back(path);
	}

	Common::sort(names.begin(), names.end());

	return names;
}

void gfxCleanup() {
	delete g_file;
	g_file = nullptr;
	delete g_fileName;
	g_fileName = nullptr;
	delete g_archiveNames;
	g_archiveNames = nullptr;

	if (g_archives) {
		for (ArchiveMap::iterator it = g_archives->begin(); it != g_archives->end(); ++it)
			delete it->_value;

		delete g_archives;
		g_archives = nullptr;
	}
}

uint32 GfxPalette::argb(uint index) const {
	if (index >= 256)
		return 0;

	// a palette from a TGA or PNG keeps 0xRRGGBB in the word (no 565 there)
	if (rgb888 || name.hasPrefix("TGA") || name.hasPrefix("PNG"))
		return 0xff000000u | words[index];

	return rgb565ToArgb(words[index]);
}

void GfxPalette::setGray() {
	count = 256;
	name = "gray";

	for (uint i = 0; i < 256; i++) {
		const uint r = i >> 3;
		const uint g = i >> 2;

		words[i] = (r << 11) | (g << 5) | r;
	}
}

uint32 GfxPicture::checksum() const {
	uint32 hash = 2166136261u;

	for (uint i = 0; i < pixels.size(); i++) {
		hash ^= pixels[i];
		hash *= 16777619u;
	}

	return hash;
}

Common::String gfxTypeName(uint32 type) {
	if (type == kTypeNgb)
		return "NGB";

	const byte a = (type >> 24) & 0xff;
	const byte b = (type >> 16) & 0xff;

	if (a >= 32 && a < 127 && b >= 32 && b < 127)
		return Common::String::format("%c%c %02X %02X", a, b, (type >> 8) & 0xff, type & 0xff);

	return formatName(type);
}

Common::String gfxFlagsText(uint32 flags) {
	Common::String text = formatName(flags);

	if (flags & kBitmapKeyFlag)
		text += Common::String::format(" key/alpha (color %u)", flags & 0xff);

	return text;
}

bool gfxLoadPalette(const Common::String &archiveName, const Common::String &member, GfxPalette &out) {
	GfxArchive *archive = gfxOpenArchive(archiveName);
	const int index = archive->findMember(member);
	Common::Array<byte> data;

	if (index < 0 || !gfxReadMember(*archive, index, data) || data.size() != 1024)
		return false;

	out.count = 256;
	out.name = member;

	for (uint i = 0; i < 256; i++)
		out.words[i] = READ_LE_UINT32(data.data() + i * 4);

	// the .COL and .PAL files of the 2002 build hold 0x00RRGGBB words
	out.rgb888 = g_ngi->usesEngine2002();

	return true;
}

bool gfxDecode(const Common::String &archive, const Common::String &member, const byte *data, uint size,
		const GfxPalette *own, const GfxPaletteChoice &choice, GfxPicture &out, Common::String &error) {
	out = GfxPicture();
	out.facts.archive = archive;
	out.facts.member = member;
	out.facts.fileSize = size;

	const Common::String ext = extensionOf(member);

	if (ext == "TGA" || ext == "TG")
		return decodeTga(data, size, out, error);

	if (ext == "PNG")
		return decodePng(data, size, out, error);

	const bool frame = ext == "NGB";

	// the palette: the choice of the user, else what the engine would use
	GfxPalette palette;
	Common::String source;

	if (choice.kind == GfxPaletteChoice::kGray) {
		palette.setGray();
	} else if (choice.kind == GfxPaletteChoice::kArchive && gfxLoadPalette(choice.archive, choice.member, palette)) {
		palette.name = choice.archive + "/" + choice.member;
	} else if (choice.kind == GfxPaletteChoice::kScene && choice.scene.count) {
		palette = choice.scene;
		palette.name = "scene";
	} else if (own && own->count) {
		palette = *own;
		palette.name = "own (the texture)";
	} else if (choice.scene.count) {
		palette = choice.scene;
		palette.name = "scene";
	} else {
		GfxArchive *arch = archive.empty() ? nullptr : gfxOpenArchive(archive);
		bool found = false;

		if (arch) {
			gfxClassify(*arch);

			// the palette that the game gives the picture, else the first one of the archive
			const int wanted = arch->findMember(g_ngi->_game->picturePalette(member));

			if (wanted >= 0) {
				found = gfxLoadPalette(archive, arch->members[wanted].name, palette);

				if (found)
					palette.name = archive + "/" + arch->members[wanted].name;
			}

			if (!found && !arch->palettes.empty()) {
				found = gfxLoadPalette(archive, arch->members[arch->palettes[0]].name, palette);

				if (found)
					palette.name = archive + "/" + arch->members[arch->palettes[0]].name;
			}
		}

		if (!found)
			palette.setGray();
	}

	if (frame) {
		// the .COL files of this game hold 0x00RRGGBB words
		palette.rgb888 = true;

		return decodeNgb(data, size, palette, out, error);
	}

	return decodeBitmap(data, size, palette, out, error);
}

bool gfxLoadPicture(const Common::String &archive, const Common::String &member, const GfxPalette *own,
		const GfxPaletteChoice &choice, GfxPicture &out, Common::String &error) {
	Common::Array<byte> data;
	uint32 pos = 0;
	uint32 flags = 0;
	uint32 extVal = 0;

	if (archive.empty()) {
		Common::SeekableReadStream *loose = g_ngi->_game->openLooseFile(Common::Path(member));
		Common::ScopedPtr<Common::SeekableReadStream> stream(loose ? loose : SearchMan.createReadStreamForMember(Common::Path(member)));

		if (!stream) {
			error = "file not found";

			return false;
		}

		data.resize(stream->size());
		stream->read(data.data(), data.size());
	} else {
		GfxArchive *arch = gfxOpenArchive(archive);
		const int index = arch->findMember(member);

		if (!arch->valid || index < 0) {
			error = "member not in the archive";

			return false;
		}

		if (!gfxReadMember(*arch, index, data)) {
			error = "cannot read the member";

			return false;
		}

		pos = arch->members[index].pos;
		flags = arch->members[index].flags;
		extVal = arch->members[index].extVal;
	}

	if (!gfxDecode(archive, member, data.data(), data.size(), own, choice, out, error)) {
		// keep the facts that are known
		out.facts.pos = pos;
		out.facts.fatFlags = flags;
		out.facts.extVal = extVal;

		return false;
	}

	out.facts.pos = pos;
	out.facts.fatFlags = flags;
	out.facts.extVal = extVal;

	finishFacts(out);

	return true;
}

static void addTexture(GfxSceneInfo &info, const Common::String &group, const Common::String &label, const Common::String &text,
		Texture *texture, int sceneId) {
	if (!texture)
		return;

	const Common::String file = texture->getFileName().toString();

	if (file.empty())
		return;

	GfxSceneEntry entry;

	entry.group = group;
	entry.label = label;
	entry.member = file;
	entry.sceneId = sceneId;
	entry.textureX = texture->_x;
	entry.textureY = texture->_y;
	entry.textureZ = texture->getZ();
	entry.alpha = texture->getAlpha();
	entry.info = text;

	const Palette &own = texture->getPaletteData();

	if (own.size) {
		entry.ownPalette = true;
		entry.palette.count = own.size;
		entry.palette.name = "own";

		for (uint i = 0; i < 256; i++)
			entry.palette.words[i] = own.pal[i];
	}

	info.entries.push_back(entry);
}

static uint gfxSceneCount(const Scene *scene) {
	return scene->_pictureObjects.size() + scene->_aniObjects.size() + scene->_bigPictureArray.size();
}

void gfxAddSceneEntry(GfxSceneInfo &info, const GfxSceneEntry &entry) {
	info.entries.push_back(entry);
}

Common::Array<Common::String> gfxSceneSources() {
	Common::Array<Common::String> sources;

	sources.push_back("Current scene");

	gfxArcadeRepositories(sources);
	gfxProjectScenes(sources);

	return sources;
}

static uint gfxArcadeCount() {
	Common::Array<Common::String> labels;

	return gfxArcadeRepositories(labels);
}

bool gfxSceneSignature(int &sceneId, uint &count, int source) {
	if (source > 0) {
		const uint arcade = gfxArcadeCount();

		return (uint)source - 1 < arcade ? gfxArcadeSignature(source - 1, sceneId, count) : gfxProjectSignature(source - 1 - arcade, sceneId, count);
	}

	if (!g_ngi || !g_ngi->_game->runningScene())
		return false;

	sceneId = g_ngi->_game->runningScene()->_sceneId;
	count = gfxSceneCount(g_ngi->_game->runningScene());

	return true;
}

void gfxCollectSceneObjects(Scene *scene, int archiveId, GfxSceneInfo &info) {
	info.sceneId = scene->_sceneId;
	info.archiveId = archiveId;
	info.name = scene->_sceneName;
	info.sceneCount = gfxSceneCount(scene);

	if (scene->_palette.size) {
		info.palette.count = scene->_palette.size;
		info.palette.name = "scene";

		for (uint i = 0; i < 256; i++)
			info.palette.words[i] = scene->_palette.pal[i];
	}

	for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
		const PictureObject *picture = scene->_pictureObjects[i];

		addTexture(info, "Pictures", Common::String::format("%d %s", picture->_id, picture->_title.c_str()),
			Common::String::format("object %d copy %d at %d, %d z %d flags 0x%x", picture->_id, picture->_copyId, (int)picture->_x, (int)picture->_y,
				(int)picture->_z, picture->_flags),
			picture->_picture, archiveId);
	}

	for (uint i = 0; i < scene->_bigPictureArray.size(); i++)
		addTexture(info, "Big pictures", Common::String::format("Big picture %d", i), Common::String(), scene->_bigPictureArray[i], archiveId);

	for (uint i = 0; i < scene->_aniObjects.size(); i++) {
		const AniObject *ani = scene->_aniObjects[i];
		const Common::String name = Common::String::format("%d %s", ani->_id, ani->_title.c_str());
		// an animation of another scene put into this one keeps its own archive
		const int aniArchive = archiveId == scene->_sceneId ? ani->_sceneId : archiveId;

		for (uint s = 0; s < ani->_staticsList.size(); s++) {
			Statics *statics = ani->_staticsList[s];
			const Common::String text = Common::String::format("statics id %d%s flags 0x%x offset %d, %d", statics->_id,
				(statics->_id & 0x4000) ? " (mirrored: the engine flips the picture)" : "", statics->_flags, statics->_someX, statics->_someY);

			addTexture(info, "Statics of " + name, Common::String::format("Statics %d %s", statics->_id, statics->_title.c_str()), text,
				statics->getTexture(), aniArchive);

			if (statics->_picture.getFileName() != statics->getTexture()->getFileName())
				addTexture(info, "Statics of " + name, Common::String::format("Statics %d second picture", statics->_id), text, &statics->_picture, aniArchive);
		}

		for (uint m = 0; m < ani->_movements.size(); m++) {
			const Movement *movement = ani->_movements[m];

			for (uint p = 0; p < movement->_phases.size(); p++) {
				Phase *phase = movement->_phases[p];
				const Common::String text = Common::String::format("movement %d phase %d delay %d offset %d, %d flags 0x%x", movement->_id, p,
					phase->_delay, phase->_someX, phase->_someY, phase->_flags);

				addTexture(info, "Movements of " + name + Common::String::format(" / %d %s", movement->_id, movement->_title.c_str()),
					Common::String::format("Phase %d", p), text, phase->getTexture(), aniArchive);
			}
		}
	}
}

bool gfxCollectScene(GfxSceneInfo &info, int source) {
	info = GfxSceneInfo();

	if (source > 0) {
		const uint arcade = gfxArcadeCount();

		return (uint)source - 1 < arcade ? gfxArcadeCollect(info, source - 1) : gfxProjectCollect(info, source - 1 - arcade);
	}

	if (!g_ngi || !g_ngi->_game->runningScene())
		return false;

	Scene *scene = g_ngi->_game->runningScene();

	gfxCollectSceneObjects(scene, scene->_sceneId, info);

	return true;
}

Common::String gfxExportDir() {
	Common::Path path = ConfMan.getPath("savepath");

	return path.empty() ? Common::String(".") : path.toString();
}

bool gfxDecodeTexture(Texture *texture, int sceneId, const Palette *palette, GfxPicture &out) {
	if (!texture)
		return false;

	const Common::String file = texture->getFileName().toString();
	int index = -1;
	GfxArchive *archive = file.empty() ? nullptr : gfxFindMemberArchive(file, sceneId, index);

	// the loose build has the pictures as files of the folder
	if (!archive && (file.empty() || !gfxHasLooseFile(file)))
		return false;

	GfxPaletteChoice choice;

	if (palette && palette->size) {
		choice.kind = GfxPaletteChoice::kScene;
		choice.scene.count = palette->size;

		for (uint i = 0; i < 256; i++)
			choice.scene.words[i] = palette->pal[i];
	}

	Common::String error;

	return gfxLoadPicture(archive ? archive->name : Common::String(), file, nullptr, choice, out, error);
}

void gfxPictureToSurface(const GfxPicture &picture, bool mirror, Graphics::ManagedSurface &out) {
	out.create(picture.width, picture.height, Graphics::PixelFormat::createFormatRGBA32());

	for (int y = 0; y < picture.height; y++) {
		uint32 *dest = static_cast<uint32 *>(out.getBasePtr(0, y));

		for (int x = 0; x < picture.width; x++) {
			const uint32 argb = picture.pixels[y * picture.width + (mirror ? picture.width - 1 - x : x)];

			*dest++ = out.format.ARGBToColor(argb >> 24, (argb >> 16) & 0xff, (argb >> 8) & 0xff, argb & 0xff);
		}
	}
}

bool gfxSavePng(const GfxPicture &picture, const Common::String &fileName) {
	if (!picture.valid())
		return false;

	Common::String clean;

	for (uint i = 0; i < fileName.size(); i++) {
		const char c = fileName[i];

		const bool plain = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '_';

		clean += plain ? c : '_';
	}

	const Common::Path exportPath(gfxExportDir());
	const Common::FSNode dir(exportPath);
	const Common::FSNode file = dir.getChild(clean);
	Common::ScopedPtr<Common::WriteStream> stream(file.createWriteStream());

	if (!stream)
		return false;

	Graphics::Surface surface;

	surface.init(picture.width, picture.height, picture.width * 4, const_cast<uint32 *>(picture.pixels.data()), kArgb);

	return Image::writePNG(*stream, surface);
}

} // namespace DT
} // namespace NGI

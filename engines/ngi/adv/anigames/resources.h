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

#ifndef NGI_ANIGAMES_RESOURCES_H
#define NGI_ANIGAMES_RESOURCES_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/rect.h"
#include "common/ptr.h"
#include "common/str.h"

#include "ngi/ngi32.h"
#include "ngi/ngiarchive.h"
#include "ngi/adv/anigames/inifile.h"

namespace NGI {

namespace AniGames {

// The rows of the id tables of Resources (46C2B0, 46C930, 46C960, 46CA98)
struct ImageRow {
	int _id;
	const char *_file;
	const char *_palette;
};

struct FontRow {
	int _id;
	const char *_name;
};

struct SoundRow {
	int _id;
	const char *_name;
	bool _loop;
};

struct CursorRow {
	int _id;
	const char *_file;
};

extern const ImageRow kImageTable[];
extern const uint kImageTableSize;
extern const FontRow kFontTable[];
extern const uint kFontTableSize;
extern const SoundRow kSoundTable[];
extern const uint kSoundTableSize;
extern const CursorRow kCursorTable[];
extern const uint kCursorTableSize;

// Resources_createImageWrapper (403D10): a .dib is a DIB, the others are NGB
struct Picture {
	bool _isDib = false;
	// the member as the pak has it (an NGB of the 8 bit kind is copied into _ngb and dropped here)
	Common::Array<byte> _file;
	// the DIB: the descriptor is the last 32 bytes of the file
	Dib16 _dib;
	Ngb _ngb;
	int width() const;
	int height() const;
	// the slots of the wrappers (NgbImage 46CAF0, DibImage 46CB2C): the origin the picture is drawn at
	void setOriginX(int x);
	void setOriginY(int y);
	void setOrigin(int x, int y);
	// the slots 8 and 12 of the wrappers: the origin of the picture
	int originX() const;
	int originY() const;
	// NgbImage_isTransparent (405F70): outside of the frame or the key colour (a DIB has none)
	bool isTransparent(int x, int y) const;
	// the id of the image table
	int _id = -1;
	// an NGB of 565 pixels (magic 01 F0 CD 16): the file stays for the 16 bit blit
	bool _ngb16 = false;
	Common::Rect _bounds;
	// the 256 dwords of the .pal member, null for a picture without one
	Common::SharedPtr<Common::Array<byte> > _palette;
};

// Resources_loadFont (4040A0): the file of an .eft and its FNTINFO
struct FontData {
	Common::Array<byte> _file;
	FontInfo _info;
	// [5] and [6] of the 28 byte FNTINFO: the colour and the offset of the shadow of a text box
	int _shadowColor = 0;
	int _shadowOffset = 1;
	// the id of the font table
	int _id = -1;
};

// Resources_loadSound (404330): the WAV file of snd.pak, the sound manager makes the sound of it
struct SoundData {
	Common::Array<byte> _wave;
	bool _loop = false;
};

// Resources_loadCursor (4044E0): the 32 x 32 image of a .cur, two colours and the colour key
struct CursorImage {
	enum {
		kKey = 2
	};

	int _hotX = 0;
	int _hotY = 0;
	int _width = 0;
	int _height = 0;
	// the colours of the pixels 0 and 1, 0x00RRGGBB
	uint32 _colors[2] = { 0, 0xFFFFFF };
	// rows from the top, kKey is transparent
	Common::Array<byte> _pixels;

	bool load(const byte *file, uint size);
};

// An id cache of Resources: the object and the number of its users (the nodes of 4031F0)
template<class T>
class IdCache {
public:
	// the object of the id, one more user of it; null if it is not there
	T *use(int id) {
		typename Common::HashMap<int, Node>::iterator it = _nodes.find(id);

		if (it == _nodes.end())
			return nullptr;

		it->_value._users++;

		return it->_value._object.get();
	}

	// the loader made the object, the first user
	T *add(int id, T *object) {
		Node &node = _nodes[id];

		node._object.reset(object);
		node._users = 1;

		return object;
	}

	// Resources_releaseImage (401960): the node goes with its last user
	void release(int id) {
		typename Common::HashMap<int, Node>::iterator it = _nodes.find(id);

		if (it != _nodes.end() && --it->_value._users <= 0)
			_nodes.erase(it);
	}

	int users(int id) const {
		typename Common::HashMap<int, Node>::const_iterator it = _nodes.find(id);

		return it == _nodes.end() ? 0 : it->_value._users;
	}

	uint size() const { return _nodes.size(); }

private:
	struct Node {
		Common::SharedPtr<T> _object;
		int _users = 0;
	};

	Common::HashMap<int, Node> _nodes;
};

// The pictures, fonts, sounds, cursors and texts of the data folder (401000, singleton 482C5C)
class Resources {
public:
	Resources();

	// Resources_loadFolders (401810): the lines of [folders] of Leo.ini
	void loadFolders(const IniFile &ini);
	const FolderList &folders() const { return _folders; }

	// Resources_getImage (401910): one more user of the picture
	Picture *getImage(int id);
	// Resources_releaseImage (401960)
	void releaseImage(int id) { _images.release(id); }
	// Resources_loadPictureByName (403D00): a picture of gfx.pak outside the table, the caller owns it
	Picture *loadPictureByName(const char *file, const char *palette);
	FontData *getFont(int id);
	// Resources_getFontByName (401A00)
	FontData *getFontByName(const Common::String &name);
	SoundData *getSound(int id);
	CursorImage *getCursor(int id);
	// Resources_getSoundByName (401A50): a sound of snd.pak that is not kept
	Common::SharedPtr<SoundData> loadSound(const Common::String &name, bool loop);

	// Resources_getText (401AB0), Resources_eraseText (401AC0)
	const Common::String &getText(const Common::String &key) { return _texts.get(key); }
	void eraseText(const Common::String &key) { _texts.erase(key); }

	// a member of gfx.pak by name (Grid_loadDensity 440CF0 reads the maps this way)
	bool loadGfxMember(const char *name, Common::Array<byte> &data);

	int imageUsers(int id) const { return _images.users(id); }
	uint palettes() const { return _palettes.size(); }

private:
	// Resources_findLib (4039C0), Resources_openLib (403A30)
	NlLibrary *getLib(const char *name);
	// Resources_loadPalette (404690)
	Common::SharedPtr<Common::Array<byte> > getPalette(const char *name);
	// Resources_createImageWrapper (403D10)
	Picture *loadPicture(const ImageRow &row);
	SoundData *readSound(const Common::String &name, bool loop);

	FolderList _folders;
	TextPaks _texts;
	Common::HashMap<Common::String, Common::SharedPtr<NlLibrary> > _libs;
	Common::HashMap<Common::String, Common::SharedPtr<Common::Array<byte> > > _palettes;
	IdCache<Picture> _images;
	IdCache<FontData> _fonts;
	IdCache<SoundData> _sounds;
	IdCache<CursorImage> _cursors;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

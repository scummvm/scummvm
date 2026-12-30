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

#include "common/compression/deflate.h"
#include "common/fs.h"
#include "common/hash-str.h"
#include "common/ptr.h"
#include "awe/pak.h"
#include "awe/resource_nth.h"
#include "awe/awe.h"

namespace Awe {

static char *loadTextFile(Common::File &f, const int size) {
	char *buf = (char *)malloc(size + 1);
	if (buf) {
		const int count = f.read(buf, size);
		if (count != size) {
			warning("Failed to read %d bytes (%d expected)", count, size);
			free(buf);
			return nullptr;
		}
		buf[count] = 0;
	}
	return buf;
}

struct Resource15th : ResourceNth {
	Pak _pak;
	const char *_dataPath = "Data";
	const char *_menuPath = "Menu";
	char *_textBuf;
	const char *_stringsTable[157];
	bool _hasRemasteredMusic;

	Resource15th(bool useRemasteredAudio) : ResourceNth(useRemasteredAudio) {
		_hasRemasteredMusic = Common::FSNode("Music/AW/RmSnd").isDirectory();
		_textBuf = nullptr;
		memset(_stringsTable, 0, sizeof(_stringsTable));
	}

	virtual ~Resource15th() {
		free(_textBuf);
	}

	virtual bool init() {
		_pak.open(_dataPath);
		_pak.readEntries();
		return _pak._entriesCount != 0;
	}

	virtual uint8 *load(const char *name) {
		uint8 *buf = nullptr;
		const PakEntry *e = _pak.find(name);
		if (e) {
			buf = (uint8 *)malloc(e->size);
			if (buf) {
				uint32 size;
				_pak.loadData(e, buf, &size);
			}
		} else {
			warning("Unable to load '%s'", name);
		}
		return buf;
	}

	virtual uint8 *loadBmp(int num) {
		char name[32];
		if (num >= 3000) {
			snprintf(name, sizeof(name), "e%04d.bmp", num);
		} else {
			snprintf(name, sizeof(name), "file%03d.bmp", num);
		}
		return load(name);
	}

	virtual uint8 *loadDat(int num, uint8 *dst, uint32 *size) {
		char name[32];
		snprintf(name, sizeof(name), "file%03d.dat", num);
		const PakEntry *e = _pak.find(name);
		if (e) {
			_pak.loadData(e, dst, size);
			return dst;
		} else {
			warning("Unable to load '%s'", name);
		}
		return nullptr;
	}

	virtual uint8 *loadWav(int num, uint32 *size) {
		char name[32];
		const PakEntry *e = nullptr;
		if (_useRemasteredAudio) {
			snprintf(name, sizeof(name), "rmsnd/file%03d.wav", num);
			e = _pak.find(name);
		}
		if (!e) {
			snprintf(name, sizeof(name), "file%03db.wav", num);
			e = _pak.find(name);
			if (!e) {
				snprintf(name, sizeof(name), "file%03d.wav", num);
				e = _pak.find(name);
			}
		}
		if (e) {
			uint8 *p = (uint8 *)malloc(e->size);
			if (p) {
				_pak.loadData(e, p, size);
				return p;
			}
			warning("Failed to allocate %d bytes", e->size);
		} else {
			warning("Unable to load '%s'", name);
		}
		return nullptr;
	}

	void loadStrings(Language lang) {
		if (!_textBuf) {
			const char *name = nullptr;
			switch (lang) {
			case Common::FR_FRA:
				name = "Francais.Txt";
				break;
			case Common::EN_ANY:
				name = "English.Txt";
				break;
			case Common::DE_DEU:
				name = "German.Txt";
				break;
			case Common::ES_ESP:
				name = "Espanol.txt";
				break;
			case Common::IT_ITA:
				name = "Italian.Txt";
				break;
			default:
				return;
			}
			char path[MAXPATHLEN];
			snprintf(path, sizeof(path), "%s/lang_%s", _menuPath, name);
			Common::File f;
			if (f.open(path)) {
				const int size = f.size();
				_textBuf = loadTextFile(f, size);
				if (_textBuf) {
					char *p = _textBuf;
					while (true) {
						char *end = strchr(p, '\r');
						if (!end) {
							break;
						}
						*end++ = 0;
						if (*end == '\n') {
							*end++ = 0;
						}
						const int len = end - p;
						int strNum = -1;
						if (len > 3 && sscanf(p, "%03d", &strNum) == 1) {
							p += 3;
							while (*p == ' ' || *p == '\t') {
								++p;
							}
							if (strNum > 0 && (uint32)strNum < ARRAYSIZE(_stringsTable)) {
								_stringsTable[strNum] = p;
							}
						}
						p = end;
					}
				}
			}
		}
	}

	virtual const char *getString(Language lang, int num) {
		loadStrings(lang);
		if ((uint32)num < ARRAYSIZE(_stringsTable)) {
			return _stringsTable[num];
		}
		return nullptr;
	}

	virtual const char *getMusicName(int num) {
		const char *path = nullptr;
		switch (num) {
		case 7:
			if (_hasRemasteredMusic && _useRemasteredAudio) {
				path = "Music/AW/RmSnd/Intro2004.wav";
			} else {
				path = "Music/AW/Intro2004.wav";
			}
			break;
		case 138:
			if (_hasRemasteredMusic && _useRemasteredAudio) {
				path = "Music/AW/RmSnd/End2004.wav";
			} else {
				path = "Music/AW/End2004.wav";
			}
			break;

		default:
			break;
		}
		return path;
	}

	virtual void getBitmapSize(int *w, int *h) {
		*w = 1280;
		*h = 800;
	}
};

// Loads a file, decompressing it if it's in gzip format
static uint8 *inflateGzip(const char *filepath, uint32 *size = nullptr) {
	Common::File *f = new Common::File();
	if (!f->open(filepath)) {
		warning("Unable to open '%s'", filepath);
		delete f;
		return nullptr;
	}

	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::wrapCompressedReadStream(f));
	if (!stream) {
		warning("Unable to decompress '%s'", filepath);
		return nullptr;
	}

	const uint32 dataSize = stream->size();
	uint8 *out = (uint8 *)malloc(dataSize);
	if (!out) {
		warning("Failed to allocate %d bytes", dataSize);
		return nullptr;
	}

	if (stream->read(out, dataSize) != dataSize) {
		warning("Failed to read %d bytes from '%s'", dataSize, filepath);
		free(out);
		return nullptr;
	}

	if (size)
		*size = dataSize;
	return out;
}

struct Resource20th : ResourceNth {
	char *_textBuf;
	const char *_stringsTable[192];
	char _musicName[64];
	uint8 _musicType;
	char _datName[32];
	const char *_bitmapSize;
	Common::StringMap _menuStrings;
	bool _hasRawBitmaps; // uncompressed bitmaps, as in the Steam release

	Resource20th(bool useRemasteredAudio) : ResourceNth(useRemasteredAudio), _textBuf(nullptr), _bitmapSize(nullptr), _hasRawBitmaps(false) {
		memset(_stringsTable, 0, sizeof(_stringsTable));
		_musicType = 0;
		_datName[0] = 0;
		_musicName[0] = 0;
	}

	virtual ~Resource20th() {
		free(_textBuf);
	}

	void getHDBitmapPath(char *path, size_t size, const char *bitmapSize, int num) const {
		if (_hasRawBitmaps) {
			snprintf(path, size, "game/BMP/data%s/e%04d.bmp", bitmapSize, num);
		} else {
			snprintf(path, size, "game/BGZ/data%s/%s_e%04d.bgz", bitmapSize, bitmapSize, num);
		}
	}

	virtual bool init() {
		_hasRawBitmaps = !Common::File::exists("game/BGZ/Font.bgz");
		if (_hasRawBitmaps && !Common::File::exists("game/BMP/Font.bmp")) {
			warning("Unable to find the game bitmaps");
			return false;
		}
		static const char *bmps[] = {
			"1728x1080",
			"1280x800",
			"1152x720",
			"960x600",
			"864x540",
			"768x480",
			"480x300",
			"320x200",
			nullptr
		};
		_bitmapSize = nullptr;
		for (int i = 0; bmps[i]; ++i) {
			char path[MAXPATHLEN];
			getHDBitmapPath(path, sizeof(path), bmps[i], 3000);

			if (Common::File::exists(path)) {
				_bitmapSize = bmps[i];
				break;
			}
		}
		return true;
	}

	virtual uint8 *load(const char *name) {
		if (strcmp(name, "font.bmp") == 0) {
			return inflateGzip(_hasRawBitmaps ? "game/BMP/Font.bmp" : "game/BGZ/Font.bgz");
		} else if (strcmp(name, "heads.bmp") == 0) {
			return inflateGzip(_hasRawBitmaps ? "game/BMP/Heads.bmp" : "game/BGZ/Heads.bgz");
		}

		return nullptr;
	}

	virtual uint8 *loadBmp(int num) {
		char path[MAXPATHLEN];
		if (num >= 3000 && _bitmapSize) {
			getHDBitmapPath(path, sizeof(path), _bitmapSize, num);
		} else {
			snprintf(path, sizeof(path), _hasRawBitmaps ? "game/BMP/file%03d.bmp" : "game/BGZ/file%03d.bgz", num);
		}

		return inflateGzip(path);
	}

	void preloadDat(int part, int type, int num) {
		static const char *names[] = {
			"INTRO", "EAU", "PRI", "CITE", "arene", "LUXE", "FINAL", nullptr
		};
		static const char *exts[] = {
			"pal", "mac", "mat", nullptr
		};
		if (part > 0 && part < 8) {
			if (type == 3) {
				assert(num == 0x11);
				Common::strcpy_s(_datName, "BANK2.MAT");
			} else {
				snprintf(_datName, sizeof(_datName), "%s2011.%s", names[part - 1], exts[type]);
			}
			debugC(kDebugResource, "Loading '%s'", _datName);
		} else {
			_datName[0] = 0;
		}
	}

	virtual uint8 *loadDat(int num, uint8 *dst, uint32 *size) {
		bool datOpen = false;
		char path[MAXPATHLEN];
		Common::File f;
		if (_datName[0]) {
			snprintf(path, sizeof(path), "game/DAT/%s", _datName);
			datOpen = f.open(path);
		}
		if (!datOpen) {
			snprintf(path, sizeof(path), "game/DAT/FILE%03d.DAT", num);
			datOpen = f.open(path);
		}
		if (datOpen) {
			const uint32 dataSize = f.size();
			const uint32 count = f.read(dst, dataSize);
			if (count != dataSize) {
				warning("Failed to read %d bytes (expected %d)", dataSize, count);
			}
			*size = dataSize;
		} else {
			warning("Unable to open '%s'", path);
			dst = nullptr;
		}
		_datName[0] = 0;
		return dst;
	}

	static const char *getLanguageName(Language lang) {
		switch (lang) {
		case Common::FR_FRA:
			return "FR";
		case Common::EN_ANY:
			return "EN";
		case Common::DE_DEU:
			return "DE";
		case Common::ES_ESP:
			return "ES";
		case Common::IT_ITA:
			return "IT";
		default:
			return nullptr;
		}
	}

	// The strings of the menus are stored as <string name="NAME">TEXT</string>
	void loadMenuStrings(Language lang) {
		const char *name = getLanguageName(lang);
		Common::File f;
		if (!name || !f.open(Common::Path(Common::String::format("ressources/strings/aw_strings_%s.xml", name)))) {
			return;
		}

		static const char *const START = "<string name=\"";
		while (!f.eos() && !f.err()) {
			const Common::String line = f.readLine();
			const size_t start = line.find(START);
			if (start == Common::String::npos) {
				continue;
			}
			const size_t nameStart = start + strlen(START);
			const size_t nameEnd = line.find("\">", nameStart);
			const size_t textEnd = line.find("</string>", nameStart);
			if (nameEnd == Common::String::npos || textEnd == Common::String::npos || textEnd < nameEnd + 2) {
				continue;
			}
			_menuStrings[line.substr(nameStart, nameEnd - nameStart)] = line.substr(nameEnd + 2, textEnd - nameEnd - 2);
		}
	}

	const char *getMenuString(Language lang, const char *name) override {
		if (_menuStrings.empty()) {
			loadMenuStrings(lang);
		}
		Common::StringMap::const_iterator i = _menuStrings.find(name);
		return (i != _menuStrings.end()) ? i->_value.c_str() : nullptr;
	}

	virtual uint8 *loadWav(int num, uint32 *size) {
		char path[MAXPATHLEN];
		if (!_useRemasteredAudio) {
			snprintf(path, sizeof(path), "game/WGZ/original/file%03d.wgz", num);

			if (!Common::File::exists(path)) {
				snprintf(path, sizeof(path), "game/WGZ/original/file%03dB.wgz", num);
			}

			return inflateGzip(path, size);
		}

		switch (num) {
		case 81:
			{
			const int r = g_engine->getRandomNumber(1, 3);
			snprintf(path, sizeof(path), "game/WGZ/file081-EX-%d.wgz", r);
			}
			break;

		case 85:
			{
			const int r = g_engine->getRandomNumber(1, 2);
			const char *snd = "IN";
			if (_musicType == 1) {
				snd = "EX";
			}
			snprintf(path, sizeof(path), "game/WGZ/file085-%s-%d.wgz", snd, r);
			}
			break;
		case 96:
			{
			const int r = g_engine->getRandomNumber(1, 3);
			const char *snd = "GR";
			if (_musicType == 1) {
				snd = "EX";
			} else if (_musicType == 2) {
				snd = "IN";
			}
			snprintf(path, sizeof(path), "game/WGZ/file096-%s-%d.wgz", snd, r);
			}
			break;
		case 163:
			{
			const char *snd = "GR";
			if (_musicType == 1) {
				snd = "EX";
			} else if (_musicType == 2) {
				snd = "IN";
			}
			snprintf(path, sizeof(path), "game/WGZ/file163-%s-1.wgz", snd);
			}
			break;
		default:
			snprintf(path, sizeof(path), "game/WGZ/file%03d.wgz", num);
			if (!Common::File::exists(path)) {
				snprintf(path, sizeof(path), "game/WGZ/file%03dB.wgz", num);
			}
			break;
		}
		return inflateGzip(path, size);
	}

	void loadStrings(Language lang) {
		if (!_textBuf) {
			const char *name = getLanguageName(lang);
			if (!name) {
				return;
			}
			char path[MAXPATHLEN];
			static const char *fmt[] = {
				"game/TXT/%s.txt",
				"game/TXT/Linux/%s.txt",
				"game/TXT/Win32/%s.txt",
				nullptr
			};
			bool isOpen = false;
			Common::File f;
			for (int i = 0; fmt[i] && !isOpen; ++i) {
				snprintf(path, sizeof(path), fmt[i], name);
				isOpen = f.open(path);
			}
			if (isOpen) {
				const int size = f.size();
				_textBuf = loadTextFile(f, size);
				if (_textBuf) {
					int count = 0;
					for (char *p = _textBuf; count < (int)ARRAYSIZE(_stringsTable); ) {
						_stringsTable[count++] = p;
						char *end = strchr(p, '\n');
						if (!end) {
							break;
						}
						*end++ = 0;
						p = end;
					}
				}
			}
		}
	}
	virtual const char *getString(Language lang, int num) {
		loadStrings(lang);
		if ((uint32)num < ARRAYSIZE(_stringsTable)) {
			return _stringsTable[num];
		}
		return nullptr;
	}

	virtual const char *getMusicName(int num) {
		if (num >= 5000 && _useRemasteredAudio) {
			snprintf(_musicName, sizeof(_musicName), "game/OGG/amb%d.ogg", num);
			switch (num) {
			case 5005:
				_musicType = 1;
				break;
			case 5006:
				_musicType = 3;
				break;
			default:
				_musicType = 2;
				break;
			}
		} else {
			switch (num) {
			case 7:
				if (_useRemasteredAudio) {
					Common::strcpy_s(_musicName, "game/OGG/Intro_20th.ogg");
				} else {
					Common::strcpy_s(_musicName, "game/OGG/original/intro.ogg");
				}
				break;
			case 138:
				if (!_useRemasteredAudio) {
					Common::strcpy_s(_musicName, "game/OGG/original/ending.ogg");
					break;
				}
				/* fall-through */
			default:
				return nullptr;
			}
		}
		return _musicName;
	}

	virtual void getBitmapSize(int *w, int *h) {
		if (_bitmapSize && sscanf(_bitmapSize, "%dx%d", w, h) == 2) {
			return;
		}
		*w = 0;
		*h = 0;
	}
};

ResourceNth *ResourceNth::create(int edition, bool useRemasteredAudio) {
	switch (edition) {
	case 15:
		return new Resource15th(useRemasteredAudio);
	case 20:
		return new Resource20th(useRemasteredAudio);
	default:
		break;
	}
	return nullptr;
}

} // namespace Awe

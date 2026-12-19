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

#ifndef NGI_NEWBARMALEI_NEWBARMALEI_H
#define NGI_NEWBARMALEI_NEWBARMALEI_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/str.h"
#include "common/stream.h"

#include "graphics/managed_surface.h"

#include "ngi/gameloader.h"
#include "ngi/ngi32vrt.h"

namespace NGI {

namespace Newbarmalei {

enum {
	kScreenWidth = 800,
	kScreenHeight = 600
};

/** The project file names the scenes; the data of a scene is read when it is asked for */
class Loader : public GameLoader {
public:
	bool load(MfcArchive &file) override;
	bool loadScene(int sceneId) override;
};

/** A text of the tables (TextEntry, 8 bytes): the id and the text */
struct TextEntry {
	uint16 _id = 0;
	Common::String _text;
};

/** The texts of the project: the lines of 0000.st, then the riddles of tasks.000 (project_load) */
class ProjectTexts {
public:
	/** project_load (47C380): the files of the game folder; a missing file leaves its part empty */
	void load();

	const Common::Array<TextEntry> &entries() const { return _entries; }
	/** dword_4E9FBC before the riddles: the lines of 0000.st */
	uint fixedCount() const { return _fixedCount; }
	/** g_riddleCount: the lines of tasks.000 */
	uint riddleCount() const { return _riddleCount; }
	/** g_riddleBase: the id of the first line of tasks.000 */
	uint riddleBase() const { return _riddleBase; }

private:
	Common::Array<TextEntry> _entries;
	uint _fixedCount = 0;
	uint _riddleCount = 0;
	uint _riddleBase = 0;
};

/** The groups of hero.000: a count and the ids of the pictures of a hero (heroes_load, 47DBA0) */
class Heroes {
public:
	void load();

	uint count() const { return _groups.size(); }
	const Common::Array<uint16> &group(uint index) const { return _groups[index]; }

private:
	Common::Array<Common::Array<uint16> > _groups;
};

/** A cue of an .fls file (FlsList_load, 47DA60): the frame, a number, the message */
struct FlsCue {
	int32 _frame = 0;
	int32 _track = 0;
	uint16 _message = 0;
};

/** FlsList_load: the count, then 10 bytes for every cue; false when the stream ends early */
bool loadFlsCues(Common::SeekableReadStream &stream, Common::Array<FlsCue> &cues);

/** The state of the game that the files of the folder keep */
class Game {
public:
	/** App_createWindowAndInit (462E70), Game_start (45B3A0): display, texts, heroes, game.lvl */
	bool init();

	/** The part of the display goes to the screen in the colours that are set now */
	void show(const Common::Rect &area);
	/** vrtFlush */
	void flush(Vrt &ctx);
	/** The host shows what the loops of the original that wait for a key have drawn */
	void present();
	/** ngiSetPalette: 256 entries of four bytes, blue first */
	void setPalette(const byte *bgr0);

	/** Game_loadFadeTables (461A30): the first member of a library of tables */
	bool loadFadeTables(const Common::String &library);

	/** The picture of the display as the palette indices */
	Graphics::ManagedSurface _indexed;
	/** The area above the scenes (0, 0, 800, 40) */
	Common::SharedPtr<Vrt> _top;
	/** The area of the scenes (0, 40, 800, 480) */
	Common::SharedPtr<Vrt> _play;
	/** The status bar (0, 520, 800, 80) */
	Common::SharedPtr<Vrt> _bottom;
	FadeTable _fade;
	ProjectTexts _texts;
	Heroes _heroes;
	/** difficulty (4E1404): 1 to 3, the first line of game.lvl */
	int _difficulty = 1;
	/** dword_4E1400: -1 or more, the second line of game.lvl */
	int _progress = -1;
	byte _colors[256][3] = {};

	/** setVrtContext (477A30): the area the drawing goes to (dword_4E9714) */
	Vrt *_ctx = nullptr;
	/** g_scrollX, g_scrollY: added to every picture */
	int _scrollX = 0;
	int _scrollY = 0;
	/** The colour of the key in the 256 entries (palette_findColor of white), 0 without one */
	int keyColor() const;
	/** palette_set (479990): the start palette of the fades, 256 entries of four bytes, blue first */
	void setCurrentPalette(const byte *bgr0);
	const byte *currentPalette() const { return _hasCurrent ? _current : nullptr; }

private:
	byte _current[1024] = {};
	bool _hasCurrent = false;
	void loadLevels();
};

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif

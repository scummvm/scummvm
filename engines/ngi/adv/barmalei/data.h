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

#ifndef NGI_BARMALEI_DATA_H
#define NGI_BARMALEI_DATA_H

#include "common/array.h"
#include "common/stream.h"
#include "common/str.h"

#include "ngi/gameloader.h"

namespace NGI {

namespace Barmalei {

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

/** CStdioFile::ReadString (4AE10D) with 255 characters: false at the end of the file */
bool readLine(Common::SeekableReadStream &file, Common::String &line);

} // End of namespace Barmalei

} // End of namespace NGI

#endif

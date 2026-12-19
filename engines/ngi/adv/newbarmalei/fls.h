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

#ifndef NGI_NEWBARMALEI_FLS_H
#define NGI_NEWBARMALEI_FLS_H

#include "common/array.h"
#include "common/stream.h"

#include "ngi/adv/newbarmalei/newbarmalei.h"

namespace NGI {

namespace Newbarmalei {

/** The cues of a movie from FlsList_load, with the frame counter of Movie_onFrame */
class FlsCues {
public:
	/** FlsList_load (47DA60): the cues of the file; true when the file read to its end */
	bool load(Common::SeekableReadStream &stream);
	/** The cues of the file name.fls in the game folder; no file, no cues */
	bool loadFile(const Common::String &fileName);
	/** Movie_play (4074C0): the first cue is the current one, the second the next, the frame is 0 */
	void begin();
	/** Movie_onFrame (407830): true with the message when the frame is the one of the current cue */
	bool onFrame(uint16 &message);

	const Common::Array<FlsCue> &cues() const { return _cues; }
	/** dword_4E7360: the frames that were counted */
	int frame() const { return _frame; }

private:
	Common::Array<FlsCue> _cues;
	/** dword_4E735C: the current cue, -1 for none */
	int _current = -1;
	/** dword_4E7368: the cue after it, a size of the list for none */
	uint _next = 0;
	int _frame = 0;
};

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif

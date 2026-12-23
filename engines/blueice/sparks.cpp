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


#include "common/file.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Original room_load, spark part: the spark follows the path of sparkNN (NN = room), a list of
// (x, y) points followed by 5 shorts: the quote sprite of the room and the loop the player has to
// find (start and end). Room 21 also has 4 more sparks, on the paths of sparkx01..04.
void BlueIceEngine::sparksLoad() {
	for (int n = 0; n < kSparkCount; n++)
		_sparkPath[n].clear();

	sparkLoadPath(0, Common::String::format("spark%02d", _room));
	if (_room == 21) {
		for (int n = 1; n < kSparkCount; n++)
			sparkLoadPath(n, Common::String::format("sparkx%02d", n));
	}

	for (int n = 0; n < kSparkCount; n++)
		sparkInit(n);
}

void BlueIceEngine::sparkLoadPath(int n, const Common::String &name) {
	Common::SeekableReadStream *file = openEither(name.c_str());
	if (!file)
		error("Can't open file %s", name.c_str());

	int count = (file->size() - 10) / 2;
	_sparkPath[n].resize(count);
	for (int i = 0; i < count; i++)
		_sparkPath[n][i] = file->readSint16LE();

	if (n == 0) {
		_sparkQuote = file->readSint16LE();
		_sparkTargetStart = file->readSint16LE();
		_sparkTargetEnd = file->readSint16LE();
	}
	delete file;
}

// The loop the player set in the room, -1 if none. The original keeps 40 entries, of which only
// 30 are saved: rooms 30 and 31 always have none.
int16 BlueIceEngine::sparkLoopStart() const {
	return (_room < kSparkRoomCount) ? _sparkLoopStart[_room] : -1;
}

int16 BlueIceEngine::sparkLoopEnd() const {
	return (_room < kSparkRoomCount) ? _sparkLoopEnd[_room] : -1;
}

// Point of the path at the current position of spark n
void BlueIceEngine::sparkPoint(int n, int16 &x, int16 &y) const {
	const Common::Array<int16> &path = _sparkPath[n];
	int16 pos = _sparkPos[n];
	if (pos < 0 || pos + 1 >= (int)path.size()) {
		x = y = -1;
		return;
	}
	x = path[pos];
	y = path[pos + 1];
}

// Original spark_init: the whole trail goes to the first point of the path, and the spark starts
// at the beginning of the room's loop (or of the path if no loop is set)
void BlueIceEngine::sparkInit(int n) {
	if (!_sparkPath[n].empty()) {
		for (int t = 0; t < _sparkTrailLen; t++) {
			_sparkTrailX[n][t] = _sparkPath[n][0];
			_sparkTrailY[n][t] = _sparkPath[n][1];
		}
	}
	_sparkPos[n] = sparkLoopStart();
	if (_sparkPos[n] == -1)
		_sparkPos[n] = 0;
}

// Original spark_stepForward, in the room update: the trail follows the spark, which moves to the
// next point. It goes back to the start of the loop at its end, or at the end of the path.
void BlueIceEngine::sparkStepForward(int n) {
	for (int t = _sparkTrailLen - 1; t > 0; t--) {
		_sparkTrailX[n][t] = _sparkTrailX[n][t - 1];
		_sparkTrailY[n][t] = _sparkTrailY[n][t - 1];
	}
	sparkPoint(n, _sparkTrailX[n][0], _sparkTrailY[n][0]);
	_sparkPos[n] += 2;

	int16 loopStart = sparkLoopStart();
	int16 loopEnd = sparkLoopEnd();
	if (loopEnd != -1) {
		if (_sparkPos[n] >= loopEnd)
			_sparkPos[n] = loopStart;
	} else if ((int)_sparkPath[n].size() <= _sparkPos[n]) {
		_sparkPos[n] = (loopStart == -1) ? 0 : loopStart;
	}
}

// Original spark_draw: the trail (pointer frames 45, 44, 43, repeated) then the spark itself
// (frame 46) are drawn, saving the background under each of them
void BlueIceEngine::sparkDraw(int n) {
	for (int t = _sparkTrailLen - 1; t >= 0; t--) {
		const byte *sprite = _ptrsImg + (kSparkTrailFrame - t % 3) * kPointerSize * kPointerSize;
		spriteDrawSaveBg(sprite, _sparkTrailX[n][t], _sparkTrailY[n][t], kPointerSize, kPointerSize, _sparkSave[n][t + 1]);
	}

	int16 x, y;
	sparkPoint(n, x, y);
	const byte *sprite = _ptrsImg + kSparkHeadFrame * kPointerSize * kPointerSize;
	spriteDrawSaveBg(sprite, x, y, kPointerSize, kPointerSize, _sparkSave[n][0]);
}

// Original spark_updateScreen: the rectangles of the trail and the spark are shown. The original
// also shows one more trail rectangle, which is never set (at the top left corner).
void BlueIceEngine::sparkShow(int n) {
	for (int t = _sparkTrailLen - 1; t >= 0; t--)
		screenUpdateRect(_sparkTrailX[n][t], _sparkTrailY[n][t], kPointerSize, kPointerSize);

	int16 x, y;
	sparkPoint(n, x, y);
	screenUpdateRect(x, y, kPointerSize, kPointerSize);
}

// Original spark_erase: the background is put back, in the reverse order of the drawing. The
// window keeps showing the spark until that area is shown again.
void BlueIceEngine::sparkErase(int n) {
	int16 x, y;
	sparkPoint(n, x, y);
	blitRect(x, y, x + kPointerSize, y + kPointerSize, kPointerSize, _sparkSave[n][0], 2);

	for (int t = 0; t < _sparkTrailLen; t++) {
		int16 tx = _sparkTrailX[n][t];
		int16 ty = _sparkTrailY[n][t];
		blitRect(tx, ty, tx + kPointerSize, ty + kPointerSize, kPointerSize, _sparkSave[n][t + 1], 2);
	}
}

// The main loop and the room update handle the spark of a room once it is marked, and the 4 extra
// sparks of room 21
int BlueIceEngine::sparkRoomCount() const {
	if (!_roomDone8[_room])
		return 0;
	return (_room == 21) ? kSparkCount : 1;
}

} // End of namespace BlueIce

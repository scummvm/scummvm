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

const Common::Array<int16> &BlueIceEngine::sparkPathOf(int n) const {
	return (n == 0 && _sparkHopping) ? _sparkHopPath : _sparkPath[n];
}

// Point of the path at the current position of spark n
void BlueIceEngine::sparkPoint(int n, int16 &x, int16 &y) const {
	const Common::Array<int16> &path = sparkPathOf(n);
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
	const Common::Array<int16> &path = sparkPathOf(n);
	if (path.size() >= 2) {
		for (int t = 0; t < _sparkTrailLen; t++) {
			_sparkTrailX[n][t] = path[0];
			_sparkTrailY[n][t] = path[1];
		}
	}
	_sparkPos[n] = _sparkLoopStart[_room];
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

	int16 loopStart = _sparkLoopStart[_room];
	int16 loopEnd = _sparkLoopEnd[_room];
	if (loopEnd != -1) {
		if (_sparkPos[n] >= loopEnd)
			_sparkPos[n] = loopStart;
	} else if ((int)sparkPathOf(n).size() <= _sparkPos[n]) {
		_sparkPos[n] = (loopStart == -1) ? 0 : loopStart;
	}
}

// Original spark_stepWrap, used by the thought spark: same as spark_stepForward, but the spark
// goes back to the start of the path at its end
void BlueIceEngine::sparkStepWrap(int n) {
	for (int t = _sparkTrailLen - 1; t > 0; t--) {
		_sparkTrailX[n][t] = _sparkTrailX[n][t - 1];
		_sparkTrailY[n][t] = _sparkTrailY[n][t - 1];
	}
	sparkPoint(n, _sparkTrailX[n][0], _sparkTrailY[n][0]);
	_sparkPos[n] += 2;
	if (_sparkPos[n] >= (int)sparkPathOf(n).size())
		_sparkPos[n] = 0;
}

// Original do_thought, start: spark 0 follows the path of sparkhop (loaded at startup by the
// original), with a trail of 6, from its first point
void BlueIceEngine::sparkHopStart() {
	if (_sparkHopPath.empty()) {
		Common::SeekableReadStream *file = openEither("sparkhop");
		if (!file)
			error("Can't open file sparkhop");
		int count = (file->size() - 10) / 2;
		_sparkHopPath.resize(count);
		for (int i = 0; i < count; i++)
			_sparkHopPath[i] = file->readSint16LE();
		delete file;
	}

	_sparkTrailLen = kSparkTrailMax;
	_sparkHopping = true;
	sparkInit(0);
	_sparkPos[0] = 0;
}

// Original do_thought, end: spark 0 is back on the room's path, with a trail of 3
void BlueIceEngine::sparkHopEnd() {
	_sparkTrailLen = kSparkTrailNormal;
	_sparkHopping = false;
	sparkInit(0);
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

// Original WinMain, click with the sickle once the quotes screen is available: the first click
// starts the room's loop at the spark's position, the second one ends it, the third one removes
// it. The normal click handling follows.
void BlueIceEngine::sparkSetLoop() {
	if (_sparkLoopEnd[_room] != -1) {
		_sparkLoopEnd[_room] = -1;
		_sparkLoopStart[_room] = -1;
	} else if (_sparkLoopStart[_room] != -1) {
		_sparkLoopEnd[_room] = _sparkPos[0];
	} else {
		_sparkLoopStart[_room] = _sparkPos[0];
		int16 last = (int16)_sparkPath[0].size() - 10;
		if (_sparkLoopStart[_room] > last)
			_sparkLoopStart[_room] = last;
	}
	sparkUpdateState();
}

// Original room_updateSparkState: the room's spark is solved when the player's loop is within 12
// of the loop given at the end of the spark file. With no loop set, the whole path counts, and
// with no loop end, the end of the path. A solved room shows its sprite on the quotes screen.
void BlueIceEngine::sparkUpdateState() {
	if (_sparkQuote >= kSparkRoomCount)
		return;

	int16 pathLen = (int16)_sparkPath[0].size();
	int16 start = _sparkLoopStart[_room];
	int16 end = _sparkLoopEnd[_room];
	bool solved;
	if (start == -1)
		solved = _sparkTargetStart < 12 && pathLen - _sparkTargetEnd < 12;
	else if (end == -1)
		solved = ABS(start - _sparkTargetStart) < 12 && pathLen - _sparkTargetEnd < 12;
	else
		solved = ABS(start - _sparkTargetStart) < 12 && ABS(end - _sparkTargetEnd) < 12;

	if (solved)
		_sparkDone[_sparkQuote] = 1;
}

// The main loop and the room update handle the spark of a room once it is marked, and the 4 extra
// sparks of room 21
int BlueIceEngine::sparkRoomCount() const {
	if (!_roomDone8[_room])
		return 0;
	return (_room == 21) ? kSparkCount : 1;
}

} // End of namespace BlueIce

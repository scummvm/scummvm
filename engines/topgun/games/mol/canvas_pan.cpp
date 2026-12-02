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

#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/mol/canvas.h"

namespace Topgun {

int32 CanvasPlugin::scriptCanvasBeginPan(int32 from, int32 to, int32 accelerationFrames, int32 decelerationFrames, int32 frames) {
	int32 difference = from - to;
	uint32 distance = (uint32)difference;
	if (difference < 0)
		distance = 0 - distance;

	uint32 totalFrames = frames;
	if (totalFrames < kCanvasMinPanFrames)
		totalFrames = kCanvasMinPanFrames;

	if (totalFrames > kCanvasMaxPanFrames)
		totalFrames = kCanvasMaxPanFrames;

	uint32 accelerationCount = accelerationFrames;
	if (accelerationCount < 1)
		accelerationCount = 1;

	uint32 decelerationCount = decelerationFrames;
	if (decelerationCount < 1)
		decelerationCount = 1;

	if (accelerationCount + decelerationCount > totalFrames)
		accelerationCount = (totalFrames - 1) >> 1;

	double accelerationSize = (double)accelerationCount;
	double decelerationSize = (double)decelerationCount;

	double accelerationHalf = 0.0;
	if (accelerationSize > 0.0)
		accelerationHalf = accelerationSize / 2.0;

	double decelerationHalf = 0.0;
	if (decelerationSize > 0.0)
		decelerationHalf = decelerationSize / 2.0;

	double step = (double)distance / ((double)totalFrames - accelerationHalf - decelerationHalf);
	uint32 filled = 0;
	double accumulated = 0.0;
	int32 sum = 0;
	bool overrun = false;

	_context->pans.push_back(CanvasPan());

	CanvasPan &pan = _context->pans.back();
	pan.used = true;
	pan.frames.resize(totalFrames);

	for (uint32 i = 0; i < accelerationCount && !overrun; i++) {
		if (filled >= totalFrames) {
			overrun = true;
			break;
		}

		double increment = (double)(i + 1) * (step / (accelerationSize + 1.0));

		pan.frames[filled] = (int32)(int64)accumulated - sum + (int32)(int64)(increment + 0.5);
		accumulated = increment + accumulated;
		sum += pan.frames[filled];
		filled++;
	}

	uint32 middleCount = totalFrames - (accelerationCount + decelerationCount);

	for (uint32 i = 0; i < middleCount && !overrun; i++) {
		if (filled >= totalFrames) {
			overrun = true;
			break;
		}

		pan.frames[filled] = (int32)(int64)accumulated - sum + (int32)(int64)(step + 0.5);
		accumulated = step + accumulated;
		sum += pan.frames[filled];
		filled++;
	}

	for (uint32 i = decelerationCount; i != 0 && !overrun; i--) {
		if (filled >= totalFrames) {
			overrun = true;
			break;
		}

		double increment = (double)i * (step / (decelerationSize + 1.0));

		pan.frames[filled] = (int32)(int64)accumulated - sum + (int32)(int64)(increment + 0.5);
		accumulated = increment + accumulated;
		sum += pan.frames[filled];
		filled++;
	}

	int32 total = (int32)(int64)(accumulated + 0.5);
	if (total != sum && filled != 0)
		pan.frames[filled - 1] += total - sum;

	if (overrun)
		warning("CanvasPlugin::scriptCanvasBeginPan(): the %u frames of the pan are too few for %u steps", totalFrames, accelerationCount + decelerationCount + middleCount);

	return _context->pans.size();
}

int32 CanvasPlugin::scriptCanvasGetPan(int32 pan, int32 frame) {
	if (pan == 0)
		return 0;

	if (pan < 0 || (uint32)pan > _context->pans.size() || !_context->pans[pan - 1].used) {
		warning("CanvasPlugin::scriptCanvasGetPan(): the pan %d does not exist", pan);
		return 0;
	}

	const CanvasPan &entry = _context->pans[pan - 1];
	if ((uint32)frame < entry.frames.size())
		return entry.frames[frame];

	return 0;
}

int32 CanvasPlugin::scriptCanvasEndPan(int32 pan) {
	if (pan == 0)
		return 0;

	if (pan < 0 || (uint32)pan > _context->pans.size() || !_context->pans[pan - 1].used) {
		warning("CanvasPlugin::scriptCanvasEndPan(): the pan %d does not exist", pan);
		return 0;
	}

	CanvasPan &entry = _context->pans[pan - 1];
	entry.used = false;
	entry.frames.clear();

	return 0;
}

} // End of namespace Topgun

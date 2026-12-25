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

#ifndef DIRECTOR_OVERVIEW_H
#define DIRECTOR_OVERVIEW_H

#include "common/array.h"
#include "common/path.h"
#include "common/rect.h"
#include "common/str.h"

namespace Graphics {
class Font;
}

namespace Director {

class Movie;

enum OverviewKind {
	kOverviewMovie = 145,
	kOverviewSound = 1001,
	kOverviewMacPaint = 1002,
	kOverviewTimer = 1005,
	kOverviewPict = 1006,
	kOverviewGlue = 1007,
	kOverviewAccelerator = 1008,
	kOverviewNested = 2009,
	kOverviewTransition = 3000,		// and above, the number of the transition is added
	kOverviewBulletChart = 4000
};

enum OverviewFlag {
	kOverviewNoSound = 0x02,
	kOverviewUseTimer = 0x04,
	kOverviewNewColumn = 0x10,
	kOverviewShowFirst = 0x20,		// also before its delay is over
	kOverviewKeepLast = 0x40,
	kOverviewHasPosition = 0x80
};

struct OverviewIcon {
	uint16 kind;
	uint16 flags;
	Common::String name;
	// Movie: y and x of its first sprite. Sound: menu and number in it.
	// Transition: ticks from one step to the next (Director: quarter seconds), size of a step
	int16 values[2];
	int16 delay;
	int16 repeats;
	Common::Array<byte> settings;	// Bullet chart
};

// Lines of text which fly in one after the other
struct OverviewChart {
	struct Line {
		Common::String text;
		const Graphics::Font *font;
		uint32 color;
		Common::Point start, end;
		int steps;
	};

	Common::Array<Line> lines;
	uint line = 0;		// The last visible one
	int step = 0;
	bool waitForClick = false;
};

// A movie which is played on top of the stage
struct OverviewClip {
	OverviewIcon icon;
	Movie *movie = nullptr;
	bool isStarted = false;		// Its first image is visible
	bool isOver = false;

	bool isVisible() const { return isStarted && (!isOver || (icon.flags & kOverviewKeepLast)); }
};

// Slide list of VideoWorks II and the first versions of Director
class Overview {
public:
	static bool isOverview(const Common::Path &path);
	static Common::Rect getStageRect(const Common::Path &path);

	// Returns nullptr if the file is something else
	static Overview *load(const Common::Path &path);

	// The icons which are played at the same time, empty at the end
	Common::Array<OverviewIcon> readColumn();
	void rewind() { _next = 0; }

	Common::Path _path;

private:
	Common::Array<OverviewIcon> _icons;		// in the order they are played
	uint _next = 0;
};

} // End of namespace Director

#endif

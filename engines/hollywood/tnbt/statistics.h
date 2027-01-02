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

#ifndef HOLLYWOOD_TNBT_STATISTICS_H
#define HOLLYWOOD_TNBT_STATISTICS_H

#include "common/array.h"
#include "common/random.h"
#include "common/stream.h"
#include "hollywood/tnbt/text.h"

namespace Hollywood {
namespace NextBigThing {

// The menu has a button for the statistics. Only the first four numbers are true, the others grow by themselves.
class Statistics {
public:
	enum Counter {
		kSeconds, kClicks, kItems, kSteps, kZombies, kBreakups, kZebras, kLions, kClovers, kGum, kCivilizations,
		kUfos, kAbductions, kGeniuses, kDiscs, kMoney, kYogurts, kPossessions, kNeurons, kLast, kShown, kCounterCount
	};
	struct Page {
		Common::U32String title;
		Common::Array<Common::U32String> lines;
	};

	void count(Counter counter, uint amount = 1) { _counters[counter] += amount; }
	Page next(const TextStore &store, Common::RandomSource &random);
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

private:
	uint32 grow(Counter counter, Common::RandomSource &random, uint first, uint firstRange, uint more, uint moreRange);
	uint choosePage(Common::RandomSource &random);

	uint32 _counters[kCounterCount] = {};
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif

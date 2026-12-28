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

#include "common/util.h"
#include "hollywood/tnbt/statistics.h"

namespace Hollywood {
namespace NextBigThing {

// What each page says, from group 94 of room 0: the title or 0, a number that never changes, and some lines.
static const struct {
	byte title;
	const char *number;
	byte firstText, textCount;
} pages[] = {
	{30, nullptr, 0, 0}, {31, nullptr, 0, 0}, {35, nullptr, 0, 0}, {36, nullptr, 0, 0}, {37, nullptr, 0, 0},
	{38, "0", 39, 1}, {40, nullptr, 0, 0}, {0, nullptr, 0, 0}, {43, nullptr, 0, 0}, {44, nullptr, 0, 0},
	{45, nullptr, 0, 0}, {46, nullptr, 0, 0}, {47, nullptr, 0, 0}, {48, nullptr, 0, 0}, {49, nullptr, 0, 0},
	{50, "3'1416%", 51, 1}, {52, nullptr, 0, 0}, {53, nullptr, 0, 0}, {54, nullptr, 0, 0}, {75, nullptr, 76, 4},
	{80, nullptr, 0, 0}, {81, nullptr, 0, 0}, {82, nullptr, 0, 0}, {83, nullptr, 0, 0}, {84, nullptr, 0, 0},
	{85, nullptr, 0, 0}, {86, "0", 87, 1}, {0, nullptr, 88, 4}, {0, nullptr, 92, 2}, {0, nullptr, 94, 1},
	{95, "1", 96, 1}, {0, nullptr, 97, 1}, {0, nullptr, 98, 1}, {99, nullptr, 0, 0}, {28, nullptr, 0, 0},
	{29, nullptr, 0, 0}
};

// The numbers that start by chance, and get larger every time that somebody looks at them.
static const struct {
	byte page;
	Statistics::Counter counter;
	uint first, firstRange, more, moreRange;
} inventions[] = {
	{6, Statistics::kZombies, 500, 500, 10, 40}, {8, Statistics::kZebras, 1, 10, 1, 10},
	{9, Statistics::kLions, 10, 10, 10, 10}, {10, Statistics::kClovers, 10, 10, 2, 4},
	{11, Statistics::kGum, 100, 50, 20, 10}, {12, Statistics::kCivilizations, 1, 5, 1, 3},
	{13, Statistics::kUfos, 10, 10, 2, 3}, {14, Statistics::kAbductions, 10, 10, 2, 3},
	{16, Statistics::kGeniuses, 10, 10, 2, 3}, {17, Statistics::kDiscs, 3, 3, 0, 2},
	{20, Statistics::kMoney, 0, 1000000000, 0, 1000000}, {21, Statistics::kYogurts, 50, 50, 0, 100},
	{33, Statistics::kPossessions, 10, 5, 0, 5}, {35, Statistics::kNeurons, 0, 5000, 0, 1000}
};

uint32 Statistics::grow(Counter counter, Common::RandomSource &random, uint first, uint firstRange, uint more, uint moreRange) {
	uint32 &number = _counters[counter];
	number = number ? number + more + random.getRandomNumber(moreRange - 1) : first + random.getRandomNumber(firstRange - 1);
	return number;
}

uint Statistics::choosePage(Common::RandomSource &random) {
	// They come one after the other, and now and then the first one is in between.
	uint32 &shown = _counters[kShown], &last = _counters[kLast];
	if (shown == 15 || (shown > 10 && !random.getRandomNumber(9))) {
		shown = 0;
		return 0;
	}
	++shown;
	last = last % (ARRAYSIZE(pages) - 1) + 1;
	return last;
}

Statistics::Page Statistics::next(const TextStore &store, Common::RandomSource &random) {
	const auto text = [&store](uint index) { return store.get(0, 94, index); };
	const uint number = choosePage(random), seconds = _counters[kSeconds];
	Page page;
	if (pages[number].title)
		page.title = text(pages[number].title);
	if (pages[number].number)
		page.lines.push_back(Common::U32String(pages[number].number));
	for (uint i = 0; i < pages[number].textCount; ++i)
		page.lines.push_back(text(pages[number].firstText + i));
	for (uint i = 0; i < ARRAYSIZE(inventions); ++i) {
		if (inventions[i].page == number)
			page.lines.push_back(Common::U32String::format(number == 20 ? "$ %u" : "%u", grow(inventions[i].counter, random,
				inventions[i].first, inventions[i].firstRange, inventions[i].more, inventions[i].moreRange)));
	}
	switch (number) {
	case 0:
		page.lines.push_back(Common::U32String::format("%u", 5 + random.getRandomNumber(4)));
		break;
	case 1:
		page.lines.push_back(Common::U32String::format("%u ", seconds / 3600) + text(32));
		page.lines.push_back(Common::U32String::format("%u ", seconds / 60 % 60) + text(33));
		page.lines.push_back(Common::U32String::format("%u ", seconds % 60) + text(34));
		break;
	case 2:
		page.lines.push_back(Common::U32String::format("%u", _counters[kClicks]));
		break;
	case 3:
		page.lines.push_back(Common::U32String::format("%u", _counters[kItems]));
		break;
	case 4:
		page.lines.push_back(Common::String::format("%.02f", _counters[kSteps] / 2000.0f));
		break;
	case 7: {
		const uint breakups = grow(kBreakups, random, 50, 50, 5, 15);
		page.lines.push_back(text(41) + Common::U32String::format(": %u", breakups));
		page.lines.push_back(text(42) + Common::U32String::format(": %u", breakups > 140 ? 5 + random.getRandomNumber(4) : 0));
		break;
	}
	case 18: {
		// The shopping list has four things out of 21.
		Common::Array<byte> things;
		for (uint i = 0; i < 21; ++i)
			things.push_back(55 + i);
		for (uint i = 0; i < 4; ++i)
			page.lines.push_back(text(things.remove_at(random.getRandomNumber(things.size() - 1))));
		break;
	}
	case 22:
	case 23:
	case 24:
	case 25: {
		static const float shares[] = {0.75f, 0.25f, 0.125f, 0.0125f};
		page.lines.push_back(Common::U32String::format("%u", (uint)(_counters[kYogurts] * shares[number - 22])));
		break;
	}
	case 34:
		page.lines.push_back(Common::U32String::format("%u", _counters[kPossessions] / 2));
		break;
	default:
		break;
	}
	return page;
}

void Statistics::save(Common::WriteStream &stream) const {
	for (uint32 counter : _counters)
		stream.writeUint32LE(counter);
}

void Statistics::load(Common::ReadStream &stream) {
	for (uint32 &counter : _counters)
		counter = stream.readUint32LE();
}

} // End of namespace NextBigThing
} // End of namespace Hollywood

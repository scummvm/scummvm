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

#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

// In the archive of the interface: what is transparent in the frame around the page, the frame, the arrows that turn the page, and
// two sizes of borders for the pictures of the goals, twice.
enum { kMaskChunk = 47, kFrameChunk, kArrowChunk, kBorderChunk = 51 };
// In the archive of the items of each chapter: the page, the picture of each goal, before and after, the links between them, and
// where they are.
enum { kPageChunk = 6, kGoalChunk };
enum { kGoalLines = 90, kPageCount = 6, kPageGoals = 7 };

// The goals have a number for the whole game. A link is there when the player has reached all its goals.
static const struct GoalPage {
	struct Place {
		byte goal;
		bool small;
		int16 x, y;
	} places[kPageGoals];
	byte links[kPageGoals][4];
} goalPages[kPageCount] = {
	{{{1, false, 534, 310}, {2, true, 199, 169}, {3, true, 199, 401}, {4, true, 199, 632}, {5, false, 1095, 441}},
		{{2, 3}, {3, 4}, {4, 1}, {1, 5}, {5, 6}}},
	{{{6, false, 228, 179}, {7, true, 813, 150}, {8, true, 813, 380}, {9, true, 479, 659}, {10, true, 813, 659},
		{11, true, 1147, 659}, {12, false, 1178, 179}},
		{{5, 6}, {6, 8}, {7, 8}, {8, 9, 10, 11}, {7, 12}, {12, 22}}},
	{{{18, false, 1051, 470}, {19, false, 389, 470}, {20, true, 731, 170}, {21, true, 1091, 170}, {22, true, 384, 170}},
		{{12, 22}, {22, 20}, {20, 21}, {21, 19}, {19, 18}, {18, 16}}},
	{{{13, false, 629, 192}, {14, false, 1178, 336}, {15, true, 270, 169}, {16, true, 199, 433}, {17, true, 534, 659}},
		{{18, 16}, {15, 16}, {16, 17}, {13, 15}, {13, 14}, {14, 17}, {14, 31}}},
	{{{23, false, 1129, 434}, {24, true, 764, 407}, {25, true, 764, 639}, {26, true, 764, 169}, {27, true, 445, 169},
		{31, true, 230, 407}},
		{{14, 31}, {31, 27}, {27, 26}, {31, 25}, {26, 24}, {24, 25, 23}, {23, 33}}},
	{{{28, false, 594, 161}, {29, true, 512, 560}, {30, true, 899, 560}, {32, true, 217, 416}, {33, true, 217, 157},
		{34, true, 1329, 214}, {35, false, 1217, 469}},
		{{23, 33}, {33, 32}, {32, 29, 30}, {29, 30, 28}, {28, 34}, {34, 35}}}
};

void NextBigThingEngine::turnToSepia() {
	for (int y = 0; y < kHeight; ++y) {
		uint32 *pixel = (uint32 *)_screen.getBasePtr(0, y);
		for (int x = 0; x < kWidth; ++x, ++pixel) {
			byte r, g, b;
			_screen.format.colorToRGB(*pixel, r, g, b);
			*pixel = _screen.format.RGBToColor(MIN(255.0f, (0.393f * r + 0.769f * g + 0.189f * b) / 1.12f),
				MIN(255.0f, (0.349f * r + 0.686f * g + 0.168f * b) / 1.2f), MIN(255.0f, (0.272f * r + 0.534f * g + 0.131f * b) / 1.2f));
		}
	}
}

bool NextBigThingEngine::loadGoalPage(uint chapter) {
	ChunkArchive interface, items;
	if (!openArchive(interface, "RESOURCE.IFZ") || !openArchive(items, itemArchive(chapter)) || !loadPicture(items, kPageChunk, _page))
		return false;
	// Each goal is unknown, to do or done.
	byte goals[kGoalCount + 1] = {};
	chapter1Goals(goals);
	chapter2Goals(goals);
	chapter3Goals(goals);
	chapter4Goals(goals);
	chapter5Goals(goals);
	chapter6Goals(goals);
	const GoalPage &page = goalPages[chapter - 1];
	uint count = 0;
	while (count < kPageGoals && page.places[count].goal)
		++count;
	RoomGraphic links;
	if (!links.load(items, kGoalChunk + count, RoomGraphic::kWideAnimation) ||
			!_pageMap.load(items, kGoalChunk + count + 1, kWidth, kHeight))
		return false;
	for (uint i = 0; i < kPageGoals && page.links[i][0]; ++i) {
		bool done = true;
		for (byte goal : page.links[i])
			done &= !goal || goals[goal] == 2;
		if (done)
			links.draw(_page, Common::Point(), i);
	}
	_goals.clear();
	for (uint i = 0; i < count; ++i) {
		const GoalPage::Place &place = page.places[i];
		RoomGraphic picture;
		if (!goals[place.goal])
			continue;
		_goals.push_back(Goal());
		Goal &goal = _goals.back();
		goal.number = place.goal;
		goal.spot = i + 1;
		goal.done = goals[place.goal] == 2;
		goal.position = Common::Point(place.x, place.y);
		if (!picture.load(items, kGoalChunk + i, RoomGraphic::kWideAnimation) ||
				!goal.border.load(interface, kBorderChunk + goal.done * 2 + place.small, RoomGraphic::kWideAnimation))
			return false;
		picture.draw(_page, Common::Point(), goal.done);
	}
	_goalPage = chapter;
	return true;
}

bool NextBigThingEngine::openSummary(uint chapter) {
	// The page is seen through a frame, over the room in sepia. The mask starts from the bottom.
	ChunkArchive archive;
	Graphics::ManagedSurface frame;
	Common::Array<byte> mask;
	const uint kMaskHeader = 18;
	if (!openArchive(archive, "RESOURCE.IFZ") || !loadPicture(archive, kFrameChunk, frame) ||
			!archive.readChunkRange(kMaskChunk, kMaskHeader, kWidth * kHeight, mask))
		return false;
	for (uint i = 0; i < ARRAYSIZE(_pageArrows); ++i) {
		if (!_pageArrows[i].load(archive, kArrowChunk + i, RoomGraphic::kWideAnimation))
			return false;
	}
	if (_closeup.w)
		_screen.copyFrom(_closeup);
	else
		drawRoom();
	turnToSepia();
	_screen.transBlitFrom(frame);
	_pageFrame.copyFrom(_screen);
	for (int y = 0; y < kHeight; ++y) {
		const byte *alpha = &mask[(kHeight - 1 - y) * kWidth];
		uint32 *pixel = (uint32 *)_pageFrame.getBasePtr(0, y);
		for (int x = 0; x < kWidth; ++x, ++pixel, ++alpha) {
			byte r, g, b;
			_pageFrame.format.colorToRGB(*pixel, r, g, b);
			*pixel = _pageFrame.format.ARGBToColor(*alpha, r, g, b);
		}
	}
	if (!loadGoalPage(chapter))
		return false;
	framePage(0);
	return true;
}

void NextBigThingEngine::framePage(int offset) {
	_closeup.copyFrom(_page);
	if (offset) {
		// The last page goes away on the other side.
		const Common::Rect area((kWidth - kPageWidth) / 2, 0, (kWidth + kPageWidth) / 2, kHeight);
		_closeup.simpleBlitFrom(_page, area, Common::Point(area.left + offset, 0));
		for (const Goal &goal : _goals)
			goal.border.draw(_closeup, goal.position + Common::Point(offset, 0), 0);
		_closeup.simpleBlitFrom(_lastPage, area, Common::Point(area.left + offset + (offset > 0 ? -kPageWidth : kPageWidth), 0));
	}
	_closeup.transBlitFrom(_pageFrame);
}

bool NextBigThingEngine::canTurnPage(bool next) const {
	return next ? _goalPage < kPageCount : _goalPage > 1;
}

void NextBigThingEngine::turnPage(bool next) {
	// It goes faster and faster, and then it slows down.
	static const byte steps[] = {45, 74, 100, 164, 164, 164, 164, 164, 164, 164, 100, 74, 45};
	const uint kStepTime = 40;
	if (!canTurnPage(next))
		return;
	_lastPage.copyFrom(_page);
	for (const Goal &goal : _goals)
		goal.border.draw(_lastPage, goal.position, 0);
	if (!loadGoalPage(next ? _goalPage + 1 : _goalPage - 1)) {
		fail("Cannot load the summary");
		return;
	}
	_busy = _pointing = _turning = true;
	int left = kPageWidth;
	const uint32 start = gameTime();
	for (uint i = 0; running() && left;) {
		for (; left && i < (gameTime() - start) / kStepTime; ++i)
			left -= steps[i];
		framePage(next ? left : -left);
		tick();
		poll(false);
	}
	_busy = _pointing = _turning = false;
	_lastPage.free();
}

void NextBigThingEngine::showGoal(uint number, uint32 id) {
	if (!running())
		return;
	uint chapter = 1;
	for (uint i = 0; i < kPageCount; ++i) {
		for (const GoalPage::Place &place : goalPages[i].places) {
			if (place.goal == number)
				chapter = i + 1;
		}
	}
	if (!openSummary(chapter)) {
		fail("Cannot load the summary");
		return;
	}
	for (const Goal &goal : _goals) {
		if (goal.number == number)
			_spot = goal.spot;
	}
	playInterfaceSound(1);
	speak(id);
	closeSummary();
}

void NextBigThingEngine::showSummary() {
	if (openSummary(chapter()))
		_summary = true;
	else
		fail("Cannot load the summary");
}

void NextBigThingEngine::closeSummary() {
	_summary = false;
	_spot = 0;
	_goals.clear();
	_closeup.free();
	_page.free();
	_pageFrame.free();
}

void NextBigThingEngine::clickSummary(bool right) {
	if (right || _spot == kPageEdge) {
		closeSummary();
	} else if (_spot == kPreviousPage || _spot == kNextPage) {
		turnPage(_spot == kNextPage);
	} else if (const Goal *goal = goalAt(_spot)) {
		if (goal->done) {
			// The narrator tells how the player did it.
			_busy = true;
			speak(TextStore::textId(0, kGoalLines, goal->number));
			_busy = false;
		}
	}
}

const NextBigThingEngine::Goal *NextBigThingEngine::goalAt(byte spot) const {
	for (const Goal &goal : _goals) {
		if (goal.spot == spot)
			return &goal;
	}
	return nullptr;
}

byte NextBigThingEngine::pageSpotAt(Common::Point position) const {
	const byte spot = _pageMap.at(RoomMap::kHotspot, position);
	return spot == kPageEdge || spot == kPreviousPage || spot == kNextPage || goalAt(spot) ? spot : 0;
}

void NextBigThingEngine::advancePage() {
	// What is under the mouse shines little by little: the border of a goal, or an arrow.
	const uint kBrightest = 7;
	for (Goal &goal : _goals)
		goal.frame = goal.spot == _spot ? MIN<uint>(goal.frame + 1, kBrightest) : 0;
	_arrowFrame = _spot == kPreviousPage || _spot == kNextPage ? MIN<uint>(_arrowFrame + 1, kBrightest) : 0;
}

void NextBigThingEngine::drawPage() {
	const uint kDisabled = 8;
	if (!_turning) {
		for (const Goal &goal : _goals)
			goal.border.draw(_screen, goal.position, goal.frame);
	}
	for (uint i = 0; i < ARRAYSIZE(_pageArrows); ++i)
		_pageArrows[i].draw(_screen, Common::Point(), !canTurnPage(i) ? kDisabled : _spot == kPreviousPage + i ? _arrowFrame : 0);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood

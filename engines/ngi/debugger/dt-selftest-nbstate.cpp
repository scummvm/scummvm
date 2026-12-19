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

#include "common/array.h"
#include "common/debug.h"
#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/quiz.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Newbarmalei;

// the messages that the code under test posts: the kind, the place z and the parent
struct Posted {
	int _cmd;
	int _z;
	int _parent;
	int _param;
};

// the list of the messages: a fixed array, so that no constructor runs at the start
struct PostedList {
	Posted _items[256] = {};
	uint _count = 0;

	uint size() const { return _count; }
	bool empty() const { return !_count; }
	void clear() { _count = 0; }
	void push_back(const Posted &posted) {
		if (_count < 256)
			_items[_count++] = posted;
	}
	const Posted &operator[](uint index) const { return _items[index]; }
};

PostedList g_posted;

void recordMessage(Game &game, Message *message) {
	Posted posted = {message->_cmd, message->_z, message->_parentId, message->_param};

	g_posted.push_back(posted);
}

int countPosted(int cmd) {
	int count = 0;

	for (uint i = 0; i < g_posted.size(); i++)
		count += g_posted[i]._cmd == cmd;

	return count;
}

// the animation of the status scene and its place
AniObject *statusAni(Game &game, int id, int copy) {
	return game._status ? game._status->aniById(id, copy) : nullptr;
}

struct StatusCheck {
	const char *_name;
	uint _failed = 0;
	uint _checks = 0;

	explicit StatusCheck(const char *name) : _name(name) {
	}

	void expect(bool condition, const char *what, int a = 0, int b = 0) {
		_checks++;

		if (!condition) {
			_failed++;
			debug("DT %s FAILED %s %d %d", _name, what, a, b);
		}
	}
};

// the places of the copies of a row: the first one at the place, the others one distance on
void checkRow(Game &game, StatusBar &bar, int row, const Common::Point &place, StatusCheck &check) {
	const int id = bar._iconIds[row];

	if (!id)
		return;

	AniObject *first = statusAni(game, id, 0);

	check.expect(first != nullptr, "first copy", row);

	if (!first)
		return;

	const int direction = row ? -1 : 1;
	const int spacing = (Ani::currentSize(first).x + 10) * direction;

	check.expect(bar._spacing[row] == spacing, "spacing", row, spacing);
	check.expect(bar._places[row] == place, "place", row);

	for (int k = 0; k < bar._counts[row]; k++) {
		AniObject *ani = statusAni(game, id, k);

		check.expect(ani != nullptr, "copy", row, k);

		if (ani) {
			check.expect(ani->pivotX() == place.x + k * spacing && ani->pivotY() == place.y, "copy place", row, k);
			check.expect(ani->_shadowsOn == 0 || k > 0, "shadows", row, k);
		}
	}

	check.expect(statusAni(game, id, bar._counts[row]) == nullptr, "no copy past the count", row);
	check.expect(bar._icons[row] == statusAni(game, id, bar._counts[row] - 1), "icon is the last copy", row);
}

// every picture of the status scene and where the marker mode puts it
void checkPictures(Game &game, StatusBar &bar, int goal, int left, int marker, int extra, StatusCheck &check) {
	Newbarmalei::Scene *scene = game._status;
	const int ids[4] = {goal, left, marker, extra};

	for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
		PictureObject *picture = scene->_pictureObjects[i];
		bool placed = false;

		for (int k = 0; k < 4; k++)
			placed = placed || (ids[k] && picture->_id == ids[k]);

		if (!placed)
			check.expect(static_cast<int>(picture->_y) == -100, "hidden picture", picture->_id);
	}

	struct Place {
		int _id;
		int _x;
	};

	const PictureObject *goalPicture = scene->pictureById(goal, 0);
	const Place places[4] = {
		{goal, goalPicture ? 800 - goalPicture->getFullSize().x : 0},
		{left, 0},
		{marker, 400},
		{extra, 400}
	};

	for (int k = 0; k < 4; k++) {
		PictureObject *picture = places[k]._id ? scene->pictureById(places[k]._id, 0) : nullptr;

		if (!picture)
			continue;

		const int height = picture->getFullSize().y;
		const int x = k == 1 ? 400 - picture->getFullSize().x : places[k]._x;

		check.expect(static_cast<int>(picture->_x) == x && static_cast<int>(picture->_y) == (80 - height) / 2, "picture place", places[k]._id, k);
	}
}

// the run of the icons of a row: the messages and the time
void checkRun(Game &game, StatusBar &bar, int row, StatusCheck &check) {
	const int count = bar._counts[row];
	int calls = 0;
	int perCopy = -1;
	int inCopy = 0;
	bool ended = false;

	g_posted.clear();

	while (!ended && calls < 10000) {
		AniObject *before = bar._icons[row];

		ended = bar.stepIcon(1, row);
		calls++;
		inCopy++;

		AniObject *after = bar._icons[row];

		if (after != before) {
			if (perCopy < 0)
				perCopy = inCopy;

			check.expect(inCopy == perCopy, "calls of a copy", row, inCopy);
			inCopy = 0;
		}

		// the animation of the copy runs on while the calls count its frames
		if (!ended && before && before->currMovement())
			game.tick();
	}

	check.expect(ended, "the row ends", row);
	check.expect(!bar._icons[row], "no icon left", row);
	check.expect(countPosted(1875) == calls, "message 1875 per call", countPosted(1875), calls);
	check.expect(countPosted(130) == 1, "one message 130", countPosted(130));

	for (uint i = 0; i < g_posted.size(); i++) {
		if (g_posted[i]._cmd == 130)
			check.expect(g_posted[i]._z == row + 2, "z of 130", g_posted[i]._z, row + 2);
	}

	debug("DT nbstatus row %d: %d icons, %d calls, %d for a copy", row, count, calls, perCopy);
}

void runSetup(Game &game, StatusBar &bar, const char *name, int icon0, int count0, int ticks, int goal, int left, int marker, int extra,
		int icon1, int count1, StatusCheck &check) {
	bar.setup(icon0, count0, ticks, goal, left, marker, extra, icon1, count1);

	check.expect(game._status != nullptr, "status scene");
	check.expect(bar._counts[0] == count0 && bar._counts[1] == count1, "counts");
	check.expect(bar._ticks == ticks && bar._timers[0] == ticks, "ticks");
	check.expect(bar._mode == (marker ? StatusBar::kModeMarker : (extra ? StatusBar::kModeCells : StatusBar::kModeNone)), "mode", bar._mode);

	checkRow(game, bar, 0, Common::Point(20, 40), check);
	checkRow(game, bar, 1, Common::Point(780, 40), check);

	if (marker)
		checkPictures(game, bar, goal, left, marker, extra, check);

	debug("DT nbstatus setup %s done: mode %d", name, bar._mode);
}

void testStatus() {
	Game *game = Newbarmalei::activeGame();

	if (!game || !game->_statusBar) {
		debug("DT nbstatus FAILED: no game");

		return;
	}

	StatusBar &bar = *game->_statusBar;
	StatusCheck check("nbstatus");
	Newbarmalei::MessageHandler saved = game->_handler;

	game->_handler = recordMessage;

	// the calls of the scenes: icons and markers of three scenes, cells of two, a second row
	runSetup(*game, bar, "marker 9", 969, 8, 200, 968, 966, 967, 0, 0, 0, check);

	// the time of a row: ticks calls make one step
	g_posted.clear();

	for (int i = 0; i < 400; i++)
		bar.tick(0);

	check.expect(countPosted(1875) == 2, "two steps in 400 ticks", countPosted(1875));
	check.expect(bar._timers[0] == 200, "timer after the step", bar._timers[0]);

	// the marker: its place and the goal test
	PictureObject *marker = game->_status->pictureById(967, 0);
	PictureObject *goal = game->_status->pictureById(968, 0);

	for (int x = 300; x <= 780; x += 160) {
		const bool reached = bar.setMarker(x, 0);

		check.expect(static_cast<int>(marker->_x) == x, "marker x", x);
		check.expect(reached == (x + marker->getFullSize().x >= static_cast<int>(goal->_x) + 5), "goal reached", x);
	}

	check.expect(!bar.setMarker(100, 1), "no marker of the row 1");

	// the marker picture: the old one goes up, the new one is centred at the old place
	bar.setMarkerPicture(966);
	check.expect(static_cast<int>(marker->_y) == -100 && bar._markerIds[0] == 966, "marker picture", marker->_y);

	runSetup(*game, bar, "marker 568", 1030, 6, 100, 1822, 1029, 1023, 0, 0, 0, check);
	checkRun(*game, bar, 0, check);

	// a second row with the other direction
	runSetup(*game, bar, "two rows", 1030, 3, 100, 1822, 1029, 1023, 0, 1032, 2, check);
	checkRun(*game, bar, 1, check);

	// the icons of the rows come back to their places: the sign of the product is the original's
	bar.setup(1030, 3, 100, 1822, 1029, 1023, 0, 1032, 2);

	for (int row = 0; row < 2; row++) {
		AniObject *ani = bar._icons[row];
		const int copy = ani ? static_cast<uint16>(ani->_copyId) : 0;
		const int product = copy * bar._spacing[row];
		const int x = bar._places[row].x + static_cast<int16>(product);
		const int y = bar._places[row].y + static_cast<int16>(static_cast<uint32>(product) >> 16);

		bar.placeIcon(row);

		check.expect(ani && ani->pivotX() == x && ani->pivotY() == y, "placeIcon", row, copy);
		check.expect(!ani || row == 0 || copy == 0 || y == 39, "negative product moves y by one", row, y);
	}

	bar.refresh(2, true);
	check.expect(static_cast<int>(game->_status->pictureById(bar._markerIds[0], 0)->_x) == 400, "refresh marker");

	// the cells
	runSetup(*game, bar, "cells 441", 1030, 3, 150, 1032, 0, 0, 5, 0, 0, check);
	check.expect(bar._cellCount == 5 && bar._cells == 0, "cells set", bar._cellCount);

	for (int k = 0; k < 5; k++) {
		AniObject *cell = statusAni(*game, 1032, k);

		check.expect(cell && cell->pivotX() == bar._cellPlace.x + k * bar._cellSpacing && cell->pivotY() == 40, "cell place", k);
	}

	check.expect(bar._cellPlace.x == 800 - 5 * bar._cellSpacing, "cells end at the right edge", bar._cellPlace.x);
	check.expect(!bar.addCells(2) && bar._cells == 2, "two cells in", bar._cells);
	check.expect(!bar.addCells(2) && bar._cells == 4, "four cells in", bar._cells);
	check.expect(bar.addCells(7) && bar._cells == 5, "all cells in", bar._cells);
	check.expect(!bar.removeCells(1) && bar._cells == 4, "one cell out", bar._cells);
	check.expect(bar.removeCells(9) && bar._cells == 0, "no cells left", bar._cells);

	for (int k = 0; k < 5; k++) {
		AniObject *cell = statusAni(*game, 1032, k);

		check.expect(cell && cell->pivotX() == bar._cellPlace.x + k * bar._cellSpacing, "cell back at its place", k);
	}

	// clear: the copies go, the first ones stay
	bar.clear();
	check.expect(bar._counts[0] == 0 && bar._counts[1] == 0 && bar._cellCount == 0, "counts after clear");
	check.expect(!statusAni(*game, 1030, 1) && !statusAni(*game, 1032, 1), "copies are gone");
	check.expect(statusAni(*game, 1030, 0) && statusAni(*game, 1032, 0), "the first ones stay");

	game->_handler = saved;
	debug("DT nbstatus checks %u failed %u", check._checks, check._failed);
}

// the quiz: the model is written again from the listing, with the same draws of the generator
struct QuizModel {
	int _question = 0;
	int _answer = 0;
	int _options[Quiz::kMaxOptions] = {};
};

bool hasDuplicate(const int *array, int index, int count) {
	for (int i = 0; i < count; i++) {
		if (i != index && array[i] == array[index])
			return true;
	}

	return false;
}

void modelPick(Game &game, RandomPicker &pool, int count, int correctSlot, QuizModel &model) {
	const ProjectTexts &texts = game._texts;
	const int riddles = texts.riddleCount();
	const int pick = pool.pick();

	model._question = texts.riddleBase() + 2 * pick;
	model._answer = model._question + 1;

	const Common::String answerText = texts.entries()[texts.fixedCount() + 2 * pick + 1]._text;
	int slot = correctSlot;

	if (slot == -1)
		slot = g_ngi->_rnd.getRandomNumber(32767) % count;

	for (int i = 0; i < Quiz::kMaxOptions; i++)
		model._options[i] = 0;

	model._options[slot] = model._answer;

	for (int i = 0; i < count; i++) {
		if (model._options[i])
			continue;

		for (;;) {
			int k;

			do {
				k = 2 * ((g_ngi->_rnd.getRandomNumber(32767) % riddles) / 2) + 1;
				model._options[i] = texts.riddleBase() + k;
			} while (hasDuplicate(model._options, i, count));

			if (texts.entries()[texts.fixedCount() + k]._text != answerText)
				break;
		}
	}
}

void testQuiz() {
	Game *game = Newbarmalei::activeGame();

	if (!game || !game->_quiz) {
		debug("DT nbquiz FAILED: no game");

		return;
	}

	const ProjectTexts &texts = game->_texts;
	StatusCheck check("nbquiz");
	Newbarmalei::MessageHandler saved = game->_handler;

	debug("DT nbquiz riddles %u base %u fixed %u", texts.riddleCount(), texts.riddleBase(), texts.fixedCount());

	if (texts.riddleCount() < 2) {
		debug("DT nbquiz FAILED: no riddles");

		return;
	}

	game->_handler = recordMessage;

	const int counts[3] = {3, 4, 5};
	const int slots[3] = {-1, 0, 2};

	for (int seed = 1; seed <= 60; seed++) {
		for (int n = 0; n < 3; n++) {
			const int count = counts[n];
			const int slot = slots[n] >= count ? -1 : slots[n];

			// the real one and the model draw from the same state
			QuizModel model;
			g_ngi->_rnd.setSeed(seed * 17 + n);

			Quiz fresh(*game);

			fresh.init(0, count, 0, 0, 0, 0, 0, 0, slot);
			fresh._needsOptions = 1;

			const int id = fresh.start();
			const int nextDraw = g_ngi->_rnd.getRandomNumber(32767);

			g_ngi->_rnd.setSeed(seed * 17 + n);

			RandomPicker pool(texts.riddleCount() / 2);

			modelPick(*game, pool, count, slot, model);

			const int modelNext = g_ngi->_rnd.getRandomNumber(32767);

			check.expect(id == static_cast<uint16>(model._question), "question", id, model._question);
			check.expect(fresh._question == model._question && fresh._answer == model._answer, "ids", fresh._question, model._question);
			check.expect(nextDraw == modelNext, "the same draws were made", nextDraw, modelNext);
			check.expect(fresh._open == 0 && fresh._needsOptions == 0 && fresh._reaction == 0, "state after start");

			int right = 0;

			for (int i = 0; i < count; i++) {
				check.expect(fresh._options[i][0] == model._options[i], "option", i, seed);
				right += fresh._options[i][0] == fresh._answer;

				for (int j = i + 1; j < count; j++)
					check.expect(fresh._options[i][0] != fresh._options[j][0], "options differ", i, j);
			}

			check.expect(right == 1, "one right option", right, seed);
			check.expect(slot == -1 || fresh._options[slot][0] == fresh._answer, "right slot", slot, seed);
		}
	}

	// the pool: every riddle once before one again
	{
		Quiz quiz(*game);
		const int riddles = texts.riddleCount() / 2;

		quiz.init(0, 3, 0, 0, 0, 0, 0, 0, -1);

		Common::Array<int> seen;

		for (int i = 0; i < riddles * 2; i++) {
			quiz._needsOptions = 1;
			quiz.start();

			const int number = (quiz._question - static_cast<int>(texts.riddleBase())) / 2;

			if (i < riddles) {
				for (uint k = 0; k < seen.size(); k++)
					check.expect(seen[k] != number, "riddle twice in a round", number);

				seen.push_back(number);
			}
		}

		check.expect(static_cast<int>(seen.size()) == riddles, "all riddles in the first round", seen.size());
	}

	// the options of the player and the answers
	{
		Quiz quiz(*game);

		quiz.init(0, 3, 0, 0, 0, 0, 0, 0, 1);
		quiz.setAnswerAni(703);
		quiz._needsOptions = 1;
		quiz.start();

		g_posted.clear();

		for (int i = 0; i < 3; i++) {
			Message message;

			message._param = i;
			quiz._optionState[i] = 2;

			const int answer = quiz.startOption(&message);

			check.expect(answer == quiz._answer, "startOption answer", answer);
			check.expect(quiz._optionState[i] == 0, "state is reset", i);
			check.expect(g_posted.size() == static_cast<uint>(i + 1) && g_posted[i]._cmd == quiz._options[i][0], "option message", i);
			check.expect(quiz._lastRight == (quiz._options[i][0] == quiz._answer), "last right", i);
			check.expect(quiz.optionQueue(i) == static_cast<uint16>(quiz._options[i][0]), "option queue", i);
		}

		g_posted.clear();
		quiz.postCorrectAnswer();
		check.expect(g_posted.size() == 1 && g_posted[0]._cmd == 2103 && g_posted[0]._parent == 703 && g_posted[0]._param == 1, "correct answer", g_posted.size());
		g_posted.clear();
		quiz.postWrongAnswer();
		check.expect(g_posted.size() == 1 && g_posted[0]._cmd == 2103 && g_posted[0]._param == 0, "wrong answer", g_posted.size());

		// without an open riddle nothing is posted and the click is ignored
		quiz.cancel();
		g_posted.clear();
		quiz.postCorrectAnswer();
		check.expect(g_posted.empty() && quiz._open == -1, "nothing without an open riddle");

		Message click;

		click._param = 1;
		quiz._done = 0;
		check.expect(quiz.onOptionClicked(&click) == 0, "click without an open riddle");
	}

	// the reactions of the listeners go one after the other
	{
		Quiz quiz(*game);

		quiz.init(0, 3, 0, 0, 0, 0, 0, 0, -1);
		quiz._needsOptions = 1;
		quiz.start();

		Message message;
		int results[5];
		const int params[5] = {1, 0, 0, 1, 2};

		for (int i = 0; i < 5; i++) {
			message._param = params[i];
			results[i] = quiz.nextReaction(&message);
		}

		// the listener 1 is not due, 0 is (the next is 1), 0 again is not, 1 is, 2 is the last one
		check.expect(results[0] == -1 && results[1] == 1 && results[2] == -1 && results[3] == 2 && results[4] == -1, "reactions", results[1], results[3]);
		message._param = 2;
		check.expect(quiz.nextReaction(&message) == -1, "nothing after the last one");
	}

	// the cursors
	{
		Quiz quiz(*game);
		int wrong = 0;

		for (int open = 0; open < 2; open++) {
			quiz.init(0, 3, 0, open ? 703 : 0, 0, 0, 0, 0, -1);
			quiz._open = open ? 0 : -1;

			for (int id = 0; id < 5000; id++) {
				int expected = Quiz::kCursorPointer;

				if (open) {
					if (id == 136 || id == 388 || id == 2145 || id == 730)
						expected = Quiz::kCursorExclamation;
					else if (id == 570 || id == 703 || id == 2160 || id == 4014)
						expected = Quiz::kCursorQuestion;
				}

				wrong += quiz.cursorOf(id) != expected;
			}
		}

		check.expect(wrong == 0, "cursors", wrong);

		quiz.init(0, 3, 0, 5, 0, 0, 0, 0, -1);
		quiz._open = 0;
		check.expect(quiz.cursorOf(730) == Quiz::kCursorPointer, "730 needs the asker 703");
	}

	// the result of an answer: the cells, the done flag, the wrong icons
	{
		StatusBar &bar = *game->_statusBar;
		Quiz quiz(*game);

		bar.setup(1030, 3, 150, 1032, 0, 0, 3, 0, 0);
		quiz.init(1, 3, 0, 0, 0, 0, 0, 0, -1);

		g_posted.clear();

		for (int i = 0; i < 3; i++) {
			quiz._open = 0;
			quiz.showAnswerResult(true, -1);
			check.expect(quiz._open == -1, "open after the result", i);
			check.expect(quiz._done == (i == 2), "done after the third right answer", i, quiz._done);
		}

		check.expect(bar._cells == 3, "three cells", bar._cells);
		check.expect(countPosted(1875) == 0, "right answers do not take icons");

		game->_difficulty = 3;
		quiz._open = 0;
		quiz.showAnswerResult(false, 1);
		check.expect(bar._cells == 2, "a cell out", bar._cells);
		check.expect(countPosted(1875) == 13 || countPosted(1875) == 1, "the icons of the difficulty 3", countPosted(1875));

		quiz.init(0, 3, 0, 0, 0, 0, 0, 0, -1);
		g_posted.clear();
		quiz._open = 0;
		quiz.showAnswerResult(false, -1);
		check.expect(countPosted(1875) == 0, "without the flag no icons");
		game->_difficulty = 1;
	}

	game->_handler = saved;
	debug("DT nbquiz checks %u failed %u", check._checks, check._failed);
}

// the levels: the model is written again from the listing, with the same draws of the generator
void testInit() {
	Game *game = Newbarmalei::activeGame();

	if (!game || !game->_pool9 || !game->_pool10) {
		debug("DT nbinit FAILED: no game");

		return;
	}

	StatusCheck check("nbinit");
	int runs = 0;

	for (int seed = 1; seed <= 400; seed++) {
		for (int full = 0; full < 2; full++) {
			game->_fullGame = full != 0;
			game->_pool9.reset(new RandomPicker(9));
			game->_pool10.reset(new RandomPicker(10));
			g_ngi->_rnd.setSeed(seed);

			// the original runs once, with the variants at 0 from the start of the program
			for (int i = 0; i < Progress::kSlots; i++)
				game->_progressState._levelVariant[i] = 0;

			game->initLevels();

			const Progress &progress = game->_progressState;

			// the model
			RandomPicker pool10(10);
			int variant[Progress::kSlots] = {};
			int hero[Progress::kSlots] = {};
			int riddle[Progress::kSlots] = {};
			uint16 queue[Progress::kSlots] = {};

			g_ngi->_rnd.setSeed(seed);

			for (int i = 0; i < 6; i++) {
				do {
					variant[i] = g_ngi->_rnd.getRandomNumber(32767) % 6;

					bool duplicate = false;

					for (int j = 0; j < 6; j++)
						duplicate = duplicate || (j != i && variant[j] == variant[i]);

					if (!duplicate)
						break;
				} while (true);

				queue[i] = pool10.pick() + 1978;
				hero[i] = g_ngi->_rnd.getRandomNumber(32767) % 5;
			}

			for (int i = 0; i < 6; i++)
				riddle[i] = pool10.pick();

			const uint16 extra = queue[5];

			queue[5] = 0;

			const int marker = g_ngi->_rnd.getRandomNumber(32767) % 5;
			const int afterModel = g_ngi->_rnd.getRandomNumber(32767);

			int mask = 0;

			for (int i = 0; i < 6; i++) {
				check.expect(progress._levelVariant[i] == variant[i], "variant", i, seed);
				check.expect(progress._levelHero[i] == hero[i], "hero", i, seed);
				check.expect(progress._levelRiddle[i] == riddle[i], "riddle", i, seed);
				check.expect(progress._levelQueue[i] == queue[i], "queue", i, seed);
				check.expect(progress._levelScroll[i] == 0, "scroll", i);
				check.expect(progress._levelState[i] == (i == 0 && !game->_fullGame), "state", i, seed);
				check.expect(variant[i] >= 0 && variant[i] < 6, "variant range", variant[i]);
				check.expect(hero[i] >= 0 && hero[i] < 5, "hero range", hero[i]);
				check.expect(riddle[i] >= 0 && riddle[i] < 10, "riddle range", riddle[i]);
				mask |= 1 << variant[i];
			}

			check.expect(mask == 63, "the variants are a permutation", mask, seed);
			check.expect(progress._extraQueue == extra && extra >= 1978 && extra < 1988, "extra queue", progress._extraQueue, extra);
			check.expect(progress._levelQueue[5] == 0, "last queue is cleared");

			// the first five picks of the queues are all different: they are from one round of the ten
			for (int i = 0; i < 5; i++) {
				for (int j = i + 1; j < 5; j++)
					check.expect(progress._levelQueue[i] != progress._levelQueue[j], "queues differ", i, j);
			}

			check.expect(marker >= 0 && marker < 5 && progress._markers[marker + 1] == Common::Point(480, 570), "marker", marker);

			// the draws that follow are the same: nothing else was drawn
			g_ngi->_rnd.setSeed(seed);
			game->_pool9.reset(new RandomPicker(9));
			game->_pool10.reset(new RandomPicker(10));

			for (int i = 0; i < Progress::kSlots; i++)
				game->_progressState._levelVariant[i] = 0;

			game->initLevels();

			const int afterReal = g_ngi->_rnd.getRandomNumber(32767);

			check.expect(afterReal == afterModel, "same number of draws", afterReal, afterModel);
			runs++;
		}
	}

	game->_fullGame = true;
	debug("DT nbinit runs %d checks %u failed %u", runs, check._checks, check._failed);
}

} // End of anonymous namespace

bool selfTestNbState(const Common::String &tool) {
	if (tool == "nbstatus")
		testStatus();
	else if (tool == "nbquiz")
		testQuiz();
	else if (tool == "nbinit")
		testInit();
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI

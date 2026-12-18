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


#include "common/debug.h"
#include "common/hashmap.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"
#include "ngi/adv/mdream/album.h"
#include "ngi/adv/mdream/inert_env.h"
#include "ngi/adv/mdream/mdream.h"

namespace NGI {

namespace Mdream {

struct JigsawLinks {
	static int count(const AlbumJigsaw *game) {
		return game->_links.size();
	}

	// the piece and the place of the piece from the place of the one it hangs on
	static bool find(const AlbumJigsaw *game, int second, int *first, int *dx, int *dy) {
		bool found = false;

		for (uint i = 0; i < game->_links.size(); i++) {
			if (game->_links[i]._second == second) {
				*first = game->_links[i]._first;
				*dx = game->_links[i]._dx;
				*dy = game->_links[i]._dy;
				found = true;
			}
		}

		return found;
	}
};

namespace {

enum {
	kAlbumScene = 232,
	kSide = 3
};

class AlbumTestEnv : public InertEnv {
public:
	// Project_findScene, Scene_reset (40F480) and Scene_makeCurrent
	void enterScene(int sceneId) override {
		SceneTag *tag = nullptr;

		if (g_ngi->_gameLoader->getSceneTagBySceneId(sceneId, &tag) < 0) {
			warning("DT album: no scene %d", sceneId);
			return;
		}

		if (g_ngi->_currentScene != tag->_scene)
			tag->_scene->init();

		for (uint i = 0; i < tag->_scene->_aniObjects.size(); i++)
			aniReset(tag->_scene->_aniObjects[i]);

		rt()->makeSceneCurrent(tag->_scene);
	}

	void setPalette(int fade) override {
	}

	void cdPlayTrack(int track) override {
		_tracks++;
	}

	void cdQueueRandomTrack() override {
	}

	void cdStop() override {
	}

	int _tracks = 0;
};

Common::Point g_cursor;
int g_failures = 0;
int g_shots = 0;

void check(bool condition, const char *what) {
	if (!condition) {
		warning("DT album: %s", what);
		g_failures++;
	}
}

void pump(int frames) {
	for (int i = 0; i < frames; i++) {
		rt()->updateFrame();
		g_system->updateScreen();
	}
}

void shot(const char *name) {
	pump(1);
	warning("DT album shot %d: %s", ++g_shots, name);
	testShotNow();
}

void moveCursor(AlbumOverlay *game, const Common::Point &pos) {
	g_cursor = pos;
	AlbumScreen::setTestCursor(&g_cursor);
	game->mouseMove(pos);
}

bool drag(AlbumOverlay *game, const Common::Point &from, const Common::Point &to) {
	moveCursor(game, from);
	game->mouseDown(from);
	pump(1);

	for (int step = 1; step <= 6; step++) {
		moveCursor(game, Common::Point(from.x + (to.x - from.x) * step / 6, from.y + (to.y - from.y) * step / 6));
		pump(1);
	}

	const bool result = game->mouseUp(to);

	pump(2);

	return result;
}

bool click(AlbumOverlay *game, const Common::Point &pos) {
	return drag(game, pos, pos);
}

// the piece a press takes (AlbumGame_mouseDown 404990): the last one whose frame holds the point
const AlbumPiece *pieceAtPress(const AlbumGame *game, int x, int y) {
	for (int i = game->_pieces.size() - 1; i >= 0; i--) {
		AlbumPiece *piece = game->_pieces[i];

		if (piece->isPointInside(x, y) && (static_cast<int>(piece->_x) < kScreenWidth || static_cast<int>(piece->_y) < kScreenHeight))
			return piece;
	}

	return nullptr;
}

// a pixel of the piece that is not white, the nearest to the middle, where a press takes this piece
bool hitPoint(const AlbumGame *game, const AlbumPiece *piece, Common::Point *point) {
	const int centerX = piece->_dib._width / 2;
	const int centerY = piece->_dib._height / 2;
	int best = -1;

	for (int y = 0; y < piece->_dib._height; y++) {
		for (int x = 0; x < piece->_dib._width; x++) {
			const int distance = (x - centerX) * (x - centerX) + (y - centerY) * (y - centerY);

			if (piece->_dib.pixel(x, y) == paletteWhite() || (best >= 0 && distance >= best))
				continue;

			if (pieceAtPress(game, static_cast<int>(piece->_x) + x, static_cast<int>(piece->_y) + y) != piece)
				continue;

			best = distance;
			point->x = static_cast<int>(piece->_x) + x;
			point->y = static_cast<int>(piece->_y) + y;
		}
	}

	return best >= 0;
}

// the pieces change their place in the list when they are sorted
AlbumPiece *pieceByIndex(AlbumGame *game, int index) {
	for (uint i = 0; i < game->_pieces.size(); i++) {
		if (game->_pieces[i]->_index == index)
			return game->_pieces[i];
	}

	return nullptr;
}

void setFilmFirst(AlbumGame *game, int first) {
	for (int guard = 0; guard < 64 && game->_film->_first != first; guard++)
		game->_film->scrollBy(game->_film->_first < first ? -1 : 1, true, nullptr);
}

void testOrderGame() {
	AlbumTestEnv env;
	Dispatcher dispatcher(&env);
	AlbumGame *game = static_cast<AlbumGame *>(createAlbumOrderGame(&dispatcher, 0, 233));

	pump(20);
	shot("order: the pieces on the table");
	debug("DT album: the order game has %d pieces", (int)game->_pieces.size());
	check(game->_pieces.size() == 16, "the order game has 16 pieces");

	// every piece goes to the place of its number in the strip
	for (int number = 0; number < static_cast<int>(game->_pieces.size()); number++) {
		AlbumPiece *piece = pieceByIndex(game, number);
		Common::Point from;

		if (!piece || !hitPoint(game, piece, &from)) {
			check(false, "the order game piece is not there");
			continue;
		}

		const int first = MAX(0, number - 5);

		setFilmFirst(game, first);

		// below y 460 the cursor scrolls the strip; the piece stays right of x 43 or the game lets it go
		drag(game, from, Common::Point(MAX(79, from.x - static_cast<int>(piece->_x) + 45), MIN(85 * (number - first) + 42, 445)));

		if (number == 2)
			shot("order: three pieces in the strip");
	}

	pump(10);
	shot("order: all pieces in the strip");
	check((dispatcher._albumSolvedMask & 8) != 0, "the order game is solved");
	pump(120);
	shot("order: the result");

	delete game;
	pump(5);
	shot("order: the game is closed");
}

// the book shows the pictures of the games, a picture is chosen, the lamp ends the album
void testButtons() {
	AlbumTestEnv env;
	Dispatcher dispatcher(&env);
	AlbumGame *game = static_cast<AlbumGame *>(createAlbumOrderGame(&dispatcher, 1, 233));

	pump(20);

	// a point of the book that no piece covers (other data shuffle the pieces to other places)
	Common::Point book(300, 440);
	int nearest = -1;

	for (int y = 0; y < kScreenHeight; y++) {
		for (int x = 0; x < kScreenWidth; x++) {
			const int distance = (x - 300) * (x - 300) + (y - 440) * (y - 440);

			if ((nearest >= 0 && distance >= nearest) || !albumPictureHit(game->_buttons[2], x, y) || pieceAtPress(game, x, y))
				continue;

			nearest = distance;
			book = Common::Point(x, y);
		}
	}

	check(nearest >= 0, "the book has a place that no piece covers");
	check(click(game, book), "the book does not end the album");
	pump(20);
	check(game->_closing != 0, "the book shows the pictures");
	shot("buttons: the pictures of the games");

	// the picture of the fourth game
	check(click(game, Common::Point(261 + 10, 187 + 10)), "a picture does not end the album");
	pump(20);
	check(game->_closing == 0, "the picture was chosen");
	shot("buttons: a new game");

	// the pieces would cover the lamp
	for (uint i = 0; i < game->_pieces.size(); i++)
		game->_pieces[i]->_x = 2 * kScreenWidth;

	// the lamp is the first button
	Common::Point lamp(453, 436);

	for (int y = 409; y < 409 + 54; y++) {
		for (int x = 429; x < 429 + 49; x++) {
			if (albumPictureHit(game->_buttons[0], x, y) && (x - 453) * (x - 453) + (y - 436) * (y - 436) < (lamp.x - 453) * (lamp.x - 453) + (lamp.y - 436) * (lamp.y - 436))
				lamp = Common::Point(x, y);
		}
	}

	check(!click(game, lamp), "the lamp ends the album");

	delete game;
	pump(5);
	shot("buttons: the album is closed");
}

// BFS over the 3 x 3 board: the moves that bring the tiles home
bool solveBoard(const int *board, Common::Array<int> *moves) {
	const int goal = 0;
	uint32 start = 0;

	for (int i = 0; i < kSide * kSide; i++)
		start = start * 9 + board[i];

	uint32 target = 0;

	for (int i = 0; i < kSide * kSide; i++)
		target = target * 9 + (i == kSide * kSide - 1 ? 8 : i);

	Common::HashMap<uint32, uint32> parent;
	Common::Array<uint32> queue;

	parent[start] = start;
	queue.push_back(start);

	for (uint head = 0; head < queue.size() && !parent.contains(target); head++) {
		const uint32 state = queue[head];
		int cells[9];
		uint32 rest = state;

		for (int i = 8; i >= 0; i--) {
			cells[i] = rest % 9;
			rest /= 9;
		}

		int blank = 0;

		while (cells[blank] != 8)
			blank++;

		const int dx[4] = { 1, -1, 0, 0 };
		const int dy[4] = { 0, 0, 1, -1 };

		for (int d = 0; d < 4; d++) {
			const int x = blank % kSide + dx[d];
			const int y = blank / kSide + dy[d];

			if (x < 0 || y < 0 || x >= kSide || y >= kSide)
				continue;

			int next[9];

			memcpy(next, cells, sizeof(next));
			SWAP(next[blank], next[y * kSide + x]);

			uint32 key = 0;

			for (int i = 0; i < 9; i++)
				key = key * 9 + next[i];

			if (!parent.contains(key)) {
				parent[key] = state;
				queue.push_back(key);
			}
		}
	}

	if (!parent.contains(target))
		return false;

	Common::Array<int> reverse;

	for (uint32 key = target; key != start; key = parent[key]) {
		const uint32 before = parent[key];
		int after[9];
		int previous[9];
		uint32 rest = key;
		uint32 rest2 = before;

		for (int i = 8; i >= 0; i--) {
			after[i] = rest % 9;
			rest /= 9;
			previous[i] = rest2 % 9;
			rest2 /= 9;
		}

		// the cell that the blank left is where the tile was
		for (int i = 0; i < 9; i++) {
			if (previous[i] != 8 && after[i] == 8)
				reverse.push_back(i);
		}
	}

	for (int i = reverse.size() - 1; i >= 0; i--)
		moves->push_back(reverse[i]);

	(void)goal;

	return true;
}

void testPuzzle15() {
	AlbumTestEnv env;
	Dispatcher dispatcher(&env);
	AlbumGame *game = static_cast<AlbumGame *>(createAlbumPuzzle15(&dispatcher, 0, kSide));

	pump(20);
	shot("puzzle15: shuffled");
	check(game->_pieces.size() == 8, "the sliding puzzle has 8 tiles");

	if (game->_pieces.size() != 8) {
		delete game;
		return;
	}

	const int width = game->_pieces[0]->_dib._width;
	const int height = game->_pieces[0]->_dib._height;
	int minX = 10000;
	int minY = 10000;

	for (uint i = 0; i < game->_pieces.size(); i++) {
		minX = MIN(minX, game->_pieces[i]->_homeX);
		minY = MIN(minY, game->_pieces[i]->_homeY);
	}

	int board[9];

	for (int i = 0; i < 9; i++)
		board[i] = 8;

	for (uint i = 0; i < game->_pieces.size(); i++) {
		const int column = (static_cast<int>(game->_pieces[i]->_x) - minX) / width;
		const int row = (static_cast<int>(game->_pieces[i]->_y) - minY) / height;
		const int home = ((game->_pieces[i]->_homeY - minY) / height) * kSide + (game->_pieces[i]->_homeX - minX) / width;

		if (column >= 0 && column < kSide && row >= 0 && row < kSide)
			board[row * kSide + column] = home;
	}

	Common::Array<int> moves;

	check(solveBoard(board, &moves), "the shuffle can be solved");
	debug("DT album: the sliding puzzle needs %d moves", (int)moves.size());

	for (uint m = 0; m < moves.size(); m++) {
		const int cell = moves[m];
		const int x = minX + (cell % kSide) * width + width / 2;
		const int y = minY + (cell / kSide) * height + height / 2;

		click(game, Common::Point(x, y));

		if (m == moves.size() / 2)
			shot("puzzle15: half way");
	}

	pump(10);
	shot("puzzle15: all tiles home");
	check((dispatcher._albumSolvedMask & 1) != 0, "the sliding puzzle is solved");
	pump(120);
	shot("puzzle15: the result");

	delete game;
	pump(5);
}

void testPaint() {
	AlbumTestEnv env;
	Dispatcher dispatcher(&env);
	AlbumGame *game = static_cast<AlbumGame *>(createAlbumPaint(&dispatcher, 0));

	pump(20);
	shot("paint: the empty picture");
	check(game->_pieces.size() == 20, "the paint game has 20 colours");


	const Common::Point spots[4] = { Common::Point(380, 160), Common::Point(430, 200), Common::Point(400, 250), Common::Point(350, 220) };
	int used = 0;

	for (uint i = 1; i < game->_pieces.size() && used < 3; i++) {
		AlbumPiece *swatch = game->_pieces[i];
		Common::Point from;

		if (static_cast<int>(swatch->_y) < 0 || static_cast<int>(swatch->_y) > 380 || !hitPoint(game, swatch, &from))
			continue;

		click(game, from);
		moveCursor(game, spots[used]);

		for (int s = 0; s < 4; s++)
			click(game, Common::Point(spots[s].x + used * 12, spots[s].y));

		used++;
		shot("paint: coloured");
	}

	check(used == 3, "three colours were used");
	check((dispatcher._albumSolvedMask & 2) != 0, "the paint game counts as solved");

	static_cast<AlbumScreen *>(game)->isSolved();
	pump(120);
	shot("paint: the result");

	delete game;
	pump(5);
}

void testJigsaw() {
	AlbumTestEnv env;
	Dispatcher dispatcher(&env);
	AlbumJigsaw *game = static_cast<AlbumJigsaw *>(createAlbumJigsaw(&dispatcher, 0));

	pump(20);
	shot("jigsaw: the pieces on the table");
	check(game->_pieces.size() == 9, "the jigsaw has 9 pieces");
	check(JigsawLinks::count(game) == 12, "the jigsaw has 12 links");

	if (game->_pieces.size() != 9) {
		delete game;
		return;
	}

	// the first piece goes to the top left of the table, then every piece to its neighbour
	Common::Point from;
	AlbumPiece *corner = pieceByIndex(game, 0);

	if (hitPoint(game, corner, &from))
		drag(game, from, Common::Point(from.x - static_cast<int>(corner->_x) + 250, from.y - static_cast<int>(corner->_y) + 30));

	for (int number = 1; number < 9; number++) {
		int firstPiece = 0;
		int linkX = 0;
		int linkY = 0;
		AlbumPiece *piece = pieceByIndex(game, number);

		if (!JigsawLinks::find(game, number, &firstPiece, &linkX, &linkY) || !hitPoint(game, piece, &from)) {
			check(false, "the jigsaw piece has no link");
			continue;
		}

		const AlbumPiece *anchor = pieceByIndex(game, firstPiece);
		const int targetX = static_cast<int>(anchor->_x) + linkX;
		const int targetY = static_cast<int>(anchor->_y) + linkY;
		const Common::Point to(from.x + targetX - static_cast<int>(piece->_x), from.y + targetY - static_cast<int>(piece->_y));

		drag(game, from, to);

		if (number == 4)
			shot("jigsaw: half of the pieces");
	}

	pump(10);
	shot("jigsaw: all pieces together");
	check((dispatcher._albumSolvedMask & 4) != 0, "the jigsaw is solved");
	pump(120);
	shot("jigsaw: the result");

	delete game;
	pump(5);
}


enum {
	kPlanPuzzle15 = 1,
	kPlanPaint = 2,
	kPlanJigsaw = 3
};

AlbumOverlay *g_planOverlay = nullptr;
int g_planGame = 0;
int g_planFrames = 0;

void planJigsaw(AlbumJigsaw *game) {
	int x[9];
	int y[9];

	for (int i = 0; i < 9; i++) {
		AlbumPiece *piece = pieceByIndex(game, i);

		x[i] = piece ? static_cast<int>(piece->_x) : 0;
		y[i] = piece ? static_cast<int>(piece->_y) : 0;
	}

	Common::Point from;
	AlbumPiece *corner = pieceByIndex(game, 0);

	if (corner && hitPoint(game, corner, &from)) {
		debug("PLAN drag %d %d %d %d", from.x, from.y, from.x - x[0] + 250, from.y - y[0] + 30);
		x[0] = 250;
		y[0] = 30;
	}

	for (int number = 1; number < 9; number++) {
		int firstPiece = 0;
		int linkX = 0;
		int linkY = 0;
		AlbumPiece *piece = pieceByIndex(game, number);

		if (!piece || !JigsawLinks::find(game, number, &firstPiece, &linkX, &linkY) || !hitPoint(game, piece, &from))
			continue;

		const int targetX = x[firstPiece] + linkX;
		const int targetY = y[firstPiece] + linkY;

		debug("PLAN drag %d %d %d %d", from.x, from.y, from.x + targetX - x[number], from.y + targetY - y[number]);
		x[number] = targetX;
		y[number] = targetY;
	}
}

void planPuzzle15(AlbumGame *game) {
	if (game->_pieces.size() != 8)
		return;

	const int width = game->_pieces[0]->_dib._width;
	const int height = game->_pieces[0]->_dib._height;
	int minX = 10000;
	int minY = 10000;

	for (uint i = 0; i < game->_pieces.size(); i++) {
		minX = MIN(minX, game->_pieces[i]->_homeX);
		minY = MIN(minY, game->_pieces[i]->_homeY);
	}

	int board[9];

	for (int i = 0; i < 9; i++)
		board[i] = 8;

	for (uint i = 0; i < game->_pieces.size(); i++) {
		const int column = (static_cast<int>(game->_pieces[i]->_x) - minX) / width;
		const int row = (static_cast<int>(game->_pieces[i]->_y) - minY) / height;
		const int home = ((game->_pieces[i]->_homeY - minY) / height) * kSide + (game->_pieces[i]->_homeX - minX) / width;

		if (column >= 0 && column < kSide && row >= 0 && row < kSide)
			board[row * kSide + column] = home;
	}

	Common::Array<int> moves;

	if (!solveBoard(board, &moves))
		return;

	for (uint m = 0; m < moves.size(); m++)
		debug("PLAN click %d %d", minX + (moves[m] % kSide) * width + width / 2, minY + (moves[m] / kSide) * height + height / 2);
}

void planPaint(AlbumGame *game) {
	const Common::Point spots[4] = { Common::Point(380, 160), Common::Point(430, 200), Common::Point(400, 250), Common::Point(350, 220) };
	int used = 0;

	for (uint i = 1; i < game->_pieces.size() && used < 3; i++) {
		AlbumPiece *swatch = game->_pieces[i];
		Common::Point from;

		if (static_cast<int>(swatch->_y) < 0 || static_cast<int>(swatch->_y) > 380 || !hitPoint(game, swatch, &from))
			continue;

		debug("PLAN click %d %d", from.x, from.y);

		for (int s = 0; s < 4; s++)
			debug("PLAN click %d %d", spots[s].x + used * 12, spots[s].y);

		used++;
	}
}

} // End of anonymous namespace

bool selfTestAlbum() {
	g_failures = 0;
	g_shots = 0;

	if (!rt() || !g_ngi->_currentScene || g_ngi->_currentScene->_sceneId != kAlbumScene) {
		warning("DT album: the test needs --boot-param=%d", kAlbumScene);
		return false;
	}

	testOrderGame();
	testButtons();
	testPuzzle15();
	testPaint();
	testJigsaw();

	AlbumScreen::setTestCursor(nullptr);
	debug("DT album: %d shots, %d failures", g_shots, g_failures);

	return g_failures == 0;
}

// the debug channel shows the mouse moves that solve the game that was started
void albumPlanStart(AlbumOverlay *overlay, int game) {
	if (!debugChannelSet(3, kDebugEvents))
		return;

	debug("PLANGAME %d task %d", game, static_cast<AlbumScreen *>(overlay)->_taskId);
	g_planOverlay = overlay;
	g_planGame = game;
	g_planFrames = 0;
}

void albumPlanTick() {
	if (!g_planOverlay)
		return;

	if (rt()->dispatcher()._overlayObject != g_planOverlay) {
		g_planOverlay = nullptr;
		return;
	}

	if (++g_planFrames != 60)
		return;

	AlbumGame *game = static_cast<AlbumGame *>(g_planOverlay);

	g_planOverlay = nullptr;

	if (g_planGame == kPlanJigsaw)
		planJigsaw(static_cast<AlbumJigsaw *>(game));
	else if (g_planGame == kPlanPuzzle15)
		planPuzzle15(game);
	else if (g_planGame == kPlanPaint)
		planPaint(game);
}

} // End of namespace Mdream

} // End of namespace NGI

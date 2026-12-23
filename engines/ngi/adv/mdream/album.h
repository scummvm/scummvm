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


#ifndef NGI_MDREAM_ALBUM_H
#define NGI_MDREAM_ALBUM_H

#include "common/array.h"
#include "common/rect.h"

#include "ngi/gfx.h"
#include "ngi/adv/mdream/album_gfx.h"
#include "ngi/adv/mdream/dispatcher.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

class Dispatcher;
class AlbumGame;

/** A picture of the album games: the pixels are kept in rows as the games change them */
class AlbumPiece : public PictureObject {
public:
	/** PictureObject_ctorFromBitmap (42BB10) with the number of the piece in the picture */
	AlbumPiece(const Dib &dib, int index);

	/** The pixels of the piece are these from now on */
	void setDib(const Dib &dib);

	Dib _dib;
	/** The number of the piece in the picture (+44 of the texture) */
	int _index;
	/** The place of the piece in the picture (+36, +40 of the texture) */
	int _homeX;
	int _homeY;
	/** The message of the sound of the piece (+4) */
	int _soundMessage;
};

/** The picture of the library of the scene 232 */
PictureObject *albumLoadPicture(const char *name);
/** PictureObject_draw (-1, -1): the picture at its place */
void albumDrawPicture(PictureObject *picture);
/** g_albumTaskIds (44E488): the place of the object of a picture in the table, 9 if not there */
int albumTaskIndex(uint16 taskId);
uint16 albumTaskId(int index);
/** g_gamePositions (4511F8): where the picture of the game of the table place is shown */
Common::Point albumGamePos(int index);
/** PictureObject_isPixelHit of a picture of the library */
bool albumPictureHit(PictureObject *picture, int x, int y);

/** FilmStrip (vtable 4470F0): the strip of the pictures at the left of the album */
class FilmStrip {
public:
	/** FilmStrip_ctor (402EF0) */
	FilmStrip();
	/** FilmStrip dtor: the strip does not own the pieces */
	~FilmStrip();

	/** FilmStrip_draw (403000) */
	void draw();
	/** FilmStrip_shift (4030E0): the pieces on the strip and the strip move; redraw shows it */
	void shift(int dx, int dy, bool redraw, AlbumOverlay *overlay);
	/** FilmStrip_scrollBy (4031A0) */
	void scrollBy(int steps, bool redraw, AlbumOverlay *overlay);
	/** FilmStrip_bounce (403300) */
	void bounce(int direction, bool redraw, AlbumOverlay *overlay);
	/** FilmStrip_dropThumb (4033B0, 4017A0); game is the running game of the build of 1999 */
	void dropThumb(int x, int y, AlbumPiece *piece, AlbumGame *game = nullptr);
	/** FilmStrip_hitTest (4034E0): the phase of the picture under the point */
	Phase *hitTest(int x, int y);

	/** +4: elem1.dib, drawn after the film */
	PictureObject *_elem;
	/** +12: the piece on every place of the strip (count at +8) */
	Common::Array<AlbumPiece *> _slots;
	/** +16: the place on the strip that is the first one on the screen */
	int _first;
	/** +20: film__.dib */
	PictureObject *_film;
	/** +24: the phases of the pictures that the strip shows */
	Common::Array<Phase *> _thumbs;
};

/** AlbumScreen (vtable 447100): the scene 232 with the buttons, base of all album games */
class AlbumScreen : public AlbumOverlay {
public:
	/** AlbumScreen_ctor (4035A0) */
	explicit AlbumScreen(Dispatcher *dispatcher);
	/** AlbumScreen_dtor (403910) */
	~AlbumScreen() override;

	/** Vtable slot 1: AlbumScreen_update (403AA0) */
	void render() override;
	/** A piece of the game is under the point (the hover pictures of 1999 wait for none) */
	virtual bool pieceAt(const Common::Point &pos) const;
	bool mouseUp(const Common::Point &pos) override;
	bool mouseDown(const Common::Point &pos) override;
	bool mouseMove(const Common::Point &pos) override;
	void autoCheck() override;

	/** Vtable slot 6: AlbumScreen_buttonPressed (404060) */
	virtual bool buttonPressed(int button);
	/** Vtable slot 7 (4044F0): the game is solved */
	bool isSolved() override;
	/** Vtable slot 8 (404500) */
	virtual bool showResult();
	/** Vtable slot 9 (4044E0) */
	virtual void setup();

	/** The scroll of the strip when the cursor is at the top or the bottom */
	void scrollFilm(const Common::Point &pos, bool holding = false);
	void scrollPause();
	/** Scene_draw, the overlay and vrtFlush */
	void redraw();
	/** msg_dispatch of the message of the kind */
	void dispatchKind(int kind);
	/** GetCursorPos */
	Common::Point cursorPos() const;
	/** One frame of a loop that waits for the movement of the buttons, paced as the original */
	void modalFrame(AniObject *shadowObject);

	/** The place of the cursor while a test runs, in place of the mouse */
	static void setTestCursor(const Common::Point *pos);

	Dispatcher *_dispatcher;
	/** +4: the bit of the game in the solved mask */
	uint16 _kind;
	/** +8: the album shows the pictures of the games */
	int _closing;
	/** +12, +16, +20 */
	int _buttonCount;
	PictureObject **_buttons;
	PictureObject **_hovers;
	/** +28: the button that went down */
	PictureObject *_pressed;
	/** +32 */
	FilmStrip *_film;
	/** +36: the object of the picture in the scene */
	uint16 _taskId;
	/** g_albumInputEnabled (45126C) */
	bool _inputEnabled;
	/** g_track18Started */
	bool _track18Started;

private:
	Common::Rect _savedView;
	NGI::Scene *_savedScene;
};

/** The pieces of the pictures that the games drag over the scene, base of the four games */
class AlbumGame : public AlbumScreen {
public:
	explicit AlbumGame(Dispatcher *dispatcher);
	/** AlbumGame_dtorBody (404620) */
	~AlbumGame() override;

	/** Vtable slot 1: sub_404860 */
	void render() override;
	bool mouseUp(const Common::Point &pos) override;
	bool mouseDown(const Common::Point &pos) override;
	bool mouseMove(const Common::Point &pos) override;
	void autoCheck() override;

	/** AlbumGame_addPiece (404720): the piece of the number from the small picture and the hint */
	void addPiece(int index, Phase *small, Phase *hint);
	bool pieceAt(const Common::Point &pos) const override;
	/** sub_402B40: the piece goes beside the film strip, 10 pixels right of any piece there (1999) */
	void placeBesideFilm(AlbumPiece *piece);
	/** The end of a drop in 1999: a solved game counts and the check waits for its timer */
	void checkAfterDrop();
	/** sub_4073F0 of the timer of the check: the game is checked now (1999) */
	void disarmCheck();

	/** +40, +44 */
	Common::Array<AlbumPiece *> _pieces;
	/** +48: the piece in the hand */
	AlbumPiece *_grabbed;
	/** +52, +56: the cursor in the picture, +60, +64: the cursor when the piece was taken */
	int _grabDx;
	int _grabDy;
	int _grabMouseX;
	int _grabMouseY;

protected:
	/** The pieces are sorted by z (first the biggest) and get the z 256, 255, ... */
	void sortPieces();
	/** The film strip does not point at the pieces any more, the pieces are freed */
	void freePieces();
	/** The solved bit of the game is set */
	void markSolved();
};

/** AlbumOrderGame (vtable 447150): the pictures of the strip are put in order */
class AlbumOrderGame : public AlbumGame {
public:
	/** AlbumOrderGame_ctor (4050B0) */
	AlbumOrderGame(Dispatcher *dispatcher, int index, int picture);
	/** sub_4051D0 */
	~AlbumOrderGame() override;

	bool mouseUp(const Common::Point &pos) override;
	bool isSolved() override;
	bool showResult() override;
	void setup() override;

private:
	/** The movement of the wrong order leaves the picture and the queue of the result is as it was */
	void dropLargeMovement();

	/** +68, +70: the object of the movement and the object of the hints */
	uint16 _largeAniId;
	uint16 _pictureId;
	/** +72: the movement of the order of the player */
	Movement *_largeMovement;
};

/** AlbumPuzzle15 (vtable 447178): the tiles slide into the empty place */
class AlbumPuzzle15 : public AlbumGame {
public:
	/** AlbumPuzzle15_ctor (406220) */
	AlbumPuzzle15(Dispatcher *dispatcher, int index, int side);
	/** AlbumPuzzle15_dtor (406390) */
	~AlbumPuzzle15() override;

	bool mouseUp(const Common::Point &pos) override;
	bool mouseDown(const Common::Point &pos) override;
	bool mouseMove(const Common::Point &pos) override;
	bool isSolved() override;
	bool showResult() override;
	/** AlbumPuzzle15_shuffle (406410) */
	void setup() override;

private:
	/** Every tile is where it belongs; the tiles that a result hid come back first */
	bool tilesHome();
	/** The x of the hidden tiles is shifted by dword_4510F8 (the picture hides, plays, shows) */
	void moveTiles(int dx);
	/** The tile at the top left of the picture */
	AlbumPiece *firstTile() const;

	/** +68: the tiles on a side */
	int _side;
	/** +72, +76: the size of a tile and one more */
	int _tileWidth;
	int _tileHeight;
	/** +80: the empty place */
	PictureObject *_blank;
	/** +84: the shuffle is over */
	bool _ready;
	/** dword_451190, dword_451194 */
	int _lastBlankX;
	int _lastBlankY;
};

/** AlbumPaint (vtable 4471A0): the picture is coloured */
class AlbumPaint : public AlbumGame {
public:
	/** AlbumPaint_ctor (4074A0) */
	AlbumPaint(Dispatcher *dispatcher, int index);
	/** AlbumPaint_dtor (407A80) */
	~AlbumPaint() override;

	void render() override;
	bool mouseUp(const Common::Point &pos) override;
	bool mouseDown(const Common::Point &pos) override;
	bool mouseMove(const Common::Point &pos) override;
	/** sub_4082D0 */
	void autoCheck() override;
	/** AlbumPaint_checkSolved (4083D0) */
	bool isSolved() override;
	/** sub_408290 */
	bool showResult() override;
	/** AlbumPaint_setup (407B30) */
	void setup() override;

private:
	/** sub_405D60, sub_405E40: the picture of the brush comes back (stop: the task object stops) */
	void resetBrush(bool stop);

	/** +84: brush.dib */
	AlbumPiece *_brush;
	/** +88, +92: where the button went down */
	Common::Point _down;
	/** +96: the colour of the brush */
	int _colour;
	/** +76: the movement of the picture, +80: the picture that is coloured */
	Movement *_large;
	AlbumPiece *_picture;
	/** +100, +1124: the colours of the regions and the colours they are painted with */
	int _regions[256];
	int _paints[256];
};

/** The headless test of the four games of the album: they are played by the mouse and solved */
bool selfTestAlbum();
/** The debug channel gets the moves that solve the game (1 sliding, 2 painting, 3 jigsaw) */
void albumPlanStart(AlbumOverlay *overlay, int game);
void albumPlanTick();

struct JigsawLinks;

/** AlbumJigsaw (vtable 4471C8): the pieces of the picture are put together */
class AlbumJigsaw : public AlbumGame {
public:
	/** AlbumJigsaw_ctor (408710) */
	AlbumJigsaw(Dispatcher *dispatcher, int index);

	bool mouseUp(const Common::Point &pos) override;
	bool mouseDown(const Common::Point &pos) override;
	bool mouseMove(const Common::Point &pos) override;
	/** AlbumJigsaw_checkSolved (4095E0) */
	bool isSolved() override;
	/** AlbumJigsaw_showResult (409960) */
	bool showResult() override;
	/** AlbumJigsaw_restart (408F00) */
	void setup() override;

private:
	/** The test of the album reads the links to put the pieces together */
	friend struct JigsawLinks;

	/** Two pieces that belong together: the place of the second from the place of the first */
	struct Link {
		int _first;
		int _second;
		int _dx;
		int _dy;
	};

	/** AlbumJigsaw_setup (408AB0): the pieces are cut out of the picture and thrown on the table */
	void build(int count);
	/** Every piece is where the links want it */
	bool joined() const;
	/** The piece at the top left and the place where the queue of the result starts */
	AlbumPiece *cornerPiece() const;
	/** The pieces go to the side where the picture of the result is shown, or come back */
	void movePieces(int dx);
	/** The queue of the result starts at the corner of the picture */
	void startResult(MessageQueue *queue);

	/** +68: the movement of the picture */
	Movement *_large;
	/** +72: the links of the pieces */
	Common::Array<Link> _links;
};

/** The pixels of a phase are these (the movement of the phase gets them back by unload) */
void setPhaseDib(Phase *phase, const Dib &dib);
/** Movement_unload (4125E0) and Movement_load_data (412590): the pictures are read again on use */
void reloadMovement(Movement *movement);

/** Movement_ctorFromPhases (411640): the phases in the order of the numbers (-1: first static) */
Movement *makeMovementFromPhases(Movement *source, const int *indices, int count);
/** The phases that Movement_ctorFromPhases takes for the numbers, the first shows first */
void collectPhases(Movement *source, const int *indices, int count, Common::Array<Phase *> &phases);
/** AniObject_addMovement (412DD0) */
void addAniMovement(AniObject *ani, Movement *movement);
/** AniObject_removeMovement (412E90) */
void removeAniMovement(AniObject *ani, Movement *movement);
/** The pictures of a phase in rows */
Dib phaseDib(Phase *phase);
/** The number of the frames of the movement: the loop over Movement_gotoNextFrame */
int countMovementFrames(Movement *movement);

/** AlbumOrderGame_ctor (4050B0) */
AlbumOverlay *createAlbumOrderGame(Dispatcher *dispatcher, int index, int picture);
/** AlbumPuzzle15_ctor (406220) */
AlbumOverlay *createAlbumPuzzle15(Dispatcher *dispatcher, int piece, int size);
/** AlbumPaint_ctor (4074A0) */
AlbumOverlay *createAlbumPaint(Dispatcher *dispatcher, int piece);
/** AlbumJigsaw_ctor (408710) */
AlbumOverlay *createAlbumJigsaw(Dispatcher *dispatcher, int piece);

} // End of namespace Mdream

} // End of namespace NGI

#endif

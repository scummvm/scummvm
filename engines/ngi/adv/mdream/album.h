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
	/** FilmStrip_dropThumb (4033B0) */
	void dropThumb(int x, int y, AlbumPiece *piece);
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
	bool mouseUp(const Common::Point &pos) override;
	bool mouseDown(const Common::Point &pos) override;
	bool mouseMove(const Common::Point &pos) override;
	void autoCheck() override;

	/** Vtable slot 6: AlbumScreen_buttonPressed (404060) */
	virtual bool buttonPressed(int button);
	/** Vtable slot 7 (4044F0): the game is solved */
	virtual bool isSolved();
	/** Vtable slot 8 (404500) */
	virtual bool showResult();
	/** Vtable slot 9 (4044E0) */
	virtual void setup();

	/** The scroll of the strip when the cursor is at the top or the bottom */
	void scrollFilm(const Common::Point &pos);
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
	/** +24 */
	Movement *_extraMovement;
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

} // End of namespace Mdream

} // End of namespace NGI

#endif

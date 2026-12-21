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



#ifndef NGI_ANIGAMES_CLIENT_ANIWIN_H
#define NGI_ANIGAMES_CLIENT_ANIWIN_H

#include "common/rect.h"

namespace NGI {

class PictureObject;

namespace AniGames {

class GameSystem;

/** AniWin ("ANI WIN", 0x44 bytes, ctor 10007EF0): the frame of a window, pictures of scene 77 */
class AniWin {
public:
	explicit AniWin(GameSystem *system);
	virtual ~AniWin();

	/** AniWin_attachObjects (10008090): the corner pictures 378 and 306 and the close button 297 */
	void attachObjects();
	/** AniWin_detachObjects (10008180) */
	void detachObjects();
	/** AniWin_setPicture (100081C0): the picture of the right corner */
	void setPicture(int id);
	/** AniWin_construct (100081F0): the frame at x, y; the extra height is below the text */
	void construct(int x, int y, int width, int height, int extra);
	/** AniWin_hide (10008260) */
	void hide();
	/** AniWin_show (100082A0): the frame is drawn on the screen */
	void show();
	/** The colours of the lines (+24, +28) */
	void setColors(uint32 lines, uint32 other);

	/** +40, +44 */
	bool isConstructed() const { return _constructed; }
	bool isShown() const { return _shown; }
	const Common::Rect &rect() const { return _rect; }

protected:
	GameSystem *_system;
	Common::Rect _rect;
	/** [5]: the height of the text */
	int _textHeight = 0;
	uint32 _lineColor = 0xFFFFFF;
	/** +28: set by the owners of the window, AniWin_show does not read it */
	uint32 _otherColor = 0xFFFFFF;
	uint32 _linePattern = 0xFFFFFFFF;
	PictureObject *_closeButton = nullptr;
	bool _constructed = false;
	bool _shown = false;
	PictureObject *_leftCorner = nullptr;
	PictureObject *_rightCorner = nullptr;
	PictureObject *_extra = nullptr;
	/** [16]: the bottoms of the two corners are level */
	int _cornerShift = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

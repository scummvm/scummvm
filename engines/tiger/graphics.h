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

#ifndef TIGER_GRAPHICS_H
#define TIGER_GRAPHICS_H

#include "common/array.h"
#include "common/rect.h"

#include "graphics/surface.h"

namespace Tiger {

class TigerEngine;
class Cel;
class Clut;

/**
 * Display command ids (TIGER_DISPLAY_CMD), dispatched by cel_transitionDispatch.
 * The "effect" operand of the RTF show opcodes is one of these.
 */
enum Transition {
	kTransitionDraw     = 0,	///< also 2, 3, 10, 11, 12
	kTransitionDissolve = 1,
	kTransitionWipeRight = 4,
	kTransitionWipeLeft = 5,
	kTransitionWipeDown = 6,
	kTransitionWipeUp   = 7,
	kTransitionBoxIn    = 8,
	kTransitionBoxOut   = 9,
	kTransitionBlinds   = 13,
	kTransitionFillRect = 14,
	kTransitionFadeIn   = 15
};

class GfxManager {
public:
	static const int kScreenWidth = 320;
	static const int kScreenHeight = 240;

	explicit GfxManager(TigerEngine *vm);
	~GfxManager();

	void setPalette(const byte *palette, int count = 256);
	void setPalette(const Clut &clut);
	void clearScreen(byte color = 0);
	/** Draws a cel at its own position with one of the transitions above. */
	void drawCel(const Cel &cel, int transition);
	/** Draws a cel and keeps what was under it, so that hideCel() can restore it. */
	void showCel(const Cel &cel, int transition = kTransitionDraw);
	/** Restores what was under a cel shown with showCel() (api_celHide). */
	void hideCel(const Cel &cel);
	/** Whether the screen under this cel is saved, i.e. it is shown and not hidden yet. */
	bool hasSavedArea(const Cel &cel) const;
	/** Drops the screen saved under a cel without restoring it (the cel is being freed). */
	void forgetCel(const Cel &cel);
	/** Forgets every saved background (when a new screen replaces everything). */
	void clearSavedAreas();

private:
	/** Waits for the next vertical retrace (70 Hz). Returns false if the transition should stop. */
	bool waitFrame();
	void reveal(const Common::Rect &r);

	void dissolve(const Common::Rect &r);
	void fadeIn(const Common::Rect &r);

	struct SavedArea {
		const Cel *_cel;
		Common::Rect _rect;
		Graphics::Surface _pixels;
	};

	TigerEngine *_vm;
	Common::Array<SavedArea *> _savedAreas;
	Graphics::Surface _screen;	///< what is currently displayed
	Graphics::Surface _back;	///< mode-X back page: the target of the running transition
	byte _palette[256 * 3];
	uint32 _nextFrame;
};

} // End of namespace Tiger

#endif // TIGER_GRAPHICS_H

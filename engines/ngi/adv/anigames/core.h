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


#ifndef NGI_ANIGAMES_CORE_H
#define NGI_ANIGAMES_CORE_H

#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/adv/barmalei/core.h"
#include "ngi/adv/anigames/palettes.h"

namespace NGI {

namespace AniGames {

/** What off_1009233C points to: the handler of the messages that the animations post */
class MessageHook {
public:
	virtual ~MessageHook() {}

	virtual void post(Message *message, bool owned) = 0;
};

/** The core of the 2002 build: 565 screen, palettes of the animations, scale of the pictures */
class Core : public Barmalei::Core {
public:
	Core();

	void tick() override {}
	void post(Message *message, bool owned = true) override;

	/** dib_put, dib_putShadedOrShadow (1002DE90, 1002E820) on the 565 screen */
	void putBitmap(const Bitmap *bitmap, int x, int y, Barmalei::PutMode mode, bool mirror, bool flip, int angle = 0) override;
	/** Texture_render (10025C60) */
	void drawTexture(Texture *texture, int x, int y, int style, int angle) override;
	/** Movement_draw (10035350) */
	void drawMovement(Movement *movement, bool reflect, int angle) override;

	/** palette_activate (1002DE40): the 565 table and the colours of the palette become current */
	void activatePalette(const Palette *palette);
	/** AniObject_setScale (10037100): the scale of the animation; its pictures become plain ones */
	void setScale(AniObject *ani, float scale);
	/** sub_10025430: a run length picture becomes a plain one, the gaps are white */
	void flatten(Phase *phase);
	/** The picture is put at its place with the scale (dib_put 1002DE90, dib_putScaled 1002DF00) */
	void putScaled(const Bitmap *bitmap, int x, int y, bool mirror, float scale);
	/** dib_put (1002DE90), dib_putScaled (1002DF00): a DIB of the client at x, y of the view */
	void putDib(Dib16 dib, int x, int y);
	void putDibScaled(Dib16 dib, int x, int y, float scale);
	/** The part of the screen that was drawn since the last present goes to the host */
	void presentDrawn();
	/** vrtSetAlphaBlendMode (NGI32_308): the mode and alpha of what is drawn next */
	void setAlphaBlend(int mode, byte alpha);
	/** vrtRectangle (NGI32_18): colour 0x00RRGGBB, inclusive corners on the screen */
	void fillRect(uint32 color, int x1, int y1, int x2, int y2);
	/** vrtLine (NGI32_17): a line on the screen, the pattern -1 is a solid one */
	void drawLine(uint32 color, uint32 pattern, int x1, int y1, int x2, int y2);
	/** vrtPutText (NGI32_316): the text with the font at x, y of the screen */
	void drawText(const FontInfo *font, const char *text, int x, int y);
	/** PictureObject_draw (10027860): the picture at x, y of the view; -1 keeps its place */
	void drawPicture(PictureObject *picture, int x, int y);

	/** off_1009233C: set by the game system of the client; the global handler without it */
	void setMessageHook(MessageHook *hook) { _hook = hook; }

	/** The animation whose pictures are drawn: its palette and scale */
	const AniObject *_owner = nullptr;
	Palettes _palettes;

private:
	void addDrawn(const Common::Rect &area);

	MessageHook *_hook = nullptr;
	Common::Rect _drawn;
	int _blendMode = 0;
	byte _blendAlpha = 0xFF;
};

/** The core of the game that runs */
Core *core();

} // End of namespace AniGames

} // End of namespace NGI

#endif

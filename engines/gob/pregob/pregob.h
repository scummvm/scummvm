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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#ifndef GOB_PREGOB_PREGOB_H
#define GOB_PREGOB_PREGOB_H

#include "common/error.h"
#include "common/str.h"
#include "common/ustr.h"

#include "gob/aniobject.h"
#include "gob/util.h"

#include "gob/pregob/txtfile.h"

namespace Gob {

class GobEngine;
class Surface;

class GCTFile;

class PreGob {
public:
	PreGob(GobEngine *vm);
	virtual ~PreGob();

	virtual void run() = 0;
	/** Retain the original mouse-down coordinates before held state changes. */
	virtual void handleMouseDown(int16, int16, MouseButtons) {}
	virtual void handleFocusLost() {}
	/** Duration is zero on entry and elapsed host milliseconds on resume. */
	virtual void pauseChanged(bool, uint32) {}
	/** Observe both key edges; return true to skip shared key-down buffering. */
	virtual bool handleKeyEvent(const Common::Event &) { return false; }
	// Games define their save format and eligible boundaries. Prepare loads
	// without changing live ownership; commit after the old execution unwinds.
	// Re-anchor transient clocks and discard input consumed by menus.
	virtual bool canSaveGameState(Common::U32String * = nullptr) const { return false; }
	virtual bool canLoadGameState(Common::U32String * = nullptr) const { return false; }
	virtual Common::Error saveGameStream(Common::WriteStream &, bool = false) const { return Common::kWritingFailed; }
	virtual Common::Error loadGameStream(Common::SeekableReadStream &) { return Common::kReadingFailed; }

	struct AnimProperties {
		uint16 animation;
		uint16 frame;

		ANIObject::Mode mode;

		bool visible;
		bool paused;

		bool hasPosition;
		int16 x;
		int16 y;
	};

protected:
	static const char  kLanguageSuffixShort[5];
	static const char *kLanguageSuffixLong [5];


	GobEngine *_vm;


	// -- Graphics --

	/** Initialize the game screen. */
	void initScreen();

	void fadeOut(); ///< Fade to black.
	void fadeIn();  ///< Fade to the current palette.

	void clearScreen();

	/** Change the palette.
	 *
	 *  @param palette The palette to change to.
	 *  @param size Size of the palette in colors.
	 */
	void setPalette(const byte *palette, uint16 size); ///< Change the palette

	/** Add a new cursor that can be manipulated to the stack. */
	void addCursor();
	/** Remove the top-most cursor from the stack. */
	void removeCursor();

	/** Set the current cursor. */
	void setCursor(Surface &sprite, int16 hotspotX, int16 hotspotY);
	/** Set the current cursor. */
	void setCursor(Surface &sprite, int16 left, int16 top, int16 right, int16 bottom,
	               int16 hotspotX, int16 hotspotY);

	/** Show the cursor. */
	void showCursor();
	/** Hide the cursor. */
	void hideCursor();

	/** Is the cursor currently visible? */
	bool isCursorVisible() const;

	/** Remove an animation from the screen. */
	void clearAnim(ANIObject &anim);
	/** Draw an animation to the screen, advancing it. */
	void drawAnim(ANIObject &anim);
	/** Clear and draw an animation to the screen, advancing it. */
	void redrawAnim(ANIObject &anim);

	void setAnim(ANIObject &anim, const AnimProperties &props) const;

	/** Wait for the frame to end, handling screen updates and optionally update input. */
	void endFrame(bool doInput);


	// -- Sound --

	/** Stop all sound playback. */
	void stopSound();

	/** Beep the PC speaker. */
	void beep(int16 frequency, int32 length);


	// -- Input --

	/** Check mouse and keyboard input. */
	int16 checkInput(int16 &mouseX, int16 &mouseY, MouseButtons &mouseButtons);
	/** Did we have mouse or keyboard input? */
	bool  hasInput();


	// -- TXT helpers --

	/** Get the name of a localized file. */
	Common::String getLocFile(const Common::String &file) const;
	/** Open a TXT file. */
	TXTFile *loadTXT(const Common::String &txtFile, TXTFile::Format format) const;

	/** Called by loadTXT() to fix strings within the TXT file. */
	virtual void fixTXTStrings(TXTFile &txt) const;


	// -- GCT helpers --

	GCTFile *loadGCT(const Common::String &gctFile) const;


private:
	/** Did we fade out? */
	bool _fadedOut;
};

} // End of namespace Gob

#endif // GOB_PREGOB_PREGOB_H

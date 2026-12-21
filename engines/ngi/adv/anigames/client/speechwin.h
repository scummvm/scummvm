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



#ifndef NGI_ANIGAMES_CLIENT_SPEECHWIN_H
#define NGI_ANIGAMES_CLIENT_SPEECHWIN_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/adv/anigames/client/aniwin.h"

namespace NGI {

namespace AniGames {

struct TextFont;

/** SpeechWin (0x244 bytes, ctor 10014250): a window with a text and up to five answers */
class SpeechWin : public AniWin {
public:
	enum {
		kMaxVariants = 5
	};

	explicit SpeechWin(GameSystem *system);
	~SpeechWin() override;

	/** SpeechWin_setMaxBox (10014D50): the box the window has to fit in */
	void setMaxBox(int left, int top, int right, int bottom);
	/** SpeechWin_setPicture (10014E20): the picture of the corner and the name in the head */
	void setPicture(int id, const char *title);
	/** SpeechWin_loadText (10014680): the text is wrapped, the answers are dropped */
	void loadText(const char *text);
	/** SpeechWin_clearVariants (100147C0) */
	void clearVariants();
	/** SpeechWin_addVariant (100148A0) */
	void addVariant(const char *text);
	/** SpeechWin_layout (100149C0): the frame, the text, the answers and the close button */
	void layout();
	/** SpeechWin_pulse (10014B50) */
	void pulse();
	/** SpeechWin_processCursor (10014D90): the answer under the point */
	void processCursor(const Common::Point &point);
	/** SpeechWin_processPress (10014E60), SpeechWin_processRelease (10014EF0): true on the button */
	void processPress(const Common::Point &point);
	bool processRelease(const Common::Point &point);
	/** SpeechWin_shuffleVariants (10014F90) */
	void shuffleVariants(uint count);

	/** +348: the answer under the cursor, 1 based, 0 for none */
	uint hovered() const { return _hovered; }
	/** +356 */
	uint variantCount() const { return _variantCount; }
	/** +548: the answer that is shown at the place */
	uint order(uint place) const { return _order[place]; }
	uint lineCount() const { return _lineCount; }
	int textHeight() const { return _textHeight; }
	const Common::Rect &textRect() const { return _textRect; }
	const Common::Rect &closeRect() const { return _closeRect; }
	const Common::Rect &variantRect(uint index) const { return _variantRects[index]; }
	const Common::Array<Common::String> &lines() const { return _lines; }
	const Common::Array<Common::String> &variantLines(uint index) const { return _variants[index]; }

private:
	void resetVariants();

	Common::Array<Common::String> _lines;
	bool _maxBoxSet = false;
	uint _lineCount = 0;
	int _textHeight = 0;
	uint _hovered = 0;
	/** +352: where the next answer starts */
	int _y = 0;
	uint _variantCount = 0;
	Common::Rect _maxBox;
	Common::Rect _textRect;
	Common::Rect _closeRect;
	Common::Rect _variantRects[kMaxVariants];
	Common::Array<Common::String> _variants[kMaxVariants];
	uint _order[kMaxVariants];
	Common::String _title;
	TextFont *_comic;
	TextFont *_thin;
	TextFont *_compact;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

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

#ifndef ULTIMA5_VIEWS_INTERACTIONS_ENDGAME_H
#define ULTIMA5_VIEWS_INTERACTIONS_ENDGAME_H

#include "common/array.h"
#include "ultima/ultima5/gfx/image_file.h"
#include "ultima/ultima5/gfx/story_text.h"
#include "ultima/ultima5/logic/endgame_logic.h"
#include "ultima/ultima5/views/interactions/interaction.h"

namespace Ultima {
namespace Ultima5 {
namespace Views {
namespace Interactions {

/**
 * The end of the game: the party stands before Lord British, who asks for the box, and if it
 * is given he takes them home. Then the certificate of the quest is shown
 */
class Endgame : public Interaction {
private:
	enum State {
		STATE_GREETED,
		STATE_BOX,
		STATE_BOX_AGAIN,
		STATE_STORY,
		STATE_GATE,
		STATE_FADE,
		STATE_REFUSED,
		STATE_SLIDES,
		STATE_CERTIFICATE
	};

	// Something drawn on the map of the room
	struct Sprite {
		byte _tile = 0;
		byte _x = 0;
		byte _y = 0;
		byte _frame = 0;
		byte _animation = 0;
	};

	State _state = STATE_GREETED;
	byte _map[11 * 16] = {};
	Sprite _sprites[32];
	int _step = 0;

	// The moongate that they go through: how high it is, and what is happening at it
	enum GatePhase {
		GATE_GROW,
		GATE_HOLD,
		GATE_KING,
		GATE_MEMBERS,
		GATE_SHRINK
	};

	// The room fades away to black, a scatter of pixels at a time, before the slides
	Common::Array<uint32> _fadeOrder;
	Common::Array<byte> _blackout;
	uint _faded = 0;

	void startFade();
	void fadeFrame();

	GatePhase _gatePhase = GATE_GROW;
	int _gateHeight = 0;
	int _gateWait = 0;
	int _gateMember = 0;
	Common::Array<EndgameLogic::Line> _certificate;
	int _slide = 0;
	Gfx::ImageFile _slideImages[2];
	Gfx::ImageFile _banners;
	Gfx::ImageFile _scroll;
	Gfx::StoryText _font;
	Common::Array<byte> _slideText;
	bool _slidesLoaded = false;

	void print(int offset);
	void askBox(int offset, State next);
	void answered(bool yes);
	void ending();
	void gateFrame();
	bool walkTo(int sprite, int x, int y);
	void certificate();
	bool loadSlides();
	void cue();
	void drawSlide(View &view);
	void drawCertificate(View &view);
	Common::String slideText(int slide) const;

public:
	Endgame(MessageLog &log);
	~Endgame() override;

	bool takesTime() const override {
		return false;
	}

	// The tunes of the ending are asked for as it goes
	int musicTrack() const override {
		return MUSIC_KEEP;
	}

	bool keypress(const KeypressMessage &msg) override;
	bool animate() override;

	bool hidesLog() const override {
		return _state == STATE_SLIDES || _state == STATE_CERTIFICATE;
	}

	const byte *blackout() const override {
		return _state == STATE_FADE ? &_blackout[0] : nullptr;
	}
	void draw(View &view) override;
};

} // namespace Interactions
} // namespace Views
} // namespace Ultima5
} // namespace Ultima

#endif

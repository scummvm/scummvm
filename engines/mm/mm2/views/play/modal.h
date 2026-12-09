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


#ifndef MM_MM2_VIEWS_PLAY_MODAL_H
#define MM_MM2_VIEWS_PLAY_MODAL_H

#include "graphics/views/events.h"

namespace MM {
namespace MM2 {
class ScriptServices;

namespace Views {

class PlayInput : public Graphics::Views::UIElement {
protected:
	explicit PlayInput(const char *name) : UIElement(name) {}
	void queueInput(const Common::Event &event);
	virtual void inputReady() {}

	// A DOS dialog may open another one before its original call returns.
	class Focus {
		PlayInput &_view;
	public:
		explicit Focus(PlayInput &view);
		~Focus();
		Focus(const Focus &) = delete;
		Focus &operator=(const Focus &) = delete;
	};

public:
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;
	bool msgMouseDown(const Graphics::Views::MouseDownMessage &msg) override;
};

class CommandDialog : public PlayInput {
protected:
	explicit CommandDialog(const char *name) : PlayInput(name) {}
	void inputReady() override { tick(); }
	uint16 pollKey() const;
	bool pollCursorKey(uint32 &nextPoll, uint16 &key) const;
	ScriptServices &scripts() const;
	void returnToPlay();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

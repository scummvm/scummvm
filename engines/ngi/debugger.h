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

#ifndef NGI_DEBUGGER_H
#define NGI_DEBUGGER_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/render.h"

namespace NGI {

class BitmapFont;

/** CDebugger (0x148 bytes, CSingleton): cheat words, pause and faster modes, the debug font */
class Debugger : public RenderableObject {
public:
	Debugger();

	/** CDebugger::Init (F63EC): the font of the project (dbg_font) and the list of colours */
	void init(const Common::String &fontName);
	/** CDebugger::OnKeyDown (F6150), OnKeyUp (F6164), OnChar (F61C8): the Android key codes */
	void onKeyDown(uint32 key);
	void onKeyUp(uint32 key);
	void onChar(char ch);
	/** CDebugger::SwitchCheater (B39E8, 202104): the cheater mode toggles, the scene is told */
	void switchCheater();
	/** CDebugger::Update (F655C): the frame rate list, the key of the wait mode */
	void update(uint32 elapsed);
	/** CDebugger::Render (F6024) is a return, the graph is not drawn */
	void renderObject() override {}

	/** CDebugger::IsFaster (F61AC), IsPaused (F61B0), IsCheater (F61C2) */
	bool isFaster() const { return _faster; }
	bool isPaused() const;
	bool isCheater() const { return _cheater; }

	/** +20: the font of CDebugger::Init, used by the texts that have no font of their own */
	const BitmapFont *getFont() const { return _font; }

private:
	struct Color {
		float r;
		float g;
		float b;
		float a;
	};

	const BitmapFont *_font = nullptr; // +20
	Color _color; // +24
	Common::Array<Color> _colors; // +40
	uint _colorIndex = 0; // +52
	Common::Array<float> _frameRates; // +56
	Common::String _typed; // +324
	bool _showGraph = false; // +13
	bool _cheater = false; // +12
	bool _faster = false; // +14
	bool _wait = false; // +15
	bool _resume = false; // +16
	bool _resumeKey = false; // +17
};

} // End of namespace NGI

#endif

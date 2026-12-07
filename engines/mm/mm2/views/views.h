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

#ifndef MM_MM2_VIEWS_VIEWS_H
#define MM_MM2_VIEWS_VIEWS_H

#include "graphics/views/view.h"
#include "mm/mm2/views/intro.h"
#include "mm/mm2/views/main_menu.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/menu/character_creation.h"
#include "mm/mm2/views/menu/character_menu.h"
#include "mm/mm2/views/menu/inn.h"
#include "mm/mm2/views/menu/transfer.h"
#include "mm/mm2/views/menu/view_characters.h"

namespace MM {
namespace MM2 {
namespace Views {

class ScreenView : public Graphics::Views::UIElement {
private:
	bool _pending = false;
	bool _running = false;

protected:
	virtual void runScreen() = 0;

public:
	ScreenView(const Common::String &name) : Graphics::Views::UIElement(name) {}
	~ScreenView() override {}

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override;
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;
	bool msgMouseDown(const Graphics::Views::MouseDownMessage &msg) override;
	bool tick() override;
	void draw() override {}
};

class Play : public ScreenView {
protected:
	void runScreen() override;
public:
	MapView _mapView;
	PlayPanels _panels;

	Play() : ScreenView("Play"), _mapView(this), _panels(this) {}
};

struct ScreenViews {
	Intro _intro;
	MainMenu _mainMenu;
	AboutBookTwo _aboutBookTwo;
	CopyDisk _copyDisk;
	CharacterMenu _characterMenu;
	CharacterCreation _characterCreation;
	ViewCharacters _viewCharacters;
	Transfer _transfer;
	Inn _inn;
	Play _play;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

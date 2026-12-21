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


#include "ngi/adv/anigames/ui/saveload.h"
#include "ngi/adv/anigames/ui/tooltip.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

Ui *g_ui = nullptr;

}

Ui *ui() {
	return g_ui;
}

void setUi(Ui *instance) {
	g_ui = instance;
}

Ui::Ui(App *app, Resources *resources, Screen *screen) : _app(app), _resources(resources), _screen(screen) {
}

Ui::~Ui() {
}

// SaveArchive_get (429C30)
SaveArchive &Ui::saves() {
	if (!_saves)
		_saves.reset(new SaveArchive());

	return *_saves;
}

// Tooltip_create (40DED0)
Tooltip *Ui::tooltip() {
	if (!_tooltip) {
		_tooltip.reset(new Tooltip());
		dispatcher().setTooltip(_tooltip.get());
	}

	return _tooltip.get();
}

} // End of namespace AniGames

} // End of namespace NGI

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

#ifndef MAGICTURN_OVERLAY_H
#define MAGICTURN_OVERLAY_H

#include "common/ptr.h"
#include "common/random.h"

#include "magicturn/materialmanager.h"
#include "magicturn/textmanager.h"

namespace MagicTurn {

class Game;

/** Draws the 2D elements: the texts, the logo and the screen effects */
class Overlay {
public:
	Overlay(Renderer &gfx, MaterialManager &materialManager, const Font &font);

	void draw(const Game &game);

private:
	void drawTextLine(const TextManager::Label::Line &line, uint32 color, int effect);
	void drawImage(const Common::String &texture, const Common::Rect &destRect, const Common::Rect &srcRect, byte brightness);
	void drawNoise();

	Renderer &_gfx;
	MaterialManager &_materialManager;
	const Font &_font;
	Common::RandomSource _rnd;
	Common::ScopedPtr<Texture> _fontTexture;
	Common::ScopedPtr<Texture> _filteredFontTexture; // For the animated texts
};

} // End of namespace MagicTurn

#endif // MAGICTURN_OVERLAY_H

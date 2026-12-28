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

#include "common/scummsys.h"

#include "magicturn/game.h"
#include "magicturn/overlay.h"

namespace MagicTurn {

static const int kTextureSize = 256;
static const int kWaveEffectEnd = 220;

Overlay::Overlay(Renderer &gfx, MaterialManager &materialManager, const Font &font) :
		_gfx(gfx), _materialManager(materialManager), _font(font), _rnd("magicturn_overlay"),
		_fontTexture(gfx.createTexture(&font.getSurface(), 1, false)),
		_filteredFontTexture(gfx.createTexture(&font.getSurface(), 1, true)) {
}

void Overlay::draw(const Game &game) {
	_gfx.setupCameraOrtho();

	// The titles include the mouse cursor, so they have to be drawn after the other texts
	const Common::Array<TextManager::Label> &labels = game._textManager.getLabels();
	for (const TextManager::Label &label : labels) {
		if (label.isTitle)
			continue;
		for (const TextManager::Label::Line &line : label.lines)
			drawTextLine(line, label.color, game._textEffect);
	}
	for (const TextManager::Label &label : labels) {
		if (label.isTitle && !label.lines.empty())
			drawTextLine(label.lines[0], label.color, game._textEffect);
	}

	if (game._logoLevel > 0)
		drawImage("LOGO.0", Common::Rect(160, 210, 480, 270), Common::Rect(1, 1, 255, 255), game._logoLevel);
	if (game._fadeLevel > 0) {
		const Color color = {0, 0, 0, (byte)game._fadeLevel};
		const Math::Rect2d screen(Math::Vector2d(0, 0), Math::Vector2d(Renderer::kOriginalWidth, Renderer::kOriginalHeight));
		_gfx.drawRect2D(RenderState(nullptr, kBlendAlpha), screen, screen, color);
	}
	if (game._noiseEffect)
		drawNoise();
}

// The titles fade in while they wave, flash, then fade out while they grow
static void applyTextEffect(int effect, Math::Vector3d &position, Color &color, Color &specularColor) {
	const float x = position.x();
	const float y = position.y();
	if (effect >= TextManager::kEffectShown) {
		const float scale = 1.0f + 0.3f * (1.0f - sinf((effect - 192) * 0.0246f));
		const float centerX = Renderer::kOriginalWidth / 2;
		const float centerY = Renderer::kOriginalHeight / 2;
		position.set(centerX + (x - centerX) * scale, centerY + (y - centerY) * scale, 0.0f);
		color.a = 255 - 255 * sinf((effect - TextManager::kEffectShown) * 0.0249f);
		return;
	}

	float offset = 0.0f;
	if (effect < kWaveEffectEnd) {
		const float amplitude = 30.0f * (1.0f - sinf(effect * 0.00615f));
		offset = amplitude * sinf(effect * 0.04f + sqrtf(x * x + y * y) * 0.02f);
		position.set(x + offset, y + offset / 2.0f, 0.0f);
		color.a = 255 - 4.25f * amplitude;
	}
	const float brightness = 360.0f * (1.0f - sinf(effect * (float)M_PI / 512.0f)) - 60.0f - MAX(0.0f, 6.0f * ABS(offset) - 24.0f);
	specularColor = Color::fromBrightness(MIN(brightness, 200.0f));
}

void Overlay::drawTextLine(const TextManager::Label::Line &line, uint32 color, int effect) {
	Common::Array<Math::Vector3d> positions;
	Common::Array<Math::Vector2d> texCoords;
	Common::Array<Color> colors;
	Common::Array<Color> specularColors;
	Common::Array<uint16> indices;
	const Math::Vector2d textureSize(_font.getSurface().w, _font.getSurface().h);
	float left = line.x + 0.5f;
	for (uint i = 0; i < line.text.size(); i++) {
		const Common::Rect charRect = Font::getCharRect(line.text[i]);
		for (int corner : {0, 1, 2, 0, 2, 3})
			indices.push_back(positions.size() + corner);
		for (int corner = 0; corner < 4; corner++) {
			const int x = corner == 1 || corner == 2 ? charRect.width() : 0;
			const int y = corner >= 2 ? charRect.height() : 0;
			Math::Vector3d position(left + x, line.y + y, 0.0f);
			Color charColor = Color::fromRGB(color);
			Color specularColor = Color::fromBrightness(0.0f);
			if (effect > 0)
				applyTextEffect(effect, position, charColor, specularColor);
			specularColor.a = charColor.a;
			positions.push_back(position);
			texCoords.push_back(Math::Vector2d(charRect.left + x, charRect.top + y) / textureSize);
			colors.push_back(charColor);
			specularColors.push_back(specularColor);
		}
		left += _font.getCharWidth(line.text[i]);
	}

	RenderState state(_fontTexture.get(), kBlendNone, true);
	if (effect > 0 && (effect < kWaveEffectEnd || effect >= TextManager::kEffectShown))
		state = RenderState(_filteredFontTexture.get(), kBlendAlpha, true);
	const VertexArrays vertices = {positions.data(), texCoords.data(), colors.data(), effect > 0 ? specularColors.data() : nullptr};
	_gfx.drawTriangles(state, vertices, indices.data(), indices.size());
}

void Overlay::drawImage(const Common::String &texture, const Common::Rect &destRect, const Common::Rect &srcRect, byte brightness) {
	const RenderState state(_materialManager.getTexture(texture), kBlendAlpha);
	const Math::Rect2d rect(Math::Vector2d(destRect.left, destRect.top), Math::Vector2d(destRect.right, destRect.bottom));
	const Math::Vector2d topLeft(srcRect.left, srcRect.top);
	const Math::Vector2d bottomRight(srcRect.right, srcRect.bottom);
	const Math::Rect2d texRect(topLeft / kTextureSize, bottomRight / kTextureSize);
	_gfx.drawRect2D(state, rect, texRect, Color::fromBrightness(brightness));
}

// Three stripes, like the ones of a video tape in fast forward
void Overlay::drawNoise() {
	const int kStripeHeight = 20;
	const int kSourceHeight = 30;
	for (int y : {60, 230, 390}) {
		const int sourceY = _rnd.getRandomNumber(kTextureSize - kSourceHeight);
		const Common::Rect srcRect(0, sourceY, kTextureSize / 2, sourceY + kSourceHeight);
		drawImage("NOICE.0", Common::Rect(0, y, Renderer::kOriginalWidth, y + kStripeHeight), srcRect, 255);
	}
}

} // End of namespace MagicTurn

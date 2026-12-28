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

#include "common/config-manager.h"
#include "common/system.h"

#include "engines/util.h"

#include "magicturn/gfx.h"

namespace MagicTurn {

Renderer::Renderer(OSystem *system) : _system(system) {
}

void Renderer::computeScreenViewport() {
	const int32 screenWidth = _system->getWidth();
	const int32 screenHeight = _system->getHeight();

	// Aspect ratio correction
	const int32 viewportWidth = MIN<int32>(screenWidth, screenHeight * kOriginalWidth / kOriginalHeight);
	const int32 viewportHeight = MIN<int32>(screenHeight, screenWidth * kOriginalHeight / kOriginalWidth);
	_screenViewport = Common::Rect(viewportWidth, viewportHeight);

	// Pillarboxing
	_screenViewport.translate((screenWidth - viewportWidth) / 2, (screenHeight - viewportHeight) / 2);
}

void Renderer::drawRect2D(const RenderState &state, const Math::Rect2d &rect, const Math::Rect2d &texRect, const Color &color) {
	const Math::Vector2d corners[] = {rect.getTopLeft(), rect.getTopRight(), rect.getBottomRight(), rect.getBottomLeft()};
	const Math::Vector2d texCoords[] = {texRect.getTopLeft(), texRect.getTopRight(), texRect.getBottomRight(), texRect.getBottomLeft()};
	const Color colors[] = {color, color, color, color};
	const uint16 indices[] = {0, 1, 2, 0, 2, 3};
	Math::Vector3d positions[4];
	for (int i = 0; i < 4; i++)
		positions[i].set(corners[i].getX(), corners[i].getY(), 0.0f);
	const VertexArrays vertices = {positions, texCoords, colors, nullptr};
	drawTriangles(RenderState(state.texture, state.blendMode, true), vertices, indices, ARRAYSIZE(indices));
}

Graphics::RendererType determineRendererType() {
	const Graphics::RendererType desiredRendererType = Graphics::Renderer::parseTypeCode(ConfMan.get("renderer"));
	return Graphics::Renderer::getBestMatchingAvailableType(desiredRendererType,
#if defined(USE_OPENGL_SHADERS)
			Graphics::kRendererTypeOpenGLShaders |
#endif
#if defined(USE_TINYGL)
			Graphics::kRendererTypeTinyGL |
#endif
			0);
}

Renderer *createRenderer(OSystem *system) {
	const Graphics::RendererType rendererType = determineRendererType();
	const bool isAccelerated = rendererType != Graphics::kRendererTypeTinyGL;
	if (isAccelerated)
		initGraphics3d(Renderer::kOriginalWidth, Renderer::kOriginalHeight);
	else
		initGraphics(Renderer::kOriginalWidth, Renderer::kOriginalHeight, nullptr);

#if defined(USE_OPENGL_SHADERS)
	if (rendererType == Graphics::kRendererTypeOpenGLShaders)
		return CreateGfxOpenGLShader(system);
#endif
#if defined(USE_TINYGL)
	if (rendererType == Graphics::kRendererTypeTinyGL)
		return CreateGfxTinyGL(system);
#endif
	error("Unable to create a renderer");
}

} // End of namespace MagicTurn

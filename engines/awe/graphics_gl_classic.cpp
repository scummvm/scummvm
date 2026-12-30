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

#include "awe/graphics_gl.h"

#ifdef USE_OPENGL_GAME

namespace Awe {

/**
 * Fixed function pipeline, for systems without shaders
 */
class GraphicsGLClassic : public GraphicsGL {
protected:
	void initRenderer() override {}
	void finiRenderer() override {}
	void drawStrip(const GLVertex *vertices, int count, const float rgba[4], GLuint texture) override;
};

void GraphicsGLClassic::drawStrip(const GLVertex *vertices, int count, const float rgba[4], GLuint texture) {
	// The vertices are already in normalized device coordinates
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	glDisable(GL_LIGHTING);
	glColor4f(rgba[0], rgba[1], rgba[2], rgba[3]);

	glEnableClientState(GL_VERTEX_ARRAY);
	glVertexPointer(2, GL_FLOAT, sizeof(GLVertex), &vertices[0].x);
	if (texture) {
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, texture);
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		glTexCoordPointer(2, GL_FLOAT, sizeof(GLVertex), &vertices[0].u);
	} else {
		glDisable(GL_TEXTURE_2D);
	}

	glDrawArrays(GL_TRIANGLE_STRIP, 0, count);

	if (texture) {
		glDisableClientState(GL_TEXTURE_COORD_ARRAY);
		glBindTexture(GL_TEXTURE_2D, 0);
		glDisable(GL_TEXTURE_2D);
	}
	glDisableClientState(GL_VERTEX_ARRAY);
}

GraphicsGL *GraphicsGLClassic_create() {
	return new GraphicsGLClassic();
}

} // namespace Awe

#endif

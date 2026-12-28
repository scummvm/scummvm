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

#ifndef MAGICTURN_LIGHTMAPS_H
#define MAGICTURN_LIGHTMAPS_H

#include "common/array.h"
#include "common/file.h"
#include "common/ptr.h"

#include "magicturn/gfx.h"
#include "magicturn/model.h"

namespace MagicTurn {

/**
 * The precomputed lighting of the house
 *
 * There is a color for each vertex (lightmps.inf). The walls and the largest pieces of furniture also have
 * light map textures (lightmps.tex), to be drawn over their nearest level of detail.
 */
class LightMaps {
public:
	/** Some consecutive triangles with the same texture */
	struct Patch {
		int texture;
		const Model::Batch *batch;
		uint32 firstIndex;
		uint indexCount;
	};

	LightMaps(const Model &house, Renderer &gfx);

	// Both have an element for each vertex of the house
	const Common::Array<Color> &getColors() const { return _colors; }
	const Common::Array<Math::Vector2d> &getTexCoords() const { return _texCoords; }

	const Common::Array<Patch> &getPatches(int node) const { return _patches[node]; }

	/** The textures are loaded on demand */
	const Texture *getTexture(int number);

private:
	void loadNode(const Model &house, int node, Common::SeekableReadStream &stream);
	void addPatches(const Model &house, int node, const Common::Array<int32> &triangleTextures);

	Renderer &_gfx;
	Common::Array<Color> _colors;
	Common::Array<Math::Vector2d> _texCoords;
	Common::Array<Common::Array<Patch> > _patches;
	Common::File _textureFile;
	Common::Array<Common::SharedPtr<Texture> > _textures;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_LIGHTMAPS_H

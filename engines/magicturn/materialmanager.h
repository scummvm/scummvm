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

#ifndef MAGICTURN_MATERIALMANAGER_H
#define MAGICTURN_MATERIALMANAGER_H

#include "common/array.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/ptr.h"

#include "magicturn/gfx.h"
#include "magicturn/nresarchive.h"

namespace MagicTurn {

struct Material {
	/** Most materials with many textures use the one chosen by the state of the object */
	enum Kind {
		kKindPlain,
		kKindMouth,
		kKindEyes,
		kKindShadow,
		kKindAnimated
	};

	Common::Array<Common::String> textures;
	Kind kind;
	BlendMode blendMode;
	byte opacity;
	float diffuse;
	float specular;
	float shininess;
	int sparkleInterval; // 0 if there are no sparkles
	bool isBackground;   // Drawn before all the other transparent materials

	bool isTransparent() const { return blendMode != kBlendNone; }
};

/** Loads the materials (materls.lib) and their textures (textures.lib) */
class MaterialManager {
public:
	explicit MaterialManager(Renderer &gfx);

	const Material &getMaterial(const Common::String &name) const;

	/** The textures are loaded on demand */
	const Texture *getTexture(const Common::String &name);

	/** Load a texture in the Texm format of the Nikita 3D engine */
	static Texture *loadTexture(Common::SeekableReadStream &stream, Renderer &gfx);

private:
	typedef Common::HashMap<Common::String, Material, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> MaterialMap;
	typedef Common::HashMap<Common::String, Common::SharedPtr<Texture>, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> TextureMap;

	static Material loadMaterial(Common::SeekableReadStream &stream, const NResArchive::Entry &entry);

	Renderer &_gfx;
	MaterialMap _materials;
	NResArchive _textureArchive;
	TextureMap _textures;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_MATERIALMANAGER_H

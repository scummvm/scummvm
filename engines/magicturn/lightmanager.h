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

#ifndef MAGICTURN_LIGHTMANAGER_H
#define MAGICTURN_LIGHTMANAGER_H

#include "common/array.h"
#include "common/hash-str.h"
#include "common/hashmap.h"

#include "math/matrix4.h"
#include "math/vector3d.h"

namespace MagicTurn {

struct Material;

/** The lights of a room, or of a zone of a room. The brightnesses are between 0 and 255. */
struct LightGroup {
	struct Light {
		Math::Vector3d position;
		Math::Vector3d direction; // Towards the light. It is null for the omnidirectional lights.
		float brightness;

		/** Get the brightness at a point, and the direction from the point to the light */
		float computeBrightness(const Math::Vector3d &point, Math::Vector3d &toLight) const;
	};

	float ambient;
	float transitionDistance; // How far inside a zone the lights of its room still have an effect
	Common::Array<Light> lights;

	/** Compute the specular light on a vertex of the house */
	float computeSpecular(const Math::Vector3d &position, const Math::Vector3d &normal, const Math::Vector3d &cameraPosition,
			const Material &material) const;
};

/** Holds the lights of the house (lights.txt) */
class LightManager {
public:
	LightManager();

	/** Get the lights of a room or of a zone. Returns nullptr if it has no lights. */
	const LightGroup *getLightGroup(const Common::String &name) const;

private:
	typedef Common::HashMap<Common::String, LightGroup, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> LightGroupMap;

	LightGroupMap _groups;
};

/** The lighting of an object. The brightness of the lights is only computed at its center. */
class ObjectLight {
public:
	ObjectLight(const Math::Vector3d &center, const Math::Vector3d &cameraPosition);

	void addGroup(const LightGroup &group, float amount);

	/** Convert the directions to the space of a node of the object */
	ObjectLight toNodeSpace(const Math::Matrix4 &nodeMatrix) const;

	float computeDiffuse(const Math::Vector3d &normal, const Material &material) const;
	float computeSpecular(const Math::Vector3d &normal, const Material &material) const;

private:
	struct Light {
		Math::Vector3d direction; // Towards the light
		float brightness;
	};

	Math::Vector3d _center;
	Math::Vector3d _toCamera;
	float _ambient;
	Common::Array<Light> _lights;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_LIGHTMANAGER_H

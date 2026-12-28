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

#include "common/file.h"
#include "common/textconsole.h"

#include "magicturn/lightmanager.h"
#include "magicturn/materialmanager.h"

namespace MagicTurn {

/** Get the cosine of the angle between the reflected light and the camera */
static float computeReflection(const Math::Vector3d &normal, const Math::Vector3d &toLight, const Math::Vector3d &toCamera) {
	const Math::Vector3d reflected = normal * (2.0f * normal.dotProduct(toLight)) - toLight;
	return reflected.dotProduct(toCamera);
}

float LightGroup::Light::computeBrightness(const Math::Vector3d &point, Math::Vector3d &toLight) const {
	const float kHalfBrightnessDistance = 3000.0f;
	toLight = position - point;
	const float squareDistance = toLight.getSquareMagnitude();
	toLight.normalize();
	const float attenuation = kHalfBrightnessDistance * kHalfBrightnessDistance / (squareDistance + kHalfBrightnessDistance * kHalfBrightnessDistance);
	const float cosine = direction == Math::Vector3d() ? 1.0f : MAX(0.0f, direction.dotProduct(toLight));
	return brightness * attenuation * cosine;
}

float LightGroup::computeSpecular(const Math::Vector3d &position, const Math::Vector3d &normal, const Math::Vector3d &cameraPosition,
		const Material &material) const {
	Math::Vector3d toCamera = cameraPosition - position;
	toCamera.normalize();
	float specular = 0.0f;
	for (const Light &light : lights) {
		if (light.direction == Math::Vector3d())
			continue;
		Math::Vector3d toLight;
		const float brightness = light.computeBrightness(position, toLight);
		const float reflection = computeReflection(normal, toLight, toCamera);
		if (normal.dotProduct(toLight) > 0.0f && reflection > 0.0f)
			specular += powf(reflection, material.shininess) * brightness;
	}
	return specular * material.specular;
}

// The numbers are on separate lines, after a character
static float readNumber(Common::SeekableReadStream &stream) {
	Common::String line;
	while (line.empty() && !stream.eos()) {
		line = stream.readLine();
		line.trim();
	}
	return line.empty() ? 0.0f : atof(line.c_str() + 1);
}

static Math::Vector3d readVector(Common::SeekableReadStream &stream) {
	Math::Vector3d vector;
	for (int i = 0; i < 3; i++)
		vector.setValue(i, readNumber(stream));
	return vector;
}

LightManager::LightManager() {
	const float kMaxLightCount = 100;
	Common::File file;
	if (!file.open("lights.txt"))
		error("Could not open lights.txt");

	while (!file.eos()) {
		Common::String name = file.readLine();
		name.trim();
		if (!name.hasPrefix("\"") || !name.hasSuffix("\""))
			continue;
		LightGroup &group = _groups[name.substr(1, name.size() - 2)];
		group.ambient = readNumber(file);
		group.transitionDistance = readNumber(file);
		const float count = readNumber(file);
		if (count < 0.0f || count > kMaxLightCount)
			error("Invalid light count for %s in lights.txt", name.c_str());
		group.lights.resize((uint)count);
		for (LightGroup::Light &light : group.lights) {
			light.position = readVector(file);
			light.direction = readVector(file);
			light.brightness = readNumber(file);
			readNumber(file); // Always -1
		}
	}
}

const LightGroup *LightManager::getLightGroup(const Common::String &name) const {
	const LightGroupMap::const_iterator group = _groups.find(name);
	return group == _groups.end() ? nullptr : &group->_value;
}

ObjectLight::ObjectLight(const Math::Vector3d &center, const Math::Vector3d &cameraPosition) : _center(center),
		_toCamera(cameraPosition - center), _ambient(0.0f) {
	_toCamera.normalize();
}

void ObjectLight::addGroup(const LightGroup &group, float amount) {
	_ambient += group.ambient * amount;
	for (const LightGroup::Light &groupLight : group.lights) {
		Light light;
		light.brightness = groupLight.computeBrightness(_center, light.direction) * amount;
		_lights.push_back(light);
	}
}

ObjectLight ObjectLight::toNodeSpace(const Math::Matrix4 &nodeMatrix) const {
	// Multiplying on this side applies the inverse rotation
	const Math::Matrix3 rotation = nodeMatrix.getRotation();
	ObjectLight result = *this;
	result._toCamera = _toCamera * rotation;
	for (Light &light : result._lights)
		light.direction = light.direction * rotation;
	return result;
}

float ObjectLight::computeDiffuse(const Math::Vector3d &normal, const Material &material) const {
	const float kWrap = 0.72f; // The light also reaches normals that point slightly away from it
	float diffuse = 0.0f;
	for (const Light &light : _lights) {
		float cosine = CLIP(normal.dotProduct(light.direction), -1.0f, 1.0f);
		if (material.isTransparent())
			cosine = ABS(cosine);
		diffuse += MAX(0.0f, cosf(kWrap * acosf(cosine))) * light.brightness;
	}
	return _ambient + diffuse * material.diffuse;
}

float ObjectLight::computeSpecular(const Math::Vector3d &normal, const Material &material) const {
	const float kShininess = 2.25f;
	float specular = 0.0f;
	for (const Light &light : _lights) {
		const float reflection = computeReflection(normal, light.direction, _toCamera);
		if (normal.dotProduct(light.direction) >= 0.0f && reflection > 0.0f)
			specular += powf(reflection, kShininess) * light.brightness;
	}
	return specular * material.specular;
}

} // End of namespace MagicTurn

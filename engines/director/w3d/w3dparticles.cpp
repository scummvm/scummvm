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

#include "common/util.h"
#include "math/utils.h"

#include "director/w3d/w3d.h"

namespace Director {

// Its own generator, so that the random numbers of Lingo do not depend on what is drawn
float W3DParticles::getRandom(float low, float high) {
	_seed = _seed * 214013 + 2531011;
	return low + ((_seed >> 16) & 0x7fff) / 32767.0f * (high - low);
}

void W3DParticles::setDirection(const Math::Vector3d &newDirection) {
	direction = newDirection;
	if (direction.getSquareMagnitude() > 1e-7f) {
		_axis = direction;
		_axis.normalize();
	}
}

void W3DParticles::setRegion(const Common::Array<Math::Vector3d> &points) {
	region = points;
	// The ones which did not move yet start again
	for (auto &particle : particles)
		if (isBurst && particle.age == 0)
			emit(particle);
}

void W3DParticles::restart(uint count) {
	particles.clear();
	particles.resize(count);

	for (auto &particle : particles) {
		if (isBurst) {
			emit(particle);
		} else {
			particle.age = getRandom(0, lifetime);
			particle.state = particle.age == 0 ? W3DParticle::kAlive : W3DParticle::kWaiting;
		}
	}
}

void W3DParticles::emit(W3DParticle &particle) {
	particle.age = fmodf(particle.age, lifetime);
	particle.state = W3DParticle::kAlive;

	// Within a cone around the direction
	const float angleToAxis = getRandom(0, Math::deg2rad(angle)), angleAround = getRandom(0, 2 * (float)M_PI);
	const float speed = getRandom(minSpeed, maxSpeed);
	Math::Vector3d side = Math::Vector3d::crossProduct(_axis, ABS(_axis.x()) < 0.9f ? Math::Vector3d(1, 0, 0) : Math::Vector3d(0, 1, 0));
	side.normalize();
	particle.velocity = (_axis * cosf(angleToAxis) + (side * cosf(angleAround) +
		Math::Vector3d::crossProduct(_axis, side) * sinf(angleAround)) * sinf(angleToAxis)) * speed;

	particle.position = region[0];

	if (region.size() == 2) {
		particle.position = region[1] + (region[0] - region[1]) * getRandom(0, 1);
	} else if (region.size() == 4) {
		const float x = getRandom(0, 1), y = getRandom(0, 1);
		const Math::Vector3d a = region[1] + (region[0] - region[1]) * x;
		const Math::Vector3d b = region[3] + (region[2] - region[3]) * x;
		particle.position = b + (a - b) * y;
	}
}

// A curve through all the points, "amount" is the part of the distance between them
Math::Vector3d W3DParticles::getPathPoint(float amount, const Common::Array<float> &distances) const {
	const uint count = path.size();
	if (count == 1)
		return path[0];
	if (amount >= 1)
		return path[count - 1];

	amount *= distances[count - 1];
	uint i = 0;
	while (i + 2 < count && distances[i + 1] < amount)
		i++;
	const float length = distances[i + 1] - distances[i];
	const float t = length > 0 ? (amount - distances[i]) / length : 0, t2 = t * t, t3 = t2 * t;

	// The one before the first is what an unsigned number gives in Director, not always the last one
	return path[(i - 1) % count] * (0.5f * (2 * t2 - t3 - t)) + path[i] * (1.5f * t3 - 2.5f * t2 + 1) +
		path[(i + 1) % count] * (0.5f * (4 * t2 - 3 * t3 + t)) + path[(i + 2) % count] * (0.5f * (t3 - t2));
}

void W3DParticles::update(float seconds) {
	if (!_isStarted)
		seconds = 0;
	_isStarted = true;
	if (paused)
		return;

	Common::Array<float> distances;	// From the start of the path
	for (uint i = 0; i < path.size(); i++)
		distances.push_back(i ? distances[i - 1] + (path[i] - path[i - 1]).getMagnitude() : 0);

	for (auto &particle : particles) {
		float moved = seconds;
		if (particle.state == W3DParticle::kReady || (loop && particle.state == W3DParticle::kDead)) {
			emit(particle);
			moved += particle.age;	// Keeps them apart
		}

		// The forces are added for each drawing, however much time has passed
		if (particle.state == W3DParticle::kAlive) {
			if (!path.empty()) {
				const Math::Vector3d way = getPathPoint(particle.age / lifetime, distances) - particle.position;
				const float distance = way.getSquareMagnitude() - 1;
				if (distance > 0)
					particle.velocity += way * (sqrtf(distance) * pathStrength);
			}

			particle.velocity += gravity;
			if (drag > 0)
				particle.velocity += (wind - particle.velocity) * (drag / 100);
			particle.position += particle.velocity * moved;
		}

		particle.age += seconds;
		if (particle.age > lifetime)
			particle.state = particle.state == W3DParticle::kWaiting ? W3DParticle::kReady : W3DParticle::kDead;
	}
}

void W3DParticles::getBounds(Math::Vector3d &center, float &radius) const {
	Math::Vector3d low, high;
	bool isFirst = true;
	for (auto &particle : particles) {
		if (particle.state != W3DParticle::kAlive)
			continue;

		for (int i = 0; i < 3; i++) {
			const float value = particle.position.getValue(i);
			low.setValue(i, isFirst ? value : MIN(low.getValue(i), value));
			high.setValue(i, isFirst ? value : MAX(high.getValue(i), value));
		}

		isFirst = false;
	}

	center = (low + high) * 0.5f;
	radius = isFirst ? 0 : (center - low).getMagnitude() + MAX(startSize, endSize) * (float)M_SQRT1_2;
}

} // End of namespace Director

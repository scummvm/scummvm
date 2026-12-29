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

#include "director/director.h"
#include "director/w3d/w3d.h"

namespace Director {

// Motions of W3D worlds. The first key frame of a motion is usually at the
// origin, the pose is a movement of the model from where it was put.

static const float kTimeThreshold = 1e-4f;

static Math::Vector3d multiply(const Math::Vector3d &a, const Math::Vector3d &b) {
	return Math::Vector3d(a.x() * b.x(), a.y() * b.y(), a.z() * b.z());
}

W3DPose W3DPose::operator*(const W3DPose &other) const {
	W3DPose result;
	result.position = multiply(scale, other.position);
	rotation.transform(result.position);
	result.position += position;
	result.rotation = rotation * other.rotation;
	result.rotation.normalize();
	result.scale = multiply(scale, other.scale);
	return result;
}

W3DPose W3DPose::interpolate(const W3DPose &other, float amount) const {
	W3DPose result;
	result.position = position + (other.position - position) * amount;
	result.rotation = rotation.slerpQuat(other.rotation, amount);
	result.scale = scale + (other.scale - scale) * amount;
	return result;
}

Math::Matrix4 W3DPose::toMatrix() const {
	Math::Matrix4 matrix = rotation.toMatrix();
	for (int row = 0; row < 3; row++)
		for (int col = 0; col < 3; col++)
			matrix(row, col) *= scale.getValue(col);
	matrix.setPosition(position);
	return matrix;
}

W3DPose W3DPose::fromMatrix(const Math::Matrix4 &matrix) {
	W3DPose pose;
	pose.position = matrix.getPosition();
	Math::Matrix3 rotation = matrix.getRotation();
	for (int col = 0; col < 3; col++) {
		const float scale = Math::Vector3d(matrix(0, col), matrix(1, col), matrix(2, col)).getMagnitude();
		pose.scale.setValue(col, scale);
		for (int row = 0; row < 3; row++)
			rotation(row, col) = scale > 0 ? matrix(row, col) / scale : row == col;
	}

	pose.rotation.fromMatrix(rotation);

	return pose;
}

W3DPose W3DTrack::getPose(float time) const {
	if (keyFrames.empty())
		return W3DPose();

	uint next = 0;
	while (next < keyFrames.size() && keyFrames[next].time <= time)
		next++;
	if (next == 0)
		return keyFrames[0];
	if (next == keyFrames.size())
		return keyFrames.back();

	const W3DKeyFrame &a = keyFrames[next - 1], &b = keyFrames[next];
	return a.interpolate(b, (time - a.time) / (b.time - a.time));
}

float W3DMotion::getStart() const {
	if (tracks.empty() && !mappings.empty())
		return mappings[0].motion->getStart();
	return tracks.empty() || tracks[0].keyFrames.empty() ? 0 : tracks[0].keyFrames[0].time;
}

float W3DMotion::getEnd() const {
	float end = tracks.empty() || tracks[0].keyFrames.empty() ? 0 : tracks[0].keyFrames.back().time;
	for (auto &it : mappings)
		end = MAX(end, it.motion->getEnd());
	return end;
}

uint W3DMotion::getTrackCount() const {
	uint count = tracks.size();
	for (auto &it : mappings)
		count = MAX(count, it.motion->getTrackCount());
	return count;
}

bool W3DMotion::uses(const W3DMotion &motion) const {
	if (this == &motion)
		return true;
	for (auto &it : mappings)
		if (it.motion->uses(motion))
			return true;
	return false;
}

void W3DMotion::map(const Common::SharedPtr<W3DMotion> &motion, const Common::String &bone) {
	if (motion->uses(*this))
		return;
	if (bone.empty())
		mappings.clear();
	mappings.push_back({ bone, motion });
	if (duration >= 0)
		duration = MAX(duration, motion->getDuration());
}

// The one with the tracks for this bone, below: only look at the bones from there
const W3DMotion *W3DMotion::findMotion(const W3DSkeleton *skeleton, int bone, int below) const {
	const W3DMotion *result = nullptr;
	if ((!tracks.empty() || mappings.empty()) && (below < 0 || bone == below || skeleton->isBelow(bone, below)))
		result = this;

	for (auto &it : mappings) {
		int start = skeleton ? skeleton->findBone(it.bone) : -1;
		if (below < 0) {
			if (start < 0 && !it.bone.empty())
				continue;
		} else if (start < 0 || skeleton->isBelow(below, start)) {
			start = below;
		} else if (!skeleton->isBelow(start, below)) {
			continue;	// Director also ignores it if both are the same bone
		}

		if (const W3DMotion *motion = it.motion->findMotion(skeleton, bone, start))
			result = motion;
	}

	return result;
}

const W3DTrack *W3DMotion::findTrack(const W3DSkeleton *skeleton, uint bone) const {
	const W3DMotion *motion = findMotion(skeleton, bone, -1);
	if (!motion)
		return nullptr;
	if (!skeleton)
		return motion->tracks.empty() ? nullptr : &motion->tracks[0];
	for (auto &track : motion->tracks)
		if (track.name.equalsIgnoreCase(skeleton->bones[bone].name))
			return &track;

	return nullptr;
}

W3DPose W3DPlayedMotion::getPose(const W3DSkeleton *skeleton, uint bone) const {
	if (skeleton && setPoses.contains(bone))
		return setPoses[bone];
	if (const W3DTrack *track = motion ? motion->findTrack(skeleton, bone) : nullptr)
		return track->getPose(time);
	return skeleton ? skeleton->bones[bone].pose : W3DPose();
}

int W3DSkeleton::findBone(const Common::String &name) const {
	for (uint i = 0; i < bones.size(); i++)
		if (bones[i].name.equalsIgnoreCase(name))
			return i;
	return -1;
}

bool W3DSkeleton::isBelow(int bone, int ancestor) const {
	do {
		bone = bones[bone].parent;
	} while (bone >= 0 && bone != ancestor);
	return bone >= 0;
}

Common::Array<Math::Matrix4> W3DSkeleton::getTransforms(const Common::Array<Math::Matrix4> &own) const {
	Common::Array<Math::Matrix4> result;
	for (uint i = 0; i < bones.size(); i++) {
		const int parent = bones[i].parent;
		if (parent < 0) {
			result.push_back(own[i]);
			continue;
		}

		Math::Matrix4 end;
		end.setPosition(Math::Vector3d(bones[parent].length, 0, 0));
		result.push_back(result[parent] * end * own[i]);
	}

	return result;
}

void W3DSkeleton::calculateReference() {
	Common::Array<Math::Matrix4> own;
	for (auto &bone : bones)
		own.push_back(bone.pose.toMatrix());
	const Common::Array<Math::Matrix4> transforms = getTransforms(own);
	for (uint i = 0; i < bones.size(); i++) {
		bones[i].fromReference = transforms[i];
		bones[i].fromReference.inverse();
	}
}

void W3DPlayedMotion::activate(float syncPosition) {
	const float first = motion ? motion->getStart() : 0, last = motion ? motion->getEnd() : 0;

	start = MAX(start, first);
	end = MAX(end < 0 ? last : end, start);
	time = hasOffset ? offset : start;
	if (hasOffset && loop && last > first && (time < first || time > last))
		time -= floorf((time - first) / (last - first)) * (last - first);
	if (sync)
		time += (last - first) * syncPosition;
}

// The bones start in their reference pose
void W3DMotionPlayer::setSkeleton(const Common::SharedPtr<W3DSkeleton> &newSkeleton) {
	skeleton = newSkeleton;
	boneTransforms.clear();
	posedMeshes.clear();
	if (!skeleton)
		return;
	for (auto &bone : skeleton->bones)
		boneTransforms.push_back(bone.pose.toMatrix());
	boneTransforms[0] = Math::Matrix4();	// It is in the transform of the model
}

void W3DMotionPlayer::setBoneTransform(uint index, const Math::Matrix4 &transform) {
	if (index >= boneTransforms.size())
		return;
	// The value for the root is not used, but it does not move the model anymore
	if (!playList.empty())
		playList[0].setPoses[index] = index > 0 ? W3DPose::fromMatrix(transform) : playList[0].getPose(skeleton.get());
	if (index > 0)
		boneTransforms[index] = transform;
}

void W3DMotionPlayer::deform(W3DMesh &mesh, const Common::Array<W3DBoneWeight> &weights) const {
	if (!skeleton)
		return;

	Common::Array<Math::Matrix4> transforms = skeleton->getTransforms(boneTransforms);
	for (uint i = 0; i < transforms.size(); i++)
		transforms[i] = transforms[i] * skeleton->bones[i].fromReference;

	// The weights of a vertex follow each other
	Math::Vector3d oldPosition, oldNormal;
	for (uint i = 0; i < weights.size(); i++) {
		const W3DBoneWeight &weight = weights[i];
		Math::Vector3d &position = mesh.positions[weight.vertex], &normal = mesh.normals[weight.vertex];
		if (i == 0 || weights[i - 1].vertex != weight.vertex) {
			oldPosition = position;
			oldNormal = normal;
			position = normal = Math::Vector3d();
		}

		Math::Vector3d newPosition(oldPosition), newNormal(oldNormal);
		transforms[weight.bone].transform(&newPosition, true);
		transforms[weight.bone].transform(&newNormal, false);
		position += newPosition * weight.weight;
		normal += newNormal * weight.weight;
	}
}

Common::Array<Math::Vector3d> W3DMotionPlayer::getPositions(const W3DMesh &mesh) const {
	if (!attached || mesh.weights.empty())
		return mesh.positions;

	W3DMesh posed;
	posed.positions = mesh.positions;
	posed.normals = mesh.normals;
	deform(posed, mesh.weights);
	return posed.positions;
}

W3DMesh &W3DMotionPlayer::getPosedMesh(uint index, const W3DMesh &mesh) {
	Common::SharedPtr<W3DMesh> &posed = posedMeshes[index];
	if (!posed) {
		posed = Common::SharedPtr<W3DMesh>(new W3DMesh());
		posed->positions = mesh.positions;
		posed->normals = mesh.normals;
		deform(*posed, mesh.weights);
	}

	return *posed;
}

// Returns the new offset, with which "to" is at the same place as "from" was
// with the old one, except for what is not continued
W3DPose W3DMotionPlayer::getContinuation(const W3DPose &offset, const W3DPose &from, const W3DPose &to) const {
	W3DPose result(offset);

	const uint rotationAxes = (continued & kContinueRotation) >> 4;
	if (rotationAxes) {
		Math::Quaternion change = from.rotation * to.rotation.inverse();
		if (rotationAxes != 7) {
			Math::Angle angles[3];
			change.getEuler(&angles[2], &angles[1], &angles[0], Math::EO_ZYX);
			for (int i = 0; i < 3; i++)
				if (!(rotationAxes & (1 << i)))
					angles[i] = 0;

			change = Math::Quaternion::fromEuler(angles[2], angles[1], angles[0], Math::EO_ZYX);
		}

		result.rotation = offset.rotation * change;
		result.rotation.normalize();
	}

	for (int i = 0; i < 3; i++)
		if ((continued & (0x100 << i)) && to.scale.getValue(i) != 0)
			result.scale.setValue(i, offset.scale.getValue(i) * from.scale.getValue(i) / to.scale.getValue(i));

	const Math::Vector3d gap = (offset * from).position - (result * to).position;
	for (int i = 0; i < 3; i++)
		if (continued & ~locked & (1 << i))
			result.position.setValue(i, result.position.getValue(i) + gap.getValue(i));
	return result;
}

// The motion before the current one is not visible any more
void W3DMotionPlayer::endBlending() {
	if (_isBlending && _previous.isStarted)
		events.push_back({ _previous.name, false, _previous.time });
	_isBlending = false;
}

// Has to be called whenever another motion is the first one
void W3DMotionPlayer::changeMotion(const W3DPlayedMotion *previous) {
	endBlending();
	if (playList.empty()) {
		if (previous && previous->isStarted)
			events.push_back({ previous->name, false, previous->time });
		_syncPosition = 0;
		return;
	}

	W3DPlayedMotion &current = playList[0];
	current.activate(_syncPosition);

	if (previous) {
		_isBlending = true;
		_previous = *previous;
		_previousOffset = _offset;
		_blendPosition = 0;
		_blendLength = current.loop ? blendTime : MIN(blendTime, current.end - current.start);
	}

	_offset = getContinuation(W3DPose(), _pose, current.getPose(skeleton.get()));
}

void W3DMotionPlayer::add(const W3DPlayedMotion &motion, bool atFront, Math::Matrix4 &transform) {
	if (atFront && !playList.empty()) {
		// It is resumed later, if it was told where to start
		playList[0].offset = playList[0].time;
		W3DPlayedMotion previous = playList[0];
		previous.isStarted = false;	// It goes on, and does not end now
		playList.insert_at(0, motion);
		changeMotion(&previous);
	} else {
		playList.push_back(motion);
		if (playList.size() == 1)
			changeMotion(nullptr);
	}

	applyPose(transform);
}

void W3DMotionPlayer::removeFirst(Math::Matrix4 &transform) {
	if (playList.empty())
		return;
	const W3DPlayedMotion previous = playList.remove_at(0);
	changeMotion(&previous);
	applyPose(transform);
}

void W3DMotionPlayer::removeLast() {
	if (playList.empty())
		return;
	playList.pop_back();
	if (playList.empty())
		changeMotion(nullptr);
}

void W3DMotionPlayer::advance(W3DPlayedMotion &motion, W3DPose &offset, float seconds) const {
	motion.time += seconds;
	const float duration = motion.end - motion.start;
	if (!motion.loop || (motion.time >= motion.start - kTimeThreshold && motion.time <= motion.end + kTimeThreshold))
		return;

	if (duration <= kTimeThreshold) {
		motion.time = motion.start;
		return;
	}

	const float loops = floorf((motion.time - motion.start) / duration);
	motion.time -= loops * duration;
	if (!continued)
		return;

	W3DPlayedMotion from(motion), to(motion);
	from.time = loops > 0 ? motion.end : motion.start;
	to.time = loops > 0 ? motion.start : motion.end;
	const W3DPose fromPose = from.getPose(skeleton.get()), toPose = to.getPose(skeleton.get());
	for (int i = MIN<float>(fabsf(loops), 1000); i > 0; i--)
		offset = getContinuation(offset, fromPose, toPose);
}

void W3DMotionPlayer::applyPose(Math::Matrix4 &transform) {
	if (playList.empty())
		return;

	W3DPose pose = _offset * playList[0].getPose(skeleton.get());
	float weight = 1;
	if (_isBlending) {
		weight = blendFactor;

		if (autoBlend)
			weight = _blendLength > 0 ? _blendPosition / _blendLength : 1;
		if (weight < 1)
			pose = (_previousOffset * _previous.getPose(skeleton.get())).interpolate(pose, MAX(weight, 0.0f));
		else
			endBlending();
	}

	for (uint i = 1; i < boneTransforms.size(); i++) {
		W3DPose bonePose = playList[0].getPose(skeleton.get(), i);
		if (_isBlending)
			bonePose = _previous.getPose(skeleton.get(), i).interpolate(bonePose, MAX(weight, 0.0f));
		boneTransforms[i] = bonePose.toMatrix();
	}

	if (pose == _pose)
		return;

	Math::Matrix4 movement = _pose.toMatrix();
	if (!movement.inverse())	// It had no size
		return;

	movement = movement * pose.toMatrix();
	if (rootLock)
		movement.setPosition(Math::Vector3d());
	transform = transform * movement;
	_pose = pose;
}

void W3DMotionPlayer::update(float seconds, Math::Matrix4 &transform) {
	posedMeshes.clear();
	if (playList.empty() || (isForBones && !skeleton))
		return;

	if (!playing)
		seconds = 0;
	W3DPlayedMotion &current = playList[0];
	const float rate = playRate * current.scale;
	advance(current, _offset, seconds * rate);

	if (playing && !current.isStarted) {
		current.isStarted = true;
		events.push_back({ current.name, true, current.time });
	}

	if (_isBlending) {
		advance(_previous, _previousOffset, seconds * playRate * _previous.scale);
		_blendPosition += seconds;
	}

	const float duration = current.end - current.start;
	bool isFinished = false;
	if (!current.loop) {
		// The next motion starts early, to be blended with the end of this one
		float early = playList.size() > 1 ? MIN(blendTime * rate, duration - kTimeThreshold) : 0;
		if (rate > 0 && current.time > current.end - early) {
			isFinished = true;
			current.time = MIN(current.time, current.end);
		} else if (rate < 0 && current.time < current.start - early) {
			isFinished = true;
			current.time = MAX(current.time, current.start);
		}
	}

	_syncPosition = current.sync && duration > 0 ? (current.time - current.start) / duration : 0;

	applyPose(transform);
	if (isFinished)
		removeFirst(transform);
}

W3DMotionPlayer W3DMotionPlayer::clone() const {
	W3DMotionPlayer result(*this);
	if (g_director->getVersion() < 1100)
		result.blendFactor = 0;

	result.events.clear();
	result.playList.clear();
	result.posedMeshes.clear();

	// Director adds them the other way around, and without their times
	for (int i = (int)playList.size() - 1; i >= 0; i--) {
		W3DPlayedMotion motion;
		motion.name = playList[i].name;
		motion.motion = playList[i].motion;
		motion.loop = playList[i].loop;
		motion.sync = playList[i].sync;
		motion.scale = playList[i].scale;
		result.playList.push_back(motion);
	}

	result._pose = result._offset = W3DPose();
	result._syncPosition = 0;
	result.setSkeleton(skeleton);
	result.start();

	return result;
}

} // End of namespace Director

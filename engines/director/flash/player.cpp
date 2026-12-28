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

#include "common/algorithm.h"
#include "common/endian.h"

#include "director/flash/player.h"

namespace Director {

namespace Flash {

const uint kMaxQueuedActions = 1000;	// A frame which goes to itself would not end

void Player::start(const Movie &movie) {
	_movie = &movie;
	_main->frames = &movie._frames;
	goToFrame(_main, 0);
}

static uint findChild(const Clip &clip, uint16 depth) {
	uint i = 0;
	while (i < clip.children.size() && clip.children[i]->depth < depth)
		i++;
	return i;
}

// Its actions do not run any more
void Player::remove(Clip &clip) {
	clip.isRemoved = true;
	for (auto &child : clip.children)
		remove(*child);
}

void Player::place(Clip &clip, const Placement &placement) {
	const uint index = findChild(clip, placement.depth);
	const bool isTaken = index < clip.children.size() && clip.children[index]->depth == placement.depth;
	if (!placement.flags) {
		if (isTaken) {
			remove(*clip.children[index]);
			clip.children.remove_at(index);
		}
		return;
	}
	if (placement.flags & Placement::kMove) {
		if (!isTaken)
			return;
		Clip &child = *clip.children[index];
		if ((placement.flags & Placement::kCharacter) && child.character->type == placement.character->type)
			child.character = placement.character;
		if (placement.flags & Placement::kMatrix)
			child.matrix = placement.matrix;
		if (placement.flags & Placement::kColors)
			child.colors = placement.colors;
		if (placement.flags & Placement::kRatio)
			child.ratio = placement.ratio;
		return;
	}
	if (!placement.character)
		return;

	Common::SharedPtr<Clip> child(new Clip());
	child->number = ++_clipCount;
	child->parent = &clip;
	child->character = placement.character;
	child->depth = placement.depth;
	child->ratio = placement.ratio;
	child->maskDepth = placement.maskDepth;
	child->matrix = placement.matrix;
	child->colors = placement.colors;
	child->name = placement.name;
	clip.children.insert_at(index, child);
	if (placement.character->type == Character::kSprite) {
		if (child->name.empty())
			child->name = Common::String::format("instance%u", ++_nameCount);
		child->frames = &placement.character->frames;
		showFrame(child, 0);
		queueActions(child, 0);
	}
}

static bool isSamePlace(const Clip &a, const Clip &b) {
	for (int i = 0; i < 4; i++)
		if (a.colors.factors[i] != b.colors.factors[i] || a.colors.sums[i] != b.colors.sums[i])
			return false;
	return a.matrix.scaleX == b.matrix.scaleX && a.matrix.scaleY == b.matrix.scaleY && a.matrix.skewX == b.matrix.skewX && a.matrix.skewY == b.matrix.skewY
		&& a.matrix.x == b.matrix.x && a.matrix.y == b.matrix.y;
}

// What is still there keeps its state when the timeline goes back
void Player::mergeChildren(Clip &clip, Common::Array<Common::SharedPtr<Clip> > &oldChildren) {
	for (auto &old : oldChildren) {
		const uint index = findChild(clip, old->depth);
		bool isKept = false;
		if (index < clip.children.size()) {
			Common::SharedPtr<Clip> &child = clip.children[index];
			isKept = old->depth == child->depth && old->character == child->character && old->ratio == child->ratio && old->maskDepth == child->maskDepth
				&& (old->frames || isSamePlace(*old, *child));
			if (isKept) {
				old->matrix = child->matrix;
				old->colors = child->colors;
				remove(*child);
				child = old;
			}
		}
		if (!isKept)
			remove(*old);
	}
}

void Player::showFrame(const Common::SharedPtr<Clip> &clip, int frame) {
	Common::Array<Common::SharedPtr<Clip> > oldChildren;
	const bool isBack = frame <= clip->frame;
	const int first = isBack ? 0 : clip->frame + 1;
	if (isBack) {
		oldChildren = clip->children;
		clip->children.clear();
	}
	for (int i = first; i <= frame && i < (int)clip->frames->size(); i++)
		for (const Placement &placement : (*clip->frames)[i].placements)
			place(*clip, placement);
	mergeChildren(*clip, oldChildren);
	clip->frame = frame;
	_changes++;
}

void Player::queueActions(const Common::SharedPtr<Clip> &clip, int frame) {
	if (!_areActionsEnabled || frame < 0 || frame >= (int)clip->frames->size())
		return;
	for (auto &actions : (*clip->frames)[frame].actions) {
		QueuedAction action;
		action.clip = clip;
		action.actions = &actions;
		_queue.push_back(action);
	}
}

void Player::goToFrame(const Common::SharedPtr<Clip> &clip, int frame) {
	if (!clip->frames || clip->frames->empty())
		return;
	frame = CLIP<int>(frame, 0, clip->frames->size() - 1);
	showFrame(clip, frame);
	queueActions(clip, frame);
}

static void collectClips(const Common::SharedPtr<Clip> &clip, Common::Array<Common::SharedPtr<Clip> > &clips) {
	if (clip->frames)
		clips.push_back(clip);
	for (auto &child : clip->children)
		collectClips(child, clips);
}

static bool isNewer(const Common::SharedPtr<Clip> &a, const Common::SharedPtr<Clip> &b) {
	return a->number > b->number;
}

void Player::step(bool isLooping) {
	// Sprites which appear in this step show their first frame
	Common::Array<Common::SharedPtr<Clip> > clips;
	collectClips(_main, clips);
	Common::sort(clips.begin(), clips.end(), isNewer);
	for (auto &clip : clips) {
		if (clip->isRemoved || !clip->isPlaying)
			continue;
		if (clip->frame + 1 < (int)clip->frames->size())
			goToFrame(clip, clip->frame + 1);
		else if (clip->frame > 0 && (isLooping || clip != _main))
			goToFrame(clip, 0);
		else
			clip->isPlaying = false;
	}
	runActions();
}

Common::SharedPtr<Clip> Player::findClip(const Common::SharedPtr<Clip> &from, const Common::String &path) {
	Common::Array<Common::SharedPtr<Clip> > clips;
	collectClips(_main, clips);
	const Clip *clip = path.hasPrefix("/") ? _main.get() : from.get();
	// A dot separates names, two of them are the one above
	Common::String name;
	for (uint i = 0; i <= path.size() && clip; i++) {
		const char c = i < path.size() ? path[i] : '/';
		if (c != '/' && (c != '.' || name == "." || (name.empty() && i + 1 < path.size() && path[i + 1] == '.'))) {
			name += c;
			continue;
		}
		if (name == ".." || name.equalsIgnoreCase("_parent")) {
			clip = clip->parent;
		} else if (name.equalsIgnoreCase("_root") || name.equalsIgnoreCase("_level0")) {
			clip = _main.get();
		} else if (!name.empty() && !name.equalsIgnoreCase("this")) {
			const Clip *found = nullptr;
			for (auto &child : clip->children)
				if (!found && child->name.equalsIgnoreCase(name))
					found = child.get();
			clip = found;
		}
		name.clear();
	}
	for (auto &it : clips)
		if (it.get() == clip)
			return it;
	return Common::SharedPtr<Clip>();
}

void Player::runActions() {
	for (uint i = 0; i < _queue.size() && i < kMaxQueuedActions; i++)
		if (!_queue[i].clip->isRemoved)
			runAction(_queue[i]);
	_queue.clear();
}

// shortcut: only what moves timelines, up to the first condition. The rest needs an interpreter for ActionScript
void Player::runAction(QueuedAction action) {
	enum {
		kNextFrame = 0x04,
		kPreviousFrame = 0x05,
		kPlay = 0x06,
		kStop = 0x07,
		kToggleQuality = 0x08,
		kStopSounds = 0x09,
		kGoToFrame = 0x81,
		kWaitForFrame = 0x8a,	// All are there
		kSetTarget = 0x8b,
		kGoToLabel = 0x8c,
		kJump = 0x99,
		kIf = 0x9d
	};
	Common::SharedPtr<Clip> clip = action.clip;
	const Common::Array<byte> &actions = *action.actions;
	for (uint pos = 0; pos < actions.size();) {
		const byte code = actions[pos++];
		uint size = 0;
		if (code & 0x80) {
			if (pos + 2 > actions.size())
				break;
			size = READ_LE_UINT16(&actions[pos]);
			pos += 2;
			if (pos + size > actions.size())
				break;
		}
		if (!code || code == kJump || code == kIf) {
			_hasMissingActions |= code != 0;
			break;
		}

		const Common::String text = size ? Common::String((const char *)&actions[pos], size).c_str() : "";
		if (code == kSetTarget) {
			clip = text.empty() ? action.clip : findClip(action.clip, text);
		} else if (!clip) {
			// The target does not exist
		} else if (code == kPlay || code == kStop) {
			clip->isPlaying = code == kPlay;
		} else if (code == kNextFrame || code == kPreviousFrame || code == kGoToFrame || code == kGoToLabel) {
			int frame = clip->frame + (code == kNextFrame ? 1 : -1);
			if (code == kGoToFrame)
				frame = size >= 2 ? READ_LE_UINT16(&actions[pos]) : clip->frame;
			else if (code == kGoToLabel)
				frame = _movie->findLabel(*clip->frames, text);
			clip->isPlaying = false;
			if (frame >= 0 || code != kGoToLabel)
				goToFrame(clip, frame);
		} else if (code != kStopSounds && code != kToggleQuality && code != kWaitForFrame) {
			_hasMissingActions = true;
		}
		pos += size;
	}
}

static void drawShape(Raster &raster, const Common::SWFShape &shape, const Transform &transform, const ColorTransform &colors, uint mask) {
	for (auto &layer : shape.layers) {
		Common::Array<uint> fills(1), lines(1);
		for (auto &style : layer.fills) {
			if (mask)
				fills.push_back(mask);
			else if (style.isGradient())
				fills.push_back(raster.addGradient(style, transform, colors));
			else
				fills.push_back(raster.addColor(colors.apply(style.isBitmap() ? 0xffff0000 : style.color)));	// As without the bitmap
		}
		for (auto &style : layer.lines)
			lines.push_back(mask ? 0 : raster.addColor(colors.apply(style.color)));

		ShapeCurve stroke;
		uint strokeLine = 0;
		Common::Point32 strokeEnd;
		for (auto &path : layer.paths) {
			if (stroke.size() && (path.line != strokeLine || path.from != strokeEnd)) {
				raster.addStroke(stroke, transform.getThickness(layer.lines[strokeLine - 1].width), lines[strokeLine]);
				stroke.clear();
			}
			strokeLine = path.line < lines.size() ? path.line : 0;
			const uint fill0 = path.fill0 < fills.size() ? fills[path.fill0] : 0, fill1 = path.fill1 < fills.size() ? fills[path.fill1] : 0;
			Common::Point32 from = path.from;
			for (auto &edge : path.edges) {
				const ShapeSegment segment = transform.apply(makeSegment(from, edge.control, edge.to, !edge.isCurve));
				if (fill0 || fill1)
					raster.addEdge(segment, fill0 ? fill0 : fill1, fill0 ? fill1 : 0);
				if (strokeLine && lines[strokeLine])
					stroke.push_back(segment);
				from = edge.to;
			}
			strokeEnd = from;
		}
		if (stroke.size())
			raster.addStroke(stroke, transform.getThickness(layer.lines[strokeLine - 1].width), lines[strokeLine]);
	}
}

void Player::drawClip(Raster &raster, const Clip &clip, Transform transform, ColorTransform colors) {
	Transform own = clip.matrix;
	own.concat(transform);
	colors.concat(clip.colors);
	if (clip.character && clip.character->type == Character::kShape)
		drawShape(raster, clip.character->shape, own, colors, 0);
	for (uint i = 0; i < clip.children.size();)
		i = drawChild(raster, clip, i, own, colors);
}

// Draws one child, together with those which it masks. Returns the next one
uint Player::drawChild(Raster &raster, const Clip &parent, uint index, const Transform &transform, const ColorTransform &colors) {
	const Clip &child = *parent.children[index++];
	if (!child.maskDepth) {
		drawClip(raster, child, transform, colors);
		return index;
	}
	// Sprites do not mask
	if (child.character->type != Character::kShape)
		return index;

	const uint outerMask = raster.getMask(), mask = raster.addMask();
	raster.setMask(mask);
	while (index < parent.children.size() && parent.children[index]->depth <= child.maskDepth)
		index = drawChild(raster, parent, index, transform, colors);
	raster.setMask(outerMask);
	Transform own = child.matrix;
	own.concat(transform);
	drawShape(raster, child.character->shape, own, colors, mask);
	return index;
}

void Player::draw(Raster &raster, const Transform &transform, const ColorTransform &colors) {
	drawClip(raster, *_main, transform, colors);
}

} // End of namespace Flash

} // End of namespace Director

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
	if (_sounds)
		_sounds->stopStream(&clip);
	for (auto &child : clip.children)
		remove(*child);
}

static bool isSameButton(const Clip &a, const Clip &b) {
	return a.parent == b.parent && a.character == b.character && a.depth == b.depth && a.ratio == b.ratio;
}

// Shows the parts of this state
void Player::setButtonState(Clip &button, ButtonState state) {
	static const byte partStates[] = { kButtonUp, kButtonOver, kButtonDown, kButtonOver };
	button.buttonState = state;
	_changes++;
	// All which do not belong to it go first, parts can share a depth
	for (auto &part : button.character->parts) {
		const uint i = findChild(button, part.placement.depth);
		if (!(part.states & partStates[state]) && i < button.children.size() && button.children[i]->depth == part.placement.depth
				&& button.children[i]->character == part.placement.character) {
			remove(*button.children[i]);
			button.children.remove_at(i);
		}
	}
	for (auto &part : button.character->parts) {
		const uint i = findChild(button, part.placement.depth);
		const bool isTaken = i < button.children.size() && button.children[i]->depth == part.placement.depth;
		if ((part.states & partStates[state]) && !isTaken)
			place(button, part.placement);
	}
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
	if (placement.character->type == Character::kButton) {
		if (child->name.empty())
			child->name = Common::String::format("instance%u", ++_nameCount);
		// It goes on for one which was removed
		const bool isTracked = _button && _button->isRemoved && isSameButton(*_button, *child);
		const ButtonState state = isTracked ? _button->buttonState : kButtonIdle;
		if (isTracked)
			_button = child;
		setButtonState(*child, state);
	}
	if (placement.character->type == Character::kSprite) {
		if (child->name.empty())
			child->name = Common::String::format("instance%u", ++_nameCount);
		child->frames = &placement.character->frames;
		showFrame(child, 0);
		startSounds(child, 0);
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
		if (isKept)
			continue;
		remove(*old);
		if (old == _button && index < clip.children.size() && isSameButton(*old, *clip.children[index])) {
			_button = clip.children[index];
			setButtonState(*_button, old->buttonState);
		}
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
	if (clip == _main && _movie->_editTextFrame >= 0 && frame >= _movie->_editTextFrame)
		_hasEditText = true;
	_changes++;
}

void Player::setPlaying(const Common::SharedPtr<Clip> &clip, bool isPlaying) {
	clip->isPlaying = isPlaying;
	if (!isPlaying && _sounds)
		_sounds->stopStream(clip.get());
}

// shortcut: the frames follow the clock, not the stream. Matters if the clock and the mixer drift apart
void Player::startSounds(const Common::SharedPtr<Clip> &clip, int frame) {
	if (!_sounds || _isMuted || frame < 0 || frame >= (int)clip->frames->size())
		return;
	const Frame &current = (*clip->frames)[frame];
	for (auto &start : current.sounds)
		_sounds->start(start);
	if (clip->isPlaying && !current.streamBlock.empty())
		_sounds->startStream(clip.get(), *clip->frames, frame);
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
	if (frame == clip->frame)
		return;	// It has already run its actions
	if (frame != clip->frame + 1 && _sounds)
		_sounds->stopStream(clip.get());
	showFrame(clip, frame);
	startSounds(clip, frame);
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
			setPlaying(clip, false);
	}
	runActions();
}

static Common::SharedPtr<Clip> findShared(const Common::SharedPtr<Clip> &from, const Clip *clip) {
	if (from.get() == clip)
		return from;
	for (auto &child : from->children)
		if (Common::SharedPtr<Clip> found = findShared(child, clip))
			return found;
	return Common::SharedPtr<Clip>();
}

// Which it is a part of
Common::SharedPtr<Clip> Player::getTimeline(const Common::SharedPtr<Clip> &clip) {
	const Clip *timeline = clip.get();
	while (timeline && !timeline->frames)
		timeline = timeline->parent;
	return findShared(_main, timeline);
}

void Player::changeButton(const Common::SharedPtr<Clip> &button, ButtonChange change) {
	static const ButtonState states[] = { kButtonOverUp, kButtonIdle, kButtonOverDown, kButtonOverUp, kButtonOutDown, kButtonOverDown, kButtonIdle, kButtonOverDown, kButtonIdle };
	setButtonState(*button, states[change]);
	if (_sounds && !_isMuted && change < ARRAYSIZE(button->character->buttonSounds))
		_sounds->start(button->character->buttonSounds[change]);
	const Common::SharedPtr<Clip> timeline = getTimeline(button);
	for (auto &action : button->character->buttonActions) {
		if (!_areActionsEnabled || !timeline || !(action.conditions & 1 << change))
			continue;
		QueuedAction queued;
		queued.clip = timeline;
		queued.actions = &action.actions;
		_queue.push_back(queued);
	}
	_button = button->buttonState == kButtonIdle ? Common::SharedPtr<Clip>() : button;
}

void Player::trackMouse(const Common::SharedPtr<Clip> &button, bool isDown) {
	if (!hasButton())
		_button.reset();
	// When one is left, the next one can begin
	for (int i = 0; i < 2; i++) {
		const Common::SharedPtr<Clip> current = _button;
		const bool isSame = current == button;
		if (!current) {
			if (button && (!isDown || button->character->isMenu))
				changeButton(button, isDown ? kIdleToOverDown : kIdleToOverUp);
			break;
		}
		if (current->buttonState == kButtonOverUp) {
			if (!isSame)
				changeButton(current, kOverUpToIdle);
			else if (isDown)
				changeButton(current, kOverUpToOverDown);
		} else if (current->buttonState == kButtonOverDown) {
			if (!isSame)
				changeButton(current, current->character->isMenu ? kOverDownToIdle : kOverDownToOutDown);
			else if (!isDown)
				changeButton(current, kOverDownToOverUp);
		} else if (isSame) {
			changeButton(current, kOutDownToOverDown);
		} else if (!isDown) {
			changeButton(current, kOutDownToIdle);
		}
		if (_button)
			break;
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
			do
				clip = clip->parent;	// Buttons do not count
			while (clip && !clip->frames);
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
		kGetURL = 0x83,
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
		} else if (code == kGetURL) {
			_links.push_back(text);
			_links.push_back(text.size() + 1 < size ? Common::String((const char *)&actions[pos + text.size() + 1], size - text.size() - 1).c_str() : "");
		} else if (!clip) {
			// The target does not exist
		} else if (code == kPlay || code == kStop) {
			setPlaying(clip, code == kPlay);
		} else if (code == kNextFrame || code == kPreviousFrame || code == kGoToFrame || code == kGoToLabel) {
			int frame = clip->frame + (code == kNextFrame ? 1 : -1);
			if (code == kGoToFrame)
				frame = size >= 2 ? READ_LE_UINT16(&actions[pos]) : clip->frame;
			else if (code == kGoToLabel)
				frame = _movie->findLabel(*clip->frames, text);
			setPlaying(clip, false);
			if (frame >= 0 || code != kGoToLabel)
				goToFrame(clip, frame);
		} else if (code == kStopSounds) {
			// shortcut: only those of this sprite, others are also silent in the original
			if (_sounds)
				_sounds->stop();
		} else if (code != kToggleQuality && code != kWaitForFrame) {
			_hasMissingActions = true;
		}
		pos += size;
	}
}

// Numbers between those of two shapes, ratio is a part of 65536
static uint32 mixColors(uint32 from, uint32 to, uint16 ratio) {
	uint32 color = 0;
	for (int shift = 24; shift >= 0; shift -= 8) {
		const int first = from >> shift & 0xff, second = to >> shift & 0xff;
		color = color << 8 | (first + multiplyFixed(second - first, ratio));
	}
	return color;
}

static Common::Point32 mixPoints(const Common::Point32 &from, const Common::Point32 &to, uint16 ratio) {
	return Common::Point32(from.x + multiplyFixed(to.x - from.x, ratio), from.y + multiplyFixed(to.y - from.y, ratio));
}

static double mixFactors(double from, double to, uint16 ratio) {
	return from + Transform::roundTo((to - from) * ratio / 65536);
}

static Common::SWFFillStyle mixFills(const Common::SWFFillStyle &from, const Common::SWFFillStyle &to, uint16 ratio) {
	Common::SWFFillStyle style = from;
	style.color = mixColors(from.color, to.color, ratio);
	for (uint i = 0; i < style.stops.size(); i++) {
		style.stops[i].ratio = from.stops[i].ratio + multiplyFixed(to.stops[i].ratio - from.stops[i].ratio, ratio);
		style.stops[i].color = mixColors(from.stops[i].color, to.stops[i].color, ratio);
	}
	if (style.isGradient()) {	// The original leaves bitmaps where they are
		const Common::SWFMatrix &a = from.matrix, &b = to.matrix;
		style.matrix.scaleX = mixFactors(a.scaleX, b.scaleX, ratio);
		style.matrix.scaleY = mixFactors(a.scaleY, b.scaleY, ratio);
		style.matrix.skewX = mixFactors(a.skewX, b.skewX, ratio);
		style.matrix.skewY = mixFactors(a.skewY, b.skewY, ratio);
		style.matrix.x = a.x + multiplyFixed(b.x - a.x, ratio);
		style.matrix.y = a.y + multiplyFixed(b.y - a.y, ratio);
	}
	return style;
}

uint Player::addFill(Raster &raster, const Common::SWFFillStyle &style, const Transform &transform, const ColorTransform &colors) {
	if (style.isGradient())
		return raster.addGradient(style, transform, colors);
	const Bitmap *bitmap = style.isBitmap() ? _movie->findBitmap(style.bitmapId) : nullptr;
	if (bitmap)
		return raster.addBitmap(*bitmap, style, transform, colors, _movie->_frames.size() == 1);	// Others have no time for it
	return raster.addColor(style.isBitmap() ? 0xffff0000 : colors.apply(style.color));	// The original shows missing ones in red
}

void Player::drawShape(Raster &raster, const Common::SWFShape &shape, const Common::SWFShape *endShape, uint16 ratio, const Transform &transform, const ColorTransform &colors, uint mask) {
	Common::Array<ShapeSegment> ends;
	for (uint i = 0; endShape && i < endShape->layers[0].paths.size(); i++) {
		const Common::SWFPath &path = endShape->layers[0].paths[i];
		Common::Point32 from = path.from;
		for (auto &edge : path.edges) {
			ends.push_back(transform.apply(makeSegment(from, edge.control, edge.to, !edge.isCurve)));
			from = edge.to;
		}
	}

	uint edges = 0;
	for (auto &layer : shape.layers) {
		Common::Array<uint> fills(1), lines(1);
		Common::Array<int> widths(1);
		for (uint i = 0; i < layer.fills.size(); i++)
			fills.push_back(mask ? mask : addFill(raster, endShape ? mixFills(layer.fills[i], endShape->layers[0].fills[i], ratio) : layer.fills[i], transform, colors));
		for (uint i = 0; i < layer.lines.size(); i++) {
			const Common::SWFLineStyle &from = layer.lines[i], &to = endShape ? endShape->layers[0].lines[i] : from;
			widths.push_back(transform.getThickness(from.width + multiplyFixed(to.width - from.width, ratio)));
			const bool isShown = !mask && (!endShape || widths.back());
			lines.push_back(isShown ? raster.addColor(colors.apply(mixColors(from.color, to.color, ratio))) : 0);
		}

		ShapeCurve stroke;
		uint strokeLine = 0;
		Common::Point32 strokeEnd;
		for (auto &path : layer.paths) {
			if (stroke.size() && (path.line != strokeLine || path.from != strokeEnd)) {
				raster.addStroke(stroke, widths[strokeLine], lines[strokeLine]);
				stroke.clear();
			}
			strokeLine = path.line < lines.size() ? path.line : 0;
			const uint fill0 = path.fill0 < fills.size() ? fills[path.fill0] : 0, fill1 = path.fill1 < fills.size() ? fills[path.fill1] : 0;
			Common::Point32 from = path.from;
			for (auto &edge : path.edges) {
				ShapeSegment segment = transform.apply(makeSegment(from, edge.control, edge.to, !edge.isCurve));
				if (edges < ends.size()) {
					const ShapeSegment &end = ends[edges++];
					segment = makeSegment(mixPoints(segment.from, end.from, ratio), mixPoints(segment.control, end.control, ratio),
						mixPoints(segment.to, end.to, ratio), segment.isLine && end.isLine);
				}
				if (fill0 || fill1)
					raster.addEdge(segment, fill0 ? fill0 : fill1, fill0 ? fill1 : 0);
				if (strokeLine && lines[strokeLine])
					stroke.push_back(segment);
				from = edge.to;
			}
			strokeEnd = from;
		}
		if (stroke.size())
			raster.addStroke(stroke, widths[strokeLine], lines[strokeLine]);
	}
}

void Player::drawText(Raster &raster, const Character &text, const Transform &transform, const ColorTransform &colors, uint mask) {
	Transform own = text.textMatrix;
	own.concat(transform);
	uint paint = mask;
	for (auto &run : text.runs) {
		if (run.hasNewColor && !mask)
			paint = raster.addColor(colors.apply(run.color));
		if (!run.font || !paint)
			continue;
		const double scale = (double)run.height / run.font->glyphHeight;
		Transform place(scale, 0, 0, scale);
		place.dx = run.place.x;
		place.dy = run.place.y;
		for (auto &glyph : run.glyphs) {
			Transform toPicture = place;
			toPicture.concat(own);
			place.dx += glyph.width;
			if (glyph.index >= run.font->glyphs.size())
				continue;
			for (auto &path : run.font->glyphs[glyph.index].layers[0].paths) {
				Common::Point32 from = path.from;
				for (auto &edge : path.edges) {
					if ((path.fill0 != 0) != (path.fill1 != 0))
						raster.addGlyphEdge(toPicture.apply(makeSegment(from, edge.control, edge.to, !edge.isCurve)), paint);
					from = edge.to;
				}
			}
		}
	}
}

void Player::drawCharacter(Raster &raster, const Character &character, uint16 ratio, const Transform &transform, const ColorTransform &colors, uint mask) {
	if (character.type == Character::kText)
		drawText(raster, character, transform, colors, mask);
	else if (character.canBeDrawn())
		drawShape(raster, character.shape, character.type == Character::kMorphShape ? &character.endShape : nullptr, ratio, transform, colors, mask);
}

void Player::drawClip(Raster &raster, const Clip &clip, Transform transform, ColorTransform colors) {
	Transform own = clip.matrix;
	own.concat(transform);
	colors.concat(clip.colors);
	if (clip.character)
		drawCharacter(raster, *clip.character, clip.ratio, own, colors, 0);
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
	// Sprites and buttons do not mask
	if (!child.character->canBeDrawn())
		return index;

	const uint outerMask = raster.getMask(), mask = raster.addMask();
	raster.setMask(mask);
	while (index < parent.children.size() && parent.children[index]->depth <= child.maskDepth)
		index = drawChild(raster, parent, index, transform, colors);
	raster.setMask(outerMask);
	Transform own = child.matrix;
	own.concat(transform);
	drawCharacter(raster, *child.character, child.ratio, own, colors, mask);
	return index;
}

// The last one which is hit covers the others. A clip on its way with a mask is only reached through that
bool Player::hitClip(Raster &raster, const Common::SharedPtr<Clip> &clip, Transform transform, int x, int y, bool isButton, Common::SharedPtr<Clip> &hit) {
	Transform own = clip->matrix;
	own.concat(transform);
	const ColorTransform colors;
	if (clip->character && !isButton) {
		drawCharacter(raster, *clip->character, clip->ratio, own, colors, 0);
		if (raster.takeHit(x, y))
			hit = clip;
	} else if (clip->character) {
		for (auto &part : clip->character->parts) {
			if (!(part.states & kButtonHitArea) || !part.placement.character)
				continue;
			Transform area = part.placement.matrix;
			area.concat(own);
			drawCharacter(raster, *part.placement.character, 0, area, colors, 0);
			if (raster.takeHit(x, y)) {
				hit = clip;
				break;
			}
		}
	}
	for (uint i = 0; i < clip->children.size();) {
		const Clip &child = *clip->children[i];
		if (!child.maskDepth) {
			hitClip(raster, clip->children[i++], own, x, y, isButton, hit);
			continue;
		}
		Transform mask = child.matrix;
		mask.concat(own);
		drawCharacter(raster, *child.character, child.ratio, mask, colors, 0);
		i++;
		if (!raster.takeHit(x, y))
			while (i < clip->children.size() && clip->children[i]->depth <= child.maskDepth)
				i++;
	}
	return hit;
}

Common::SharedPtr<Clip> Player::findButton(Raster &raster, const Transform &transform, int x, int y) {
	Common::SharedPtr<Clip> hit;
	hitClip(raster, _main, transform, x, y, true, hit);
	return hit;
}

bool Player::isHit(Raster &raster, const Transform &transform, int x, int y) {
	Common::SharedPtr<Clip> hit;
	hitClip(raster, _main, transform, x, y, false, hit);
	return hit;
}

void Player::draw(Raster &raster, const Transform &transform, const ColorTransform &colors) {
	drawClip(raster, *_main, transform, colors);
}

} // End of namespace Flash

} // End of namespace Director

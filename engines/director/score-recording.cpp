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

// Changing the score from Lingo, between beginRecording and endRecording (D5+)
//
// Recorded frames are collected separately and replace the frames which were passed
// meanwhile at the end. From the first recording on the score is played from _scoreCache.

#include "director/director.h"
#include "director/cast.h"
#include "director/channel.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"

namespace Director {

static bool isBlankFrame(const Frame &frame) {
	const MainChannels &main = frame._mainChannels;
	if (main.actionId.member || main.trans.member || main.transType != kTransNone || main.tempo ||
			main.sound1.member || main.sound2.member || !main.palette.paletteId.isNull())
		return false;

	for (auto &sprite : frame._sprites) {
		if (sprite->_castId.member || sprite->_spriteType != kInactiveSprite)
			return false;
	}
	return true;
}

bool Score::loadCachedFrame(int frameNum, bool loadCast) {
	if (frameNum < 1 || frameNum > (int)_scoreCache.size())
		return false;

	const bool isNext = frameNum == (int)_curFrameNumber + 1;
	setCurrentFrameData(new Frame(*_scoreCache[frameNum - 1]), frameNum);
	if (isNext && frameNum > 1) {
		// A rate which stays the same is no change, it does not end puppetTempo
		MainChannels &main = _currentFrame->_mainChannels;
		const int16 frameRate = main.getFrameRate(_version);
		if (frameRate && frameRate == _scoreCache[frameNum - 2]->_mainChannels.getFrameRate(_version))
			main.tempo = 0;
	}
	if (loadCast)
		setSpriteCasts();
	return true;
}

// Before D7 the sprites of puppetSprite stay as they are
void Score::updateChannels() {
	for (auto &sprite : _currentFrame->_sprites)
		sprite->_copyBackMask = static_cast<uint32>(kSCBNoMask);
	for (auto &channel : _channels) {
		if (_version >= kFileVer700)
			channel->_sprite->_puppet = false;
		channel->_sprite->_autoPuppet = 0;
	}
	updateSprites(kRenderModeNormal, true);
}

void Score::reloadFrame(int frameNum) {
	if (!loadCachedFrame(frameNum, true))
		loadEmptyFrame(frameNum);
	updateChannels();
}

// Shows a frame at once, without events and transitions
void Score::moveToFrame(int frameNum) {
	reloadFrame(frameNum);

	if (!_movie->_updateLock)
		_movie->getWindow()->render();
}

void Score::beginRecording() {
	if (_recording)
		return;

	_recording = _playFromCache = true;
	_recordStart = _curFrameNumber;
	_replacedFrames = 0;

	// Earlier changes by Lingo are not recorded
	if (_version >= kFileVer700)
		reloadFrame(_curFrameNumber);
}

void Score::recordFrame() {
	Frame *frame = new Frame(*_currentFrame);
	// See loadCachedFrame()
	if (frame->_sourceFrame && !frame->_mainChannels.tempo && _curFrameNumber <= _scoreCache.size())
		frame->_mainChannels.tempo = _scoreCache[_curFrameNumber - 1]->_mainChannels.tempo;

	for (uint i = 0; i < _channels.size() && i < frame->_sprites.size(); i++) {
		const CastMemberID oldScript = frame->_sprites[i]->_scriptId;
		Sprite *sprite = frame->_sprites[i];
		*sprite = *_channels[i]->_sprite;
		sprite->_puppet = false;
		sprite->_autoPuppet = 0;

		// D6+ runs the scripts of the behavior list
		if (sprite->_scriptId != oldScript) {
			sprite->_behaviors.clear();
			if (sprite->_scriptId.member) {
				BehaviorElement behavior;
				behavior.memberID = sprite->_scriptId;
				sprite->_behaviors.push_back(behavior);
			}
		}
	}

	_recordedFrames.push_back(frame);
}

void Score::updateRecordedFrame() {
	if (!_recording)
		return;

	recordFrame();
	_replacedFrames++;
	moveToFrame(_curFrameNumber + 1);
}

void Score::insertRecordedFrame() {
	if (!_recording)
		return;

	recordFrame();
	// A label of this frame moves too
	shiftLabels(getRecordedPosition() - 2, 1);
}

void Score::deleteRecordedFrame() {
	if (!_recording)
		return;

	const int position = getRecordedPosition();
	removeLabel(position);
	shiftLabels(position, -1);

	_replacedFrames++;
	moveToFrame(_curFrameNumber + 1);
}

void Score::clearRecordedFrame() {
	if (!_recording)
		return;

	_currentFrame->reset();
	updateChannels();
}

void Score::endRecording() {
	if (!_recording)
		return;

	const int lastFrame = _curFrameNumber;
	updateRecordedFrame();

	// The movie may have ended before the first recorded frame
	const uint start = _recordStart - 1;
	while (_scoreCache.size() < start)
		_scoreCache.push_back(new Frame(this, _currentFrame->_numChannels));

	const uint end = MIN<uint>(start + _replacedFrames, _scoreCache.size());
	Common::Array<Frame *> frames;
	for (uint i = 0; i < start; i++)
		frames.push_back(_scoreCache[i]);
	frames.push_back(_recordedFrames);
	for (uint i = start; i < end; i++)
		delete _scoreCache[i];
	for (uint i = end; i < _scoreCache.size(); i++)
		frames.push_back(_scoreCache[i]);
	_scoreCache = frames;
	_recordedFrames.clear();

	while (_scoreCache.size() > 1 && isBlankFrame(*_scoreCache.back())) {
		delete _scoreCache.back();
		_scoreCache.pop_back();
	}

	_numFrames = _scoreCache.size() + 1;
	for (auto &frame : _scoreCache) {
		for (int i = _maxChannelsUsed + 1; i < (int)frame->_sprites.size(); i++) {
			if (frame->_sprites[i]->_castId.member)
				_maxChannelsUsed = i;
		}
	}
	if (_version >= kFileVer600)
		updateSpriteSpans();

	moveToFrame(_version >= kFileVer700 ? _curFrameNumber : lastFrame);
	_recording = false;
}

void Score::setFrameScript(CastMemberID script) {
	MainChannels &main = _currentFrame->_mainChannels;
	main.actionId = script;
	main.scriptSpriteListIdx = 0;

	main.behaviors.clear();
	if (script.member) {
		BehaviorElement behavior;
		behavior.memberID = script;
		main.behaviors.push_back(behavior);
	}
}

bool Score::hasLabel(int frameNum) const {
	if (_labels)
		for (const auto &label : *_labels)
			if (label->number == frameNum)
				return true;
	return false;
}

void Score::removeLabel(int frameNum) {
	if (!_labels)
		return;

	for (auto it = _labels->begin(); it != _labels->end();) {
		if ((*it)->number == frameNum) {
			delete *it;
			it = _labels->erase(it);
		} else {
			it++;
		}
	}
}

// The first line is the name, the others are a comment
void Score::setLabel(int frameNum, const Common::String &text) {
	if (!_labels)
		_labels = new Common::SortedArray<Label *>(compareLabels);

	const size_t end = text.findFirstOf('\r');
	Common::String comment;
	if (end != Common::String::npos)
		comment = _movie->getCast()->encodeString(text.substr(end + 1));
	comment.replace('\r', '\n');

	removeLabel(frameNum);
	_labels->insert(new Label(text.substr(0, end), frameNum, comment));
}

Datum Score::getMarkerList() {
	Datum list;
	list.type = PARRAY;
	list.u.parr = new PArray;
	if (!_labels)
		return list;

	for (auto &label : *_labels) {
		Common::String text = label->name;
		if (!label->comment.empty()) {
			text += '\r' + _movie->getCast()->decodeString(label->comment).encode(Common::kUtf8);
			text.replace('\n', '\r');
		}
		list.u.parr->arr.push_back(PCell((int)label->number, text));
	}
	return list;
}

void Score::shiftLabels(int position, int offset) {
	if (!_labels)
		return;

	for (auto &label : *_labels) {
		if (label->number > position)
			label->number += offset;
	}
}

// Changes the behaviors of a sprite in all frames of its span
void Score::setSpriteBehaviors(int channelId, const Common::Array<BehaviorElement> &behaviors) {
	Channel *channel = _channels[channelId];
	channel->_sprite->_behaviors = behaviors;
	_currentFrame->_sprites[channelId]->_behaviors = behaviors;

	_playFromCache = true;
	const SpriteInfo &span = _currentFrame->_sprites[channelId]->_spriteInfo;
	for (int i = MAX(span.startFrame, 1); i <= span.endFrame && i <= (int)_scoreCache.size(); i++) {
		if (channelId < (int)_scoreCache[i - 1]->_sprites.size())
			_scoreCache[i - 1]->_sprites[channelId]->_behaviors = behaviors;
	}

	// The new behaviors start with the next visit of the sprite
	if (channel->_scriptInstanceList.isVoid() && channel->_startFrame > 0) {
		channel->_scriptInstanceList.type = ARRAY;
		channel->_scriptInstanceList.u.farr = new FArray;
	}
}

// A sprite of D6+ lasts as long as its entry in the sprite list, new ones as long as the channel is not empty
void Score::updateSpriteSpans() {
	for (uint channel = 0; channel < _currentFrame->_sprites.size(); channel++) {
		for (uint first = 0, last; first < _scoreCache.size(); first = last + 1) {
			const Sprite *sprite = _scoreCache[first]->_sprites[channel];
			for (last = first; last + 1 < _scoreCache.size(); last++) {
				const Sprite *next = _scoreCache[last + 1]->_sprites[channel];
				if (next->_spriteListIdx != sprite->_spriteListIdx || !next->_castId.member != !sprite->_castId.member)
					break;
			}
			for (uint i = first; i <= last; i++) {
				_scoreCache[i]->_sprites[channel]->_spriteInfo.startFrame = first + 1;
				_scoreCache[i]->_sprites[channel]->_spriteInfo.endFrame = last + 1;
			}
		}
	}

	for (uint first = 0, last; first < _scoreCache.size(); first = last + 1) {
		const MainChannels &main = _scoreCache[first]->_mainChannels;
		for (last = first; last + 1 < _scoreCache.size(); last++) {
			const MainChannels &next = _scoreCache[last + 1]->_mainChannels;
			if (next.scriptSpriteListIdx != main.scriptSpriteListIdx || next.actionId != main.actionId)
				break;
		}
		for (uint i = first; i <= last; i++) {
			_scoreCache[i]->_mainChannels.scriptSpriteInfo.startFrame = first + 1;
			_scoreCache[i]->_mainChannels.scriptSpriteInfo.endFrame = last + 1;
		}
	}
}

} // End of namespace Director

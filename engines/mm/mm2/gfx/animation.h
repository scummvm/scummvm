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

#ifndef MM_MM2_GFX_ANIMATION_H
#define MM_MM2_GFX_ANIMATION_H

#include "common/scummsys.h"
#include "mm/mm2/gfx/images.h"

namespace MM {
namespace MM2 {
namespace Gfx {

/**
 * Draws the frames selected by the animation player.
 */
class AnimationRenderer {
public:
	/**
	 * Allow destruction of a frame renderer through the playback interface.
	 */
	virtual ~AnimationRenderer() {}

	/**
	 * Draw the selected frame at the animation origin and report whether the renderer accepted it.
	 */
	virtual bool drawAnimationFrame(uint16 frame, uint16 x, uint16 y) = 0;
};

/**
 * Adds input and timing to a renderer for animations played to completion.
 */
class BlockingAnimationServices : public AnimationRenderer {
public:
	/**
	 * Wait one animation interval and pass any input back in key. Return false to abort playback.
	 */
	virtual bool waitAnimationTick(uint16 &key) = 0;
};

/**
 * Whether the caller should schedule another animation tick, finish or report malformed data.
 */
enum AnimationResult {
	kAnimationInvalid, ///< The sequence or a required frame could not be read.
	kAnimationWait,    ///< Keep the playback state and resume on a later tick.
	kAnimationDone     ///< No further frames are pending for this step.
};

/**
 * Keeps the position in an animation between successive calls from the view.
 */
class AnimationPlayback {
public:
	/**
	 * Run the resident sequence until a timed wait, completion or invalid command. Preserve the
	 * playback phase for the next call and pass input through key.
	 */
	AnimationResult advance(byte *resident, uint size, uint16 &key, AnimationRenderer &renderer);

	/**
	 * Return whether playback has advanced beyond its initial phase.
	 */
	bool isWaiting() const { return _phase != kStart; }

private:
	/**
	 * Point at which the animation player resumes after a timed wait.
	 */
	enum Phase {
		kStart,          ///< Initialize the playback state.
		kInitialDelay,   ///< Count down the delay before selecting a sequence.
		kSelectSequence, ///< Locate the sequence in the resident animation data.
		kDrawFrame,      ///< Read and render the next frame.
		kFrameDelay,     ///< Count down the delay encoded after the frame.
		kFinishSequence, ///< Decide whether playback ends or repeats.
		kSequenceDelay   ///< Wait between repetitions.
	};
	Phase _phase = kStart;   ///< Operation to resume after the next animation wait.
	uint16 _frameCursor = 0; ///< Resident byte offset of the next frame or timing operand.
};

/**
 * Return whether execution is inside a blocking animation step, including nested waits.
 */
bool isAnimationActive();

/**
 * Return the cumulative number of random sequence selections for replay diagnostics.
 */
uint32 getAnimationRandomDraws();

/**
 * Run the sequence through its timed waits, updating key at each interval. Return false on
 * invalid playback or a failed wait.
 */
bool processPlayAnimationStep(byte *resident, uint residentSize, uint16 &ax, BlockingAnimationServices &services);

/**
 * Install frame metadata, picture-specific overrides and initial cursor state in resident
 * memory. Reject an empty animation or short buffer.
 */
bool applyMonsterAnimation(const MonsterAnimationResource &animation, byte *resident, uint residentSize);

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif

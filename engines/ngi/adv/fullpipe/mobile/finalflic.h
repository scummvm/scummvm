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

#ifndef NGI_FULLPIPE_FINALFLIC_H
#define NGI_FULLPIPE_FINALFLIC_H

#include "common/scummsys.h"

namespace NGI {

namespace Fullpipe {

/** CFinalFlic (0x10 bytes, CSingleton): a fade of the finale; nothing creates it, so no owner */
class FinalFlic {
public:
	/** CFinalFlic::CFinalFlic (198368) */
	FinalFlic();

	/** CFinalFlic::OnRender (198394): the alpha goes up or down by 10 per call */
	void onRender();
	/** CFinalFlic::OnUpdate (198408): after the fade out the titles replace the scene */
	void onUpdate(uint32 elapsed);
	/** CFinalFlic::StopFinal (198438): back to the first scene of the finale */
	void stopFinal();

	enum Flags { kFadeIn = 1, kFadeOut = 2 };

	bool _playing = false; // +6
	int _flags = 0; // +8
	int _alpha = 255; // +12
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_FINALFLIC_H

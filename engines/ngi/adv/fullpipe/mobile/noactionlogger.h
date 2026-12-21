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

#ifndef NGI_FULLPIPE_NOACTIONLOGGER_H
#define NGI_FULLPIPE_NOACTIONLOGGER_H

#include "common/scummsys.h"

namespace NGI {

namespace Fullpipe {

/** CNoActionLogger: after a minute without player action it offers a hint */
class NoActionLogger {
public:
	/** CNoActionLogger::CNoActionLogger */
	NoActionLogger();
	/** CNoActionLogger::~CNoActionLogger */
	~NoActionLogger();

	/** CNoActionLogger::OnUpdate: offers the hint after 60 seconds without action */
	void onUpdate(uint32 elapsed);
	/** CNoActionLogger::ShowHintOffer */
	void showHintOffer();

	uint32 _time = 0; // +8: the milliseconds without action
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_NOACTIONLOGGER_H

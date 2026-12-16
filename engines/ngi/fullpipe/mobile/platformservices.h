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

#ifndef NGI_FULLPIPE_PLATFORMSERVICES_H
#define NGI_FULLPIPE_PLATFORMSERVICES_H

namespace NGI {

namespace Fullpipe {

/** A polled platform service (PP_FB_isConnected ...): none exists, the answer is false */
bool platformQuery(const char *name);
/** PP_GetSystemMetrics(3): the screen DPI; none here, 132 is the default of CFPController */
int platformScreenDpi();
/** A platform feature behind a button (achievements, links, store): "Not implemented" */
void showNotImplemented(const char *feature);

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_PLATFORMSERVICES_H

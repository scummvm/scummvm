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

#ifndef DIRECTOR_LINGO_XLIBS_R_REDEYESOUND_H
#define DIRECTOR_LINGO_XLIBS_R_REDEYESOUND_H

namespace Director {

class RedEyeSoundXObject : public Object<RedEyeSoundXObject> {
public:
	RedEyeSoundXObject(ObjectType objType);
};

namespace RedEyeSoundXObj {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_dispose(int nargs);
void m_getError(int nargs);
void m_getInfo(int nargs);
void m_status(int nargs);
void m_checkInputDevice(int nargs);
void m_setSoundFile(int nargs);
void m_clearSoundFile(int nargs);
void m_play(int nargs);
void m_record(int nargs);
void m_stop(int nargs);
void m_pause(int nargs);
void m_resume(int nargs);
void m_isASound(int nargs);
void m_deleteSound(int nargs);
void m_setStartTime(int nargs);
void m_setEndTime(int nargs);
void m_clearStartEnd(int nargs);
void m_setSampleRate(int nargs);
void m_setSampleDepth(int nargs);
void m_setCompression(int nargs);
void m_getInputLevel(int nargs);
void m_freeRecordingTime(int nargs);

} // End of namespace RedEyeSoundXObj

} // End of namespace Director

#endif

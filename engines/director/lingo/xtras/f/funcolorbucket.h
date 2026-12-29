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

#ifndef DIRECTOR_LINGO_XTRAS_F_FUNCOLORBUCKET_H
#define DIRECTOR_LINGO_XTRAS_F_FUNCOLORBUCKET_H

namespace Director {

class ImageObject;

class FunColorBucketXtraObject : public Object<FunColorBucketXtraObject> {
public:
	FunColorBucketXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace FunColorBucketXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

// For the other Xtras which take pictures of the stage. The rectangle is left, top, right and bottom,
// what is outside of the stage is black. Returns a null pointer for impossible sizes.
ImageObject *grabStage(const int *rect, int width, int height);
bool writePicture(const Common::String &path, const ImageObject &image);
// Replaces the member
bool putPicture(const CastMemberID &id, const ImageObject &image);

void m_fbiPaintBucket(int nargs);
void m_fbiScreenGrab(int nargs);
void m_fbiScreenGrabCast(int nargs);

} // End of namespace FunColorBucketXtra

} // End of namespace Director

#endif

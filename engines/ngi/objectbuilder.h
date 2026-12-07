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

#ifndef NGI_OBJECTBUILDER_H
#define NGI_OBJECTBUILDER_H

namespace NGI {

class Scene;
class XmlNode;

/** IObjectBuilder (112E84): makes the objects of a scene from its XML, CleanXml resets them */
class ObjectBuilder {
public:
	/** IObjectBuilder::IObjectBuilder (112F5C) */
	explicit ObjectBuilder(Scene *scene) : _scene(scene) {}
	virtual ~ObjectBuilder() {}

	/** IObjectBuilder::CreateBaseObjects (112F7C): PICTURE, ANI, SELECTION, MOVEANI, MOVELINEANI,
	 * GRIDOBJECT, PHYSOBJ and PHYSGROUND of the SCENE node, in the order of the file */
	void createBaseObjects(const XmlNode &node);

	/** IObjectBuilder::CreateObjects (vtable slot 2): the objects of the game, none here */
	virtual void createObjects(const XmlNode &node) {}

	/** IObjectBuilder::CleanXml (vtable slot 3): nothing; the node is the SCENE node of the design */
	virtual void cleanXml(const XmlNode &node) {}

protected:
	Scene *_scene; // +4
};

} // End of namespace NGI

#endif // NGI_OBJECTBUILDER_H

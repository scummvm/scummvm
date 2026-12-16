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

#include "ngi/ngi.h"
#include "ngi/objectbuilder.h"
#include "ngi/physics.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/xmlnode.h"

namespace NGI {

// IObjectBuilder::CreateBaseObjects (112F7C)
void ObjectBuilder::createBaseObjects(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		const Common::String &name = child.name();

		if (name == "PICTURE") {
			_scene->addGameObject(_scene->createPicture(child));
		} else if (name == "GRIDOBJECT") {
			_scene->addGameObject(_scene->createGrid(child));
		} else if (name == "SELECTION") {
			_scene->addGameObject(_scene->createSelection(child));
		} else if (name == "ANI" || name == "MOVEANI" || name == "MOVELINEANI") {
			AniObject *ani = _scene->createAni(name);
			ani->init(child);
			_scene->addGameObject(ani);
		} else if (name == "PHYSOBJ" || name == "PHYSGROUND") {
			// the original adds the object to a listener that does not exist yet and crashes
			if (_scene->_physListener)
				_scene->_physListener->createObject(child);
			else
				warning("<%s> of the scene without <PHYSICS> before it", name.c_str());
		}
	}
}

} // End of namespace NGI

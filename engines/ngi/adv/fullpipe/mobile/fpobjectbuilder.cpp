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
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/xmlnode.h"
#include "ngi/adv/fullpipe/mobile/fpcontroller.h"
#include "ngi/adv/fullpipe/mobile/fpobjectbuilder.h"

namespace NGI {

namespace Fullpipe {

// CFPObjectBuilder::CreateObjects (1495D4)
void FPObjectBuilder::createObjects(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];

		if (child.name() == "OLDANI") {
			AniObject *ani = _scene->createAni(child.name());
			ani->init(child);
			_scene->addGameObject(ani);
		} else if (child.name() == "MCTL_COMPOUND") {
			// the controller of the scene (CScene +48) is the CFPController that made this builder;
			// the test scenes of loadSceneXmlFile have none
			if (_scene->_controller)
				static_cast<FPController *>(_scene->_controller.get())->initMctl(child);
			else
				_scene->createMctl(child);
		}
	}
}

// CFPObjectBuilder::CleanXml (149688)
void FPObjectBuilder::cleanXml(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "OLDANI")
			continue;

		const int id = g_ngi->_gameProject->_objectIds.find(node[i].attrStr("id", ""));
		AniObject *ani = _scene->findAniObjectById(id, node[i].attrInt("copy", 0));
		// the original does not look whether the object is there
		if (ani)
			ani->setXmlData(node[i]);
	}
}

} // End of namespace Fullpipe

} // End of namespace NGI

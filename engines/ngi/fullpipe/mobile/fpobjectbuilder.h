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

#ifndef NGI_FULLPIPE_FPOBJECTBUILDER_H
#define NGI_FULLPIPE_FPOBJECTBUILDER_H

#include "ngi/objectbuilder.h"

namespace NGI {

namespace Fullpipe {

/** CFPObjectBuilder (149140): the OLDANI objects and the motion controller of the scene */
class FPObjectBuilder : public ObjectBuilder {
public:
	/** CFPObjectBuilder::CFPObjectBuilder (149140) */
	explicit FPObjectBuilder(Scene *scene) : ObjectBuilder(scene) {}

	/** CFPObjectBuilder::CreateObjects (1495D4): OLDANI and MCTL_COMPOUND, after the base objects */
	void createObjects(const XmlNode &node) override;

	/** CFPObjectBuilder::CleanXml (149688): the OLDANI nodes put their objects back */
	void cleanXml(const XmlNode &node) override;
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_FPOBJECTBUILDER_H

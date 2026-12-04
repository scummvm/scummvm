/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/GK3/Animation/GAS.h"

#include "common/str.h"
#include "common/array.h"
#include "common/hashmap.h"
#include "common/memstream.h"
#include "common/tokenizer.h"

#include "gk3/GK3/Animation/Animation.h"
#include "gk3/GK3/Animation/Animator.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/IO/StreamUtil.h"
#include "gk3/GK3/Animation/GasNodes.h"
#include "gk3/Engine/Localizer.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

TYPEINFO_INIT(GAS, Asset, GENERATE_TYPE_ID) {
}

GAS::~GAS() {
	for (auto &node : mNodes) {
		delete node;
	}
}

void GAS::Load(AssetData &data) {
	Common::MemoryReadStream textStream(data.bytes.get(), data.length);

	// Store any created "ONEOF" node, since they are generated over several lines.
	OneOfGasNode *oneOfNode = nullptr;

	// Track what indexes labels are at for creating "goto" and "if" nodes.
	Common::HashMap<Common::String, int> labelToIndexMap;

	// Remember goto and if nodes that need to be hooked up at the end.
	// Because you can have a goto or if BEFORE the label declaration, we must do these at the end.
	Common::Array<Common::Pair<Common::String, GotoGasNode *>> gotoNodePairs;
	Common::Array<Common::Pair<Common::String, IfGasNode *>> ifNodePairs;
	Common::Array<Common::Pair<Common::String, WhenNearGasNode *>> whenNoLongerNearNodePairs;

	// Read in the GAS file contents one line at a time.
	Common::String line;
	while (ReadTextLine(textStream, line)) {
		StringUtil::SanitizeLine(line);

		// Ignore commented out lines (// format)
		if (line.hasPrefix("//")) {
			continue;
		}

		// Split line into tokens based on spaces, commas, and parenthesis.
		Common::StringTokenizer tokenizer(line, " ,()");

		// Blank line? Just move to the next line.
		if (tokenizer.empty()) {
			continue;
		}

		// The first word will be the main command.
		Common::String command = tokenizer.nextToken();

		// We keep adding to the same "one of" node as long as they are appearing in a row.
		// But as soon as we reach a line that isn't a "ONEOF" line, we no longer want to add to that one anymore.
		if (oneOfNode != nullptr && !command.equalsIgnoreCase("ONEOF")) {
			oneOfNode = nullptr;
		}

		// Parse remains of the line based on what the command is.
		if (command.equalsIgnoreCase("ANIM")) {
			// The next token (anim name) is mandatory.
			if (tokenizer.empty()) {
				LOG_WARNING("Missing anim name in GAS file %s!", mName.c_str());
				continue;
			}

			// Read in the required field (anim name).
			AnimGasNode *node = new AnimGasNode();
			node->animation = gAssetManager->LoadAsset<Animation>(tokenizer.nextToken(), GetScope());

			// Read in optional fields.
			if (!tokenizer.empty()) {
				node->moving = StringUtil::ToBool(tokenizer.nextToken());
			}
			if (!tokenizer.empty()) {
				node->random = StringUtil::ToInt(tokenizer.nextToken());
			}

			// Push onto node list.
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("ONEOF")) {
			// The next token (anim name) is mandatory.
			if (tokenizer.empty()) {
				LOG_WARNING("Missing anim name in GAS file %s!", mName.c_str());
				continue;
			}

			// If no "ONEOF" node is created (aka this is the first one), create it and push it onto the list.
			if (oneOfNode == nullptr) {
				oneOfNode = new OneOfGasNode();
				mNodes.push_back(oneOfNode);
			}

			// Read in the required field (anim name).
			AnimGasNode *node = new AnimGasNode();
			node->animation = gAssetManager->LoadAsset<Animation>(tokenizer.nextToken(), GetScope());

			// Read in optional fields.
			if (!tokenizer.empty()) {
				node->moving = StringUtil::ToBool(tokenizer.nextToken());
			}
			if (!tokenizer.empty()) {
				node->random = StringUtil::ToInt(tokenizer.nextToken());
			}

			// Instead of pushing onto main node list, we push onto the one of's vector.
			oneOfNode->animNodes.push_back(node);
		} else if (command.equalsIgnoreCase("WAIT")) {
			// The next token (min seconds to wait) is mandatory.
			if (tokenizer.empty()) {
				LOG_WARNING("Missing min wait time in GAS file %s!", mName.c_str());
				continue;
			}

			// Read in min wait time.
			WaitGasNode *node = new WaitGasNode();
			node->minWaitTimeSeconds = StringUtil::ToFloat(tokenizer.nextToken());

			// Optional token (max wait time).
			if (!tokenizer.empty()) {
				node->maxWaitTimeSeconds = StringUtil::ToFloat(tokenizer.nextToken());
				node->maxWaitTimeSeconds = MAX(node->minWaitTimeSeconds, node->maxWaitTimeSeconds);
			} else {
				node->maxWaitTimeSeconds = node->minWaitTimeSeconds;
			}

			// Optional token (random chance).
			// There's at least one spot where the GAS data has an errant extra field (WAIT 2, 5, FALSE, 40).
			// So, we really want to just read the LAST token here.
			if (!tokenizer.empty()) {
				Common::String lastToken;
				while (!tokenizer.empty()) {
					lastToken = tokenizer.nextToken();
				}
				node->random = StringUtil::ToInt(lastToken);
			}

			// Push onto list.
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("LABEL")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing label name in GAS file %s!", mName.c_str());
				continue;
			}

			// Note that this label points to the next node added to the vector.
			// At the end of parsing, we'll hook up any GOTO or IF nodes.
			labelToIndexMap[tokenizer.nextToken()] = mNodes.size();
		} else if (command.equalsIgnoreCase("GOTO")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing label name in GAS file %s!", mName.c_str());
				continue;
			}

			// Create node.
			GotoGasNode *node = new GotoGasNode();
			mNodes.push_back(node);

			// Remember that we need to come back and hook up the label index later.
			gotoNodePairs.push_back(Common::Pair<Common::String, GotoGasNode *>(tokenizer.nextToken(), node));
		} else if (command.equalsIgnoreCase("LOOP")) {
			// LOOP loops back to top of file.
			// So...that's really just a "goto" with index of zero!
			GotoGasNode *node = new GotoGasNode();
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("SET")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing SET var name in GAS file %s!", mName.c_str());
				continue;
			}
			Common::String varName = tokenizer.nextToken();

			if (tokenizer.empty()) {
				LOG_WARNING("Missing SET var value in GAS file %s!", mName.c_str());
				continue;
			}
			int varValue = StringUtil::ToInt(tokenizer.nextToken());

			// Create node. Note that GAS system says var names can only be a single char.
			SetGasNode *node = new SetGasNode();
			node->varName = varName.c_str()[0];
			node->value = varValue;
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("INC")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing INC var name in GAS file %s!", mName.c_str());
				continue;
			}
			Common::String varName = tokenizer.nextToken();

			// Create node.
			IncGasNode *node = new IncGasNode();
			node->varName = varName.c_str()[0];
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("DEC")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing DEC var name in GAS file %s!", mName.c_str());
				continue;
			}
			Common::String varName = tokenizer.nextToken();

			// Create node.
			DecGasNode *node = new DecGasNode();
			node->varName = varName.c_str()[0];
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("IF")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing IF var name in GAS file %s!", mName.c_str());
				continue;
			}
			Common::String varName = tokenizer.nextToken();

			if (tokenizer.empty()) {
				LOG_WARNING("Missing IF comparison operator in GAS file %s!", mName.c_str());
				continue;
			}
			Common::String opString = tokenizer.nextToken();

			if (tokenizer.empty()) {
				LOG_WARNING("Missing IF var value in GAS file %s!", mName.c_str());
				continue;
			}
			int value = StringUtil::ToInt(tokenizer.nextToken());

			if (tokenizer.empty()) {
				LOG_WARNING("Missing IF label name in GAS file %s!", mName.c_str());
				continue;
			}
			Common::String label = tokenizer.nextToken();

			// Make sure the operator is valid.
			IfGasNode::Operation operation;
			if (opString.c_str()[0] == '=') {
				operation = IfGasNode::Operation::Equals;
			} else if (opString.c_str()[0] == '<') {
				operation = IfGasNode::Operation::LessThan;
			} else if (opString.c_str()[0] == '>') {
				operation = IfGasNode::Operation::GreaterThan;
			} else {
				LOG_WARNING("Invalid IF operation in GAS file %s!", mName.c_str());
				continue;
			}

			// Create the node.
			IfGasNode *node = new IfGasNode();
			node->varName = varName.c_str()[0];
			node->operation = operation;
			node->value = value;
			mNodes.push_back(node);

			// Remember that we need to come back and hook up the label index later.
			ifNodePairs.push_back(Common::Pair<Common::String, IfGasNode *>(label, node));
		} else if (command.equalsIgnoreCase("WALKTO")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing WALKTO position in GAS file %s!", mName.c_str());
				continue;
			}
			Common::String position = tokenizer.nextToken();

			// The position can be either the name of a position (from SIF file) or an X/Y/Z position.
			// If more tokens are present, this is an X/Y/Z position.
			WalkToGasNode *node = nullptr;
			if (!tokenizer.empty()) {
				float x = StringUtil::ToFloat(position);
				if (tokenizer.empty()) {
					LOG_WARNING("Missing WALKTO XYZ position in GAS file %s!", mName.c_str());
					continue;
				}
				float y = StringUtil::ToFloat(tokenizer.nextToken());
				if (tokenizer.empty()) {
					LOG_WARNING("Missing WALKTO XYZ position in GAS file %s!", mName.c_str());
					continue;
				}
				float z = StringUtil::ToFloat(tokenizer.nextToken());

				node = new WalkToGasNode();
				node->position = Math::Vector3d(x, y, z);
			} else {
				node = new WalkToGasNode();
				node->positionName = position;
			}
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("CHOOSEWALK")) {
			ChooseWalkGasNode *node = new ChooseWalkGasNode();
			while (!tokenizer.empty()) {
				node->positionNames.push_back(tokenizer.nextToken());
			}
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("USE") ||
				   command.equalsIgnoreCase("USES") || // SOME scripts have USES instead of USE - what the heck
				   command.equalsIgnoreCase("USETALK")) {
			bool isUseTalk = command.size() > 4;
			if (tokenizer.empty()) {
				LOG_WARNING("Incomplete USE statement in GAS file %s!", mName.c_str());
				continue;
			}

			Common::String subcommand = tokenizer.nextToken();
			if (subcommand.equalsIgnoreCase("IPOS")) {
				if (tokenizer.empty()) {
					LOG_WARNING("Missing USE IPOS position in GAS file %s!", mName.c_str());
					continue;
				}

				UseIPosGasNode *node = new UseIPosGasNode();
				node->positionName = tokenizer.nextToken();
				node->forTalk = isUseTalk;
				if (!tokenizer.empty()) {
					node->animation = gAssetManager->LoadAsset<Animation>(tokenizer.nextToken(), GetScope());
				}
				mNodes.push_back(node);
			} else if (subcommand.equalsIgnoreCase("CLEANUP")) {
				if (tokenizer.empty()) {
					LOG_WARNING("Missing USE CLEANUP animation name in GAS file %s!", mName.c_str());
					continue;
				}
				Common::String animNeedingCleanupName = tokenizer.nextToken();

				if (tokenizer.empty()) {
					LOG_WARNING("Missing USE CLEANUP animation name in GAS file %s!", mName.c_str());
					continue;
				}
				Common::String animDoingCleanupName = tokenizer.nextToken();

				// TODO: I'm not sure if nodes are actually needed for defining cleanups like this...
				// TODO: Mayyybe the cleanup mappings could just be defined in the GAS asset as static data.
				// TODO: But I'm not sure yet whether autoscripts expect this mapping to dynamically update as the script plays or not...
				UseCleanupGasNode *node = new UseCleanupGasNode();
				node->animationNeedingCleanup = gAssetManager->LoadAsset<Animation>(animNeedingCleanupName, GetScope());
				node->animationDoingCleanup = gAssetManager->LoadAsset<Animation>(animDoingCleanupName, GetScope());
				node->forTalk = isUseTalk;
				mNodes.push_back(node);
			} else if (subcommand.equalsIgnoreCase("NEWIDLE")) {
				if (tokenizer.empty()) {
					LOG_WARNING("Missing USE NEWIDLE autoscript name in GAS file %s!", mName.c_str());
					continue;
				}

				UseNewIdleGasNode *node = new UseNewIdleGasNode();
				node->newGas = gAssetManager->LoadAsset<GAS>(tokenizer.nextToken(), GetScope());
				node->forTalk = isUseTalk;
				mNodes.push_back(node);
			} else if (subcommand.equalsIgnoreCase("CLEARFLAG")) {
				if (tokenizer.empty()) {
					LOG_WARNING("Missing USE CLEARFLAG flag name in GAS file %s!", mName.c_str());
					continue;
				}

				UseClearFlagGasNode *node = new UseClearFlagGasNode();
				node->clearFlag = tokenizer.nextToken();
				node->forTalk = isUseTalk;
				mNodes.push_back(node);
			}
		} else if (command.equalsIgnoreCase("NEWIDLE")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing NEWIDLE autoscript name in GAS file %s!", mName.c_str());
				continue;
			}

			NewIdleGasNode *node = new NewIdleGasNode();
			node->newGas = gAssetManager->LoadAsset<GAS>(tokenizer.nextToken(), GetScope());
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("WHENNEAR") ||
				   command.equalsIgnoreCase("WHENNOLONGERNEAR")) {
			// Get required parameters.
			if (tokenizer.empty()) {
				LOG_WARNING("Missing WHENNEAR/WHENNOLONGERNEAR noun in GAS file %s!", mName.c_str());
				continue;
			}
			Common::String noun = tokenizer.nextToken();

			if (tokenizer.empty()) {
				LOG_WARNING("Missing WHENNEAR/WHENNOLONGERNEAR distance in GAS file %s!", mName.c_str());
				continue;
			}
			float distance = StringUtil::ToFloat(tokenizer.nextToken());

			if (tokenizer.empty()) {
				LOG_WARNING("Missing WHENNEAR/WHENNOLONGERNEAR label in GAS file %s!", mName.c_str());
				continue;
			}
			Common::String label = tokenizer.nextToken();

			// The last parameter (the other noun to measure distance from) is optional.
			// If not specified, distance is from GAS actor to noun.
			Common::String otherNoun;
			if (!tokenizer.empty()) {
				otherNoun = tokenizer.nextToken();
			}

			WhenNearGasNode *node = new WhenNearGasNode();
			node->notNear = command.size() > 8; // if command is WHENNOLONGERNEAR...
			node->noun = noun;
			node->distance = distance;
			node->otherNoun = otherNoun;
			mNodes.push_back(node);

			// Remember that we need to come back and hook up the label index later.
			whenNoLongerNearNodePairs.push_back(Common::Pair<Common::String, WhenNearGasNode *>(label, node));
		} else if (command.equalsIgnoreCase("DLG")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing DLG yak in GAS file %s!", mName.c_str());
				continue;
			}

			// Attempt to load YAK using current language.
			Common::String yakName = tokenizer.nextToken();
			Animation *yakAnimation = Localizer::LoadLocalizedAsset<Animation>(yakName, GetScope(), "yak");
			if (yakAnimation == nullptr) {
				LOG_WARNING("Invalid yak %s specified in GAS DLG (%s)", yakName.c_str(), GetName().c_str());
				continue;
			}

			DialogueGasNode *node = new DialogueGasNode();
			node->yakAnimation = yakAnimation;
			mNodes.push_back(node);
		} else if (command.equalsIgnoreCase("LOCATION")) {
			if (tokenizer.empty()) {
				LOG_WARNING("Missing LOCATION location in GAS file %s!", mName.c_str());
				continue;
			}

			LocationGasNode *node = new LocationGasNode();
			node->location = tokenizer.nextToken();
			mNodes.push_back(node);
		} else {
			LOG_WARNING("Unrecognized GAS command %s in GAS file %s!", line.c_str(), mName.c_str());
		}
	}

	// OK, we read in all the nodes! We know all the labels, gotos, etc.
	// Lets now hook up where gotos are going to!
	for (auto &pair : gotoNodePairs) {
		auto it = labelToIndexMap.find(pair.first);
		if (it != labelToIndexMap.end()) {
			pair.second->index = it->_value;
		}
	}
	for (auto &pair : ifNodePairs) {
		auto it = labelToIndexMap.find(pair.first);
		if (it != labelToIndexMap.end()) {
			pair.second->index = it->_value;
		}
	}
	for (auto &pair : whenNoLongerNearNodePairs) {
		auto it = labelToIndexMap.find(pair.first);
		if (it != labelToIndexMap.end()) {
			pair.second->index = it->_value;
		}
	}
}

} // namespace GK3

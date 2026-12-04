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

#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>

#include "gk3/GK3/Animation/Animation.h"
#include "gk3/GK3/Animation/Animator.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/Animation/GasNodes.h"
#include "gk3/Engine/Localizer.h"
#include "mstream.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "StringTokenizer.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "TextReader.h"

namespace GK3 {

TYPEINFO_INIT(GAS, Asset, GENERATE_TYPE_ID)
{

}

GAS::~GAS()
{
    for(auto& node : mNodes)
    {
        delete node;
    }
}

void GAS::Load(AssetData& data)
{
    TextReader textReader(data.bytes.get(), data.length);

    // Store any created "ONEOF" node, since they are generated over several lines.
    OneOfGasNode* oneOfNode = nullptr;

    // Track what indexes labels are at for creating "goto" and "if" nodes.
    std::unordered_map<std::string, int> labelToIndexMap;

    // Remember goto and if nodes that need to be hooked up at the end.
    // Because you can have a goto or if BEFORE the label declaration, we must do these at the end.
    std::vector<std::pair<std::string, GotoGasNode*>> gotoNodePairs;
    std::vector<std::pair<std::string, IfGasNode*>> ifNodePairs;
    std::vector<std::pair<std::string, WhenNearGasNode*>> whenNoLongerNearNodePairs;

    // Read in the GAS file contents one line at a time.
    std::string line;
    while(textReader.ReadLine(line))
    {
        StringUtil::SanitizeLine(line);

        // Ignore commented out lines (// format)
        if(line[0] == '/' && line[1] == '/') { continue; }

        // Split line into tokens based on spaces, commas, and parenthesis.
        StringTokenizer tokenizer(line, { ' ', ',', '(', ')' });

        // Blank line? Just move to the next line.
        if(!tokenizer.HasNext()) { continue; }

        // The first word will be the main command.
        std::string command = tokenizer.GetNext();

        // We keep adding to the same "one of" node as long as they are appearing in a row.
        // But as soon as we reach a line that isn't a "ONEOF" line, we no longer want to add to that one anymore.
        if(oneOfNode != nullptr && !StringUtil::EqualsIgnoreCase(command, "ONEOF"))
        {
            oneOfNode = nullptr;
        }

        // Parse remains of the line based on what the command is.
        if(StringUtil::EqualsIgnoreCase(command, "ANIM"))
        {
            // The next token (anim name) is mandatory.
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing anim name in GAS file %s!", mName.c_str());
                continue;
            }

            // Read in the required field (anim name).
            AnimGasNode* node = new AnimGasNode();
            node->animation = gAssetManager.LoadAsset<Animation>(tokenizer.GetNext(), GetScope());

            // Read in optional fields.
            if(tokenizer.HasNext())
            {
                node->moving = StringUtil::ToBool(tokenizer.GetNext());
            }
            if(tokenizer.HasNext())
            {
                node->random = StringUtil::ToInt(tokenizer.GetNext());
            }

            // Push onto node list.
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "ONEOF"))
        {
            // The next token (anim name) is mandatory.
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing anim name in GAS file %s!", mName.c_str());
                continue;
            }

            // If no "ONEOF" node is created (aka this is the first one), create it and push it onto the list.
            if(oneOfNode == nullptr)
            {
                oneOfNode = new OneOfGasNode();
                mNodes.push_back(oneOfNode);
            }

            // Read in the required field (anim name).
            AnimGasNode* node = new AnimGasNode();
            node->animation = gAssetManager.LoadAsset<Animation>(tokenizer.GetNext(), GetScope());

            // Read in optional fields.
            if(tokenizer.HasNext())
            {
                node->moving = StringUtil::ToBool(tokenizer.GetNext());
            }
            if(tokenizer.HasNext())
            {
                node->random = StringUtil::ToInt(tokenizer.GetNext());
            }

            // Instead of pushing onto main node list, we push onto the one of's vector.
            oneOfNode->animNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "WAIT"))
        {
            // The next token (min seconds to wait) is mandatory.
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing min wait time in GAS file %s!", mName.c_str());
                continue;
            }

            // Read in min wait time.
            WaitGasNode* node = new WaitGasNode();
            node->minWaitTimeSeconds = StringUtil::ToFloat(tokenizer.GetNext());

            // Optional token (max wait time).
            if(tokenizer.HasNext())
            {
                node->maxWaitTimeSeconds = StringUtil::ToFloat(tokenizer.GetNext());
                node->maxWaitTimeSeconds = Math::Max(node->minWaitTimeSeconds, node->maxWaitTimeSeconds);
            }
            else
            {
                node->maxWaitTimeSeconds = node->minWaitTimeSeconds;
            }

            // Optional token (random chance).
            // There's at least one spot where the GAS data has an errant extra field (WAIT 2, 5, FALSE, 40).
            // So, we really want to just read the LAST token here.
            if(tokenizer.HasNext())
            {
                tokenizer.SetIndex(tokenizer.GetTokenCount() - 1);
                assert(tokenizer.HasNext());
                node->random = StringUtil::ToInt(tokenizer.GetNext());
            }

            // Push onto list.
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "LABEL"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing label name in GAS file %s!", mName.c_str());
                continue;
            }

            // Note that this label points to the next node added to the vector.
            // At the end of parsing, we'll hook up any GOTO or IF nodes.
            labelToIndexMap[tokenizer.GetNext()] = mNodes.size();
        }
        else if(StringUtil::EqualsIgnoreCase(command, "GOTO"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing label name in GAS file %s!", mName.c_str());
                continue;
            }

            // Create node.
            GotoGasNode* node = new GotoGasNode();
            mNodes.push_back(node);

            // Remember that we need to come back and hook up the label index later.
            gotoNodePairs.push_back(std::make_pair(tokenizer.GetNext(), node));
        }
        else if(StringUtil::EqualsIgnoreCase(command, "LOOP"))
        {
            // LOOP loops back to top of file.
            // So...that's really just a "goto" with index of zero!
            GotoGasNode* node = new GotoGasNode();
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "SET"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing SET var name in GAS file %s!", mName.c_str());
                continue;
            }
            std::string varName = tokenizer.GetNext();

            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing SET var value in GAS file %s!", mName.c_str());
                continue;
            }
            int varValue = StringUtil::ToInt(tokenizer.GetNext());

            // Create node. Note that GAS system says var names can only be a single char.
            SetGasNode* node = new SetGasNode();
            node->varName = varName[0];
            node->value = varValue;
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "INC"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing INC var name in GAS file %s!", mName.c_str());
                continue;
            }
            std::string varName = tokenizer.GetNext();

            // Create node.
            IncGasNode* node = new IncGasNode();
            node->varName = varName[0];
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "DEC"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing DEC var name in GAS file %s!", mName.c_str());
                continue;
            }
            std::string varName = tokenizer.GetNext();

            // Create node.
            DecGasNode* node = new DecGasNode();
            node->varName = varName[0];
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "IF"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing IF var name in GAS file %s!", mName.c_str());
                continue;
            }
            std::string varName = tokenizer.GetNext();

            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing IF comparison operator in GAS file %s!", mName.c_str());
                continue;
            }
            std::string opString = tokenizer.GetNext();

            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing IF var value in GAS file %s!", mName.c_str());
                continue;
            }
            int value = StringUtil::ToInt(tokenizer.GetNext());

            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing IF label name in GAS file %s!", mName.c_str());
                continue;
            }
            std::string label = tokenizer.GetNext();

            // Make sure the operator is valid.
            IfGasNode::Operation operation;
            if(opString[0] == '=')
            {
                operation = IfGasNode::Operation::Equals;
            }
            else if(opString[0] == '<')
            {
                operation = IfGasNode::Operation::LessThan;
            }
            else if(opString[0] == '>')
            {
                operation = IfGasNode::Operation::GreaterThan;
            }
            else
            {
                LOG_WARNING("Invalid IF operation in GAS file %s!", mName.c_str());
                continue;
            }

            // Create the node.
            IfGasNode* node = new IfGasNode();
            node->varName = varName[0];
            node->operation = operation;
            node->value = value;
            mNodes.push_back(node);

            // Remember that we need to come back and hook up the label index later.
            ifNodePairs.push_back(std::make_pair(label, node));
        }
        else if(StringUtil::EqualsIgnoreCase(command, "WALKTO"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing WALKTO position in GAS file %s!", mName.c_str());
                continue;
            }
            std::string position = tokenizer.GetNext();

            // The position can be either the name of a position (from SIF file) or an X/Y/Z position.
            // If more tokens are present, this is an X/Y/Z position.
            WalkToGasNode* node = nullptr;
            if(tokenizer.HasNext())
            {
                float x = StringUtil::ToFloat(position);
                if(!tokenizer.HasNext())
                {
                    LOG_WARNING("Missing WALKTO XYZ position in GAS file %s!", mName.c_str());
                    continue;
                }
                float y = StringUtil::ToFloat(tokenizer.GetNext());
                if(!tokenizer.HasNext())
                {
                    LOG_WARNING("Missing WALKTO XYZ position in GAS file %s!", mName.c_str());
                    continue;
                }
                float z = StringUtil::ToFloat(tokenizer.GetNext());

                node = new WalkToGasNode();
                node->position = Vector3(x, y, z);
            }
            else
            {
                node = new WalkToGasNode();
                node->positionName = position;
            }
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "CHOOSEWALK"))
        {
            ChooseWalkGasNode* node = new ChooseWalkGasNode();
            while(tokenizer.HasNext())
            {
                node->positionNames.push_back(tokenizer.GetNext());
            }
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "USE") ||
                StringUtil::EqualsIgnoreCase(command, "USES") || // SOME scripts have USES instead of USE - what the heck
                StringUtil::EqualsIgnoreCase(command, "USETALK"))
        {
            bool isUseTalk = command.size() > 4;
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Incomplete USE statement in GAS file %s!", mName.c_str());
                continue;
            }

            std::string subcommand = tokenizer.GetNext();
            if(StringUtil::EqualsIgnoreCase(subcommand, "IPOS"))
            {
                if(!tokenizer.HasNext())
                {
                    LOG_WARNING("Missing USE IPOS position in GAS file %s!", mName.c_str());
                    continue;
                }

                UseIPosGasNode* node = new UseIPosGasNode();
                node->positionName = tokenizer.GetNext();
                node->forTalk = isUseTalk;
                if(tokenizer.HasNext())
                {
                    node->animation = gAssetManager.LoadAsset<Animation>(tokenizer.GetNext(), GetScope());
                }
                mNodes.push_back(node);
            }
            else if(StringUtil::EqualsIgnoreCase(subcommand, "CLEANUP"))
            {
                if(!tokenizer.HasNext())
                {
                    LOG_WARNING("Missing USE CLEANUP animation name in GAS file %s!", mName.c_str());
                    continue;
                }
                std::string animNeedingCleanupName = tokenizer.GetNext();

                if(!tokenizer.HasNext())
                {
                    LOG_WARNING("Missing USE CLEANUP animation name in GAS file %s!", mName.c_str());
                    continue;
                }
                std::string animDoingCleanupName = tokenizer.GetNext();

                //TODO: I'm not sure if nodes are actually needed for defining cleanups like this...
                //TODO: Mayyybe the cleanup mappings could just be defined in the GAS asset as static data.
                //TODO: But I'm not sure yet whether autoscripts expect this mapping to dynamically update as the script plays or not...
                UseCleanupGasNode* node = new UseCleanupGasNode();
                node->animationNeedingCleanup = gAssetManager.LoadAsset<Animation>(animNeedingCleanupName, GetScope());
                node->animationDoingCleanup = gAssetManager.LoadAsset<Animation>(animDoingCleanupName, GetScope());
                node->forTalk = isUseTalk;
                mNodes.push_back(node);
            }
            else if(StringUtil::EqualsIgnoreCase(subcommand, "NEWIDLE"))
            {
                if(!tokenizer.HasNext())
                {
                    LOG_WARNING("Missing USE NEWIDLE autoscript name in GAS file %s!", mName.c_str());
                    continue;
                }

                UseNewIdleGasNode* node = new UseNewIdleGasNode();
                node->newGas = gAssetManager.LoadAsset<GAS>(tokenizer.GetNext(), GetScope());
                node->forTalk = isUseTalk;
                mNodes.push_back(node);
            }
            else if(StringUtil::EqualsIgnoreCase(subcommand, "CLEARFLAG"))
            {
                if(!tokenizer.HasNext())
                {
                    LOG_WARNING("Missing USE CLEARFLAG flag name in GAS file %s!", mName.c_str());
                    continue;
                }

                UseClearFlagGasNode* node = new UseClearFlagGasNode();
                node->clearFlag = tokenizer.GetNext();
                node->forTalk = isUseTalk;
                mNodes.push_back(node);
            }
        }
        else if(StringUtil::EqualsIgnoreCase(command, "NEWIDLE"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing NEWIDLE autoscript name in GAS file %s!", mName.c_str());
                continue;
            }

            NewIdleGasNode* node = new NewIdleGasNode();
            node->newGas = gAssetManager.LoadAsset<GAS>(tokenizer.GetNext(), GetScope());
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "WHENNEAR") ||
                StringUtil::EqualsIgnoreCase(command, "WHENNOLONGERNEAR"))
        {
            // Get required parameters.
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing WHENNEAR/WHENNOLONGERNEAR noun in GAS file %s!", mName.c_str());
                continue;
            }
            std::string noun = tokenizer.GetNext();

            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing WHENNEAR/WHENNOLONGERNEAR distance in GAS file %s!", mName.c_str());
                continue;
            }
            float distance = StringUtil::ToFloat(tokenizer.GetNext());

            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing WHENNEAR/WHENNOLONGERNEAR label in GAS file %s!", mName.c_str());
                continue;
            }
            std::string label = tokenizer.GetNext();

            // The last parameter (the other noun to measure distance from) is optional.
            // If not specified, distance is from GAS actor to noun.
            std::string otherNoun;
            if(tokenizer.HasNext())
            {
                otherNoun = tokenizer.GetNext();
            }

            WhenNearGasNode* node = new WhenNearGasNode();
            node->notNear = command.size() > 8; // if command is WHENNOLONGERNEAR...
            node->noun = noun;
            node->distance = distance;
            node->otherNoun = otherNoun;
            mNodes.push_back(node);

            // Remember that we need to come back and hook up the label index later.
            whenNoLongerNearNodePairs.push_back(std::make_pair(label, node));
        }
        else if(StringUtil::EqualsIgnoreCase(command, "DLG"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing DLG yak in GAS file %s!", mName.c_str());
                continue;
            }

            // Attempt to load YAK using current language.
            std::string yakName = tokenizer.GetNext();
            Animation* yakAnimation = Localizer::LoadLocalizedAsset<Animation>(yakName, GetScope(), "yak");
            if(yakAnimation == nullptr)
            {
                LOG_WARNING("Invalid yak %s specified in GAS DLG (%s)", yakName.c_str(), GetName().c_str());
                continue;
            }

            DialogueGasNode* node = new DialogueGasNode();
            node->yakAnimation = yakAnimation;
            mNodes.push_back(node);
        }
        else if(StringUtil::EqualsIgnoreCase(command, "LOCATION"))
        {
            if(!tokenizer.HasNext())
            {
                LOG_WARNING("Missing LOCATION location in GAS file %s!", mName.c_str());
                continue;
            }

            LocationGasNode* node = new LocationGasNode();
            node->location = tokenizer.GetNext();
            mNodes.push_back(node);
        }
        else
        {
            LOG_WARNING("Unrecognized GAS command %s in GAS file %s!", line.c_str(), mName.c_str());
        }
    }

    // OK, we read in all the nodes! We know all the labels, gotos, etc.
    // Lets now hook up where gotos are going to!
    for(auto& pair : gotoNodePairs)
    {
        auto it = labelToIndexMap.find(pair.first);
        if(it != labelToIndexMap.end())
        {
            pair.second->index = it->second;
        }
    }
    for(auto& pair : ifNodePairs)
    {
        auto it = labelToIndexMap.find(pair.first);
        if(it != labelToIndexMap.end())
        {
            pair.second->index = it->second;
        }
    }
    for(auto& pair : whenNoLongerNearNodePairs)
    {
        auto it = labelToIndexMap.find(pair.first);
        if(it != labelToIndexMap.end())
        {
            pair.second->index = it->second;
        }
    }
}

} // namespace GK3

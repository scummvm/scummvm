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

// The Anagram Parser is Sidney tool that allows the player to solve anagrams.
//
#ifndef GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYANAGRAMPARSER_H
#define GK3_GK3_UI_SIDNEY_COMPONENTS_SIDNEYANAGRAMPARSER_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include <functional>
#include <string>
#include <vector>

#include "gk3/Engine/Audio/AudioManager.h"

namespace GK3 {

class SidneyButton;
class UILabel;
class UIScrollRect;

class SidneyAnagramParser : public Actor
{
public:
    SidneyAnagramParser(Actor* parent);

    void Show(const std::string& anagramText, const std::function<void()>& exitCallback);
    void Hide();

protected:
    void OnUpdate(float deltaTime) override;

private:
    enum class State
    {
        Idle,
        InitialScramble,
        SelectWords,
        FinalScramble,
        Solved,
        Unsolved
    };
    State mState = State::Idle;

    // A header label showing the text currently being parsed.
    UILabel* mParsingHeaderLabel = nullptr;

    // One label per letter of the anagram text.
    static const int kMaxAnagramLetters = 17;
    UILabel* mLetterLabels[kMaxAnagramLetters] = { 0 };

    // A label that shows feedback messages from the parser system.
    UILabel* mMessagesLabel = nullptr;

    // A scroll rect that contains the discovered anagram words.
    UIScrollRect* mAvailableWordsScrollRect = nullptr;

    // A list of words that are available to select from to solve the anagram.
    static const int kMaxAnagramWords = 161;
    UILabel* mAvailableWordLabels[kMaxAnagramWords] = { 0 };

    // The anagram erase and exit buttons. Need to be enabled/disabled at certain times.
    SidneyButton* mEraseButton = nullptr;
    SidneyButton* mExitButton = nullptr;

    // The anagram letters, with spaces stripped out.
    std::string mAllLetters;

    // The remaining letters.
    std::string mRemainingLetters;

    // A sound that plays when scrambling anagram letters.
    PlayingSoundHandle mScrambleSoundHandle;

    // A prefix for the words to populate in the anagram word list, how many to populate, and how many have been populated.
    std::string mLocWordsPrefix;
    int mWordsCount = 0;
    int mCurrentWordsIndex = 0;

    // When scrambling, a timer that controls how frequently the anagram letter labels rearrange.
    const float kScrambleInterval = 0.15f;
    float mScrambleTimer = 0.0f;

    // When scrambling, a timer that controls how frequently a "discovered" word is added to the available list.
    const float kScrambleAddWordInitialDelay = 4.0f;
    const float kScrambleAddWordInterval = 0.15f;
    float mScrambleAddWordTimer = 0.0f;

    // When the correct words are selected, there's a final scramble for a set duration before revealing the hidden message.
    const float kFinalScrambleDuration = 10.0f;
    float mFinalScrambleTimer = 0.0f;

    // Labels to display each selected word.
    static const int kMaxSelectedWords = 10;
    UILabel* mSelectedWordLabels[kMaxSelectedWords] = { 0 };

    // The indexes (in the available word labels array) of words that have been selected by the player.
    std::vector<int> mSelectedWordIndexes;

    // A label that displays the translated text as one string.
    UILabel* mTranslatedTextLabel = nullptr;

    // A callback executed if the "exit" button is pressed.
    std::function<void()> mExitCallback = nullptr;

    void AppendMessageText(const std::string& locKey);

    bool RefreshSelectedAndAvailableWords();
    void RefreshAvailableWordsScrollList();

    void StartScramble();
    void StopScramble();

    void OnAvailableWordSelected(int index);
    void OnEraseButtonPressed();
};

} // namespace GK3

#endif

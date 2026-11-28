// The person's own preferences, kept on the computer and shared by the app and the plugin, for every song
// (decision 15): today, whether notes are written with sharps or flats. They are a matter of taste, not of the song, so
// they aren't saved in projects.
//
// The file is Preferences.settings in the user's application data folder (on Windows, %APPDATA%\Harmo). Every Harmo open in
// the same program (several plugins in one DAW) shares one Preferences, through juce::SharedResourcePointer, and every
// window listening hears when it changes.

#pragma once

#include "theory/Note.h"

#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

class Preferences final : public juce::ChangeBroadcaster
{
public:
    Preferences();

    harmo::Accidentals accidentals() const;
    void setAccidentals(harmo::Accidentals accidentals);

private:
    juce::PropertiesFile file;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Preferences)
};

// See Preferences.h.

#include "plugin/Preferences.h"

namespace
{
juce::PropertiesFile::Options fileOptions()
{
    // Its own file: JUCE's standalone app keeps its audio settings in Harmo.settings, in the same folder, and two
    // writers of one file would wipe each other's values.
    juce::PropertiesFile::Options options;
    options.applicationName = "Preferences";
    options.folderName = "Harmo";
    options.filenameSuffix = ".settings";
    options.osxLibrarySubFolder = "Application Support";
    return options;
}

const juce::String accidentalsKey = "accidentals";
} // namespace

Preferences::Preferences() : file(fileOptions())
{
}

harmo::Accidentals Preferences::accidentals() const
{
    // Sharps unless flats were chosen (decision 15).
    return file.getValue(accidentalsKey) == "flats" ? harmo::Accidentals::flats : harmo::Accidentals::sharps;
}

void Preferences::setAccidentals(harmo::Accidentals accidentals)
{
    if (accidentals == this->accidentals())
        return;

    file.setValue(accidentalsKey, accidentals == harmo::Accidentals::flats ? "flats" : "sharps");
    file.saveIfNeeded();
    sendChangeMessage();
}

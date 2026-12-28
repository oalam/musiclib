#include "app/MainComponent.h"
#include "app/StayAwake.h"

namespace
{

class MainWindow final : public juce::DocumentWindow
{
public:
    MainWindow (const juce::String& name, const juce::String& patchArgument)
        : DocumentWindow (name, juce::Colour (0xff070d18), DocumentWindow::closeButton | DocumentWindow::minimiseButton)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (new misstables::MainComponent (patchArgument), true);
        setResizable (false, false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }

    void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
};

class MissTablesApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return false; }

    // Ligne de commande : le chemin d'un patch JSON, ou rien.
    void initialise (const juce::String& commandLine) override
    {
        misstables::app::stayAwake(); // pas de veille de l'app en arriere-plan (ecrans vers mr-brain)
        window = std::make_unique<MainWindow> (getApplicationName(), commandLine.trim().unquoted());
    }
    void shutdown() override { window.reset(); }
    void systemRequestedQuit() override { quit(); }

private:
    std::unique_ptr<MainWindow> window;
};

} // namespace

START_JUCE_APPLICATION (MissTablesApplication)

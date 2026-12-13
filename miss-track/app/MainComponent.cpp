#include "app/MainComponent.h"

#include "engine/Messages.h"
#include "host/Keyboard.h"

#if JUCE_MAC
 #include <CoreGraphics/CoreGraphics.h>
#endif

namespace misstrack
{

namespace
{
    const juce::Colour background { 0xff101012 };
    const juce::Colour panel { 0xff000000 };
    const juce::Colour pixel { 0xffe8f4ff };
    const juce::Colour ok { 0xffb8c4cc };
    const juce::Colour missing { 0xffe0a040 };
    const juce::Colour grid { 0xff2a2e34 };
    const juce::Colour head { 0xffe0a040 };
    const juce::Colour fresh { 0xff40e080 }; // forme d'onde qui vient d'etre capturee
    const juce::Colour clip { 0xffe04040 };  // temoin d'ecretage

    /** Touche tenue : etat physique lu aupres de macOS par son code de touche ; ailleurs, le suivi de JUCE. */
    bool keyDown (int macKey, int juceKey)
    {
       #if JUCE_MAC
        juce::ignoreUnused (juceKey);
        return CGEventSourceKeyState (kCGEventSourceStateCombinedSessionState, (CGKeyCode) macKey);
       #else
        juce::ignoreUnused (macKey);
        return juce::KeyPress::isKeyCurrentlyDown (juceKey);
       #endif
    }
}

MainComponent::MainComponent()
{
    addAndMakeVisible (audioButton);
    audioButton.onClick = [this] { showAudioSettings(); };
    setSize (2 * mk2::width * scale + 3 * pad, Screen::height * scale + waveHeight + 4 * pad + 5 * lineHeight);
    setWantsKeyboardFocus (true);
    timerCallback();
    startTimerHz (timerHz);
}

void MainComponent::timerCallback()
{
    host.serviceProjects();
    const bool direct = mk2Direct.connected();
    keysOn = ! direct && ! host.mk2Connected();
    pollKeyboard();
    status = host.status();
    if (! direct) // sinon l'app ecrit elle-meme les ecrans et les LED
        mk2Display.update (status, timerHz);
    host.overview (wave);
    if (status.overviewGeneration != seenGeneration) // nouvelle capture : la forme d'onde s'allume
    {
        seenGeneration = status.overviewGeneration;
        flash = 1.0f;
    }
    else
    {
        flash = juce::jmax (0.0f, flash - 1.0f / 30.0f);
    }
    if (status.clips != seenClips) // la sortie a depasse le plein niveau : temoin allume 2 s
    {
        seenClips = status.clips;
        clipHold = 2 * timerHz;
    }
    else if (clipHold > 0)
    {
        --clipHold;
    }
    drawMk2 (screens[0], screens[1], status);

    const auto clockName = host.clockPortName();
    clockLine = clockName.isEmpty() ? juce::String ("clock: DT2 missing (MIDI port \"Digitakt\")")
                                    : "clock: " + clockName;
    mk2Line = direct ? juce::String ("MK2: direct (HID)")
            : host.mk2Connected() ? juce::String ("MK2: ") + mk2PortName
                                  : juce::String ("MK2: missing (plug it in, or run \"mr-brain trackz\")");
    audioLine = "audio: " + host.audioSummary();
    keysLine = ! keysOn ? juce::String ("keys: off (MK2 connected)")
             : keyboardActive() ? juce::String ("keys: AZERTYUI / QSDFGHJK turn 1-8 | W X = A B | shift")
                                : juce::String ("keys: click the window to use the keyboard");
    keysLine2 = keyboardActive() ? juce::String ("keys: arrows, enter = master | space = capture | backspace = erase") : juce::String();
    repaint();
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (background);

    // Les deux ecrans de la MK2, cote a cote comme sur la machine : ce qu'elle affiche, agrandi.
    for (int s = 0; s < mk2::screens; ++s)
    {
        const juce::Rectangle<int> area (pad + s * (mk2::width * scale + pad), pad, mk2::width * scale, Screen::height * scale);
        g.setColour (panel);
        g.fillRect (area);
        g.setColour (pixel);
        for (int y = 0; y < Screen::height; ++y)
            for (int x = 0; x < mk2::width; ++x)
                if (screens[(std::size_t) s].get (x, y))
                    g.fillRect (area.getX() + x * scale, area.getY() + y * scale, scale, scale);
    }

    const juce::Rectangle<int> waveArea (pad, pad + Screen::height * scale + pad, getWidth() - 2 * pad, waveHeight);
    paintWave (g, waveArea);

    g.setFont (juce::FontOptions (14.0f));
    int y = waveArea.getBottom() + pad;
    const int width = getWidth() - 2 * pad - audioButton.getWidth() - pad;
    for (const auto* line : { &clockLine, &mk2Line, &audioLine, &keysLine, &keysLine2 })
    {
        g.setColour (line->contains ("missing") || line->contains ("no device") || line->contains ("no input") ? missing : ok);
        g.drawText (*line, pad, y, width, lineHeight, juce::Justification::centredLeft);
        y += lineHeight;
    }

    // Vu-metres sous le bouton Audio : la boucle apres ses effets, puis la sortie.
    const auto button = audioButton.getBounds();
    paintMeter (g, { button.getX(), button.getBottom() + 8, button.getWidth(), 12 }, "LOOP", status.loopPeak, false);
    paintMeter (g, { button.getX(), button.getBottom() + 26, button.getWidth(), 12 }, "OUT", status.outPeak, clipHold > 0);
}

void MainComponent::paintMeter (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& name, float peak, bool clipped) const
{
    constexpr float floorDb = -48.0f;
    constexpr int label = 34, lamp = 10;
    g.setFont (juce::FontOptions (10.0f));
    g.setColour (ok);
    g.drawText (name, area.removeFromLeft (label), juce::Justification::centredLeft);
    g.setColour (clipped ? clip : grid);
    g.fillRect (area.removeFromRight (lamp));
    area.removeFromRight (2);
    g.setColour (panel);
    g.fillRect (area);
    const float db = juce::Decibels::gainToDecibels (peak, floorDb);
    const float part = juce::jlimit (0.0f, 1.0f, 1.0f - db / floorDb);
    g.setColour (db > -3.0f ? missing : fresh);
    g.fillRect (area.withWidth ((int) (part * (float) area.getWidth())));
}

bool MainComponent::keyboardActive() const
{
    return keysOn && hasKeyboardFocus (true);
}

void MainComponent::pollKeyboard()
{
    using juce::KeyPress;
    const bool active = keyboardActive();

    // Boutons : la touche tenue vaut le bouton tenu. Sans le focus, tout est relache.
    const std::array<int, keyButtons> controllers { cc::buttonA, cc::buttonB, cc::shift, cc::clear, cc::capture, cc::masterPush };
    const std::array<bool, keyButtons> down {
        active && keyDown (host::keyboard::mac::holdA, host::keyboard::holdA),
        active && keyDown (host::keyboard::mac::holdB, host::keyboard::holdB),
        active && juce::ModifierKeys::getCurrentModifiersRealtime().isShiftDown(),
        active && keyDown (host::keyboard::mac::backspace, KeyPress::backspaceKey),
        active && keyDown (host::keyboard::mac::space, KeyPress::spaceKey),
        active && keyDown (host::keyboard::mac::enter, KeyPress::returnKey),
    };
    for (std::size_t i = 0; i < down.size(); ++i)
        if (down[i] != keyHeld[i])
        {
            keyHeld[i] = down[i];
            host.pushKeyboard (controllers[i], down[i] ? 127 : 0);
        }
    if (! active)
        return;

    // Encodeurs : la touche tenue tourne. Les deux sens tenus ensemble s'annulent.
    for (int i = 0; i < host::keyboard::encoders; ++i)
    {
        const int steps = host::keyboard::stepsPerPoll
                        * ((keyDown (host::keyboard::mac::turnRight[i], host::keyboard::turnRight[i]) ? 1 : 0)
                           - (keyDown (host::keyboard::mac::turnLeft[i], host::keyboard::turnLeft[i]) ? 1 : 0));
        if (steps != 0)
            host.pushKeyboard (cc::encoderFirst + i, host::keyboard::relative (steps));
    }
}

bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    if (! keysOn)
        return false;
    // Encodeur maitre : un cran par appui, la repetition du clavier fait le reste.
    if (key.getKeyCode() == juce::KeyPress::rightKey || key.getKeyCode() == juce::KeyPress::leftKey)
    {
        const int direction = key.getKeyCode() == juce::KeyPress::rightKey ? 1 : -1;
        const bool twice = arrowTap.press (direction, (std::int64_t) juce::Time::getMillisecondCounter());
        // Double appui, fader seul (ni A, ni B, ni SHIFT tenu) : toute la course d'un coup, le moteur borne en butee.
        const bool faderAlone = ! keyHeld[0] && ! keyHeld[1] && ! keyHeld[2];
        const int steps = twice && faderAlone ? std::min (status.faderSteps, 63) : 1;
        host.pushKeyboard (cc::master, host::keyboard::relative (direction * steps));
        return true;
    }
    return true; // les autres touches sont lues tenues (pollKeyboard) : pas de bip du systeme
}

bool MainComponent::keyStateChanged (bool)
{
    if (! juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::rightKey) && ! juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::leftKey))
        arrowTap.release();
    return false;
}

void MainComponent::paintWave (juce::Graphics& g, juce::Rectangle<int> area) const
{
    g.setColour (panel);
    g.fillRect (area);

    const int beats = (status.loop ? status.loopBars : status.lengthBars) * 4;
    for (int b = 1; b < beats; ++b) // un trait par temps, plus haut sur les barres de mesure
    {
        const int x = area.getX() + b * area.getWidth() / beats;
        g.setColour (grid);
        g.fillRect (x, b % 4 == 0 ? area.getY() : area.getCentreY() - area.getHeight() / 4,
                    1, b % 4 == 0 ? area.getHeight() : area.getHeight() / 2);
    }

    // En haut a droite : pattern de la DT2 (Program Change) et mesures depuis le dernier mouvement du fondu.
    const auto pattern = status.program < 0
        ? juce::String ("pattern ?")
        : juce::String::charToString ((juce::juce_wchar) ('A' + status.program / 16))
              + juce::String (status.program % 16 + 1).paddedLeft ('0', 2);
    g.setFont (juce::FontOptions (12.0f));
    g.setColour (ok);
    g.drawText (pattern + "  |  " + juce::String (status.barsSinceFade) + " bars since fade",
                area.reduced (6, 3), juce::Justification::topRight);

    if (! status.loop)
        return;

    const float binWidth = (float) area.getWidth() / (float) wave.size();
    const float half = 0.5f * (float) area.getHeight() - 2.0f;
    g.setColour (pixel.interpolatedWith (fresh, flash));
    for (std::size_t i = 0; i < wave.size(); ++i)
    {
        const float h = juce::jmax (0.5f, juce::jmin (1.0f, wave[i]) * half);
        g.fillRect ((float) area.getX() + (float) i * binWidth, (float) area.getCentreY() - h, binWidth, 2.0f * h);
    }

    g.setColour (head);
    g.fillRect (area.getX() + (int) (status.loopPhase * (float) area.getWidth()), area.getY(), 2, area.getHeight());

    // Numero de la capture, sa longueur et son tempo ; cadre allume a la mise a jour.
    g.setFont (juce::FontOptions (12.0f));
    g.setColour (ok.interpolatedWith (fresh, flash));
    g.drawText ("capture " + juce::String (seenGeneration) + "  |  " + juce::String (status.loopBars) + " BAR  |  "
                    + juce::String (status.loopBpm, 1) + " BPM",
                area.reduced (6, 3), juce::Justification::topLeft);
    if (flash > 0.0f)
    {
        g.setColour (fresh.withAlpha (flash));
        g.drawRect (area, 2);
    }
}

void MainComponent::resized()
{
    const int y = Screen::height * scale + waveHeight + 3 * pad;
    audioButton.setBounds (getWidth() - pad - 110, y, 110, 26);
}

void MainComponent::showAudioSettings()
{
    // Une paire d'entree au plus : celle du main L / R de la DT2 dans les canaux Overbridge.
    auto selector = std::make_unique<juce::AudioDeviceSelectorComponent> (
        host.deviceManager(), 0, 2, 2, 2, false, false, true, false);
    selector->setSize (520, 420);

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (selector.release());
    options.dialogTitle = "Audio";
    options.dialogBackgroundColour = background;
    options.componentToCentreAround = this;
    options.resizable = false;
    options.launchAsync();
}

} // namespace misstrack

#include "MainComponent.h"

MainComponent::MainComponent()
{
    formatManager.registerBasicFormats();
    transport.addChangeListener(this);
    thumbnail.addChangeListener(this);
    setAudioChannels(0, 2);
    setSize(1180, 760);

    titleLabel.setText("REMIX STUDIO", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(25.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff4efff));
    addAndMakeVisible(titleLabel);

    statusLabel.setText("No audio loaded — import an MP3 or WAV file to begin.", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xffb9b1c9));
    addAndMakeVisible(statusLabel);

    timeLabel.setText("00:00 / 00:00", juce::dontSendNotification);
    timeLabel.setColour(juce::Label::textColourId, juce::Colour(0xffd8c8ff));
    addAndMakeVisible(timeLabel);

    for (auto* button : { &importButton, &playButton, &stopButton })
    {
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff34234f));
        button->setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff5efff));
        addAndMakeVisible(button);
    }

    importButton.onClick = [this] { openAudioFile(); };
    playButton.onClick = [this] { if (readerSource != nullptr) transport.start(); };
    stopButton.onClick = [this] { transport.stop(); transport.setPosition(0.0); };

    volumeSlider.setRange(0.0, 1.0, 0.01);
    volumeSlider.setValue(0.8);
    volumeSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 24);
    volumeSlider.setColour(juce::Slider::trackColourId, juce::Colour(0xffa879ff));
    volumeSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0xffd7bdff));
    volumeSlider.onValueChange = [this] { transport.setGain(volumeSlider.getValue()); };
    addAndMakeVisible(volumeSlider);

    startTimerHz(10);
}

MainComponent::~MainComponent()
{
    shutdownAudio();
    transport.setSource(nullptr);
    transport.removeChangeListener(this);
}

void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    transport.prepareToPlay(samplesPerBlockExpected, sampleRate);
}

void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    transport.getNextAudioBlock(bufferToFill);
}

void MainComponent::releaseResources()
{
    transport.releaseResources();
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171321));
    auto bounds = getLocalBounds().reduced(24);

    auto header = bounds.removeFromTop(78);
    g.setColour(juce::Colour(0xff241a35));
    g.fillRoundedRectangle(header.toFloat(), 14.0f);

    auto panel = bounds.removeFromTop(390);
    g.setColour(juce::Colour(0xff211a2d));
    g.fillRoundedRectangle(panel.toFloat(), 14.0f);

    g.setColour(juce::Colour(0xffa879ff));
    g.setFont(14.0f);
    g.drawText("ARRANGEMENT  •  AUDIO PREVIEW", panel.removeFromTop(42).reduced(18, 0),
               juce::Justification::centredLeft);
    drawWaveform(g, panel.reduced(18, 12));

    auto lower = bounds.removeFromTop(150);
    g.setColour(juce::Colour(0xff211a2d));
    g.fillRoundedRectangle(lower.toFloat(), 14.0f);
    g.setColour(juce::Colour(0xffb9b1c9));
    g.setFont(13.0f);
    g.drawText("MIXER  •  MASTER OUTPUT", lower.reduced(18, 14),
               juce::Justification::topLeft);
}

void MainComponent::drawWaveform(juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour(juce::Colour(0xff302641));
    g.fillRoundedRectangle(area.toFloat(), 8.0f);

    if (thumbnail.getNumChannels() > 0)
    {
        g.setColour(juce::Colour(0xffa879ff));
        thumbnail.drawChannels(g, area.reduced(8), 0.0, thumbnail.getTotalLength(), 1.0f);

        const auto duration = transport.getLengthInSeconds();
        if (duration > 0.0)
        {
            const auto x = area.getX() + (float)(transport.getCurrentPosition() / duration) * area.getWidth();
            g.setColour(juce::Colour(0xfff3eaff));
            g.drawVerticalLine((int)x, (float)area.getY(), (float)area.getBottom());
        }
    }
    else
    {
        g.setColour(juce::Colour(0xff8e829f));
        g.setFont(15.0f);
        g.drawText("Your audio waveform will appear here", area, juce::Justification::centred);
    }
}

void MainComponent::resized()
{
    auto bounds = getLocalBounds().reduced(24);
    auto header = bounds.removeFromTop(78).reduced(18, 10);
    titleLabel.setBounds(header.removeFromLeft(300));
    importButton.setBounds(header.removeFromRight(150).reduced(2));
    playButton.setBounds(header.removeFromRight(90).reduced(2));
    stopButton.setBounds(header.removeFromRight(90).reduced(2));

    bounds.removeFromTop(402);
    auto lower = bounds.removeFromTop(150).reduced(18, 42);
    statusLabel.setBounds(lower.removeFromTop(28));
    timeLabel.setBounds(lower.removeFromTop(26));
    volumeSlider.setBounds(lower.removeFromTop(34).removeFromLeft(340));
}

void MainComponent::openAudioFile()
{
    // JUCE 8 uses the asynchronous FileChooser API. Keep the chooser alive
    // as a member until its callback has completed.
    fileChooser = std::make_unique<juce::FileChooser>(
        "Choose an audio file", juce::File{},
        "*.wav;*.mp3;*.aiff;*.flac;*.ogg");

    fileChooser->launchAsync(
        juce::FileBrowserComponent::openMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser)
        {
            const auto file = chooser.getResult();
            if (file == juce::File{})
                return;

            std::unique_ptr<juce::AudioFormatReader> reader(
                formatManager.createReaderFor(file));
            if (reader == nullptr)
            {
                statusLabel.setText("Could not read this audio file.",
                                    juce::dontSendNotification);
                return;
            }

            const auto sampleRate = reader->sampleRate;
            auto newSource = std::make_unique<juce::AudioFormatReaderSource>(
                reader.release(), true);
            transport.stop();
            transport.setSource(nullptr);
            readerSource.reset();
            readerSource = std::move(newSource);
            transport.setSource(readerSource.get(), 0, nullptr, sampleRate);
            transport.setPosition(0.0);

            currentFile = file;
            thumbnail.setSource(new juce::FileInputSource(file));
            statusLabel.setText(file.getFileName(), juce::dontSendNotification);
            updateTransportInfo();
            repaint();
        });
}

void MainComponent::changeListenerCallback(juce::ChangeBroadcaster*)
{
    repaint();
    updateTransportInfo();
}

void MainComponent::timerCallback()
{
    updateTransportInfo();
    if (transport.isPlaying())
        repaint();
}

void MainComponent::updateTransportInfo()
{
    const auto formatTime = [](double seconds)
    {
        const auto total = juce::jmax(0, (int)seconds);
        return juce::String::formatted("%02d:%02d", total / 60, total % 60);
    };

    timeLabel.setText(formatTime(transport.getCurrentPosition()) + " / " +
                      formatTime(transport.getLengthInSeconds()), juce::dontSendNotification);
}

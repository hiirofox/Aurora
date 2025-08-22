/*
  ==============================================================================

	This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/LM_slider.h"
#include "ui/PresetLoaderUI.h"

//==============================================================================
/**
*/
class LModelAudioProcessorEditor : public juce::AudioProcessorEditor, juce::Timer
{
public:
	LModelAudioProcessorEditor(LModelAudioProcessor&);
	~LModelAudioProcessorEditor() override;

	//==============================================================================
	void paint(juce::Graphics&) override;
	void resized() override;
	void timerCallback() override;//×¢Òâ£¬ÕâÀïÃæ²»¶¨ÆÚ»á¸øfftÌî¶«Î÷¡£

private:
	// This reference is provided as a quick way for your editor to
	// access the processor object that created it.
	LModelAudioProcessor& audioProcessor;

	LMKnob K_OddHarm;
	LMKnob K_EvenHarm;
	LMKnob K_Color;
	LMKnob K_Dry;
	LMKnob K_Wet;
	
	juce::ComponentBoundsConstrainer constrainer;  // ÓÃÓÚÉèÖÃ¿í¸ß±ÈÀý
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LModelAudioProcessorEditor)
};


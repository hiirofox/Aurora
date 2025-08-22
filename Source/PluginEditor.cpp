/*
  ==============================================================================

	This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
LModelAudioProcessorEditor::LModelAudioProcessorEditor(LModelAudioProcessor& p)
	: AudioProcessorEditor(&p), audioProcessor(p)
{
	// Make sure that before the constructor has finished, you've set the
	// editor's size to whatever you need it to be.
	setResizable(true, true); // 允许窗口调整大小

	setOpaque(false);  // 允许在边框外面绘制

	//setResizeLimits(64 * 11, 64 * 5, 10000, 10000); // 设置最小宽高为300x200，最大宽高为800x600
	setSize(64 * 13, 64 * 3);
	setResizeLimits(64 * 13, 64 * 3, 64 * 13, 64 * 3);

	//constrainer.setFixedAspectRatio(11.0 / 4.0);  // 设置为16:9比例
	//setConstrainer(&constrainer);  // 绑定窗口的宽高限制

	K_OddHarm.setText("OddHarm");
	K_OddHarm.ParamLink(audioProcessor.GetParams(), "oddHarm");
	addAndMakeVisible(K_OddHarm);
	K_EvenHarm.setText("EvenHarm");
	K_EvenHarm.ParamLink(audioProcessor.GetParams(), "evenHarm");
	addAndMakeVisible(K_EvenHarm);
	K_Color.setText("Color");
	K_Color.ParamLink(audioProcessor.GetParams(), "color");
	addAndMakeVisible(K_Color);
	K_Dry.setText("Dry");
	K_Dry.ParamLink(audioProcessor.GetParams(), "dry");
	addAndMakeVisible(K_Dry);
	K_Wet.setText("Wet");
	K_Wet.ParamLink(audioProcessor.GetParams(), "wet");
	addAndMakeVisible(K_Wet);

	startTimerHz(30);
}

LModelAudioProcessorEditor::~LModelAudioProcessorEditor()
{
}

//==============================================================================
void LModelAudioProcessorEditor::paint(juce::Graphics& g)
{
	g.fillAll(juce::Colour(0x00, 0x00, 0x00));

	g.fillAll();
	g.setFont(juce::Font("FIXEDSYS", 17.0, 1));
	g.setColour(juce::Colour(0xff00ff00));;

	int w = getBounds().getWidth(), h = getBounds().getHeight();

}

void LModelAudioProcessorEditor::resized()
{
	juce::Rectangle<int> bound = getBounds();
	int x = bound.getX(), y = bound.getY(), w = bound.getWidth(), h = bound.getHeight();
	auto convXY = juce::Rectangle<int>::leftTopRightBottom;

	K_OddHarm.setBounds(32 + 64 * 0, 32 + 64 * 0, 64, 64);
	K_EvenHarm.setBounds(32 + 64 * 1, 32 + 64 * 0, 64, 64);
	K_Color.setBounds(32 + 64 * 2, 32 + 64 * 0, 64, 64);
	K_Dry.setBounds(32 + 64 * 3, 32 + 64 * 0, 64, 64);
	K_Wet.setBounds(32 + 64 * 4, 32 + 64 * 0, 64, 64);
}

void LModelAudioProcessorEditor::timerCallback()
{
	repaint();
}

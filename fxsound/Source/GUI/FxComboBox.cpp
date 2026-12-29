/*
FxSound
Copyright (C) 2025  FxSound LLC

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <JuceHeader.h>
#include "FxComboBox.h"
#include "FxTheme.h"

//==============================================================================
FxComboBox::FxComboBox()
{
    setMouseCursor(MouseCursor::PointingHandCursor);

    auto& theme = dynamic_cast<LookAndFeel_V4&>(getLookAndFeel());
    setColour(ComboBox::ColourIds::textColourId, theme.getCurrentColourScheme().getUIColour(LookAndFeel_V4::ColourScheme::defaultText));

    error_ = false;
    button_ = nullptr;

    onShowPopup = []{};
}

void FxComboBox::setButton(DrawableButton* button)
{
    if (button_ == button)
    {
        return;
    }

    if (button_ != nullptr)
    {
        removeChildComponent(button_);
    }

    button_ = button;

    // Button is made visible and positioned by FxTheme::drawComboBox
    if (button_ != nullptr)
    {
        button_->setVisible(false);
        addChildComponent(button_);
    }

    resized();
    repaint();
}

DrawableButton* FxComboBox::getButton() const
{
    return button_;
}

void FxComboBox::highlightText(bool highlight)
{
    auto& theme = dynamic_cast<LookAndFeel_V4&>(getLookAndFeel());

    if (!isItemEnabled(getSelectedId()))
    {
        setColour(ComboBox::ColourIds::textColourId, theme.getCurrentColourScheme().getUIColour(LookAndFeel_V4::ColourScheme::defaultText));
        return;
    }
    
    if (highlight && isEnabled())
    {
        setColour(ComboBox::ColourIds::textColourId, theme.getCurrentColourScheme().getUIColour(LookAndFeel_V4::ColourScheme::highlightedText));
    }
    else
    {
        setColour(ComboBox::ColourIds::textColourId, theme.getCurrentColourScheme().getUIColour(LookAndFeel_V4::ColourScheme::defaultText));
    }
}

bool FxComboBox::getError()
{
    return error_;
}

void FxComboBox::setError(bool enable)
{
    if (enable)
    {
        error_ = true;
        setColour(ComboBox::ColourIds::outlineColourId, Colour(FXCOLOR(SliderTrack)).withAlpha(1.0f));
    }
    else
    {
        error_ = false;
        setColour(ComboBox::ColourIds::outlineColourId, Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
    }
}

void FxComboBox::stepSelection(int direction)
{
	const int count = getNumItems();

	if (count < 2 || direction == 0)
	{
		return;
	}

	int index = getSelectedItemIndex();

	if (index < 0)
	{
		index = direction > 0 ? -1 : count;
	}

	// Cycle through the enabled items, wrapping at both ends.
	for (int i = 0; i < count; i++)
	{
		index += direction;

		if (index >= count)
		{
			index = 0;
		}
		else if (index < 0)
		{
			index = count - 1;
		}

		if (isItemEnabled(index))
		{
			setSelectedItemIndex(index, sendNotificationSync);
			break;
		}
	}
}

void FxComboBox::mouseWheelMove(const MouseEvent& event, const MouseWheelDetails& wheel)
{
	if (!isEnabled() || isPopupActive() || getNumItems() < 2)
	{
		ComboBox::mouseWheelMove(event, wheel);
		return;
	}

	// One notch of a typical Windows wheel is about 0.125, so x8 makes a notch a step.
	wheel_accumulator_ += wheel.deltaY * 8.0f;

	while (wheel_accumulator_ >= 1.0f)
	{
		wheel_accumulator_ -= 1.0f;
		stepSelection(-1);
	}

	while (wheel_accumulator_ <= -1.0f)
	{
		wheel_accumulator_ += 1.0f;
		stepSelection(1);
	}
}

void FxComboBox::showPopup()
{
    if (onShowPopup)
    {
        onShowPopup();
    }

    ComboBox::showPopup();

    // ComboBox::showPopup does not repaint, so repaint to let FxTheme::drawComboBox hide the button
    repaint();
}
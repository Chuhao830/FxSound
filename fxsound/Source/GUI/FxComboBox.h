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

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
*/
class FxComboBox : public ComboBox
{
public:
    FxComboBox();
    ~FxComboBox() = default;

    std::function<void()> onShowPopup;

	void highlightText(bool highlight);
    bool getError();
    void setError(bool enable);
    void setButton(DrawableButton* button);
    DrawableButton* getButton() const;

	// ComboBox keeps showPopup() out of reach, so expose it for the UI preview job.
	void showPopupForPreview() { showPopup(); }

	// Wheel over the closed box steps through the items; ComboBox only reacts when the
	// wheel arrives on itself, and the label in front of it swallows it first.
	void mouseWheelMove(const MouseEvent& event, const MouseWheelDetails& wheel) override;

	// UI preview only: steps the selection so the build log can prove the wheel path.
	void previewStepSelection(int direction) { stepSelection(direction); }

private:
    bool error_;
    DrawableButton* button_;
	float wheel_accumulator_ = 0.0f;

	void stepSelection(int direction);

    void showPopup() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxComboBox)
};

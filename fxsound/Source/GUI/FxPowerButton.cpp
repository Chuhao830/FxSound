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

#include "FxPowerButton.h"
#include "FxTheme.h"

FxPowerButton::FxPowerButton(const String &button_name) : Button(button_name)
{
	power_state_ = false;
	image_width_ = FxTitleBarIcon::BUTTON_SIZE;
}

void FxPowerButton::paintButton(Graphics& g, bool is_over, bool is_down)
{
	// Same grid, weight and states as every other title bar icon.
	FxTitleBarIcon::paintTitleBarButton(g, getLocalBounds().toFloat(), FxTitleBarIcon::Glyph::Power,
		power_state_, is_over, is_down, false, isEnabled());
}

bool FxPowerButton::keyPressed(const KeyPress& key)
{
	if (isEnabled() && key.isKeyCode(KeyPress::spaceKey))
	{
		triggerClick();
		return true;
	}

	return false;
}

bool FxPowerButton::getPowerState()
{
	return power_state_;
}

void FxPowerButton::setPowerState(bool power_state)
{
	power_state_ = power_state;
	repaint();
}

int FxPowerButton::getImageWidth()
{
	return image_width_;
}

void FxPowerButton::setImageWidth(int image_width)
{
	image_width_ = image_width;
}
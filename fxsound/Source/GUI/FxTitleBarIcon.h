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
#include "FxTheme.h"

//==============================================================================
/*
	Plain title bar icons: every glyph is a 1.5px monoline vector drawn inside a
	28 x 28 hit area, so the whole top-right cluster shares one weight, one grid
	and one set of hover / pressed / active states.
*/
namespace FxTitleBarIcon
{
	enum class Glyph
	{
		Heart = 0,
		Power,
		Expand,
		Shrink,
		Minimize,
		Close
	};

	static constexpr int BUTTON_SIZE = 28;
	static constexpr float STROKE_WIDTH = 1.5f;
	static constexpr float ACTIVE_STROKE_WIDTH = 1.7f;

	struct Colors
	{
		Colour glyph;
		Colour hover_background;
		Colour pressed_background;
		Colour active;
		Colour close_hover_background;
		Colour close_hover_glyph;

		static Colors forCurrentTheme()
		{
			Colors colors;

			if (FxTheme::getThemeMode() == FxThemeMode::Dark)
			{
				colors.glyph = Colour(0xffc8cdd2);
				colors.hover_background = Colour(0xff303336);
				colors.pressed_background = Colour(0xff3b3f43);
				colors.active = Colour(0xff1ac1ff);
				colors.close_hover_background = Colour(0xffe81123);
				colors.close_hover_glyph = Colours::white;
			}
			else
			{
				colors.glyph = Colour(0xff5f6368);
				colors.hover_background = Colour(0xffedf0f2);
				colors.pressed_background = Colour(0xffe3e7ea);
				colors.active = Colour(0xff23b6eb);
				colors.close_hover_background = Colour(0xffe81123);
				colors.close_hover_glyph = Colours::white;
			}

			return colors;
		}
	};

	inline void addLine(Path& path, float x1, float y1, float x2, float y2)
	{
		path.startNewSubPath(x1, y1);
		path.lineTo(x2, y2);
	}

	inline Path createGlyphPath(Glyph glyph, juce::Rectangle<float> area)
	{
		// Every glyph is authored inside a 28 x 28 grid and then scaled into the
		// target rectangle, so all of them keep the same optical size.
		const auto design_size = 28.0f;
		Path path;

		switch (glyph)
		{
		case Glyph::Heart:
			path.startNewSubPath(14.0f, 20.4f);
			path.cubicTo(9.7f, 17.3f, 7.1f, 14.9f, 7.1f, 12.0f);
			path.cubicTo(7.1f, 9.5f, 8.6f, 7.7f, 11.2f, 7.7f);
			path.cubicTo(12.9f, 7.7f, 13.7f, 8.9f, 14.0f, 9.6f);
			path.cubicTo(14.3f, 8.9f, 15.1f, 7.7f, 16.8f, 7.7f);
			path.cubicTo(19.4f, 7.7f, 20.9f, 9.5f, 20.9f, 12.0f);
			path.cubicTo(20.9f, 14.9f, 18.3f, 17.3f, 14.0f, 20.4f);
			path.closeSubPath();
			break;

		case Glyph::Power:
			// Open ring with a short stem, the usual power symbol.
			path.addCentredArc(14.0f, 14.1f, 5.5f, 5.5f, 0.0f,
				-MathConstants<float>::pi * 0.39f,
				MathConstants<float>::pi * 1.39f,
				true);
			addLine(path, 14.0f, 7.3f, 14.0f, 12.5f);
			break;

		case Glyph::Expand:
			// Two arrows pointing away from each other.
			addLine(path, 10.6f, 10.6f, 17.4f, 17.4f);
			addLine(path, 17.4f, 17.4f, 17.4f, 14.4f);
			addLine(path, 17.4f, 17.4f, 14.4f, 17.4f);
			addLine(path, 10.6f, 10.6f, 10.6f, 13.6f);
			addLine(path, 10.6f, 10.6f, 13.6f, 10.6f);
			break;

		case Glyph::Shrink:
			// Two arrows pointing towards each other.
			addLine(path, 8.6f, 8.6f, 13.5f, 13.5f);
			addLine(path, 13.5f, 13.5f, 13.5f, 11.2f);
			addLine(path, 13.5f, 13.5f, 11.2f, 13.5f);
			addLine(path, 19.4f, 19.4f, 14.5f, 14.5f);
			addLine(path, 14.5f, 14.5f, 14.5f, 16.8f);
			addLine(path, 14.5f, 14.5f, 16.8f, 14.5f);
			break;

		case Glyph::Minimize:
			addLine(path, 9.6f, 14.0f, 18.4f, 14.0f);
			break;

		case Glyph::Close:
			addLine(path, 10.2f, 10.2f, 17.8f, 17.8f);
			addLine(path, 17.8f, 10.2f, 10.2f, 17.8f);
			break;
		}

		path.applyTransform(AffineTransform::scale(area.getWidth() / design_size, area.getHeight() / design_size)
			.translated(area.getX(), area.getY()));

		return path;
	}

	inline juce::Rectangle<float> glyphArea(juce::Rectangle<float> button_area)
	{
		return button_area.reduced(juce::jmax(0.0f, (button_area.getWidth() - 18.0f) * 0.5f),
			juce::jmax(0.0f, (button_area.getHeight() - 18.0f) * 0.5f));
	}

	inline void paintGlyph(Graphics& g, juce::Rectangle<float> area, Glyph glyph, Colour colour, float stroke_width)
	{
		g.setColour(colour);
		g.strokePath(createGlyphPath(glyph, area),
			PathStrokeType(stroke_width, PathStrokeType::curved, PathStrokeType::rounded));
	}

	/*
		Draws one title bar button: square hover / pressed background plus the
		glyph on top. Active state tints the glyph with the accent colour.
	*/
	inline void paintTitleBarButton(Graphics& g, juce::Rectangle<float> bounds, Glyph glyph,
		bool active, bool is_over, bool is_down, bool is_close_button, bool is_enabled)
	{
		const auto colors = Colors::forCurrentTheme();

		if (is_close_button && is_over)
		{
			g.setColour(is_down ? colors.close_hover_background.darker(0.15f) : colors.close_hover_background);
			g.fillRect(bounds);
		}
		else if (is_over || is_down)
		{
			g.setColour(is_down ? colors.pressed_background : colors.hover_background);
			g.fillRect(bounds);
		}

		auto colour = colors.glyph;

		if (is_close_button && is_over)
		{
			colour = colors.close_hover_glyph;
		}
		else if (active)
		{
			colour = colors.active;
		}

		if (!is_enabled)
		{
			colour = colour.withAlpha(0.45f);
		}

		paintGlyph(g, glyphArea(bounds), glyph, colour,
			active ? ACTIVE_STROKE_WIDTH : STROKE_WIDTH);
	}
}

//==============================================================================
/*
	A plain monoline toolbar button for the title bar: no bitmap assets, no
	drawable scaling, one consistent weight for every state.
*/
class FxTitleBarButton : public Button
{
public:
	explicit FxTitleBarButton(const String& button_name) : Button(button_name)
	{
		setMouseCursor(MouseCursor::PointingHandCursor);
	}

	~FxTitleBarButton() = default;

	void setGlyph(FxTitleBarIcon::Glyph glyph)
	{
		if (glyph_ != glyph)
		{
			glyph_ = glyph;
			repaint();
		}
	}

	void setActiveState(bool active)
	{
		if (is_active_ != active)
		{
			is_active_ = active;
			repaint();
		}
	}

	bool getActiveState() const { return is_active_; }

private:
	void paintButton(Graphics& g, bool is_over, bool is_down) override
	{
		FxTitleBarIcon::paintTitleBarButton(g, getLocalBounds().toFloat(), glyph_,
			is_active_, is_over, is_down, false, isEnabled());
	}

	FxTitleBarIcon::Glyph glyph_ = FxTitleBarIcon::Glyph::Heart;
	bool is_active_ = false;
};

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
	Plain title bar icons: every glyph is a 1.5px monoline vector drawn inside an
	18 x 18 box, so the whole top-right cluster shares one weight, one grid and
	one set of hover / pressed / active states.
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
	static constexpr float GLYPH_SIZE = 18.0f;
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
				colors.glyph = Colour(0xff4a4f55);
				colors.hover_background = Colour(0xffe2e7ea);
				colors.pressed_background = Colour(0xffd5dbdf);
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

	// All glyphs are authored in an 18 x 18 box (the size they are drawn at).
	inline Path createGlyphPath(Glyph glyph, juce::Rectangle<float> area)
	{
		Path path;

		switch (glyph)
		{
		case Glyph::Heart:
			path.startNewSubPath(9.0f, 16.23f);
			path.cubicTo(3.81f, 12.50f, 1.35f, 9.77f, 1.35f, 6.71f);
			path.cubicTo(1.35f, 3.86f, 3.30f, 1.78f, 6.06f, 1.78f);
			path.cubicTo(7.80f, 1.78f, 8.66f, 3.04f, 9.0f, 3.86f);
			path.cubicTo(9.34f, 3.04f, 10.20f, 1.78f, 11.95f, 1.78f);
			path.cubicTo(14.69f, 1.78f, 16.65f, 3.86f, 16.65f, 6.71f);
			path.cubicTo(16.65f, 9.77f, 14.24f, 12.50f, 9.0f, 16.23f);
			path.closeSubPath();
			break;

		case Glyph::Power:
			// Open ring with a short stem, sized so that the painted ink (glyph plus the
			// 1.5 px stroke) covers 16.8 px, the same as the rest of the cluster.
			path.addCentredArc(9.0f, 9.2f, 7.65f, 7.65f, 0.0f,
				MathConstants<float>::pi * 0.25f,
				MathConstants<float>::pi * 1.75f,
				true);
			addLine(path, 9.0f, 1.60f, 9.0f, 6.10f);
			break;

		case Glyph::Expand:
			// Two arrows pointing away from each other.
			addLine(path, 1.35f, 1.35f, 16.65f, 16.65f);
			addLine(path, 16.65f, 16.65f, 16.65f, 10.17f);
			addLine(path, 16.65f, 16.65f, 10.17f, 16.65f);
			addLine(path, 1.35f, 1.35f, 1.35f, 7.83f);
			addLine(path, 1.35f, 1.35f, 7.83f, 1.35f);
			break;

		case Glyph::Shrink:
			// Two arrows pointing towards each other.
			addLine(path, 1.35f, 1.35f, 9.0f, 9.0f);
			addLine(path, 9.0f, 9.0f, 9.0f, 4.19f);
			addLine(path, 9.0f, 9.0f, 4.19f, 9.0f);
			addLine(path, 16.65f, 16.65f, 9.0f, 9.0f);
			addLine(path, 9.0f, 9.0f, 9.0f, 13.81f);
			addLine(path, 9.0f, 9.0f, 13.81f, 9.0f);
			break;

		case Glyph::Minimize:
			addLine(path, 1.35f, 9.0f, 16.65f, 9.0f);
			break;

		case Glyph::Close:
			addLine(path, 1.40f, 1.40f, 16.60f, 16.60f);
			addLine(path, 16.60f, 1.40f, 1.40f, 16.60f);
			break;
		}

		path.applyTransform(AffineTransform::scale(area.getWidth() / GLYPH_SIZE, area.getHeight() / GLYPH_SIZE)
			.translated(area.getX(), area.getY()));

		return path;
	}

	inline juce::Rectangle<float> glyphArea(juce::Rectangle<float> button_area)
	{
		const auto inset_x = juce::jmax(0.0f, (button_area.getWidth() - GLYPH_SIZE) * 0.5f);
		const auto inset_y = juce::jmax(0.0f, (button_area.getHeight() - GLYPH_SIZE) * 0.5f);

		return button_area.reduced(inset_x, inset_y);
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

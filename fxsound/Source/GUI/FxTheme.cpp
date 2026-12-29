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
#include "FxTheme.h"
#include <cstdlib>
#include "FxLanguage.h"
#include "FxComboBox.h"

namespace
{
	// A shape drawn with an exact, one pixel wide coverage ramp stays crisp at any
	// size, which resampling a tiny sprite never does.
	inline float pixel_coverage(float signed_distance)
	{
		return juce::jlimit(0.0f, 1.0f, 0.5f - signed_distance);
	}

	void blend_pixel(juce::Image::BitmapData& data, int x, int y, juce::Colour colour, float alpha)
	{
		if (alpha <= 0.001f)
		{
			return;
		}

		auto* pixel = reinterpret_cast<juce::PixelARGB*>(data.getPixelPointer(x, y));
		pixel->blend(colour.withMultipliedAlpha(juce::jlimit(0.0f, 1.0f, alpha)).getPixelARGB());
	}

	// Handle colours per theme, taken from the original artwork: the light theme has
	// a black handle, the dark theme a bright red one, so it stays visible against
	// the near-black background instead of disappearing.
	juce::Colour handle_disc_colour(bool enabled)
	{
		if (!enabled)
		{
			return juce::Colour(0xff8a8a8a);
		}

		return FxTheme::getThemeMode() == FxThemeMode::Dark ? juce::Colour(0xffd9304f) : juce::Colour(0xff0f0f0f);
	}

	juce::Colour handle_dot_colour(bool enabled)
	{
		return enabled ? juce::Colour(0xff0f0f0f) : juce::Colour(0xff8a8a8a);
	}

	// Round thumb: a filled disc with a small dark centre, both anti-aliased
	// analytically so the outline is clean instead of stepped.
	void draw_round_thumb(juce::Graphics& g, float centre_x, float centre_y, float radius,
						  juce::Colour disc, juce::Colour dot)
	{
		if (radius <= 0.0f)
		{
			return;
		}

		const int size = juce::roundToInt(radius * 2.0f) + 2;
		const int left = juce::roundToInt(centre_x - (float)size * 0.5f);
		const int top = juce::roundToInt(centre_y - (float)size * 0.5f);

		juce::Image image(juce::Image::ARGB, size, size, true);
		juce::Image::BitmapData data(image, juce::Image::BitmapData::writeOnly);

		const float cx = centre_x - (float)left;
		const float cy = centre_y - (float)top;
		const float dot_radius = juce::jmax(1.0f, radius * 0.4f);

		for (int y = 0; y < size; ++y)
		{
			for (int x = 0; x < size; ++x)
			{
				const float dx = (float)x + 0.5f - cx;
				const float dy = (float)y + 0.5f - cy;
				const float r = std::sqrt(dx * dx + dy * dy);

				blend_pixel(data, x, y, disc, pixel_coverage(r - radius));
				blend_pixel(data, x, y, dot, pixel_coverage(r - dot_radius));
			}
		}

		g.drawImageAt(image, left, top);
	}
}


const uint32 FxTheme::theme_colors_[FxThemeMode::NumModes][FxColor::NumColors] =
{ { 0x181818, 0x181818, 0x383838, 0x2b2b2b, 0xe6e6e6, 0x000000, 0xffffff, 0x0c0c0c, 0xffffff,
	0x000000, 0xd51535, 0xe63462, 0x7f7f7f, 0x009cdd, 0xd51535, 0x0f0f0f, 0xe33250, 0xf7546f,
	0xd51535, 0xfe566a, 0xef4b65, 0x742834, 0xf3f3f3, 0x414141, 0x000000, 0xb1b1b1, 0xe63462 },

  { 0xf5f5f5, 0xf5f5f5, 0xc7c7c7, 0xfafafa, 0x111111, 0xffffff, 0x000000, 0xe0e0e0, 0x000000,
	0xd7d7d7, 0x1ac1ff, 0x23b6eb, 0x7f7f7f, 0x009cdd, 0xd51535, 0xe0e0e0, 0x0a4d66, 0x53ccff,
	0x1ac1ff, 0x72d8ff, 0x33c8ff, 0x063244, 0x1c1c1c, 0xb9b9b9, 0xc0c0c0, 0x4e4e4e, 0x23b6eb} };

const char* FxTheme::theme_images_[FxThemeMode::NumModes][FxImage::NumImages] =
{ { BinaryData::logowhite_svg, BinaryData::logored_svg, BinaryData::FxSound_White_Bars_svg,
	BinaryData::power_on_svg, BinaryData::power_off_svg, BinaryData::donate_svg, BinaryData::donate_hover_svg, BinaryData::menu_svg, BinaryData::menu_hover_svg,
	BinaryData::minimize_svg, BinaryData::minimize_hover_svg, BinaryData::maximize_svg, BinaryData::maximize_hover_svg, BinaryData::min_window_svg, BinaryData::min_window_hover_svg,
    BinaryData::flip_white_svg, BinaryData::flip_svg, BinaryData::restore_defaults_white_svg, BinaryData::restore_defaults_svg, BinaryData::remove_svg,
    BinaryData::arrow_next_svg, BinaryData::arrow_next_bw_svg, BinaryData::arrow_prev_svg, BinaryData::arrow_prev_bw_svg, BinaryData::arrow_up_svg, BinaryData::arrow_up_white_svg, BinaryData::arrow_down_svg,  BinaryData::arrow_down_white_svg, BinaryData::dropdown_arrow_white_svg, BinaryData::dropdown_arrow_hover_svg, BinaryData::dropdown_arrow_bw_svg,
	BinaryData::Slider_Thumb_svg, BinaryData::Slider_Thumb_bw_svg },

  { BinaryData::logoblack_svg, BinaryData::logoblue_svg, BinaryData::FxSound_Black_Bars_svg,
	BinaryData::power_on_blue_svg, BinaryData::power_off_black_svg, BinaryData::donate_blue_svg, BinaryData::donate_hover_blue_svg, BinaryData::menu_black_svg, BinaryData::menu_hover_blue_svg,
	BinaryData::minimize_black_svg, BinaryData::minimize_hover_blue_svg, BinaryData::maximize_black_svg, BinaryData::maximize_hover_blue_svg, BinaryData::min_window_black_svg, BinaryData::min_window_hover_blue_svg,
    BinaryData::flip_black_svg, BinaryData::flip_blue_svg, BinaryData::restore_defaults_black_svg, BinaryData::restore_defaults_blue_svg, BinaryData::remove_svg,
	BinaryData::arrow_next_blue_svg, BinaryData::arrow_next_bw_svg, BinaryData::arrow_prev_blue_svg, BinaryData::arrow_prev_bw_svg, BinaryData::arrow_up_blue_svg, BinaryData::arrow_up_black_svg, BinaryData::arrow_down_blue_svg, BinaryData::arrow_down_black_svg, BinaryData::dropdown_arrow_black_svg, BinaryData::dropdown_arrow_hover_blue_svg, BinaryData::dropdown_arrow_bw_svg,
	BinaryData::Slider_Thumb_blue_svg, BinaryData::Slider_Thumb_bw_svg } };

const int FxTheme::theme_image_sizes_[FxThemeMode::NumModes][FxImage::NumImages] =
{ {BinaryData::logowhite_svgSize, BinaryData::logored_svgSize, BinaryData::FxSound_White_Bars_svgSize,
   BinaryData::power_on_svgSize, BinaryData::power_off_svgSize, BinaryData::donate_svgSize, BinaryData::donate_hover_svgSize, BinaryData::menu_svgSize, BinaryData::menu_hover_svgSize,
   BinaryData::minimize_svgSize, BinaryData::minimize_hover_svgSize, BinaryData::maximize_svgSize, BinaryData::maximize_hover_svgSize, BinaryData::min_window_svgSize, BinaryData::min_window_hover_svgSize,
   BinaryData::flip_white_svgSize, BinaryData::flip_svgSize, BinaryData::restore_defaults_white_svgSize, BinaryData::restore_defaults_svgSize, BinaryData::remove_svgSize,
   BinaryData::arrow_next_svgSize, BinaryData::arrow_next_bw_svgSize, BinaryData::arrow_prev_svgSize, BinaryData::arrow_prev_bw_svgSize, BinaryData::arrow_up_svgSize, BinaryData::arrow_up_white_svgSize, BinaryData::arrow_down_svgSize,  BinaryData::arrow_down_white_svgSize, BinaryData::dropdown_arrow_white_svgSize, BinaryData::dropdown_arrow_hover_svgSize, BinaryData::dropdown_arrow_bw_svgSize,
   BinaryData::Slider_Thumb_svgSize, BinaryData::Slider_Thumb_bw_svgSize },

  { BinaryData::logoblack_svgSize, BinaryData::logoblue_svgSize, BinaryData::FxSound_Black_Bars_svgSize,
	BinaryData::power_on_blue_svgSize, BinaryData::power_off_black_svgSize, BinaryData::donate_blue_svgSize, BinaryData::donate_hover_blue_svgSize, BinaryData::menu_black_svgSize, BinaryData::menu_hover_blue_svgSize,
	BinaryData::minimize_black_svgSize, BinaryData::minimize_hover_blue_svgSize, BinaryData::maximize_black_svgSize, BinaryData::maximize_hover_blue_svgSize, BinaryData::min_window_black_svgSize, BinaryData::min_window_hover_blue_svgSize,
    BinaryData::flip_black_svgSize, BinaryData::flip_blue_svgSize, BinaryData::restore_defaults_black_svgSize, BinaryData::restore_defaults_blue_svgSize, BinaryData::remove_svgSize,
	BinaryData::arrow_next_blue_svgSize, BinaryData::arrow_next_bw_svgSize, BinaryData::arrow_prev_blue_svgSize, BinaryData::arrow_prev_bw_svgSize, BinaryData::arrow_up_blue_svgSize, BinaryData::arrow_up_black_svgSize, BinaryData::arrow_down_blue_svgSize, BinaryData::arrow_down_black_svgSize, BinaryData::dropdown_arrow_black_svgSize, BinaryData::dropdown_arrow_hover_blue_svgSize, BinaryData::dropdown_arrow_bw_svgSize,
	BinaryData::Slider_Thumb_blue_svgSize, BinaryData::Slider_Thumb_bw_svgSize } };

FxThemeMode FxTheme::theme_mode_ = FxThemeMode::Light;
FxCornerStyle FxTheme::corner_style_ = FxCornerStyle::CornerSquare;

//==============================================================================
FxTheme::FxTheme() : LookAndFeel_V4()
{
	init();
}

void FxTheme::init()
{
	setColourScheme(getFxColourScheme());

	setColour(ComboBox::ColourIds::arrowColourId, Colour(FXCOLOR(ImageButton)).withAlpha(1.0f));
	setColour(ComboBox::ColourIds::backgroundColourId, Colour(FXCOLOR(ComboBoxBackground)).withAlpha(1.0f));
	setColour(ComboBox::ColourIds::outlineColourId, Colour(FXCOLOR(ComboBoxBackground)).withAlpha(1.0f));
	setColour(ComboBox::ColourIds::focusedOutlineColourId, Colour(FXCOLOR(SliderHighlight)).withAlpha(0.2f));
	setColour(ComboBox::ColourIds::textColourId, Colour(FXCOLOR(DefaultText)).withAlpha(1.0f));
	setColour(TextEditor::ColourIds::backgroundColourId, Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
	setColour(TextEditor::ColourIds::outlineColourId, Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
	setColour(TextEditor::ColourIds::focusedOutlineColourId, Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
	setColour(TextEditor::ColourIds::textColourId, Colour(FXCOLOR(DefaultText)).withAlpha(1.0f));
	setColour(TextEditor::ColourIds::highlightedTextColourId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
	setColour(TextButton::ColourIds::buttonColourId, Colour(FXCOLOR(TextButtonBackground)).withAlpha(1.0f));
	setColour(TextButton::ColourIds::buttonOnColourId, Colour(FXCOLOR(TextButtonBackground)).withAlpha(1.0f));
	setColour(TextButton::ColourIds::textColourOffId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
	setColour(TextButton::ColourIds::textColourOnId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
	setColour(HyperlinkButton::ColourIds::textColourId, Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f));
	setColour(CaretComponent::ColourIds::caretColourId, Colour(FXCOLOR(DefaultText)).withAlpha(1.0f));
	setColour(PopupMenu::ColourIds::backgroundColourId, Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f));
	setColour(PopupMenu::ColourIds::highlightedBackgroundColourId, Colour(FXCOLOR(ImageButton)).withAlpha(1.0f));
	setColour(Slider::ColourIds::rotarySliderOutlineColourId, Colour(FXCOLOR(SliderTrack)).withAlpha(0.2f));
	setColour(Slider::ColourIds::rotarySliderFillColourId, Colour(FXCOLOR(SliderTrack)).withAlpha(1.0f));
	setColour(ScrollBar::thumbColourId, Colour(FXCOLOR(SliderTrack)).withAlpha(1.0f));

	font_400_ = Typeface::createSystemTypefaceFor(BinaryData::GilroyRegular_ttf, BinaryData::GilroyRegular_ttfSize);
	font_600_ = Typeface::createSystemTypefaceFor(BinaryData::GilroySemibold_ttf, BinaryData::GilroySemibold_ttfSize);
	font_700_ = Typeface::createSystemTypefaceFor(BinaryData::GilroyBold_ttf, BinaryData::GilroyBold_ttfSize);

	drop_down_arrow_ = Drawable::createFromImageData(FXIMAGE(DropDownArrow), FXIMAGESIZE(DropDownArrow));
    drop_down_arrow_hover_ = Drawable::createFromImageData(FXIMAGE(DropDownArrowHover), FXIMAGESIZE(DropDownArrowHover));
	slider_thumb_ = Drawable::createFromImageData(FXIMAGE(SliderThumb), FXIMAGESIZE(SliderThumb));
	drop_down_arrow_grey_ = Drawable::createFromImageData(FXIMAGE(DropDownArrowGrey), FXIMAGESIZE(DropDownArrowGrey));
	slider_thumb_grey_ = Drawable::createFromImageData(FXIMAGE(SliderThumbBW), FXIMAGESIZE(SliderThumbBW));
}

LookAndFeel_V4::ColourScheme FxTheme::getFxColourScheme()
{
	return { Colour(FXCOLOR(WindowBackground)).withAlpha(1.0f), Colour(FXCOLOR(WidgetBackground)).withAlpha(1.0f), Colour(FXCOLOR(MenuBackground)).withAlpha(1.0f),
			 Colour(FXCOLOR(Outline)).withAlpha(1.0f), Colour(FXCOLOR(DefaultText)).withAlpha(1.0f), Colour(FXCOLOR(DefaultFill)).withAlpha(0.2f),
			 Colour(FXCOLOR(HighlightedText)).withAlpha(1.0f), Colour(FXCOLOR(HighlightedFill)).withAlpha(1.0f), Colour(FXCOLOR(MenuText)).withAlpha(1.0f) };
}

Label* FxTheme::createComboBoxTextBox(ComboBox& box)
{
	auto label = LookAndFeel_V4::createComboBoxTextBox(box);
	label->setMouseCursor(MouseCursor::PointingHandCursor);
	box.setMouseCursor(MouseCursor::PointingHandCursor);
	return label;
}

#if JUCE_MAJOR_VERSION >= 7
PopupMenu::Options FxTheme::getOptionsForComboBoxPopupMenu(ComboBox& box, Label& label)
{
	// The stock implementation asks for "at least as wide as the combo box", which
	// stretched the preset list across the whole window. Keep the same anchoring and
	// item height, but let the menu hug its longest entry past a sensible minimum.
	return PopupMenu::Options().withTargetComponent(&box)
		.withItemThatMustBeVisible(box.getSelectedId())
		.withInitiallySelectedItem(box.getSelectedId())
		.withMinimumWidth(jmin(box.getWidth(), COMBOBOX_POPUP_MIN_WIDTH))
		.withMaximumNumColumns(1)
		.withStandardItemHeight(COMBOBOX_POPUP_ITEM_HEIGHT);
}
#endif

Font FxTheme::getComboBoxFont(ComboBox& box)
{
#if JUCE_MAJOR_VERSION >= 8
	if (box.getHeight() <= 30)
		return Font(FontOptions(font_600_).withHeight(font_height_));
    else
		return Font(FontOptions(font_600_).withHeight(font_height_));
#else
	if (box.getHeight() <= 30)
		return Font(font_600_).withHeight(font_height_);
	else
		return Font(font_600_).withHeight(font_height_);
#endif
}

void FxTheme::positionComboBoxText(ComboBox& box, Label& label)
{
	label.setMinimumHorizontalScale(1.0);
	LookAndFeel_V4::positionComboBoxText(box, label);
	label.setBounds(label.getBounds().withX(5).withRight(box.getWidth() - 37));

	// Leave room for the optional button drawn left of the drop down arrow
	auto fx_box = dynamic_cast<FxComboBox*>(&box);
	if (fx_box != nullptr && fx_box->getButton() != nullptr)
	{
		label.setBounds(label.getBounds().withRight(box.getWidth() - 37 - COMBOBOX_BUTTON_SIZE - COMBOBOX_BUTTON_MARGIN));
	}
}

void FxTheme::drawComboBox(Graphics& g, int width, int height, bool,
							int, int, int, int, ComboBox& box)
{
	auto cornerSize = cornerRadius(CONTROL_CORNER_RADIUS);
	Rectangle<int> boxBounds(0, 0, width, height);

	g.setColour(box.findColour(ComboBox::backgroundColourId));
	g.fillRoundedRectangle(boxBounds.toFloat(), cornerSize);

	if (box.hasKeyboardFocus(true))
	{
		g.setColour(box.findColour(ComboBox::focusedOutlineColourId));
		g.drawRoundedRectangle(boxBounds.toFloat().reduced(0.5f, 0.5f), cornerSize, 1.0f);
	}
	else
	{
		g.setColour(box.findColour(ComboBox::outlineColourId));
		g.drawRoundedRectangle(boxBounds.toFloat().reduced(0.5f, 0.5f), cornerSize, 1.0f);
	}
	
	int margin = 32;
	if (width <= 150)
        margin = 24;

	g.setColour(box.findColour(ComboBox::arrowColourId).withAlpha((box.isEnabled() ? 1.0f : 0.2f)));
	if (box.isEnabled())
	{
		if (box.isMouseOver())
			drop_down_arrow_hover_->drawWithin(g, Rectangle<float>(static_cast<float>(width - margin), 0.0f, 12.0f, static_cast<float>(height)), { RectanglePlacement::centred }, 1.0f);
		else
			drop_down_arrow_->drawWithin(g, Rectangle<float>(static_cast<float>(width - margin), 0.0f, 12.0f, static_cast<float>(height)), { RectanglePlacement::centred }, 1.0f);
	}
    else
        drop_down_arrow_grey_->drawWithin(g, Rectangle<float>(static_cast<float>(width - margin), 0.0f, 12.0f, static_cast<float>(height)), { RectanglePlacement::centred }, 1.0f);

	auto fx_box = dynamic_cast<FxComboBox*>(&box);
	if (fx_box != nullptr && fx_box->getButton() != nullptr)
	{
		auto button = fx_box->getButton();
		button->setBounds(width - margin - COMBOBOX_BUTTON_MARGIN - COMBOBOX_BUTTON_SIZE, (height - COMBOBOX_BUTTON_SIZE) / 2, COMBOBOX_BUTTON_SIZE, COMBOBOX_BUTTON_SIZE);
		button->setVisible(!box.isPopupActive());
	}
}

void FxTheme::drawComboBoxTextWhenNothingSelected(Graphics& g, ComboBox& box, Label& label)
{
	g.setColour(findColour(ComboBox::textColourId).withMultipliedAlpha(0.5f));

	auto font = label.getLookAndFeel().getLabelFont(label);

	g.setFont(font);

	auto textArea = getLabelBorderSize(label).subtractedFrom(label.getLocalBounds().withX(10));

	g.drawFittedText(box.getTextWhenNothingSelected(), textArea, label.getJustificationType(),
		jmax(1, (int)((float)textArea.getHeight() / font.getHeight())),
		label.getMinimumHorizontalScale());
}

void FxTheme::drawLinearSlider(Graphics& g, int x, int y, int width, int height,
								float sliderPos, float minSliderPos, float maxSliderPos,
								const Slider::SliderStyle style, Slider& slider)
{
	if (style == Slider::LinearVertical)
	{
		float dash_lengths[] = { 5, 2 };

		auto radius = static_cast<float>(getSliderThumbRadius(slider));

        Colour colour1;
        colour1 = Colour(FXCOLOR(SliderTrack)).withAlpha(0.4f);
        Colour colour2;
        colour2 = Colour(FXCOLOR(VerticalSliderLow)).withAlpha(0.4f);

        if (!slider.isEnabled())
        {
            colour1 = colour1.withSaturation(0.0);
            colour2 = colour2.withSaturation(0.0);
        }

		g.setGradientFill(ColourGradient(colour1, { 0, 0 }, colour2, { 0, (float)height }, false));
		g.drawDashedLine(Line<float>(static_cast<float>(x+width/2), static_cast<float>(y), static_cast<float>(x+width/2), static_cast<float>(y+height)), dash_lengths, _countof(dash_lengths), 1.0f);

        auto thumb_colour = Colour(FXCOLOR(SliderTrack));

        if (!slider.isEnabled())
        {
            thumb_colour = thumb_colour.withSaturation(0.0f);
        }

        draw_round_thumb(g, static_cast<float>(x + width / 2), sliderPos, 6.5f,
                         handle_disc_colour(slider.isEnabled()), handle_dot_colour(slider.isEnabled()));

        if (slider.getThumbBeingDragged() >= 0 || slider.hasKeyboardFocus(true))
        {
            Colour colour = Colour(FXCOLOR(SliderHighlight)).withAlpha(0.1f);
            g.setFillType(colour);
            g.fillRoundedRectangle(juce::Rectangle<float>(static_cast<float>(x + (width - SLIDER_THUMB_RADIUS*4) / 2), static_cast<float>(y), static_cast<float>(SLIDER_THUMB_RADIUS * 4), static_cast<float>(height)).expanded(0, SLIDER_THUMB_RADIUS), cornerRadius(20.0f));
        }
	}
	else if (style == Slider::LinearHorizontal)
	{
        const float thumb_radius = 6.5f;
        const float bar_top = (float)y + (float)(height - 3) / 2.0f;

        Colour track_colour = Colour(FXCOLOR(SliderTrack)).withAlpha(0.2f);
        if (!slider.isEnabled())
        {
            track_colour = track_colour.withSaturation(0.0f);
        }

        Colour fill_colour = Colour(FXCOLOR(SliderTrack)).withAlpha(1.0f);
        if (!slider.isEnabled())
        {
            fill_colour = fill_colour.withSaturation(0.0f);
        }

        const Colour handle_colour = handle_disc_colour(slider.isEnabled());
        const Colour handle_dot = handle_dot_colour(slider.isEnabled());

        // Rail first, then the filled part up to the handle. A gap the size of the
        // handle is left around it so it reads as a separate round shape, which is
        // what the light halo in the original artwork was doing.
		g.setFillType(track_colour);
		g.fillRoundedRectangle((float)x, bar_top, (float)width, 3.0f, cornerRadius(CHIP_CORNER_RADIUS));

		g.setFillType(fill_colour);
		g.fillRoundedRectangle((float)x, bar_top,
            jmax(0.0f, sliderPos - (float)x - (thumb_radius + 1.0f)), 3.0f, cornerRadius(CHIP_CORNER_RADIUS));

        draw_round_thumb(g, sliderPos, (float)y + (float)height / 2.0f, thumb_radius, handle_colour, handle_dot);

		if (slider.hasKeyboardFocus(true))
		{
			Colour fill_colour = Colour(FXCOLOR(SliderHighlight)).withAlpha(0.1f);
			g.setFillType(fill_colour);
			g.fillRoundedRectangle(juce::Rectangle<int>(x, y, width, height).expanded(SLIDER_THUMB_RADIUS/2, SLIDER_THUMB_RADIUS/2).toFloat(), cornerRadius(static_cast<float>(height + SLIDER_THUMB_RADIUS) / 2.0f));
		}
	}
	else
	{
		LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
	}
}


namespace
{
	// Box filter from the supersampled buffer straight down to device pixels.
	juce::Image downsampleBox(const juce::Image& src, int target_w, int target_h)
	{
		if (src.isNull() || target_w < 1 || target_h < 1)
		{
			return {};
		}

		const int factor = src.getWidth() / target_w;

		if (factor < 2 || (src.getHeight() / target_h) != factor)
		{
			return src.rescaled(target_w, target_h, juce::Graphics::highResamplingQuality);
		}

		juce::Image out(juce::Image::ARGB, target_w, target_h, true);
		const juce::Image::BitmapData in(src, juce::Image::BitmapData::readOnly);
		juce::Image::BitmapData dst(out, juce::Image::BitmapData::writeOnly);
		const int samples = factor * factor;

		for (int y = 0; y < target_h; ++y)
		{
			for (int x = 0; x < target_w; ++x)
			{
				int a = 0, r = 0, g = 0, b = 0;

				for (int sy = 0; sy < factor; ++sy)
				{
					const auto* row = in.getPixelPointer(x * factor, y * factor + sy);

					for (int sx = 0; sx < factor; ++sx)
					{
						const auto px = reinterpret_cast<const juce::PixelARGB*>(row)[sx];
						a += px.getAlpha();
						r += px.getRed();
						g += px.getGreen();
						b += px.getBlue();
					}
				}

				auto* pixel = reinterpret_cast<juce::PixelARGB*>(dst.getPixelPointer(x, y));
				*pixel = juce::PixelARGB((juce::uint8)(a / samples), (juce::uint8)(r / samples),
										 (juce::uint8)(g / samples), (juce::uint8)(b / samples));
			}
		}

		return out;
	}
}

void FxTheme::drawSupersampled(juce::Graphics& g, int x, int y, int w, int h, float display_scale,
							   const std::function<void(juce::Graphics&)>& paint)
{
	if (paint == nullptr || w < 1 || h < 1)
	{
		return;
	}

	constexpr int supersample = 6;

	const float scale = juce::jmax(1.0f, display_scale);
	const int device_w = juce::jmax(1, juce::roundToInt(static_cast<float>(w) * scale));
	const int device_h = juce::jmax(1, juce::roundToInt(static_cast<float>(h) * scale));
	const float factor = static_cast<float>(supersample) * static_cast<float>(device_w) / static_cast<float>(w);

	juce::Image buffer(juce::Image::ARGB, device_w * supersample, device_h * supersample, true);
	{
		juce::Graphics buffer_graphics(buffer);
		buffer_graphics.addTransform(juce::AffineTransform::scale(factor)
			.translated(-static_cast<float>(x) * factor, -static_cast<float>(y) * factor));
		paint(buffer_graphics);
	}

	const auto image = downsampleBox(buffer, device_w, device_h);

	if (std::abs(scale - 1.0f) < 0.01f)
	{
		g.drawImageAt(image, x, y);
	}
	else
	{
		// Keep one image pixel per device pixel whatever the display scaling is.
		g.drawImageTransformed(image, juce::AffineTransform::scale(1.0f / scale)
			.translated(static_cast<float>(x), static_cast<float>(y)));
	}
}

void FxTheme::drawSmoothDrawable(juce::Graphics& g, juce::Drawable* drawable, juce::Rectangle<float> area)
{
	if (drawable == nullptr || area.getWidth() < 1.0f || area.getHeight() < 1.0f)
	{
		return;
	}

	const int x = juce::roundToInt(area.getX());
	const int y = juce::roundToInt(area.getY());
	const int w = juce::jmax(1, juce::roundToInt(area.getWidth()));
	const int h = juce::jmax(1, juce::roundToInt(area.getHeight()));

	drawSupersampled(g, x, y, w, h, juce::Desktop::getInstance().getGlobalScaleFactor(),
		[drawable, x, y, w, h](juce::Graphics& gg)
	{
		drawable->drawWithin(gg, juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h),
			juce::RectanglePlacement::centred, 1.0f);
	});
}

void FxTheme::drawRotarySlider(Graphics& g, int x, int y, int width, int height, float sliderPos,
								const float rotaryStartAngle, const float rotaryEndAngle, Slider& slider)
{
	if (width <= 0 || height <= 0)
	{
		return;
	}

	auto outline = slider.findColour(Slider::rotarySliderOutlineColourId);
	auto fill = slider.findColour(Slider::rotarySliderFillColourId);
	auto thumb_disc = FxTheme::getThemeMode() == FxThemeMode::Dark && slider.isEnabled()
        ? juce::Colour(0xffd9304f) : fill;
	auto thumb_dot = Colour(0xff0f0f0f);

	if (!slider.isEnabled())
	{
		outline = outline.withSaturation(0.0f);
		fill = fill.withSaturation(0.0f);
		thumb_disc = thumb_disc.withSaturation(0.0f);
	}

	// The knob keeps the original 36 px footprint; the component is a little
	// larger only so the thumb that straddles the arc is not clipped. Everything
	// inside is drawn analytically, which is where the crisper edge comes from.
	constexpr float knob_size = 36.0f;
	const auto bounds = Rectangle<int>(x, y, width, height).toFloat();
	const float radius = knob_size * 0.5f - 2.0f;
	const float line_width = 5.0f;
	const float half_width = line_width * 0.5f;
	const float thumb_size = (float)getSliderThumbRadius(slider);
	const float arc_radius = radius - half_width;
	const float centre_x = bounds.getCentreX();
	const float centre_y = bounds.getCentreY();

	const float to_angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
	float span = rotaryEndAngle - rotaryStartAngle;

	if (std::abs(span) < 0.001f)
	{
		return;
	}

	const bool clockwise = span > 0.0f;
	if (!clockwise)
	{
		span = -span;
	}

	juce::Image canvas(juce::Image::ARGB, width, height, true);
	juce::Image::BitmapData data(canvas, juce::Image::BitmapData::writeOnly);

	auto angle_of = [centre_x, centre_y](float px, float py)
	{
		float a = std::atan2(px - centre_x, centre_y - py);

		if (a < 0.0f)
		{
			a += MathConstants<float>::twoPi;
		}

		return a;
	};

	auto normalise = [](float a)
	{
		while (a < 0.0f)
		{
			a += MathConstants<float>::twoPi;
		}

		while (a >= MathConstants<float>::twoPi)
		{
			a -= MathConstants<float>::twoPi;
		}

		return a;
	};

	// Coverage of the ring between from_angle and to_angle, with round caps.
	auto arc_coverage = [&](float px, float py, float from_angle, float to_angle_in) -> float
	{
		const float dx = px - centre_x;
		const float dy = py - centre_y;
		const float r = std::sqrt(dx * dx + dy * dy);

		float alpha = 0.0f;
		const float span_in = clockwise ? normalise(to_angle_in - from_angle)
										: normalise(from_angle - to_angle_in);
		const float t = clockwise ? normalise(angle_of(px, py) - from_angle)
								  : normalise(from_angle - angle_of(px, py));

		if (span_in > 0.0001f && t <= span_in)
		{
			alpha = pixel_coverage(std::abs(r - arc_radius) - half_width);
		}

		for (float cap_angle : { from_angle, to_angle_in })
		{
			const float cap_x = centre_x + arc_radius * std::sin(cap_angle);
			const float cap_y = centre_y - arc_radius * std::cos(cap_angle);
			const float cap_d = std::sqrt((px - cap_x) * (px - cap_x) + (py - cap_y) * (py - cap_y)) - half_width;
			alpha = jmax(alpha, pixel_coverage(cap_d));
		}

		return alpha;
	};

	const float thumb_radius = thumb_size;
	const float thumb_x = centre_x + arc_radius * std::sin(to_angle);
	const float thumb_y = centre_y - arc_radius * std::cos(to_angle);
	const float dot_radius = jmax(2.0f, thumb_radius * 0.38f);
	const float gap_radius = thumb_radius + 2.0f;

	// The arc is knocked out around the thumb, the same way the original artwork
	// had a light halo that separated the two shapes.
	auto thumb_gap = [thumb_x, thumb_y, gap_radius](float px, float py)
	{
		const float d = std::sqrt((px - thumb_x) * (px - thumb_x) + (py - thumb_y) * (py - thumb_y));
		return 1.0f - pixel_coverage(d - gap_radius);
	};

	for (int py = 0; py < height; ++py)
	{
		for (int px = 0; px < width; ++px)
		{
			const float sx = (float)px + 0.5f;
			const float sy = (float)py + 0.5f;
			const float clearance = thumb_gap(sx, sy);

			blend_pixel(data, px, py, outline, arc_coverage(sx, sy, rotaryStartAngle, rotaryEndAngle) * clearance);
			blend_pixel(data, px, py, fill, arc_coverage(sx, sy, rotaryStartAngle, to_angle) * clearance);
		}
	}

	for (int py = 0; py < height; ++py)
	{
		for (int px = 0; px < width; ++px)
		{
			const float dx = (float)px + 0.5f - thumb_x;
			const float dy = (float)py + 0.5f - thumb_y;
			const float r = std::sqrt(dx * dx + dy * dy);

			blend_pixel(data, px, py, thumb_disc, pixel_coverage(r - thumb_radius));
			blend_pixel(data, px, py, thumb_dot, pixel_coverage(r - dot_radius));
		}
	}

	g.drawImageAt(canvas, x, y);
}

int FxTheme::getSliderThumbRadius(Slider& slider)
{
    if (slider.getSliderStyle() == Slider::Rotary)
    {
        return ROTARY_SLIDER_THUMB_RADIUS;
    }
    else
    {
        return SLIDER_THUMB_RADIUS;
    }
}

Slider::SliderLayout FxTheme::getSliderLayout(Slider& slider)
{
	auto layout = LookAndFeel_V4::getSliderLayout(slider);
	auto style = slider.getSliderStyle();

	if (style == Slider::LinearVertical)
	{
		auto y = layout.sliderBounds.getY() + (SLIDER_THUMB_RADIUS*2);
		auto height = layout.sliderBounds.getHeight() - (SLIDER_THUMB_RADIUS*2);
		layout.sliderBounds.setY(y);
		layout.sliderBounds.setHeight(height);
	}
	else if (style == Slider::LinearHorizontal)
	{
		auto width = layout.sliderBounds.getWidth() - (SLIDER_THUMB_RADIUS*4);
		layout.sliderBounds.setWidth(width);
	}

	return layout;
}

void FxTheme::drawPopupMenuItem(Graphics& g, const juce::Rectangle<int>& area, bool is_separator, bool is_active,
								bool is_highlighted, bool is_ticked, bool has_submenu, const String& text,
								const String& shortcut_key_text, const Drawable* icon, const Colour* text_colour)
{
	LookAndFeel_V4::drawPopupMenuItem(g, area, is_separator, is_active, is_highlighted||is_ticked, is_ticked,
										has_submenu, text, shortcut_key_text, icon, text_colour);
	
	if (is_ticked)
	{
		g.setColour(findColour(PopupMenu::textColourId).withAlpha(1.0f));
		g.drawRect(area.toFloat());
	}
}

void FxTheme::drawPopupMenuUpDownArrowWithOptions(Graphics& g, int width, int height,
	bool is_scroll_up_arrow, const PopupMenu::Options&)
{
	// The stock drawing smears a gradient over the first / last item, which reads as a
	// broken row. Fill the strip opaquely and put a small chevron in it instead.
	g.setColour(findColour(PopupMenu::backgroundColourId));
	g.fillRect(0, 0, width, height);

	const float centre_x = (float) width * 0.5f;
	const float centre_y = (float) height * 0.5f;
	const float half_width = 5.0f;
	const float half_height = 2.6f;

	Path chevron;

	if (is_scroll_up_arrow)
	{
		chevron.startNewSubPath(centre_x, centre_y - half_height);
		chevron.lineTo(centre_x + half_width, centre_y + half_height);
		chevron.lineTo(centre_x - half_width, centre_y + half_height);
	}
	else
	{
		chevron.startNewSubPath(centre_x, centre_y + half_height);
		chevron.lineTo(centre_x + half_width, centre_y - half_height);
		chevron.lineTo(centre_x - half_width, centre_y - half_height);
	}

	chevron.closeSubPath();
	g.setColour(findColour(PopupMenu::textColourId).withAlpha(0.55f));
	g.fillPath(chevron);
}

Font FxTheme::getPopupMenuFont()
{
#if JUCE_MAJOR_VERSION >= 8
	return Font(FontOptions(font_600_).withHeight(font_height_));
#else
	return Font(font_600_).withHeight(font_height_);
#endif
}

void FxTheme::preparePopupMenuWindow(Component& new_window)
{
	new_window.setMouseCursor(MouseCursor::PointingHandCursor);
	auto children = new_window.getChildren();
	for (auto child : children)
	{
		child->setMouseCursor(MouseCursor::PointingHandCursor);
	}
}

void FxTheme::loadFont(String language)
{
    // Follow the stock Windows UI font: Microsoft YaHei, 12 px.
    float height = 12.0f;
    bool bold = false;

    if (const char* experiment = std::getenv("FXSOUND_FONT_EXPERIMENT"))
    {
        String spec(experiment);
        height = spec.upToFirstOccurrenceOf(":", false, false).getFloatValue();
        bold = spec.fromFirstOccurrenceOf(":", false, false).getIntValue() >= 600;
        if (height <= 0.0f)
            height = 12.0f;
    }

    font_height_ = height;

    Typeface::Ptr yahei = Typeface::createSystemTypefaceFor(FontOptions("Microsoft YaHei", height, Font::plain));
    Typeface::Ptr yahei_bold = Typeface::createSystemTypefaceFor(FontOptions("Microsoft YaHei", height, Font::bold));

    if (yahei == nullptr)
    {
        auto& language_info = FxLanguage::find(language);
        yahei = language_info.font_400_file != nullptr
            ? loadTypeface(language_info.font_400_file)
            : Typeface::createSystemTypefaceFor(BinaryData::GilroyRegular_ttf, BinaryData::GilroyRegular_ttfSize);
    }

    if (yahei == nullptr)
    {
        yahei = Typeface::createSystemTypefaceFor(BinaryData::GilroyRegular_ttf, BinaryData::GilroyRegular_ttfSize);
    }

    if (yahei_bold == nullptr)
        yahei_bold = yahei;

    font_400_ = yahei;
    font_600_ = bold ? yahei_bold : yahei;
    font_700_ = yahei_bold;

    setDefaultSansSerifTypeface(font_600_);
}

Font FxTheme::getTextButtonFont(TextButton&, int button_height)
{
#if JUCE_MAJOR_VERSION >= 8
	return Font(FontOptions(font_600_).withHeight(jmin(font_height_, (float)button_height)));
#else
	return Font(font_600_.get()).withHeight(jmin(font_height_, (float)button_height));
#endif
}

Font FxTheme::getNormalFont()
{
#if JUCE_MAJOR_VERSION >= 8
	return Font(FontOptions(font_600_).withHeight(font_height_));
#else
	return Font(font_600_).withHeight(font_height_);
#endif
}

Font FxTheme::getSmallFont()
{
#if JUCE_MAJOR_VERSION >= 8
	return Font(FontOptions(font_600_).withHeight(font_height_));
#else
	return Font(font_600_).withHeight(font_height_);
#endif
}

Font FxTheme::getLabelFont(Label&)
{
#if JUCE_MAJOR_VERSION >= 8
	return Font(FontOptions(font_600_).withHeight(font_height_));
#else
	return Font(font_600_).withHeight(font_height_);
#endif
}

Font FxTheme::getTitleFont()
{
#if JUCE_MAJOR_VERSION >= 8
	return Font(FontOptions(font_600_).withHeight(font_height_));
#else
	return Font(font_600_).withHeight(font_height_);
#endif
}

Typeface::Ptr FxTheme::getDefaultTypeface()
{
    return font_600_;
}

FxThemeMode FxTheme::getThemeMode()
{
	return theme_mode_;
}

void FxTheme::setThemeMode(FxThemeMode theme_mode)
{
	auto& theme = dynamic_cast<FxTheme&>(LookAndFeel::getDefaultLookAndFeel());

	theme_mode_ = theme_mode;

	theme.init();
}

FxCornerStyle FxTheme::getCornerStyle()
{
	return corner_style_;
}

void FxTheme::setCornerStyle(FxCornerStyle corner_style)
{
	corner_style_ = corner_style;
}

float FxTheme::cornerRadius(float rounded_radius)
{
	return corner_style_ == FxCornerStyle::CornerSquare ? 0.0f : rounded_radius;
}

uint32 FxTheme::getColor(FxColor color)
{
	return theme_colors_[theme_mode_][color];
}

const char* FxTheme::getImage(FxImage image)
{
	return theme_images_[theme_mode_][image];
}

const int FxTheme::getImageSize(FxImage image)
{
	return theme_image_sizes_[theme_mode_][image];
}

Rectangle<int> FxTheme::getTooltipBounds(const String& tipText, Point<int> screenPos, Rectangle<int> parentArea)
{
    const TextLayout tl(layoutTooltipText(tipText, Colours::black));

    auto w = (int)(tl.getWidth() + 20.0f);
    auto h = (int)(tl.getHeight() + 12.0f);

    return Rectangle<int>(screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 18) : screenPos.x + 36,
        screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 12) : screenPos.y + 12,
        w, h)
        .constrainedWithin(parentArea);
}

void FxTheme::drawTooltip(Graphics& g, const String& text, int width, int height)
{
    Rectangle<int> bounds(width, height);
    auto cornerSize = cornerRadius(CHIP_CORNER_RADIUS);

    g.setColour(findColour(TooltipWindow::backgroundColourId));
    g.fillRoundedRectangle(bounds.toFloat(), cornerSize);

    g.setColour(findColour(TooltipWindow::outlineColourId));
    g.drawRoundedRectangle(bounds.toFloat().reduced(0.5f, 0.5f), cornerSize, 1.0f);

    layoutTooltipText(text, findColour(TooltipWindow::textColourId))
        .draw(g, bounds.toFloat().reduced(10, 0));
}

void FxTheme::drawButtonBackground(Graphics& g, Button& button, const Colour& background_colour,
								   bool should_draw_button_as_highlighted, bool should_draw_button_as_down)
{
	auto cornerSize = cornerRadius(FxTheme::CONTROL_CORNER_RADIUS);
	auto bounds = button.getLocalBounds().toFloat().reduced(0.5f, 0.5f);

	auto base_colour = background_colour.withMultipliedSaturation(button.hasKeyboardFocus(true) ? 1.3f : 0.9f)
									   .withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.5f);

	if (should_draw_button_as_down || should_draw_button_as_highlighted)
		base_colour = base_colour.contrasting(should_draw_button_as_down ? 0.2f : 0.05f);

	g.setColour(base_colour);
	g.fillRoundedRectangle(bounds, cornerSize);

	g.setColour(button.findColour(ComboBox::outlineColourId));
	g.drawRoundedRectangle(bounds, cornerSize, 1.0f);
}

void FxTheme::drawTickBox(Graphics& g, Component& component, float x, float y, float w, float h,
						  bool ticked, bool, bool, bool)
{
	Rectangle<float> tick_bounds(x, y, w, h);

	g.setColour(component.findColour(ToggleButton::tickDisabledColourId));
	g.drawRoundedRectangle(tick_bounds, cornerRadius(4.0f), 1.0f);

	if (ticked)
	{
		g.setColour(component.findColour(ToggleButton::tickColourId));
		auto tick = getTickShape(0.75f);
		g.fillPath(tick, tick.getTransformToScaleToFit(tick_bounds.reduced(4, 5).toFloat(), false));
	}
}

void FxTheme::drawDocumentWindowTitleBar(DocumentWindow& window, Graphics& g,
										int w, int h, int titleSpaceX, int titleSpaceW,
										const Image* icon, bool drawTitleTextOnLeft)
{
	if (w * h == 0)
		return;

	auto isActive = window.isActiveWindow();

	g.setColour(getCurrentColourScheme().getUIColour(ColourScheme::widgetBackground));
	g.fillAll();

#if JUCE_MAJOR_VERSION >= 8
	Font font(FontOptions{}.withHeight(font_height_).withStyle("plain"));
	g.setFont(font);

	auto textW = static_cast<int>(GlyphArrangement::getStringWidth(font, window.getName()));
#else
	Font font(font_height_, Font::plain);
	g.setFont(font);

	auto textW = font.getStringWidth(window.getName());
#endif
	auto iconW = 0;
	auto iconH = 0;

	if (icon != nullptr)
	{
		iconH = static_cast<int> (font.getHeight());
		iconW = icon->getWidth() * iconH / icon->getHeight() + 4;
	}

	textW = jmin(titleSpaceW, textW + iconW);
	auto textX = drawTitleTextOnLeft ? titleSpaceX
		: jmax(titleSpaceX, (w - textW) / 2);

	if (textX + textW > titleSpaceX + titleSpaceW)
		textX = titleSpaceX + titleSpaceW - textW;

	if (icon != nullptr)
	{
		g.setOpacity(isActive ? 1.0f : 0.6f);
		g.drawImageWithin(*icon, textX, (h - iconH) / 2, iconW, iconH,
			RectanglePlacement::centred, false);
		textX += iconW;
		textW -= iconW;
	}

	if (window.isColourSpecified(DocumentWindow::textColourId) || isColourSpecified(DocumentWindow::textColourId))
		g.setColour(window.findColour(DocumentWindow::textColourId));
	else
		g.setColour(getCurrentColourScheme().getUIColour(ColourScheme::defaultText));

	g.drawText(window.getName(), textX, 0, textW, h, Justification::centredLeft, true);
}

class FxTheme_DocumentWindowButton : public Button
{
public:
	FxTheme_DocumentWindowButton(const String& name, Colour c, const Path& normal, const Path& toggled)
		: Button(name), colour(c), normalShape(normal), toggledShape(toggled)
	{
	}

	void paintButton(Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
	{
		auto background = Colours::grey;

		if (auto* rw = findParentComponentOfClass<ResizableWindow>())
			if (auto lf = dynamic_cast<LookAndFeel_V4*> (&rw->getLookAndFeel()))
				background = lf->getCurrentColourScheme().getUIColour(LookAndFeel_V4::ColourScheme::widgetBackground);

		g.fillAll(background);

		g.setColour((!isEnabled() || shouldDrawButtonAsDown) ? colour.withAlpha(0.6f)
			: colour);

		if (shouldDrawButtonAsHighlighted)
		{
			g.fillAll();
			g.setColour(background);
		}

		auto& p = getToggleState() ? toggledShape : normalShape;

		auto reducedRect = Justification(Justification::centred)
			.appliedToRectangle(Rectangle<int>(12, 12), getLocalBounds())
			.toFloat();

		g.fillPath(p, p.getTransformToScaleToFit(reducedRect, true));
	}

private:
	Colour colour;
	Path normalShape, toggledShape;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FxTheme_DocumentWindowButton)
};

Button* FxTheme::createDocumentWindowButton(int buttonType)
{
	Path shape;
	auto crossThickness = 0.15f;

	if (buttonType == DocumentWindow::closeButton)
	{
		shape.addLineSegment({ 0.0f, 0.0f, 1.0f, 1.0f }, crossThickness);
		shape.addLineSegment({ 1.0f, 0.0f, 0.0f, 1.0f }, crossThickness);

		return new FxTheme_DocumentWindowButton("close", Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f), shape, shape);
	}

	if (buttonType == DocumentWindow::minimiseButton)
	{
		shape.addLineSegment({ 0.0f, 0.5f, 1.0f, 0.5f }, crossThickness);

		return new FxTheme_DocumentWindowButton("minimise", Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f), shape, shape);
	}

	if (buttonType == DocumentWindow::maximiseButton)
	{
		shape.addLineSegment({ 0.5f, 0.0f, 0.5f, 1.0f }, crossThickness);
		shape.addLineSegment({ 0.0f, 0.5f, 1.0f, 0.5f }, crossThickness);

		Path fullscreenShape;
		fullscreenShape.startNewSubPath(45.0f, 100.0f);
		fullscreenShape.lineTo(0.0f, 100.0f);
		fullscreenShape.lineTo(0.0f, 0.0f);
		fullscreenShape.lineTo(100.0f, 0.0f);
		fullscreenShape.lineTo(100.0f, 45.0f);
		fullscreenShape.addRectangle(45.0f, 45.0f, 100.0f, 100.0f);
		PathStrokeType(30.0f).createStrokedPath(fullscreenShape, fullscreenShape);

		return new FxTheme_DocumentWindowButton("maximise", Colour(FXCOLOR(DefaultFill)).withAlpha(1.0f), shape, fullscreenShape);
	}

	jassertfalse;
	return nullptr;
}

TextLayout FxTheme::layoutTooltipText(const String& text, Colour colour) noexcept
{
    const float tooltipFontSize = font_height_;
    const int maxToolTipWidth = 400;

    AttributedString s;
    s.setWordWrap(AttributedString::WordWrap::byWord);
    s.setJustification(Justification::centredLeft);
    s.append(text, getSmallFont().withHeight(tooltipFontSize), colour);

    TextLayout tl;
    tl.createLayout(s, (float)maxToolTipWidth);
    return tl;
}

Typeface::Ptr FxTheme::loadTypeface(String fileName)
{
    int cached_index = loaded_typeface_keys_.indexOf(fileName);
    if (cached_index >= 0)
    {
        return loaded_typefaces_[cached_index];
    }

    Typeface::Ptr typeface;
    MemoryBlock fontBuffer;
    String filePath = File::addTrailingSeparator(File::getCurrentWorkingDirectory().getFullPathName());
    File fontFile = File(filePath+fileName);
    if (fontFile.exists())
    {
        if (fontFile.loadFileAsData(fontBuffer))
        {
            typeface = Typeface::createSystemTypefaceFor(fontBuffer.getData(), fontBuffer.getSize());
        }
    }

    if (typeface != nullptr)
    {
        loaded_typeface_keys_.add(fileName);
        loaded_typefaces_.add(typeface);
    }
    return typeface;
}
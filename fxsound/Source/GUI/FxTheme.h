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

#ifndef FXTHEME_H
#define FXTHEME_H

#include <JuceHeader.h>

//==============================================================================
/*
*/

enum FxThemeMode : int {Dark=0, Light, NumModes};
enum FxCornerStyle : int {CornerSquare=0, CornerRounded, NumCornerStyles};
enum FxColor : int { WindowBackground, WidgetBackground, MenuBackground, Outline, DefaultText, DefaultFill, HighlightedText, HighlightedFill, MenuText,
					 ComboBoxBackground, TextButtonBackground, ImageButton, HintText, ValidTextBorder, InvalidTextBorder, ControlBackground, SliderTrack, SliderHighlight,
					 GraphHigh, GraphLow, EqStart, EqEnd, VerticalSliderLow, MenuHighlightBackground, PanelBackground, RowOutline, SelectedRowOutline, NumColors};
enum FxImage : int { DefaultLogo, HighlightedLogo, IconLogo,
					 PowerOnButton, PowerOffButton, DonateButton, DonateButtonHover, MenuButton, MenuButtonHover,
					 MinimizeButton, MinimizeButtonHover, MaximizeButton, MaximizeButtonHover, MinimizeWindowButton, MinimizeWindowButtonHover,
					 FlipButton, FlipButtonHover, RestoreDefaultsButton, RestoreDefaultsButtonHover, RemoveButton,
					 ArrowNext, ArrowNextBW, ArrowPrev, ArrowPrevBW, ArrowUpSelected, ArrowUp, ArrowDownSelected, ArrowDown, DropDownArrow, DropDownArrowHover, DropDownArrowGrey,
	                 SliderThumb, SliderThumbBW, NumImages };

class FxTheme : public LookAndFeel_V4
{
public:
    static constexpr int WINDOW_CORNER_RADIUS = 21;          // layout padding, unchanged by the draw radius
    static constexpr float WINDOW_CORNER_RADIUS_DRAW = 12.0f; // visible window corner radius
    static constexpr float PANEL_CORNER_RADIUS = 4.0f;        // cards and panels
    static constexpr float CONTROL_CORNER_RADIUS = 4.0f;      // combo boxes, inputs
    static constexpr float NAV_CORNER_RADIUS = 6.0f;          // settings navigation tiles
    static constexpr float CHIP_CORNER_RADIUS = 3.0f;         // hotkey chips, tooltips
    static constexpr float NOTIFICATION_CORNER_RADIUS = 10.0f;// notification banner
	static constexpr int TITLE_BAR_HEIGHT = 57;
	static constexpr int SLIDER_THUMB_RADIUS = 8;
    static constexpr int ROTARY_SLIDER_THUMB_RADIUS = 5;
	static constexpr int COMBOBOX_BUTTON_SIZE = 18;
	static constexpr int COMBOBOX_BUTTON_MARGIN = 6;

	// Corner style of the whole UI: square (default) or the original rounded look
	static FxCornerStyle getCornerStyle();
	static void setCornerStyle(FxCornerStyle corner_style);
	// Maps a rounded-look radius to the active style: unchanged for the original
	// rounded look, 0 when the square-corner style is active.
	static float cornerRadius(float rounded_radius);

	// Draws a small vector drawable through the CPU resampler: the window back
	// end on some machines blits images without filtering, which turns round
	// thumbs and knob arcs into stair steps there.
	static void drawSmoothDrawable(juce::Graphics& g, juce::Drawable* drawable, juce::Rectangle<float> area);

	// Fills a six times larger buffer with the shape, box filters it down to device
	// pixels on the CPU and blits the result 1:1. The window back end therefore
	// never has to resample anything, which is what turned the round thumbs and the
	// knob arcs into stair steps on machines whose blitter does not filter.
	static void drawSupersampled(juce::Graphics& g, int x, int y, int w, int h, float display_scale,
								 const std::function<void(juce::Graphics&)>& paint);

	FxTheme();
	~FxTheme() = default;

	LookAndFeel_V4::ColourScheme getFxColourScheme();

	Label* createComboBoxTextBox(ComboBox& box) override;
	Font getComboBoxFont(ComboBox& box) override;

	// The preset list sits in a wide combo box, but the menu itself only needs the
	// room of its longest entry; the stock look-and-feel stretches it to the full
	// width of the box.
#if JUCE_MAJOR_VERSION >= 7
	PopupMenu::Options getOptionsForComboBoxPopupMenu(ComboBox& box, Label& label) override;
#endif

	static constexpr int COMBOBOX_POPUP_MIN_WIDTH = 210;
	static constexpr int COMBOBOX_POPUP_ITEM_HEIGHT = 26;

	void drawPopupMenuUpDownArrowWithOptions(Graphics& g, int width, int height,
		bool is_scroll_up_arrow, const PopupMenu::Options& options) override;
	void positionComboBoxText(ComboBox& box, Label& label) override;
	void drawComboBox(Graphics& g, int width, int height, bool,
						int, int, int, int, ComboBox& box) override;
	void drawComboBoxTextWhenNothingSelected(Graphics&, ComboBox&, Label&) override;

	void drawLinearSlider(Graphics& g, int x, int y, int width, int height,
							float sliderPos, float minSliderPos, float maxSliderPos,
							const Slider::SliderStyle style, Slider& slider) override;
    void drawRotarySlider(Graphics&, int x, int y, int width, int height,
                            float sliderPosProportional, float rotaryStartAngle,
                            float rotaryEndAngle, Slider&) override;
	int getSliderThumbRadius(Slider& slider) override;
	Slider::SliderLayout getSliderLayout(Slider& slider);

	void drawPopupMenuItem(Graphics& g, const juce::Rectangle<int>& area, bool is_separator, bool is_active,
						   bool is_highlighted, bool is_ticked, bool has_submenu, const String& text,
						   const String& shortcut_key_text, const Drawable* icon, const Colour* text_colour) override;
	Font getPopupMenuFont() override;
	void preparePopupMenuWindow(Component& new_window) override;

	Font getTextButtonFont(TextButton&, int button_height) override;

	void drawButtonBackground(Graphics&, Button&, const Colour& backgroundColour,
							  bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
	void drawTickBox(Graphics&, Component&, float x, float y, float w, float h,
					 bool ticked, bool isEnabled, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    juce::Rectangle<int> getTooltipBounds(const String& tipText, Point<int> screenPos, juce::Rectangle<int> parentArea) override;
    void drawTooltip(Graphics&, const String& text, int width, int height) override;

	void drawDocumentWindowTitleBar(DocumentWindow& window, Graphics& g, int w, int h, int titleSpaceX, int titleSpaceW,
									   const Image* icon, bool drawTitleTextOnLeft) override;
	Button* createDocumentWindowButton(int buttonType) override;

    void loadFont(String language);
	Font getNormalFont();
	Font getSmallFont();
	Font getTitleFont();
	Font getLabelFont(Label&) override;
    Typeface::Ptr getDefaultTypeface();

    // Loads a typeface from a font file in the app's working directory
    // (used for languages that need a font other than the built-in Gilroy),
    // or nullptr if the file doesn't exist.
    Typeface::Ptr loadTypeface(String fileName);

	static FxThemeMode getThemeMode();
	static void setThemeMode(FxThemeMode theme_mode);
	static uint32 getColor(FxColor color);
	static const char* getImage(FxImage image);
	static const int getImageSize(FxImage image);

private:
	void init();

    TextLayout layoutTooltipText(const String& text, Colour colour) noexcept;

	std::unique_ptr<Drawable> drop_down_arrow_;
	std::unique_ptr<Drawable> drop_down_arrow_hover_;
	std::unique_ptr<Drawable> slider_thumb_;
    std::unique_ptr<Drawable> drop_down_arrow_grey_;
    std::unique_ptr<Drawable> slider_thumb_grey_;

	float font_height_ = 12.0f;
	String font_family_ = "Microsoft YaHei";
	int font_weight_ = 400;
	Font uiFont(float height);
	Typeface::Ptr font_400_;
	Typeface::Ptr font_600_;
	Typeface::Ptr font_700_;

	StringArray loaded_typeface_keys_;
	Array<Typeface::Ptr> loaded_typefaces_;

	static const uint32 theme_colors_[FxThemeMode::NumModes][FxColor::NumColors];
	static const char* theme_images_[FxThemeMode::NumModes][FxImage::NumImages];
	static const int theme_image_sizes_[FxThemeMode::NumModes][FxImage::NumImages];
	static FxThemeMode theme_mode_;
	static FxCornerStyle corner_style_;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FxTheme)
};

#define FXCOLOR(color) (FxTheme::getColor(FxColor::color))
#define FXIMAGE(image) (FxTheme::getImage(FxImage::image))
#define FXIMAGESIZE(image) (FxTheme::getImageSize(FxImage::image))

#endif

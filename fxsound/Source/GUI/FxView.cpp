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

#include "FxView.h"
#include "FxController.h"

FxView::FxView() : undo_button_("presetUndoButton", DrawableButton::ButtonStyle::ImageFitted)
{
	FxModel::getModel().addListener(this);

	setUndoButtonImages();
	undo_button_.setMouseCursor(MouseCursor::PointingHandCursor);
	undo_button_.setWantsKeyboardFocus(true);
	undo_button_.setTooltip(TRANS("Undo Preset Changes"));
	undo_button_.onClick = []() { FxController::getInstance().undoPreset(); };

	preset_list_.setJustificationType(Justification::centredLeft);
	preset_list_.setTextWhenNoChoicesAvailable(L"");
	preset_list_.setSize(LIST_WIDTH, LIST_HEIGHT);
	preset_list_.setDescription(TRANS("Preset List"));
	preset_list_.setWantsKeyboardFocus(true);
	addAndMakeVisible(&preset_list_);
	preset_list_.addListener(this);
	preset_list_.addMouseListener(this, true);

	endpoint_list_.setJustificationType(Justification::centredLeft);
	endpoint_list_.setTextWhenNoChoicesAvailable(L"");
	endpoint_list_.setSize(LIST_WIDTH, LIST_HEIGHT);
	endpoint_list_.setDescription(TRANS("Playback Device List"));
	endpoint_list_.setWantsKeyboardFocus(true);
	addAndMakeVisible(&endpoint_list_);
	endpoint_list_.addListener(this);
	endpoint_list_.addMouseListener(this, true);
	endpoint_list_.onShowPopup = []() {
		FxController::getInstance().checkDeviceChanges();
		};

    addChildComponent(&error_notification_);
}

FxView::~FxView()
{
	FxModel::getModel().removeListener(this);
}

void FxView::showErrorNotification(bool show)
{
    if (show)
    {
        error_notification_.setMessage(TRANS("FxSound is unable to play processed audio through the selected output device.\nAnother application could be using it in exclusive mode or the device could be\ndisconnected. To disable exclusive mode follow these "),
            { TRANS("steps."), "https://www.fxsound.com/learning-center/no-sound-with-fxsound-realtek" });
        auto component_bounds = endpoint_list_.getBounds();
        auto x = component_bounds.getX() - (FxNotification::MAX_WIDTH - component_bounds.getWidth());
        component_bounds.setX(x);
        component_bounds.setY(component_bounds.getBottom() + 5);
        component_bounds.setWidth(FxNotification::MAX_WIDTH);
        component_bounds.setHeight(FxNotification::MAX_HEIGHT);
        error_notification_.setBounds(component_bounds);
        error_notification_.showMessage(false);
    }
    else
    {
        error_notification_.setVisible(false);
    }
}

void FxView::showPresetListForPreview()
{
	preset_list_.showPopupForPreview();

	auto dump_path = SystemStats::getEnvironmentVariable("FXSOUND_UI_PREVIEW_DUMP_POPUP", "");
	if (dump_path.isEmpty())
		return;

	// Width of the list the way PopupMenu lays it out: the widest item, but never less
	// than the minimum width asked for by the look-and-feel, plus the menu border.
	auto& look_and_feel = getLookAndFeel();
	auto* label = dynamic_cast<Label*>(preset_list_.getChildComponent(0));
	if (label == nullptr)
		return;
	auto options = look_and_feel.getOptionsForComboBoxPopupMenu(preset_list_, *label);

	int list_width = 0;
	for (int i = 0; i < preset_list_.getNumItems(); i++)
	{
		int item_width = 0, item_height = 0;
		look_and_feel.getIdealPopupMenuItemSizeWithOptions(preset_list_.getItemText(i),
			false, options.getStandardItemHeight(), item_width, item_height, options);
		list_width = jmax(list_width, item_width);
	}
	list_width = jmax(list_width, options.getMinimumWidth());
	list_width += look_and_feel.getPopupMenuBorderSizeWithOptions(options) * 2;

	StringArray lines;
	lines.add("preset items: " + String(preset_list_.getNumItems()));
	lines.add("preset box width: " + String(preset_list_.getWidth()));
	lines.add("list minimum width: " + String(options.getMinimumWidth()));
	lines.add("list width now: " + String(list_width)
		+ " (with the stock look-and-feel: " + String(preset_list_.getWidth()) + ")");
	const int list_height = preset_list_.getNumItems() * options.getStandardItemHeight()
		+ look_and_feel.getPopupMenuBorderSizeWithOptions(options) * 2;
	auto* display = Desktop::getInstance().getDisplays().getPrimaryDisplay();
	const int screen_height = display != nullptr ? display->userArea.getHeight() : 0;
	lines.add("list height now: " + String(list_height) + " (screen " + String(screen_height)
		+ "), needs scrolling: " + (list_height > screen_height ? "yes" : "no"));

	// Wheel over the closed box walks the list; check the stepping itself here.
	const int before_index = preset_list_.getSelectedItemIndex();
	preset_list_.previewStepSelection(1);
	const int after_index = preset_list_.getSelectedItemIndex();
	preset_list_.previewStepSelection(-1);
	lines.add("wheel step: " + String(before_index) + " -> " + String(after_index)
		+ " -> " + String(preset_list_.getSelectedItemIndex()));

	lines.add("desktop components right after opening:");
	auto append_desktop = [&lines]()
	{
		auto& desktop = Desktop::getInstance();
		for (int i = 0; i < desktop.getNumComponents(); i++)
		{
			auto* component = desktop.getComponent(i);
			if (component == nullptr)
				continue;
			lines.add("  " + String(i) + ": " + component->getBounds().toString()
				+ (component->isVisible() ? " visible" : " hidden"));
		}
	};
	append_desktop();

	File(dump_path).replaceWithText(lines.joinIntoString("\n"));

	// Look again a little later: the menu window may only be added to the desktop after
	// the current message has been handled.
	auto late_path = File(dump_path).getSiblingFile(File(dump_path).getFileNameWithoutExtension() + "-late.txt");
	Timer::callAfterDelay(400, [late_path]() mutable
	{
		StringArray late_lines;
		auto& desktop = Desktop::getInstance();
		for (int i = 0; i < desktop.getNumComponents(); i++)
		{
			auto* component = desktop.getComponent(i);
			if (component == nullptr)
				continue;
			late_lines.add(String(i) + ": " + component->getBounds().toString()
				+ (component->isVisible() ? " visible" : " hidden"));
		}
		late_path.replaceWithText(late_lines.joinIntoString("\n"));
	});
}

void FxView::updatePresetButton()
{
	preset_list_.setButton(FxModel::getModel().isPresetModified() ? &undo_button_ : nullptr);
}

void FxView::setUndoButtonImages()
{
	undo_image_ = Drawable::createFromImageData(FXIMAGE(RestoreDefaultsButton), FXIMAGESIZE(RestoreDefaultsButton));
	undo_hover_image_ = Drawable::createFromImageData(FXIMAGE(RestoreDefaultsButtonHover), FXIMAGESIZE(RestoreDefaultsButtonHover));
	undo_button_.setImages(undo_image_.get(), undo_hover_image_.get());
}

void FxView::lookAndFeelChanged()
{
	// Undo button may not be attached to the preset list, so reload its theme images here
	setUndoButtonImages();
}

void FxView::comboBoxChanged(ComboBox* combobox)
{
	auto index = combobox->getSelectedItemIndex();
	if (index >= 0 && index < combobox->getNumItems())
	{
		if (combobox == &preset_list_)
		{
			FxController::getInstance().setPreset(index);
		}
		else if (combobox == &endpoint_list_)
		{
			FxController::getInstance().setOutput(index, false);
		}
	}
}

void FxView::modelChanged(FxModel::Event model_event)
{
	if (model_event == FxModel::Event::OutputListUpdated)
	{
		auto output_devices = FxModel::getModel().getOutputDevices();

		endpoint_list_.clear(NotificationType::dontSendNotification);
		int id = 1;
		for (auto device : output_devices)
		{
			endpoint_list_.addItem(device.deviceFriendlyName.c_str(), id);
			if (device.deviceNumChannel < 2)
			{
				endpoint_list_.setItemEnabled(id, false);
			}

			id++;
		}
	}

	if (model_event == FxModel::Event::OutputSelected)
	{
		endpoint_list_.setSelectedId(FxModel::getModel().getSelectedOutputIndex() + 1, NotificationType::dontSendNotification);

        if (endpoint_list_.getError())
        {
            showErrorNotification(true);
        }
        else
        {
            showErrorNotification(false);
        }
	}

    if (model_event == FxModel::Event::OutputError)
    {
        if (!FxController::getInstance().isPlaybackDeviceAvailable())
        {
            endpoint_list_.setItemEnabled(FxModel::getModel().getSelectedOutputIndex() + 1, false);
            endpoint_list_.setError(true);
        }
        else
        {
            endpoint_list_.setItemEnabled(FxModel::getModel().getSelectedOutputIndex() + 1, true);
            endpoint_list_.setError(false);
            error_notification_.setVisible(false);
        }
    }
	
	if (model_event == FxModel::Event::PresetSelected)
	{
		preset_list_.setSelectedId(FxModel::getModel().getSelectedPreset() + 1, NotificationType::dontSendNotification);
		updatePresetButton();
	}

	if (model_event == FxModel::Event::PresetListUpdated)
	{
		preset_list_.clear(NotificationType::dontSendNotification);
		
		auto count = FxModel::getModel().getPresetCount();
		auto preset_type = FxModel::PresetType::AppPreset;
		for (auto i=0; i<count; i++)
		{
			auto preset = FxModel::getModel().getPreset(i);
			if (preset_type != preset.type)
			{
				preset_list_.addSeparator();
				preset_type = preset.type;
			}

			auto name = FxController::getInstance().translatePresetName(preset.name);
			if (preset.modified)
			{
				name += L" *";
			}
			preset_list_.addItem(name, i+1);
		}

		preset_list_.setSelectedId(FxModel::getModel().getSelectedPreset() + 1, NotificationType::dontSendNotification);
		updatePresetButton();
	}

	if (model_event == FxModel::Event::PresetModified)
	{
		auto& model = FxModel::getModel();
		auto selected = model.getSelectedPreset();
		auto preset = model.getPreset(selected);
		if (preset.name.isEmpty())
		{
			return;
		}

		updatePresetButton();

		// Display names are translated, so the "modified" refresh has to go through
		// the same translation the list build uses - otherwise the Chinese UI falls
		// back to the English preset name as soon as a knob is moved.
		auto display_name = FxController::getInstance().translatePresetName(preset.name);

		if (model.isPresetModified(selected))
		{
			preset_list_.changeItemText(selected + 1, display_name + L" *");
			if (!preset_list_.isPopupActive())
			{
				preset_list_.setText(display_name + L" *", NotificationType::dontSendNotification);
			}
		}
		else
		{
			preset_list_.changeItemText(selected + 1, display_name);
			if (!preset_list_.isPopupActive())
			{
				preset_list_.setText(display_name, NotificationType::dontSendNotification);
			}
		}
		
		return;
	}
}

void FxView::mouseEnter(const MouseEvent&)
{
	preset_list_.highlightText(preset_list_.isMouseOver(true));
	endpoint_list_.highlightText(endpoint_list_.isMouseOver(true));

    if (endpoint_list_.getError() && (endpoint_list_.isMouseOver(true) || error_notification_.isMouseOver(true)))
    {   
        showErrorNotification(true);
    }
    else 
    {
        showErrorNotification(false);
    }
}

void FxView::mouseExit(const MouseEvent&)
{
	preset_list_.highlightText(preset_list_.isMouseOver(true));
	endpoint_list_.highlightText(endpoint_list_.isMouseOver(true));
}
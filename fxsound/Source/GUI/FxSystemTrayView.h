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

#ifndef FXSYSTEMTRAYVIEW_H
#define FXSYSTEMTRAYVIEW_H

#include <JuceHeader.h>
#include "FxModel.h"
#include "FxController.h"
#include "FxNotification.h"
#include "FxSettingsDialog.h"

//==============================================================================
/*
*/

class FxSystemTrayView : public Component, public FxModel::Listener
{
public:
	FxSystemTrayView();
    ~FxSystemTrayView();

	void modelChanged(FxModel::Event model_event) override;
	void setStatus(bool power, bool processing);
	Point<int> getSystemTrayWindowPosition(int width, int height);

	// Re-registers the tray icon from scratch. Explorer can drop an icon when it
	// restarts, so the window-close path calls this to make sure the icon is really
	// there once the main window is hidden.
	void restoreIcon();

	// False while Shell_NotifyIcon refused to create the icon. The close path must
	// not hide the only window in that state, or the app becomes invisible.
	bool isIconAvailable() const { return tray_icon_added_; }

private:
	static constexpr int MENU_ID_OPEN = 1;
	static constexpr int MENU_ID_POWER = 2;
	static constexpr int MENU_ID_SETTINGS = 3;
    static constexpr int MENU_ID_DONATE = 4;
	static constexpr int MENU_ID_EXIT = 5;
	static constexpr int PRESET_MENU_ID_START = 101;
	static constexpr int OUTPUT_MENU_ID_START = 201;
	static constexpr int WMAPP_FXTRAYICON = WM_APP + 1;
	// The tray icon is identified by this window plus a plain id, never by a GUID:
	// a fixed GUID can already be owned by another install and then NIM_ADD is
	// rejected with E_FAIL, which leaves the app running without any icon.
	static constexpr UINT TRAY_ICON_ID = 1;

	static LRESULT CALLBACK wndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

	void addIcon();
	void showContextMenu();
	void addOutputDeviceMenu(PopupMenu* context_menu);
	void showNotification();
	String getTruncatedText(const String& text, int max_length);

	bool custom_notification_;
	FxNotification notification_;
	WNDPROC componentWndProc_;
	UINT taskbar_created_message_;
	bool tray_icon_added_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FxSystemTrayView)
};

#endif
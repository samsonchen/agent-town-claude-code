#include "town_window.h"

#include <godot_cpp/core/class_db.hpp>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <wtsapi32.h>

using namespace godot;

namespace {

constexpr UINT_PTR SUBCLASS_ID = 0x70776E; // "twn"

// The office window is kept off the taskbar by being owned by a hidden window: Windows gives an
// owned window no taskbar button. (Until Windows app 1.0.13 it had the tool-window style instead,
// whose title bar has only a close button, so the window could not be maximized.)
LONG_PTR owned_ex_style(LONG_PTR ex) {
	return ex & ~static_cast<LONG_PTR>(WS_EX_APPWINDOW | WS_EX_TOOLWINDOW);
}

// No minimize button: a minimized window with no taskbar button would be hard to find again (the
// tray icon brings the window back, and closing it hides it).
LONG_PTR owned_style(LONG_PTR style) {
	return style & ~static_cast<LONG_PTR>(WS_MINIMIZEBOX);
}

// The hidden owner, made once.
HWND hidden_owner() {
	static HWND owner = nullptr;
	if (owner == nullptr || !IsWindow(owner)) {
		owner = CreateWindowExW(0, L"STATIC", L"agent-town owner", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr,
				GetModuleHandleW(nullptr), nullptr);
	}
	return owner;
}

// Godot rebuilds the window's styles when its own flags change (always on top, borderless …),
// which could bring the taskbar button or the minimize button back. This keeps them out in every
// such change, and turns a minimize (Win+Down) into nothing.
LRESULT CALLBACK keep_off_taskbar(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
	if (msg == WM_STYLECHANGING && wp == static_cast<WPARAM>(GWL_EXSTYLE)) {
		STYLESTRUCT *s = reinterpret_cast<STYLESTRUCT *>(lp);
		s->styleNew = static_cast<DWORD>(owned_ex_style(s->styleNew));
	} else if (msg == WM_STYLECHANGING && wp == static_cast<WPARAM>(GWL_STYLE)) {
		STYLESTRUCT *s = reinterpret_cast<STYLESTRUCT *>(lp);
		s->styleNew = static_cast<DWORD>(owned_style(s->styleNew));
	} else if (msg == WM_SYSCOMMAND && (wp & 0xFFF0) == SC_MINIMIZE) {
		return 0;
	} else if (msg == WM_NCDESTROY) {
		RemoveWindowSubclass(h, keep_off_taskbar, id);
	}
	return DefSubclassProc(h, msg, wp, lp);
}

// GUID_SESSION_DISPLAY_STATUS from winnt.h, defined here: the header only declares it unless
// INITGUID is set, and no import library is sure to hold it.
const GUID SESSION_DISPLAY_STATUS = { 0x2b84c20e, 0xad23, 0x4ddf, { 0x93, 0xdb, 0x05, 0xff, 0xbd, 0x7e, 0xfc, 0xa5 } };

// What the session watcher has heard: Windows tells a window about these only by messages.
bool session_locked = false;
bool session_disconnected = false;
bool display_off = false;

LRESULT CALLBACK session_watch_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
	if (msg == WM_WTSSESSION_CHANGE) {
		switch (wp) {
			case WTS_SESSION_LOCK:
				session_locked = true;
				break;
			case WTS_SESSION_UNLOCK:
				session_locked = false;
				break;
			case WTS_CONSOLE_DISCONNECT:
			case WTS_REMOTE_DISCONNECT:
				session_disconnected = true;
				break;
			case WTS_CONSOLE_CONNECT:
			case WTS_REMOTE_CONNECT:
				session_disconnected = false;
				break;
			default:
				break;
		}
		return 0;
	}
	if (msg == WM_POWERBROADCAST && wp == PBT_POWERSETTINGCHANGE) {
		const POWERBROADCAST_SETTING *s = reinterpret_cast<const POWERBROADCAST_SETTING *>(lp);
		if (s != nullptr && IsEqualGUID(s->PowerSetting, SESSION_DISPLAY_STATUS) && s->DataLength >= sizeof(DWORD)) {
			// 0 off, 1 on, 2 dimmed (a dimmed display can still be seen).
			display_off = *reinterpret_cast<const DWORD *>(s->Data) == 0;
		}
		return TRUE;
	}
	return DefWindowProcW(h, msg, wp, lp);
}

// A hidden window, made once, that hears about the session being locked or disconnected and the
// display turning off. Godot's message loop on the main thread delivers its messages. Windows sends
// the display's state at once on registering; the session is taken as unlocked and connected then
// (the app starts in a session someone is using) unless Windows says otherwise.
void watch_session() {
	static bool tried = false;
	if (tried) {
		return;
	}
	tried = true;
	WNDCLASSW wc = {};
	wc.lpfnWndProc = session_watch_proc;
	wc.hInstance = GetModuleHandleW(nullptr);
	wc.lpszClassName = L"AgentTownSessionWatch";
	RegisterClassW(&wc);
	HWND w = CreateWindowExW(0, wc.lpszClassName, L"agent-town session watch", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr,
			wc.hInstance, nullptr);
	if (w == nullptr) {
		return;
	}
	WTSRegisterSessionNotification(w, NOTIFY_FOR_THIS_SESSION);
	RegisterPowerSettingNotification(w, &SESSION_DISPLAY_STATUS, DEVICE_NOTIFY_WINDOW_HANDLE);
	// The lock state now, in case the app starts while the session is locked.
	WTSINFOEXW *info = nullptr;
	DWORD bytes = 0;
	if (WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION, WTSSessionInfoEx,
				reinterpret_cast<LPWSTR *>(&info), &bytes) && info != nullptr) {
		if (info->Level == 1) {
			session_locked = info->Data.WTSInfoExLevel1.SessionFlags == WTS_SESSIONSTATE_LOCK;
		}
		WTSFreeMemory(info);
	}
}

} // namespace

void TownWindow::_bind_methods() {
	ClassDB::bind_static_method("TownWindow", D_METHOD("hide_from_taskbar", "hwnd"), &TownWindow::hide_from_taskbar);
	ClassDB::bind_static_method("TownWindow", D_METHOD("is_hidden_from_taskbar", "hwnd"), &TownWindow::is_hidden_from_taskbar);
	ClassDB::bind_static_method("TownWindow", D_METHOD("set_shown", "hwnd", "shown"), &TownWindow::set_shown);
	ClassDB::bind_static_method("TownWindow", D_METHOD("is_shown", "hwnd"), &TownWindow::is_shown);
	ClassDB::bind_static_method("TownWindow", D_METHOD("show_without_focus", "hwnd"), &TownWindow::show_without_focus);
	ClassDB::bind_static_method("TownWindow", D_METHOD("set_owner", "hwnd", "owner_hwnd"), &TownWindow::set_owner);
	ClassDB::bind_static_method("TownWindow", D_METHOD("get_owner", "hwnd"), &TownWindow::get_owner);
	ClassDB::bind_static_method("TownWindow", D_METHOD("unseen_reasons", "hwnd"), &TownWindow::unseen_reasons);
}

// Windows gives no taskbar button to an owned window. The change only takes effect on the taskbar
// when the window is shown again, so a visible window is hidden and shown around it.
bool TownWindow::hide_from_taskbar(int64_t hwnd) {
	HWND h = reinterpret_cast<HWND>(hwnd);
	HWND owner = hidden_owner();
	if (!IsWindow(h) || owner == nullptr) {
		return false;
	}
	SetWindowSubclass(h, keep_off_taskbar, SUBCLASS_ID, 0); // a second call only updates it
	LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
	LONG_PTR style = GetWindowLongPtrW(h, GWL_STYLE);
	if (GetWindow(h, GW_OWNER) == owner && owned_ex_style(ex) == ex && owned_style(style) == style) {
		return true;
	}
	bool visible = IsWindowVisible(h) != FALSE;
	if (visible) {
		ShowWindow(h, SW_HIDE);
	}
	SetWindowLongPtrW(h, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(owner));
	SetWindowLongPtrW(h, GWL_EXSTYLE, owned_ex_style(ex));
	SetWindowLongPtrW(h, GWL_STYLE, owned_style(style));
	SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
	if (visible) {
		ShowWindow(h, SW_SHOWNA);
	}
	return true;
}

// No taskbar button: owned and without WS_EX_APPWINDOW, or a tool window.
bool TownWindow::is_hidden_from_taskbar(int64_t hwnd) {
	HWND h = reinterpret_cast<HWND>(hwnd);
	if (!IsWindow(h)) {
		return false;
	}
	LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
	return (ex & WS_EX_TOOLWINDOW) != 0 || (GetWindow(h, GW_OWNER) != nullptr && (ex & WS_EX_APPWINDOW) == 0);
}

// Godot cannot hide its main window; this hides or shows it the Windows way.
void TownWindow::set_shown(int64_t hwnd, bool shown) {
	HWND h = reinterpret_cast<HWND>(hwnd);
	if (!IsWindow(h)) {
		return;
	}
	if (shown) {
		ShowWindow(h, IsIconic(h) ? SW_RESTORE : SW_SHOW);
		SetForegroundWindow(h);
	} else {
		ShowWindow(h, SW_HIDE);
	}
}

bool TownWindow::is_shown(int64_t hwnd) {
	HWND h = reinterpret_cast<HWND>(hwnd);
	return IsWindow(h) && IsWindowVisible(h) != FALSE;
}

// Shows a hidden window where it was, without activating it, so whatever the user is typing in
// keeps the focus (the office coming back when a session opens).
void TownWindow::show_without_focus(int64_t hwnd) {
	HWND h = reinterpret_cast<HWND>(hwnd);
	if (IsWindow(h)) {
		ShowWindow(h, SW_SHOWNA);
	}
}

// Makes `owner_hwnd` the owner of `hwnd`: Windows then keeps the window above its owner, also when
// the owner is always on top and is clicked (Godot's transient windows get no owner). An owned
// window has no taskbar button of its own. 0 removes the owner.
bool TownWindow::set_owner(int64_t hwnd, int64_t owner_hwnd) {
	HWND h = reinterpret_cast<HWND>(hwnd);
	HWND owner = reinterpret_cast<HWND>(owner_hwnd);
	if (!IsWindow(h) || (owner != nullptr && !IsWindow(owner)) || owner == h) {
		return false;
	}
	SetWindowLongPtrW(h, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(owner));
	return true;
}

int64_t TownWindow::get_owner(int64_t hwnd) {
	HWND h = reinterpret_cast<HWND>(hwnd);
	return IsWindow(h) ? reinterpret_cast<int64_t>(GetWindow(h, GW_OWNER)) : 0;
}

// Why no one can see the window now, as UNSEEN_* bits; 0 when nothing stops it being seen (it may
// still be minimized, hidden or covered: GDScript knows the first two, and Windows does not say
// when a window is covered). The first call starts the session watcher. Cheap enough to call
// every frame: one DWM query and three flags.
int64_t TownWindow::unseen_reasons(int64_t hwnd) {
	watch_session();
	int64_t why = 0;
	HWND h = reinterpret_cast<HWND>(hwnd);
	DWORD cloaked = 0;
	if (IsWindow(h) && SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0) {
		why |= UNSEEN_CLOAKED;
	}
	if (session_locked) {
		why |= UNSEEN_LOCKED;
	}
	if (display_off) {
		why |= UNSEEN_DISPLAY_OFF;
	}
	if (session_disconnected) {
		why |= UNSEEN_DISCONNECTED;
	}
	return why;
}

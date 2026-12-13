// TownWindow: the few Windows calls GDScript cannot make. See docs/windows/architecture.md.
#pragma once

#include <godot_cpp/classes/object.hpp>

namespace godot {

class TownWindow : public Object {
	GDCLASS(TownWindow, Object)

protected:
	static void _bind_methods();

public:
	// `hwnd` is DisplayServer.window_get_native_handle(DisplayServer.WINDOW_HANDLE, window_id).
	static bool hide_from_taskbar(int64_t hwnd);
	static bool is_hidden_from_taskbar(int64_t hwnd);
	static void set_shown(int64_t hwnd, bool shown);
	static bool is_shown(int64_t hwnd);
	static void show_without_focus(int64_t hwnd);
	static bool set_owner(int64_t hwnd, int64_t owner_hwnd);
	static int64_t get_owner(int64_t hwnd);
	static int64_t unseen_reasons(int64_t hwnd);

	// The bits of unseen_reasons: why no one can see the window now.
	enum Unseen {
		UNSEEN_CLOAKED = 1, // on another virtual desktop (or cloaked by Windows for another reason)
		UNSEEN_LOCKED = 2, // the session is locked
		UNSEEN_DISPLAY_OFF = 4, // the session's display is off
		UNSEEN_DISCONNECTED = 8, // the session is disconnected (Remote Desktop closed, or switched user)
	};
};

} // namespace godot

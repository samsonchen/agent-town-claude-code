class_name OfficeVisibility
extends RefCounted
## Draws the office only while it can be seen (docs/spec.md → Drawing only while seen). A second
## after no window of the app can be seen, drawing stops and the main loop slows to about 10 steps
## a second; it starts again at once when one can be seen. The town carries on: events are
## applied, tweens and trips run on and sounds play, so nothing needs catching up afterwards.
## Port of `OfficeVisibility` in app/macos/Sources/AgentTown/Visibility.swift.
##
## Godot already skips drawing a minimized window, but loops about 145 times a second doing it, and
## it draws a hidden window (the app hides itself when no session is open) as if it were shown.

const PAUSE_AFTER := 1.0 ## seconds out of sight before drawing stops: a quick hide changes nothing
const PAUSED_SLEEP_USEC := 100000 ## the main loop's sleep while paused: about 10 steps a second

var paused := false
var _out_for := 0.0
var _normal_sleep := -1 ## OS.low_processor_usage_mode_sleep_usec before the first pause


## One step: `seen` is whether someone can see a window of the app. Returns true when `paused`
## changed, so the caller applies it.
func step(seen: bool, delta: float) -> bool:
	if seen:
		_out_for = 0.0
		if paused:
			paused = false
			return true
		return false
	_out_for += delta
	if not paused and _out_for >= PAUSE_AFTER:
		paused = true
		return true
	return false


## Stops or starts drawing. With the render loop off Godot neither draws nor waits for the display,
## so the low-processor sleep keeps its loop slow; it also applies to a minimized window, which
## Godot otherwise steps every 7 ms.
func apply() -> void:
	if _normal_sleep < 0:
		_normal_sleep = OS.low_processor_usage_mode_sleep_usec
	RenderingServer.render_loop_enabled = not paused
	OS.low_processor_usage_mode = paused
	OS.low_processor_usage_mode_sleep_usec = PAUSED_SLEEP_USEC if paused else _normal_sleep

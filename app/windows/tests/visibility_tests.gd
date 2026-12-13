extends TestSupport
## Drawing only while seen (docs/spec.md): drawing stops a second after no window of the app can be
## seen, and starts again at once when one can.


func test_pauses_a_second_after_going_out_of_sight() -> void:
	var v := OfficeVisibility.new()
	check(not v.step(true, 0.1), "seen: nothing changes")
	check(not v.step(false, 0.5), "out of sight 0.5 s: still drawing")
	check(not v.paused, "not paused yet")
	check(v.step(false, 0.6), "out of sight 1.1 s: changed")
	check(v.paused, "paused")
	check(not v.step(false, 5.0), "stays paused without another change")


func test_resumes_at_once_when_seen() -> void:
	var v := OfficeVisibility.new()
	v.step(false, 2.0)
	check(v.paused, "paused")
	check(v.step(true, 0.1), "seen again: changed")
	check(not v.paused, "drawing again")


func test_a_quick_hide_changes_nothing() -> void:
	var v := OfficeVisibility.new()
	v.step(false, 0.8)
	v.step(true, 0.1)
	check(not v.step(false, 0.8), "the time out of sight starts again")
	check(not v.paused, "never paused")

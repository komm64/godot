extends SceneTree

# Run using a fork editor:
# godot --headless --audio-driver Dummy --fixed-fps 60 --script tests/komm64/test_fixed_fps_boot.gd

var _construction_ticks := Time.get_ticks_usec()


func _initialize() -> void:
	var startup: Dictionary = Engine.snapshot_get_clock()
	OS.delay_msec(15) # Advance wall time, but not the game.
	var after_wait := Time.get_ticks_usec()
	var after_wait_ms := Time.get_ticks_msec()
	await process_frame
	var first := Time.get_ticks_usec()
	await process_frame
	var second := Time.get_ticks_usec()

	var observed := [_construction_ticks, startup.ticks_usec, after_wait, after_wait_ms, first, second]
	if observed != [0, 0, 0, 0, 0, 16666]:
		printerr("FAIL: fixed-fps boot timestamps: ", observed)
		quit(1)
		return
	print("PASS: fixed-fps boot reads frame zero, not the wall clock.")
	quit(0)

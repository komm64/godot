extends SceneTree

# Run with: godot --headless --script tests/komm64/test_input_suppression.gd

const RIGHT := &"test_right"
const LEFT := &"test_left"
const UP := &"test_up"
const DOWN := &"test_down"


func _send_axis(value: float) -> void:
	var event := InputEventJoypadMotion.new()
	event.axis = JOY_AXIS_LEFT_X
	event.axis_value = value
	Input.parse_input_event(event)
	Input.flush_buffered_events()


func _initialize() -> void:
	for action in [LEFT, RIGHT, UP, DOWN]:
		InputMap.add_action(action, 0.5)
	var mapping := InputEventJoypadMotion.new()
	mapping.axis = JOY_AXIS_LEFT_X
	mapping.axis_value = 1.0
	InputMap.action_add_event(RIGHT, mapping)
	_send_axis(0.25)
	if Input.is_action_pressed(RIGHT) or not is_equal_approx(Input.get_action_raw_strength(RIGHT), 0.25):
		printerr("FAIL: expected nonzero raw strength below the action deadzone.")
		quit(1)
		return

	Input.ignore_device_input = true
	if Input.get_action_raw_strength(RIGHT) != 0.0 or Input.get_vector(LEFT, RIGHT, UP, DOWN, 0.1) != Vector2.ZERO:
		printerr("FAIL: replay inherited raw axis state.")
		quit(1)
		return
	if Input.is_action_just_released(RIGHT):
		printerr("FAIL: clearing an inactive axis created a release.")
		quit(1)
		return

	_send_axis(0.9)
	if not Input.is_action_pressed(RIGHT) or not is_equal_approx(Input.get_action_raw_strength(RIGHT), 0.9):
		printerr("FAIL: replay input was not delivered.")
		quit(1)
		return
	print("PASS: replay starts neutral and accepts fresh script input.")
	quit(0)

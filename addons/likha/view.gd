extends TextureRect

var world := SubViewport.new()
var sr := OS.has_environment("LIKHA_SR")
var fg := OS.has_environment("LIKHA_FG")
var eye: Camera3D
var phase := 0
var vertical_fov: float

func attach(scene: Node3D, camera: Camera3D):
	eye = camera
	vertical_fov = deg_to_rad(eye.fov)
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	expand_mode = EXPAND_IGNORE_SIZE
	world.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(world)
	_layout()
	get_viewport().size_changed.connect(_layout)
	world.add_child(scene)
	texture = world.get_texture()
	if sr or fg:
		var capture = preload("res://addons/likha/capture.gd").new()
		capture.near_plane = eye.near
		capture.far_plane = eye.far
		eye.compositor = Compositor.new()
		eye.compositor.compositor_effects = [capture]

func _layout():
	var dims := get_viewport_rect().size
	var bar := floorf(dims.y / 14.0)
	position = Vector2(0, bar)
	size = dims - Vector2(0, 2 * bar)
	world.size = Vector2i((size * (2.0/3.0 if sr else 1.0)).round())

func halton(n: int, base: int) -> float:
	var v := -0.5
	var weight := 1.0
	while n > 0:
		weight /= base
		v += weight * (n % base)
		n = floori(float(n)/base)
	return v

func _process(_delta):
	if (sr or fg) and Engine.get_process_frames() > 12 and (not OS.has_environment("LIKHA_FFX_STATUS") or OS.get_environment("LIKHA_FFX_STATUS").contains("bypass")):
		push_error("Layer unavailable, rendering at native resolution")
		sr = false
		fg = false
		eye.set_perspective(rad_to_deg(vertical_fov), eye.near, eye.far)
		_layout()
	if sr and eye:
		phase = phase % 18 + 1
		var span := 2.0 * eye.near * tan(vertical_fov * 0.5)
		var offset := Vector2(halton(phase, 2), halton(phase, 3)) * span / world.size.y
		eye.set_frustum(span, offset, eye.near, eye.far)

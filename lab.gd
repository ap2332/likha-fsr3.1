extends Node

var view := preload("res://addons/likha/view.gd").new()
var rotor := Node3D.new()
var hud := Label.new()
var eye := Camera3D.new()
var elapsed := 0.0

func block(parent, pos, dims, tint):
	var mesh := MeshInstance3D.new()
	mesh.mesh = BoxMesh.new()
	mesh.scale = dims
	mesh.position = pos
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(tint)
	mat.metallic = 0.36
	mat.roughness = 0.34
	mesh.material_override = mat
	parent.add_child(mesh)
	return mesh

func _ready():
	var scene := Node3D.new()
	scene.add_child(eye)
	scene.add_child(rotor)
	eye.position = Vector3(0, 1, 7)
	eye.fov = 48
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-40, -32, 0)
	sun.light_energy = 2.5
	sun.shadow_enabled = true
	scene.add_child(sun)
	block(scene, Vector3(0,-2,0), Vector3(36,0.2,42), "385778")
	for i in 36:
		var angle := i * TAU / 36
		var blade = block(rotor, Vector3(cos(angle),sin(angle),0)*1.38, Vector3(0.76,0.12,0.38), "ffab41" if i%3 else "eafaff")
		blade.rotation = Vector3(0.23,0.35,angle)
	for i in 26:
		for side in [-1,1]:
			block(scene, Vector3(side*3,1,4-i), Vector3(0.3,6,0.28), "4cbcd6")
	add_child(view)
	view.attach(scene,eye)
	add_child(hud)
	hud.position = Vector2(24,14)
	var footer := Label.new()
	add_child(footer)
	footer.position = Vector2(24,684)
	footer.text = "01    /    ROTOR         •         %s    →    %s          |          ESC   EXIT" % [view.world.size, view.size]
	print("Lab input ",view.world.size," SR=",view.sr," FG=",view.fg)

func _process(delta):
	elapsed += delta
	rotor.rotation.z = elapsed * 0.65
	eye.position.x = 1.8 * sin(elapsed)
	eye.look_at(Vector3.ZERO)
	hud.text = "LIKHA    /    FSR 3.1       %s         |         %s BASE FPS" % [OS.get_environment("LIKHA_FFX_STATUS") if view.sr or view.fg else "NATIVE", str(Engine.get_frames_per_second()) if elapsed > 2.0 else "..."]
	if Input.is_key_pressed(KEY_ESCAPE): get_tree().quit()
	if Engine.get_process_frames()==100: print("Result ",hud.text)

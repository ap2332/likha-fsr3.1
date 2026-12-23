# SPDX-License-Identifier: MIT-0 OR 0BSD
extends CompositorEffect
# Post-transparent depth and normalized Godot motion for the active viewport.
# GPU-only transfer: the layer checks both image handles against live VkImages.
var rd:RenderingDevice
var shader:=RID()
var pipeline:=RID()
var nearest:=RID()
var targets=[]
var size:=Vector2i.ZERO
var serial=0
var failed=false
var previous_vp:Projection
var history_valid=false
var near_plane=0.05
var far_plane=4000.0
const CODE="""
#version 450
layout(local_size_x=8,local_size_y=8) in;
layout(set=0,binding=0) uniform sampler2D scene_depth;
layout(set=0,binding=1) uniform sampler2D motion;
layout(r32f,set=0,binding=2) uniform writeonly image2D out_depth;
layout(rg16f,set=0,binding=3) uniform writeonly image2D out_motion;
layout(push_constant, std430) uniform Matrices { mat4 reproject; } pc;
void main(){
 ivec2 p=ivec2(gl_GlobalInvocationID.xy);
 ivec2 size=imageSize(out_depth);
 if(any(greaterThanEqual(p,size)))return;
 ivec2 q=p+ivec2(0,(textureSize(scene_depth,0).y-size.y)/2);
 float z=texelFetch(scene_depth,q,0).r;
 vec2 mv=texelFetch(motion,q,0).xy;
 // Forward+ clears static pixels to (-1,-1) on its separate motion pass.
 if(all(lessThanEqual(mv,vec2(-0.999)))||any(isnan(mv))||any(isinf(mv))){
    vec2 uv=(vec2(q)+0.5)/vec2(textureSize(scene_depth,0));
    vec4 last=pc.reproject*vec4(2.0*uv-1.0,z,1.0);
    mv=last.w>0.00001?last.xy/last.w*0.5+0.5-uv:vec2(0.0);
 }
 imageStore(out_depth,p,vec4(z));
 imageStore(out_motion,p,vec4(clamp(mv,vec2(-0.5),vec2(0.5)),0,0));
}
"""
func _init():
	effect_callback_type=EFFECT_CALLBACK_TYPE_POST_TRANSPARENT
	access_resolved_depth=true
	needs_motion_vectors=true

func init_compute():
	var source=RDShaderSource.new()
	source.source_compute=CODE
	var spirv=rd.shader_compile_spirv_from_source(source)
	if not spirv.compile_error_compute.is_empty():
		push_error(spirv.compile_error_compute)
		failed=true
		return
	shader=rd.shader_create_from_spirv(spirv)
	pipeline=rd.compute_pipeline_create(shader)
	nearest=rd.sampler_create(RDSamplerState.new())

func _render_callback(_kind,data):
	if OS.has_environment("LIKHA_UI_NATIVE"):
		if history_valid:
			OS.unset_environment("LIKHA_FFX_FRAME")
			history_valid=false
		return
	if failed: return
	rd=RenderingServer.get_rendering_device()
	if not shader.is_valid(): init_compute()
	if failed: return
	var buffers=data.get_render_scene_buffers()
	if not buffers or buffers.get_view_count()!=1: return
	var dims=buffers.get_internal_size()
	var clipped=dims
	if clipped.x<64 or clipped.y<64: return
	if size!=clipped:
		OS.unset_environment("LIKHA_FFX_FRAME")
		for t in targets: rd.free_rid(t)
		targets.clear()
		size=clipped
		for fmt in [RenderingDevice.DATA_FORMAT_R32_SFLOAT,RenderingDevice.DATA_FORMAT_R16G16_SFLOAT]:
			var desc=RDTextureFormat.new()
			desc.width=size.x
			desc.height=size.y
			desc.format=fmt
			desc.usage_bits=RenderingDevice.TEXTURE_USAGE_STORAGE_BIT|RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT
			targets.append(rd.texture_create(desc,RDTextureView.new()))
	var inputs=[buffers.get_depth_layer(0),buffers.get_velocity_layer(0),targets[0],targets[1]]
	var uniforms:Array[RDUniform]=[]
	for i in 4:
		if not inputs[i].is_valid(): return
		var u=RDUniform.new()
		u.binding=i
		u.uniform_type=RenderingDevice.UNIFORM_TYPE_SAMPLER_WITH_TEXTURE if i<2 else RenderingDevice.UNIFORM_TYPE_IMAGE
		if i<2: u.add_id(nearest)
		u.add_id(inputs[i])
		uniforms.append(u)
	var bindings=UniformSetCacheRD.get_cache(shader,0,uniforms)
	var scene=data.get_render_scene_data()
	var proj=scene.get_cam_projection()
	var tr=scene.get_cam_transform()
	var clean:Projection=proj
	clean.z.x=0.0
	clean.z.y=0.0
	var vp=clean*Projection(tr.affine_inverse())
	var reproject=previous_vp*vp.inverse() if history_valid else Projection.IDENTITY
	history_valid=true
	previous_vp=vp
	var params=PackedFloat32Array()
	for col in [reproject.x,reproject.y,reproject.z,reproject.w]:
		params.append_array(PackedFloat32Array([col.x,col.y,col.z,col.w]))
	var cmd=rd.compute_list_begin()
	rd.compute_list_bind_compute_pipeline(cmd,pipeline)
	rd.compute_list_set_push_constant(cmd,params.to_byte_array(),64)
	rd.compute_list_bind_uniform_set(cmd,bindings,0)
	rd.compute_list_dispatch(cmd,ceili(size.x/8.0),ceili(size.y/8.0),1)
	rd.compute_list_end()
	serial+=1
	var meta="%d %d %d %d %d %d" % [serial,rd.texture_get_native_handle(targets[0]),rd.texture_get_native_handle(targets[1]),size.x,size.y,rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_QUEUE_FAMILY,RID(),0)]
	for value in [near_plane,far_plane,2*atan(1.0/abs(proj.y.y)*size.y/dims.y),-proj.z.x*dims.x*0.5,-proj.z.y*dims.y*0.5]:
		meta+=" %.8f"%value
	for v in [tr.origin,tr.basis.y,tr.basis.x,-tr.basis.z]:
		meta+=" %.7f %.7f %.7f"%[v.x,v.y,v.z]
	OS.set_environment("LIKHA_FFX_FRAME",meta+" "+str(dims.y))
	if serial==2: print("Likha input ",size," from ",dims)

func _notification(what):
	if what==NOTIFICATION_PREDELETE and rd:
		for t in targets: rd.free_rid(t)
		if shader.is_valid(): rd.free_rid(shader)
		if nearest.is_valid(): rd.free_rid(nearest)

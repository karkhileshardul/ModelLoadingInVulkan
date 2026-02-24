#version 460 core
#extension GL_ARB_separate_shader_objects : enable
layout(location=0) in vec3 out_diffuse_light;
layout(location=1) in vec2 out_texcoord;
layout(location=0) out vec4 FragColor;
layout(binding=1) uniform sampler2D uTextureSampler;
void main(void)
{
	//code
	// vec4 local_tex = texture(uTextureSampler,out_texcoord);
	// FragColor = vec4(out_diffuse_light,1.0) * local_tex;
	vec4 local_tex = texture(uTextureSampler,out_texcoord);
	vec3 lit = max(out_diffuse_light, vec3(0.25)); 
	FragColor = vec4(lit,1.0) * local_tex;

}


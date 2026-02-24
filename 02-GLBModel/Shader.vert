#version 460 core
#extension GL_ARB_separate_shader_objects : enable
layout(location=0) in vec4 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoord;
layout(location=0) out vec3 out_diffuse_light;
layout(location=1) out vec2 out_texcoord;
layout(binding=0) uniform myUniformData{
//matrices related uniform
mat4 modelMatrix;
mat4 viewMatrix;
mat4 projectionMatrix;

//lighting related uniform
vec4 lightDiffuse;
vec4 lightPosition;
vec4 materialDiffuse;

//key pressed uniform
uint LKeyIsPressed;

}umyUniformData;
void main(void)
{
	//code
	if(umyUniformData.LKeyIsPressed == 1 )
	{
		vec4 eyeCoordinates = umyUniformData.viewMatrix * umyUniformData.modelMatrix * vPosition;
		mat3 normalMatrix = mat3(transpose(inverse(umyUniformData.viewMatrix * umyUniformData.modelMatrix)));
		vec3 transformedNormal = normalize( normalMatrix * vNormal);
		vec3 lightSource = normalize(vec3(umyUniformData. lightPosition - eyeCoordinates));
		out_diffuse_light = vec3(umyUniformData.lightDiffuse) * vec3(umyUniformData.materialDiffuse) * max(dot(lightSource,transformedNormal),0.0);
	}
	else
	{
		out_diffuse_light = vec3(1.0f,1.0f,1.0f);
	}

	gl_Position = umyUniformData.projectionMatrix * umyUniformData.viewMatrix * umyUniformData.modelMatrix * vPosition;
	out_texcoord = vTexCoord;
}

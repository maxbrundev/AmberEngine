#shader vertex
#version 430 core

layout(location = 0) in vec3 geo_Pos;
layout(location = 1) in vec2 geo_TexCoords;
layout(location = 2) in vec3 geo_Normal;
layout(location = 3) in vec3 geo_Tangent;
layout(location = 4) in vec3 geo_Bitangent;

// Global information sent by the engine.
layout(std140) uniform EngineUBO
{
	mat4 ubo_Model;
	mat4 ubo_View;
	mat4 ubo_Projection;
	vec3 ubo_ViewPos;
	float ubo_Time;
};

// Information passed to the fragment shader.
out VS_OUT
{
	vec3 FragPos;
	vec3 Normal;
	vec2 TexCoords;
	vec3 TangentFragPos;
	vec3 TangentViewPos;
	mat3 TBN;
} vs_out;

void main()
{
	vs_out.TBN = mat3
	(
		normalize(vec3(ubo_Model * vec4(geo_Tangent, 0.0))),
		normalize(vec3(ubo_Model * vec4(geo_Bitangent, 0.0))),
		normalize(vec3(ubo_Model * vec4(geo_Normal, 0.0)))
	);

	mat3 TBNi = transpose(vs_out.TBN);

	vs_out.FragPos = vec3(ubo_Model * vec4(geo_Pos, 1.0));
	vs_out.Normal = mat3(transpose(inverse(ubo_Model))) * geo_Normal;
	vs_out.TexCoords = geo_TexCoords;

	vs_out.TangentFragPos = TBNi * vs_out.FragPos;
	vs_out.TangentViewPos = TBNi * ubo_ViewPos;

	gl_Position = ubo_Projection * ubo_View * vec4(vs_out.FragPos, 1.0);
}

#shader fragment
#version 430 core

// Global information sent by the engine.
layout(std140) uniform EngineUBO
{
	mat4 ubo_Model;
	mat4 ubo_View;
	mat4 ubo_Projection;
	vec3 ubo_ViewPos;
	float ubo_Time;
};

// Information passed from the vertex shader.
in VS_OUT
{
	vec3 FragPos;
	vec3 Normal;
	vec2 TexCoords;
	vec3 TangentFragPos;
	vec3 TangentViewPos;
	mat3 TBN;
} fs_in;

uniform sampler2D u_DiffuseMap;
uniform vec4 u_Diffuse = vec4(1.0, 1.0, 1.0, 1.0);

// Constant variables.
const vec3 c_LightPosition = vec3(-1000.0, 1000.0, 1000.0);
const vec3 c_LightDiffuse = vec3(1.0, 1.0, 1.0);
const vec3 c_LightAmbient = vec3(0.3, 0.3, 0.3);

// Global variables.
vec3 g_Normal;
vec2 g_TexCoords;
vec4 g_DiffuseTexel;

out vec4 FRAGMENT_COLOR;

vec3 Lambert(vec3 p_Position, vec3 p_DiffuseColor, vec3 p_AmbientColor)
{
	const vec3 lightDir = normalize(p_Position - fs_in.FragPos);
	const float diffuseCoefficient = max(dot(lightDir, g_Normal), 0.0);

	vec3 diffuse = g_DiffuseTexel.rgb * diffuseCoefficient * p_DiffuseColor;
	diffuse += vec3(g_DiffuseTexel.rgb * p_AmbientColor);

	return diffuse;
}

void main()
{
	g_Normal = normalize(fs_in.Normal);
	g_TexCoords = vec2(fs_in.TexCoords);
	g_DiffuseTexel = texture(u_DiffuseMap, g_TexCoords) * u_Diffuse;

	vec3 lightSum = vec3(0.0);

	lightSum += Lambert(c_LightPosition, c_LightDiffuse, c_LightAmbient);

	FRAGMENT_COLOR = vec4(lightSum, 1.0f);
}

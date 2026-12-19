#shader vertex
#version 430 core

layout(location = 0) in vec3 geo_Pos;
layout(location = 2) in vec3 geo_Normal;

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
	float Along;
} vs_out;

void main()
{
	vs_out.FragPos = vec3(ubo_Model * vec4(geo_Pos, 1.0));
	vs_out.Normal = normalize(mat3(transpose(inverse(ubo_Model))) * geo_Normal);

	// The cylinder of the engine goes from -1 (bottom) to 1 (top) along its axis.
	vs_out.Along = geo_Pos.y;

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

out vec4 FRAGMENT_COLOR;

in VS_OUT
{
	vec3 FragPos;
	vec3 Normal;
	float Along;
} fs_in;

uniform vec3 u_Color = vec3(0.45, 0.6, 1.0);
uniform float u_Opacity = 0.2;

void main()
{
	const vec3 viewDir = normalize(ubo_ViewPos - fs_in.FragPos);

	// Soft sides: the beam is dense where the eye looks through its middle and vanishes on its outline.
	const float side = pow(abs(dot(normalize(fs_in.Normal), viewDir)), 2.0);

	// The beam is strong near its top, fades towards its bottom and its two flat ends are hidden.
	const float fade = smoothstep(-1.0, 0.0, fs_in.Along) * (1.0 - smoothstep(0.8, 1.0, fs_in.Along));

	FRAGMENT_COLOR = vec4(u_Color, side * fade * u_Opacity);
}

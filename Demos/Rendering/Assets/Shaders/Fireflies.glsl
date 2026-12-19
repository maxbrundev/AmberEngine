#shader vertex
#version 430 core

layout(location = 0) in vec3 geo_Pos;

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
	vec2 Corner;
	float Glow;
} vs_out;

uniform float u_ParticleSize = 0.05;
// Distance a firefly wanders around its place.
uniform float u_Drift = 0.5;
uniform float u_Speed = 0.4;

// Pseudo random number between 0 and 1, always the same for the same seed. The function of https://thebookofshaders.com/10/ with one number instead of two.
float Random(float p_Seed)
{
	return fract(sin(p_Seed * 12.9898) * 43758.5453);
}

void main()
{
	// The material draws the plane many times (GPU Instances), every instance is one firefly.
	const float particle = float(gl_InstanceID);

	// Every firefly has its place in a box that goes from -1 to 1. The box follows its actor: the scale of the actor is half the size of the swarm.
	const vec3 place = vec3(Random(particle), Random(particle + 0.1), Random(particle + 0.2)) * 2.0 - 1.0;
	vec3 center = vec3(ubo_Model * vec4(place, 1.0));

	// It wanders around its place, each axis with its own rhythm.
	const float phase = Random(particle + 0.3) * 6.2831853;
	center += vec3(sin(ubo_Time * u_Speed + phase), sin(ubo_Time * u_Speed * 0.7 + phase * 2.0), cos(ubo_Time * u_Speed * 1.3 + phase)) * u_Drift;

	// The quad always faces the camera: its corners are placed along the right and up axes of the camera.
	const vec3 cameraRight = vec3(ubo_View[0][0], ubo_View[1][0], ubo_View[2][0]);
	const vec3 cameraUp = vec3(ubo_View[0][1], ubo_View[1][1], ubo_View[2][1]);
	const vec3 position = center + (cameraRight * geo_Pos.x + cameraUp * geo_Pos.z) * u_ParticleSize;

	// The plane of the engine goes from -0.5 to 0.5.
	vs_out.Corner = geo_Pos.xz * 2.0;

	// It lights up and goes dark at its own rhythm, and stays dark half of the time.
	vs_out.Glow = max(sin(ubo_Time * (1.0 + Random(particle + 0.4)) + phase), 0.0);

	gl_Position = ubo_Projection * ubo_View * vec4(position, 1.0);
}

#shader fragment
#version 430 core

out vec4 FRAGMENT_COLOR;

in VS_OUT
{
	vec2 Corner;
	float Glow;
} fs_in;

uniform vec3 u_Color = vec3(0.75, 1.0, 0.3);
uniform float u_Opacity = 1.0;

void main()
{
	// A soft round spot: opaque in the middle of the quad, transparent on its border.
	const float spot = pow(max(1.0 - dot(fs_in.Corner, fs_in.Corner), 0.0), 2.0);

	FRAGMENT_COLOR = vec4(u_Color, spot * fs_in.Glow * u_Opacity);
}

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
	float Age;
} vs_out;

// Radius of the disc where the particles are born.
uniform float u_Radius = 0.14;
// Height reached by the particles.
uniform float u_Height = 0.5;
// Distance to the axis at death compared to birth: 0 closes the column to a point (flame), 2 opens it (smoke).
uniform float u_Spread = 0.0;
uniform float u_Sway = 0.03;
uniform float u_ParticleSize = 0.09;
// Size at death compared to birth.
uniform float u_ParticleEndSize = 0.35;
// Height of a particle compared to its width.
uniform float u_ParticleStretch = 1.8;
uniform float u_Speed = 1.2;

// Pseudo random number between 0 and 1, always the same for the same seed. The function of https://thebookofshaders.com/10/ with one number instead of two.
float Random(float p_Seed)
{
	return fract(sin(p_Seed * 12.9898) * 43758.5453);
}

void main()
{
	// The material draws the plane many times (GPU Instances), every instance is one particle.
	const float particle = float(gl_InstanceID);

	// The age goes from 0 (birth) to 1 (death), then the particle is born again. Every particle has its own speed and its own start.
	const float age = fract(ubo_Time * u_Speed * (0.6 + 0.8 * Random(particle)) + Random(particle + 0.1));

	// The particle is born somewhere on a disc.
	const float angle = Random(particle + 0.2) * 6.2831853;
	const float distanceToAxis = sqrt(Random(particle + 0.3)) * u_Radius;

	// It rises, and moves closer to the axis or away from it.
	const float height = age * u_Height * (0.5 + 0.5 * Random(particle + 0.4));
	vec3 offset = vec3(cos(angle), 0.0, sin(angle)) * distanceToAxis * mix(1.0, u_Spread, age);
	offset.y = height;

	// The top of the column sways, with two different rhythms so that it does not move in a straight line.
	offset.x += sin(ubo_Time * 2.3 + height * 9.0) * u_Sway * age;
	offset.z += cos(ubo_Time * 1.7 + height * 7.0) * u_Sway * age;

	// The particles follow the position and the scale of their actor.
	const float scale = length(vec3(ubo_Model[0]));
	const vec3 center = vec3(ubo_Model[3]) + offset * scale;

	const float size = u_ParticleSize * scale * mix(1.0, u_ParticleEndSize, age);

	// The quad always faces the camera: its corners are placed along the right and up axes of the camera.
	const vec3 cameraRight = vec3(ubo_View[0][0], ubo_View[1][0], ubo_View[2][0]);
	const vec3 cameraUp = vec3(ubo_View[0][1], ubo_View[1][1], ubo_View[2][1]);
	const vec3 position = center + (cameraRight * geo_Pos.x + cameraUp * geo_Pos.z * u_ParticleStretch) * size;

	// The plane of the engine goes from -0.5 to 0.5.
	vs_out.Corner = geo_Pos.xz * 2.0;
	vs_out.Age = age;

	gl_Position = ubo_Projection * ubo_View * vec4(position, 1.0);
}

#shader fragment
#version 430 core

out vec4 FRAGMENT_COLOR;

in VS_OUT
{
	vec2 Corner;
	float Age;
} fs_in;

uniform vec3 u_StartColor = vec3(1.0, 0.82, 0.35);
uniform vec3 u_MiddleColor = vec3(1.0, 0.42, 0.06);
uniform vec3 u_EndColor = vec3(0.55, 0.06, 0.0);
uniform float u_Opacity = 0.85;

void main()
{
	// A soft round spot: opaque in the middle of the quad, transparent on its border.
	const float spot = pow(max(1.0 - dot(fs_in.Corner, fs_in.Corner), 0.0), 2.0);

	// The color goes from the start color to the middle color, then to the end color.
	const vec3 color = fs_in.Age < 0.3 ? mix(u_StartColor, u_MiddleColor, fs_in.Age / 0.3) : mix(u_MiddleColor, u_EndColor, (fs_in.Age - 0.3) / 0.7);

	// The particle appears quickly and fades slowly.
	const float fade = smoothstep(0.0, 0.08, fs_in.Age) * (1.0 - fs_in.Age);

	FRAGMENT_COLOR = vec4(color, spot * fade * u_Opacity);
}

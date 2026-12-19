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
	vec3 Direction;
} vs_out;

void main()
{
	const vec3 position = vec3(ubo_Model * vec4(geo_Pos, 1.0));

	// The direction of the sky seen from the center of the sphere.
	vs_out.Direction = position - vec3(ubo_Model[3]);

	gl_Position = ubo_Projection * ubo_View * vec4(position, 1.0);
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
	vec3 Direction;
} fs_in;

uniform vec3 u_ZenithColor = vec3(0.004, 0.008, 0.03);
uniform vec3 u_HorizonColor = vec3(0.02, 0.04, 0.09);
// Number of cells across the sky, more cells give smaller stars.
uniform float u_StarDensity = 60.0;
// Share of the cells that hold a star, between 0 and 1.
uniform float u_StarAmount = 0.08;
uniform vec3 u_MoonDirection = vec3(0.2, 0.9, 0.3);
uniform float u_MoonSize = 0.04;
uniform vec3 u_MoonColor = vec3(0.95, 0.97, 1.0);

// Pseudo random number between 0 and 1 for a cell, always the same for the same cell.
// The function of https://thebookofshaders.com/10/ with a third number for the third axis.
float Random(vec3 p_Cell)
{
	return fract(sin(dot(p_Cell, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
}

void main()
{
	const vec3 direction = normalize(fs_in.Direction);

	vec3 color = mix(u_HorizonColor, u_ZenithColor, clamp(direction.y, 0.0, 1.0));

	// Stars: the sky is cut in small cubes, a few of them hold a star in their middle.
	const vec3 position = direction * u_StarDensity;
	const vec3 cell = floor(position);
	const float chance = Random(cell);

	if (chance < u_StarAmount)
	{
		const float star = 1.0 - smoothstep(0.0, 0.35, length(position - cell - 0.5));

		// Every star has its own brightness and twinkles at its own moment.
		const float brightness = 0.3 + 0.7 * chance / u_StarAmount;
		const float twinkle = 0.75 + 0.25 * sin(ubo_Time * 2.0 + chance * 1000.0);

		color += vec3(star * brightness * twinkle);
	}

	// Moon: a disc with a soft border and a halo around it.
	const float distanceToMoon = length(direction - normalize(u_MoonDirection));
	const float disc = 1.0 - smoothstep(u_MoonSize * 0.9, u_MoonSize, distanceToMoon);
	const float halo = exp(-distanceToMoon * 8.0) * 0.25;

	color += u_MoonColor * (disc + halo);

	FRAGMENT_COLOR = vec4(color, 1.0);
}

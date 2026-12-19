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
	vec3 LocalPos;
} vs_out;

void main()
{
	vs_out.LocalPos = geo_Pos;

	gl_Position = ubo_Projection * ubo_View * ubo_Model * vec4(geo_Pos, 1.0);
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
	vec3 LocalPos;
} fs_in;

// Number of coals across the model.
uniform float u_CoalCount = 7.0;
uniform vec3 u_ColdColor = vec3(0.07, 0.01, 0.0);
uniform vec3 u_HotColor = vec3(1.0, 0.45, 0.05);
uniform float u_Speed = 1.0;

// Two pseudo random numbers between 0 and 1 for a cell, always the same for the same cell. See https://thebookofshaders.com/12/
vec2 Random2(vec2 p_Cell)
{
	return fract(sin(vec2(dot(p_Cell, vec2(127.1, 311.7)), dot(p_Cell, vec2(269.5, 183.3)))) * 43758.5453);
}

void main()
{
	// Cellular noise, see https://thebookofshaders.com/12/
	// The surface is cut in square cells, every cell holds one point at a random place, every point is a coal.
	const vec2 position = fs_in.LocalPos.xz * u_CoalCount * 0.5;
	const vec2 cell = floor(position);

	float nearestDistance = 10.0;
	vec2 nearestCell = cell;

	// The nearest point is in the cell of the pixel or in one of the eight cells around it.
	for (int y = -1; y <= 1; ++y)
	{
		for (int x = -1; x <= 1; ++x)
		{
			const vec2 neighbor = cell + vec2(x, y);
			const float distanceToPoint = length(neighbor + Random2(neighbor) - position);

			if (distanceToPoint < nearestDistance)
			{
				nearestDistance = distanceToPoint;
				nearestCell = neighbor;
			}
		}
	}

	// A coal is hot in its middle and dark on its border, and its heat goes up and down at its own rhythm.
	const vec2 random = Random2(nearestCell);
	const float pulse = 0.6 + 0.4 * sin(ubo_Time * u_Speed * (0.5 + random.x) + random.y * 6.2831853);
	const float heat = (1.0 - smoothstep(0.0, 0.7, nearestDistance)) * pulse;

	FRAGMENT_COLOR = vec4(mix(u_ColdColor, u_HotColor, heat), 1.0);
}

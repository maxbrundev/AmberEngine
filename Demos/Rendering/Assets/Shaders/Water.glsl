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
	vec3 FragPos;
} vs_out;

void main()
{
	vs_out.FragPos = vec3(ubo_Model * vec4(geo_Pos, 1.0));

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

// Information passed by the vertex shader.
in VS_OUT
{
	vec3 FragPos;
} fs_in;

// Light information sent by the engine.
layout(std430, binding = 0) buffer LightSSBO
{
	mat4 ssbo_Lights[];
};

uniform vec3 u_Color = vec3(0.01, 0.05, 0.06);
uniform vec3 u_ReflectionColor = vec3(0.05, 0.1, 0.14);
uniform float u_Opacity = 0.6;
uniform float u_Shininess = 300.0;
uniform float u_WaveFrequency = 30.0;
uniform float u_WaveSlope = 0.08;
uniform float u_WaveSpeed = 1.5;

// Global variables.
vec3 g_Normal;
vec3 g_ViewDir;

out vec4 FRAGMENT_COLOR;

vec3 UnPackColor(float p_Target)
{
	// '& 0xff' to get the last 8 bits of the value, then divide by 255 to get a value between 0 and 1.
	return vec3
	(
		float((uint(p_Target) >> 24) & 0xff) * 0.0039215686274509803921568627451,
		float((uint(p_Target) >> 16) & 0xff) * 0.0039215686274509803921568627451,
		float((uint(p_Target) >> 8) & 0xff) * 0.0039215686274509803921568627451
	);
}

// Normal of a flat water surface (facing up) moved by four waves. Each wave goes in another direction and is finer, weaker and faster than the one before.
// A sum of sines, see GPU Gems, chapter 1: https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models
vec3 WaveNormal(vec2 p_Position)
{
	vec2 slope = vec2(0.0);
	float frequency = u_WaveFrequency;
	float steepness = u_WaveSlope;
	float speed = u_WaveSpeed;

	for (int i = 0; i < 4; ++i)
	{
		const float angle = float(i) * 1.9;
		const vec2 direction = vec2(cos(angle), sin(angle));

		// The height of a wave is a sine, its slope is the cosine.
		slope += direction * steepness * cos(dot(direction, p_Position) * frequency + ubo_Time * speed);

		frequency *= 1.7;
		steepness *= 0.6;
		speed *= 1.3;
	}

	return normalize(vec3(-slope.x, 1.0, -slope.y));
}

// The reflection of a light on the water, the specular part of Blinn-Phong.
vec3 Shine(vec3 p_LightDir, vec3 p_LightColor, float p_Luminosity)
{
	const vec3 halfwayDir = normalize(normalize(p_LightDir) + g_ViewDir);
	const float specularCoefficient = pow(max(dot(halfwayDir, g_Normal), 0.0), u_Shininess);

	return specularCoefficient * p_LightColor * p_Luminosity;
}

float LuminosityFromAttenuation(mat4 p_Light)
{
	const vec3 lightPosition = p_Light[0].rgb;
	const float constant = p_Light[0][3];
	const float linear = p_Light[1][3];
	const float quadratic = p_Light[2][3];

	const float distanceToLight = length(lightPosition - fs_in.FragPos);
	const float attenuation = (constant + linear * distanceToLight + quadratic * (distanceToLight * distanceToLight));
	return 1.0 / attenuation;
}

vec3 ComputePointLight(mat4 p_Light)
{
	const vec3 lightPosition = p_Light[0].rgb;
	const vec3 lightColor = UnPackColor(p_Light[2][0]);
	const float intensity = p_Light[3][3];

	return Shine(lightPosition - fs_in.FragPos, lightColor, intensity * LuminosityFromAttenuation(p_Light));
}

vec3 ComputeDirectionalLight(mat4 p_Light)
{
	return Shine(-p_Light[1].rgb, UnPackColor(p_Light[2][0]), p_Light[3][3]);
}

vec3 ComputeSpotLight(mat4 p_Light)
{
	const vec3 lightPosition = p_Light[0].rgb;
	const vec3 lightForward = p_Light[1].rgb;
	const vec3 lightColor = UnPackColor(p_Light[2][0]);
	const float intensity = p_Light[3][3];
	const float cutOff = cos(radians(p_Light[3][1]));
	const float outerCutOff = cos(radians(p_Light[3][1] + p_Light[3][2]));

	const vec3 lightDirection = normalize(lightPosition - fs_in.FragPos);

	// Calculate the spot intensity.
	const float theta = dot(lightDirection, normalize(-lightForward));
	const float epsilon = max(cutOff - outerCutOff, 1e-4);
	const float spotIntensity = clamp((theta - outerCutOff) / epsilon, 0.0, 1.0);

	return Shine(lightDirection, lightColor, intensity * spotIntensity * LuminosityFromAttenuation(p_Light));
}

void main()
{
	g_Normal = WaveNormal(fs_in.FragPos.xz);
	g_ViewDir = normalize(ubo_ViewPos - fs_in.FragPos);

	vec3 shine = vec3(0.0);

	// The ambient lights (2 and 3) give no reflection.
	for (int i = 0; i < ssbo_Lights.length(); ++i)
	{
		switch (int(ssbo_Lights[i][3][0]))
		{
			case 0: shine += ComputePointLight(ssbo_Lights[i]); break;
			case 1: shine += ComputeDirectionalLight(ssbo_Lights[i]); break;
			case 4: shine += ComputeSpotLight(ssbo_Lights[i]); break;
		}
	}

	// Fresnel (Schlick approximation): water reflects 2 % of the light when seen from above and almost all of it when seen at a low angle.
	// See https://learnopengl.com/PBR/Theory
	const float fresnel = 0.02 + 0.98 * pow(1.0 - max(dot(g_Normal, g_ViewDir), 0.0), 5.0);

	const vec3 color = mix(u_Color, u_ReflectionColor, fresnel) + shine;

	// The water hides the bottom more at a low angle, and a reflection of a light hides it completely.
	const float alpha = clamp(mix(u_Opacity, 1.0, fresnel) + max(shine.r, max(shine.g, shine.b)), 0.0, 1.0);

	FRAGMENT_COLOR = vec4(color, alpha);
}

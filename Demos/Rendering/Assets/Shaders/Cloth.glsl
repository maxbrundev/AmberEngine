#shader vertex
#version 430 core

// The StandardPBR shader of the engine with wind added in the vertex shader. The normals are not recomputed, the movement is small.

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
	mat3 TBN;
	vec3 TangentViewPos;
	vec3 TangentFragPos;
} vs_out;

uniform vec3 u_WindDirection = vec3(0.0, 0.0, 1.0);
// Distance the free edge of the cloth moves, in meters.
uniform float u_WindStrength = 0.06;
uniform float u_WindSpeed = 1.5;
// Height in the world of the edge that holds the cloth, and height of its free edge.
uniform float u_AttachedHeight = 2.27;
uniform float u_FreeHeight = 0.0;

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

	// The cloth does not move where it is attached and moves the most on its free edge.
	const float freedom = clamp((u_AttachedHeight - vs_out.FragPos.y) / (u_AttachedHeight - u_FreeHeight), 0.0, 1.0);

	// Two waves of different sizes run along the cloth.
	const float wave = sin(ubo_Time * u_WindSpeed + vs_out.FragPos.x * 1.7 + vs_out.FragPos.y * 1.3) * 0.7 + sin(ubo_Time * u_WindSpeed * 2.3 + vs_out.FragPos.x * 4.1) * 0.3;

	vs_out.FragPos += normalize(u_WindDirection) * wave * u_WindStrength * freedom;

	vs_out.Normal = normalize(mat3(transpose(inverse(ubo_Model))) * geo_Normal);
	vs_out.TexCoords = geo_TexCoords;
	vs_out.TangentViewPos = TBNi * ubo_ViewPos;
	vs_out.TangentFragPos = TBNi * vs_out.FragPos;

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
	mat3 TBN;
	vec3 TangentViewPos;
	vec3 TangentFragPos;
} fs_in;

// Light information sent by the engine.
layout(std430, binding = 0) buffer LightSSBO
{
	mat4 ssbo_Lights[];
};

uniform sampler2D u_AlbedoMap;
uniform sampler2D u_MetallicMap;
uniform sampler2D u_RoughnessMap;
uniform sampler2D u_AmbientOcclusionMap;
uniform sampler2D u_NormalMap;
uniform vec4 u_Albedo = vec4(1.0);
uniform vec2 u_TextureTiling = vec2(1.0, 1.0);
uniform vec2 u_TextureOffset = vec2(0.0, 0.0);
uniform float u_Metallic = 1.0;
uniform float u_Roughness = 1.0;
uniform bool u_EnableNormalMapping = false;

const float PI = 3.14159265359;

// Global variables.
vec3 g_Normal;
vec2 g_TexCoords;
vec3 g_ViewDir;
vec3 g_Albedo;
float g_Metallic;
float g_Roughness;
float g_AmbientOcclusion;

out vec4 FRAGMENT_COLOR;

float DistributionGGX(vec3 N, vec3 H, float p_Roughness)
{
	float a = p_Roughness * p_Roughness;
	float a2 = a * a;
	float NdotH = max(dot(N, H), 0.0);
	float NdotH2 = NdotH * NdotH;

	float num = a2;
	float denom = (NdotH2 * (a2 - 1.0) + 1.0);
	denom = PI * denom * denom;

	return num / denom;
}

float GeometrySchlickGGX(float NdotV, float p_Roughness)
{
	float r = (p_Roughness + 1.0);
	float k = (r * r) / 8.0;

	float num = NdotV;
	float denom = NdotV * (1.0 - k) + k;

	return num / denom;
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float p_Roughness)
{
	float NdotV = max(dot(N, V), 0.0);
	float NdotL = max(dot(N, L), 0.0);
	float ggx2 = GeometrySchlickGGX(NdotV, p_Roughness);
	float ggx1 = GeometrySchlickGGX(NdotL, p_Roughness);

	return ggx1 * ggx2;
}

vec3 FresnelSchlick(float p_CosTheta, vec3 F0)
{
	return F0 + (1.0 - F0) * pow(1.0 - p_CosTheta, 5.0);
}

vec3 UnPackColor(float p_Target)
{
	return vec3
	(
		float((uint(p_Target) >> 24) & 0xff) * 0.003921568627451,
		float((uint(p_Target) >> 16) & 0xff) * 0.003921568627451,
		float((uint(p_Target) >> 8) & 0xff) * 0.003921568627451
	);
}

vec3 RotateByQuaternion(vec3 p_Vector, vec4 p_Quaternion)
{
	return p_Vector + 2.0 * cross(p_Quaternion.xyz, cross(p_Quaternion.xyz, p_Vector) + p_Quaternion.w * p_Vector);
}

bool PointInOBB(vec3 p_Point, vec3 p_ObbCenter, vec3 p_ObbHalfSize, vec4 p_ObbRotation)
{
	vec3 localPoint = RotateByQuaternion(p_Point - p_ObbCenter, vec4(-p_ObbRotation.xyz, p_ObbRotation.w));

	return
	(
		localPoint.x >= -p_ObbHalfSize.x && localPoint.x <= p_ObbHalfSize.x &&
		localPoint.y >= -p_ObbHalfSize.y && localPoint.y <= p_ObbHalfSize.y &&
		localPoint.z >= -p_ObbHalfSize.z && localPoint.z <= p_ObbHalfSize.z
	);
}

vec3 CookTorrance(vec3 p_LightDir, vec3 p_LightColor, float p_Luminosity)
{
	const vec3 N = g_Normal;
	const vec3 V = g_ViewDir;
	const vec3 L = p_LightDir;
	const vec3 H = normalize(V + L);
	const vec3 F0 = mix(vec3(0.04), g_Albedo, g_Metallic);

	const float NDF = DistributionGGX(N, H, g_Roughness);
	const float G = GeometrySmith(N, V, L, g_Roughness);
	const vec3 F = FresnelSchlick(max(dot(H, V), 0.0), F0);

	const float NdotL = max(dot(N, L), 0.0);
	const vec3 kD = (vec3(1.0) - F) * (1.0 - g_Metallic);
	const vec3 specular = NDF * G * F / max(4.0 * max(dot(N, V), 0.0) * NdotL, 0.001);

	return (kD * g_Albedo / PI + specular) * p_LightColor * p_Luminosity * NdotL;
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

	const vec3 lightDirection = normalize(lightPosition - fs_in.FragPos);
	const float luminosity = LuminosityFromAttenuation(p_Light);

	return CookTorrance(lightDirection, lightColor, intensity * luminosity);
}

vec3 ComputeDirectionalLight(mat4 p_Light)
{
	return CookTorrance(-p_Light[1].rgb, UnPackColor(p_Light[2][0]), p_Light[3][3]);
}

vec3 ComputeAmbientBoxLight(mat4 p_Light)
{
	const vec3 lightPosition = p_Light[0].rgb;
	const vec3 lightColor = UnPackColor(p_Light[2][0]);
	const float intensity = p_Light[3][3];
	const vec3 size = vec3(p_Light[0][3], p_Light[1][3], p_Light[2][3]);
	const vec4 rotation = vec4(p_Light[1].xyz, p_Light[2][1]);

	return PointInOBB(fs_in.FragPos, lightPosition, size, rotation) ? g_Albedo * lightColor * intensity * g_AmbientOcclusion : vec3(0.0);
}

vec3 ComputeAmbientSphereLight(mat4 p_Light)
{
	const vec3 lightPosition = p_Light[0].rgb;
	const vec3 lightColor = UnPackColor(p_Light[2][0]);
	const float intensity = p_Light[3][3];
	const float radius = p_Light[0][3];

	return distance(lightPosition, fs_in.FragPos) <= radius ? g_Albedo * lightColor * intensity * g_AmbientOcclusion : vec3(0.0);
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
	const float luminosity = LuminosityFromAttenuation(p_Light);

	// Calculate the spot intensity.
	const float theta = dot(lightDirection, normalize(-lightForward));
	const float epsilon = max(cutOff - outerCutOff, 1e-4);
	const float spotIntensity = clamp((theta - outerCutOff) / epsilon, 0.0, 1.0);

	return CookTorrance(lightDirection, lightColor, intensity * spotIntensity * luminosity);
}

void main()
{
	g_TexCoords = u_TextureOffset + fs_in.TexCoords * u_TextureTiling;
	g_ViewDir = normalize(ubo_ViewPos - fs_in.FragPos);

	const vec4 albedoTexel = texture(u_AlbedoMap, g_TexCoords) * u_Albedo;
	g_Albedo = pow(albedoTexel.rgb, vec3(2.2));

	// Occlusion, roughness and metallic are read from the red, green and blue channels (ORM convention). A grayscale map reads the same in every channel.
	g_AmbientOcclusion = texture(u_AmbientOcclusionMap, g_TexCoords).r;
	g_Roughness = texture(u_RoughnessMap, g_TexCoords).g * u_Roughness;
	g_Metallic = texture(u_MetallicMap, g_TexCoords).b * u_Metallic;

	if (u_EnableNormalMapping)
	{
		g_Normal = texture(u_NormalMap, g_TexCoords).rgb;
		g_Normal = normalize(g_Normal * 2.0 - 1.0);
		g_Normal = normalize(fs_in.TBN * g_Normal);
	}
	else
	{
		g_Normal = normalize(fs_in.Normal);
	}

	vec3 lightSum = vec3(0.0);

	for (int i = 0; i < ssbo_Lights.length(); ++i)
	{
		switch (int(ssbo_Lights[i][3][0]))
		{
			case 0: lightSum += ComputePointLight(ssbo_Lights[i]); break;
			case 1: lightSum += ComputeDirectionalLight(ssbo_Lights[i]); break;
			case 2: lightSum += ComputeAmbientBoxLight(ssbo_Lights[i]); break;
			case 3: lightSum += ComputeAmbientSphereLight(ssbo_Lights[i]); break;
			case 4: lightSum += ComputeSpotLight(ssbo_Lights[i]); break;
		}
	}

	vec3 color = lightSum / (lightSum + vec3(1.0));
	color = pow(color, vec3(1.0 / 2.2));

	FRAGMENT_COLOR = vec4(color, albedoTexel.a);
}

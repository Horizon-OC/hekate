#version 460

layout (location = 0) flat in uvec4 va;
layout (location = 1) flat in uvec4 vb;

layout (location = 0) out vec4 color;

layout (binding = 0) uniform sampler2D src;

void main()
{
	vec2 pos    = gl_FragCoord.xy;
	vec2 target = vec2(vb.y & 0xFFFFu, vb.y >> 16);

	if (va.w < 2u)
	{
		// One direction of a gaussian blur, va.z is sigma * 256.
		float sigma = float(va.z) / 256.0;
		vec2 dir = va.w == 0u ? vec2(1, 0) : vec2(0, 1);
		int radius = int(ceil(2.5 * sigma));

		vec3 sum = vec3(0);
		float total = 0.0;
		for (int k = -radius; k <= radius; k++)
		{
			float weight = exp(-float(k * k) / (2.0 * sigma * sigma));
			sum   += textureLod(src, (pos + float(k) * dir) / target, 0.0).rgb * weight;
			total += weight;
		}
		color = vec4(sum / total, 1.0);
	}
	else if (va.w == 2u)
		color = vec4(texelFetch(src, ivec2(pos), 0).rgb, 1.0);
	else
	{
		// The blur, in a rounded rectangle. va.z is the radius, vb.zw the
		// rectangle before clipping.
		vec2 origin = vec2(int(vb.z << 16) >> 16, int(vb.z) >> 16);
		vec2 half_size = vec2(vb.w & 0xFFFFu, vb.w >> 16) * 0.5;
		float r = float(va.z);

		vec2 q = abs(pos - origin - half_size) - (half_size - r);
		float d = length(max(q, vec2(0))) + min(max(q.x, q.y), 0.0) - r;

		color = vec4(textureLod(src, pos / target, 0.0).rgb, clamp(0.5 - d, 0.0, 1.0));
	}
}

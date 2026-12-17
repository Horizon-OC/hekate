#version 460

layout (location = 0) flat in uvec4 va;
layout (location = 1) flat in uvec4 vb;

layout (location = 0) out vec4 color;

layout (std430, binding = 0) readonly buffer Pixels
{
	uint data[];
};

void main()
{
	ivec2 size  = ivec2(va.y & 0xFFFFu, va.y >> 16);
	ivec2 local = ivec2(gl_FragCoord.xy) - ivec2(va.x & 0xFFFFu, va.x >> 16);
	local = clamp(local, ivec2(0), size - 1);
	uint i = uint(local.y * size.x + local.x);

	uint c = va.z;
	if (va.w == 1u)
	{
		uint coverage = (data[vb.x + (i >> 2)] >> ((i & 3u) * 8u)) & 0xFFu;
		c = (c & 0xFFFFFFu) | (coverage << 24);
	}
	else if (va.w == 2u)
		c = data[vb.x + i];

	vec4 v = vec4((c >> 16) & 0xFFu, (c >> 8) & 0xFFu, c & 0xFFu, c >> 24) / 255.0;
	color = vec4(v.rgb * v.a, v.a);
}

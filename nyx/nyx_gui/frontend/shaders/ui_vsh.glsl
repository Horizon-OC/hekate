#version 460

// a: x | y << 16, w | h << 16, color, type. b.x: offset of the pixels, in words.
layout (location = 0) in uvec4 a;
layout (location = 1) in uvec4 b;

layout (location = 0) flat out uvec4 va;
layout (location = 1) flat out uvec4 vb;

void main()
{
	const vec2 corners[6] = vec2[](
		vec2(0, 0), vec2(1, 0), vec2(1, 1),
		vec2(0, 0), vec2(1, 1), vec2(0, 1));

	vec2 pos  = vec2(a.x & 0xFFFFu, a.x >> 16);
	vec2 size = vec2(a.y & 0xFFFFu, a.y >> 16);
	vec2 p = pos + corners[gl_VertexID] * size;

	gl_Position = vec4(p.x / 640.0 - 1.0, 1.0 - p.y / 360.0, 0.0, 1.0);
	va = a;
	vb = b;
}

#version 460

layout (location = 0) out vec4 color;

layout (binding = 0) uniform sampler2D ui;

// Premultiplied to straight alpha, which is what VIC blends.
void main()
{
	vec4 p = texelFetch(ui, ivec2(gl_FragCoord.xy), 0);
	color = p.a > 0.0 ? vec4(min(p.rgb / p.a, vec3(1.0)), p.a) : vec4(0.0);
}

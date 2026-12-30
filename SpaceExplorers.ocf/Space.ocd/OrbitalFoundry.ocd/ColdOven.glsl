uniform sampler2D furnaceAtlas;

slice(texture)
{
	vec4 color = texture(furnaceAtlas, texcoord);
	// The two sides of the oven have separate patches of baked fire.
	float radius = min(distance(texcoord, vec2(0.089, 0.277)),
	                   distance(texcoord, vec2(0.740, 0.624)));
	color.rgb *= mix(0.015, 1.0, smoothstep(0.046, 0.050, radius));
	fragColor *= color;
}

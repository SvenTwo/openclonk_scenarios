uniform sampler2D willowAtlas;

slice(texture)
{
    vec4 color = texture(willowAtlas, texcoord);
    // The willow atlas has a neutral gray matte around the orange leaf sprays.
    if (color.b > 0.27 && color.r < 1.5 * color.b) discard;
    fragColor *= color;
}

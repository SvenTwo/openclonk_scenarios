uniform sampler2D willowAtlas;

slice(texture)
{
    vec4 color = texture(willowAtlas, texcoord);
    // Neutral texels surround the sprays. Filtering also blends that matte
    // into orange edges, so discard low chroma and remove residual gray.
    float warmth = color.r - max(color.g, color.b);
    if (warmth < max(0.046, 0.30 * color.r)) discard;
    if (color.b > 0.12) {
        float matte = clamp((color.b - 0.08) / 0.42, 0.0, 0.85);
        color.rgb = clamp((color.rgb - vec3(0.5 * matte)) / (1.0 - matte), 0.0, 1.0);
    }
    fragColor *= color;
}

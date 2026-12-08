uniform vec4 spriteRect;
uniform float progress;

void main(){
    vec2 uv = (gl_TexCoord[0].xy - spriteRect.xy) / spriteRect.zw;
    vec2 p = uv - vec2(0.5);
    float t = progress;
    float size = sin(t * 3.14159);

    float len = max(0.45 * size, 0.001);
    float rayH = (1.0 - smoothstep(0.0, len, abs(p.x))) * (1.0 - smoothstep(0.0, 0.025, abs(p.y)));
    float rayV = (1.0 - smoothstep(0.0, len, abs(p.y))) * (1.0 - smoothstep(0.0, 0.025, abs(p.x)));


    float dots = 0.0;
    for(int i = 0; i < 6; i++){
        float angle = float(i) * 1.0472 + 0.4;
        vec2 pos = vec2(cos(angle), sin(angle)) * (0.12 + 0.33 * t);
        dots = max(dots, 1.0 - smoothstep(0.0, 0.035 * (1.0 - t) + 0.005, length(p - pos)));

    }

    float glow = (1.0 - smoothstep(0.0, 0.18, length(p))) * size * 0.6;
    float star = max(rayH, rayV);
    float alpha = clamp(max(max(star, glow), dots * (1.0 - t)), 0.0, 1.0);
    vec3 color = mix(vec3(1.0, 0.85, 0.35), vec3(1.0), clamp(star + glow, 0.0, 1.0));
    gl_FragColor = vec4(color, alpha);
}
uniform vec4 spriteRect;
uniform float progress;

float puff(vec2 uv, vec2 center, float radius){
    float wobble = 0.02 * sin(uv.x * 25.0 + uv.y * 19.0 + progress * 6.0);
    float d = length(uv - center) + wobble;
    return 1.0 - smoothstep(radius * 0.55, radius, d);
}

void main(){
    vec2 uv = (gl_TexCoord[0].xy - spriteRect.xy) / spriteRect.zw;
    float t = progress;
    float grow = 0.4 + 0.6 * t;
    float rise = 0.12 * t;

    float d = 0.0;
     d = max(d, puff(uv, vec2(0.50 - 0.28 * t, 0.78 - rise), 0.20 * grow));
     d = max(d, puff(uv, vec2(0.50 + 0.28 * t, 0.78 - rise), 0.20 * grow));
     d = max(d, puff(uv, vec2(0.50 - 0.10 * t, 0.70 - 2.0 * rise), 0.22 * grow));
     d = max(d, puff(uv, vec2(0.50 + 0.10 * t, 0.70 - 2.0 * rise), 0.18 * grow));

     float fade = 1.0 - t;
     float alpha = d * fade * fade;
     vec3 color = mix(vec3(0.95, 0.97, 1.0), vec3(0.72, 0.78, 0.88), uv.y);
     gl_FragColor = vec4(color, alpha);
}
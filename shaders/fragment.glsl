#version 330 core
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uField;
uniform float uScale;
uniform int uMode; // 0 = density (R32F), 1 = velocity (RG32F: u, v)

void main() {
    // grid row 0 is texture row 0 (bottom), matching y-up with gravity pointing down
    vec2 s = texture(uField, vUV).rg;
    if (uMode == 0) {
        float d = clamp(s.r * uScale, 0.0, 1.0);
        FragColor = vec4(vec3(d), 1.0);
    } else {
        // +x -> red, +y -> blue; negative components clamp to 0
        vec2 vel = clamp(s * uScale, 0.0, 1.0);
        FragColor = vec4(vel.x, 0.0, vel.y, 1.0);
    }
}

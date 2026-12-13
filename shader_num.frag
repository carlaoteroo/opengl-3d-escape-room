#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D textura;
uniform vec3 color;

void main() {
    vec4 texColor = texture(textura, TexCoord);
    FragColor = vec4(color * texColor.rgb, texColor.a);
}
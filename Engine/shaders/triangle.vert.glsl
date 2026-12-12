#version 450

layout(std140, set = 1, binding = 0) uniform TransformData
{
    mat4 mvp;
};

layout(location = 0) out vec3 v_color;

vec3 positions[8] = vec3[](
    vec3(-0.5, -0.5, -0.5), // 0
    vec3( 0.5, -0.5, -0.5), // 1
    vec3( 0.5, 0.5, -0.5), // 2
    vec3(-0.5, 0.5, -0.5), // 3

    vec3(-0.5, -0.5, 0.5), // 4
    vec3( 0.5, -0.5, 0.5), // 5
    vec3( 0.5, 0.5, 0.5), // 6
    vec3(-0.5, 0.5, 0.5) // 7
);

const int indices[36] = int[](
    0, 2, 1, 0, 3, 2, // Front: -Z
    4, 5, 6, 4, 6, 7,  // Back: +Z
    0, 4, 7, 0, 7, 3, // Left: -X
    1, 2, 6, 1, 6, 5,  // Right +X
    0, 1, 5, 0, 5, 4, // Bottom -Y
    3, 7, 6, 3, 6, 2  // Top +Y
);

const vec3 faceColors[6] = vec3[](
    vec3(1.0, 0.2, 0.2), // Front: Red
    vec3(0.2, 0.4, 1.0), // Back: blue
    vec3(1.0, 0.9, 0.2), // Left: yellow
    vec3(0.2, 0.8, 0.3), // Right: green
    vec3(0.7, 0.2, 1.0), // Bottom: purple
    vec3(1.0, 0.5, 0.1)  // Top: orange
);

vec3 colors[3] = vec3[](
    vec3(1.0, 0.25, 0.30),
    vec3(0.30, 1.0, 0.25),
    vec3(0.25, 0.30, 1.0)
);

void main() {
    int cornerIndex = indices[gl_VertexIndex];
    int faceIndex = gl_VertexIndex / 6;

    vec3 localPosition = positions[cornerIndex];

    gl_Position = mvp * vec4(localPosition, 1.0);
    v_color = faceColors[faceIndex];
}

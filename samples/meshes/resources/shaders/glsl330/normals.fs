
#version 330

in vec3 fragNormal;

out vec4 finalColor;

uniform vec4 baseColor;

void main()
{
    vec3 N = normalize(fragNormal);

    // Fixed directional light
    vec3 L = normalize(vec3(-0.5, 1.0, -0.5));

    // Lambert diffuse
    float diffuse = max(dot(N, L), 0.0);

    // Ambient component
    float ambient = 0.2;

    float lighting = ambient + diffuse * 0.8;

    vec3 color = baseColor.rgb * lighting;

    finalColor = vec4(color, baseColor.a);
}

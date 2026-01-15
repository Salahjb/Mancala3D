#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform vec3 viewPos;
uniform vec3 objectColor; 
uniform sampler2D diffuseTexture; 
uniform bool useTexture;

// --- NEW LIGHT STRUCT UNIFORMS ---
uniform vec3 lightPos; 
uniform vec3 lightAmbient;
uniform vec3 lightDiffuse;
uniform vec3 lightSpecular;

void main() {
    // 1. Ambient
    vec3 ambient = lightAmbient;
  	
    // 2. Diffuse 
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = lightDiffuse * diff;

    // 3. Specular
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);  
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = lightSpecular * spec;  

    vec3 lightResult = (ambient + diffuse + specular);

    if (useTexture) {
        vec4 texColor = texture(diffuseTexture, TexCoords);
        FragColor = vec4(lightResult, 1.0) * texColor * vec4(objectColor, 1.0);
    } else {
        FragColor = vec4(lightResult * objectColor, 1.0);
    }
}
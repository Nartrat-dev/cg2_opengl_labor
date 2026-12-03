#version 410

struct LightParameters {
    float ambientFactor;
    float diffuseFactor;
    float specFactor;
    float shininess;
};

// in
in vec3 colorForFragmentShader;
in vec3 normalVectorForFragmentShader;
in vec3 fragPos;
in vec2 uvForFragmentShader;

uniform LightParameters params;
uniform vec3 lightPos;                  // Position der Lichtquelle
uniform sampler2D myTextureSampler;     // Sampler = Variable, mit auf eine zweidimensional Textur zugegriffen werden kann

// Position der Kamera
const vec3 cameraPos = vec3(0.0, 0.0, 1.0);

// out
out vec4 colorOfMyChoice;

void main()
{
    // Normalenvektor normalisieren (auf Länge 1 bringen)
    vec3 normalDir = normalize(normalVectorForFragmentShader);

    // Richtung zur Lichtquelle berechnen
    vec3 lightDir = normalize(lightPos - fragPos);

    // Richtung zur Kamera berechnen
    vec3 viewDir = normalize(cameraPos - fragPos);

    // Reflektierte Richtung des Vektors berechnen
    vec3 reflectDir = reflect(-lightDir, normalDir);

    // Beleuchtung
    float ambient = params.ambientFactor;                                                               // Ambiente Lichtkomponente
    float diffuse = max(dot(normalDir, lightDir), 0.0) * params.diffuseFactor;                          // Diffuse Lichtkomponente
    float specular = pow(max(dot(viewDir, reflectDir), 0.0), params.shininess) * params.specFactor;     // Spiegelnde Lichtkomponente
    
    float lighting = ambient + diffuse + specular;      // Gesamte Beleuchtung 

    // Farbe
    vec4 texColor = texture(myTextureSampler, uvForFragmentShader);     // liest Farbe an der jeweiligen UV-Koordinate aus
    colorOfMyChoice = vec4(texColor.rgb * lighting, texColor.a);        // Multipliziere RGB-Werte mit Beleuchtung, Ergebnis: vec4(R,G,B,A)
}

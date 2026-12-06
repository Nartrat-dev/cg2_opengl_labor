#version 410

struct LightParameters {
    float ambientFactor;
    float diffuseFactor;
    float specFactor;
    float shininess;
};

// Zufallsfunktion (Pseudozufall)
// Nimmt zweidimensionale Position entgegen, erzeugt Zahlenwert aus Skalarprodukt
// Sinus verändert Wert nichtlinear, Multiplikation mit großer Zahl verursacht variierende Werte
// fract begrenzt Ergebnis auf 0-1
float random(vec2 uv)
{
    return fract(sin(dot(uv.xy, vec2(12.9898, 78.233))) * 43758.5453);
}

// in
in vec3 normalVectorForFragmentShader;
in vec3 fragPos;
in vec2 uvForFragmentShader;

uniform LightParameters params;
uniform vec3 lightPos;                  // Position der Lichtquelle
uniform sampler2D myTextureSampler;     // Sampler = Variable, mit auf eine zweidimensional Textur zugegriffen werden kann
uniform float time;                     // Zeitkomponente

// Position der Kamera
const vec3 cameraPos = vec3(0.0, 0.0, 1.0);

// out
out vec4 colorOfMyChoice;

// ---------------------- Einstellungen fuer den Glitzereffekt ----------------------
const float SPARKLE_GRID_SIZE      = 1000.0; // Anzahl Glitzerzellen pro Textur-Richtung
const float SPARKLE_CELL_THRESHOLD = 0.99;   // nur Zellen mit Zufallswert darueber koennen glitzern
                                             // (0.99 => ca. 1% aller Zellen)
const float SPARKLE_SPEED          = 3.0;    // Geschwindigkeit des Aufblitzens (Radiant pro Sekunde)
const float SPARKLE_SHARPNESS      = 8.0;    // Je hoeher, desto kuerzer und schaerfer der Blitz
const float SPARKLE_INTENSITY      = 1.0;    // Maximale Helligkeit eines Blitzes
// ----------------------------------------------------------------------------------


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

    vec3 finalColor = texColor.rgb;

    // ------------------------- Glitzereffekt -------------------------

    // 1) Textur in ein Raster aus kleinen Zellen unterteilen. Alle Fragmente innerhalb einer Zelle teilen sich denselben Glitzer-Zustand.
    vec2 sparkleCell = floor(uvForFragmentShader * SPARKLE_GRID_SIZE);

    // 2) Zufallswert pro Zelle: entscheidet, OB die Zelle ueberhaupt glitzern kann.
    float cellRandomValue = random(sparkleCell);

    if (cellRandomValue > SPARKLE_CELL_THRESHOLD)
    {
        // 3) Zweiter, unabhaengiger Zufallswert pro Zelle (Zelle leicht verschoben abgefragt).
        //    Er dient als Phasenverschiebung, damit nicht alle Zellen gleichzeitig blinken.
        float cellPhaseOffset = random(sparkleCell + vec2(17.0, 43.0)) * 6.2831853; // 0 .. 2*PI

        // 4) Sinus-Schwingung ueber die Zeit, pro Zelle zeitlich versetzt: Wert in [-1, 1]
        float oscillation = sin(time * SPARKLE_SPEED + cellPhaseOffset);

        // 5) Negative Halbwelle abschneiden (Zelle ist dann dunkel / kein Glitzer)
        //    und mit pow() "zuspitzen": so entstehen kurze, helle Blitze
        //    statt eines dauerhaften weichen Leuchtens.
        float sparkleBrightness = pow(max(oscillation, 0.0), SPARKLE_SHARPNESS);

        // 6) Helligkeit des Blitzes auf die Texturfarbe addieren
        finalColor += vec3(sparkleBrightness * SPARKLE_INTENSITY);
    }
    // ---------------------------------------------------------------------------------


    colorOfMyChoice = vec4(finalColor * lighting, texColor.a);        // Multipliziere RGB-Werte mit Beleuchtung, Ergebnis: vec4(R,G,B,A)
}

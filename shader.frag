#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2D textura;
uniform int usaTextura; // 1 = imagen, 0 = color liso
uniform vec3 colorRespaldo;

struct Linterna {
    int encendida;
    vec3 pos;
    vec3 dir;
    float cutoff; // Círculo interno de la luz
    float outerCutoff; //Círculo externo de la luz
    float constante;
    float lineal;
    float cuadratico;
    vec3 color;
};

uniform Linterna linterna;
uniform vec3 luzAmbiente;

struct LuzPuntual {
    int encendida;
    vec3  pos;
    float intensidad;
    float constante;
    float lineal;
    float cuadratico;
    vec3  color;
};

uniform LuzPuntual lampara;
uniform LuzPuntual antorcha;

void main()
{
    vec4 colorBase;
    if (usaTextura == 1)
        colorBase = texture(textura, TexCoord);
    else
        colorBase = vec4(colorRespaldo, 1.0);

    vec3 norm = normalize(abs(Normal));
    vec3 resultado = luzAmbiente * colorBase.rgb;

    if (lampara.encendida == 1) {
        vec3 lDir = normalize(lampara.pos - FragPos);
        float dist = length(lampara.pos - FragPos);
        float atenuacion = 1.0 / (lampara.constante + lampara.lineal * dist + lampara.cuadratico * dist * dist);
        float diff = max(dot(norm, lDir), 0.0); // dot compara direcciones
        resultado += diff * lampara.color * colorBase.rgb * atenuacion * lampara.intensidad;
    }

    if (linterna.encendida == 1) {
        vec3 lDir = normalize(linterna.pos - FragPos);
        float theta = dot(lDir, normalize(-linterna.dir));
        float epsilon = linterna.cutoff - linterna.outerCutoff;
        float intens = clamp((theta - linterna.outerCutoff) / epsilon, 0.0, 1.0);

        float dist = length(linterna.pos - FragPos);
        float atenuacion = 1.0 / (linterna.constante + linterna.lineal * dist + linterna.cuadratico * dist * dist);

        float diff = max(abs(dot(norm, lDir)), 0.0);
        vec3 difuso = diff * linterna.color * colorBase.rgb;

        vec3 viewDir = normalize(linterna.pos - FragPos);
        vec3 reflDir = reflect(-lDir, norm);
        float spec = pow(max(dot(viewDir, reflDir), 0.0), 32.0);
        vec3 especular = 0.3 * spec * linterna.color;

        resultado += (difuso + especular) * intens * atenuacion;
    }

    if (antorcha.encendida == 1) {
        vec3 lDir   = normalize(antorcha.pos - FragPos);
        float dist  = length(antorcha.pos - FragPos);
        float atten = 1.0 / (antorcha.constante + antorcha.lineal * dist + antorcha.cuadratico * dist * dist);
        float diff  = max(dot(norm, lDir), 0.0);
        resultado  += diff * antorcha.color * colorBase.rgb * atten * antorcha.intensidad;
    }

    FragColor = vec4(resultado, colorBase.a);
}
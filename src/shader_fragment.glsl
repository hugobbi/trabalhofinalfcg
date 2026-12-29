#version 330 core

// =========================
// Entradas e saídas
// =========================

// Atributos de fragmentos recebidos como entrada ("in") pelo Fragment Shader.
// Neste exemplo, este atributo foi gerado pelo rasterizador como a
// interpolação da posição global e a normal de cada vértice, definidas em
// "shader_vertex.glsl" e "models.cpp".
in vec4 position_world;
in vec4 normal;

// Posição do vértice atual no sistema de coordenadas local do modelo.
in vec4 position_model;

// Cor vertex shader (Gouraud)
in vec4 color_v;

// Matrizes computadas no código C++ e enviadas para a GPU
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// Identificador que define qual objeto está sendo desenhado no momento
// (os mesmos números estão em scene.h)
#define EARTH 0
#define CUBEMAP 2
#define ASTEROID 3
#define LASER 4
#define COW 5
#define EXPLOSION 6
#define ATMOSPHERE 7

uniform int object_id;

// Parâmetros da axis-aligned bounding box (AABB) do modelo
uniform vec4 bbox_min;
uniform vec4 bbox_max;

// Quanto da explosão já passou, de 0 a 1
uniform float progress;

// Variáveis para acesso das imagens de textura
uniform sampler2D earth_day;
uniform sampler2D earth_night;
uniform sampler2D earth_clouds;

uniform sampler2D skybox;

uniform sampler2D asteroid;

// O valor de saída ("out") de um Fragment Shader é a cor final do fragmento.
out vec4 color;

// =========================
// Texturas
// =========================

// Constantes
#define M_PI   3.14159265358979323846
#define M_PI_2 1.57079632679489661923

// Amostra uma textura com projeção esférica, escolhendo bem o mipmap. A GPU o
// escolhe pelo quanto U e V variam entre um pixel e outro, e U engana duas vezes:
//   - na emenda, salta de 1 para 0, e apareceria uma linha na superfície;
//   - perto dos polos, varia muito em pouco espaço, e tudo viraria um borrão
//     esticado na direção do polo.
vec4 textura_esferica(sampler2D imagem, vec2 uv)
{
    vec2 dx = dFdx(uv);
    vec2 dy = dFdy(uv);
    float contorno = cos((uv.y - 0.5) * M_PI); // tamanho do paralelo: 1 no equador, 0 nos polos
    dx.x = (dx.x - round(dx.x)) * contorno;
    dy.x = (dy.x - round(dy.x)) * contorno;
    return textureGrad(imagem, uv, dx, dy);
}

// Converte uma cor linear, a das contas de iluminação, para sRGB, a das telas.
// Só elevar a 1/2.2 clareia demais os tons quase pretos, e o céu fica manchado.
vec3 linear_para_srgb(vec3 linear)
{
    vec3 escuro = 12.92 * linear;
    vec3 claro = 1.055 * pow(max(linear, vec3(0.0)), vec3(1.0/2.4)) - 0.055;
    return mix(claro, escuro, lessThanEqual(linear, vec3(0.0031308)));
}

// =========================
// Programa principal
// =========================

void main()
{
    // Obtemos a posição da câmera utilizando a inversa da matriz que define o
    // sistema de coordenadas da câmera.
    vec4 origin = vec4(0.0, 0.0, 0.0, 1.0);
    vec4 camera_position = inverse(view) * origin;

    // O fragmento atual é coberto por um ponto que percente à superfície de um
    // dos objetos virtuais da cena. Este ponto, p, possui uma posição no
    // sistema de coordenadas global (World coordinates). Esta posição é obtida
    // através da interpolação, feita pelo rasterizador, da posição de cada
    // vértice.
    vec4 p = position_world;

    // Normal do fragmento atual, interpolada pelo rasterizador a partir das
    // normais de cada vértice.
    vec4 n = normalize(normal);

    // Vetor que define o sentido da fonte de luz em relação ao ponto atual.
    vec4 l = normalize(vec4(1.0,1.0,0.0,0.0));

    // Vetor que define o sentido da câmera em relação ao ponto atual.
    vec4 v = normalize(camera_position - p);

    // Blinn-Phong
    vec4 halfVector = normalize(v + l);

    // Espectro da fonte de iluminação
    vec3 I = vec3(1.0,1.0,1.0);
    // Espectro da luz ambiente
    vec3 Ia = vec3(0.2,0.2,0.2);

    // Coordenadas de textura U e V
    float U = 0.0;
    float V = 0.0;

    if (object_id == EARTH || object_id == ASTEROID)
    {
        vec4 bbox_center = (bbox_min + bbox_max) / 2.0;

        vec4 p_prime = bbox_center + (position_model - bbox_center) / length(position_model - bbox_center);
        vec4 p_vec = p_prime - bbox_center;

        float theta = atan(p_vec.x, p_vec.z);
        float phi = asin(p_vec.y);

        U = (theta + M_PI) / (2*M_PI);
        V = (phi + M_PI_2) / M_PI;
    }
    if (object_id == CUBEMAP)
    {
        vec4 bbox_center = (bbox_min + bbox_max) / 2.0;

        vec4 p_prime = bbox_center + (position_model - bbox_center) / length(position_model - bbox_center);
        vec4 p_vec = p_prime - bbox_center;

        float theta = atan(p_vec.x, p_vec.z);
        float phi = asin(p_vec.y);

        U = (theta + M_PI) / (2*M_PI);
        V = (phi + M_PI_2) / M_PI;

        color = textura_esferica(skybox, vec2(U, V));
    }
    else if (object_id == LASER)
    {
        // Quase branco no meio e vermelho nas bordas. Some aos poucos. O feixe
        // é visto quase de ponta, então comparamos a normal só com a parte do
        // sentido da câmera que é perpendicular a ele.
        vec4 eixo = normalize(model * vec4(1.0, 0.0, 0.0, 0.0));
        vec4 lado = normalize(v - dot(v, eixo) * eixo);
        float center = max(0.0, dot(n, lado));
        color.rgb = mix(vec3(1.0, 0.03, 0.01), vec3(1.0, 0.4, 0.2), pow(center, 6.0));
        color.a = center * center * (1.0 - progress);
    }
    else if (object_id == EXPLOSION)
    {
        // Vai do amarelo ao vermelho, mais forte no centro que na borda
        float center = max(0.0, dot(n, v));
        color.rgb = mix(vec3(1.0, 0.8, 0.4), vec3(1.0, 0.1, 0.02), progress);
        color.a = center * center * (1.0 - progress);
    }
    else if (object_id == ATMOSPHERE)
    {
        // Só o lado de dentro de uma esfera um pouco maior que a Terra é
        // desenhado: é o que sobra em volta dela. Some para fora e à noite.
        float profundidade = -dot(n, v);
        float dia = smoothstep(-0.3, 0.5, dot(n, l));
        color.rgb = vec3(0.25, 0.55, 1.0);
        color.a = 0.9 * dia * pow(smoothstep(0.0, 0.35, profundidade), 2.0);
    }
    else
    {
        if (object_id == EARTH)
        {
            vec3 Kd0 = textura_esferica(earth_day, vec2(U,V)).rgb; // Refletância difusa

            float lambert = max(0,dot(n,l));
            float intensity_night_lights = 700.0;
            if (lambert == 0)
            {
                Kd0 += intensity_night_lights*textura_esferica(earth_night, vec2(U,V)).rgb; // adiciona luz das cidades
            }
            float instensity_clouds = 5.0;
            Kd0 += instensity_clouds*textura_esferica(earth_clouds, vec2(U,V)).rgb; // adiciona nuvens
            vec3 lambert_diffuse_term = Kd0*I*(lambert+0.001);

            // Atmosfera: perto da borda, a luz atravessa mais ar e fica azulada
            float borda = pow(1.0 - max(0.0, dot(n, v)), 3.0);
            vec3 atmosfera = vec3(0.10, 0.30, 0.70) * borda * smoothstep(-0.1, 0.6, dot(n, l));

            color.rgb = lambert_diffuse_term + atmosfera;
            color.a = 1;
        }
        else if (object_id == ASTEROID)
        {
            vec3 Kd0 = textura_esferica(asteroid, vec2(U,V)).rgb;
            vec3 Ks = vec3(0.2, 0.2, 0.2);
            vec3 Ka = vec3(0.0, 0.0, 0.0);
            float q = 32.0;

            // Termo ambiente
            vec3 ambient_term = Ka*Ia;
            // Termo especular utilizando o modelo de iluminação de Blinn-Phong
            vec3 blinn_phong_specular_term = Ks*I*pow(max(0, dot(n, halfVector)), q);
            // Equação de Iluminação
            float lambert = max(0,dot(n,l));
            vec3 lambert_diffuse_term = Kd0*I*(lambert+0.12); // claro o bastante para ser visto de longe

            color.rgb = lambert_diffuse_term + ambient_term + blinn_phong_specular_term;
            color.a = 1;
        }
        else if (object_id == COW)
        {
            color = color_v; // cor calculada no Vertex Shader (Gouraud Shading)
        }
    }

    color.rgb = linear_para_srgb(color.rgb);
}

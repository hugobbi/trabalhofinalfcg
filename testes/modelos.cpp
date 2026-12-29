// Testes da leitura, geração e medida dos modelos

#include <map>
#include <tuple>
#include <utility>

#include <glm/vec3.hpp>
#include <glm/geometric.hpp>

#include "confere.h"
#include "models.h"

// =========================
// Ferramentas
// =========================

static glm::vec3 posicao(const ObjModel& modelo, int vertice)
{
    const float* v = &modelo.attrib.vertices[3*vertice];
    return glm::vec3(v[0], v[1], v[2]);
}

static glm::vec3 normal(const ObjModel& modelo, int vertice)
{
    const float* n = &modelo.attrib.normals[3*vertice];
    return glm::vec3(n[0], n[1], n[2]);
}

// Tetraedro com uma quina em (deslocamento, deslocamento, deslocamento)
static ObjModel tetraedro(float deslocamento)
{
    ObjModel modelo;
    modelo.shapes.resize(1);
    const glm::vec3 quinas[4] = { {0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1} };
    for (const glm::vec3& quina : quinas)
    {
        modelo.attrib.vertices.push_back(quina.x + deslocamento);
        modelo.attrib.vertices.push_back(quina.y + deslocamento);
        modelo.attrib.vertices.push_back(quina.z + deslocamento);
    }

    const int faces[12] = { 0,2,1, 0,1,3, 0,3,2, 1,2,3 };
    for (int vertice : faces)
    {
        tinyobj::index_t indice;
        indice.vertex_index = vertice;
        indice.normal_index = -1;
        indice.texcoord_index = -1;
        modelo.shapes[0].mesh.indices.push_back(indice);
    }
    modelo.shapes[0].mesh.num_face_vertices.assign(4, 3);
    return modelo;
}

// =========================
// Testes
// =========================

static void testaEsfera()
{
    const int meridianos = 12, paralelos = 6;
    const ObjModel esfera = CreateSphere(meridianos, paralelos);
    const std::vector<tinyobj::index_t>& indices = esfera.shapes[0].mesh.indices;
    confere(indices.size() == 3u * 2*meridianos*(paralelos - 1), "esfera: número de triângulos");

    bool raioUm = true;
    for (const tinyobj::index_t& indice : indices)
    {
        raioUm = raioUm && quaseIgual(glm::length(posicao(esfera, indice.vertex_index)), 1.0f);
    }
    confere(raioUm, "esfera: todo vértice está a 1 do centro");

    // Um triângulo virado para dentro sumiria com o Backface Culling. E em uma
    // superfície sem buracos, cada aresta aparece uma vez em cada sentido.
    bool paraFora = true;
    typedef std::tuple<int, int, int> Ponto;
    std::map<std::pair<Ponto, Ponto>, int> arestas;
    for (size_t i = 0; i < indices.size(); i += 3)
    {
        glm::vec3 p[3];
        Ponto chave[3];
        for (int k = 0; k < 3; ++k)
        {
            p[k] = posicao(esfera, indices[i + k].vertex_index);
            const glm::vec3 r = p[k]*1000.0f + 5000.5f;
            chave[k] = Ponto((int)r.x, (int)r.y, (int)r.z);
        }
        paraFora = paraFora && glm::dot(glm::cross(p[1] - p[0], p[2] - p[0]), p[0]) > 0.0f;
        for (int k = 0; k < 3; ++k)
        {
            arestas[std::make_pair(chave[k], chave[(k + 1) % 3])]++;
        }
    }
    confere(paraFora, "esfera: triângulos virados para fora");

    bool fechada = true;
    for (const auto& aresta : arestas)
    {
        const auto inversa = arestas.find(std::make_pair(aresta.first.second, aresta.first.first));
        fechada = fechada && aresta.second == 1 && inversa != arestas.end() && inversa->second == 1;
    }
    confere(fechada, "esfera: superfície sem buracos");
}

static void testaNormais()
{
    ObjModel modelo = tetraedro(0.0f);
    ComputeNormals(&modelo);

    bool unitarias = true;
    for (int vertice = 0; vertice < 4; ++vertice)
    {
        unitarias = unitarias && quaseIgual(glm::length(normal(modelo, vertice)), 1.0f);
    }
    confere(unitarias, "normais: têm tamanho 1");
    confere(glm::dot(normal(modelo, 0), glm::vec3(-1.0f)) > 0.0f, "normais: apontam para fora");

    const std::vector<float> antes = modelo.attrib.normals;
    ComputeNormals(&modelo);
    confere(modelo.attrib.normals == antes, "normais: não mexe em quem já as tem");
}

static void testaCaixaEnvolvente()
{
    const ModelBounds positivo = ComputeBounds(tetraedro(2.0f));
    confere(positivo.min == glm::vec3(2.0f) && positivo.max == glm::vec3(3.0f), "caixa envolvente: modelo longe da origem");

    // A versão antiga dizia que o máximo era zero
    const ModelBounds negativo = ComputeBounds(tetraedro(-5.0f));
    confere(negativo.min == glm::vec3(-5.0f) && negativo.max == glm::vec3(-4.0f), "caixa envolvente: só coordenadas negativas");
}

static void testaArquivos()
{
    // As colisões usam o máximo como metade do tamanho, o que só vale para
    // modelos centrados na origem
    for (const char* arquivo : { "data/3d_models/asteroid.obj", "data/3d_models/cow.obj" })
    {
        const ModelBounds limites = ComputeBounds(LoadObjModel(arquivo));
        confere(glm::length(limites.max + limites.min) < 0.01f, "arquivos: modelo centrado na origem");
    }
}

void testaModelos()
{
    testaEsfera();
    testaNormais();
    testaCaixaEnvolvente();
    testaArquivos();
}

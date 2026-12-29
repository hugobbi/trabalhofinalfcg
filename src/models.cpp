#define _USE_MATH_DEFINES // M_PI não existe em todo compilador sem isto
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

#include <glm/vec4.hpp>

#include "files.h"
#include "matrices.h"
#include "models.h"

// =========================
// Leitura
// =========================

ObjModel LoadObjModel(const char* filename)
{
    printf("Carregando modelo \"%s\"... ", filename);

    // Veja https://github.com/tinyobjloader/tinyobjloader
    ObjModel model;
    std::string error;
    bool ok = tinyobj::LoadObj(&model.attrib, &model.shapes, &model.materials, &error,
                               ProjectFile(filename).c_str());
    if (!error.empty())
    {
        fprintf(stderr, "\n%s\n", error.c_str());
    }
    if (!ok)
    {
        fprintf(stderr, "ERROR: Cannot load model \"%s\".\n", filename);
        std::exit(EXIT_FAILURE);
    }

    printf("OK.\n");
    return model;
}

// =========================
// Modelos gerados por código
// =========================

// Acrescenta triângulos em que cada vértice usa a normal de mesmo número
static void AddTriangles(tinyobj::mesh_t* mesh, const std::vector<int>& vertices)
{
    for (int vertex : vertices)
    {
        tinyobj::index_t index;
        index.vertex_index = vertex;
        index.normal_index = vertex;
        index.texcoord_index = -1;
        mesh->indices.push_back(index);
    }
    mesh->num_face_vertices.insert(mesh->num_face_vertices.end(), vertices.size() / 3, 3);
}

ObjModel CreateSphere(int meridians, int parallels)
{
    ObjModel model;
    model.shapes.resize(1);

    for (int j = 0; j <= parallels; ++j)
    {
        float phi = M_PI * j / parallels - M_PI_2; // de -pi/2 a +pi/2
        for (int i = 0; i <= meridians; ++i)
        {
            float theta = 2 * M_PI * i / meridians;
            const float position[3] = { cosf(phi)*sinf(theta), sinf(phi), cosf(phi)*cosf(theta) };

            // Numa esfera de raio 1, a normal é a própria posição
            model.attrib.vertices.insert(model.attrib.vertices.end(), position, position + 3);
            model.attrib.normals.insert(model.attrib.normals.end(), position, position + 3);
        }
    }

    const int row = meridians + 1; // vértices por paralelo
    for (int j = 0; j < parallels; ++j)
    {
        for (int i = 0; i < meridians; ++i)
        {
            const int a = j*row + i, b = a + 1, c = a + row, d = c + 1;

            // Nos polos, um dos dois triângulos não tem área
            if (j > 0)
            {
                AddTriangles(&model.shapes[0].mesh, { a, b, d });
            }
            if (j < parallels - 1)
            {
                AddTriangles(&model.shapes[0].mesh, { a, d, c });
            }
        }
    }

    return model;
}

ObjModel CreateSquare()
{
    ObjModel model;
    model.shapes.resize(1);
    model.attrib.vertices = { -1,-1,0,  +1,-1,0,  +1,+1,0,  -1,+1,0 };
    model.attrib.normals  = {  0, 0,1,   0, 0,1,   0, 0,1,   0, 0,1 };
    AddTriangles(&model.shapes[0].mesh, { 0,1,2, 0,2,3 });
    return model;
}

// =========================
// Medidas e normais
// =========================

// Posição de um vértice do modelo
static glm::vec4 VertexPosition(const ObjModel& model, int vertex_index)
{
    const float* v = &model.attrib.vertices[3*vertex_index];
    return glm::vec4(v[0], v[1], v[2], 1.0f);
}

void ComputeNormals(ObjModel* model)
{
    if (!model->attrib.normals.empty())
    {
        return;
    }

    // A normal de cada vértice é a média das normais dos triângulos que o
    // compartilham, o método proposto por Gouraud.
    size_t num_vertices = model->attrib.vertices.size() / 3;
    std::vector<int> num_triangles_per_vertex(num_vertices, 0);
    std::vector<glm::vec4> vertex_normals(num_vertices, glm::vec4(0.0f, 0.0f, 0.0f, 0.0f));

    for (tinyobj::shape_t& shape : model->shapes)
    {
        std::vector<tinyobj::index_t>& indices = shape.mesh.indices;
        assert(indices.size() == 3*shape.mesh.num_face_vertices.size()); // só triângulos

        for (size_t first = 0; first < indices.size(); first += 3)
        {
            const glm::vec4 a = VertexPosition(*model, indices[first + 0].vertex_index);
            const glm::vec4 b = VertexPosition(*model, indices[first + 1].vertex_index);
            const glm::vec4 c = VertexPosition(*model, indices[first + 2].vertex_index);
            const glm::vec4 n = crossproduct(b - a, c - a);

            for (size_t i = first; i < first + 3; ++i)
            {
                num_triangles_per_vertex[indices[i].vertex_index] += 1;
                vertex_normals[indices[i].vertex_index] += n;
                indices[i].normal_index = indices[i].vertex_index;
            }
        }
    }

    model->attrib.normals.resize(3*num_vertices);
    for (size_t i = 0; i < num_vertices; ++i)
    {
        glm::vec4 n = vertex_normals[i] / (float)num_triangles_per_vertex[i];
        n /= norm(n);
        model->attrib.normals[3*i + 0] = n.x;
        model->attrib.normals[3*i + 1] = n.y;
        model->attrib.normals[3*i + 2] = n.z;
    }
}

ModelBounds ComputeBounds(const ObjModel& model)
{
    ModelBounds bounds;
    bounds.max = glm::vec3(std::numeric_limits<float>::lowest());
    bounds.min = glm::vec3(std::numeric_limits<float>::max());

    for (const tinyobj::shape_t& shape : model.shapes)
    {
        for (const tinyobj::index_t& index : shape.mesh.indices)
        {
            const glm::vec3 position = glm::vec3(VertexPosition(model, index.vertex_index));
            for (int axis = 0; axis < 3; ++axis)
            {
                bounds.max[axis] = std::max(bounds.max[axis], position[axis]);
                bounds.min[axis] = std::min(bounds.min[axis], position[axis]);
            }
        }
    }

    return bounds;
}

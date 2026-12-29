#include <cassert>
#include <vector>

#include "meshes.h"

// Cria um buffer com um atributo de 4 coeficientes por vértice e o liga ao VAO
// atual. "location" é o número usado em "shader_vertex.glsl".
static void SendAttribute(GLuint location, const std::vector<float>& coefficients)
{
    GLuint buffer_id;
    glGenBuffers(1, &buffer_id);
    glBindBuffer(GL_ARRAY_BUFFER, buffer_id);
    glBufferData(GL_ARRAY_BUFFER, coefficients.size() * sizeof(float), coefficients.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(location);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

Mesh UploadMesh(const ObjModel& model)
{
    // Junta os coeficientes de todos os triângulos: w = 1 nas posições, que são
    // pontos, e w = 0 nas normais, que são vetores
    std::vector<GLuint> indices;
    std::vector<float> positions;
    std::vector<float> normals;
    for (const tinyobj::shape_t& shape : model.shapes)
    {
        for (const tinyobj::index_t& index : shape.mesh.indices)
        {
            assert(index.normal_index >= 0); // veja ComputeNormals()
            const float* v = &model.attrib.vertices[3*index.vertex_index];
            const float* n = &model.attrib.normals[3*index.normal_index];
            positions.insert(positions.end(), { v[0], v[1], v[2], 1.0f });
            normals.insert(normals.end(), { n[0], n[1], n[2], 0.0f });
            indices.push_back(indices.size());
        }
    }

    Mesh mesh;
    mesh.num_indices = indices.size();
    mesh.bounds = ComputeBounds(model);

    glGenVertexArrays(1, &mesh.vertex_array_object_id);
    glBindVertexArray(mesh.vertex_array_object_id);
    SendAttribute(0, positions);
    SendAttribute(1, normals);

    // Este buffer fica ligado ao VAO, então não o "desligamos"
    GLuint indices_id;
    glGenBuffers(1, &indices_id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices_id);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

    // "Desligamos" o VAO, para nada depois daqui alterá-lo por engano
    glBindVertexArray(0);

    return mesh;
}

void DrawMesh(const Mesh& mesh)
{
    // Veja a documentação de glDrawElements() em http://docs.gl/gl3/glDrawElements
    glBindVertexArray(mesh.vertex_array_object_id);
    glDrawElements(GL_TRIANGLES, mesh.num_indices, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

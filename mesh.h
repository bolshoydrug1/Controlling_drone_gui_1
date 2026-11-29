#ifndef MESH_H
#define MESH_H

#include <QString>
#include <QVector>

/**
 * @brief Простой загрузчик OBJ (только v / vn / f, без vt и mtl).
 *
 * Читает вершины и нормали, четырёхугольники триангулирует веером,
 * раскладывает всё в чередующийся массив float:
 * [x, y, z, nx, ny, nz] на каждую вершину (GL_TRIANGLES, без индексов).
 *
 * Для нашей модели (160 вершин) этого достаточно; индексы и дедупликация
 * здесь не нужны.
 */
class Mesh
{
public:
    bool load(const QString &path);

    bool isEmpty() const { return m_vertices.isEmpty(); }
    const QVector<float> &vertices() const { return m_vertices; }
    int vertexCount() const { return m_vertices.size() / 6; }

private:
    QVector<float> m_vertices; // 6 float на вершину
};

#endif // MESH_H

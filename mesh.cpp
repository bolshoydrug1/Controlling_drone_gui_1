#include "mesh.h"

#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QVector3D>
#include <QDebug>

namespace {
// OBJ-индексы отсчитываются с 1; отрицательные — с конца текущего списка.
QVector3D resolve(const QVector<QVector3D> &arr, int index)
{
    if (index > 0)
        return arr.value(index - 1);
    if (index < 0)
        return arr.value(arr.size() + index);
    return QVector3D();
}
}

bool Mesh::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Mesh::load: не удалось открыть" << path;
        return false;
    }

    QVector<QVector3D> positions;
    QVector<QVector3D> normals;
    m_vertices.clear();

    const QRegularExpression ws("\\s+");
    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#'))
            continue;

        const QStringList p = line.split(ws, Qt::SkipEmptyParts);
        if (p.isEmpty())
            continue;

        if (p[0] == "v" && p.size() >= 4) {
            positions.append(QVector3D(p[1].toFloat(), p[2].toFloat(), p[3].toFloat()));
        } else if (p[0] == "vn" && p.size() >= 4) {
            normals.append(QVector3D(p[1].toFloat(), p[2].toFloat(), p[3].toFloat()));
        } else if (p[0] == "f" && p.size() >= 4) {
            // f v/vt/vn ... — берём индексы вершин и нормалей (vt игнорируем)
            const int n = p.size() - 1;
            QVector<int> vi(n), ni(n);
            for (int i = 0; i < n; ++i) {
                const QStringList idx = p[i + 1].split('/');
                vi[i] = idx.value(0).toInt();
                ni[i] = (idx.size() >= 3) ? idx.value(2).toInt() : 0;
            }

            // веерная триангуляция (четырёхугольник -> 2 треугольника)
            for (int t = 1; t + 1 < n; ++t) {
                const int tri[3] = { 0, t, t + 1 };

                const QVector3D p0 = resolve(positions, vi[tri[0]]);
                const QVector3D p1 = resolve(positions, vi[tri[1]]);
                const QVector3D p2 = resolve(positions, vi[tri[2]]);
                const QVector3D faceNormal =
                    QVector3D::crossProduct(p1 - p0, p2 - p0).normalized();

                for (int k = 0; k < 3; ++k) {
                    const QVector3D pos = resolve(positions, vi[tri[k]]);
                    const QVector3D nrm =
                        (ni[tri[k]] != 0) ? resolve(normals, ni[tri[k]]) : faceNormal;
                    m_vertices << pos.x() << pos.y() << pos.z()
                               << nrm.x() << nrm.y() << nrm.z();
                }
            }
        }
    }

    return !m_vertices.isEmpty();
}

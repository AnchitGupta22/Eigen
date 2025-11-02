
#include <lightwave.hpp>

#include "../core/plyparser.hpp"
#include "accel.hpp"

namespace lightwave
{

    /**
     * @brief A shape consisting of many (potentially millions) of triangles, which share an index and vertex buffer.
     * Since individual triangles are rarely needed (and would pose an excessive amount of overhead), collections of
     * triangles are combined in a single shape.
     */

    class TriangleMesh : public AccelerationStructure
    {

        /**
         * @brief The index buffer of the triangles.
         * The n-th element corresponds to the n-th triangle, and each component of the element corresponds to one
         * vertex index (into @c m_vertices ) of the triangle.
         * This list will always contain as many elements as there are triangles.
         */
        std::vector<Vector3i> m_triangles;
        /**
         * @brief The vertex buffer of the triangles, indexed by m_triangles.
         * Note that multiple triangles can share vertices, hence there can also be fewer than @code 3 * numTriangles @endcode
         * vertices.
         */
        std::vector<Vertex> m_vertices;
        /// @brief The file this mesh was loaded from, for logging and debugging purposes.
        std::filesystem::path m_originalPath;
        /// @brief Whether to interpolate the normals from m_vertices, or report the geometric normal instead.
        bool m_smoothNormals;

        ref<Texture> m_normal;

        inline void populate(SurfaceEvent &surf, const Point &position, const Vector &normal, const Vector &tangent, const Vector &bitangent, const Ray &ray, const Vector2 &textcoord) const
        {
            surf.position = position;

            // Set UV coordinates
            surf.uv.x() = textcoord.x();
            surf.uv.y() = textcoord.y();

            // Update intersection information
            surf.frame.normal = normal;

            if (m_normal)
            {
                surf.frame.tangent = tangent.normalized();
                surf.frame.bitangent = bitangent.normalized();
            }
            else
            {
                surf.frame.tangent = (ray.direction.cross(surf.frame.normal)).normalized();
                surf.frame.bitangent = surf.frame.normal.cross(surf.frame.tangent);
            }

            surf.pdf = 0; // as mentioned in Assignment 1
        }

    protected:
        int numberOfPrimitives() const override
        {
            return int(m_triangles.size());
        }

        bool intersect(int primitiveIndex, const Ray &ray, Intersection &its, Sampler &rng) const override
        {

            const Vector3i vertex_idx = m_triangles[primitiveIndex];
            const Vertex v0 = m_vertices.at(vertex_idx[0]);
            const Vertex v1 = m_vertices.at(vertex_idx[1]);
            const Vertex v2 = m_vertices.at(vertex_idx[2]);

            const Vector e1 = Vector(v1.position - v0.position);
            const Vector e2 = Vector(v2.position - v0.position);

            const Vector pvec = ray.direction.cross(e2);
            const float det_M = e1.dot(pvec);

            // if ray is parallel to the triangle
            if (det_M < 1e-8 && det_M > -1e-8)
                return false;

            const float inv_det = 1.f / det_M;
            const Vector T = ray.origin - v0.position;
            const float u = T.dot(pvec) * inv_det;

            if (u < 0.0 || u > 1.0)
                return false;

            const Vector qvec = T.cross(e1);
            const float v = ray.direction.dot(qvec) * inv_det;

            // check if intersection is inside triangle
            if (v < 0.0 || (u + v) > 1.0)
                return false;

            const float t = e2.dot(qvec) * inv_det;

            if (t < Epsilon || t > its.t)
                return false;

            // its.t = t;

            const Point position = ray(t);

            Vector normal;
            Vector2 textcoord;

            // * if m_smoothNormals is true, interpolate the vertex normals from m_vertices
            // * if m_smoothNormals is false, use the geometrical normal (can be computed from the vertex positions)
            const Vector2 bary = Vector2(u, v);

            if (m_smoothNormals)
            {
                normal = Vertex::interpolate(bary, v0, v1, v2).normal.normalized();
                textcoord = Vertex::interpolate(bary, v0, v1, v2).texcoords;
            }
            else
            {
                normal = (e1.cross(e2)).normalized();
            }

            if (its.alphaMasking)
            {
                const float alpha = its.alphaMasking->scalar(textcoord);
                if (alpha < rng.next())
                {
                    return false;
                }
            }

            // normal mapping calculations
            const Vector edge1 = e1;
            const Vector edge2 = e2;

            float deltaU1 = v1.texcoords.x() - v0.texcoords.x();
            float deltaV1 = v1.texcoords.y() - v0.texcoords.y();
            float deltaU2 = v2.texcoords.x() - v0.texcoords.x();
            float deltaV2 = v2.texcoords.y() - v0.texcoords.y();

            float f = 1.0f / (deltaU1 * deltaV2 - deltaU2 * deltaV1);

            Vector tangent, bitangent;

            tangent.x() = f * (deltaV2 * edge1.x() - deltaV1 * edge2.x());
            tangent.y() = f * (deltaV2 * edge1.y() - deltaV1 * edge2.y());
            tangent.z() = f * (deltaV2 * edge1.z() - deltaV1 * edge2.z());

            bitangent.x() = f * (-deltaU2 * edge1.x() + deltaU1 * edge2.x());
            bitangent.y() = f * (-deltaU2 * edge1.y() + deltaU1 * edge2.y());
            bitangent.z() = f * (-deltaU2 * edge1.z() + deltaU1 * edge2.z());

            its.t = t;
            populate(its, position, normal, tangent, bitangent, ray, textcoord);

            return true;
        }

        Bounds getBoundingBox(int primitiveIndex) const override
        {
            const Vector3i vertex_idx = m_triangles[primitiveIndex];
            const Point v0 = m_vertices.at(vertex_idx[0]).position;
            const Point v1 = m_vertices.at(vertex_idx[1]).position;
            const Point v2 = m_vertices.at(vertex_idx[2]).position;
            const Vector x = Vector(v0[0], v1[0], v2[0]);
            const Vector y = Vector(v0[1], v1[1], v2[1]);
            const Vector z = Vector(v0[2], v1[2], v2[2]);
            return Bounds(Point{x.minComponent(), y.minComponent(), z.minComponent()}, Point{x.maxComponent(), y.maxComponent(), z.maxComponent()});
        }

        Point getCentroid(int primitiveIndex) const override
        {
            const Vector3i vertex_idx = m_triangles[primitiveIndex];
            const Point v0 = m_vertices.at(vertex_idx[0]).position;
            const Point v1 = m_vertices.at(vertex_idx[1]).position;
            const Point v2 = m_vertices.at(vertex_idx[2]).position;
            return Point((v0[0] + v1[0] + v2[0]) / 3.0, (v2[1] + v1[1] + v2[1]) / 3.0, (v0[2] + v1[2] + v2[2]) / 3.0);
        }

    public:
        TriangleMesh(const Properties &properties)
        {
            m_originalPath = properties.get<std::filesystem::path>("filename");
            m_smoothNormals = properties.get<bool>("smooth", true);
            if (properties.has("normal"))
            {
                m_normal = properties.get<Texture>("normal");
            }
            readPLY(m_originalPath.string(), m_triangles, m_vertices);
            logger(EInfo, "loaded ply with %d triangles, %d vertices",
                   m_triangles.size(),
                   m_vertices.size());
            buildAccelerationStructure();
        }

        AreaSample sampleArea(Sampler &rng) const override{
            // only implement this if you need triangle mesh area light sampling for your rendering competition
            NOT_IMPLEMENTED}

        std::string toString() const override
        {
            return tfm::format(
                "Mesh[\n"
                "  vertices = %d,\n"
                "  triangles = %d,\n"
                "  filename = \"%s\"\n"
                "]",
                m_vertices.size(),
                m_triangles.size(),
                m_originalPath.generic_string());
        }
    };

}

REGISTER_SHAPE(TriangleMesh, "mesh")

module;

// C++ standard
#include <cstdint>
#include <vector>
#include <array>

export module voxel;

import utils;

static const float cube_template[36][3] = {
    // +Z
    {0,0,1}, {1,0,1}, {1,1,1},
    {0,0,1}, {1,1,1}, {0,1,1},

    // -Z
    {0,0,0}, {1,1,0}, {1,0,0},
    {0,0,0}, {0,1,0}, {1,1,0},

    // +X
    {1,0,0}, {1,1,1}, {1,0,1},
    {1,0,0}, {1,1,0}, {1,1,1},

    // -X
    {0,0,0}, {0,0,1}, {0,1,1},
    {0,0,0}, {0,1,1}, {0,1,0},

    // +Y
    {0,1,0}, {0,1,1}, {1,1,1},
    {0,1,0}, {1,1,1}, {1,1,0},

    // -Y
    {0,0,0}, {1,0,1}, {0,0,1},
    {0,0,0}, {1,0,0}, {1,0,1},
};

export template <size_t... dims>
struct Chunk
{
    static constexpr size_t _dim_count = sizeof...(dims);
    static constexpr size_t _dim_full = (dims * ...);

    std::array<std::uint32_t, _dim_count> _dims{ dims... };
    // std::vector<std::uint32_t> _node_data{_dim_full};
    std::array<std::uint32_t, _dim_full> _node_data{1};
    // For GPU buffer:
    std::array<std::uint32_t, _dim_full> _color_data{2}; // for raycast look up
    // std::vector<std::uint32_t> _light_data{};

    std::array<size_t, _dim_count> get_coords(size_t index) const
    {
        std::array<size_t, _dim_count> coords{};
        size_t remainder = index;
        // iterate from last dimension → first
        for (int i = _dim_count - 1; i >= 0; --i)
        {
            size_t dim = _dims[i];
            coords[i] = remainder % dim;
            remainder /= dim;
        }
        return coords;
    }

    struct Vertex {
        std::array<float, _dim_count> _pos{};
        // this may mismatch data on GPU since only 3 floats
    };

    std::vector<Vertex> build_vertices() const
    {
        std::vector<Vertex> verts;
        verts.reserve(_node_data.size() * 36); // each cube has 36 triangles
        for (size_t i = 0; i < _node_data.size(); ++i)
        {
            // if (_node_data[i] == 0)
            //     continue;
            auto c = get_coords(i);
            // Utils::debug_printf("Voxel %d", i);
            for (int v = 0; v < 36; ++v)
            {
                Vertex vert{};
                // copy base position + voxel offset
                vert._pos[0] = cube_template[v][0] + static_cast<float>(c[0]);
                vert._pos[1] = cube_template[v][1] + static_cast<float>(c[1]);
                vert._pos[2] = cube_template[v][2] + static_cast<float>(c[2]);
                // extra dimensions (if any) → just copy voxel coord
                for (size_t d = 3; d < _dim_count; ++d)
                {
                    vert._pos[d] = static_cast<float>(c[d]);
                }
                verts.push_back(vert);
                // Utils::debug_printf("Vertex %d: (%f|%f|%f)", v, vert._pos[0], vert._pos[1], vert._pos[2]);
            }
        }

        return verts;
    }
};


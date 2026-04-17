module;

// C++ standard
#include <cstdint>

export module world;

import voxel;

export class World3d : public Chunk<2, 2, 2>
{
public:
    World3d(){}
    ~World3d(){}
};


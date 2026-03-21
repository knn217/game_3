module;
// Dependencies
#include <imgui_internal.h>

// C++ standard
#include <map>

export module interact;

import singleton;

export class Interactives :
    public Singleton<Interactives>,
    public std::map<std::size_t, ImRect>
{};


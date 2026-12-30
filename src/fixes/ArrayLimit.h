#pragma once

namespace fusionpapyrus::fixes::arraylimit {
    // kPostLoad, so a plugin that raised the limit while loading keeps its own value.
    void Install(bool a_enabled);
}

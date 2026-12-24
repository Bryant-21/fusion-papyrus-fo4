#include "pch.h"

#include "Serialization.h"

#include "fusionframework/CoSave.h"

namespace fusionpapyrus::serialization {
bool Register()
{
    return fusionframework::cosave::Register(kUniqueID);
}
}

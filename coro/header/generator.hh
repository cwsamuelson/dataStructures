#pragma once

#include "task.hh"

namespace flp {

template<typename YieldType>
using Generator = Task<void, YieldType>;

}

#pragma once

#include <utility>

namespace flp {

template<typename Context, typename Handle>
void spawn(Context&& context, Handle&& handle) {
  std::forward<Context>(context).spawn(std::forward<Handle>(handle));
}

}
